#include "wander/game.h"
#include "wander/hidden.h"

#include <array>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <fstream>
#include <string>
#include <cstdio>

namespace {
unsigned checks = 0;
#define CHECK(expr) do { ++checks; if (!(expr)) { \
  std::cerr << "FAIL " << __FILE__ << ':' << __LINE__ << ": " << #expr << '\n'; \
  std::exit(1); } } while (false)
using wander::Game;
using wander::Key;
using wander::Screen;
using wander::UiAction;
using Save = std::array<uint8_t, wander::kSaveSize>;
const char* captureRoot=nullptr;
unsigned captures=0;
uint64_t renderedStoryHash(Game& game) {
  // Include the title, lantern arrangement and story body, but exclude progress
  // counters and the exit button: the continuation must visibly tell its own
  // ending rather than merely reaching a different controller state.
  game.prepareFrame();
  std::array<uint16_t,wander::kWidth> row{};
  uint64_t hash=14695981039346656037ull;
  for(int y=0;y<181;++y){
    game.renderSpan(0,y,wander::kWidth,row.data());
    for(uint16_t pixel:row){hash^=pixel;hash*=1099511628211ull;}
  }
  return hash;
}
void capture(Game& game,const char* label){
  if(!captureRoot)return;
  game.prepareFrame();char name[160];std::snprintf(name,sizeof(name),"%03u-%s.ppm",captures++,label);
  std::ofstream out(std::string(captureRoot)+"/"+name,std::ios::binary);CHECK(out.good());out<<"P6\n320 240\n255\n";
  std::array<uint16_t,wander::kWidth> row{};uint64_t hash=14695981039346656037ull;
  for(int y=0;y<wander::kHeight;++y){game.renderSpan(0,y,wander::kWidth,row.data());for(uint16_t p:row){
    hash^=p;hash*=1099511628211ull;
    const char rgb[]={char(((p>>11)*255+15)/31),char((((p>>5)&63)*255+31)/63),char(((p&31)*255+15)/31)};out.write(rgb,3);
  }}
  CHECK(out.good());
  const auto& p=game.campaign().state();
  std::ofstream manifest(std::string(captureRoot)+"/manifest.csv",std::ios::app);CHECK(manifest.good());
  const bool hidden=wander::isHiddenRegion(p.region);
  manifest<<name<<','<<unsigned(p.region)<<','<<p.xQ8<<','<<p.laneQ8<<','<<unsigned(game.ui().screen)<<','<<p.beaconMask<<','<<unsigned(p.alignmentMask)<<','<<unsigned(p.flowIntake)<<','<<unsigned(p.flowBypass)<<','<<unsigned(p.resonanceStep)<<','<<hash
    <<','<<unsigned(p.routeEdge)<<','<<p.routeLateralQ8<<','<<unsigned(p.hiddenSolvedMask)<<','<<(hidden?p.hiddenFound[p.region-10]:0)<<','<<(hidden?p.hiddenRoutes[p.region-10]:0)
    <<','<<game.campaign().hiddenOpenEdges(p.region)<<','<<unsigned(wander::hiddenVisualState(p,p.region))<<','<<p.completed<<','<<p.continuationCompleted<<','<<p.hiddenStarted<<','<<p.hiddenCompleted;
#ifdef WANDER_CAPTURE_EXTRA
  WANDER_CAPTURE_EXTRA(manifest,p);
#endif
  manifest<<'\n';
}


void press(Game& game, Key key) { game.key(key, true); game.key(key, false); }
void click(Game& game, UiAction action) {
  game.pointer(false, 0, 0);
  for (int y = 0; y < wander::kHeight; ++y) for (int x = 0; x < wander::kWidth; ++x) {
    if (wander::hitTest(game.ui(), x, y) == action) {
      game.pointer(true, x, y); game.pointer(false, x, y); return;
    }
  }
  std::cerr << "Missing UI action " << unsigned(action) << " in screen " << unsigned(game.ui().screen) << '\n';
  CHECK(false);
}
void closeStory(Game& game) {
  for (unsigned guard = 0; guard < 4 && game.ui().screen != Screen::Explore; ++guard) {
    CHECK(game.ui().screen == Screen::Dialogue || game.ui().screen == Screen::Help || game.ui().screen == Screen::Ending);
    press(game, Key::Enter);
  }
  CHECK(game.ui().screen == Screen::Explore);
  game.pointer(false, 0, 0);
}
void begin(Game& game) {
  CHECK(game.initialize()); CHECK(game.ready());
  CHECK(game.ui().screen == Screen::Title && !game.ui().hasSave);
  click(game, UiAction::NewJourney);
  CHECK(game.ui().screen == Screen::Dialogue);
  closeStory(game);
  CHECK(game.world().arenaUsed() == wander::kWorldBytes);
}
Save save(const Game& game) {
  Save bytes{}; CHECK(game.save(bytes.data(), bytes.size()) == bytes.size()); return bytes;
}
void releaseMovement(Game& game) {
  for (Key key : {Key::Forward, Key::Backward, Key::Left, Key::Right}) game.key(key, false);
}
void drive(Game& game, int goalX, int goalLane = 0) {
  CHECK(game.ui().screen == Screen::Explore);
  int previousLane = game.world().pose().laneQ8;
  int velocity = 0, direction = 1;
  unsigned steps = 0;
  for (; steps < 6000; ++steps) {
    const auto pose = game.world().pose();
    const int dx = goalX - pose.xQ8, laneError = goalLane - pose.laneQ8;
    if (std::abs(dx) <= 144 && std::abs(laneError) <= 112) break;
    if (dx > 192) direction = 1;
    else if (dx < -192) direction = -1;
    // Closed-loop steering through ordinary held controls. Damping allows the
    // native camera's yaw to settle without teleporting or changing its pose.
    const int correction = (laneError - velocity * 28) * direction;
    const int steer = correction > 28 ? 1 : correction < -28 ? -1 : 0;
    game.key(Key::Forward, direction > 0);
    game.key(Key::Backward, direction < 0);
    game.key(Key::Left, steer < 0);
    game.key(Key::Right, steer > 0);
    game.advance(17);
    const auto after = game.world().pose();
    velocity = after.laneQ8 - previousLane; previousLane = after.laneQ8;
    CHECK(after.xQ8 >= wander::kRouteStartQ8 && after.xQ8 <= wander::kRouteEndQ8);
    CHECK(after.laneQ8 >= -wander::kMaxLaneQ8 && after.laneQ8 <= wander::kMaxLaneQ8);
    CHECK(game.ui().screen == Screen::Explore);
  }
  releaseMovement(game);
  if (steps == 6000) {
    const auto p = game.world().pose();
    std::cerr << "Route stalled region=" << game.campaign().currentRegion() << " goal="
      << goalX << ',' << goalLane << " pose=" << p.xQ8 << ',' << p.laneQ8 << "\n";
  }
  CHECK(steps < 6000);
  CHECK(game.campaign().state().xQ8 == game.world().pose().xQ8);
  CHECK(game.campaign().state().laneQ8 == game.world().pose().laneQ8);
}
void travel(Game& game, unsigned region) {
  press(game, Key::Atlas); CHECK(game.ui().screen == Screen::Atlas);
  if((region>=6)!=(game.ui().atlasPage!=0))click(game,region>=6?UiAction::AtlasContinuation:UiAction::AtlasOriginal);
  click(game, UiAction(unsigned(UiAction::SelectRegion0) + region));
  CHECK(game.ui().selectedRegion == region && game.ui().canTravel);
  click(game, UiAction::Travel);
  closeStory(game);
  CHECK(game.campaign().currentRegion() == region && game.world().region() == region);
  CHECK(game.world().pose().xQ8 == wander::kCampQ8);
  CHECK(game.world().pose().laneQ8 == 0);
}
void survey(Game& game, unsigned index) {
  const auto& point = game.campaign().region().landmarks[index];
  drive(game, point.xQ8, point.laneQ8);
  CHECK(game.campaign().nearby().kind == wander::InteractionKind::Landmark);
  CHECK(game.campaign().nearby().index == index);
  click(game, UiAction::Interact);
  CHECK(game.ui().screen == Screen::Dialogue);
  CHECK(game.campaign().discovered(game.campaign().currentRegion(), index));
  CHECK(game.needsSave());
  closeStory(game);
}
void openInstrument(Game& game,unsigned site) {
  const auto& point=game.campaign().region().landmarks[site];
  drive(game,point.xQ8,point.laneQ8);
  CHECK(game.campaign().nearby().kind==wander::InteractionKind::Instrument);
  capture(game,"instrument-approach");
  press(game,Key::Interact);CHECK(game.ui().screen==Screen::Mechanism);capture(game,"instrument-open");
  const auto before=save(game);game.advance(100);CHECK(save(game)==before);
}
void closeInstrument(Game& game) {
  click(game,UiAction::Back);CHECK(game.ui().screen==Screen::Explore);
  capture(game,"instrument-result");
}
void choose(Game& game,unsigned option) {
  CHECK(game.ui().screen==Screen::Mechanism);
  click(game,UiAction(unsigned(UiAction::Choice0)+option));
  CHECK(game.ui().screen==Screen::Mechanism);capture(game,"instrument-choice");
}
void reload(Game& game) {
  const auto before=save(game);
  CHECK(game.initialize(before.data(),before.size()));
  click(game,UiAction::Continue);CHECK(save(game)==before);
  CHECK(!game.ui().walking&&game.ui().screen==Screen::Explore);capture(game,"restored-save");
  std::cout<<"  save/reload region="<<game.campaign().currentRegion()<<" x="<<game.campaign().state().xQ8<<" lane="<<game.campaign().state().laneQ8<<'\n';
}
void collect(Game& game) {
  const auto& def=game.campaign().region();
  drive(game,def.relicXQ8,def.relicLaneQ8);press(game,Key::Interact);closeStory(game);
  CHECK(game.campaign().hasRelic(game.campaign().currentRegion()));
}
void beacon(Game& game) {
  drive(game,game.campaign().region().beaconXQ8);
  CHECK(game.campaign().nearby().available);press(game,Key::Interact);closeStory(game);
  CHECK(game.campaign().lit(game.campaign().currentRegion()));
}
void restoreReach(Game& game,unsigned region,bool optional) {
  travel(game,region);capture(game,"reach-entry");
  if(region==7){
    openInstrument(game,0);choose(game,1);closeInstrument(game);
    openInstrument(game,1);choose(game,2);closeInstrument(game);
    openInstrument(game,2);choose(game,0);CHECK(!game.campaign().discovered(region,2));
    choose(game,1);CHECK(game.campaign().state().flowIntake==0&&game.campaign().state().flowBypass==0);closeInstrument(game);
    reload(game);
    openInstrument(game,1);choose(game,1);closeInstrument(game);
    openInstrument(game,0);choose(game,2);closeInstrument(game);
    openInstrument(game,2);choose(game,0);CHECK(game.campaign().restorationReady(region));closeInstrument(game);
    // A successful gauge reading is historical; valves remain reversible until
    // the beacon latches their steady flow. This cannot silently light it.
    openInstrument(game,0);choose(game,0);CHECK(!game.campaign().restorationReady(region));closeInstrument(game);
    openInstrument(game,0);choose(game,2);closeInstrument(game);
  }else{
    // A receiver cannot progress without both physical observation platforms.
    openInstrument(game,2);CHECK(game.ui().choiceEnabledMask==0);
    const auto blocked=save(game);press(game,Key::Interact);CHECK(save(game)==blocked);
    CHECK(std::strcmp(game.ui().mechanismStatus,game.campaign().mechanism().status)==0);closeInstrument(game);
    survey(game,1);survey(game,0);openInstrument(game,2);
    if(region==8){
      choose(game,1);CHECK(game.campaign().state().resonanceStep==0);
      choose(game,0);CHECK(game.campaign().state().resonanceStep==1);closeInstrument(game);reload(game);
      openInstrument(game,2);choose(game,1);CHECK(game.campaign().state().resonanceStep==1);
      // Keyboard equivalents select SKY then RAIN. They use the same action
      // authority as the large touchscreen choices.
      press(game,Key::Right);CHECK(game.ui().selectedChoice==2);press(game,Key::Enter);
      CHECK(game.campaign().state().resonanceStep==2);
      press(game,Key::Left);CHECK(game.ui().selectedChoice==1);press(game,Key::Interact);
      CHECK(game.campaign().state().resonanceStep==3);
    }else{
      choose(game,region==6?0:2);CHECK(!game.campaign().restorationReady(region));
      choose(game,region==6?1:0);CHECK(game.campaign().restorationReady(region));
    }
    CHECK(game.ui().choiceEnabledMask==0);
    const auto solved=save(game);press(game,Key::Enter);CHECK(save(game)==solved);
    CHECK(std::strcmp(game.ui().mechanismStatus,game.campaign().mechanism().status)==0);closeInstrument(game);
  }
  CHECK(game.campaign().surveyCount(region)==3);
  if(optional)collect(game);
  beacon(game);reload(game);
  game.prepareFrame();
  std::array<uint16_t,wander::kWidth+2> pixels{};pixels.front()=0xcafe;pixels.back()=0xbeef;
  for(int y=0;y<wander::kHeight;++y){game.renderSpan(0,y,wander::kWidth,pixels.data()+1);CHECK(pixels.front()==0xcafe&&pixels.back()==0xbeef);}
  std::cout<<"  restored new reach "<<region<<" via ordinary movement and contextual choices\n";
}
void completeJourney(Game& game,bool optional,bool oppositeOrder) {
  begin(game);
  CHECK(!game.campaign().state().continuationStarted);
  const unsigned normal[]={0,1,2,3,4,5},opposite[]={0,2,1,3,5,4};
  const unsigned* order=oppositeOrder?opposite:normal;
  for(unsigned n=0;n<6;++n){
    const unsigned region=order[n];if(region)travel(game,region);
    survey(game,0);survey(game,1);if(optional)collect(game);survey(game,2);beacon(game);
  }
  travel(game,0);press(game,Key::Interact);
  CHECK(game.ui().screen==Screen::Ending&&game.campaign().state().completed);capture(game,"original-ending");
  const uint64_t originalEndingPixels=renderedStoryHash(game);
  CHECK(!game.campaign().state().continuationStarted&&!game.campaign().unlocked(6));closeStory(game);
  const unsigned originalPercent=game.campaign().completionPercent();
  CHECK(originalPercent==(optional?100u:80u));
  press(game,Key::Atlas);click(game,UiAction::AtlasContinuation);
  CHECK(game.ui().atlasPage==1&&game.ui().continuationAvailable&&!game.ui().canTravel);
  click(game,UiAction::BeginContinuation);capture(game,"far-lanterns-intro");closeStory(game);
  CHECK(game.campaign().currentRegion()==6&&game.campaign().state().continuationStarted);
  CHECK(game.campaign().state().completed&&game.campaign().completionPercent()==originalPercent);
  CHECK(!game.campaign().unlocked(7)&&!game.campaign().unlocked(8)&&!game.campaign().unlocked(9));
  restoreReach(game,6,optional);
  CHECK(game.campaign().unlocked(7)&&game.campaign().unlocked(8)&&!game.campaign().unlocked(9));
  restoreReach(game,oppositeOrder?8:7,optional);CHECK(!game.campaign().unlocked(9));
  restoreReach(game,oppositeOrder?7:8,optional);CHECK(game.campaign().unlocked(9));
  restoreReach(game,9,optional);
  CHECK(game.campaign().allContinuationBeaconsLit()&&!game.campaign().state().continuationCompleted);
  CHECK(game.campaign().objectiveRegion()==6);
  travel(game,6);CHECK(std::strcmp(game.ui().action,"COMPLETE FAR LANTERNS")==0);press(game,Key::Interact);
  CHECK(game.ui().screen==Screen::Ending&&game.campaign().state().continuationCompleted);capture(game,"far-lanterns-ending");
  CHECK(renderedStoryHash(game)!=originalEndingPixels);
  CHECK(std::strcmp(game.ui().title,"ROOM FOR THE NEXT LIGHT")==0);closeStory(game);reload(game);
  CHECK(game.campaign().state().completed&&game.campaign().completionPercent()==originalPercent);
  CHECK(game.campaign().continuationCompletionPercent()==(optional?100u:80u));
  travel(game,0);CHECK(game.campaign().state().continuationCompleted);travel(game,7);
  openInstrument(game,0);CHECK(game.ui().choiceEnabledMask==0);
  const auto latched=save(game);press(game,Key::Enter);CHECK(save(game)==latched);
  CHECK(std::strcmp(game.ui().mechanismStatus,"The beacon has latched the balanced flow.")==0);closeInstrument(game);
  CHECK(game.campaign().state().flowIntake==2&&game.campaign().state().flowBypass==1);
  press(game,Key::Journal);CHECK(game.ui().journalPages==(optional?54u:44u));
  for(unsigned page=1;page<game.ui().journalPages;++page)click(game,UiAction::Next);
  CHECK(std::strcmp(game.ui().journalTitle,"ROOM FOR THE NEXT LIGHT")==0);click(game,UiAction::Back);
  std::array<uint8_t,wander::kLegacySaveSize> legacy{};
  CHECK(game.campaign().serializeLegacy(legacy.data(),legacy.size())==legacy.size());
  wander::Campaign recovered;CHECK(recovered.deserialize(legacy.data(),legacy.size()));
  CHECK(recovered.state().completed&&!recovered.state().continuationStarted&&recovered.currentRegion()==0);
  CHECK(recovered.completionPercent()==originalPercent);
}
void heldKeysAreFenced() {
  Game game;begin(game);drive(game,28*256);
  game.key(Key::Forward,true);game.advance(100);game.key(Key::Menu,true);
  CHECK(game.ui().screen==Screen::Pause);game.key(Key::Menu,false);click(game,UiAction::Resume);
  const auto stopped=game.world().pose();
  // OS repeat from the still held movement key must not restart travel.
  game.key(Key::Forward,true);game.advance(100);CHECK(game.world().pose().xQ8==stopped.xQ8);
  game.key(Key::Forward,false);game.key(Key::Forward,true);game.advance(100);
  CHECK(game.world().pose().xQ8>stopped.xQ8);game.key(Key::Forward,false);
  // Enter held across a dialogue/help transition cannot dismiss the next card.
  press(game,Key::Help);game.key(Key::Enter,true);CHECK(game.ui().screen==Screen::Explore);
  game.key(Key::Enter,true);game.advance(100);CHECK(!game.ui().walking);
  game.key(Key::Enter,false);
}
} // namespace
#ifndef WANDER_CONTINUATION_DRIVER_ONLY
int main(int argc,char** argv){
  if(argc>1){captureRoot=argv[1];std::ofstream manifest(std::string(captureRoot)+"/manifest.csv");CHECK(manifest.good());manifest<<"file,region,x_q8,lane_q8,screen,beacon_mask,alignment_mask,intake,bypass,resonance_step,rgb565_fnv64,route_edge,route_lateral_q8,hidden_solved_mask,hidden_found_mask,hidden_routes_mask,open_edges,visual_state,original_ending,far_ending,hidden_started,hidden_ending\n";}
  heldKeysAreFenced();{Game game;completeJourney(game,true,false);}captureRoot=nullptr;{Game game;completeJourney(game,false,true);}
  std::cout<<"PASS continuation: "<<checks<<" checks; both original and expanded branch orders, optional-free ending, all keepsakes, three physical mechanisms, interruption/reload, reversible flow and postgame\n";
}
#endif
