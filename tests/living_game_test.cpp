// Both Rainward orders use the actual controller. The first follows a fresh
// four-journey chain; the second loads a genuine frozen v3 completed journal.
#define WANDER_CAPTURE_EXTRA(stream,p) \
  stream<<','<<unsigned(p.rainIntake)<<','<<unsigned(p.rainBypass)<<','<<unsigned(p.rainRepairs)<<','<<p.livingStarted<<','<<p.livingCompleted \
    <<','<<p.livingFound[0]<<','<<p.livingFound[1]<<','<<p.livingRoutes[0]<<','<<p.livingRoutes[1]
#define WANDER_HIDDEN_DRIVER_ONLY
#include "hidden_game_test.cpp"
#include "wander/living.h"
#include "wander/storage.h"

namespace {
void livingSnapshot(Game& game,const char* label){
  capture(game,label);
  if(captureRoot){
    const auto& p=game.campaign().state();
    std::ofstream f(std::string(captureRoot)+"/living-states.csv",std::ios::app);
    f<<captures-1<<','<<label<<','<<unsigned(p.region)<<','<<unsigned(p.rainIntake)<<','<<unsigned(p.rainBypass)<<','<<unsigned(p.rainRepairs)<<','<<p.livingStarted<<','<<p.livingCompleted<<','<<p.livingFound[0]<<','<<p.livingFound[1]<<','<<p.livingRoutes[0]<<','<<p.livingRoutes[1]<<'\n';CHECK(bool(f));
  }
}
void livingReload(Game& game){
  const auto p=game.campaign().state();hiddenReload(game);
  CHECK(wander::validateLivingState(game.campaign().state()));
  CHECK(game.campaign().state().rainIntake==p.rainIntake&&game.campaign().state().rainBypass==p.rainBypass&&game.campaign().state().rainRepairs==p.rainRepairs);
  for(unsigned i=0;i<2;++i)CHECK(game.campaign().state().livingFound[i]==p.livingFound[i]&&game.campaign().state().livingRoutes[i]==p.livingRoutes[i]);
}
void livingTravel(Game& game,unsigned r){
  press(game,Key::Atlas);CHECK(game.ui().screen==Screen::Atlas);
  // Keyboard page cycling proves all four charts remain connected. Pointer
  // selects/travels using the native UI's actual hit map.
  const unsigned page=r>=14?3:r>=10?2:r>=6?1:0;
  for(unsigned guard=0;game.ui().atlasPage!=page&&guard<4;++guard)press(game,Key::Forward);
  CHECK(game.ui().atlasPage==page);
  click(game,r>=14?UiAction(unsigned(UiAction::SelectRegion14)+r-14):r>=10?UiAction(unsigned(UiAction::SelectRegion10)+r-10):UiAction(unsigned(UiAction::SelectRegion0)+r));
  click(game,UiAction::Travel);closeStory(game);CHECK(game.campaign().currentRegion()==r);
  livingSnapshot(game,"rainward-reach-entry");
}
void livingChoice(Game& game,unsigned choice){
  hiddenChoice(game,choice);CHECK(wander::validateLivingState(game.campaign().state()));
  const auto before=save(game);wander::Campaign restored;CHECK(restored.deserialize(before.data(),before.size()));
  Save after{};CHECK(restored.serialize(after.data(),after.size())==after.size()&&after==before);
  livingSnapshot(game,"rainward-instrument-result");
}
void network(Game& game,unsigned route){
  livingTravel(game,14);hiddenInstrument(game,0);livingChoice(game,route);closeInstrument(game);livingReload(game);
  livingTravel(game,15);hiddenInstrument(game,0);
  livingChoice(game,0);CHECK(!wander::millPowered(game.campaign().state())&&!wander::gardensWatered(game.campaign().state()));
  livingChoice(game,route);closeInstrument(game);livingReload(game);
}
void livingJourney(Game& game,bool gardenFirst,bool optional){
  CHECK(game.campaign().state().hiddenCompleted&&!game.campaign().state().livingStarted);
  const auto old=game.campaign().state();
  press(game,Key::Atlas);if(game.ui().atlasPage!=2)click(game,UiAction::AtlasHidden);
  click(game,UiAction::AtlasLiving);CHECK(game.ui().atlasPage==3&&!game.campaign().state().livingStarted);
  livingSnapshot(game,"rainward-expedition-preview");
  click(game,UiAction::BeginLiving);closeStory(game);
  CHECK(game.campaign().unlocked(14)&&game.campaign().unlocked(15));
  livingSnapshot(game,"raincatcher-first-arrival");
  hiddenRead(game,1);livingReload(game);
  for(unsigned pass=0;pass<2;++pass){
    const bool garden=bool(pass)^gardenFirst;const unsigned route=garden?2u:1u;
    network(game,route);
    const unsigned repairSite=garden?4u:3u,recordSite=garden?2u:1u,repair=garden?2u:1u;
    hiddenInstrument(game,repairSite);const auto before=save(game);livingChoice(game,0);CHECK(save(game)==before);closeInstrument(game);
    hiddenRead(game,recordSite);hiddenInstrument(game,repairSite);livingChoice(game,1);livingChoice(game,2);livingChoice(game,0);
    CHECK(game.campaign().state().rainRepairs&repair);closeInstrument(game);livingReload(game);
    press(game,Key::Menu);CHECK(game.ui().screen==Screen::Pause);
    livingSnapshot(game,"rainward-repair-and-water-overview");click(game,UiAction::Resume);
    routeTo(game,garden?7:3);const auto* graph=wander::routeGraph(15);const auto& edge=graph->edges[garden?7:3];
    walkEdge(game,(graph->nodes[edge.from].xQ8+graph->nodes[edge.to].xQ8)/2);
    livingSnapshot(game,garden?"garden-crossing-restored":"mill-crossing-restored");livingReload(game);
    if(optional){hiddenRead(game,5);hiddenRead(game,7);hiddenRead(game,6);}
  }
  CHECK(game.campaign().state().rainRepairs==3);
  // Turn the source fully off after both repairs: their crossings remain real
  // navigable paths and the dry spillway becomes available again.
  livingTravel(game,14);hiddenInstrument(game,0);livingChoice(game,0);closeInstrument(game);livingReload(game);
  CHECK((game.campaign().hiddenOpenEdges(14)&((1u<<2)|(1u<<5)|(1u<<7)))==((1u<<2)|(1u<<5)|(1u<<7)));
  livingSnapshot(game,"reservoir-after-repairs");
  if(optional){hiddenRead(game,3);hiddenRead(game,4);hiddenRead(game,5);}
  press(game,Key::LocalMap);CHECK(game.ui().screen==Screen::RouteMap);livingSnapshot(game,"rainward-local-map");
  const auto paused=save(game);game.advance(100);CHECK(save(game)==paused);press(game,Key::LocalMap);
  routeTo(game,5);walkEdge(game,99*256);livingReload(game);livingSnapshot(game,"rainward-return-road");
  hiddenArrive(game,2);press(game,Key::Interact);CHECK(game.ui().screen==Screen::Ending&&game.campaign().state().livingCompleted);
  CHECK(std::strcmp(game.ui().title,"A VALLEY THAT CAN REST")==0);livingSnapshot(game,"rainward-ending");closeStory(game);livingReload(game);
  const auto& p=game.campaign().state();CHECK(p.completed&&p.continuationCompleted&&p.hiddenCompleted);
  CHECK(p.beaconMask==old.beaconMask&&p.relicMask==old.relicMask&&p.hiddenSolvedMask==old.hiddenSolvedMask);
  for(unsigned i=0;i<4;++i)CHECK(p.hiddenFound[i]==old.hiddenFound[i]);
  if(optional)CHECK(game.campaign().livingCompletionPercent()==100u);
  if(!optional)CHECK(game.campaign().livingCompletionPercent()<100u);
  livingTravel(game,15);CHECK(game.campaign().hiddenOpenEdges(15)&(1u<<3));CHECK(game.campaign().hiddenOpenEdges(15)&(1u<<7));
  routeTo(game,3);walkEdge(game,70*256);livingSnapshot(game,"dry-mill-crossing-still-safe");
  livingTravel(game,0);livingTravel(game,9);livingTravel(game,13);livingTravel(game,14);
  press(game,Key::Journal);CHECK(game.ui().journalPages>77||!optional);
  for(unsigned i=1;i<game.ui().journalPages;++i)click(game,UiAction::Next);
  CHECK(std::strcmp(game.ui().journalTitle,"A VALLEY THAT CAN REST")==0);livingSnapshot(game,"rainward-final-journal");click(game,UiAction::Back);
}
void genuineV3(Game& game){
  std::ifstream file("tests/fixtures/hidden/hidden-complete-v3.wander.hex");std::string hex;CHECK(bool(file>>hex));
  std::vector<uint8_t> record(hex.size()/2);for(unsigned i=0;i<record.size();++i)record[i]=uint8_t(std::stoul(hex.substr(i*2,2),nullptr,16));
  Save payload{};uint32_t sequence=0;CHECK(wander::storage::decodeRecord(record.data(),record.size(),payload.data(),sequence));
  CHECK(game.initialize(payload.data(),payload.size()));click(game,UiAction::Continue);
  CHECK(game.campaign().state().hiddenCompleted&&!game.campaign().state().livingStarted);
}
}
#ifndef WANDER_LIVING_DRIVER_ONLY
int main(int argc,char** argv){
  CHECK(wander::validateLivingContent());
  Game game;completeJourney(game,true,false);hiddenJourney(game,true,false);
  if(argc>1){captureRoot=argv[1];captures=0;std::ofstream f(std::string(captureRoot)+"/manifest.csv");f<<"file,region,x_q8,lane_q8,screen,beacon_mask,alignment_mask,far_intake,far_bypass,resonance_step,rgb565_fnv64,route_edge,route_lateral_q8,hidden_solved_mask,hidden_found_mask,hidden_routes_mask,open_edges,visual_state,original_ending,far_ending,hidden_started,hidden_ending,rain_intake,rain_bypass,rain_repairs,rain_started,rain_completed,crown_found,willow_found,crown_routes,willow_routes\n";
    std::ofstream state(std::string(captureRoot)+"/living-states.csv");state<<"frame,label,region,intake,bypass,repairs,started,completed,found_crown,found_willow,routes_crown,routes_willow\n";
    graphTrace.open(std::string(captureRoot)+"/graph-driver-key-input.csv");graphTrace<<"input_step,simulation_tick,region,direction,steer,route_edge,x_q8,world_lane_q8,route_lateral_q8,heading,open_edges\n";}
  livingJourney(game,false,true);captureRoot=nullptr;graphTrace.close();
  Game upgraded;genuineV3(upgraded);livingJourney(upgraded,true,false);
  std::cout<<"PASS Rainward ordinary input: "<<checks<<" assertions; fresh four-journey chain and genuine v3 upgrade, both repair orders, optional-free ending, remote reversible water, persistent crossings, exact partial saves, return/postgame and all four charts. Graph steps="<<graphSteps<<" max step="<<maximumMove<<" max turn="<<maximumTurn<<'\n';
}
#endif
