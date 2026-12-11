#pragma once
#include <cstdint>
#include "wander/routes.h"

namespace wander {
constexpr int kUiWidth = 320;
constexpr int kUiHeight = 240;

enum class Screen : uint8_t {
  Title, Explore, Pause, Atlas, Journal, Settings, Dialogue, Ending, ConfirmNew, Help, Mechanism, RouteMap
};

enum class UiAction : uint8_t {
  None, Continue, NewJourney, ConfirmNew, Cancel, Resume, Pause, Atlas, Journal,
  Settings, Help, Back, Reverse, Interact, Travel, ReturnCamp, Save, Previous, Next,
  ToggleCompass, ToggleHints, ToggleMotion, ToggleContrast, ToggleInvert,
  ToggleLeftHanded, CycleSpeed, CycleBrightness, CycleSensitivity,
  SelectRegion0, SelectRegion1, SelectRegion2, SelectRegion3, SelectRegion4, SelectRegion5,
  SelectRegion6, SelectRegion7, SelectRegion8, SelectRegion9,
  BeginContinuation, AtlasOriginal, AtlasContinuation, Choice0, Choice1, Choice2,
  SelectRegion10, SelectRegion11, SelectRegion12, SelectRegion13,
  BeginHidden, AtlasHidden, LocalMap, SelectRegion14, SelectRegion15, BeginLiving, AtlasLiving, ToggleWalk
};

// Immutable presentation snapshot. Strings remain owned by the caller and must
// stay alive for one complete frame. No allocation or state changes in drawing.
struct UiModel {
  Screen screen = Screen::Title;
  bool freeWalk = false, cleanView = false;
  uint8_t region = 0;
  uint8_t selectedRegion = 0;
  uint16_t unlockedMask = 1;
  uint16_t visitedMask = 1;
  uint16_t beaconMask = 0;
  uint8_t atlasPage = 0;
  uint8_t choiceEnabledMask = 7;
  uint8_t selectedChoice = 0;
  uint8_t continuationSurveys = 0;
  uint8_t continuationBeacons = 0;
  uint8_t continuationRelics = 0;
  uint8_t hiddenDiscoveries = 0;
  uint8_t hiddenRestored = 0;
  uint8_t hiddenSolvedMask = 0;
  uint8_t rainIntake = 0, rainBypass = 0, rainRepairs = 0;
  uint8_t routeEdge = 0;
  uint8_t mapRegion = 0;
  uint16_t routeOpenMask = 0;
  uint16_t routeVisitedMask = 0;
  int16_t mapXQ8 = 0;
  int16_t mapYQ8 = 0;
  const RouteGraph* localRoutes = nullptr;
  uint8_t surveys = 0;
  uint8_t surveyTotal = 18;
  uint8_t relics = 0;
  uint8_t relicTotal = 6;
  uint8_t journalPage = 0;
  uint8_t settingsPage = 0;
  uint8_t speed = 1;
  uint8_t brightness = 80;
  uint8_t sensitivity = 3;
  uint8_t journalPages = 1;
  uint8_t regionSurveys = 0;
  uint8_t regionSurveyTotal = 3;
  uint16_t heading = 0; // 65536 units per turn; north is zero.
  uint16_t distance = 0;
  uint32_t playSeconds = 0;
  uint32_t tick = 0;
  bool hasSave = false;
  bool walking = false;
  bool reverse = false;
  bool canTravel = false;
  bool compass = true;
  bool hints = true;
  bool reducedMotion = true;
  bool highContrast = false;
  bool invertSteering = false;
  bool leftHanded = false;
  bool saveFailed = false;
  bool completed = false;
  bool continuationAvailable = false;
  bool continuationStarted = false;
  bool continuationCompleted = false;
  bool hiddenAvailable = false;
  bool hiddenStarted = false;
  bool hiddenCompleted = false;
  bool livingAvailable = false, livingStarted = false, livingCompleted = false;
  const char* mechanismTitle = "AN OLD INSTRUMENT";
  const char* mechanismBody = "Choose a setting. You can return and try again.";
  const char* mechanismStatus = "";
  const char* choice0 = "FIRST SETTING";
  const char* choice1 = "SECOND SETTING";
  const char* choice2 = "THIRD SETTING";
  const char* objective = "Find the first survey marker";
  const char* action = "SURVEY";
  const char* actionDetail = "Follow the trail to a landmark";
  const char* navigationSign = "";
  const char* notice = "";
  const char* title = "A SIGNAL IN THE SILENCE";
  const char* body = "Six forgotten reaches. One patient journey. Follow the old paths, record what remains, and bring the beacons home.";
  const char* journalTitle = "THE FIRST PAGE";
  const char* journalBody = "Walk slowly. Look closely. Your discoveries will be recorded here.";
  const char* selectedDescription = "A pale shore where the old signal still sleeps beneath crystal and tide.";
};

// The UI owns layout geometry. Input and simulation share this exact hit map.
UiAction hitTest(const UiModel& model, int x, int y);
void drawSpan(const UiModel& model, int x, int y, int count, uint16_t* output);
inline void drawRow(const UiModel& model, int y, uint16_t* output) {
  drawSpan(model, 0, y, kUiWidth, output);
}
const char* uiRegionName(unsigned region);
uint16_t uiRegionColor(unsigned region);
const char* uiActionName(UiAction action);
} // namespace wander
