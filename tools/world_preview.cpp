#include "wander/world.h"
#include "wander/campaign.h"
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
int main(int argc,char** argv){
 const fs::path directory=argc>1?fs::path(argv[1]):fs::path("build/world-preview");fs::create_directories(directory);
 std::ofstream manifest(directory/"manifest.csv");manifest<<"file,region,x_q8,lane_q8,restored,arena_bytes,scene_object_bytes,rgb565_fnv1a64,mechanism_kind,mechanism_state,survey_mask,beacon,relic\n";
 constexpr const char* names[]={"crystal","basalt","mycelial","cloudfall","obsidian","spectral","aether","foundry","verdant","observatory"};
 for(unsigned r=0;r<kRegionCount;++r){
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
 std::cout<<"Wrote actual shared World::renderSpan captures and read-only terrain route maps to "<<directory<<'\n';
}
