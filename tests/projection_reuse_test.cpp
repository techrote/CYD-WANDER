// Matched rendering fixtures, not an ordinary-input gameplay witness. This
// harness also builds against the frozen uncached source for exact parity.
#define main retained_profile_main
#include "profile_runtime.cpp"
#undef main
#include <atomic>
#include <cstring>
#include <fstream>
#include <thread>

#ifndef WANDER_EXPECT_PROJECTION_REUSE
#define WANDER_EXPECT_PROJECTION_REUSE 1
#endif

namespace {
unsigned checks=0,samples=0;
#define CHECK(e) do{++checks;if(!(e)){std::fprintf(stderr,"projection-reuse:%d: %s\n",__LINE__,#e);std::exit(1);}}while(false)
class CountedJoined final:public visions::ComputeExecutor {
 public:
  unsigned calls=0;
  std::atomic<unsigned> active{0};
  void forRows(unsigned n,Function fn,void* context)override{
    ++calls;
    std::thread worker([&]{++active;fn(context,0,n/2);--active;});
    ++active;fn(context,n/2,n);--active;worker.join();
    CHECK(active.load()==0);
  }
};
uint64_t pixelHash(wander::World& world){
  uint64_t h=14695981039346656037ull;std::array<uint16_t,320> row{};
  for(int y=0;y<240;++y){world.renderSpan(0,y,320,row.data());for(auto p:row){
    h^=p&255;h*=1099511628211ull;h^=p>>8;h*=1099511628211ull;
  }}return h;
}
}
int main(int argc,char** argv){
  CHECK(argc<=2);std::ofstream output;
  if(argc==2){output.open(argv[1]);CHECK(bool(output));
    output<<"sample,region,phase,calm,x_q8,lane_q8,eye,heading,scene_hash,pixel_hash,projection_jobs\n";}
  for(unsigned region=0;region<wander::kRegionCount;++region){
    wander::World world;CountedJoined joined;
    CHECK(enterScene(world,region,wander::regionDefinition(region).seed,24*256,false));
    auto capture=[&](const char* phase,bool calm=true,bool repeat=false,bool requireWork=true){
      const unsigned before=joined.calls;world.prepare(&joined,calm);
      CHECK(joined.active.load()==0);const unsigned jobs=joined.calls-before;
      if(WANDER_EXPECT_PROJECTION_REUSE&&repeat)CHECK(jobs==0);
      else if(requireWork||!WANDER_EXPECT_PROJECTION_REUSE)CHECK(jobs==1);
      const auto p=world.pose();
      if(output.is_open())output<<samples<<','<<region<<','<<phase<<','<<calm<<','<<p.xQ8<<','<<p.laneQ8<<','<<p.eye<<','<<p.heading<<','<<world.stateHash()<<','<<pixelHash(world)<<','<<jobs<<'\n';
      ++samples;
    };
    capture("first");for(unsigned n=0;n<12;++n)capture("unchanged",true,true);
    for(unsigned n=0;n<32;++n){world.tick(0,1,n/11,2);capture("moving");}
    for(unsigned n=0;n<24;++n){world.tick(n<12?1:-1,0,1,n%5+1);capture("steering");}
    for(unsigned n=0;n<12;++n){world.tick(0,0,1,2);capture("ambient",false);}
    capture("calm-restored");capture("calm-repeated",true,true);
    if(region<10){
      for(unsigned found=0;found<8;++found){world.setProgress(uint8_t(found),found&1u,found&2u);
        capture("discovery");capture("discovery-held",true,true);}
      if(region>=6)for(unsigned state=0;state<12;++state){
        world.setRestoration(uint8_t(region-5),uint8_t(state));
        capture("mechanism",true,false,false);capture("mechanism-held",true,true);}
    }else{
      wander::Progress p;p.region=uint8_t(region);p.hiddenStarted=p.livingStarted=true;
      for(unsigned state=0;state<(region>=14?36u:12u);++state){
        p.hiddenSolvedMask=uint8_t(state&15u);p.meridianBearing=uint8_t(state%3);p.deltaGate=uint8_t(state%3);
        p.worksRelayA=uint8_t(state%3);p.worksRelayB=uint8_t((state/3)%3);p.crossingSetting=uint8_t(state%3);
        p.rainIntake=uint8_t(state%3);p.rainBypass=uint8_t((state/3)%3);p.rainRepairs=uint8_t(state/9);
        const auto found=uint16_t(state%2?0:((1u<<wander::hiddenReach(region).siteCount)-1u));
        world.setHiddenProgress(wander::hiddenOpenEdges(p,region),wander::hiddenVisualState(p,region),found);
        capture("network");capture("network-held",true,true);
      }
    }
    CHECK(enterScene(world,region,wander::regionDefinition(region).seed,62*256,true));
    capture("scene-reentry");capture("scene-reentry-held",true,true);
    for(unsigned n=0;n<16;++n){world.tick(0,-1,0,3);capture("reverse");}
  }
  if(output.is_open()){output.flush();CHECK(bool(output));}
  std::printf("PASS projection preparation: %u checks, %u samples; completed-image reuse=%u, fresh joined work on movement/steering/reverse/ambient/discovery/network/scene transitions; no LCD timing\n",checks,samples,unsigned(WANDER_EXPECT_PROJECTION_REUSE));
}
