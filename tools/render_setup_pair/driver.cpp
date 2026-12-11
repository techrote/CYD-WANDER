#include "api.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <time.h>
#include <sched.h>
using Clock=std::chrono::steady_clock;
uint64_t wall(){return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count();}
uint64_t cpu(){timespec t{};if(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t))std::abort();return uint64_t(t.tv_sec)*1000000000ull+t.tv_nsec;}
#define REQUIRE(x) do{if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
bool equal(const Snapshot&a,const Snapshot&b){return a.x==b.x&&a.lane==b.lane&&a.eye==b.eye&&a.heading==b.heading&&a.state==b.state;}
uint64_t hash(const std::array<uint16_t,76800>&f){uint64_t h=14695981039346656037ull;for(auto p:f){h^=p&255;h*=1099511628211ull;h^=p>>8;h*=1099511628211ull;}return h;}
struct Item{Api api;void*handle=nullptr;char variant;};
int main(int argc,char**argv){
 REQUIRE(argc==3);std::string prefix=argv[1];unsigned core=std::strtoul(argv[2],nullptr,10);
 cpu_set_t available;CPU_ZERO(&available);REQUIRE(sched_getaffinity(0,sizeof(available),&available)==0&&CPU_ISSET(core,&available));cpu_set_t pin;CPU_ZERO(&pin);CPU_SET(core,&pin);REQUIRE(sched_setaffinity(0,sizeof(pin),&pin)==0);
 std::ofstream timing(prefix+"-timings.csv"),states(prefix+"-states.csv");REQUIRE(timing&&states);
 timing<<"fixture,region,restored,cell,phase,step,order,slot,variant,instance,wall_ns,thread_cpu_ns\n";
 states<<"fixture,region,restored,cell,phase,step,x_q8,lane_q8,eye,heading,state_hash,rgb565_hash\n";
 const Api a=API(old_),b=API(new_);std::array<Item,4>items{{{a,nullptr,'A'},{b,nullptr,'B'},{b,nullptr,'B'},{a,nullptr,'A'}}};
 std::array<std::array<uint16_t,76800>,4>frames{};uint64_t groups=0,pixelsCompared=0;unsigned fixture=0;
 for(auto&i:items){i.handle=i.api.create();REQUIRE(i.handle);}
 for(unsigned region=0;region<16;++region)for(unsigned restored=0;restored<(region>=6?2u:1u);++restored)for(int cell:{24,62}){
  for(auto&i:items){REQUIRE(i.api.enter(i.handle,region,cell,restored));i.api.prepare(i.handle);}
  for(unsigned phase=0;phase<5;++phase){
   const char*names[]={"entry","rows","forward_tick_projection_rows","steering_tick_projection_rows","reverse_tick_projection_rows"};
   const unsigned count=phase==0?16:32;
   for(unsigned step=0;step<count;++step){
    const Snapshot previous=items[0].api.snapshot(items[0].handle);
    const bool reverse=(fixture+step+phase)%2;const unsigned abba[4]={0,1,2,3},baab[4]={1,0,3,2};const unsigned*order=reverse?baab:abba;
    for(unsigned slot=0;slot<4;++slot){
     const unsigned j=order[slot];auto&i=items[j];const auto startCpu=cpu(),startWall=wall();
     if(!phase){REQUIRE(i.api.enter(i.handle,region,cell,restored));}
     else if(phase==1)i.api.pixels(i.handle,frames[j].data());
     else{i.api.tick(i.handle,phase==3?(step<16?1:-1):0,phase==2?1:phase==4?-1:0);i.api.prepare(i.handle);i.api.pixels(i.handle,frames[j].data());}
     const auto endWall=wall(),endCpu=cpu();
     timing<<fixture<<','<<region<<','<<restored<<','<<cell<<','<<names[phase]<<','<<step<<','<<(reverse?"BAAB":"ABBA")<<','<<slot<<','<<i.variant<<','<<j<<','<<endWall-startWall<<','<<endCpu-startCpu<<'\n';
    }
    if(!phase)for(auto&i:items)i.api.prepare(i.handle);
    const Snapshot pose=items[0].api.snapshot(items[0].handle);
    for(unsigned j=0;j<4;++j){REQUIRE(equal(pose,items[j].api.snapshot(items[j].handle)));if(phase==0)items[j].api.pixels(items[j].handle,frames[j].data());if(j)REQUIRE(std::memcmp(frames[0].data(),frames[j].data(),sizeof(frames[0]))==0);}
    if(phase==2||phase==4)REQUIRE(pose.x!=previous.x||pose.lane!=previous.lane);
    if(phase==3)REQUIRE(pose.heading!=previous.heading);
    states<<fixture<<','<<region<<','<<restored<<','<<cell<<','<<names[phase]<<','<<step<<','<<pose.x<<','<<pose.lane<<','<<pose.eye<<','<<pose.heading<<','<<pose.state<<','<<hash(frames[0])<<'\n';
    ++groups;pixelsCompared+=3*76800;
   }
  }
  ++fixture;
 }
 for(auto&i:items)i.api.destroy(i.handle);
 timing.flush();states.flush();REQUIRE(timing&&states);
 std::printf("{\"fixtures\":%u,\"quartets\":%llu,\"timed_calls\":%llu,\"matched_pixels_compared\":%llu,\"pose_state_pixel_mismatches\":0,\"pinned_cpu\":%u,\"physical_device_tested\":false}\n",fixture,(unsigned long long)groups,(unsigned long long)(groups*4),(unsigned long long)pixelsCompared,core);
}
