#include "wander/campaign.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>

namespace wander {
namespace {
constexpr int q8(int cells) { return cells * 256; }
constexpr uint8_t bit(unsigned n) { return uint8_t(1u << n); }
unsigned countBits(unsigned value) {
  unsigned count = 0;
  for (; value; value &= value - 1u) ++count;
  return count;
}
uint32_t saturatingAdd(uint32_t a, uint32_t b) {
  return b > std::numeric_limits<uint32_t>::max() - a ?
    std::numeric_limits<uint32_t>::max() : a + b;
}
uint8_t unlocks(uint8_t beacons) {
  uint8_t mask = bit(0);
  if (beacons & bit(0)) mask |= bit(1) | bit(2);
  if ((beacons & (bit(1) | bit(2))) == (bit(1) | bit(2))) mask |= bit(3);
  if (beacons & bit(3)) mask |= bit(4) | bit(5);
  return mask;
}
uint32_t hash(uint32_t value) {
  value ^= value >> 16; value *= 0x7feb352du;
  value ^= value >> 15; value *= 0x846ca68bu;
  return value ^ (value >> 16);
}
uint32_t crc32(const uint8_t* data, size_t size) {
  uint32_t crc = 0xffffffffu;
  for (size_t n = 0; n < size; ++n) {
    crc ^= data[n];
    for (unsigned k = 0; k < 8; ++k)
      crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}
void put16(uint8_t* p, unsigned value) {
  p[0] = uint8_t(value); p[1] = uint8_t(value >> 8);
}
void put32(uint8_t* p, uint32_t value) {
  for (unsigned n = 0; n < 4; ++n) p[n] = uint8_t(value >> (n * 8));
}
unsigned get16(const uint8_t* p) { return unsigned(p[0]) | (unsigned(p[1]) << 8); }
uint32_t get32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
    (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
int signed16(unsigned value) { return value < 32768 ? int(value) : int(value) - 65536; }
} // namespace

Campaign::Campaign() { newJourney(); }
void Campaign::newJourney(uint32_t seed) {
  progress_ = Progress{};
  progress_.seed = seed;
}
void Campaign::setSettings(Settings settings) {
  settings.brightness = uint8_t(std::clamp(unsigned(settings.brightness), 20u, 100u));
  settings.sensitivity = uint8_t(std::clamp(unsigned(settings.sensitivity), 1u, 5u));
  settings.speed = uint8_t(std::min(unsigned(settings.speed), 2u));
  settings_ = settings;
}
uint32_t Campaign::seedForRegion(unsigned index) const {
  // Default journey retains the original scene seeds. Alternate journeys
  // remain deterministic without repeating all six regions' terrain seeds.
  return regionDefinition(index).seed ^ hash(progress_.seed ^ kDefaultJourneySeed);
}
uint8_t Campaign::unlockedMask() const { return unlocks(progress_.beaconMask); }
bool Campaign::unlocked(unsigned r) const { return r < kRegionCount && (unlockedMask() & bit(r)); }
bool Campaign::visited(unsigned r) const { return r < kRegionCount && (progress_.visitedMask & bit(r)); }
bool Campaign::lit(unsigned r) const { return r < kRegionCount && (progress_.beaconMask & bit(r)); }
bool Campaign::hasRelic(unsigned r) const { return r < kRegionCount && (progress_.relicMask & bit(r)); }
bool Campaign::discovered(unsigned r, unsigned landmark) const {
  return r < kRegionCount && landmark < kLandmarksPerRegion && (progress_.surveys[r] & bit(landmark));
}
unsigned Campaign::surveyCount(unsigned r) const {
  return r < kRegionCount ? countBits(progress_.surveys[r]) : 0;
}
unsigned Campaign::totalSurveys() const {
  unsigned count = 0;
  for (unsigned r = 0; r < kRegionCount; ++r) count += surveyCount(r);
  return count;
}
unsigned Campaign::beaconCount() const { return countBits(progress_.beaconMask); }
unsigned Campaign::relicCount() const { return countBits(progress_.relicMask); }
unsigned Campaign::completionPercent() const {
  // 18 surveys + 6 lanterns + 6 optional relics + the homecoming = 31 entries.
  return (totalSurveys() + beaconCount() + relicCount() + (progress_.completed ? 1u : 0u)) * 100u / 31u;
}
bool Campaign::enterRegion(unsigned r) {
  if (!unlocked(r)) return false;
  progress_.region = uint8_t(r);
  progress_.visitedMask |= bit(r);
  progress_.xQ8 = kCampQ8;
  progress_.laneQ8 = 0;
  return true;
}
void Campaign::updateLocation(int x, int lane, uint32_t elapsedMs) {
  x = std::clamp(x, kRouteStartQ8, kRouteEndQ8);
  lane = std::clamp(lane, -kMaxLaneQ8, kMaxLaneQ8);
  // Manhattan Q8 distance is stable without floating-point or sqrt. Region
  // landings are handled by enterRegion and do not inflate travel statistics.
  const uint32_t distance = uint32_t(std::abs(x - progress_.xQ8) + std::abs(lane - progress_.laneQ8));
  progress_.distanceQ8 = saturatingAdd(progress_.distanceQ8, distance);
  progress_.elapsedMs = saturatingAdd(progress_.elapsedMs, elapsedMs);
  progress_.xQ8 = int16_t(x);
  progress_.laneQ8 = int16_t(lane);
}
Interaction Campaign::nearby() const {
  const unsigned r = currentRegion();
  const auto& def = region();
  // Surveys and camp are forgiving along the route. Relics deliberately
  // require choosing a side lane, but remain within the safe +/-3 corridor.
  for (unsigned i = 0; i < kLandmarksPerRegion; ++i) {
    const auto& point = def.landmarks[i];
    if (std::abs(int(progress_.xQ8) - point.xQ8) <= q8(2) &&
        std::abs(int(progress_.laneQ8) - point.laneQ8) <= q8(2))
      return {InteractionKind::Landmark, uint8_t(i), true, discovered(r, i), point.name};
  }
  if (std::abs(int(progress_.xQ8) - def.relicXQ8) <= q8(2) &&
      std::abs(int(progress_.laneQ8) - def.relicLaneQ8) <= 224)
    return {InteractionKind::Relic, uint8_t(r), true, hasRelic(r), def.relicName};
  if (std::abs(int(progress_.xQ8) - def.beaconXQ8) <= q8(3))
    return {InteractionKind::Beacon, uint8_t(r), surveyCount(r) == kLandmarksPerRegion, lit(r), def.beaconName};
  if (std::abs(int(progress_.xQ8) - kCampQ8) <= q8(2))
    return {InteractionKind::Camp, uint8_t(r), true, progress_.completed, r == 0 ? "Shore Camp" : "Wayfarer's Camp"};
  return {};
}
Event Campaign::interact() {
  const auto target = nearby();
  const unsigned r = currentRegion();
  const auto& def = region();
  Event event;
  switch (target.kind) {
    case InteractionKind::Landmark: {
      const auto& point = def.landmarks[target.index];
      event = {target.completed ? EventKind::Revisited : EventKind::Surveyed,
        point.name, point.text, 0, !target.completed};
      progress_.surveys[r] |= bit(target.index);
      break;
    }
    case InteractionKind::Relic:
      event = {target.completed ? EventKind::Revisited : EventKind::RelicFound,
        def.relicName, def.relicText, 0, !target.completed};
      progress_.relicMask |= bit(r);
      break;
    case InteractionKind::Beacon: {
      if (!target.available) {
        event = {EventKind::BeaconLocked, def.beaconName,
          "The lantern needs three memories. Survey the remaining landmarks in this region, then return here. The compass and journal will guide you.", 0, false};
      } else {
        const uint8_t before = unlockedMask();
        progress_.beaconMask |= bit(r);
        event = {target.completed ? EventKind::Revisited : EventKind::BeaconLit,
          def.beaconName, def.beaconText, uint8_t(unlockedMask() & ~before), !target.completed};
      }
      break;
    }
    case InteractionKind::Camp:
      if (r == 0 && allBeaconsLit() && !progress_.completed) {
        progress_.completed = true;
        event = {EventKind::JourneyComplete, "A Light to Come Home To",
          "Six lights answer across the atlas. The empty page is yours now. You have made a way home for the next traveller. Rest, then wander wherever you wish.", 0, true};
      } else {
        event = {EventKind::Rested, target.name,
          progress_.completed ?
          "The lanterns are awake and every path is open. Seek the relics you missed, reread the keepers' stories, or simply watch the world. Your journey continues." :
          "A quiet place to pause. Your discoveries remain in the journal. Open the atlas to travel to any unlocked region, or follow the compass toward the next trace.", 0, false};
      }
      break;
    case InteractionKind::None: return event;
  }
  // Count meaningful first discoveries, not repeated taps on a story card.
  if (event.changed) progress_.interactions = saturatingAdd(progress_.interactions, 1);
  return event;
}
unsigned Campaign::objectiveRegion() const {
  if (allBeaconsLit() && !progress_.completed) return 0;
  if (!lit(currentRegion())) return currentRegion();
  if (progress_.completed) {
    if (!hasRelic(currentRegion())) return currentRegion();
    for (unsigned r = 0; r < kRegionCount; ++r) if (!hasRelic(r)) return r;
    return currentRegion();
  }
  for (unsigned r = 0; r < kRegionCount; ++r) if (unlocked(r) && !lit(r)) return r;
  return 0;
}
int Campaign::objectiveXQ8() const {
  const unsigned r = objectiveRegion();
  if (r != currentRegion() || (allBeaconsLit() && !progress_.completed)) return kCampQ8;
  if (progress_.completed) return hasRelic(r) ? kCampQ8 : kRegions[r].relicXQ8;
  for (unsigned i = 0; i < kLandmarksPerRegion; ++i)
    if (!discovered(r, i)) return kRegions[r].landmarks[i].xQ8;
  return kRegions[r].beaconXQ8;
}
int Campaign::objectiveLaneQ8() const {
  const unsigned r = objectiveRegion();
  if (r != currentRegion() || (allBeaconsLit() && !progress_.completed)) return 0;
  if (progress_.completed) return hasRelic(r) ? 0 : kRegions[r].relicLaneQ8;
  for (unsigned i = 0; i < kLandmarksPerRegion; ++i)
    if (!discovered(r, i)) return kRegions[r].landmarks[i].laneQ8;
  return 0;
}
const char* Campaign::objective() const {
  const unsigned r = objectiveRegion();
  if (allBeaconsLit() && !progress_.completed) {
    std::snprintf(objectiveText_, sizeof objectiveText_, "%s",
      currentRegion() == 0 ? "Return to Shore Camp" : "Atlas: return to Crystal Floodlands");
  } else if (r != currentRegion()) {
    std::snprintf(objectiveText_, sizeof objectiveText_, "Atlas: %s", kRegions[r].name);
  } else if (progress_.completed) {
    if (hasRelic(r)) std::snprintf(objectiveText_, sizeof objectiveText_, "The atlas is complete. Wander freely.");
    else std::snprintf(objectiveText_, sizeof objectiveText_, "Find %s (%s lane)",
      kRegions[r].relicName, kRegions[r].relicLaneQ8 < 0 ? "left" : "right");
  } else {
    for (unsigned i = 0; i < kLandmarksPerRegion; ++i) {
      if (!discovered(r, i)) {
        std::snprintf(objectiveText_, sizeof objectiveText_, "Survey %s", kRegions[r].landmarks[i].name);
        return objectiveText_;
      }
    }
    std::snprintf(objectiveText_, sizeof objectiveText_, "Awaken %s", kRegions[r].beaconName);
  }
  return objectiveText_;
}

size_t Campaign::serialize(uint8_t* out, size_t capacity) const {
  if (!out || capacity < kSaveSize) return 0;
  std::memset(out, 0, kSaveSize);
  std::memcpy(out, "CYDW", 4);
  put16(out + 4, 1); put16(out + 6, kSaveSize);
  put32(out + 8, progress_.seed);
  put32(out + 12, progress_.elapsedMs);
  put32(out + 16, progress_.distanceQ8);
  put32(out + 20, progress_.interactions);
  put16(out + 24, unsigned(progress_.xQ8));
  put16(out + 26, uint16_t(progress_.laneQ8));
  out[28] = progress_.region; out[29] = progress_.visitedMask;
  out[30] = progress_.beaconMask; out[31] = progress_.relicMask;
  for (unsigned i = 0; i < kRegionCount; ++i) out[32 + i] = progress_.surveys[i];
  out[38] = uint8_t((progress_.completed ? 1 : 0) | (progress_.helpSeen ? 2 : 0));
  out[39] = settings_.brightness; out[40] = settings_.sensitivity; out[41] = settings_.speed;
  out[42] = uint8_t((settings_.reducedMotion ? 1 : 0) | (settings_.leftHanded ? 2 : 0) |
    (settings_.showHints ? 4 : 0) | (settings_.showCompass ? 8 : 0) |
    (settings_.highContrast ? 16 : 0) | (settings_.invertSteering ? 32 : 0));
  put32(out + 76, crc32(out, 76));
  return kSaveSize;
}
bool Campaign::deserialize(const uint8_t* input, size_t size) {
  if (!input || size != kSaveSize || std::memcmp(input, "CYDW", 4) != 0 ||
      get16(input + 4) != 1 || get16(input + 6) != kSaveSize ||
      get32(input + 76) != crc32(input, 76)) return false;
  for (unsigned i = 43; i < 76; ++i) if (input[i] != 0) return false;
  if ((input[38] & ~3u) || (input[42] & ~63u)) return false;
  Progress candidate;
  Settings options;
  candidate.seed = get32(input + 8);
  candidate.elapsedMs = get32(input + 12);
  candidate.distanceQ8 = get32(input + 16);
  candidate.interactions = get32(input + 20);
  const int x = int(get16(input + 24)), lane = signed16(get16(input + 26));
  if (x < kRouteStartQ8 || x > kRouteEndQ8 || lane < -kMaxLaneQ8 || lane > kMaxLaneQ8) return false;
  candidate.xQ8 = int16_t(x); candidate.laneQ8 = int16_t(lane);
  candidate.region = input[28]; candidate.visitedMask = input[29];
  candidate.beaconMask = input[30]; candidate.relicMask = input[31];
  if (candidate.region >= kRegionCount || (candidate.visitedMask & ~kAllRegions) ||
      (candidate.beaconMask & ~kAllRegions) || (candidate.relicMask & ~kAllRegions)) return false;
  const auto available = unlocks(candidate.beaconMask);
  if (!(candidate.visitedMask & bit(0)) || !(candidate.visitedMask & bit(candidate.region)) ||
      (candidate.visitedMask & ~available) || (candidate.beaconMask & ~candidate.visitedMask) ||
      (candidate.relicMask & ~candidate.visitedMask)) return false;
  // Unlock reachability is checked separately: a corrupt save cannot claim a
  // later lantern to manufacture its own prerequisite route.
  if ((candidate.beaconMask & (bit(1) | bit(2))) && !(candidate.beaconMask & bit(0))) return false;
  if ((candidate.beaconMask & bit(3)) && (candidate.beaconMask & 7u) != 7u) return false;
  if ((candidate.beaconMask & (bit(4) | bit(5))) && !(candidate.beaconMask & bit(3))) return false;
  unsigned discoveries = countBits(candidate.beaconMask) + countBits(candidate.relicMask);
  for (unsigned i = 0; i < kRegionCount; ++i) {
    candidate.surveys[i] = input[32 + i];
    if ((candidate.surveys[i] & ~7u) ||
        (candidate.surveys[i] && !(candidate.visitedMask & bit(i))) ||
        ((candidate.beaconMask & bit(i)) && candidate.surveys[i] != 7u)) return false;
    discoveries += countBits(candidate.surveys[i]);
  }
  candidate.completed = input[38] & 1;
  candidate.helpSeen = input[38] & 2;
  if (candidate.completed && candidate.beaconMask != kAllRegions) return false;
  if (candidate.interactions < discoveries + (candidate.completed ? 1u : 0u)) return false;
  options.brightness = input[39]; options.sensitivity = input[40]; options.speed = input[41];
  if (options.brightness < 20 || options.brightness > 100 || options.sensitivity < 1 ||
      options.sensitivity > 5 || options.speed > 2) return false;
  options.reducedMotion = input[42] & 1; options.leftHanded = input[42] & 2;
  options.showHints = input[42] & 4; options.showCompass = input[42] & 8;
  options.highContrast = input[42] & 16; options.invertSteering = input[42] & 32;
  progress_ = candidate; settings_ = options;
  return true;
}

static_assert(sizeof(Progress) < 128, "Campaign progress must stay compact");
static_assert(sizeof(Campaign) < 256, "Campaign should not consume the scene arena");
} // namespace wander
