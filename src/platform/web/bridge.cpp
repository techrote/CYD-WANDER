#include "wander/game.h"
#include "wander/storage.h"
#include <emscripten/emscripten.h>
#include <algorithm>
#include <cstdint>

namespace {
wander::Game game;
uint8_t rgba[320*240*4];
uint16_t row[320];
uint8_t saveRecord[wander::storage::kRecordSize];
uint32_t sequence=0;
unsigned slot=1;
bool pointerDown=false;
int pointerX=0,pointerY=0;
}
extern "C" {
EMSCRIPTEN_KEEPALIVE int wander_init(const uint8_t* a,int aSize,const uint8_t* b,int bSize) {
  uint8_t payload[wander::kSaveSize];
  const bool found=wander::storage::newestRecord(a,std::max(0,aSize),b,std::max(0,bSize),payload,sequence,slot);
  return game.initialize(found?payload:nullptr,found?wander::kSaveSize:0)?1:0;
}
EMSCRIPTEN_KEEPALIVE void wander_tick(int ms) {
  game.pointer(pointerDown,pointerX,pointerY);
  game.advance(unsigned(std::clamp(ms,0,100)));
}
EMSCRIPTEN_KEEPALIVE void wander_pointer(int down,int x,int y) {
  pointerDown=down!=0;pointerX=x;pointerY=y;
  game.pointer(pointerDown,x,y);
}
EMSCRIPTEN_KEEPALIVE void wander_key(int key,int down) {
  if(key>=0&&key<int(wander::Key::Count))game.key(wander::Key(key),down!=0);
}
EMSCRIPTEN_KEEPALIVE void wander_menu(){game.menu();}
EMSCRIPTEN_KEEPALIVE void wander_tool(int tool) {
  const auto screen=game.ui().screen;
  if(tool==0){if(screen!=wander::Screen::Title)game.menu();return;}
  if(tool==3&&(screen==wander::Screen::Title||screen==wander::Screen::Explore||screen==wander::Screen::Pause)) {
    game.activate(wander::UiAction::Help);return;
  }
  if(screen!=wander::Screen::Explore&&screen!=wander::Screen::Pause)return;
  if(tool==1)game.activate(wander::UiAction::Atlas);
  if(tool==2)game.activate(wander::UiAction::Journal);
}
EMSCRIPTEN_KEEPALIVE void wander_blur() {
  pointerDown=false;game.cancelInput();
  if(game.ui().screen==wander::Screen::Explore)game.menu();
}
EMSCRIPTEN_KEEPALIVE const uint8_t* wander_frame() {
  game.prepareFrame();
  for(int y=0;y<240;++y) {
    game.renderSpan(0,y,320,row);
    for(int x=0;x<320;++x) {
      const uint16_t p=row[x];const int i=(y*320+x)*4;
      rgba[i]=uint8_t(((p>>11)*255+15)/31);
      rgba[i+1]=uint8_t((((p>>5)&63)*255+31)/63);
      rgba[i+2]=uint8_t(((p&31)*255+15)/31);rgba[i+3]=255;
    }
  }
  return rgba;
}
EMSCRIPTEN_KEEPALIVE int wander_needs_save(){return game.needsSave()?1:0;}
EMSCRIPTEN_KEEPALIVE const uint8_t* wander_record() {
  uint8_t payload[wander::kSaveSize];game.save(payload,sizeof(payload));
  wander::storage::encodeRecord(saveRecord,sizeof(saveRecord),payload,sequence+1);
  return saveRecord;
}
EMSCRIPTEN_KEEPALIVE int wander_record_size(){return int(wander::storage::kRecordSize);}
EMSCRIPTEN_KEEPALIVE int wander_save_slot(){return int(slot^1u);}
EMSCRIPTEN_KEEPALIVE void wander_saved(int success) {
  if(success){++sequence;slot^=1u;}
  game.saved(success!=0);
}
EMSCRIPTEN_KEEPALIVE int wander_import(const uint8_t* record,int size) {
  uint8_t payload[wander::kSaveSize];uint32_t readSequence=0;
  if(!wander::storage::decodeRecord(record,std::max(size,0),payload,readSequence))return 0;
  // Keep this installation's journal sequence. The imported payload is saved
  // into its next slot so recovery order cannot be confused by another device.
  if(!game.initialize(payload,sizeof(payload)))return 0;
  game.activate(wander::UiAction::Save);pointerDown=false;return 1;
}
EMSCRIPTEN_KEEPALIVE unsigned wander_region(){return game.campaign().currentRegion();}
EMSCRIPTEN_KEEPALIVE unsigned wander_beacons(){return game.campaign().beaconCount();}
EMSCRIPTEN_KEEPALIVE unsigned wander_surveys(){return game.campaign().totalSurveys();}
EMSCRIPTEN_KEEPALIVE unsigned wander_relics(){return game.campaign().relicCount();}
EMSCRIPTEN_KEEPALIVE unsigned wander_complete(){return game.campaign().state().completed?1u:0u;}
EMSCRIPTEN_KEEPALIVE unsigned wander_screen(){return unsigned(game.ui().screen);}
EMSCRIPTEN_KEEPALIVE int wander_x(){return game.campaign().state().xQ8;}
EMSCRIPTEN_KEEPALIVE int wander_lane(){return game.campaign().state().laneQ8;}
EMSCRIPTEN_KEEPALIVE const char* wander_objective(){return game.campaign().objective();}
}
