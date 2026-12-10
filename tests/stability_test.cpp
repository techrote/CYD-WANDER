// Reuse the ordinary keyboard/pointer expedition driver. The soak starts with
// its completed live Game; no test-only unlock, discovery or pose path exists.
#define WANDER_LIVING_DRIVER_ONLY
#include "living_game_test.cpp"
#include "wander/storage.h"
#include <chrono>

namespace {
constexpr unsigned kCycles=12,kStepsPerVisit=3000,kStepMs=17;
constexpr unsigned kExpectedSteps=kCycles*wander::kRegionCount*kStepsPerVisit;
constexpr unsigned kExpectedFrames=kExpectedSteps/120;
constexpr unsigned kExpectedVisits=kCycles*wander::kRegionCount;

void persistent(const Game& game,const wander::Progress& expected,const Save& configured){
  const auto& actual=game.campaign().state();
  CHECK(actual.seed==expected.seed&&actual.visitedMask==expected.visitedMask);
  CHECK(actual.beaconMask==expected.beaconMask&&actual.relicMask==expected.relicMask);
  for(unsigned region=0;region<wander::kRegionCount;++region)CHECK(actual.surveys[region]==expected.surveys[region]);
  CHECK(actual.completed&&actual.continuationStarted&&actual.continuationCompleted&&actual.helpSeen==expected.helpSeen);
  CHECK(actual.alignmentMask==expected.alignmentMask&&actual.flowIntake==expected.flowIntake&&actual.flowBypass==expected.flowBypass&&actual.resonanceStep==expected.resonanceStep);
  CHECK(actual.hiddenStarted&&actual.hiddenCompleted&&actual.hiddenSolvedMask==15);
  CHECK(actual.meridianBearing==expected.meridianBearing&&actual.deltaGate==expected.deltaGate&&actual.worksRelayA==expected.worksRelayA&&actual.worksRelayB==expected.worksRelayB&&actual.crossingSetting==expected.crossingSetting);
  for(unsigned region=0;region<wander::kHiddenRegionCount;++region) {
    CHECK(actual.hiddenFound[region]==expected.hiddenFound[region]);
    CHECK((actual.hiddenRoutes[region]&expected.hiddenRoutes[region])==expected.hiddenRoutes[region]);
  }
  CHECK(wander::validateHiddenState(actual)&&wander::validateLivingState(actual));
  CHECK(actual.livingStarted&&actual.livingCompleted&&actual.rainRepairs==expected.rainRepairs);
  CHECK(actual.rainIntake==expected.rainIntake&&actual.rainBypass==expected.rainBypass);
  for(unsigned region=0;region<wander::kLivingRegionCount;++region){
    CHECK(actual.livingFound[region]==expected.livingFound[region]);
    CHECK((actual.livingRoutes[region]&expected.livingRoutes[region])==expected.livingRoutes[region]);
  }
  CHECK(game.campaign().livingCompletionPercent()==100);
  CHECK(actual.interactions==expected.interactions);
  CHECK(game.campaign().completionPercent()==100&&game.campaign().continuationCompletionPercent()==100);
  CHECK(game.campaign().hiddenCompletionPercent()==100);
  const auto bytes=save(game);
  for(unsigned offset=39;offset<=42;++offset)CHECK(bytes[offset]==configured[offset]);
  wander::Campaign canonical;CHECK(canonical.deserialize(bytes.data(),bytes.size()));
  Save encoded{};CHECK(canonical.serialize(encoded.data(),encoded.size())==encoded.size());CHECK(encoded==bytes);
}

void inspectSettings(Game& game){
  releaseMovement(game);const auto before=save(game);
  press(game,Key::Menu);CHECK(game.ui().screen==Screen::Pause);
  game.advance(85);CHECK(save(game)==before);
  click(game,UiAction::Settings);CHECK(game.ui().screen==Screen::Settings);
  click(game,UiAction::Next);game.advance(85);CHECK(save(game)==before);
  CHECK(game.ui().reducedMotion&&game.ui().highContrast&&!game.ui().hints&&!game.ui().compass);
  click(game,UiAction::Back);click(game,UiAction::Resume);CHECK(game.ui().screen==Screen::Explore&&!game.ui().walking);
}

void journalRoundTrip(Game& game,uint32_t sequence){
  releaseMovement(game);const auto before=save(game);const auto pose=game.world().pose();
  std::array<uint8_t,wander::storage::kRecordSize> record{};Save canonical{};uint32_t decodedSequence=0;
  CHECK(wander::storage::encodeRecord(record.data(),record.size(),before.data(),sequence)==record.size());
  CHECK(wander::storage::decodeRecord(record.data(),record.size(),canonical.data(),decodedSequence));
  CHECK(canonical==before&&decodedSequence==sequence);
  CHECK(game.initialize(canonical.data(),canonical.size()));click(game,UiAction::Continue);
  CHECK(save(game)==before&&game.ui().screen==Screen::Explore&&!game.ui().walking);
  CHECK(game.world().pose().xQ8==pose.xQ8&&game.world().pose().laneQ8==pose.laneQ8);
}

uint64_t frame(Game& game,uint64_t hash){
  game.prepareFrame();std::array<uint16_t,wander::kWidth+2> row{};
  row.front()=0x9abc;row.back()=0xdef0;
  for(int y=0;y<wander::kHeight;++y){
    game.renderSpan(0,y,wander::kWidth,row.data()+1);
    CHECK(row.front()==0x9abc&&row.back()==0xdef0);
    for(int x=1;x<=wander::kWidth;++x){hash^=row[x];hash*=1099511628211ull;}
  }
  CHECK(game.world().arenaUsed()==wander::kWorldBytes);return hash;
}
}

int main(){
  heldKeysAreFenced();Game game;completeJourney(game,true,false);hiddenJourney(game,true,false);livingJourney(game,false,true);
  // Configure every preference through the same visible controls used by the
  // player, then retain this profile through all journal round trips.
  press(game,Key::Menu);click(game,UiAction::Settings);
  for(UiAction action:{UiAction::CycleSpeed,UiAction::CycleBrightness,UiAction::CycleSensitivity,UiAction::ToggleLeftHanded,UiAction::ToggleInvert})click(game,action);
  click(game,UiAction::Next);
  if(game.ui().compass)click(game,UiAction::ToggleCompass);
  if(game.ui().hints)click(game,UiAction::ToggleHints);
  if(!game.ui().reducedMotion)click(game,UiAction::ToggleMotion);
  if(!game.ui().highContrast)click(game,UiAction::ToggleContrast);
  click(game,UiAction::Back);click(game,UiAction::Resume);
  const auto baseline=game.campaign().state();const Save configured=save(game);
  persistent(game,baseline,configured);
  uint64_t ticks=0,hash=14695981039346656037ull;unsigned steps=0,frames=0,reloads=0,menus=0,visits=0,boundaryReversals=0;
  const auto start=std::chrono::steady_clock::now();
  for(unsigned cycle=0;cycle<kCycles;++cycle)for(unsigned order=0;order<wander::kRegionCount;++order){
    const unsigned region=cycle%2?wander::kRegionCount-1-order:order;
    livingTravel(game,region);++visits;persistent(game,baseline,configured);int direction=1;unsigned stationary=0;
    const bool graphRegion=wander::isRoutedRegion(region);
    const int routeStart=graphRegion?wander::kCampQ8:wander::kRouteStartQ8;
    int routeEnd=wander::kRouteEndQ8;
    if(graphRegion){const auto& graph=*wander::routeGraph(region);routeEnd=0;
      for(unsigned node=0;node<graph.nodeCount;++node)routeEnd=std::max(routeEnd,int(graph.nodes[node].xQ8));}
    for(unsigned step=0;step<kStepsPerVisit;++step){
      const auto pose=game.world().pose();
      if(direction>0&&pose.xQ8>=routeEnd){direction=-1;++boundaryReversals;}
      else if(direction<0&&pose.xQ8<=routeStart){direction=1;++boundaryReversals;}
      else if(graphRegion&&stationary>=3){direction=-direction;stationary=0;++boundaryReversals;}
      const unsigned bend=(step/90+cycle+region)%5;
      game.key(Key::Forward,direction>0);game.key(Key::Backward,direction<0);
      game.key(Key::Left,bend==0);game.key(Key::Right,bend==2);
      const uint32_t beforeTicks=game.simulationTicks();game.advance(kStepMs);ticks+=game.simulationTicks()-beforeTicks;++steps;
      const auto after=game.world().pose();
      CHECK(game.ui().screen==Screen::Explore);
      CHECK(after.xQ8>=routeStart&&after.xQ8<=routeEnd);
      stationary=after.xQ8==pose.xQ8?stationary+1:0;
      if(graphRegion) {
        const auto route=game.world().routePosition();
        CHECK(wander::routePositionValid(region,route,game.campaign().hiddenOpenEdges(region)));
        CHECK(game.campaign().state().routeEdge==route.edge&&game.campaign().state().routeLateralQ8==route.lateralQ8);
        CHECK(wander::routeSample(region,route.edge,route.xQ8,route.lateralQ8).yQ8-64*256==after.laneQ8);
      } else CHECK(after.laneQ8>=-wander::kMaxLaneQ8&&after.laneQ8<=wander::kMaxLaneQ8);
      CHECK(game.campaign().state().xQ8==after.xQ8&&game.campaign().state().laneQ8==after.laneQ8);
      if((step+1)%120==0){hash=frame(game,hash);++frames;}
      if((step+1)%1000==0){inspectSettings(game);++menus;persistent(game,baseline,configured);}
      if((step+1)%1500==0){journalRoundTrip(game,++reloads);persistent(game,baseline,configured);}
    }
    releaseMovement(game);
  }
  persistent(game,baseline,configured);
  const uint64_t elapsed=uint64_t(game.campaign().state().elapsedMs)-baseline.elapsedMs;
  const uint64_t distance=uint64_t(game.campaign().state().distanceQ8)-baseline.distanceQ8;
  CHECK(steps==kExpectedSteps&&frames==kExpectedFrames&&reloads==kExpectedVisits*2&&menus==kExpectedVisits*3&&visits==kExpectedVisits);
  CHECK(ticks==uint64_t(kExpectedSteps)*kStepMs*60/1000);
  CHECK(elapsed==uint64_t(kExpectedSteps)*kStepMs&&distance>0&&boundaryReversals>0);
  const auto hostMs=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
  std::cout<<"PASS stability: ordinary-input four-journey completed witness; fixed_updates="<<steps
    <<", step_ms="<<kStepMs<<", simulation_ticks="<<ticks<<", simulated_elapsed_ms="<<elapsed
    <<", rendered_frames="<<frames<<", journal_reloads="<<reloads<<", menu_settings_visits="<<menus
    <<", region_visits="<<visits<<", boundary_reversals="<<boundaryReversals<<", distance_q8="<<distance
    <<", frame_rgb565_digest="<<hash<<", host_wall_ms="<<hostMs
    <<"; canonical saves, graph/legacy route bounds, all four endings, all discoveries, settings and restoration states preserved\n";
}
