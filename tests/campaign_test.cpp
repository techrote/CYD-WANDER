#include "wander/campaign.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>

namespace {
unsigned checks = 0;
#define CHECK(expr) do { ++checks; if (!(expr)) { \
  std::cerr << "FAIL " << __FILE__ << ':' << __LINE__ << ": " << #expr << '\n'; \
  std::exit(1); } } while (false)
using Bytes = std::array<uint8_t, wander::kSaveSize>;
Bytes save(const wander::Campaign& game) {
  Bytes bytes{};
  CHECK(game.serialize(bytes.data(), bytes.size()) == bytes.size());
  return bytes;
}
void checksum(Bytes& bytes) {
  uint32_t crc = ~uint32_t(0);
  for (unsigned n = 0; n < wander::kSaveSize - 4; ++n) {
    crc ^= bytes[n];
    for (unsigned k = 0; k < 8; ++k)
      crc = (crc & 1u) ? (crc >> 1) ^ 0xedb88320u : crc >> 1;
  }
  crc = ~crc;
  for (unsigned n = 0; n < 4; ++n) bytes[wander::kSaveSize - 4 + n] = uint8_t(crc >> (8 * n));
}
void at(wander::Campaign& game, int x, int lane = 0) { game.updateLocation(x, lane, 17); }
void survey(wander::Campaign& game, unsigned point) {
  const auto& p = game.region().landmarks[point];
  at(game, p.xQ8, p.laneQ8);
  CHECK(game.nearby().kind == wander::InteractionKind::Landmark);
  CHECK(game.nearby().index == point);
  CHECK(game.interact().kind == wander::EventKind::Surveyed);
  CHECK(game.discovered(game.currentRegion(), point));
  CHECK(game.interact().kind == wander::EventKind::Revisited);
}
void light(wander::Campaign& game, unsigned r, bool relic = false) {
  CHECK(game.enterRegion(r));
  CHECK(game.state().xQ8 == wander::kCampQ8);
  CHECK(game.state().laneQ8 == 0);
  at(game, game.region().beaconXQ8);
  const auto before = save(game);
  CHECK(game.nearby().kind == wander::InteractionKind::Beacon);
  CHECK(!game.nearby().available);
  CHECK(game.interact().kind == wander::EventKind::BeaconLocked);
  CHECK(save(game) == before);
  // A player may backtrack or survey in any order.
  for (unsigned point : {2u, 0u, 1u}) survey(game, point);
  if (relic) {
    at(game, game.region().relicXQ8, 0);
    CHECK(game.nearby().kind == wander::InteractionKind::None);
    at(game, game.region().relicXQ8, game.region().relicLaneQ8);
    CHECK(game.nearby().kind == wander::InteractionKind::Relic);
    CHECK(game.interact().kind == wander::EventKind::RelicFound);
    CHECK(game.interact().kind == wander::EventKind::Revisited);
  }
  at(game, game.region().beaconXQ8);
  CHECK(game.nearby().available);
  CHECK(game.interact().kind == wander::EventKind::BeaconLit);
  CHECK(game.lit(r));
  CHECK(game.interact().kind == wander::EventKind::Revisited);
}
void rejectWithoutMutation(wander::Campaign& game, Bytes bytes) {
  const auto before = save(game);
  CHECK(!game.deserialize(bytes.data(), bytes.size()));
  CHECK(save(game) == before);
}
void validateCopy(const wander::Campaign& game) {
  const auto bytes = save(game);
  wander::Campaign copy;
  CHECK(copy.deserialize(bytes.data(), bytes.size()));
  CHECK(save(copy) == bytes);
  CHECK(std::strcmp(copy.objective(), game.objective()) == 0);
}
void campaignRoute(bool collectRelics) {
  wander::Campaign game;
  CHECK(game.unlockedMask() == 1);
  CHECK(game.state().visitedMask == 1);
  CHECK(game.completionPercent() == 0);
  CHECK(game.nearby().kind == wander::InteractionKind::Camp);
  CHECK(game.interact().kind == wander::EventKind::Rested);
  const auto initial = save(game);
  for (unsigned r : {1u, 2u, 3u, 4u, 5u, 6u, 255u}) CHECK(!game.enterRegion(r));
  CHECK(save(game) == initial);
  CHECK(!game.unlocked(256) && !game.visited(256) && !game.lit(256));
  CHECK(!game.hasRelic(256) && !game.discovered(256, 0) && !game.discovered(0, 256));
  CHECK(game.surveyCount(256) == 0);
  CHECK(game.objectiveXQ8() == game.region().landmarks[0].xQ8);
  // Time alone must never discover content or unlock anything.
  game.updateLocation(wander::kCampQ8, 0, 100000000);
  CHECK(game.totalSurveys() == 0 && game.unlockedMask() == 1);
  light(game, 0, collectRelics);
  CHECK(game.unlockedMask() == 7 && game.objectiveRegion() == 1);
  validateCopy(game);
  const unsigned firstBranch = collectRelics ? 1u : 2u;
  const unsigned secondBranch = collectRelics ? 2u : 1u;
  light(game, firstBranch, collectRelics);
  CHECK(game.unlockedMask() == 7 && game.objectiveRegion() == secondBranch);
  CHECK(!game.enterRegion(3));
  validateCopy(game);
  light(game, secondBranch, collectRelics);
  CHECK(game.unlockedMask() == 15 && game.objectiveRegion() == 3);
  light(game, 3, collectRelics);
  CHECK(game.unlockedMask() == 63 && game.objectiveRegion() == 4);
  validateCopy(game);
  light(game, collectRelics ? 4u : 5u, collectRelics);
  light(game, collectRelics ? 5u : 4u, collectRelics);
  CHECK(game.allBeaconsLit() && !game.state().completed);
  CHECK(game.totalSurveys() == 18 && game.beaconCount() == 6);
  CHECK(game.objectiveRegion() == 0 && game.objectiveXQ8() == wander::kCampQ8);
  CHECK(game.enterRegion(0));
  CHECK(game.interact().kind == wander::EventKind::JourneyComplete);
  CHECK(game.state().completed);
  CHECK(game.interact().kind == wander::EventKind::Rested);
  CHECK(game.state().interactions == (collectRelics ? 31u : 25u));
  CHECK(game.completionPercent() == (collectRelics ? 100u : 80u));
  validateCopy(game);
  // Postgame is still playable; every unfinished optional relic has a hint.
  if (!collectRelics) {
    CHECK(std::strstr(game.objective(), "left lane"));
    CHECK(game.objectiveXQ8() == game.region().relicXQ8);
    CHECK(game.objectiveLaneQ8() == game.region().relicLaneQ8);
    for (unsigned r = 0; r < wander::kOriginalRegionCount; ++r) {
      CHECK(game.enterRegion(r));
      at(game, game.region().relicXQ8, game.region().relicLaneQ8);
      CHECK(game.interact().kind == wander::EventKind::RelicFound);
    }
    CHECK(game.completionPercent() == 100 && game.relicCount() == 6);
    CHECK(std::strstr(game.objective(), "Wander freely"));
  }
  for (unsigned r = 0; r < wander::kOriginalRegionCount; ++r) CHECK(game.enterRegion(r));
  validateCopy(game);
}
void codec() {
  wander::Campaign game;
  auto settings = game.settings();
  settings.brightness = 24; settings.speed = 2; settings.sensitivity = 5;
  settings.reducedMotion = true; settings.leftHanded = true;
  settings.showHints = false; settings.showCompass = false;
  settings.highContrast = true; settings.invertSteering = true;
  game.setSettings(settings);
  game.markHelpSeen();
  light(game, 0, true);
  CHECK(game.enterRegion(2));
  survey(game, 1);
  at(game, 57 * 256 + 71, -713);
  const auto good = save(game);
  CHECK(game.serialize(nullptr, wander::kSaveSize) == 0);
  std::array<uint8_t, wander::kSaveSize + 8> boundary{};
  boundary.fill(0xa5);
  CHECK(game.serialize(boundary.data(), wander::kSaveSize - 1) == 0);
  CHECK(boundary[0] == 0xa5);
  CHECK(game.serialize(boundary.data(), boundary.size()) == wander::kSaveSize);
  CHECK(boundary[wander::kSaveSize] == 0xa5);
  CHECK(!game.deserialize(nullptr, wander::kSaveSize));
  CHECK(!game.deserialize(good.data(), wander::kSaveSize - 1));
  CHECK(!game.deserialize(boundary.data(), boundary.size()));
  validateCopy(game);
  // Every single bit of an otherwise valid packet is protected by its CRC
  // and/or fixed header. A rejection must not partially mutate current state.
  for (unsigned byte = 0; byte < good.size(); ++byte) for (unsigned b = 0; b < 8; ++b) {
    auto bad = good; bad[byte] ^= uint8_t(1u << b);
    rejectWithoutMutation(game, bad);
  }
  // Deliberately re-checksummed but semantically impossible records.
  const unsigned invalidFields[][2] = {
    {4, wander::kSaveVersion + 1}, {6, 79}, {25, 0}, {27, 0x7f},
    {28, 6}, {29, 0}, {29, 63}, {30, 63}, {31, 63}, {32, 8},
    {33, 7}, {38, 1}, {38, 4}, {39, 19}, {39, 101}, {40, 0},
    {40, 6}, {41, 3}, {42, 64}, {43, 1}, {75, 1}
  };
  for (const auto& change : invalidFields) {
    auto bad = good; bad[change[0]] = uint8_t(change[1]); checksum(bad);
    rejectWithoutMutation(game, bad);
  }
  auto noInteractions = good;
  for (unsigned i = 20; i < 24; ++i) noInteractions[i] = 0;
  checksum(noInteractions); rejectWithoutMutation(game, noInteractions);
  auto beaconWithoutSurvey = good; beaconWithoutSurvey[32] = 3;
  checksum(beaconWithoutSurvey); rejectWithoutMutation(game, beaconWithoutSurvey);
  wander::Campaign copy;
  CHECK(copy.deserialize(good.data(), good.size()));
  CHECK(copy.settings().brightness == 24 && copy.settings().sensitivity == 5 && copy.settings().speed == 2);
  CHECK(copy.settings().reducedMotion && copy.settings().leftHanded && copy.settings().highContrast && copy.settings().invertSteering);
  CHECK(!copy.settings().showCompass && !copy.settings().showHints && copy.state().helpSeen);
  CHECK(copy.state().laneQ8 == -713 && copy.state().xQ8 == 57 * 256 + 71);
  copy.newJourney(123);
  CHECK(copy.state().seed == 123 && copy.totalSurveys() == 0 && copy.unlockedMask() == 1);
  CHECK(copy.settings().brightness == 24 && copy.settings().invertSteering);
  CHECK(!copy.state().helpSeen && !copy.state().completed);
  CHECK(copy.seedForRegion(0) != game.seedForRegion(0));
  CHECK(copy.seedForRegion(0) == copy.seedForRegion(0));
  CHECK(game.seedForRegion(0) == wander::kRegions[0].seed);
}
void robustness() {
  wander::Campaign game;
  game.updateLocation(std::numeric_limits<int>::max(), std::numeric_limits<int>::min(), std::numeric_limits<uint32_t>::max());
  CHECK(game.state().xQ8 == wander::kRouteEndQ8 && game.state().laneQ8 == -wander::kMaxLaneQ8);
  game.updateLocation(std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), 100);
  CHECK(game.state().xQ8 == wander::kRouteStartQ8 && game.state().laneQ8 == wander::kMaxLaneQ8);
  CHECK(game.state().elapsedMs == std::numeric_limits<uint32_t>::max());
  CHECK(game.interact().kind == wander::EventKind::None);
  auto settings = game.settings();
  settings.brightness = 0; settings.sensitivity = 0; settings.speed = 255;
  game.setSettings(settings);
  CHECK(game.settings().brightness == 20 && game.settings().sensitivity == 1 && game.settings().speed == 2);
  validateCopy(game);
  uint32_t random = 0x12345678;
  const auto original = save(game);
  for (unsigned trial = 0; trial < 2000; ++trial) {
    Bytes junk{};
    for (auto& byte : junk) {
      random ^= random << 13; random ^= random >> 17; random ^= random << 5;
      byte = uint8_t(random);
    }
    CHECK(!game.deserialize(junk.data(), junk.size()));
    CHECK(save(game) == original);
  }
}
void content() {
  auto prose = [](const char* text) {
    CHECK(text && std::strlen(text) > 0 && std::strlen(text) <= 180);
    for (const char* p = text; *p; ++p) CHECK(*p >= 32 && *p <= 126);
  };
  for (unsigned r = 0; r < wander::kRegionCount; ++r) {
    const auto& def = wander::kRegions[r];
    CHECK(std::strlen(def.name) <= 24);
    CHECK(std::strlen(def.beaconName) <= 24);
    CHECK(std::strlen(def.relicName) <= 24);
    CHECK(def.preset < (r < wander::kOriginalRegionCount ? 3 : r < wander::kLivingFirstRegion ? 4 : 6) && def.palette < 8);
    prose(def.introduction); prose(def.beaconText); prose(def.relicText);
    for (const auto& point : def.landmarks) {
      CHECK(std::strlen(point.name) <= 24); prose(point.text);
      CHECK(point.xQ8 > wander::kCampQ8 + 4 * 256 && point.xQ8 < def.beaconXQ8 - 4 * 256);
      CHECK(std::abs(int(point.laneQ8)) <= wander::kMaxLaneQ8);
    }
    CHECK(def.relicXQ8 > def.landmarks[1].xQ8 + 4 * 256);
    CHECK(def.relicXQ8 < def.landmarks[2].xQ8 - 4 * 256);
    CHECK(std::abs(int(def.relicLaneQ8)) <= wander::kMaxLaneQ8);
    CHECK(def.beaconXQ8 <= wander::kRouteEndQ8 - 3 * 256);
  }
}
} // namespace

int main() {
  content(); campaignRoute(false); campaignRoute(true); codec(); robustness();
  std::cout << "PASS campaign: " << checks << " checks; both branch orders, optional relics, ending/postgame, atomic save rejection and content reachability\n";
}
