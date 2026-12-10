// Host-only matched-scene measurements. This does not model an LCD or ESP32 CPU.
#include "wander/campaign.h"
#include "wander/game.h"
#include "wander/ui.h"
#include "wander/world.h"
#include "visions/display/pipeline.h"
#if __has_include("wander/hidden.h")
#include "wander/hidden.h"
#define WANDER_PROFILE_HIDDEN 1
#endif
#if __has_include("wander/living.h")
#include "wander/living.h"
#define WANDER_PROFILE_LIVING 1
#endif
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using Clock=std::chrono::steady_clock;
uint64_t now(void*) {
  return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count());
}
double elapsed(uint64_t start){return double(now(nullptr)-start)/1000.0;}
double percentile(std::vector<double> values,unsigned percent){
  std::sort(values.begin(),values.end());return values[(values.size()-1)*percent/100];
}
void metric(const char* name,const std::vector<double>& values) {
  std::printf("\"%s\":{\"p50_us\":%.3f,\"p95_us\":%.3f,\"p99_us\":%.3f,\"max_us\":%.3f}",name,
    percentile(values,50),percentile(values,95),percentile(values,99),*std::max_element(values.begin(),values.end()));
}
class DiscardSink final:public visions::display::Sink {
 public:
  bool beginFrame()override{return !pending_;}
  bool submit(visions::display::Rect,uint16_t*)override{if(pending_)return false;pending_=true;return true;}
  bool wait()override{pending_=false;return true;}
  void endFrame()override{pending_=false;}
 private:bool pending_=false;
};
struct CompositeScene final:visions::Scene {
  const wander::World* world=nullptr;const wander::UiModel* ui=nullptr;
  const visions::SceneInfo& info()const override {static const visions::SceneInfo i={"profile","Profile","Host","","","",{"","",""},0,0};return i;}
  bool init(visions::Arena&,uint32_t,unsigned)override{return true;}
  void update(const visions::FrameContext&)override{}
  void renderSpan(int x,int y,int count,uint16_t* pixels,const visions::RenderContext&)const override{
    world->renderSpan(x,y,count,pixels);wander::drawSpan(*ui,x,y,count,pixels);
  }
  uint64_t stateHash()const override{return world->stateHash();}
};
// Optional member detection keeps one identical harness buildable against the
// six-reach baseline, whose World has no continuation restoration adapter.
template<class World> auto restoreScene(World& world,unsigned region,int)
  -> decltype(world.setRestoration(uint8_t{},uint8_t{}),bool{}) {
  const uint8_t state=region==7?6:region==8?3:1;
  world.setRestoration(uint8_t(region-5),state);return true;
}
template<class World> bool restoreScene(World&,unsigned,long){return false;}
bool hiddenScene(unsigned region) {
#ifdef WANDER_PROFILE_HIDDEN
  return wander::isHiddenRegion(region)
#ifdef WANDER_PROFILE_LIVING
    ||wander::isLivingRegion(region)
#endif
    ;
#else
  (void)region;return false;
#endif
}
bool enterScene(wander::World& world,unsigned region,uint32_t seed,int x,bool restored) {
#ifdef WANDER_PROFILE_HIDDEN
  if(hiddenScene(region)) {
    // Explicit renderer fixture, not a gameplay witness. Use the real graph
    // and the same bounded visual/open-edge adapter as the live controller.
    wander::Progress p;p.region=uint8_t(region);p.hiddenStarted=true;
    p.routeEdge=uint8_t(x==24*256?0:3);p.xQ8=int16_t(x);
#ifdef WANDER_PROFILE_LIVING
    if(wander::isLivingRegion(region)){
      p.livingStarted=true;p.routeEdge=uint8_t(x==24*256?0:region==14?3:2);
      p.rainIntake=uint8_t(restored?2:0);p.rainBypass=uint8_t(restored?2:0);p.rainRepairs=uint8_t(restored?3:0);
      if(restored)for(unsigned r=14;r<16;++r)p.livingFound[r-14]=uint16_t((1u<<wander::hiddenReach(r).siteCount)-1u);
    }
#endif
    p.laneQ8=int16_t(wander::routeSample(region,p.routeEdge,x).yQ8-64*256);
    if(restored) {
      p.hiddenSolvedMask=15;p.meridianBearing=1;p.deltaGate=1;
      p.worksRelayA=0;p.worksRelayB=1;p.crossingSetting=2;
      for(unsigned r=10;r<14;++r)p.hiddenFound[r-10]=uint16_t((1u<<wander::hiddenReach(r).siteCount)-1u);
    }
    return world.enter(region,seed,x,p.laneQ8,&p);
  }
#endif
  (void)restored;return world.enter(region,seed,x,0);
}
}
int main(int argc,char** argv) {
  const unsigned samples=argc>1?unsigned(std::clamp(std::atoi(argv[1]),16,1000)):64;
  wander::World world;
  std::array<uint16_t,320> row{};
  alignas(16) std::array<uint16_t,320*8> first{},second{};
  visions::display::Pipeline pipeline;visions::display::Config config;
  if(!pipeline.configure(config,first.data(),second.data(),first.size()))return 2;
  visions::display::SerialRows rows;DiscardSink sink;visions::Palette palette{};
  std::printf("{\"schema\":1,\"physical_device_tested\":false,\"timing_unit\":\"microseconds\",\"samples\":%u,\"quality\":\"reference terrain, stationary calm, 320x240\",\"game_bytes_including_arena\":%zu,\"world_bytes_including_arena\":%zu,\"campaign_bytes\":%zu,\"progress_bytes\":%zu,\"ui_model_bytes\":%zu,\"payload_bytes\":%zu,\"arena_bytes\":%u,\"strip_bytes\":%zu,\"scenes\":[",
    samples,sizeof(wander::Game),sizeof(wander::World),sizeof(wander::Campaign),sizeof(wander::Progress),sizeof(wander::UiModel),wander::kSaveSize,wander::kWorldBytes,(first.size()+second.size())*sizeof(uint16_t));
  bool comma=false;
  for(unsigned region=0;region<wander::kRegionCount;++region)
  for(unsigned restored=0;restored<(region>=6?2u:1u);++restored)for(int cell:{24,62}){
    const auto& definition=wander::regionDefinition(region);const uint64_t entry=now(nullptr);
    if(!enterScene(world,region,definition.seed,cell*256,restored!=0))return 3;
    const double generation=elapsed(entry);
    if(!hiddenScene(region))world.setProgress(restored?7:0,restored!=0,restored!=0);
    if(restored&&!hiddenScene(region)&&!restoreScene(world,region,0))return 6;
    wander::UiModel ui;ui.screen=wander::Screen::Explore;ui.region=uint8_t(region);ui.reducedMotion=true;
    ui.objective="Follow the path to the next instrument";ui.action="WALK / STOP";ui.actionDetail="Ahead: 12 m";
    CompositeScene composite;composite.world=&world;composite.ui=&ui;
    for(unsigned i=0;i<8;++i)world.prepare(nullptr,true);
    std::vector<double> projection,raster,overlay,strips,tick,movingProjection;
    for(auto* values:{&projection,&raster,&overlay,&strips,&tick,&movingProjection})values->reserve(samples);
    for(unsigned i=0;i<samples;++i){
      uint64_t start=now(nullptr);world.prepare(nullptr,true);projection.push_back(elapsed(start));
      start=now(nullptr);for(int y=0;y<240;++y)world.renderSpan(0,y,320,row.data());raster.push_back(elapsed(start));
      start=now(nullptr);for(int y=0;y<240;++y)wander::drawRow(ui,y,row.data());overlay.push_back(elapsed(start));
      visions::display::FrameStats stats;start=now(nullptr);
      if(!pipeline.present(composite,{palette,{},-1},sink,rows,stats))return 4;
      strips.push_back(elapsed(start));
    }
    uint64_t terrainHash=1469598103934665603ull,compositeHash=terrainHash;
    for(int y=0;y<240;++y){
      world.renderSpan(0,y,320,row.data());
      for(uint16_t pixel:row){terrainHash^=pixel;terrainHash*=1099511628211ull;}
      wander::drawRow(ui,y,row.data());
      for(uint16_t pixel:row){compositeHash^=pixel;compositeHash*=1099511628211ull;}
    }
    const uint64_t sceneHash=world.stateHash();
    const auto tickStartPose=world.pose();
    // World::tick takes steering, direction, speed and sensitivity. One call
    // is the same fixed simulation step used by Game; the leading 0 is neutral
    // steering, not an elapsed-time argument. Measure real forward movement.
    for(unsigned i=0;i<samples;++i){
      uint64_t start=now(nullptr);world.tick(0,1,1,2);tick.push_back(elapsed(start));
      // Do not confuse an unchanged-image preparation with rendering travel.
      // Each sample above advances the real camera before this projection.
      start=now(nullptr);world.prepare(nullptr,true);movingProjection.push_back(elapsed(start));
    }
    const auto tickEndPose=world.pose();
    if(tickEndPose.xQ8<=tickStartPose.xQ8){std::fprintf(stderr,"Profile moving tick did not advance: region=%u restored=%u x=%d\n",region,restored,tickStartPose.xQ8);return 5;}
    std::printf("%s{\"region\":%u,\"name\":\"%s\",\"seed\":%u,\"x_q8\":%d,\"lane_q8\":%d,\"scene_hash\":\"%016llx\",\"terrain_rgb565_hash\":\"%016llx\",\"terrain_ui_rgb565_hash\":\"%016llx\",\"generation_us\":%.3f,\"arena_used\":%zu,",
      comma?",":"",region,definition.name,unsigned(definition.seed),tickStartPose.xQ8,tickStartPose.laneQ8,(unsigned long long)sceneHash,(unsigned long long)terrainHash,(unsigned long long)compositeHash,generation,world.arenaUsed());comma=true;
    std::printf("\"restored\":%s,\"moving_tick_pose_delta_q8\":%d,",restored?"true":"false",tickEndPose.xQ8-tickStartPose.xQ8);
    metric("projection",projection);std::putchar(',');metric("terrain_rows",raster);std::putchar(',');metric("ui_overlay",overlay);std::putchar(',');metric("serial_strip_cpu_without_lcd",strips);std::putchar(',');metric("moving_world_tick",tick);std::putchar(',');metric("moving_projection",movingProjection);std::putchar('}');
  }
  std::puts("]}");return 0;
}
