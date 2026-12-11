#include "wander/campaign.h"
#include "wander/living.h"

#include <algorithm>
#include <cstring>

namespace wander {
namespace {
constexpr uint16_t bit(unsigned n) { return uint16_t(1u << n); }
unsigned countBits(unsigned value) {
  unsigned count = 0;
  for (; value; value &= value - 1u) ++count;
  return count;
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

namespace {
void encodeOriginalFields(uint8_t* out, const Progress& p, const Settings& s, unsigned regionLimit) {
  put32(out + 8, p.seed); put32(out + 12, p.elapsedMs);
  put32(out + 16, p.distanceQ8); put32(out + 20, p.interactions);
  const bool relocate = p.region >= regionLimit;
  const unsigned safeRegion = regionLimit == kOriginalRegionCount ? 0 : regionLimit==kLivingFirstRegion ? kHiddenFirstRegion : kOriginalRegionCount;
  put16(out + 24, unsigned(relocate ? kCampQ8 : p.xQ8));
  const int lane=regionLimit==kRegionCount||!supportsFreeWalk(p.region)?int(p.laneQ8):
                 std::clamp(int(p.laneQ8),-kMaxLaneQ8,kMaxLaneQ8);
  put16(out + 26, uint16_t(relocate ? 0 : lane));
  out[28] = uint8_t(relocate ? safeRegion : p.region);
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
void encodeFarFields(uint8_t* out, const Progress& p) {
  out[43] = uint8_t((p.continuationStarted ? 1 : 0) | (p.continuationCompleted ? 2 : 0));
  out[44] = uint8_t((p.visitedMask >> 6) & 15u);
  out[45] = uint8_t((p.beaconMask >> 6) & 15u);
  out[46] = uint8_t((p.relicMask >> 6) & 15u);
  for (unsigned i = 0; i < kContinuationRegionCount; ++i) out[47 + i] = p.surveys[6 + i];
  out[51] = p.alignmentMask; out[52] = p.flowIntake;
  out[53] = p.flowBypass; out[54] = p.resonanceStep;
}
void encodeHiddenFields(uint8_t* out, const Progress& p) {
  out[128] = uint8_t((p.hiddenStarted ? 1 : 0) | (p.hiddenCompleted ? 2 : 0) |
                    (((p.visitedMask >> kHiddenFirstRegion) & 15u) << 2));
  out[129] = p.hiddenSolvedMask;
  out[130] = p.region>=kLivingFirstRegion ? 0 : p.routeEdge;
  put16(out + 131, uint16_t(p.region>=kLivingFirstRegion ? 0 : p.routeLateralQ8));
  for (unsigned i = 0; i < kHiddenRegionCount; ++i) {
    put16(out + 133 + 2*i, p.hiddenFound[i]);
    put16(out + 141 + 2*i, p.hiddenRoutes[i]);
  }
  out[149] = p.meridianBearing; out[150] = p.deltaGate;
  out[151] = p.worksRelayA; out[152] = p.worksRelayB;
  out[153] = p.crossingSetting;
}
void beginPayload(uint8_t* out, size_t size, unsigned version) {
  std::memset(out, 0, size); std::memcpy(out, "CYDW", 4);
  put16(out + 4, version); put16(out + 6, unsigned(size));
}
void finishPayload(uint8_t* out, size_t size) {
  put32(out + size - 4, crc32(out, size - 4));
}
} // namespace
size_t Campaign::serialize(uint8_t* out, size_t capacity) const {
  if (!out || capacity < kSaveSize) return 0;
  beginPayload(out, kSaveSize, kSaveVersion);
  encodeOriginalFields(out, progress_, settings_, kRegionCount);
  encodeFarFields(out, progress_);
  encodeHiddenFields(out, progress_);
  // A v4 route position is shared across all graph reaches; the v3 recovery
  // helper deliberately zeroes it when exporting from a Rainward position.
  out[130]=progress_.routeEdge;put16(out+131,uint16_t(progress_.routeLateralQ8));
  out[160]=uint8_t((progress_.livingStarted?1:0)|(progress_.livingCompleted?2:0)|(((progress_.visitedMask>>14)&3u)<<2));
  out[161]=progress_.rainIntake;out[162]=progress_.rainBypass;out[163]=progress_.rainRepairs;
  for(unsigned i=0;i<2;++i){put16(out+164+2*i,progress_.livingFound[i]);put16(out+168+2*i,progress_.livingRoutes[i]);}
  finishPayload(out, kSaveSize);
  return kSaveSize;
}
size_t Campaign::serializeLegacy(uint8_t* out, size_t capacity) const {
  if (!out || capacity < kLegacySaveSize) return 0;
  beginPayload(out, kLegacySaveSize, 1);
  encodeOriginalFields(out, progress_, settings_, kOriginalRegionCount);
  finishPayload(out, kLegacySaveSize);
  return kLegacySaveSize;
}
size_t Campaign::serializeFarLanterns(uint8_t* out, size_t capacity) const {
  if (!out || capacity < kFarSaveSize) return 0;
  beginPayload(out, kFarSaveSize, 2);
  encodeOriginalFields(out, progress_, settings_, kHiddenFirstRegion);
  encodeFarFields(out, progress_);
  finishPayload(out, kFarSaveSize);
  return kFarSaveSize;
}
size_t Campaign::serializeHiddenWays(uint8_t* out, size_t capacity) const {
  if(!out||capacity<kHiddenSaveSize)return 0;
  beginPayload(out,kHiddenSaveSize,3);
  encodeOriginalFields(out,progress_,settings_,kLivingFirstRegion);
  encodeFarFields(out,progress_);encodeHiddenFields(out,progress_);
  finishPayload(out,kHiddenSaveSize);return kHiddenSaveSize;
}
bool Campaign::deserialize(const uint8_t* input, size_t size) {
  const bool legacy = size == kLegacySaveSize;
  const bool far = size == kFarSaveSize;
  const bool hidden = size == kHiddenSaveSize;
  const bool living = size == kSaveSize;
  const bool graph = hidden || living;
  if (!input || (!legacy && !far && !graph) || std::memcmp(input, "CYDW", 4) != 0 ||
      get16(input + 4) != (legacy ? 1u : far ? 2u : hidden ? 3u : kSaveVersion) || get16(input + 6) != size ||
      get32(input + size - 4) != crc32(input, size - 4)) return false;
  // Bytes reserved by admitted older schemas never become an implicit extension.
  // Version 3 starts at offset128; the old CRC location124..127 is now reserved.
  for (size_t i = legacy ? 43 : 55; i < (graph ? 128 : size - 4); ++i)
    if (input[i] != 0) return false;
  if (graph && (input[154] || input[155])) return false;
  if (living) for(unsigned i=156;i<160;++i) if(input[i]) return false;
  if ((input[38] & ~3u) || (input[42] & ~63u) ||
      (input[29] & ~kAllOriginalRegions) || (input[30] & ~kAllOriginalRegions) ||
      (input[31] & ~kAllOriginalRegions)) return false;
  Progress candidate;
  Settings options;
  candidate.seed = get32(input + 8); candidate.elapsedMs = get32(input + 12);
  candidate.distanceQ8 = get32(input + 16); candidate.interactions = get32(input + 20);
  const int x = int(get16(input + 24)), lane = signed16(get16(input + 26));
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
  if (graph) {
    if (input[128] & ~63u) return false;
    candidate.hiddenStarted = input[128] & 1u;
    candidate.hiddenCompleted = input[128] & 2u;
    candidate.visitedMask |= uint16_t((input[128] >> 2) & 15u) << kHiddenFirstRegion;
    candidate.hiddenSolvedMask = input[129];
    candidate.routeEdge = input[130];
    candidate.routeLateralQ8 = int16_t(signed16(get16(input + 131)));
    for (unsigned i = 0; i < kHiddenRegionCount; ++i) {
      candidate.hiddenFound[i] = uint16_t(get16(input + 133 + 2*i));
      candidate.hiddenRoutes[i] = uint16_t(get16(input + 141 + 2*i));
    }
    candidate.meridianBearing = input[149]; candidate.deltaGate = input[150];
    candidate.worksRelayA = input[151]; candidate.worksRelayB = input[152];
    candidate.crossingSetting = input[153];
  }
  if(living){
    if(input[160]&~15u)return false;
    candidate.livingStarted=input[160]&1u;candidate.livingCompleted=input[160]&2u;
    candidate.visitedMask|=uint16_t((input[160]>>2)&3u)<<14;
    candidate.rainIntake=input[161];candidate.rainBypass=input[162];candidate.rainRepairs=input[163];
    for(unsigned i=0;i<2;++i){candidate.livingFound[i]=uint16_t(get16(input+164+2*i));candidate.livingRoutes[i]=uint16_t(get16(input+168+2*i));}
  }
  if (candidate.region >= (legacy ? kOriginalRegionCount : far ? kHiddenFirstRegion : hidden ? kLivingFirstRegion : kRegionCount)) return false;
  int laneLimit=kMaxLaneQ8;
#ifdef WANDER_FREE_WALK
  if(living&&supportsFreeWalk(candidate.region))laneLimit=kFreeLaneQ8;
#endif
  if (candidate.region < kHiddenFirstRegion &&
      (x < kRouteStartQ8 || x > kRouteEndQ8 || lane < -laneLimit || lane > laneLimit)) return false;
  if (!validateHiddenState(candidate) || !validateLivingState(candidate)) return false;
  Campaign inspected; inspected.progress_ = candidate;
  const auto available = inspected.unlockedMask();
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
