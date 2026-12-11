#include "wander/game.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace wander;
namespace {
void tick(Game& g,int n){for(int i=0;i<n;i++)g.advance(17);}
void tap(Game& g,int x,int y){g.pointer(true,x,y);g.pointer(false,x,y);}
void drag(Game& g,int dx){
 g.pointer(true,140,110);g.pointer(true,140+dx,110);g.pointer(false,140+dx,110);
}
void open(Game& g,bool experiment){
 assert(g.initialize());g.setRouteSteering(experiment);g.pointer(false,0,0);
 g.activate(UiAction::NewJourney);
 for(unsigned i=0;i<4&&g.ui().screen!=Screen::Explore;++i){g.key(Key::Enter,true);g.key(Key::Enter,false);}
 g.pointer(false,0,0);assert(g.ui().screen==Screen::Explore);
}
int deltaHeading(WorldPose p,WorldPose q){return int16_t(q.heading-p.heading);}
}
int main() {
 auto routed=std::make_unique<Game>();
 auto stock=std::make_unique<Game>();
 open(*routed,true);open(*stock,false);
 const auto initial=routed->world().pose();
 routed->pointer(true,50,110);routed->pointer(true,270,110);
 routed->pointer(true,50,110);routed->pointer(false,50,110);tick(*routed,15);
 assert(routed->world().pose().heading==initial.heading && !routed->ui().walking);
 for(int repetitions=0;repetitions<4;repetitions++){drag(*routed,58);tick(*routed,12);}
 const auto aimed=routed->world().pose();
 assert(aimed.xQ8==initial.xQ8&&aimed.laneQ8==initial.laneQ8);
 assert(deltaHeading(initial,aimed)==6400); // Physically constrained, not a 90-degree turn.
 tick(*routed,42);
 assert(routed->world().pose().heading==aimed.heading);
 drag(*stock,58);tick(*stock,42);
 assert(stock->world().pose().heading==initial.heading);
 tap(*routed,160,100);tap(*stock,160,100);
 tick(*routed,24);tick(*stock,24);
 const auto forward=routed->world().pose(),straight=stock->world().pose();
 assert(routed->ui().walking&&forward.xQ8>initial.xQ8&&forward.laneQ8>0);
 assert(straight.xQ8>forward.xQ8&&straight.laneQ8==0);
 tap(*routed,15,220);tick(*routed,10); // live direction toggle; no stop/restart
 const auto back=routed->world().pose();
 assert(routed->ui().walking&&routed->ui().reverse&&back.xQ8<forward.xQ8&&back.laneQ8<forward.laneQ8);
 // Small centre jitter must remain a STOP rather than a drag.
 routed->pointer(true,160,100);routed->pointer(true,163,102);
 routed->pointer(true,158,101);routed->pointer(false,159,100);tick(*routed,20);
 assert(!routed->ui().walking&&routed->world().pose().xQ8==back.xQ8&&routed->world().pose().heading==back.heading);
 // Menu transition must fence a queued but not yet consumed drag.
 drag(*routed,-75);routed->menu();routed->menu();routed->pointer(false,0,0);
 tick(*routed,25);const auto fenced=routed->world().pose();
 assert(!routed->ui().walking&&fenced.xQ8==back.xQ8&&fenced.heading==back.heading);
 std::array<uint8_t,kSaveSize> save{},resave{};
 assert(routed->save(save.data(),save.size())==save.size());
 assert(routed->initialize(save.data(),save.size()));
 assert(routed->save(resave.data(),resave.size())==resave.size()&&save==resave);
 routed->activate(UiAction::Continue);tick(*routed,25);
 const auto resumed=routed->world().pose();
 assert(!routed->ui().walking&&resumed.xQ8==fenced.xQ8&&resumed.laneQ8==fenced.laneQ8);
 assert(resumed.heading!=fenced.heading); // Transient facing never enters the journal.
 // Exercise the real graph/sweep, at an exact known fork, including gate authority.
 auto left=std::make_unique<World>();auto right=std::make_unique<World>();
 auto gated=std::make_unique<World>();
 Progress p{};p.region=10;
 const unsigned region=10;const int fork=36*256;
 const auto edges=allRouteEdges(region);
 assert(left->enter(region,42,fork,0,&p)&&right->enter(region,42,fork,0,&p)&&gated->enter(region,42,fork,0,&p));
 left->setHiddenProgress(edges,0,0);right->setHiddenProgress(edges,0,0);
 left->tick(0,0,1,3,true,-120);right->tick(0,0,1,3,true,120);
 left->tick(0,1,1,3,true);right->tick(0,1,1,3,true);
 const auto l=left->routePosition(),r=right->routePosition();
 assert(l.edge!=r.edge&&l.lateralQ8<0&&r.lateralQ8>0);
 gated->setHiddenProgress(uint16_t(edges&~(1u<<r.edge)),0,0);
 gated->tick(0,0,1,3,true,120);gated->tick(0,1,1,3,true);
 assert(gated->blocked()&&gated->routePosition().edge==p.routeEdge&&gated->pose().xQ8==fork);
 std::printf("PASS: retained yaw=%d, forward delta=(%d,%d), reverse delta=(%d,%d), routed fork left=%u right=%u, gate respected, exact journal restored, net-zero/flip/STOP passed, 90-degree course unsupported\n",
  deltaHeading(initial,aimed),forward.xQ8-initial.xQ8,forward.laneQ8,back.xQ8-forward.xQ8,
  back.laneQ8-forward.laneQ8,unsigned(l.edge),unsigned(r.edge));
}
