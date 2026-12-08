#include "wander/campaign.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>

namespace wander {
namespace {
constexpr int q8(int cells) { return cells * 256; }
constexpr uint16_t rgb(unsigned r, unsigned g, unsigned b) {
  return uint16_t(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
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

const RegionDef kRegions[kRegionCount] = {
  {
    "Crystal Floodlands", "Where the journey begins", "renaissance", 0, 2,
    0x52454e41u, rgb(101, 224, 193),
    "The lantern routes have gone dark. Read three traces of the old keepers, then wake the shore beacon. Its light will reveal two paths beyond the water.",
    "The First Light",
    "A thread of mint light crosses the flood. Two answers return: one from the basalt nave, one from the living hills. The atlas begins to remember.",
    "Tideglass Compass",
    "The needle points toward a remembered home, not north. Someone scratched a promise into its rim: no traveller will be left without a way back.",
    {
      {"Moonwell", "Rain rests inside a ring of crystal. The first keepers measured tides here. Their final mark says: a path survives as long as someone walks it.", q8(32), 0},
      {"The Listening Stones", "These pillars carry sound through the shallows. Three patient notes unlock the lantern's memory. You sketch their spacing in the atlas.", q8(49), q8(-1)},
      {"Keeper's Anchorage", "A mooring still holds an empty boat. Its log names six distant beacons and a shared home. The last page has space for the traveller who returns.", q8(70), q8(1)}
    }, q8(58), q8(-2), q8(89)
  },
  {
    "Basalt Cathedral", "A song held in stone", "renaissance", 1, 6,
    0x52454e41u, rgb(231, 183, 100),
    "Follow the dark nave between the organ columns. The keeper left a song in three places; the stone lantern will answer when you have heard them all.",
    "The Resonant Light",
    "The columns answer in a deep, steady chord. You have restored the atlas's voice. Beyond the nave, the returning echo asks for the light of living things.",
    "Hollow Chime",
    "A tiny bell without a clapper. Held to your ear, it carries the entire cathedral. Its maker knew that silence could be a kind of music.",
    {
      {"Procession Steps", "The worn steps carry no royal names. Every pilgrim carved a different sign, but all point toward the same open doorway. You copy the oldest three.", q8(33), q8(1)},
      {"The Organ Pipes", "Wind presses through basalt columns cut to unequal heights. Their intervals match the listening stones on the shore. The keepers built a conversation.", q8(51), 0},
      {"Unfinished Arch", "One stone was never placed. Through the gap, the sky completes the arch. The inscription reads: leave room for the world to answer.", q8(72), q8(-1)}
    }, q8(60), q8(2), q8(90)
  },
  {
    "Mycelial Expanse", "The hills remember rain", "renaissance", 2, 7,
    0x52454e41u, rgb(168, 213, 115),
    "The living hills glow beneath their broad crowns. Read the three traces of the garden keeper and carry their patient light back to the network.",
    "The Growing Light",
    "Light spreads through the roots, slow and certain. Stone and garden now answer together. A clear blue route appears, descending toward Cloudfall Gorge.",
    "Seed of Tomorrow",
    "The seed is warm despite the cool air. A paper sleeve says: plant this after the last storm. For now, the atlas will keep it safe.",
    {
      {"Spore Lanterns", "Each small glow belongs to a larger hidden thread. The keeper charted their pulses and found that the hills shared water with their driest neighbour.", q8(31), q8(-1)},
      {"Root Library", "Marks on living bark record seasons rather than dates. A difficult winter takes only one line; the first flower after it fills an entire page.", q8(50), q8(1)},
      {"The Patient Crown", "The oldest crown shelters a circle of saplings. Nothing grows beneath it in haste. Its keeper's lesson is simple: shelter first, then reach for light.", q8(73), 0}
    }, q8(61), q8(-2), q8(91)
  },
  {
    "Cloudfall Gorge", "Follow the falling sky", "expedition", 0, 2,
    0x45585045u, rgb(114, 186, 241),
    "Stone and garden have opened the blue descent. Three watermarks hold the canyon keeper's route. Read them before you call the beacon below.",
    "The Flowing Light",
    "The gorge carries your light downstream. Across the atlas, two final paths unfold: the city's patient towers and the dunes that hold the evening sky.",
    "Cloud in a Vial",
    "A breath of mist circles inside the sealed glass. It never settles. The keeper carried it into the desert to remember the sound of falling water.",
    {
      {"Rainward Ledge", "The stone is polished by rain arriving sideways. Small channels guide every drop toward the route below. Even the narrowest ledge has a purpose.", q8(32), q8(1)},
      {"The Blue Descent", "Stripes in the canyon wall count forgotten floods. Between two great storms, someone carved a small house. People lived here; they were not only passing.", q8(52), q8(-1)},
      {"Farwater Gauge", "The gauge marks the safe depth for travellers. Its final line reads: when the way is uncertain, send a light ahead, and wait for its reply.", q8(74), 0}
    }, q8(62), q8(2), q8(92)
  },
  {
    "Obsidian Metropolis", "A city waiting for dawn", "expedition", 1, 0,
    0x45585045u, rgb(240, 151, 131),
    "The broad avenues are quiet, but the city has kept its windows lit. Three records explain who the lights were for. Find them, then wake the civic beacon.",
    "The Welcoming Light",
    "Windows answer from tower to tower. The city was never waiting for a ruler. It was waiting for a traveller to see the light and know there was room inside.",
    "An Unsent Letter",
    "The address is simply: whoever comes next. Inside is a map, a pressed leaf and one sentence: I hope the road was kind to you.",
    {
      {"Lantern Avenue", "Each lamp carries a different household's mark. On the first night of winter, the whole avenue lit together so no returning worker would walk alone.", q8(34), 0},
      {"The Empty Station", "The departure board has been carefully erased. Beside it, an arrival time remains: whenever you are ready. You add the station to the atlas.", q8(53), q8(1)},
      {"Common Sky Plaza", "The tallest towers step back from this open square. The city's first rule reserved a piece of sky for everyone, including those with no roof of their own.", q8(75), q8(-1)}
    }, q8(63), q8(-2), q8(93)
  },
  {
    "Spectral Dunes", "Where distance becomes light", "expedition", 2, 3,
    0x45585045u, rgb(200, 164, 243),
    "Beyond the last stone, the ridges hold the colours of evening. Read three traces of the horizon keeper. The final lantern waits where the dunes open out.",
    "The Horizon Light",
    "The beacon sends a violet line across the ridges. No light is brightest alone. When all six answer, return to the shore camp and complete the lantern atlas.",
    "The Last Star Chart",
    "The chart has one empty constellation. Its margin says: leave a place for what you have not seen yet. You keep the empty space.",
    {
      {"Glasswind Ridge", "The wind has sorted the sand into bands of glass. The keeper read their colours as a weather map, then shared the route with everyone who arrived.", q8(35), q8(-1)},
      {"The Buried Dial", "Only the upper arc remains above the sand. It measures the length of a shadow, not the hour. Travel, its maker thought, should leave time for looking.", q8(54), 0},
      {"Unwritten Horizon", "At the last marker, the keeper left no directions. Instead: you now know enough to choose. Carry your light home, then follow a path of your own.", q8(76), q8(1)}
    }, q8(64), q8(2), q8(94)
  }
};

const RegionDef& regionDefinition(unsigned region) {
  return kRegions[region < kRegionCount ? region : 0];
}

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
