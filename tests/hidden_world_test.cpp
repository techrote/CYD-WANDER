#include "wander/world.h"
#include "wander/hidden.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <thread>

namespace {
using namespace wander;
unsigned checks=0;
#define CHECK(expr) do{++checks;if(!(expr)){std::cerr<<"FAIL hidden-world "<<__LINE__<<": "<<#expr<<'\n';std::exit(1);}}while(false)
using Image=std::array<uint16_t,320*240>;
class Joined final:public visions::ComputeExecutor {
 public:unsigned calls=0;
 void forRows(unsigned count,Function fn,void* context)override {
  ++calls;
  std::thread worker([=]{fn(context,0,count/2);});fn(context,count/2,count);worker.join();
 }
};
Image frame(World& world,visions::ComputeExecutor* executor=nullptr) {
 world.prepare(executor,true);Image image{};
 for(int y=0;y<240;++y)world.renderSpan(0,y,320,image.data()+y*320);
 return image;
}
uint64_t hash(const Image& image) {
 uint64_t result=14695981039346656037ull;
 for(uint16_t p:image){result^=p&255;result*=1099511628211ull;result^=p>>8;result*=1099511628211ull;}
 return result;
}
void farGoldens() {
 // Independent frozen predecessor receipt: 3254d833604b06a920aeffe15b0194da48108d91,
 // docs/continuation/gallery/world-manifest.csv. Do not re-record from this candidate.
 constexpr uint64_t expected[4][8]={
  {0x8d24a92bedada2a7ull,0x364b2d40407da820ull,0x299b5ff2f2259a41ull,0xee346d6e61ae798dull,0xf77ad8b840a5774bull,0xf600ed67799b591dull,0x8cef8428df3d930bull,0xd8eeb0c7771bfa40ull},
  {0x2e460a30dae2f8feull,0x387165bb916b725cull,0x991002ecea0eb8f3ull,0x531449ab303588c9ull,0xae0a3e5c57728e46ull,0x9866feac93c75111ull,0x7efd20f9f710804aull,0xe246084b92d21644ull},
  {0xafe2d304d11b24e8ull,0x3cd8a3cad8d2a034ull,0x30c95beec08599d3ull,0xa0f88f6d7ea3f5a6ull,0x292edcd01a2ebacull,0x75bc928d08729f7bull,0xe6004876c77e9698ull,0x56d0f492864d82e0ull},
  {0x13532abbdf234999ull,0xb3c4693209311041ull,0xaffc01e704fb2b7eull,0x5e1c6d6c789661c5ull,0x233c7863b41c541aull,0x560ba262fe1bf351ull,0x2355a2a70aab4fdaull,0x73f7b62fdc297541ull}
 };
 constexpr int poses[]={24,44,68,84};
 for(unsigned r=6;r<10;++r)for(unsigned p=0;p<4;++p)for(unsigned restored=0;restored<2;++restored) {
  World world;CHECK(world.enter(r,kRegions[r].seed,poses[p]*256));world.setProgress(restored?7:0,restored,false);
  world.setRestoration(uint8_t(r-5),restored?(r==7?6:r==8?3:1):0);
  const auto actual=hash(frame(world));
  if(actual!=expected[r-6][p*2+restored])std::cerr<<"Retained Far frame mismatch r="<<r<<" x="<<poses[p]<<" restored="<<restored<<" got="<<std::hex<<actual<<std::dec<<'\n';
  CHECK(actual==expected[r-6][p*2+restored]);
 }
}
Progress fixture(unsigned region,unsigned configuration,bool solved) {
 Progress p;p.hiddenStarted=true;p.region=uint8_t(region);p.hiddenSolvedMask=solved?15:0;
 if(region==10)p.meridianBearing=uint8_t(configuration);
 if(region==11)p.deltaGate=uint8_t(configuration);
 if(region==12){p.worksRelayA=uint8_t(configuration%3);p.worksRelayB=uint8_t(configuration/3);}
 if(region==13)p.crossingSetting=uint8_t(configuration);
 if(solved)p.hiddenFound[region-10]=uint16_t((1u<<hiddenReach(region).siteCount)-1u);
 return p;
}
void clearances() {
 CHECK(validateHiddenContent());
 for(unsigned r=10;r<14;++r) {
  const auto& graph=*routeGraph(r);
  for(unsigned configuration=0;configuration<(r==12?9u:3u);++configuration)for(unsigned latched=0;latched<2;++latched) {
   auto p=fixture(r,configuration,latched);World world;CHECK(world.enter(r,kRegions[r].seed,kCampQ8,0,&p));
   const auto open=hiddenOpenEdges(p,r);
   CHECK(world.arenaUsed()==kWorldBytes);
   for(unsigned e=0;e<graph.edgeCount;++e)if(open&(1u<<e)) {
    const auto& edge=graph.edges[e];
    for(int x=graph.nodes[edge.from].xQ8;x<=graph.nodes[edge.to].xQ8;x+=64)
      for(int lateral:{-kRouteLateralLimitQ8,0,kRouteLateralLimitQ8}) {
       const auto point=routeSample(r,e,x,lateral);uint8_t height=0,material=0;
       CHECK(world.terrainCell(unsigned(point.xQ8>>8),unsigned(point.yQ8>>8),height,material));
       // All open routes must remain comfortably lower than the least authored
       // camera eye. This inspects real mutated terrain, not the path function.
       if(height>64)std::cerr<<"Blocked open lane r="<<r<<" edge="<<e<<" x="<<x<<" side="<<lateral<<" h="<<unsigned(height)<<" configuration="<<configuration<<" latched="<<latched<<'\n';
       CHECK(height<=64);
      }
   }
   // Every interaction is physically on a defined route; required gates may
   // close the end, but cannot delete a clue or an instrument that opens them.
   for(unsigned i=0;i<hiddenReach(r).siteCount;++i) {
    const auto& site=*hiddenSite(r,i);
    if(site.action!=HiddenAction::CrossingEnd)CHECK(open&(1u<<site.edge));
   }
  }
 }
}
void walkEdges() {
 for(unsigned r=10;r<14;++r) {
  const auto& graph=*routeGraph(r);
  for(unsigned e=0;e<graph.edgeCount;++e)for(int lateral:{-kRouteLateralLimitQ8,0,kRouteLateralLimitQ8}) {
   auto p=fixture(r,r==12?3:r==13?2:1,true);
   p.routeEdge=uint8_t(e);p.routeLateralQ8=int16_t(lateral);
   const auto& edge=graph.edges[e];p.xQ8=int16_t(graph.nodes[edge.from].xQ8+16);
   World world;CHECK(world.enter(r,kRegions[r].seed,p.xQ8,0,&p));
   const int end=graph.nodes[edge.to].xQ8-32;
   unsigned steps=0;
   while(world.routePosition().xQ8<end&&steps++<2000) {
    const auto before=world.pose();world.tick(0,1,0,2);const auto after=world.pose();
    CHECK(!world.blocked());CHECK(after.xQ8>before.xQ8);CHECK(world.routePosition().edge==e);
    CHECK(std::abs(after.laneQ8-before.laneQ8)<160); // Smooth even on cross-yard bends.
   }
   CHECK(steps<2000);
   const int start=graph.nodes[edge.from].xQ8+32;steps=0;
   while(world.routePosition().xQ8>start&&steps++<2000) {
    const auto before=world.pose();world.tick(0,-1,0,2);const auto after=world.pose();
    CHECK(!world.blocked());CHECK(after.xQ8<before.xQ8);CHECK(world.routePosition().edge==e);
   }
   CHECK(steps<2000);
  }
 }
}
unsigned signalCells(const World& world) {
 unsigned count=0;for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x) {
  uint8_t height=0,material=0;CHECK(world.terrainCell(x,y,height,material));
  count+=material==11;
 }
 return count;
}
void relayObservationMatchesTerrain() {
 auto p=fixture(12,0,false);World world;CHECK(world.enter(12,kRegions[12].seed,kCampQ8,0,&p));
 const auto dark=signalCells(world);CHECK(dark==0);
 p.hiddenFound[2]=1;world.setHiddenProgress(hiddenOpenEdges(p,12),hiddenVisualState(p,12),p.hiddenFound[2]);
 const auto first=signalCells(world);CHECK(first>dark);
 p.hiddenFound[2]=3;world.setHiddenProgress(hiddenOpenEdges(p,12),hiddenVisualState(p,12),p.hiddenFound[2]);
 CHECK(signalCells(world)==first); // Far SKY has been inspected, but cannot connect HOME.
 p.worksRelayB=1;world.setHiddenProgress(hiddenOpenEdges(p,12),hiddenVisualState(p,12),p.hiddenFound[2]);
 CHECK(signalCells(world)>first);
 p.worksRelayA=2;world.setHiddenProgress(hiddenOpenEdges(p,12),hiddenVisualState(p,12),p.hiddenFound[2]);
 CHECK(signalCells(world)==dark);
}
void rendererContracts() {
 Joined joined;
 for(unsigned r=10;r<14;++r) {
  auto p=fixture(r,0,false);p.routeEdge=0;p.xQ8=34*256;
  World world;CHECK(world.enter(r,kRegions[r].seed,p.xQ8,0,&p));const auto initial=frame(world);
  World parallel;CHECK(parallel.enter(r,kRegions[r].seed,p.xQ8,0,&p));
  const unsigned priorCalls=joined.calls;
  CHECK(frame(parallel,&joined)==initial);CHECK(joined.calls==priorCalls+1);
  for(int y=0;y<240;++y) {
   std::array<uint16_t,322> split{};split.front()=0x5a5a;split.back()=0xa5a5;
   for(int x=0;x<320;) {const int n=std::min(320-x,1+(x*11+y*7)%53);world.renderSpan(x,y,n,split.data()+1+x);x+=n;}
   CHECK(split.front()==0x5a5a&&split.back()==0xa5a5);
   CHECK(std::equal(split.begin()+1,split.end()-1,initial.begin()+y*320));
  }
  for(unsigned i=0;i<240;++i)world.tick(0,0,1,2);
  CHECK(frame(world)==initial);
  auto restored=fixture(r,r==12?3:r==13?2:1,true);
  const auto open=hiddenOpenEdges(restored,r);const auto state=hiddenVisualState(restored,r);
  world.setHiddenProgress(open,state,restored.hiddenFound[r-10]);const auto after=frame(world);
  CHECK(after!=initial);
  World revisit;restored.routeEdge=0;restored.xQ8=34*256;
  CHECK(revisit.enter(r,kRegions[r].seed,restored.xQ8,0,&restored));CHECK(frame(revisit)==after);
  world.setHiddenProgress(hiddenOpenEdges(p,r),hiddenVisualState(p,r),0);CHECK(frame(world)==initial);
 }
 CHECK(World::sceneObjectBytes()<=128);CHECK(sizeof(World)<=102400);
}
}
int main(){farGoldens();clearances();walkEdges();relayObservationMatchesTerrain();rendererContracts();
 std::cout<<"PASS hidden-world: "<<checks<<" checks; 32 retained Far RGB565 receipts, every open graph/lane/configuration clearance, gentle forward/reverse edge travel, 4 worker/span/calm/restoration contracts\n";
}
