#include "wander/game.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
using namespace wander;

using Save=std::array<uint8_t,kSaveSize>;
static void ticks(Game& g,int n){while(n--)g.advance(17);}
static bool samePos(WorldPose a,WorldPose b){return a.xQ8==b.xQ8&&a.laneQ8==b.laneQ8;}
static void tap(Game& g,int x,int y){g.pointer(false,0,0);g.pointer(true,x,y);g.pointer(false,x,y);}
static void start(Game& g,int x){
  Campaign c;c.setFreeWalk(true);c.updateLocation(x,0,0);Save s{};
  assert(c.serialize(s.data(),s.size())==s.size());
  g.setFreeWalk(true);assert(g.initialize(s.data(),s.size()));
  tap(g,160,163); g.pointer(false,0,0); assert(g.ui().screen==Screen::Explore&&g.ui().freeWalk);
}
static void aim(Game& g,uint16_t desired){
  g.pointer(false,0,0);
  const int d=int16_t(desired-g.world().pose().heading);
  if(!d)return;
  const int x=d>0?232:88;
  g.pointer(true,160,120);g.pointer(true,x,120);
  ticks(g,(std::abs(d)+140)/293);
  g.pointer(false,x,120);
  assert(std::abs(int16_t(desired-g.world().pose().heading))<1700);
}
static unsigned cleanTerrain(Game& g){
  std::array<uint16_t,kWidth> image{},terrain{};
  g.prepareFrame();unsigned n=0;
  for(int y=0;y<kHeight;++y){
    g.renderSpan(0,y,kWidth,image.data());
    g.world().renderSpan(0,y,kWidth,terrain.data());
    for(int x=0;x<kWidth;++x)n+=image[x]!=terrain[x];
  }
  return n;
}
int main(){
  auto m=std::make_unique<Game>();auto& g=*m;
  start(g,24*256);
  g.pointer(true,160,130);g.pointer(true,190,76);ticks(g,10);
  const auto pre=g.world().pose();
  assert(!samePos(pre,WorldPose{24*256,0,0,0}));
  g.physicalBoot();assert(g.ui().cleanView&&!g.ui().walking);
  // A held contact and an invalid release cannot survive the actual BOOT fence.
  g.pointer(false,0,0,false);g.pointer(true,225,64);ticks(g,15);
  assert(samePos(g.world().pose(),pre)&&g.world().pose().heading==pre.heading);
  g.pointer(false,225,64,true);
  aim(g,0);const auto p=g.world().pose();
  g.pointer(true,160,132);g.pointer(true,160,70);
  unsigned verified=0;
  for(int i=0;i<7;++i){
    ticks(g,5);assert(g.ui().screen==Screen::Explore&&g.ui().cleanView);
    assert(cleanTerrain(g)==0);++verified;
  }
  assert(g.world().pose().xQ8>p.xQ8);
  g.pointer(false,160,70);ticks(g,45);const auto stop=g.world().pose();
  ticks(g,30);assert(samePos(stop,g.world().pose())&&!g.ui().walking);
  // Independently move into the first survey, from outside its window.
  const int beacon=kRegions[0].landmarks[0].xQ8;
  start(g,beacon-5*256);if(!g.ui().cleanView)g.physicalBoot();
  g.pointer(false,0,0);
  assert(g.campaign().nearby().kind==InteractionKind::None);
  g.pointer(true,160,132);g.pointer(true,160,66);
  int approach=0;for(;approach<260&&g.campaign().nearby().kind==InteractionKind::None;++approach)ticks(g,1);
  assert(approach<260&&g.campaign().nearby().kind==InteractionKind::Landmark&&g.campaign().nearby().index==0);
  g.pointer(false,160,66);assert(g.campaign().surveyCount(0)==0);
  tap(g,160,120);assert(g.campaign().surveyCount(0)==1&&g.ui().screen==Screen::Explore);
  assert(cleanTerrain(g)>0);ticks(g,150);assert(cleanTerrain(g)==0);
  Save s{};assert(g.save(s.data(),s.size())==s.size());
  const auto remembered=g.world().pose();
  auto next=std::make_unique<Game>();next->setFreeWalk(true);
  assert(next->initialize(s.data(),s.size()));tap(*next,160,163);
  assert(next->ui().screen==Screen::Explore&&samePos(remembered,next->world().pose()));
  assert(next->campaign().surveyCount(0)==1&&!next->ui().walking);
  Save restored{};assert(next->save(restored.data(),restored.size())==s.size()&&restored==s);
  // Traced hard border: reverse view and drive towards the original route start.
  start(g,kRouteStartQ8+2*256);if(!g.ui().cleanView)g.physicalBoot();
  aim(g,32768);
  g.pointer(true,160,132);g.pointer(true,160,70);
  unsigned blocked=0;
  for(unsigned i=0;i<210;++i){ticks(g,1);assert(g.world().pose().xQ8>=kRouteStartQ8);blocked+=g.world().blocked();}
  g.pointer(false,160,70);assert(blocked>20);
  std::printf("Clean View: %u moving terrain-exact frames; BOOT-held fence; survey reached in %d ticks and journal exact; %u blocked boundary ticks.\n",verified,approach,blocked);
}
