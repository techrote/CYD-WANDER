#pragma once
#include "wander/campaign.h"
#include "wander/ui.h"
#include "wander/world.h"
#include <cstddef>
#include <cstdint>

namespace wander {
enum class Key : uint8_t { Forward, Backward, Left, Right, Interact, Menu, Atlas, Journal, Help, Enter, Reverse, Save, LocalMap, Count };

// The device, browser and automated route witness all drive this same owner.
// Drawing is pure; only this controller may change camera, menus or progress.
class Game {
 public:
  // Explicit invalid payloads or scene allocation failure preserve the live
  // campaign, world, input and UI. A successful load opens the title screen.
  bool initialize(const uint8_t* save=nullptr,size_t size=0);
  void advance(uint32_t elapsedMs);
  // Experimental control; normal builds leave this off. Not journal state.
  void setRouteSteering(bool enabled);
  void setFreeWalk(bool enabled);
  void pointer(bool down,int x,int y,bool valid=true);
  void key(Key key,bool down);
  void cancelInput();
  void menu();
  void physicalBoot();
  void activate(UiAction action);
  void prepareFrame(visions::ComputeExecutor* compute=nullptr);
  void renderSpan(int x,int y,int count,uint16_t* output) const;
  bool needsSave() const { return savePending_; }
  size_t save(uint8_t* output,size_t capacity) const { return campaign_.serialize(output,capacity); }
  void saved(bool success);
  const Campaign& campaign() const { return campaign_; }
  const World& world() const { return world_; }
  const UiModel& ui() const { return ui_; }
  bool ready() const { return world_.ready(); }
  uint32_t simulationTicks() const { return ticks_; }
 private:
  Campaign campaign_;
  World world_;
  UiModel ui_;
  Screen screen_=Screen::Title,returnScreen_=Screen::Pause,mapReturnScreen_=Screen::Explore;
  bool keys_[static_cast<unsigned>(Key::Count)]{};
  bool blockedKeys_[static_cast<unsigned>(Key::Count)]{};
  bool hasSave_=false,savePending_=false,saveFailed_=false,endingContinuation_=false,endingHidden_=false,endingLiving_=false;
  bool walking_=false,reverse_=false,pressed_=false,needsRelease_=false,dragged_=false;
  int pressX_=0,pressY_=0,touchSteer_=0;
  bool routeSteering_=false, freeWalk_=false, cleanView_=false;
  int freeTurn_=0,freeDrive_=0;
  bool activeFreeWalk() const {return freeWalk_&&supportsFreeWalk(campaign_.currentRegion());}
  int lastDragX_=0,queuedDragX_=0,contactDragX_=0;
  UiAction pressedAction_=UiAction::None;
  uint32_t accumulator_=0,ticks_=0,clockMs_=0,saveClockMs_=0,noticeUntil_=0;
  uint8_t selectedRegion_=0,journalPage_=0,settingsPage_=0,atlasPage_=0,selectedChoice_=0;
  const char* messageTitle_="";
  const char* messageBody_="";
  const char* notice_="";
  const char* mechanismFeedback_="";
  char cleanNotice_[80]{};
  char actionText_[32]{},detailText_[100]{},journalTitle_[64]{},journalBody_[640]{};
  struct PhysicalLight { ProjectedPoint point; uint8_t kind=0; bool lit=false; };
  PhysicalLight lights_[8]{};
  unsigned lightCount_=0;
  ProjectedPoint objectivePoint_{};
  void changeScreen(Screen screen);
  void newJourney();
  void travel(unsigned region);
  void interact();
  void syncUi();
  void buildJournal();
  void showNotice(const char* text,uint32_t duration=4000);
  void prepareMarkers();
  void markers(int x,int y,int count,uint16_t* output) const;
};
} // namespace wander
