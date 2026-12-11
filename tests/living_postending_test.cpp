// Completion remains historic while both hydraulic settings stay reversible.
// All changes and traversals below use the production Game's ordinary controls.
#define WANDER_LIVING_DRIVER_ONLY
#include "living_game_test.cpp"
namespace {
unsigned journalRounds=0,routeVisits=0;
void retainedEnding(Game& game){
  const auto& p=game.campaign().state();
  CHECK(p.completed&&p.continuationCompleted&&p.hiddenCompleted&&p.livingCompleted&&p.rainRepairs==3);
  CHECK(wander::validateLivingState(p));
  const auto payload=save(game);Save decoded{};
  std::array<uint8_t,wander::storage::kRecordSize> record{};uint32_t sequence=0;
  CHECK(record.size()==192);
  CHECK(wander::storage::encodeRecord(record.data(),record.size(),payload.data(),++journalRounds)==record.size());
  CHECK(wander::storage::decodeRecord(record.data(),record.size(),decoded.data(),sequence));
  CHECK(sequence==journalRounds&&decoded==payload);
  livingReload(game);
  CHECK(game.campaign().state().livingCompleted);
}
}
int main(){
  Game game;genuineV3(game);livingJourney(game,false,false);
  for(unsigned intake=0;intake<3;++intake)for(unsigned bypass=0;bypass<3;++bypass){
    livingTravel(game,14);hiddenInstrument(game,0);livingChoice(game,intake);closeInstrument(game);retainedEnding(game);
    livingTravel(game,15);hiddenInstrument(game,0);livingChoice(game,bypass);closeInstrument(game);retainedEnding(game);
    for(unsigned region:{14u,15u}){
      livingTravel(game,region);const auto& graph=*wander::routeGraph(region);
      const auto open=game.campaign().hiddenOpenEdges(region);
      for(unsigned e=0;e<graph.edgeCount;++e)if(open&(1u<<e)){
        routeTo(game,e);const auto& edge=graph.edges[e];
        walkEdge(game,(graph.nodes[edge.from].xQ8+graph.nodes[edge.to].xQ8)/2);
        retainedEnding(game);++routeVisits;
      }
    }
  }
  for(unsigned r:{0u,9u,13u,14u}){livingTravel(game,r);retainedEnding(game);}
  std::printf("PASS Rainward post-ending ordinary input: all9 water settings, %u open-route visits, %u exact192-byte journal round trips, all4 endings retained\n",routeVisits,journalRounds);
}
