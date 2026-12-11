#include "wander/game.h"
#include "wander/storage.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
using namespace wander;
namespace {
void tick(Game& g,int n){for(int i=0;i<n;++i)g.advance(17);}
void tap(Game& g,int x,int y){g.pointer(false,0,0);g.pointer(true,x,y);g.pointer(false,x,y);g.pointer(false,0,0);}
void aim(Game& g,unsigned h){
  const auto toTurn=int16_t(h-g.world().pose().heading);
  if(!toTurn)return;
  g.pointer(true,160,110);g.pointer(true,160+(toTurn>0?72:-72),110);
  tick(g,(std::abs(toTurn)+140)/293);
  g.pointer(false,160+(toTurn>0?72:-72),110);
}
using Save=std::array<uint8_t,kSaveSize>;
Save initialAt(int x,int lane,bool free){
  Campaign c;c.setFreeWalk(free);c.updateLocation(x,lane,0);
  Save s{};assert(c.serialize(s.data(),s.size())==s.size());return s;
}
}
int main(){
  auto g=std::make_unique<Game>();g->setFreeWalk(true);
  auto initial=initialAt(24*256,0,false);
  assert(g->initialize(initial.data(),initial.size()));tap(*g,150,162);
  assert(g->ui().screen==Screen::Explore&&g->ui().freeWalk);
  const auto start=g->world().pose();
  // The world drag can wrap a full turn without translating or toggling walk.
  g->pointer(true,150,106);g->pointer(true,228,106);
  int totalYaw=0;
  for(int i=0;i<240;++i){const auto h=g->world().pose().heading;tick(*g,1);totalYaw+=int16_t(g->world().pose().heading-h);}
  g->pointer(false,228,106);tick(*g,10);
  assert(totalYaw>65536&&g->world().pose().xQ8==start.xQ8&&!g->ui().walking);
  // Separate latch and swipe; both a short tap and steering drag stay harmless.
  aim(*g,0);tap(*g,32,222);assert(g->ui().walking);
  tap(*g,157,108);assert(g->ui().walking);
  g->pointer(true,160,104);g->pointer(true,180,104);tick(*g,7);g->pointer(false,180,104);
  assert(g->ui().walking);tap(*g,32,222);assert(!g->ui().walking);
  // Real course movement: rotate towards -X and push up; no reverse button.
  aim(*g,32768);const auto before=g->world().pose();
  assert(std::abs(int16_t(before.heading-32768))<1600);
  g->pointer(true,160,145);g->pointer(true,160,70);tick(*g,28);
  g->pointer(false,160,70);tick(*g,18);
  const auto ended=g->world().pose();
  assert(ended.xQ8<before.xQ8-100&&g->ui().screen==Screen::Explore&&!g->ui().walking);
  tick(*g,30);assert(g->world().pose().xQ8==ended.xQ8);
  // Cross the legacy lateral bound in real terrain while collision stays on.
  auto w=std::make_unique<World>();assert(w->enter(0,kRegions[0].seed,24*256,0,nullptr,true));
  for(unsigned n=0;n<240&&std::abs(int16_t(w->pose().heading-16384))>300;++n){
    const auto e=int16_t(16384-w->pose().heading);
    w->freeStep(e>0?64:-64,0,1,2);
  }
  for(int n=0;n<240;++n)w->freeStep(0,100,1,2);
  assert(w->pose().laneQ8>kMaxLaneQ8&&w->pose().laneQ8<=kFreeLaneQ8);
  // Candidate-only exact wide-journal round trip; ordinary profiles still
  // authenticate v4 at their historical lane bound and reject new wide poses.
  auto wide=initialAt(w->pose().xQ8,w->pose().laneQ8,true);
  std::array<uint8_t,storage::kRecordSize> record{};
#ifdef WANDER_FREE_WALK
  assert(storage::encodeRecord(record.data(),record.size(),wide.data(),4)==record.size());
  Save decoded{};uint32_t seq=0;
  assert(storage::decodeRecord(record.data(),record.size(),decoded.data(),seq)&&seq==4&&decoded==wide);
  assert(g->initialize(decoded.data(),decoded.size()));
  assert(g->world().pose().laneQ8==w->pose().laneQ8);
#else
  assert(storage::encodeRecord(record.data(),record.size(),wide.data(),4)==0);
#endif
  // Actual footer hit path: all three discoveries and beacon, with a full
  // three-world-unit longitude approach that the old 2-unit gate refused.
  auto clean=initialAt(29*256,0,true);assert(g->initialize(clean.data(),clean.size()));
  tap(*g,160,163);assert(g->ui().screen==Screen::Explore);
  assert(g->world().viewEye()<=g->world().pose().eye-8);
  g->physicalBoot();assert(g->ui().cleanView);
  assert(hitTest(g->ui(),290,8)==UiAction::None&&hitTest(g->ui(),30,225)==UiAction::None);
  std::array<uint16_t,kWidth> drawn{},terrain{};
  const auto frameDiff=[&](){
    unsigned differing=0;
    g->prepareFrame();
    for(int y=0;y<kHeight;++y){
      g->renderSpan(0,y,kWidth,drawn.data());g->world().renderSpan(0,y,kWidth,terrain.data());
      for(int x=0;x<kWidth;++x)if(drawn[x]!=terrain[x])++differing;
    }
    return differing;
  };
  assert(frameDiff()==0); // clean means the actual display is exactly terrain
  tap(*g,160,120); // anywhere on the clear view when a site is in range
  assert(g->campaign().surveyCount(0)==1&&g->ui().screen==Screen::Explore&&frameDiff()>0);
  g->saved(true);assert(g->ui().notice&&g->ui().notice[0]=='S'); // keep survey feedback on autosave
  tick(*g,150);assert(frameDiff()==0);
  g->physicalBoot();assert(!g->ui().cleanView&&hitTest(g->ui(),290,8)==UiAction::Pause&&frameDiff()>0);
  assert(w->objectiveBearing(w->pose().xQ8,w->pose().laneQ8)==0);
  // +Y-facing view: the opposite lateral direction is behind, not a
  // noisy left/right arrow. Near-centre variations must agree.
  assert(w->objectiveBearing(w->pose().xQ8,0)==2);
  assert(w->objectiveBearing(w->pose().xQ8+128,0)==2);
  assert(w->objectiveBearing(w->pose().xQ8-128,0)==2);
  assert(w->objectiveBearing(w->pose().xQ8+12*256,w->pose().laneQ8)==-1);
  assert(w->objectiveBearing(w->pose().xQ8-12*256,w->pose().laneQ8)==1);
  auto surveys=initialAt(29*256,0,true);assert(g->initialize(surveys.data(),surveys.size()));
  for(unsigned i=0;i<3;++i){
    if(i){Campaign c;c.setFreeWalk(true);assert(c.deserialize(surveys.data(),surveys.size()));
      c.updateLocation(kRegions[0].landmarks[i].xQ8-3*256,kRegions[0].landmarks[i].laneQ8,0);
      assert(c.serialize(surveys.data(),surveys.size())==surveys.size());
      assert(g->initialize(surveys.data(),surveys.size()));}
    tap(*g,160,163);assert(g->ui().screen==Screen::Explore);
    assert(g->campaign().nearby().kind==InteractionKind::Landmark);
    tap(*g,160,219);assert(g->ui().screen==Screen::Dialogue);
    assert(g->campaign().surveyCount(0)==i+1&&g->save(surveys.data(),surveys.size())==surveys.size());
  }
  Campaign c;assert(c.deserialize(surveys.data(),surveys.size()));c.updateLocation(88*256,0,0);
  assert(c.serialize(surveys.data(),surveys.size())==surveys.size()&&g->initialize(surveys.data(),surveys.size()));
  tap(*g,160,163);tap(*g,160,219);assert(g->campaign().lit(0));
  std::printf("PASS free walk: full yaw=%d, true U-turn travel delta=%d, off-route lane=%d, swipe never toggles walking, 3 surveys and beacon, clean frame/toast expiry, rear/side bearing\n",totalYaw,ended.xQ8-before.xQ8,w->pose().laneQ8);
}
