#include "wander/world.h"
#include "wander/campaign.h"
#include "wander/hidden.h"
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
namespace fs=std::filesystem;
using namespace wander;
void pixel(std::ofstream& file,uint16_t p){
 const unsigned char rgb[3]={uint8_t(((p>>11)&31u)*255u/31u),uint8_t(((p>>5)&63u)*255u/63u),uint8_t((p&31u)*255u/31u)};
 file.write(reinterpret_cast<const char*>(rgb),3);
}
uint64_t capture(World& world,const fs::path& path){
 world.prepare(nullptr,true);std::ofstream file(path,std::ios::binary);assert(file);file<<"P6\n320 240\n255\n";
 uint64_t hash=14695981039346656037ull;std::array<uint16_t,320> row{};
 for(int y=0;y<240;++y){world.renderSpan(0,y,320,row.data());for(uint16_t p:row){pixel(file,p);hash^=p&255;hash*=1099511628211ull;hash^=p>>8;hash*=1099511628211ull;}}
 return hash;
}
void map(World& world,const RegionDef& region,const fs::path& path){
 std::ofstream file(path,std::ios::binary);assert(file);file<<"P6\n128 128\n255\n";
 for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){
  uint8_t height=0,material=0;assert(world.terrainCell(x,y,height,material));
  uint16_t color=visions::rgb565(height/2,height/2+20,height/2+30);
  const int route=world.routeCenterYQ8(int(x)*256)/256;
  if(x>=20&&x<=98&&std::abs(int(y)-route)<=3)color=visions::rgb565(100,157,147);
  for(const auto& site:region.landmarks){const int sx=site.xQ8/256,sy=world.routeCenterYQ8(site.xQ8)/256+site.laneQ8/256;
   if(std::abs(int(x)-sx)<=1&&std::abs(int(y)-sy)<=1)color=visions::rgb565(245,205,105);}
  const int rx=region.relicXQ8/256,ry=world.routeCenterYQ8(region.relicXQ8)/256+region.relicLaneQ8/256;
  if(std::abs(int(x)-rx)<=1&&std::abs(int(y)-ry)<=1)color=visions::rgb565(168,240,215);
  if(std::abs(int(x)-region.beaconXQ8/256)<=1&&std::abs(int(y)-world.routeCenterYQ8(region.beaconXQ8)/256)<=1)color=visions::rgb565(238,240,255);
  pixel(file,color);
 }
}

Progress hiddenFixture(unsigned region,unsigned edge,int x,unsigned phase) {
 Progress p;p.region=uint8_t(region);p.routeEdge=uint8_t(edge);p.xQ8=int16_t(x*256);
 p.hiddenStarted=true;p.hiddenSolvedMask=phase==2?15:0;
 p.meridianBearing=phase?1:0;p.deltaGate=phase?1:0;
 p.worksRelayA=0;p.worksRelayB=phase?1:0;p.crossingSetting=phase?2:0;
 if(phase==1)p.hiddenFound[region-10]=region==10?5:3;
 if(phase==2)for(unsigned i=0;i<4;++i)p.hiddenFound[i]=uint16_t((1u<<kHiddenReaches[i].siteCount)-1u);
 return p;
}
void hiddenMap(World& world,unsigned region,const Progress& state,const fs::path& path) {
 std::ofstream file(path,std::ios::binary);assert(file);file<<"P6\n128 128\n255\n";
 const auto& graph=*routeGraph(region);const auto& reach=hiddenReach(region);const auto open=hiddenOpenEdges(state,region);
 for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x) {
  uint8_t height=0,mat=0;assert(world.terrainCell(x,y,height,mat));
  uint16_t color=visions::rgb565(height/2,height/2+17,height/2+24);
  if(mat==5||mat==11)color=visions::rgb565(35,103,132);
  for(unsigned e=0;e<graph.edgeCount;++e) {
   const auto& edge=graph.edges[e];const int first=graph.nodes[edge.from].xQ8/256,last=graph.nodes[edge.to].xQ8/256;
   if(int(x)<first||int(x)>last)continue;
   const auto point=routeSample(region,e,int(x)*256);
   if(std::abs(int(y)*256-point.yQ8)<400) {
    if(open&(1u<<e))color=visions::rgb565(151,190,172);
    else if((x/2)&1)color=visions::rgb565(231,164,108);
   }
  }
  for(unsigned n=0;n<graph.nodeCount;++n) {
   const auto& node=graph.nodes[n];if(std::abs(int(x)-node.xQ8/256)<=1&&std::abs(int(y)-node.yQ8/256)<=1)color=visions::rgb565(229,234,239);
  }
  for(unsigned i=0;i<reach.siteCount;++i) {
   const auto point=hiddenSitePoint(region,i);
   if(std::abs(int(x)-point.xQ8/256)<=1&&std::abs(int(y)-point.yQ8/256)<=1)
    color=reach.sites[i].optional?visions::rgb565(141,232,218):visions::rgb565(247,206,120);
  }
  pixel(file,color);
 }
}
void hiddenPreviews(const fs::path& directory) {
 std::ofstream manifest(directory/"hidden-manifest.csv");
 manifest<<"file,region,edge,x_q8,y_q8,lateral_q8,heading,phase,open_edges,visual_state,found_mask,arena_bytes,scene_object_bytes,rgb565_fnv1a64\n";
 constexpr const char* names[]={"meridian","delta","works","crossing"};
 for(unsigned region=10;region<14;++region) {
  const auto& reach=hiddenReach(region);
  struct Pose{const char* name;unsigned edge;int x;};
  const Pose poses[]={{"entry",0,24},{"fork",0,34},{"upper",1,48},{"lower",2,49},
    {"spur",6,66},{"join",4,region<12?74:83},{"goal",5,region<12?90:98}};
  for(const auto& pose:poses)for(unsigned phase=0;phase<=2;++phase) {
   if(region==13&&pose.edge==5&&phase==0)continue; // Closed crossing cannot be entered.
   auto p=hiddenFixture(region,pose.edge,pose.x,phase);
   if(region==13&&pose.edge==5)p.hiddenSolvedMask|=8;
   const auto open=hiddenOpenEdges(p,region);assert(routePositionValid(region,{p.xQ8,0,uint8_t(pose.edge)},open));
   World world;assert(world.enter(region,kRegions[region].seed,p.xQ8,0,&p));
   const auto name=std::string(names[region-10])+"-"+pose.name+"-"+(phase==0?"waiting":phase==1?"configured":"restored")+".ppm";
   const auto hash=capture(world,directory/name);const auto actual=world.pose();
   manifest<<name<<','<<region<<','<<pose.edge<<','<<actual.xQ8<<','<<actual.laneQ8+64*256<<",0,"<<actual.heading<<','<<phase<<','<<open<<','<<unsigned(hiddenVisualState(p,region))<<','<<p.hiddenFound[region-10]<<','<<world.arenaUsed()<<','<<World::sceneObjectBytes()<<','<<std::hex<<hash<<std::dec<<'\n';
   if(pose.edge==0&&pose.x==24&&phase!=1)hiddenMap(world,region,p,directory/(std::string(names[region-10])+"-map-"+(phase?"open":"waiting")+".ppm"));
  }
  std::ofstream inspect(directory/(std::string(names[region-10])+"-graph.tsv"));
  inspect<<"kind\tid\tx_q8\ty_q8\tname\tdetail\n";
  const auto& graph=*routeGraph(region);
  for(unsigned n=0;n<graph.nodeCount;++n)inspect<<"node\t"<<n<<'\t'<<graph.nodes[n].xQ8<<'\t'<<graph.nodes[n].yQ8<<'\t'<<graph.nodes[n].name<<"\t\n";
  for(unsigned e=0;e<graph.edgeCount;++e)inspect<<"edge\t"<<e<<"\t\t\t"<<graph.edges[e].name<<"\t"<<unsigned(graph.edges[e].from)<<" -> "<<unsigned(graph.edges[e].to)<<"; gate="<<unsigned(graph.edges[e].gate)<<'\n';
  for(unsigned i=0;i<reach.siteCount;++i) {const auto point=hiddenSitePoint(region,i);const auto& site=reach.sites[i];
   inspect<<"site\t"<<i<<'\t'<<point.xQ8<<'\t'<<point.yQ8<<'\t'<<site.name<<"\tedge="<<unsigned(site.edge)<<"; optional="<<site.optional<<"; "<<site.text<<'\n';}
 }
}
int main(int argc,char** argv){
 const fs::path directory=argc>1?fs::path(argv[1]):fs::path("build/world-preview");fs::create_directories(directory);
 if(argc>2&&std::string(argv[2])=="hidden"){hiddenPreviews(directory);return 0;}
 std::ofstream manifest(directory/"manifest.csv");manifest<<"file,region,x_q8,lane_q8,restored,arena_bytes,scene_object_bytes,rgb565_fnv1a64,mechanism_kind,mechanism_state,survey_mask,beacon,relic\n";
 constexpr const char* names[]={"crystal","basalt","mycelial","cloudfall","obsidian","spectral","aether","foundry","verdant","observatory"};
 for(unsigned r=0;r<10;++r){
  for(int x:{24,44,68,84})for(unsigned restored=0;restored<2;++restored){
   World world;assert(world.enter(r,kRegions[r].seed,x*256,0));world.setProgress(restored?7:0,restored, false);
   if(r>=6)world.setRestoration(uint8_t(r-5),restored?(r==7?6:r==8?3:1):0);
   const auto name=std::string(names[r])+"-"+std::to_string(x)+(restored?"-restored":"-waiting")+".ppm";
   const auto hash=capture(world,directory/name);
   manifest<<name<<','<<r<<','<<x*256<<",0,"<<restored<<','<<world.arenaUsed()<<','<<World::sceneObjectBytes()<<','<<std::hex<<hash<<std::dec
    <<','<<(r<6?0:r-5)<<','<<(r<6||!restored?0:r==7?6:r==8?3:1)<<','<<(restored?7:0)<<','<<restored<<",0\n";
   if(x==24&&!restored)map(world,kRegions[r],directory/(std::string(names[r])+"-route.ppm"));
  }
 }
 // Hold survey/beacon lighting fixed to isolate three intermediate responses.
 // These are rendering fixtures, deliberately separate from campaign witnesses.
 for(unsigned r:{7u,8u})for(unsigned phase=0;phase<(r==7?3u:4u);++phase) {
  const int position=r==7?40:75;
  World world;assert(world.enter(r,kRegions[r].seed,position*256,0));world.setProgress(3,false,false);
  const uint8_t state=r==7?(phase==0?0:phase==1?2:6):uint8_t(phase);
  world.setRestoration(uint8_t(r-5),state);
  const auto name=std::string(names[r])+"-state-"+std::to_string(state)+".ppm";
  const auto hash=capture(world,directory/name);
  manifest<<name<<','<<r<<','<<position*256<<",0,0,"<<world.arenaUsed()<<','<<World::sceneObjectBytes()<<','<<std::hex<<hash<<std::dec
   <<','<<(r-5)<<','<<unsigned(state)<<",3,0,0\n";
 }
 hiddenPreviews(directory);
 std::cout<<"Wrote actual shared World::renderSpan captures and read-only terrain route maps to "<<directory<<'\n';
}
