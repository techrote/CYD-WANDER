#pragma once
#include "visions/scene.h"
#include "wander/routes.h"
#include <cstdint>

namespace wander {
struct Progress;
constexpr int kWidth=320, kHeight=240;
constexpr unsigned kWorldBytes=101376;
struct WorldPose { int xQ8=24*256, laneQ8=0, eye=0; uint16_t heading=0; };
struct ProjectedPoint { int x=0,y=0,depth=0; bool visible=false; };

// Owns exactly one original VISI0NS indexed terrain arena. Movement and
// projection are separate: catch-up simulation never rasterizes extra frames.
class World {
 public:
  World() = default;
  ~World();
  World(const World&)=delete;
  World& operator=(const World&)=delete;
  bool enter(unsigned region,uint32_t seed,int xQ8=24*256,int laneQ8=0,const Progress* progress=nullptr,bool freeWalk=false);
  void tick(int steer,int direction,unsigned speed,unsigned sensitivity,
            bool retainCourse=false,int dragX=0);
  void freeStep(int turnPixels,int throttlePercent,unsigned pace,unsigned sensitivity);
  void stopFreeWalk();
  int objectiveBearing(int xQ8,int laneQ8) const; // -1 left, 0 ahead, 1 right, 2 behind
  int objectiveRange(int xQ8,int laneQ8) const;
  int viewEye() const;
  void prepare(visions::ComputeExecutor* compute=nullptr,bool calm=false);
  void renderSpan(int x,int y,int count,uint16_t* pixels) const;
  WorldPose pose() const;
  ProjectedPoint projectPoint(int xQ8,int laneQ8,int elevation=0) const;
  void setProgress(uint8_t surveys,bool beacon,bool relic);
  // Visual response to authoritative campaign state; never changes progression.
  void setRestoration(uint8_t kind,uint8_t state);
  void setHiddenProgress(uint16_t openEdges,uint8_t visualState,uint16_t foundMask);
  RoutePosition routePosition() const;
  static size_t sceneObjectBytes();
#if !defined(ARDUINO)
  // Read-only authoring diagnostics. Never changes camera or campaign state.
  bool terrainCell(unsigned x,unsigned y,uint8_t& height,uint8_t& material) const;
  int routeCenterYQ8(int xQ8) const;
#endif
  bool ready() const { return scene_!=nullptr; }
  bool blocked() const { return blocked_; }
  unsigned region() const { return region_; }
  uint64_t stateHash() const;
  size_t arenaUsed() const { return arenaUsed_; }
 private:
  alignas(16) uint8_t arena_[kWorldBytes]{};
  visions::Scene* scene_=nullptr;
  visions::Palette palette_{};
  size_t arenaUsed_=0;
  unsigned region_=0;
  bool blocked_=false, lowView_=false;
  int freeVelocity_=0,freeRemainder_=0;
};
} // namespace wander
