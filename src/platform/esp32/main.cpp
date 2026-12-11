#include "board.h"
#include "wander/game.h"
#include "wander/storage.h"
#include "wander/journal_transfer.h"
#include "visions/display/esp32.h"
#include <Preferences.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <algorithm>

namespace {
wander::board::Display lcd;
wander::board::Touch touch;
wander::Game* game=nullptr;
Preferences preferences;
visions::display::Pipeline pipeline;
visions::display::LovyanStreamSink streamSink(lcd);
visions::display::SerialRows rows;
visions::display::Esp32Rows compute;
visions::display::FrameStats frameStats;
visions::Palette unusedPalette{};
uint16_t* strips[2]={nullptr,nullptr};
bool ready=false,touchReady=false,storageReady=false;
uint32_t saveSequence=0;
unsigned saveSlot=1;
uint32_t lastStepMs=0,lastTouchMs=0,lastFrameMs=0,frames=0;
uint32_t maxTouchGap=0;
uint64_t inputUs=0,tickUs=0,projectionUs=0,saveUs=0;
uint8_t brightness=0;
constexpr unsigned kStripRows=8;
constexpr unsigned kSerialReceiveBytes=512;
wander::journal_transfer::Parser transferParser;
bool transferActive=false,transferDiscard=false;
bool serialTransferReady=false;
uint32_t transferStartedMs=0;

struct GameScene final:visions::Scene {
  const visions::SceneInfo& info()const override {static const visions::SceneInfo i={"wander","CYD WANDER","Exploration","","","",{"","",""},0,0};return i;}
  bool init(visions::Arena&,uint32_t,unsigned)override{return true;}
  void update(const visions::FrameContext&)override{}
  void renderSpan(int x,int y,int count,uint16_t* out,const visions::RenderContext&)const override {game->renderSpan(x,y,count,out);}
  uint64_t stateHash()const override{return game->world().stateHash();}
} gameScene;

void failure(const char* message) {
  ready=false;Serial.printf("CYD-WANDER ERROR: %s\n",message);
  lcd.fillScreen(TFT_BLACK);lcd.setTextColor(TFT_ORANGE);lcd.setCursor(12,24);
  lcd.setTextSize(1);lcd.println("CYD WANDER");lcd.println(message);
  lcd.println("Details on serial at 115200.");ledcWrite(0,180);
}
size_t readSlot(unsigned slot,uint8_t* bytes) {
  if(!storageReady)return 0;
  const char* name=slot?"save1":"save0";
  const size_t bytesStored=preferences.getBytesLength(name);
  if(bytesStored!=wander::storage::kRecordSize&&bytesStored!=wander::storage::kHiddenRecordSize&&
     bytesStored!=wander::storage::kFarRecordSize&&bytesStored!=wander::storage::kLegacyRecordSize)return 0;
  return preferences.getBytes(name,bytes,bytesStored);
}
void persist() {
  if(!game->needsSave())return;
  uint8_t payload[wander::kSaveSize],record[wander::storage::kRecordSize],verify[wander::storage::kRecordSize];
  if(!storageReady||game->save(payload,sizeof(payload))!=sizeof(payload)||
     wander::storage::encodeRecord(record,sizeof(record),payload,saveSequence+1)!=sizeof(record)) {game->saved(false);return;}
  const unsigned next=saveSlot^1u;
  const char* name=next?"save1":"save0";
  // NVS commits a complete blob before changing our active slot. A failed or
  // interrupted new write leaves the previous validated record recoverable.
  const bool written=preferences.putBytes(name,record,sizeof(record))==sizeof(record);
  const bool checked=written&&readSlot(next,verify)==sizeof(verify)&&std::equal(record,record+sizeof(record),verify);
  if(checked){++saveSequence;saveSlot=next;}
  game->saved(checked);
  Serial.printf("{\"type\":\"save\",\"ok\":%s,\"sequence\":%u}\n",checked?"true":"false",unsigned(saveSequence));
}

void exportJournal() {
  uint8_t payload[wander::kSaveSize],record[wander::storage::kRecordSize];
  if(game->save(payload,sizeof payload)!=sizeof payload ||
     wander::storage::encodeRecord(record,sizeof record,payload,saveSequence+1)!=sizeof record) {
    Serial.println("ERROR journal unavailable");return;
  }
  constexpr char digits[]="0123456789abcdef";
  char chunk[32];Serial.print("JOURNAL ");
  for(size_t offset=0;offset<sizeof record;offset+=16){
    const size_t count=std::min(size_t(16),sizeof record-offset);
    for(size_t i=0;i<count;++i){chunk[i*2]=digits[record[offset+i]>>4];chunk[i*2+1]=digits[record[offset+i]&15];}
    Serial.write(reinterpret_cast<const uint8_t*>(chunk),count*2);
  }
  Serial.println();
}

void importJournal(const uint8_t* payload) {
  if(!storageReady){Serial.println("ERROR storage unavailable; live journey unchanged");return;}
  uint8_t record[wander::storage::kRecordSize],verify[wander::storage::kRecordSize];
  if(wander::storage::encodeRecord(record,sizeof record,payload,saveSequence+1)!=sizeof record){
    Serial.println("ERROR journal failed validation");return;
  }
  const unsigned next=saveSlot^1u;const char* name=next?"save1":"save0";
  const bool written=preferences.putBytes(name,record,sizeof record)==sizeof record;
  const bool checked=written&&readSlot(next,verify)==sizeof verify&&std::equal(record,record+sizeof record,verify);
  if(!checked){
    // The active slot and live Game have not been touched. Remove an ambiguous
    // staging write so it cannot silently supersede the retained active slot.
    const bool cleared=!preferences.isKey(name)||preferences.remove(name);
    Serial.println(cleared?"ERROR storage verification failed; live journey unchanged":
      "ERROR storage verification failed; stored import may load on restart");return;
  }
  // initialize stages Campaign and replacement scene before changing live
  // state. Only after NVS readback is this replacement permitted to commit.
  if(!game->initialize(payload,wander::kSaveSize)){
    const bool cleared=preferences.remove(name);
    Serial.println(cleared?"ERROR terrain allocation failed; live journey unchanged":
      "ERROR terrain allocation failed; stored import may load on restart");return;
  }
  ++saveSequence;saveSlot=next;game->cancelInput();
  Serial.println("OK IMPORT");
}

void expireTransfer() {
  if(transferActive&&!transferDiscard&&millis()-transferStartedMs>5000){
    // Discard through the physical newline, so a late fragment cannot become
    // an old single-character game command after its import was cancelled.
    transferParser.reset();transferDiscard=true;Serial.println("ERROR journal transfer timed out; send newline to recover");
  }
}

void transferByte(char byte) {
  using wander::journal_transfer::Command;
  // Check before parsing the final byte: an overdue newline must never commit
  // an import merely because it arrived just before this loop serviced UART.
  expireTransfer();
  if(transferDiscard){
    if(byte=='\n'){transferDiscard=false;transferActive=false;}
    return;
  }
  if(!serialTransferReady){
    transferActive=transferDiscard=true;
    Serial.println("ERROR journal transfer unavailable: UART buffer not ready");return;
  }
  if(!transferActive){transferParser.reset();transferActive=true;transferStartedMs=millis();}
  const auto command=transferParser.feed(byte);
  if(command==Command::None)return;
  if(command==Command::Export)exportJournal();
  else if(command==Command::Import)importJournal(transferParser.payload());
  else if(command==Command::Error){Serial.print("ERROR ");Serial.println(wander::journal_transfer::errorText(transferParser.error()));}
  transferParser.reset();transferActive=false;
}

// Sampling can run between DMA strips, but input is dispatched only once the
// frame returns. Never mutate a scene while a worker or display borrows it.
struct QueuedTouch {wander::board::TouchSample sample;};
QueuedTouch input[32];unsigned inputRead=0,inputWrite=0;uint32_t inputDrops=0;
void pollTouch(void*) {
  const uint32_t now=millis();if(now-lastTouchMs<8)return;
  if(lastTouchMs)maxTouchGap=std::max(maxTouchGap,now-lastTouchMs);
  lastTouchMs=now;if(!touchReady)return;
  const auto s=touch.sample();if(!s.valid)return;
  const unsigned next=(inputWrite+1)%32;
  if(next==inputRead){++inputDrops;return;}
  input[inputWrite].sample=s;inputWrite=next;
}
void dispatchTouch(){
  while(inputRead!=inputWrite){const auto s=input[inputRead].sample;inputRead=(inputRead+1)%32;game->pointer(s.down,s.x,s.y,s.valid);}
}
void status(){
  const auto& p=game->campaign().state();
  const auto computeTimes=compute.computeTimes();
  Serial.printf("{\"type\":\"status\",\"ready\":true,\"region\":%u,\"x_q8\":%d,\"lane_q8\":%d,\"beacons\":%u,\"surveys\":%u,\"relics\":%u,\"complete\":%s,\"frames\":%u,\"present_us\":%llu,\"heap_free\":%u,\"heap_min\":%u,\"arena_bytes\":%u,\"strip_bytes\":%u,\"parallel_projection\":%s,\"touch_ready\":%s,\"touch_gap_ms_max\":%u,\"input_drops\":%u}\n",
    p.region,p.xQ8,p.laneQ8,game->campaign().beaconCount(),game->campaign().totalSurveys(),game->campaign().relicCount(),p.completed?"true":"false",unsigned(frames),
    (unsigned long long)frameStats.present_us,unsigned(ESP.getFreeHeap()),unsigned(ESP.getMinFreeHeap()),unsigned(game->world().arenaUsed()),unsigned(pipeline.scratchBytes()),compute.ready()?"true":"false",touchReady?"true":"false",unsigned(maxTouchGap),unsigned(inputDrops));
  Serial.printf("{\"type\":\"frame_budget\",\"input_dispatch_us\":%llu,\"tick_us\":%llu,\"projection_and_markers_us\":%llu,\"projection_main_us\":%llu,\"projection_worker_us\":%llu,\"projection_join_us\":%llu,\"projection_dispatch_us\":%llu,\"save_us\":%llu,\"row_raster_us\":%llu,\"submit_us\":%llu,\"explicit_wait_us\":%llu,\"transfer_ownership_us\":%llu,\"service_us\":%llu,\"service_gap_us_max\":%llu,\"submissions\":%u,\"generated_pixels\":%u,\"transmitted_pixels\":%u}\n",
    (unsigned long long)inputUs,(unsigned long long)tickUs,(unsigned long long)projectionUs,
    (unsigned long long)computeTimes.main_us,(unsigned long long)computeTimes.worker_us,
    (unsigned long long)computeTimes.join_us,(unsigned long long)compute.computeDispatchUs(),(unsigned long long)saveUs,
    (unsigned long long)frameStats.raster_us,(unsigned long long)frameStats.submit_us,(unsigned long long)frameStats.wait_us,
    (unsigned long long)frameStats.transfer_ownership_us,(unsigned long long)frameStats.service_us,
    (unsigned long long)frameStats.max_service_gap_us,unsigned(frameStats.submissions),unsigned(frameStats.generated_pixels),unsigned(frameStats.transmitted_pixels));
  Serial.printf("{\"type\":\"memory_budget\",\"game_owner_bytes_including_arena\":%u,\"campaign_bytes\":%u,\"progress_bytes\":%u,\"dma_free\":%u,\"dma_largest_free\":%u,\"internal_free\":%u,\"internal_largest_free\":%u,\"projection_stack_request\":4096,\"projection_stack_free_min\":%u,\"loop_stack_free_min\":%u,\"save_payload_bytes\":%u,\"journal_record_bytes\":%u,\"serial_rx_request\":%u,\"serial_parser_bytes\":%u,\"serial_transfer_ready\":%s}\n",
    unsigned(sizeof(wander::Game)),unsigned(sizeof(wander::Campaign)),unsigned(sizeof(wander::Progress)),
    unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA)),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA)),
    unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
    compute.stackHighWaterBytes(),unsigned(uxTaskGetStackHighWaterMark(nullptr)),unsigned(wander::kSaveSize),unsigned(wander::storage::kRecordSize),kSerialReceiveBytes,unsigned(sizeof transferParser),serialTransferReady?"true":"false");
}
}
void setup(){
  const bool serialConfigured=Serial.setRxBufferSize(kSerialReceiveBytes)==kSerialReceiveBytes;
  Serial.begin(115200);serialTransferReady=serialConfigured&&bool(Serial);pinMode(0,INPUT_PULLUP);
  pinMode(21,OUTPUT);digitalWrite(21,LOW);ledcSetup(0,5000,8);ledcAttachPin(21,0);ledcWrite(0,0);
  for(const int pin:{4,16,17}){pinMode(pin,OUTPUT);digitalWrite(pin,HIGH);}
  if(!lcd.init()){Serial.println("CYD-WANDER: LCD failed");return;}
  lcd.setRotation(5);lcd.setColorDepth(16);lcd.setSwapBytes(false);lcd.initDMA();lcd.fillScreen(TFT_BLACK);
  if(lcd.width()!=320||lcd.height()!=240){failure("Unsupported display dimensions");return;}
  for(auto& strip:strips)strip=static_cast<uint16_t*>(heap_caps_malloc(320*kStripRows*sizeof(uint16_t),MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA));
  if(!strips[0]||!strips[1]){failure("Not enough memory for display strips");return;}
  game=new(std::nothrow) wander::Game;
  if(!game){failure("Not enough memory for terrain");return;}
  storageReady=preferences.begin("cyd-wander",false);
  uint8_t a[wander::storage::kRecordSize],b[wander::storage::kRecordSize],payload[wander::kSaveSize];
  const size_t aSize=readSlot(0,a),bSize=readSlot(1,b);
  const bool found=wander::storage::newestRecord(a,aSize,b,bSize,payload,saveSequence,saveSlot);
#ifdef WANDER_FREE_WALK
  game->setFreeWalk(true);
#endif
  if(!game->initialize(found?payload:nullptr,found?sizeof(payload):0)){failure("Terrain could not be initialized");return;}
#ifdef WANDER_ROUTE_STEERING
  game->setRouteSteering(true);
#endif
  visions::display::Config cfg;cfg.strip_rows=kStripRows;
  if(!pipeline.configure(cfg,strips[0],strips[1],320*kStripRows)){failure("Display pipeline could not start");return;}
  compute.begin(4096,1,0); // Sequential fallback is valid if a worker cannot start.
  touchReady=touch.begin();ready=true;lastStepMs=millis();
#if defined(WANDER_FREE_WALK)
  Serial.println("CYD-WANDER / FREE WALK 004 / drag to turn and drive, walk-stop footer");
#elif defined(WANDER_ROUTE_STEERING)
  Serial.println("CYD-WANDER / ROUTE STEERING RESEARCH / drag, center walk-stop, reverse selector");
#else
  Serial.println("CYD-WANDER / LIVING LANDSCAPES 004 / classic ESP32");
#endif
  Serial.println("? status | w walk/stop | r reverse | e interact | m menu | c continue | j journal | t atlas | s save");
  Serial.println("Journal backup: EXPORT + newline | restore: IMPORT <96/144/176/192-byte hex> + newline");
  if(!serialTransferReady)Serial.println("ERROR journal transfer unavailable: UART buffer not ready");
  if((aSize||bSize)&&!found)Serial.println("No valid save record: starting a fresh journey.");
  status();
}
void loop(){
  if(!ready){delay(20);return;}
  const uint64_t inputStart=esp_timer_get_time();
  pollTouch(nullptr);dispatchTouch();inputUs=esp_timer_get_time()-inputStart;
  static bool bootRaw=false,bootStable=false;static uint32_t bootChanged=0;
  const uint32_t now=millis();const bool boot=digitalRead(0)==LOW;
  if(boot!=bootRaw){bootRaw=boot;bootChanged=now;}
  if(bootStable!=bootRaw&&now-bootChanged>=30){bootStable=bootRaw;if(bootStable)game->menu();}
  expireTransfer();
  for(unsigned serialBytes=0;serialBytes<64&&Serial.available();++serialBytes){
    const char c=char(Serial.read());
    if(transferActive||c=='E'||c=='I'){transferByte(c);continue;}
    if(c=='?')status();
    if(c=='w'){game->key(wander::Key::Enter,true);game->key(wander::Key::Enter,false);}
    if(c=='r')game->activate(wander::UiAction::Reverse);
    if(c=='e')game->activate(wander::UiAction::Interact);
    if(c=='m')game->menu();
    if(c=='c'){game->key(wander::Key::Enter,true);game->key(wander::Key::Enter,false);}
    if(c=='j')game->activate(wander::UiAction::Journal);
    if(c=='t')game->activate(wander::UiAction::Atlas);
    if(c=='s')game->activate(wander::UiAction::Save);
  }
  const uint64_t tickStart=esp_timer_get_time();
  game->advance(now-lastStepMs);lastStepMs=now;tickUs=esp_timer_get_time()-tickStart;
  const auto requested=game->campaign().settings().brightness;
  if(brightness!=requested){brightness=requested;ledcWrite(0,unsigned(brightness)*255/100);}
  const uint64_t saveStart=esp_timer_get_time();persist();saveUs=esp_timer_get_time()-saveStart;
  // 30 Hz ceiling; the actual rate is measured on the device, not promised.
  if(now-lastFrameMs<33){delay(1);return;}
  lastFrameMs=now;
  const uint64_t projectionStart=esp_timer_get_time();
  game->prepareFrame(compute.ready()?&compute:nullptr);projectionUs=esp_timer_get_time()-projectionStart;
  const bool okay=pipeline.present(gameScene,{unusedPalette,{},-1},streamSink,rows,frameStats,
    {visions::display::esp32Micros,nullptr},nullptr,{pollTouch,nullptr});
  if(!okay){failure("Display transfer stopped safely");return;}
  ++frames;delay(1);
}
