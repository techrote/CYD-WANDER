// Explicit renderer/geometry fixtures. These do not award campaign progress.
// Ordinary post-ending controls are exercised in living_postending_test.
#include "wander/world.h"
#include "wander/living.h"
#include <array>
#include <cstdio>
#include <cstdlib>
using namespace wander;
namespace {
unsigned checks=0;
#define CHECK(e) do{++checks;if(!(e)){std::fprintf(stderr,"living_feedback:%d %s\n",__LINE__,#e);std::exit(1);}}while(false)
using Image=std::array<uint16_t,kWidth*kHeight>;
Progress fixture(unsigned r,unsigned intake,unsigned bypass,unsigned repairs=0){
  Progress p;p.region=uint8_t(r);p.livingStarted=true;p.rainIntake=uint8_t(intake);
  p.rainBypass=uint8_t(bypass);p.rainRepairs=uint8_t(repairs);p.routeEdge=0;p.xQ8=34*256;
  p.laneQ8=int16_t(routeSample(r,0,p.xQ8).yQ8-64*256);return p;
}
Image image(World& w,bool calm){w.prepare(nullptr,calm);Image out{};
  for(int y=0;y<kHeight;++y)w.renderSpan(0,y,kWidth,out.data()+y*kWidth);return out;}
int height(World& w,unsigned x,unsigned y,uint8_t* material=nullptr){
  uint8_t h=0,m=0;CHECK(w.terrainCell(x,y,h,m));if(material)*material=m;return h;}
void levels(){
  int reservoir[3]={};int dry=-1,through=-1,pooled=-1;
  for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b)for(unsigned repair=0;repair<4;++repair){
    auto p=fixture(14,a,b,repair);World crown;CHECK(crown.enter(14,kRegions[14].seed,p.xQ8,p.laneQ8,&p));
    const int level=height(crown,80,102);if(!b&&!repair)reservoir[a]=level;else CHECK(level==reservoir[a]);
    uint8_t water=0;height(crown,80,102,&water);CHECK(water==11);
    p=fixture(15,a,b,repair);World willow;CHECK(willow.enter(15,kRegions[15].seed,p.xQ8,p.laneQ8,&p));
    uint8_t receiver=0;const int h=height(willow,56,94,&receiver);
    int& category=!a?dry:a==b?through:pooled;
    if(category<0)category=h;else CHECK(category==h);
    CHECK(receiver==(a?11:6));
    uint8_t inlet=0;height(willow,28,61,&inlet);CHECK(inlet==(a?11:1));
    // Two repaired crossings retain their capped green posts through every
    // water diversion, including HOLD. Ordinary routes are tested separately.
    if(repair==3){
      uint8_t cap=0;height(crown,96,59,&cap);CHECK(cap==12);
      CHECK((livingOpenEdges(p,15)&((1u<<3)|(1u<<7)))==((1u<<3)|(1u<<7)));
    }
  }
  CHECK(reservoir[0]>reservoir[1]&&reservoir[1]>reservoir[2]);
  CHECK(dry<through&&through<pooled);
}
void frameZero(){
  for(unsigned region:{14u,15u}){
    const auto p=fixture(region,2,2);World calmFirst,liveFirst;
    CHECK(calmFirst.enter(region,kRegions[region].seed,p.xQ8,p.laneQ8,&p));
    CHECK(liveFirst.enter(region,kRegions[region].seed,p.xQ8,p.laneQ8,&p));
    const auto calm=image(calmFirst,true);
    // No tick or pose change occurs here. Calm and live zero share the
    // effective ambient key and must therefore share the exact image.
    CHECK(image(calmFirst,false)==image(liveFirst,false));
    CHECK(image(liveFirst,true)==calm);
    const auto pose=calmFirst.pose();
    for(unsigned n=0;n<120;++n){calmFirst.tick(0,0,1,2);CHECK(image(calmFirst,true)==calm);}
    const auto after=calmFirst.pose();
    CHECK(after.xQ8==pose.xQ8&&after.laneQ8==pose.laneQ8&&after.heading==pose.heading);
  }
}
}
int main(){levels();frameZero();std::printf("PASS Rainward feedback: %u checks; three reservoir levels, dry/through/pooled receiver, inlet truth table, permanent repair caps, frame-zero calm/live cache equivalence and calm hold\n",checks);}
