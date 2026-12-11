// Renderer/geometry fixtures are explicitly separate from the ordinary-input
// campaign witnesses. All pairs share the exact camera, seed and quality.
#include "wander/world.h"
#include "wander/living.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <numeric>
#include <string>
#include <thread>

namespace {
using namespace wander;
using Image=std::array<uint16_t,kWidth*kHeight>;
unsigned checks=0,frames=0;
#define CHECK(e) do{++checks;if(!(e)){std::fprintf(stderr,"living_world:%d: %s\n",__LINE__,#e);std::exit(1);}}while(false)
class Joined final:public visions::ComputeExecutor {
 public:unsigned calls=0;
 void forRows(unsigned n,Function fn,void* c)override{
   ++calls;
   std::thread worker([=]{fn(c,0,n/2);});fn(c,n/2,n);worker.join();
 }
};
Image frame(World& world,visions::ComputeExecutor* worker=nullptr){
  world.prepare(worker,true);Image image{};
  for(int y=0;y<kHeight;++y)world.renderSpan(0,y,kWidth,image.data()+y*kWidth);
  ++frames;return image;
}
uint64_t hash(const Image& image){uint64_t h=14695981039346656037ull;for(auto p:image){h^=p&255;h*=1099511628211ull;h^=p>>8;h*=1099511628211ull;}return h;}
Progress fixture(unsigned region,unsigned intake,unsigned bypass,unsigned repairs,unsigned edge=0,int x=34){
  Progress p;p.region=uint8_t(region);p.livingStarted=true;p.rainIntake=uint8_t(intake);p.rainBypass=uint8_t(bypass);p.rainRepairs=uint8_t(repairs);
  p.routeEdge=uint8_t(edge);p.xQ8=int16_t(x*256);p.laneQ8=int16_t(routeSample(region,edge,p.xQ8).yQ8-64*256);return p;
}
void clearance(){
  for(unsigned r=14;r<16;++r)for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b)for(unsigned repairs=0;repairs<4;++repairs){
    const auto p=fixture(r,a,b,repairs);World world;CHECK(world.enter(r,kRegions[r].seed,p.xQ8,p.laneQ8,&p));
    const auto& g=*routeGraph(r);const auto open=livingOpenEdges(p,r);CHECK(world.arenaUsed()==kWorldBytes);
    for(unsigned e=0;e<g.edgeCount;++e)if(open&(1u<<e)){
      const auto& edge=g.edges[e];
      for(int x=g.nodes[edge.from].xQ8;x<=g.nodes[edge.to].xQ8;x+=64)
      for(int lateral:{-kRouteLateralLimitQ8,0,kRouteLateralLimitQ8}){
        const auto point=routeSample(r,e,x,lateral);uint8_t height=0,material=0;
        CHECK(world.terrainCell(unsigned(point.xQ8>>8),unsigned(point.yQ8>>8),height,material));
        if(height>64)std::fprintf(stderr,"blocked r=%u e=%u x=%d lat=%d a=%u b=%u repairs=%u h=%u\n",r,e,x,lateral,a,b,repairs,height);
        CHECK(height<=64);
      }
    }
  }
}
void travel(){
  for(unsigned r=14;r<16;++r){const auto& g=*routeGraph(r);
    for(unsigned e=0;e<g.edgeCount;++e)for(int lateral:{-kRouteLateralLimitQ8,0,kRouteLateralLimitQ8}){
      // Every edge is open with the source held and both catches repaired.
      auto p=fixture(r,0,0,3,e,g.nodes[g.edges[e].from].xQ8/256);p.xQ8+=16;p.routeLateralQ8=int16_t(lateral);
      World world;CHECK(world.enter(r,kRegions[r].seed,p.xQ8,p.laneQ8,&p));
      const int end=g.nodes[g.edges[e].to].xQ8-32,start=g.nodes[g.edges[e].from].xQ8+32;
      for(int direction:{1,-1}){unsigned steps=0;
        while((direction>0?world.routePosition().xQ8<end:world.routePosition().xQ8>start)&&steps++<2500){
          const auto before=world.pose();world.tick(0,direction,0,2);const auto after=world.pose();
          CHECK(!world.blocked()&&world.routePosition().edge==e);CHECK(direction*(after.xQ8-before.xQ8)>0);
          CHECK(std::abs(after.laneQ8-before.laneQ8)<160);
        }CHECK(steps<2500);
      }
    }
  }
}
void savePpm(const char* root,const std::string& name,const Image& image){
  if(!root)return;
  std::ofstream file(std::string(root)+"/"+name+".ppm",std::ios::binary);file<<"P6\n320 240\n255\n";
  for(auto pixel:image){const uint8_t rgb[]={uint8_t(((pixel>>11)&31)*255/31),uint8_t(((pixel>>5)&63)*255/63),uint8_t((pixel&31)*255/31)};file.write(reinterpret_cast<const char*>(rgb),3);}CHECK(bool(file));
}
void comparisons(const char* root){
  Joined worker;std::ofstream manifest;if(root){manifest.open(std::string(root)+"/world-manifest.csv");manifest<<"file,region,edge,x_q8,lane_q8,heading,intake,bypass,repairs,rgb565_fnv64,changed_pixels_from_hold,no_hud\n";}
  constexpr unsigned positions[][3]={{0,34,0},{1,49,0},{2,62,0},{4,84,0},{5,101,0},{0,34,50}};
  constexpr unsigned configurations[][3]={{0,0,0},{1,0,0},{1,1,0},{2,2,0},{0,0,3}};
  unsigned changingPairs=0;
  for(unsigned r=14;r<16;++r)for(const auto& position:positions){
    if(r==14&&(position[0]==2||position[0]==5))continue; // These close in a comparison state.
    Image reference{};WorldPose referencePose{};
    for(unsigned configuration=0;configuration<5;++configuration){const auto& c=configurations[configuration];
      auto p=fixture(r,c[0],c[1],c[2],position[0],int(position[1]));World world;
      CHECK(world.enter(r,kRegions[r].seed,p.xQ8,p.laneQ8,&p));
      for(unsigned n=0;n<position[2];++n)world.tick(1,0,1,2);
      const auto image=frame(world);
      World parallel;CHECK(parallel.enter(r,kRegions[r].seed,p.xQ8,p.laneQ8,&p));
      for(unsigned n=0;n<position[2];++n)parallel.tick(1,0,1,2);
      const unsigned priorCalls=worker.calls;
      CHECK(frame(parallel,&worker)==image);CHECK(worker.calls==priorCalls+1);
      const auto pose=world.pose();
      if(!configuration){reference=image;referencePose=pose;}
      CHECK(pose.xQ8==referencePose.xQ8&&pose.laneQ8==referencePose.laneQ8&&pose.eye==referencePose.eye&&pose.heading==referencePose.heading);
      const auto changed=unsigned(std::inner_product(image.begin(),image.end(),reference.begin(),0u,std::plus<unsigned>(),std::not_equal_to<uint16_t>()));
      if(configuration&&changed)++changingPairs;
      for(int y=0;y<kHeight;y+=3){std::array<uint16_t,kWidth+2> row{};row.front()=0x1234;row.back()=0xabcd;
        for(int x=0;x<kWidth;){const int n=std::min(kWidth-x,1+(x*11+y*7)%53);world.renderSpan(x,y,n,row.data()+x+1);x+=n;}
        CHECK(row.front()==0x1234&&row.back()==0xabcd&&std::equal(row.begin()+1,row.end()-1,image.begin()+y*kWidth));
      }
      for(unsigned n=0;n<120;++n)world.tick(position[2]?1:0,0,1,2);
      CHECK(frame(world)==image);
      // Regeneration after all other routes has exactly the same visible state.
      auto other=fixture(r,2,1,0);world.setHiddenProgress(livingOpenEdges(other,r),livingVisualState(other),0);
      world.setHiddenProgress(livingOpenEdges(p,r),livingVisualState(p),0);CHECK(frame(world)==image);
      const auto name="rainward-r"+std::to_string(r)+"-e"+std::to_string(position[0])+"-c"+std::to_string(configuration)+(position[2]?"-look-right":"");
      savePpm(root,name,image);if(root)manifest<<name<<".ppm,"<<r<<','<<position[0]<<','<<pose.xQ8<<','<<pose.laneQ8<<','<<pose.heading<<','<<c[0]<<','<<c[1]<<','<<c[2]<<','<<hash(image)<<','<<changed<<",true\n";
    }
  }
  CHECK(changingPairs>=18);if(root)CHECK(bool(manifest));
}
}
int main(int argc,char** argv){clearance();travel();comparisons(argc>1?argv[1]:nullptr);std::printf("PASS Rainward world: %u assertions, %u frames; all72 water/repair/region clearances, every edge forward/reverse, identical-pose HUD-free water comparisons, serial/joined worker equality, split-span guards, calm hold and regeneration\n",checks,frames);}
