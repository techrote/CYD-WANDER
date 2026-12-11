#pragma once

#include <cstddef>
#include <cstdint>
#include "wander/routes.h"

namespace wander {

constexpr unsigned kOriginalRegionCount = 6;
constexpr unsigned kContinuationRegionCount = 4;
constexpr unsigned kRegionCount = kLivingFirstRegion + kLivingRegionCount;
constexpr unsigned kLandmarksPerRegion = 3;
constexpr unsigned kAllRegions = (1u << kRegionCount) - 1u;
constexpr unsigned kAllOriginalRegions = (1u << kOriginalRegionCount) - 1u;
constexpr unsigned kAllContinuationRegions = ((1u << kContinuationRegionCount) - 1u) << kOriginalRegionCount;
constexpr unsigned kAllHiddenRegions = ((1u << kHiddenRegionCount) - 1u) << kHiddenFirstRegion;
constexpr unsigned kAllLivingRegions = ((1u << kLivingRegionCount) - 1u) << kLivingFirstRegion;
constexpr int kRouteStartQ8 = 20 * 256;
constexpr int kCampQ8 = 24 * 256;
constexpr int kRouteEndQ8 = 98 * 256;
constexpr int kMaxLaneQ8 = 3 * 256;
// Experimental wide roaming is limited to the original terrain reaches.
// A v4 roaming pose is understood by the opt-in firmware; older firmware
// can be restored together with the exported pre-test journal.
constexpr int kFreeLaneQ8 = 12 * 256;
constexpr bool supportsFreeWalk(unsigned region){return region<kOriginalRegionCount;}
constexpr uint32_t kDefaultJourneySeed = 0x4c414e54u;
constexpr size_t kLegacySaveSize = 80;
constexpr size_t kFarSaveSize = 128;
constexpr size_t kHiddenSaveSize = 160;
constexpr size_t kSaveSize = 176;
constexpr unsigned kSaveVersion = 4;

struct LandmarkDef {
  const char* name;
  const char* text;
  int16_t xQ8;
  int16_t laneQ8;
};

struct RegionDef {
  const char* name;
  const char* subtitle;
  const char* sceneId;
  uint8_t preset;
  uint8_t palette;
  uint32_t seed;
  uint16_t accent; // RGB565; intended for interface ornaments.
  const char* introduction;
  const char* beaconName;
  const char* beaconText;
  const char* relicName;
  const char* relicText;
  LandmarkDef landmarks[kLandmarksPerRegion];
  int16_t relicXQ8;
  int16_t relicLaneQ8;
  int16_t beaconXQ8;
};

extern const RegionDef kRegions[kRegionCount];
const RegionDef& regionDefinition(unsigned region);

struct Settings {
  uint8_t brightness = 80; // 20..100 percent.
  uint8_t sensitivity = 2; // 1..5.
  uint8_t speed = 1;       // 0 gentle, 1 normal, 2 brisk.
  bool reducedMotion = false;
  bool leftHanded = false;
  bool showHints = true;
  bool showCompass = true;
  bool highContrast = false;
  bool invertSteering = false;
};

struct Progress {
  uint32_t seed = kDefaultJourneySeed;
  uint32_t elapsedMs = 0;
  uint32_t distanceQ8 = 0;
  uint32_t interactions = 0;
  uint8_t region = 0;
  uint16_t visitedMask = 1;
  uint16_t beaconMask = 0;
  uint16_t relicMask = 0;
  uint8_t surveys[kRegionCount] = {};
  int16_t xQ8 = kCampQ8;
  int16_t laneQ8 = 0;
  bool completed = false;
  bool helpSeen = false;
  bool continuationStarted = false;
  bool continuationCompleted = false;
  uint8_t alignmentMask = 0; // bit0 Aether receiver, bit1 Far Lantern return line.
  uint8_t flowIntake = 0;    // 0 closed, 1 trickle, 2 full.
  uint8_t flowBypass = 0;    // 0 hold, 1 divert, 2 open.
  uint8_t resonanceStep = 0; // Correct prefix of ROOT, SKY, RAIN; 0..3.
  bool hiddenStarted = false;
  bool hiddenCompleted = false;
  uint8_t hiddenSolvedMask = 0;
  uint8_t routeEdge = 0;
  int16_t routeLateralQ8 = 0;
  uint16_t hiddenFound[kHiddenRegionCount] = {};
  uint16_t hiddenRoutes[kHiddenRegionCount] = {};
  uint8_t meridianBearing = 0;
  uint8_t deltaGate = 0;
  uint8_t worksRelayA = 0;
  uint8_t worksRelayB = 0;
  uint8_t crossingSetting = 0;
  bool livingStarted = false;
  bool livingCompleted = false;
  uint8_t rainIntake = 0; // 0 hold, 1 mill, 2 gardens; one remote source.
  uint8_t rainBypass = 0; // 0 basin, 1 return, 2 terraces; one downstream routing valve.
  uint8_t rainRepairs = 0; // bit0 mill lift, bit1 garden retaining wall.
  uint16_t livingFound[kLivingRegionCount] = {};
  uint16_t livingRoutes[kLivingRegionCount] = {};
};

enum class InteractionKind : uint8_t { None, Landmark, Relic, Beacon, Camp, Instrument };
struct Interaction {
  InteractionKind kind = InteractionKind::None;
  uint8_t index = 0; // Landmark index, or region for other interactions.
  bool available = false; // False for a beacon requiring more surveys.
  bool completed = false;
  const char* name = "";
};

enum class EventKind : uint8_t {
  None, Surveyed, Revisited, RelicFound, BeaconLocked, BeaconLit, Rested,
  JourneyComplete, MechanismChanged, MechanismSolved, ContinuationStarted,
  ContinuationComplete, HiddenStarted, HiddenComplete, HiddenRestored,
  LivingStarted, LivingComplete, LivingRestored
};
struct Event {
  EventKind kind = EventKind::None;
  const char* title = "";
  const char* text = "";
  uint16_t newlyUnlocked = 0;
  bool changed = false;
};

// Immutable contextual mechanism view. Actions are authoritative only while the
// player is within the named instrument's physical interaction radius.
struct MechanismView {
  bool active = false;
  const char* title = "";
  const char* body = "";
  const char* status = "";
  const char* choices[3] = {"", "", ""};
  uint8_t enabledMask = 7;
};

class Campaign {
 public:
  Campaign();
  void newJourney(uint32_t seed = kDefaultJourneySeed);
  const Progress& state() const { return progress_; }
  const Settings& settings() const { return settings_; }
  void setSettings(Settings settings);
  void markHelpSeen() { progress_.helpSeen = true; }
  unsigned currentRegion() const { return progress_.region; }
  const RegionDef& region() const { return kRegions[progress_.region]; }
  uint32_t seedForRegion(unsigned region) const;

  // Atlas/camp fast travel is available for every unlocked region. Landing
  // is always safe at x24, neutral lane; progress is never erased by travel.
  bool enterRegion(unsigned region);
  // Coordinates come from the real terrain camera. No timer or frame count
  // can discover a landmark. Paused menus should pass elapsedMs=0.
  void setFreeWalk(bool enabled){freeWalk_=enabled;}
  void updateLocation(int xQ8, int laneQ8, uint32_t elapsedMs);
  Interaction nearby() const;
  Event interact();
  Event beginContinuation();
  Event beginHidden();
  Event beginLiving();
  unsigned livingCompletionPercent() const;
  unsigned hiddenCompletionPercent() const;
  bool hiddenFoundSite(unsigned region, unsigned site) const;
  void updateRouteLocation(int xQ8, int worldLaneQ8, int lateralQ8,
                           unsigned edge, uint32_t elapsedMs);
  uint16_t hiddenOpenEdges(unsigned region) const;
  MechanismView mechanism() const;
  Event chooseMechanism(unsigned choice);
  unsigned mechanismKind(unsigned region) const;
  uint8_t mechanismState(unsigned region) const;
  bool restorationReady(unsigned region) const;
  unsigned continuationCompletionPercent() const;

  uint16_t unlockedMask() const;
  bool unlocked(unsigned region) const;
  bool visited(unsigned region) const;
  bool lit(unsigned region) const;
  bool discovered(unsigned region, unsigned landmark) const;
  bool hasRelic(unsigned region) const;
  unsigned surveyCount(unsigned region) const;
  unsigned totalSurveys() const;
  unsigned beaconCount() const;
  unsigned relicCount() const;
  unsigned completionPercent() const;
  bool allBeaconsLit() const { return (progress_.beaconMask & kAllOriginalRegions) == kAllOriginalRegions; }
  bool allContinuationBeaconsLit() const { return (progress_.beaconMask & kAllContinuationRegions) == kAllContinuationRegions; }
  // Directional objective location; when travel is needed, returns the safe
  // camp coordinate and objectiveRegion() names the destination on the atlas.
  unsigned objectiveRegion() const;
  int objectiveXQ8() const;
  int objectiveLaneQ8() const;
  const char* objective() const;

  // Stable little-endian save format, independent of struct padding/ABI.
  // Failure leaves the current journey and settings completely unchanged.
  size_t serialize(uint8_t* output, size_t capacity) const;
  // Exports the original journey without extension state. When standing in a
  // continuation reach, the legacy recovery copy lands at the original camp.
  size_t serializeLegacy(uint8_t* output, size_t capacity) const;
  // Deliberate Far Lanterns recovery copy. Omits Hidden Ways, maps any hidden
  // position to Aether camp, and preserves every v2 state meaning.
  size_t serializeFarLanterns(uint8_t* output, size_t capacity) const;
  // Explicit v3 recovery copy: retain all Hidden Ways progress and map a new
  // position to Meridian camp. Only Rainward Commons state is omitted.
  size_t serializeHiddenWays(uint8_t* output, size_t capacity) const;
  bool deserialize(const uint8_t* input, size_t size);

 private:
  bool freeWalk_=false;
  Progress progress_{};
  Settings settings_{};
  mutable char objectiveText_[80]{};
};

} // namespace wander
