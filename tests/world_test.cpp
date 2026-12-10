#include "wander/world.h"
#include "wander/campaign.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <thread>

namespace {
unsigned checks=0;
#define CHECK(expr) do{++checks;if(!(expr)){std::cerr<<"FAIL world "<<__LINE__<<": "<<#expr<<'\n';std::exit(1);}}while(false)
using namespace wander;
using Image=std::array<uint16_t,320*240>;
class JoinedExecutor final:public visions::ComputeExecutor {
 public:unsigned calls=0;
 void forRows(unsigned rows,Function function,void* context) override {
   ++calls;
   std::thread worker([=]{function(context,0,rows/2);});
   function(context,rows/2,rows);worker.join();
 }
};
Image image(World& world,visions::ComputeExecutor* executor=nullptr){
 world.prepare(executor,true);Image result{};
 for(int y=0;y<240;++y)world.renderSpan(0,y,320,result.data()+y*320);
 return result;
}
uint64_t fingerprint(const Image& pixels){
 uint64_t hash=14695981039346656037ull;
 for(uint16_t p:pixels){hash^=p&255u;hash*=1099511628211ull;hash^=p>>8;hash*=1099511628211ull;}
 return hash;
}
void originalGoldens(){
 // Recorded before any world edit from e376edd at region seed, neutral lane,
 // zero discoveries, calm view. Actual RGB565 pixels, not renderer internals.
 constexpr uint64_t golden[6][4]={
  {0xea3f261d9bfbec3dull,0xbb6b8f7fca5cb0e3ull,0x85215d76d4782b4dull,0xb281f44828c7cb0dull},
  {0x3ada1dc8c426aab7ull,0x51dacfdb29f42a1bull,0x9468adc7bb61a417ull,0x0072aa61daa03741ull},
  {0xd5b15cebc9763f08ull,0xbbbf419429b9edfeull,0xc836f6aee2352e04ull,0x5d5d51c3b623bcdcull},
  {0x3ef3a4ff28f10b56ull,0x27698d0257b4d883ull,0x02dec218289707d30ull,0x72ebbf15c4e3f851ull},
  {0x4b60a0b6602c47c1ull,0x8c9563a27e4c5c98ull,0xbe3a8f948b68d50bull,0xd2064ee8dbee2725ull},
  {0xa913cfaebb486381ull,0xb0b5b69e511c9438ull,0x501f3f78049b406full,0x650ca48fcaeee872ull}
 };
 constexpr int positions[4]={24,45,70,89};
 for(unsigned r=0;r<6;++r)for(unsigned p=0;p<4;++p){
  World world;CHECK(world.enter(r,kRegions[r].seed,positions[p]*256,0));
  world.setProgress(0,false,false);
  const uint64_t actual=fingerprint(image(world));
  if(actual!=golden[r][p])std::cerr<<"Golden mismatch region "<<r<<" x "<<positions[p]<<" actual "<<std::hex<<actual<<std::dec<<'\n';
  CHECK(actual==golden[r][p]);
 }
}
void drive(World& world,int goalX,int goalLane){
 int previousLane=world.pose().laneQ8,velocity=0,direction=1;unsigned steps=0;
 for(;steps<6000;++steps){
  const auto pose=world.pose();const int dx=goalX-pose.xQ8,laneError=goalLane-pose.laneQ8;
  if(std::abs(dx)<=144&&std::abs(laneError)<=112)break;
  if(dx>192)direction=1;else if(dx<-192)direction=-1;
  const int correction=(laneError-velocity*28)*direction;
  world.tick(correction>28?1:correction<-28?-1:0,direction,1,2);
  const auto after=world.pose();velocity=after.laneQ8-previousLane;previousLane=after.laneQ8;
  CHECK(after.xQ8>=kRouteStartQ8&&after.xQ8<=kRouteEndQ8);
  CHECK(after.laneQ8>=-kMaxLaneQ8&&after.laneQ8<=kMaxLaneQ8);
 }
 if(steps>=6000)std::cerr<<"Unreachable region "<<world.region()<<" target "<<goalX<<','<<goalLane<<" at "<<world.pose().xQ8<<','<<world.pose().laneQ8<<'\n';
 CHECK(steps<6000);
}
void newRoutes(){
 std::array<uint64_t,4> hashes{};
 for(unsigned r=6;r<10;++r){
  const auto& def=kRegions[r];
  CHECK(std::strlen(def.name)<=24&&std::strlen(def.introduction)<=180);
  CHECK(std::strlen(def.relicName)<=24&&std::strlen(def.relicText)<=180);
  CHECK(std::strlen(def.beaconName)<=24&&std::strlen(def.beaconText)<=180);
  CHECK(def.preset==r-6&&def.seed!=0);
  World world;CHECK(world.enter(r,def.seed));CHECK(world.arenaUsed()==kWorldBytes);
  hashes[r-6]=fingerprint(image(world));
  for(const auto& site:def.landmarks){
   CHECK(std::strlen(site.name)<=24&&std::strlen(site.text)<=180);
   drive(world,site.xQ8,site.laneQ8);
  }
  drive(world,def.relicXQ8,def.relicLaneQ8);drive(world,def.beaconXQ8,0);
  drive(world,kRouteStartQ8,-kMaxLaneQ8);drive(world,kRouteEndQ8,kMaxLaneQ8);drive(world,kCampQ8,0);
  for(unsigned a=0;a<r-6;++a)CHECK(hashes[a]!=hashes[r-6]);
  CHECK(world.pose().eye>0);
 }
}
void renderContracts(){
 JoinedExecutor joined;
 for(unsigned r=0;r<10;++r){
  World world;CHECK(world.enter(r,kRegions[r].seed,45*256,0));world.setProgress(3,false,false);
  if(r>=6)world.setRestoration(uint8_t(r-5),r==7?6:1);
  const auto sequential=image(world);
  World parallel;CHECK(parallel.enter(r,kRegions[r].seed,45*256,0));parallel.setProgress(3,false,false);
  if(r>=6)parallel.setRestoration(uint8_t(r-5),r==7?6:1);
  const unsigned priorCalls=joined.calls;
  CHECK(image(parallel,&joined)==sequential);CHECK(joined.calls==priorCalls+1);
  for(int y=0;y<240;++y){
   std::array<uint16_t,322> split{};split.front()=0x5a5a;split.back()=0xa5a5;
   for(int x=0;x<320;){const int n=std::min(320-x,1+(x*7+y*11)%47);world.renderSpan(x,y,n,split.data()+1+x);x+=n;}
   CHECK(split.front()==0x5a5a&&split.back()==0xa5a5);
   CHECK(std::equal(split.begin()+1,split.end()-1,sequential.begin()+y*320));
  }
  std::array<uint16_t,4> guard={1,2,3,4},copy=guard;
  world.renderSpan(-1,0,2,guard.data());world.renderSpan(319,0,2,guard.data());world.renderSpan(0,240,1,guard.data());
  CHECK(guard==copy);
  for(unsigned n=0;n<240;++n)world.tick(0,0,1,2);
  CHECK(image(world)==sequential);
 }
}
void restoredViews(){
 for(unsigned r=6;r<10;++r){
  World world;CHECK(world.enter(r,kRegions[r].seed,68*256,0));world.setProgress(3,false,false);
  world.setRestoration(uint8_t(r-5),0);const auto before=image(world);
  const uint8_t state=r==7?6:r==8?3:1;
  world.setProgress(7,true,false);world.setRestoration(uint8_t(r-5),state);const auto after=image(world);
  CHECK(before!=after);
  World revisit;CHECK(revisit.enter(r,kRegions[r].seed,68*256,0));revisit.setProgress(7,true,false);revisit.setRestoration(uint8_t(r-5),state);
  CHECK(image(revisit)==after);
  revisit.setRestoration(uint8_t(r-5),255);CHECK(image(revisit)==after);
  revisit.setRestoration(0,0);CHECK(image(revisit)==after);
  world.setProgress(3,false,false);world.setRestoration(uint8_t(r-5),0);CHECK(image(world)==before);
 }
 CHECK(World::sceneObjectBytes()<=160);CHECK(sizeof(World)<=102400);
}
void isolatedMechanismViews(){
 // Hold survey/beacon lighting fixed: a changed image must come from the
 // mechanism itself. These are visual fixtures, not campaign-state witnesses.
 constexpr uint8_t states[4][4]={{0,1,0,0},{0,2,6,0},{0,1,2,3},{0,1,0,0}};
 constexpr unsigned counts[4]={2,3,4,2};
 for(unsigned r=6;r<10;++r){
  const int x=r==7?40*256:kRegions[r].landmarks[2].xQ8;
  World world;CHECK(world.enter(r,kRegions[r].seed,x,0));world.setProgress(3,false,false);
  world.setRestoration(uint8_t(r-5),0);auto previous=image(world);
  for(unsigned i=1;i<counts[r-6];++i){
   const auto state=states[r-6][i],oldState=states[r-6][i-1];
   world.setRestoration(uint8_t(r-5),state);const auto next=image(world);CHECK(next!=previous);
   World fresh;CHECK(fresh.enter(r,kRegions[r].seed,x,0));fresh.setProgress(3,false,false);
   fresh.setRestoration(uint8_t(r-5),state);CHECK(image(fresh)==next);
   world.setRestoration(uint8_t(r-5),oldState);CHECK(image(world)==previous);
   world.setRestoration(uint8_t(r-5),state);previous=next;
  }
 }
}
}
int main(){originalGoldens();newRoutes();renderContracts();restoredViews();isolatedMechanismViews();
 std::cout<<"PASS world: "<<checks<<" checks; 24 original RGB565 goldens, 4 authored routes, joined-worker pixel parity, guarded split spans, calm invariants and isolated reversible mechanisms\n";
}
