#include "api.h"
#include "wander/world.h"
#include "wander/campaign.h"
#include "wander/hidden.h"
#include "wander/living.h"
#define JOIN2(a,b) a##b
#define JOIN(a,b) JOIN2(a,b)
#define F(name) JOIN(BENCH_PREFIX,name)
namespace {wander::World& as(void*p){return *static_cast<wander::World*>(p);}}
extern "C" void* F(create)(){return new wander::World;}
extern "C" void F(destroy)(void*p){delete static_cast<wander::World*>(p);}
extern "C" bool F(enter)(void*handle,unsigned region,int cell,bool restored){
 auto&w=as(handle);bool ok=false;
 if(wander::isHiddenRegion(region)||wander::isLivingRegion(region)){
  wander::Progress p;p.region=uint8_t(region);p.hiddenStarted=true;p.routeEdge=uint8_t(cell==24?0:3);p.xQ8=int16_t(cell*256);
  if(wander::isLivingRegion(region)){
   p.livingStarted=true;p.routeEdge=uint8_t(cell==24?0:region==14?3:2);p.rainIntake=uint8_t(restored?2:0);p.rainBypass=uint8_t(restored?2:0);p.rainRepairs=uint8_t(restored?3:0);
   if(restored)for(unsigned r=14;r<16;++r)p.livingFound[r-14]=uint16_t((1u<<wander::hiddenReach(r).siteCount)-1u);
  }
  p.laneQ8=int16_t(wander::routeSample(region,p.routeEdge,cell*256).yQ8-64*256);
  if(restored){p.hiddenSolvedMask=15;p.meridianBearing=1;p.deltaGate=1;p.worksRelayA=0;p.worksRelayB=1;p.crossingSetting=2;for(unsigned r=10;r<14;++r)p.hiddenFound[r-10]=uint16_t((1u<<wander::hiddenReach(r).siteCount)-1u);}
  ok=w.enter(region,wander::regionDefinition(region).seed,cell*256,p.laneQ8,&p);
 }else{
  ok=w.enter(region,wander::regionDefinition(region).seed,cell*256,0);w.setProgress(restored?7:0,restored,restored);
  if(restored)w.setRestoration(uint8_t(region-5),uint8_t(region==7?6:region==8?3:1));
 }
 return ok;
}
extern "C" void F(tick)(void*p,int steer,int direction){as(p).tick(steer,direction,1,2);}
extern "C" void F(prepare)(void*p){as(p).prepare(nullptr,true);}
extern "C" Snapshot F(snapshot)(void*p){const auto q=as(p).pose();return {q.xQ8,q.laneQ8,q.eye,q.heading,as(p).stateHash()};}
extern "C" void F(pixels)(void*p,uint16_t*data){for(int y=0;y<240;++y)as(p).renderSpan(0,y,320,data+y*320);}
