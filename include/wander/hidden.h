#pragma once
#include "wander/campaign.h"
#include "wander/routes.h"

namespace wander {
constexpr unsigned kMaxHiddenSites = 8;
enum class HiddenAction : uint8_t {
  Record, Keepsake, MeridianReceiver, DeltaSluice, DeltaWinch,
  RelayNear, RelayFar, RelayTest, CrossingDial, CrossingEnd,
  RainIntake, RainBypass, MillRepair, GardenRepair, RainwardEnd
};
struct HiddenSiteDef {
  const char* name;
  const char* text;
  uint8_t edge;
  int16_t xQ8;
  int16_t lateralQ8;
  HiddenAction action;
  bool optional;
};
struct HiddenReachDef {
  const HiddenSiteDef* sites;
  uint8_t siteCount;
  const char* goal;
  const char* solvedText;
};
extern const HiddenReachDef kHiddenReaches[kHiddenRegionCount];
const HiddenReachDef& hiddenReach(unsigned region);
const HiddenSiteDef* hiddenSite(unsigned region,unsigned site);
RoutePoint hiddenSitePoint(unsigned region,unsigned site);
bool validateHiddenContent();

// Save v3 validates these same authoritative invariants. Rendering consumes
// their outputs but never transitions progress.
uint16_t hiddenUnlockedMask(const Progress& progress);
uint16_t hiddenOpenEdges(const Progress& progress,unsigned region);
bool validateHiddenState(const Progress& progress);
Interaction hiddenNearby(const Progress& progress);
Event hiddenInteract(Progress& progress);
MechanismView hiddenMechanism(const Progress& progress);
Event hiddenChoose(Progress& progress,unsigned choice);
unsigned hiddenObjectiveSite(const Progress& progress);
uint8_t hiddenVisualState(const Progress& progress,unsigned region);
} // namespace wander
