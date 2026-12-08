#include "wander/game.h"

#include <array>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace {
unsigned checks = 0;
#define CHECK(expr) do { ++checks; if (!(expr)) { \
  std::cerr << "FAIL " << __FILE__ << ':' << __LINE__ << ": " << #expr << '\n'; \
  std::exit(1); } } while (false)
using wander::Game;
using wander::Key;
using wander::Screen;
using wander::UiAction;
using Save = std::array<uint8_t, wander::kSaveSize>;

void press(Game& game, Key key) { game.key(key, true); game.key(key, false); }
void click(Game& game, UiAction action) {
  game.pointer(false, 0, 0);
  for (int y = 0; y < wander::kHeight; ++y) for (int x = 0; x < wander::kWidth; ++x) {
    if (wander::hitTest(game.ui(), x, y) == action) {
      game.pointer(true, x, y); game.pointer(false, x, y); return;
    }
  }
  std::cerr << "Missing UI action " << unsigned(action) << " in screen " << unsigned(game.ui().screen) << '\n';
  CHECK(false);
}
void closeStory(Game& game) {
  for (unsigned guard = 0; guard < 4 && game.ui().screen != Screen::Explore; ++guard) {
    CHECK(game.ui().screen == Screen::Dialogue || game.ui().screen == Screen::Help || game.ui().screen == Screen::Ending);
    press(game, Key::Enter);
  }
  CHECK(game.ui().screen == Screen::Explore);
  game.pointer(false, 0, 0);
}
void begin(Game& game) {
  CHECK(game.initialize()); CHECK(game.ready());
  CHECK(game.ui().screen == Screen::Title && !game.ui().hasSave);
  click(game, UiAction::NewJourney);
  CHECK(game.ui().screen == Screen::Dialogue);
  closeStory(game);
  CHECK(game.world().arenaUsed() == wander::kWorldBytes);
}
Save save(const Game& game) {
  Save bytes{}; CHECK(game.save(bytes.data(), bytes.size()) == bytes.size()); return bytes;
}
void releaseMovement(Game& game) {
  for (Key key : {Key::Forward, Key::Backward, Key::Left, Key::Right}) game.key(key, false);
}
void drive(Game& game, int goalX, int goalLane = 0) {
  CHECK(game.ui().screen == Screen::Explore);
  int previousLane = game.world().pose().laneQ8;
  int velocity = 0, direction = 1;
  unsigned steps = 0;
  for (; steps < 6000; ++steps) {
    const auto pose = game.world().pose();
    const int dx = goalX - pose.xQ8, laneError = goalLane - pose.laneQ8;
    if (std::abs(dx) <= 144 && std::abs(laneError) <= 112) break;
    if (dx > 192) direction = 1;
    else if (dx < -192) direction = -1;
    // Closed-loop steering through ordinary held controls. Damping allows the
    // native camera's yaw to settle without teleporting or changing its pose.
    const int correction = (laneError - velocity * 28) * direction;
    const int steer = correction > 28 ? 1 : correction < -28 ? -1 : 0;
    game.key(Key::Forward, direction > 0);
    game.key(Key::Backward, direction < 0);
    game.key(Key::Left, steer < 0);
    game.key(Key::Right, steer > 0);
    game.advance(17);
    const auto after = game.world().pose();
    velocity = after.laneQ8 - previousLane; previousLane = after.laneQ8;
    CHECK(after.xQ8 >= wander::kRouteStartQ8 && after.xQ8 <= wander::kRouteEndQ8);
    CHECK(after.laneQ8 >= -wander::kMaxLaneQ8 && after.laneQ8 <= wander::kMaxLaneQ8);
    CHECK(game.ui().screen == Screen::Explore);
  }
  releaseMovement(game);
  if (steps == 6000) {
    const auto p = game.world().pose();
    std::cerr << "Route stalled region=" << game.campaign().currentRegion() << " goal="
      << goalX << ',' << goalLane << " pose=" << p.xQ8 << ',' << p.laneQ8 << "\n";
  }
  CHECK(steps < 6000);
  CHECK(game.campaign().state().xQ8 == game.world().pose().xQ8);
  CHECK(game.campaign().state().laneQ8 == game.world().pose().laneQ8);
}
void travel(Game& game, unsigned region) {
  press(game, Key::Atlas); CHECK(game.ui().screen == Screen::Atlas);
  click(game, UiAction(unsigned(UiAction::SelectRegion0) + region));
  CHECK(game.ui().selectedRegion == region && game.ui().canTravel);
  click(game, UiAction::Travel);
  closeStory(game);
  CHECK(game.campaign().currentRegion() == region && game.world().region() == region);
  CHECK(game.world().pose().xQ8 == wander::kCampQ8);
  CHECK(game.world().pose().laneQ8 == 0);
}
void survey(Game& game, unsigned index) {
  const auto& point = game.campaign().region().landmarks[index];
  drive(game, point.xQ8, point.laneQ8);
  CHECK(game.campaign().nearby().kind == wander::InteractionKind::Landmark);
  CHECK(game.campaign().nearby().index == index);
  click(game, UiAction::Interact);
  CHECK(game.ui().screen == Screen::Dialogue);
  CHECK(game.campaign().discovered(game.campaign().currentRegion(), index));
  CHECK(game.needsSave());
  closeStory(game);
}
void fullJourney() {
  Game game; begin(game);
  unsigned regionOrder[] = {0, 2, 1, 3, 5, 4};
  for (unsigned region : regionOrder) {
    if (region) travel(game, region);
    survey(game, 0); survey(game, 1);
    const auto& def = game.campaign().region();
    drive(game, def.relicXQ8, def.relicLaneQ8);
    CHECK(game.campaign().nearby().kind == wander::InteractionKind::Relic);
    press(game, Key::Interact);
    CHECK(game.ui().screen == Screen::Dialogue && game.campaign().hasRelic(region));
    closeStory(game);
    survey(game, 2);
    drive(game, def.beaconXQ8);
    CHECK(game.campaign().nearby().kind == wander::InteractionKind::Beacon);
    CHECK(game.campaign().nearby().available);
    press(game, Key::Interact);
    CHECK(game.ui().screen == Screen::Dialogue && game.campaign().lit(region));
    closeStory(game);
    game.prepareFrame();
    std::array<uint16_t, wander::kWidth + 2> guarded{};
    guarded.front() = 0x1234; guarded.back() = 0x5678;
    for (int y = 0; y < wander::kHeight; ++y) {
      game.renderSpan(0, y, wander::kWidth, guarded.data() + 1);
      CHECK(guarded.front() == 0x1234 && guarded.back() == 0x5678);
    }
    // Resume must preserve exact authored route state and all discoveries.
    const auto bytes = save(game);
    Game restored; CHECK(restored.initialize(bytes.data(), bytes.size()));
    CHECK(restored.ui().hasSave && restored.ui().screen == Screen::Title);
    click(restored, UiAction::Continue);
    CHECK(restored.ui().screen == Screen::Explore);
    CHECK(save(restored) == bytes);
    CHECK(restored.world().pose().xQ8 == game.world().pose().xQ8);
    CHECK(restored.world().pose().laneQ8 == game.world().pose().laneQ8);
    std::cout << "  reached region " << region << ": 3 surveys, side-lane keepsake and beacon via actual controls\n";
  }
  CHECK(game.campaign().totalSurveys() == 18 && game.campaign().relicCount() == 6);
  CHECK(game.campaign().beaconCount() == 6 && !game.campaign().state().completed);
  press(game,Key::Menu);click(game,UiAction::ReturnCamp);
  CHECK(game.campaign().currentRegion()!=0);
  CHECK(std::strcmp(game.ui().action,"REST AT CAMP")==0);
  click(game,UiAction::Interact);
  CHECK(game.ui().screen==Screen::Dialogue&&!game.campaign().state().completed);
  closeStory(game);
  travel(game, 0);
  CHECK(std::strcmp(game.ui().action,"COMPLETE THE ATLAS")==0);
  click(game, UiAction::Interact);
  CHECK(game.ui().screen == Screen::Ending && game.campaign().state().completed);
  CHECK(game.campaign().completionPercent() == 100 && game.needsSave());
  closeStory(game);
  travel(game, 5);
  CHECK(game.campaign().state().completed && game.ui().screen == Screen::Explore);
  press(game, Key::Journal); CHECK(game.ui().screen == Screen::Journal);
  CHECK(game.ui().journalPages == 32);
  for (unsigned page = 1; page < game.ui().journalPages; ++page) click(game, UiAction::Next);
  CHECK(std::strcmp(game.ui().journalTitle, "THE LIGHTS ANSWER") == 0);
  click(game, UiAction::Back); CHECK(game.ui().screen == Screen::Explore);
  CHECK(game.campaign().state().distanceQ8 > 6u * 60u * 256u);
  CHECK(game.campaign().state().elapsedMs > 60000u);
}
void inputAndMenus() {
  Game game; begin(game);
  drive(game, 28 * 256);
  CHECK(game.campaign().nearby().kind == wander::InteractionKind::None);
  // The advertised bottom WALK/STOP action really starts and stops motion.
  const int start = game.world().pose().xQ8;
  click(game, UiAction::Interact); game.advance(100);
  CHECK(game.world().pose().xQ8 > start && game.ui().walking);
  click(game, UiAction::Interact);
  const int stopped = game.world().pose().xQ8; game.advance(100);
  CHECK(game.world().pose().xQ8 == stopped && !game.ui().walking);
  // A centre drag must not be interpreted as a tap toggle.
  game.pointer(true, 160, 120); game.pointer(true, 205, 145); game.pointer(false, 205, 145);
  game.advance(100); CHECK(game.world().pose().xQ8 == stopped);
  // Touch steering plus a menu transition must wait for a *valid* release.
  game.pointer(true, 40, 100); press(game, Key::Menu);
  CHECK(game.ui().screen == Screen::Pause);
  const auto paused = save(game); game.advance(100);
  CHECK(save(game) == paused);
  game.pointer(false, 100, 100, false);
  game.pointer(true, 100, 60); game.pointer(false, 100, 60, false);
  CHECK(game.ui().screen == Screen::Pause);
  game.pointer(false, 100, 60, true);
  click(game, UiAction::Help); CHECK(game.ui().screen == Screen::Help);
  click(game, UiAction::Back); CHECK(game.ui().screen == Screen::Pause);
  click(game, UiAction::Settings); CHECK(game.ui().screen == Screen::Settings);
  click(game, UiAction::CycleSpeed); CHECK(game.campaign().settings().speed == 2);
  click(game, UiAction::CycleBrightness); CHECK(game.campaign().settings().brightness == 100);
  click(game, UiAction::CycleSensitivity); CHECK(game.campaign().settings().sensitivity == 3);
  click(game, UiAction::ToggleLeftHanded); CHECK(game.campaign().settings().leftHanded);
  click(game, UiAction::ToggleInvert); CHECK(game.campaign().settings().invertSteering);
  click(game, UiAction::Next); CHECK(game.ui().settingsPage == 1);
  click(game, UiAction::ToggleCompass); CHECK(!game.campaign().settings().showCompass);
  click(game, UiAction::ToggleHints); CHECK(!game.campaign().settings().showHints);
  click(game, UiAction::ToggleMotion); CHECK(game.campaign().settings().reducedMotion);
  click(game, UiAction::ToggleContrast); CHECK(game.campaign().settings().highContrast);
  click(game, UiAction::Back); CHECK(game.ui().screen == Screen::Pause);
  click(game, UiAction::Resume); CHECK(game.ui().screen == Screen::Explore);
  // Dragging between bottom controls cannot invoke either action.
  game.pointer(false, 0, 0); game.pointer(true, 20, 220); game.pointer(true, 300, 220); game.pointer(false, 300, 220);
  CHECK(game.ui().screen == Screen::Explore);
  // Locked atlas choices are readable but have no travel action.
  press(game, Key::Atlas); click(game, UiAction::SelectRegion5);
  CHECK(game.ui().selectedRegion == 5 && !game.ui().canTravel);
  CHECK(wander::hitTest(game.ui(), 200, 220) == UiAction::None);
  click(game, UiAction::Back); CHECK(game.ui().screen == Screen::Explore);
  CHECK(game.ui().regionSurveys == game.campaign().surveyCount(game.campaign().currentRegion()));
  // Save failure is surfaced; a manual retry remains possible.
  game.saved(false); CHECK(game.ui().saveFailed && !game.needsSave());
  press(game, Key::Save); CHECK(game.needsSave());
  game.saved(true); CHECK(!game.ui().saveFailed && game.ui().hasSave);
  // Explicit held direction cannot escape either end of the real route.
  game.key(Key::Backward, true);
  for (unsigned k = 0; k < 800; ++k) game.advance(100);
  game.key(Key::Backward, false);
  CHECK(game.world().pose().xQ8 == wander::kRouteStartQ8);
  game.key(Key::Forward, true);
  for (unsigned k = 0; k < 800; ++k) game.advance(100);
  game.key(Key::Forward, false);
  CHECK(game.world().pose().xQ8 == wander::kRouteEndQ8);
  press(game, Key::Menu); click(game, UiAction::ReturnCamp);
  CHECK(game.world().pose().xQ8 == wander::kCampQ8 && game.ui().screen == Screen::Explore);
}
void newJourneyKeepsSettings() {
  Game game;begin(game);survey(game,0);
  press(game,Key::Menu);click(game,UiAction::Settings);
  for(UiAction action:{UiAction::CycleSpeed,UiAction::CycleBrightness,UiAction::CycleSensitivity,UiAction::ToggleLeftHanded,UiAction::ToggleInvert})click(game,action);
  click(game,UiAction::Next);
  for(UiAction action:{UiAction::ToggleCompass,UiAction::ToggleHints,UiAction::ToggleMotion,UiAction::ToggleContrast})click(game,action);
  const auto configured=save(game);
  CHECK(game.initialize(configured.data(),configured.size()));CHECK(game.ui().screen==Screen::Title);
  click(game,UiAction::NewJourney);CHECK(game.ui().screen==Screen::ConfirmNew);
  click(game,UiAction::Cancel);CHECK(save(game)==configured);
  click(game,UiAction::NewJourney);click(game,UiAction::ConfirmNew);closeStory(game);
  const auto restarted=save(game);
  for(unsigned offset=39;offset<=42;++offset)CHECK(restarted[offset]==configured[offset]);
  const auto& s=game.campaign().settings();
  CHECK(s.speed==2&&s.brightness==100&&s.sensitivity==3);
  CHECK(s.reducedMotion&&s.leftHanded&&s.highContrast&&s.invertSteering&&!s.showHints&&!s.showCompass);
  CHECK(game.campaign().totalSurveys()==0&&game.campaign().beaconCount()==0&&game.campaign().relicCount()==0);
  CHECK(!game.campaign().state().completed&&!game.campaign().state().continuationStarted);
}
unsigned overlayPixels(Game& game,wander::ProjectedPoint point) {
  CHECK(point.visible && point.y>=34 && point.y<=174);
  unsigned changed=0;
  std::array<uint16_t,wander::kWidth> terrain{},composed{};
  game.prepareFrame();
  for(int y=point.y-7;y<=point.y+7;++y) {
    game.world().renderSpan(0,y,wander::kWidth,terrain.data());
    game.renderSpan(0,y,wander::kWidth,composed.data());
    for(int x=point.x-7;x<=point.x+7;++x) {
      CHECK(x>=0&&x<wander::kWidth);
      changed+=terrain[x]!=composed[x];
    }
  }
  return changed;
}
uint16_t composedPixel(Game& game,wander::ProjectedPoint point) {
  CHECK(point.visible&&point.y>=34&&point.y<=174);
  game.prepareFrame();
  uint16_t pixel=0;
  game.renderSpan(point.x,point.y,1,&pixel);
  return pixel;
}
uint64_t quietViewport(Game& game) {
  game.prepareFrame();
  uint64_t result=14695981039346656037ull;
  std::array<uint16_t,wander::kWidth> row{};
  // This band excludes the HUD/compass and the walking status/toast.
  for(int y=75;y<150;++y) {
    game.renderSpan(0,y,wander::kWidth,row.data());
    for(uint16_t pixel:row){result^=pixel;result*=1099511628211ull;}
  }
  return result;
}
void physicalCueFeedback() {
  Game game;begin(game);
  press(game,Key::Menu);click(game,UiAction::Settings);click(game,UiAction::Next);
  click(game,UiAction::ToggleHints);click(game,UiAction::ToggleCompass);click(game,UiAction::ToggleMotion);
  click(game,UiAction::Back);click(game,UiAction::Resume);
  CHECK(!game.ui().hints&&!game.ui().compass&&game.ui().reducedMotion);
  const auto& region=game.campaign().region();
  const auto relicPoint=game.world().projectPoint(region.relicXQ8,region.relicLaneQ8,8);
  const unsigned visible=overlayPixels(game,relicPoint);
  CHECK(visible>5);
  // The physical keepsake remains visible with hints off and calm mode on,
  // then disappears after collection through actual controls.
  drive(game,region.relicXQ8,region.relicLaneQ8);
  press(game,Key::Interact);closeStory(game);
  CHECK(game.campaign().hasRelic(0));
  press(game,Key::Menu);click(game,UiAction::ReturnCamp);
  for(unsigned n=0;n<50;++n)game.advance(100); // allow the camp toast to expire
  const auto collectedPoint=game.world().projectPoint(region.relicXQ8,region.relicLaneQ8,8);
  CHECK(overlayPixels(game,collectedPoint)==0);
  // A surveyed memory gets a steady trail light. Look back along the route
  // from the camp, where this second site is inside the conservative range.
  survey(game,1);
  press(game,Key::Menu);click(game,UiAction::ReturnCamp);
  for(unsigned n=0;n<50;++n)game.advance(100);
  const auto surveyPoint=game.world().projectPoint(region.landmarks[1].xQ8,region.landmarks[1].laneQ8,12);
  CHECK(overlayPixels(game,surveyPoint)>5);
  // The projection rejects objects behind the camera, including physical
  // light overlays: no screen-edge clue is fabricated for a hidden object.
  CHECK(!game.world().projectPoint(wander::kRouteStartQ8,0,12).visible);
  survey(game,0);survey(game,2);
  drive(game,region.beaconXQ8-20*256);
  const auto unlitPoint=game.world().projectPoint(region.beaconXQ8,0,18);
  CHECK(composedPixel(game,unlitPoint)==visions::rgb565(45,93,86));
  drive(game,region.beaconXQ8);
  press(game,Key::Interact);closeStory(game);
  CHECK(game.campaign().lit(0));
  press(game,Key::Menu);click(game,UiAction::ReturnCamp);
  drive(game,region.beaconXQ8-20*256);
  const auto litPoint=game.world().projectPoint(region.beaconXQ8,0,18);
  CHECK(composedPixel(game,litPoint)==visions::rgb565(245,255,226));
  for(unsigned n=0;n<80;++n)game.advance(100); // settle yaw and clear notices
  const auto quiet=quietViewport(game);
  for(unsigned n=0;n<80;++n)game.advance(100);
  CHECK(quietViewport(game)==quiet);
}
} // namespace

int main() {
  inputAndMenus();newJourneyKeepsSettings();physicalCueFeedback();fullJourney();
  std::cout << "PASS integrated game: " << checks << " checks; complete six-world journey through real controls, save/resume, input isolation and all menus\n";
}
