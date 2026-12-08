#pragma once

#include <cstddef>
#include <cstdint>

namespace wander {

constexpr unsigned kRegionCount = 6;
constexpr unsigned kLandmarksPerRegion = 3;
constexpr unsigned kAllRegions = (1u << kRegionCount) - 1u;
constexpr int kRouteStartQ8 = 20 * 256;
constexpr int kCampQ8 = 24 * 256;
constexpr int kRouteEndQ8 = 98 * 256;
constexpr int kMaxLaneQ8 = 3 * 256;
constexpr uint32_t kDefaultJourneySeed = 0x4c414e54u;
constexpr size_t kSaveSize = 80;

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
  uint8_t visitedMask = 1;
  uint8_t beaconMask = 0;
  uint8_t relicMask = 0;
  uint8_t surveys[kRegionCount] = {};
  int16_t xQ8 = kCampQ8;
  int16_t laneQ8 = 0;
  bool completed = false;
  bool helpSeen = false;
};

enum class InteractionKind : uint8_t { None, Landmark, Relic, Beacon, Camp };
struct Interaction {
  InteractionKind kind = InteractionKind::None;
  uint8_t index = 0; // Landmark index, or region for other interactions.
  bool available = false; // False for a beacon requiring more surveys.
  bool completed = false;
  const char* name = "";
};

enum class EventKind : uint8_t {
  None, Surveyed, Revisited, RelicFound, BeaconLocked, BeaconLit, Rested,
  JourneyComplete
};
struct Event {
  EventKind kind = EventKind::None;
  const char* title = "";
  const char* text = "";
  uint8_t newlyUnlocked = 0;
  bool changed = false;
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
  void updateLocation(int xQ8, int laneQ8, uint32_t elapsedMs);
  Interaction nearby() const;
  Event interact();

  uint8_t unlockedMask() const;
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
  bool allBeaconsLit() const { return progress_.beaconMask == kAllRegions; }
  // Directional objective location; when travel is needed, returns the safe
  // camp coordinate and objectiveRegion() names the destination on the atlas.
  unsigned objectiveRegion() const;
  int objectiveXQ8() const;
  int objectiveLaneQ8() const;
  const char* objective() const;

  // Stable little-endian save format, independent of struct padding/ABI.
  // Failure leaves the current journey and settings completely unchanged.
  size_t serialize(uint8_t* output, size_t capacity) const;
  bool deserialize(const uint8_t* input, size_t size);

 private:
  Progress progress_{};
  Settings settings_{};
  mutable char objectiveText_[80]{};
};

} // namespace wander
