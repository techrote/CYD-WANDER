#include "wander/campaign.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>

namespace wander {
namespace {
constexpr int q8(int cells) { return cells * 256; }
constexpr uint16_t bit(unsigned n) { return uint16_t(1u << n); }
unsigned countBits(unsigned value) {
  unsigned count = 0;
  for (; value; value &= value - 1u) ++count;
  return count;
}
uint32_t saturatingAdd(uint32_t a, uint32_t b) {
  return b > std::numeric_limits<uint32_t>::max() - a ?
    std::numeric_limits<uint32_t>::max() : a + b;
}
uint16_t unlocks(uint16_t beacons, bool continuationStarted = false) {
  uint16_t mask = bit(0);
  if (beacons & bit(0)) mask |= bit(1) | bit(2);
  if ((beacons & (bit(1) | bit(2))) == (bit(1) | bit(2))) mask |= bit(3);
  if (beacons & bit(3)) mask |= bit(4) | bit(5);
  if (continuationStarted) {
    mask |= bit(6);
    if (beacons & bit(6)) mask |= bit(7) | bit(8);
    if ((beacons & (bit(7) | bit(8))) == (bit(7) | bit(8))) mask |= bit(9);
  }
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
uint16_t Campaign::unlockedMask() const { return unlocks(progress_.beaconMask, progress_.continuationStarted); }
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
  unsigned discoveries = countBits(progress_.beaconMask & kAllOriginalRegions) +
    countBits(progress_.relicMask & kAllOriginalRegions) + unsigned(progress_.completed);
  for (unsigned r = 0; r < kOriginalRegionCount; ++r) discoveries += surveyCount(r);
  return discoveries * 100u / 31u;
}
unsigned Campaign::continuationCompletionPercent() const {
  unsigned discoveries = countBits(progress_.beaconMask & kAllContinuationRegions) +
    countBits(progress_.relicMask & kAllContinuationRegions) + unsigned(progress_.continuationCompleted);
  for (unsigned r = kOriginalRegionCount; r < kRegionCount; ++r) discoveries += surveyCount(r);
  return discoveries * 100u / 21u;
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
        std::abs(int(progress_.laneQ8) - point.laneQ8) <= q8(r < kOriginalRegionCount ? 2 : 1)) {
      const bool instrument = r >= kOriginalRegionCount && (r == 7 || i == 2);
      return {instrument ? InteractionKind::Instrument : InteractionKind::Landmark,
        uint8_t(i), true, discovered(r, i), point.name};
    }
  }
  if (std::abs(int(progress_.xQ8) - def.relicXQ8) <= q8(2) &&
      std::abs(int(progress_.laneQ8) - def.relicLaneQ8) <= 224)
    return {InteractionKind::Relic, uint8_t(r), true, hasRelic(r), def.relicName};
  if (std::abs(int(progress_.xQ8) - def.beaconXQ8) <= q8(3))
    return {InteractionKind::Beacon, uint8_t(r), surveyCount(r) == kLandmarksPerRegion && restorationReady(r), lit(r), def.beaconName};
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
          r < kOriginalRegionCount ?
          "The lantern needs three memories. Survey the remaining landmarks in this region, then return here. The compass and journal will guide you." :
          "The instrument is not ready. Read the field clues and restore this reach before lighting its beacon. The journal and optional compass show the next step.", 0, false};
      } else {
        const uint16_t before = unlockedMask();
        progress_.beaconMask |= bit(r);
        event = {target.completed ? EventKind::Revisited : EventKind::BeaconLit,
          def.beaconName, def.beaconText, uint16_t(unlockedMask() & ~before), !target.completed};
      }
      break;
    }
    case InteractionKind::Camp:
      if (r == 0 && allBeaconsLit() && !progress_.completed) {
        progress_.completed = true;
        event = {EventKind::JourneyComplete, "A Light to Come Home To",
          "Six lights answer across the atlas. The empty page is yours now. You have made a way home for the next traveller. Rest, then wander wherever you wish.", 0, true};
      } else if (r == 6 && progress_.continuationStarted && allContinuationBeaconsLit() && !progress_.continuationCompleted) {
        progress_.continuationCompleted = true;
        event = {EventKind::ContinuationComplete, "A Place for the Next Light",
          "The far lanterns answer the first six. Water, roots and sky now share a way home. Leave one empty page for the next traveller. Both journeys are yours to revisit.", 0, true};
      } else {
        event = {EventKind::Rested, target.name,
          r >= kOriginalRegionCount && progress_.continuationStarted && !progress_.continuationCompleted ?
          "The far chart is still taking shape. Your discoveries and instrument choices remain remembered. Open the atlas for an available route, or follow the next field clue." :
          progress_.completed ?
          "The lanterns are awake and every path is open. Seek the relics you missed, reread the keepers' stories, or simply watch the world. Your journey continues." :
          "A quiet place to pause. Your discoveries remain in the journal. Open the atlas to travel to any unlocked region, or follow the compass toward the next trace.", 0, false};
      }
      break;
    case InteractionKind::Instrument:
      // Opening an instrument has no progression effect. Explicit choices drive
      // its transitions, independently of drawing and ambient world motion.
      return {EventKind::Revisited, target.name, def.landmarks[target.index].text, 0, false};
    case InteractionKind::None: return event;
  }
  // Count meaningful first discoveries, not repeated taps on a story card.
  if (event.changed) progress_.interactions = saturatingAdd(progress_.interactions, 1);
  return event;
}
Event Campaign::beginContinuation() {
  if (!progress_.completed || progress_.continuationStarted) return {};
  progress_.continuationStarted = true;
  progress_.interactions = saturatingAdd(progress_.interactions, 1);
  return {EventKind::ContinuationStarted, "THE FAR LANTERNS",
    "A blank margin opens beyond the finished Atlas. Four distant instruments still listen. Follow their clues, restore their quiet work, and bring this new light to the terrace camp.", bit(6), true};
}
unsigned Campaign::mechanismKind(unsigned r) const { return r >= 6 && r < kRegionCount ? r - 5 : 0; }
uint8_t Campaign::mechanismState(unsigned r) const {
  if (r == 6) return progress_.alignmentMask & 1u;
  if (r == 7) return uint8_t(progress_.flowIntake | (progress_.flowBypass << 2));
  if (r == 8) return progress_.resonanceStep;
  if (r == 9) return (progress_.alignmentMask >> 1) & 1u;
  return 0;
}
bool Campaign::restorationReady(unsigned r) const {
  if (r < kOriginalRegionCount) return true;
  if (r == 6) return progress_.alignmentMask & 1u;
  if (r == 7) return progress_.flowIntake == 2 && progress_.flowBypass == 1 && discovered(r, 2);
  if (r == 8) return progress_.resonanceStep == 3;
  if (r == 9) return progress_.alignmentMask & 2u;
  return false;
}
MechanismView Campaign::mechanism() const {
  const auto target = nearby();
  if (target.kind != InteractionKind::Instrument) return {};
  const unsigned r = currentRegion(), index = target.index;
  MechanismView view;
  view.active = true; view.title = region().landmarks[index].name;
  const bool clues = (progress_.surveys[r] & 3u) == 3u;
  if (r == 6 || r == 9) {
    view.body = r == 6 ? "Compare the two sighting platforms. Choose the direction shared by their lines; the receiver holds each setting safely." :
      "Both bearings point to the returning signal. Choose where this instrument should send the light from water, roots and sky.";
    view.choices[0] = r == 6 ? "NORTH" : "HOME";
    view.choices[1] = r == 6 ? "EAST" : "STARS";
    view.choices[2] = r == 6 ? "WEST" : "HORIZON";
    view.status = restorationReady(r) ? "Aligned. The beacon can now answer." :
      clues ? "Both bearings recorded. Choose a line." : "Read both sighting platforms first.";
    view.enabledMask = clues && !restorationReady(r) ? 7 : 0;
  } else if (r == 7) {
    static constexpr const char* status[3][3] = {
      {"No supply. The reservoir is dry.", "No supply. The cooling run is dry.", "No supply. Both channels are dry."},
      {"A trickle reaches the reservoir alone.", "Low flow. The cooling run stays dry.", "The open bypass drains the whole trickle."},
      {"Reservoir filled; the cooling run stays dry.", "Balanced: reservoir and cooling both flow.", "The open bypass drains the full supply."}
    };
    view.status = lit(r) ? "The beacon has latched the balanced flow." : status[progress_.flowIntake][progress_.flowBypass];
    if (index == 0) {
      view.body = "FULL sends two measures into the left supply. The reservoir and cooling run each need one; use the bypass to share them.";
      view.choices[0] = "CLOSED"; view.choices[1] = "TRICKLE"; view.choices[2] = "FULL";
    } else if (index == 1) {
      view.body = "HOLD keeps water in the reservoir. DIVERT shares one measure with the cooling run. OPEN drains the supply away.";
      view.choices[0] = "HOLD"; view.choices[1] = "DIVERT"; view.choices[2] = "OPEN";
    } else {
      view.body = "Test the reservoir and cooling run. Balance both before waking the kiln light. Reset safely here or adjust either valve.";
      view.choices[0] = "TEST FLOW"; view.choices[1] = "RESET VALVES"; view.choices[2] = "READ GAUGE";
    }
    view.enabledMask = lit(r) ? 0 : 7;
  } else if (r == 8) {
    static constexpr const char* status[] = {"Sequence empty. Begin with ROOT.", "ROOT remembered. What shelters the rain?", "ROOT and SKY remembered. Let rain return.", "The roots answer. The beacon is ready."};
    view.body = "Carry the garden's three notes in order. Wrong notes leave the remembered prefix safe. There is no timer and no need to hurry.";
    view.choices[0] = "ROOT"; view.choices[1] = "RAIN"; view.choices[2] = "SKY";
    view.status = clues ? status[progress_.resonanceStep] : "Read both root and canopy records first.";
    view.enabledMask = clues && progress_.resonanceStep < 3 ? 7 : 0;
  }
  return view;
}
Event Campaign::chooseMechanism(unsigned choice) {
  const auto target = nearby();
  const auto view = mechanism();
  if (choice > 2 || !view.active || !(view.enabledMask & bit(choice))) return {};
  const unsigned r = currentRegion(), index = target.index;
  Event event{EventKind::MechanismChanged, view.title, "Setting unchanged.", 0, false};
  if (r == 6 || r == 9) {
    if (choice == (r == 6 ? 1u : 0u)) {
      progress_.alignmentMask |= uint8_t(r == 6 ? 1 : 2);
      progress_.surveys[r] |= 4;
      event.kind = EventKind::MechanismSolved;
      event.text = "The two bearings meet. The receiver holds a steady line to the beacon.";
      event.changed = true;
    } else event.text = "The bearings do not meet there. Compare both field records and try another direction.";
  } else if (r == 7) {
    if (index < 2) {
      auto& setting = index == 0 ? progress_.flowIntake : progress_.flowBypass;
      event.changed = setting != choice || !discovered(r, index);
      setting = uint8_t(choice); progress_.surveys[r] |= uint8_t(bit(index));
      event.text = mechanism().status;
    } else if (choice == 0) {
      if (progress_.flowIntake == 2 && progress_.flowBypass == 1) {
        event.changed = !discovered(r, 2); progress_.surveys[r] |= 4;
        event.kind = EventKind::MechanismSolved;
        event.text = "Balanced: reservoir and cooling run both receive water. The kiln light is ready.";
      } else event.text = "The reservoir and cooling run each need one measure. Check the inlet and bypass.";
    } else if (choice == 1) {
      event.changed = progress_.flowIntake != 0 || progress_.flowBypass != 0;
      progress_.flowIntake = progress_.flowBypass = 0;
      event.text = "Both valves are safely closed. Your records remain; choose a new water route.";
    } else event.text = mechanism().status;
  } else if (r == 8) {
    static constexpr unsigned sequence[] = {0, 2, 1};
    if (choice == sequence[progress_.resonanceStep]) {
      ++progress_.resonanceStep; event.changed = true;
      if (progress_.resonanceStep == 3) {
        progress_.surveys[r] |= 4; event.kind = EventKind::MechanismSolved;
        event.text = "ROOT, SKY, RAIN. The roots answer with steady light. The beacon is ready.";
      } else event.text = mechanism().status;
    } else event.text = "That note is out of order. Earlier notes stay remembered; try another.";
  }
  if (event.changed) progress_.interactions = saturatingAdd(progress_.interactions, 1);
  return event;
}
unsigned Campaign::objectiveRegion() const {
  if (allBeaconsLit() && !progress_.completed) return 0;
  if (progress_.continuationStarted && !progress_.continuationCompleted) {
    if (allContinuationBeaconsLit()) return 6;
    if (currentRegion() >= 6 && !lit(currentRegion())) return currentRegion();
    for (unsigned r = 6; r < kRegionCount; ++r) if (unlocked(r) && !lit(r)) return r;
  }
  if (!lit(currentRegion())) return currentRegion();
  if (progress_.completed) {
    if (!hasRelic(currentRegion())) return currentRegion();
    const unsigned limit = progress_.continuationStarted ? kRegionCount : kOriginalRegionCount;
    for (unsigned r = 0; r < limit; ++r) if (unlocked(r) && !hasRelic(r)) return r;
    return currentRegion();
  }
  for (unsigned r = 0; r < kOriginalRegionCount; ++r) if (unlocked(r) && !lit(r)) return r;
  return 0;
}
int Campaign::objectiveXQ8() const {
  const unsigned r = objectiveRegion();
  const bool returnHome = allBeaconsLit() && !progress_.completed;
  const bool returnTerrace = progress_.continuationStarted && allContinuationBeaconsLit() && !progress_.continuationCompleted;
  if (r != currentRegion() || returnHome || returnTerrace) return kCampQ8;
  if (lit(r) && progress_.completed) return hasRelic(r) ? kCampQ8 : kRegions[r].relicXQ8;
  for (unsigned i = 0; i < kLandmarksPerRegion; ++i)
    if (!discovered(r, i)) return kRegions[r].landmarks[i].xQ8;
  if (r == 7 && !restorationReady(r)) return kRegions[r].landmarks[progress_.flowIntake != 2 ? 0 : 1].xQ8;
  return kRegions[r].beaconXQ8;
}
int Campaign::objectiveLaneQ8() const {
  const unsigned r = objectiveRegion();
  const bool returnHome = allBeaconsLit() && !progress_.completed;
  const bool returnTerrace = progress_.continuationStarted && allContinuationBeaconsLit() && !progress_.continuationCompleted;
  if (r != currentRegion() || returnHome || returnTerrace) return 0;
  if (lit(r) && progress_.completed) return hasRelic(r) ? 0 : kRegions[r].relicLaneQ8;
  for (unsigned i = 0; i < kLandmarksPerRegion; ++i)
    if (!discovered(r, i)) return kRegions[r].landmarks[i].laneQ8;
  if (r == 7 && !restorationReady(r)) return kRegions[r].landmarks[progress_.flowIntake != 2 ? 0 : 1].laneQ8;
  return 0;
}
const char* Campaign::objective() const {
  const unsigned r = objectiveRegion();
  if (allBeaconsLit() && !progress_.completed) {
    std::snprintf(objectiveText_, sizeof objectiveText_, "%s",
      currentRegion() == 0 ? "Return to Shore Camp" : "Atlas: return to Crystal Floodlands");
  } else if (r != currentRegion()) {
    std::snprintf(objectiveText_, sizeof objectiveText_, "Atlas: %s", kRegions[r].name);
  } else if (progress_.continuationStarted && allContinuationBeaconsLit() && !progress_.continuationCompleted) {
    std::snprintf(objectiveText_, sizeof objectiveText_, "Return to the terrace camp");
  } else if (lit(r) && progress_.completed) {
    if (hasRelic(r)) std::snprintf(objectiveText_, sizeof objectiveText_, "The atlas is complete. Wander freely.");
    else std::snprintf(objectiveText_, sizeof objectiveText_, "Find %s (%s lane)",
      kRegions[r].relicName, kRegions[r].relicLaneQ8 < 0 ? "left" : "right");
  } else {
    for (unsigned i = 0; i < kLandmarksPerRegion; ++i) {
      if (!discovered(r, i)) {
        const bool instrument = r >= kOriginalRegionCount && (r == 7 || i == 2);
        std::snprintf(objectiveText_, sizeof objectiveText_, "%s %s", instrument ? "Restore" : "Survey", kRegions[r].landmarks[i].name);
        return objectiveText_;
      }
    }
    if (r == 7 && !restorationReady(r)) std::snprintf(objectiveText_, sizeof objectiveText_, "Balance the inlet and bypass");
    else std::snprintf(objectiveText_, sizeof objectiveText_, "Awaken %s", kRegions[r].beaconName);
  }
  return objectiveText_;
}

namespace {
void encodeOriginalFields(uint8_t* out, const Progress& p, const Settings& s, bool legacy) {
  put32(out + 8, p.seed); put32(out + 12, p.elapsedMs);
  put32(out + 16, p.distanceQ8); put32(out + 20, p.interactions);
  const bool relocate = legacy && p.region >= kOriginalRegionCount;
  put16(out + 24, unsigned(relocate ? kCampQ8 : p.xQ8));
  put16(out + 26, uint16_t(relocate ? 0 : p.laneQ8));
  out[28] = relocate ? 0 : p.region;
  out[29] = uint8_t(p.visitedMask & kAllOriginalRegions);
  out[30] = uint8_t(p.beaconMask & kAllOriginalRegions);
  out[31] = uint8_t(p.relicMask & kAllOriginalRegions);
  for (unsigned i = 0; i < kOriginalRegionCount; ++i) out[32 + i] = p.surveys[i];
  out[38] = uint8_t((p.completed ? 1 : 0) | (p.helpSeen ? 2 : 0));
  out[39] = s.brightness; out[40] = s.sensitivity; out[41] = s.speed;
  out[42] = uint8_t((s.reducedMotion ? 1 : 0) | (s.leftHanded ? 2 : 0) |
    (s.showHints ? 4 : 0) | (s.showCompass ? 8 : 0) |
    (s.highContrast ? 16 : 0) | (s.invertSteering ? 32 : 0));
}
} // namespace
size_t Campaign::serialize(uint8_t* out, size_t capacity) const {
  if (!out || capacity < kSaveSize) return 0;
  std::memset(out, 0, kSaveSize); std::memcpy(out, "CYDW", 4);
  put16(out + 4, 2); put16(out + 6, kSaveSize);
  encodeOriginalFields(out, progress_, settings_, false);
  out[43] = uint8_t((progress_.continuationStarted ? 1 : 0) | (progress_.continuationCompleted ? 2 : 0));
  out[44] = uint8_t(progress_.visitedMask >> 6);
  out[45] = uint8_t(progress_.beaconMask >> 6);
  out[46] = uint8_t(progress_.relicMask >> 6);
  for (unsigned i = 0; i < kContinuationRegionCount; ++i) out[47 + i] = progress_.surveys[6 + i];
  out[51] = progress_.alignmentMask; out[52] = progress_.flowIntake;
  out[53] = progress_.flowBypass; out[54] = progress_.resonanceStep;
  put32(out + kSaveSize - 4, crc32(out, kSaveSize - 4));
  return kSaveSize;
}
size_t Campaign::serializeLegacy(uint8_t* out, size_t capacity) const {
  if (!out || capacity < kLegacySaveSize) return 0;
  std::memset(out, 0, kLegacySaveSize); std::memcpy(out, "CYDW", 4);
  put16(out + 4, 1); put16(out + 6, kLegacySaveSize);
  encodeOriginalFields(out, progress_, settings_, true);
  put32(out + kLegacySaveSize - 4, crc32(out, kLegacySaveSize - 4));
  return kLegacySaveSize;
}
bool Campaign::deserialize(const uint8_t* input, size_t size) {
  const bool legacy = size == kLegacySaveSize;
  if (!input || (!legacy && size != kSaveSize) || std::memcmp(input, "CYDW", 4) != 0 ||
      get16(input + 4) != (legacy ? 1 : 2) || get16(input + 6) != size ||
      get32(input + size - 4) != crc32(input, size - 4)) return false;
  for (size_t i = legacy ? 43 : 55; i < size - 4; ++i) if (input[i] != 0) return false;
  if ((input[38] & ~3u) || (input[42] & ~63u) ||
      (input[29] & ~kAllOriginalRegions) || (input[30] & ~kAllOriginalRegions) ||
      (input[31] & ~kAllOriginalRegions)) return false;
  Progress candidate;
  Settings options;
  candidate.seed = get32(input + 8); candidate.elapsedMs = get32(input + 12);
  candidate.distanceQ8 = get32(input + 16); candidate.interactions = get32(input + 20);
  const int x = int(get16(input + 24)), lane = signed16(get16(input + 26));
  if (x < kRouteStartQ8 || x > kRouteEndQ8 || lane < -kMaxLaneQ8 || lane > kMaxLaneQ8) return false;
  candidate.xQ8 = int16_t(x); candidate.laneQ8 = int16_t(lane);
  candidate.region = input[28]; candidate.visitedMask = input[29];
  candidate.beaconMask = input[30]; candidate.relicMask = input[31];
  for (unsigned i = 0; i < kOriginalRegionCount; ++i) candidate.surveys[i] = input[32 + i];
  candidate.completed = input[38] & 1; candidate.helpSeen = input[38] & 2;
  if (!legacy) {
    if ((input[43] & ~3u) || (input[44] & ~15u) || (input[45] & ~15u) ||
        (input[46] & ~15u) || input[51] > 3 || input[52] > 2 || input[53] > 2 || input[54] > 3) return false;
    candidate.continuationStarted = input[43] & 1;
    candidate.continuationCompleted = input[43] & 2;
    candidate.visitedMask |= uint16_t(input[44]) << 6;
    candidate.beaconMask |= uint16_t(input[45]) << 6;
    candidate.relicMask |= uint16_t(input[46]) << 6;
    for (unsigned i = 0; i < kContinuationRegionCount; ++i) candidate.surveys[6 + i] = input[47 + i];
    candidate.alignmentMask = input[51]; candidate.flowIntake = input[52];
    candidate.flowBypass = input[53]; candidate.resonanceStep = input[54];
  }
  if (candidate.region >= (legacy ? kOriginalRegionCount : kRegionCount)) return false;
  const auto available = unlocks(candidate.beaconMask, candidate.continuationStarted);
  if (!(candidate.visitedMask & bit(0)) || !(candidate.visitedMask & bit(candidate.region)) ||
      (candidate.visitedMask & ~available) || (candidate.beaconMask & ~candidate.visitedMask) ||
      (candidate.relicMask & ~candidate.visitedMask)) return false;
  // Check every beacon's prerequisites independently of its own unlock effect.
  // Repaired checksums cannot manufacture a reachable route.
  if ((candidate.beaconMask & (bit(1) | bit(2))) && !(candidate.beaconMask & bit(0))) return false;
  if ((candidate.beaconMask & bit(3)) && (candidate.beaconMask & 7u) != 7u) return false;
  if ((candidate.beaconMask & (bit(4) | bit(5))) && !(candidate.beaconMask & bit(3))) return false;
  if (candidate.completed && (candidate.beaconMask & kAllOriginalRegions) != kAllOriginalRegions) return false;
  if (candidate.continuationStarted && !candidate.completed) return false;
  if (!candidate.continuationStarted && ((candidate.visitedMask | candidate.beaconMask | candidate.relicMask) & kAllContinuationRegions)) return false;
  if ((candidate.beaconMask & (bit(7) | bit(8))) && !(candidate.beaconMask & bit(6))) return false;
  if ((candidate.beaconMask & bit(9)) && (candidate.beaconMask & (bit(6)|bit(7)|bit(8))) != (bit(6)|bit(7)|bit(8))) return false;
  unsigned discoveries = countBits(candidate.beaconMask) + countBits(candidate.relicMask);
  for (unsigned i = 0; i < kRegionCount; ++i) {
    if ((candidate.surveys[i] & ~7u) ||
        (candidate.surveys[i] && !(candidate.visitedMask & bit(i))) ||
        ((candidate.beaconMask & bit(i)) && candidate.surveys[i] != 7u)) return false;
    discoveries += countBits(candidate.surveys[i]);
  }
  const bool aligned6 = (candidate.alignmentMask & 1u) != 0;
  const bool aligned9 = (candidate.alignmentMask & 2u) != 0;
  if (aligned6 != bool(candidate.surveys[6] & 4u) || aligned9 != bool(candidate.surveys[9] & 4u)) return false;
  if ((aligned6 && candidate.surveys[6] != 7u) || (aligned9 && candidate.surveys[9] != 7u)) return false;
  if ((candidate.flowIntake && !(candidate.surveys[7] & 1u)) || (candidate.flowBypass && !(candidate.surveys[7] & 2u))) return false;
  if ((candidate.surveys[7] & 4u) && (candidate.surveys[7] & 3u) != 3u) return false;
  if ((candidate.beaconMask & bit(7)) && (candidate.flowIntake != 2 || candidate.flowBypass != 1)) return false;
  if (candidate.resonanceStep && (candidate.surveys[8] & 3u) != 3u) return false;
  if ((candidate.resonanceStep == 3) != bool(candidate.surveys[8] & 4u)) return false;
  if (candidate.continuationCompleted && (!candidate.continuationStarted ||
      (candidate.beaconMask & kAllContinuationRegions) != kAllContinuationRegions)) return false;
  const unsigned milestones = unsigned(candidate.completed) + unsigned(candidate.continuationStarted) + unsigned(candidate.continuationCompleted);
  // The first two remembered notes change persistent sequence state without
  // adding a survey page. Their accepted transitions must still be counted.
  if (candidate.interactions < discoveries + milestones + std::min(unsigned(candidate.resonanceStep), 2u)) return false;
  options.brightness = input[39]; options.sensitivity = input[40]; options.speed = input[41];
  if (options.brightness < 20 || options.brightness > 100 || options.sensitivity < 1 || options.sensitivity > 5 || options.speed > 2) return false;
  options.reducedMotion = input[42] & 1; options.leftHanded = input[42] & 2;
  options.showHints = input[42] & 4; options.showCompass = input[42] & 8;
  options.highContrast = input[42] & 16; options.invertSteering = input[42] & 32;
  progress_ = candidate; settings_ = options;
  return true;
}

static_assert(sizeof(Progress) < 128, "Campaign progress must stay compact");
static_assert(sizeof(Campaign) < 256, "Campaign should not consume the scene arena");
} // namespace wander
