// Compile this harness only against the immutable Hidden Ways v3 tree.
#define WANDER_HIDDEN_DRIVER_ONLY
#include "hidden_game_test.cpp"
#include "wander/storage.h"
static_assert(wander::kSaveVersion==3&&wander::kSaveSize==160&&wander::storage::kRecordSize==176,
              "This fixture must be produced by the genuine v3 source");
int main(int argc,char** argv){
  CHECK(argc==2);Game game;completeJourney(game,true,false);hiddenJourney(game,true,false);
  CHECK(game.campaign().state().completed&&game.campaign().state().continuationCompleted&&game.campaign().state().hiddenCompleted);
  const auto p=save(game);uint8_t record[wander::storage::kRecordSize];
  CHECK(wander::storage::encodeRecord(record,sizeof record,p.data(),37)==sizeof record);
  std::ofstream file(argv[1],std::ios::binary);file.write(reinterpret_cast<const char*>(record),sizeof record);CHECK(bool(file));
}
