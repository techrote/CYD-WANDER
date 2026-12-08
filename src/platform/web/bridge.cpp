#include "wander/game.h"
#include "wander/storage.h"
#include <emscripten/emscripten.h>
#include <algorithm>
#include <cstdint>

namespace {
wander::Game game;
uint8_t rgba[320*240*4];
uint16_t row[320];
uint8_t saveRecord[wander::storage::kRecordSize];
uint8_t legacyRecord[wander::storage::kLegacyRecordSize];
uint32_t sequence=0;
unsigned slot=1;
bool pointerDown=false;
int pointerX=0,pointerY=0;
}
extern "C" {
EMSCRIPTEN_KEEPALIVE int wander_init(const uint8_t* a,int aSize,const uint8_t* b,int bSize) {
  uint8_t payload[wander::kSaveSize];
  const bool found=wander::storage::newestRecord(a,std::max(0,aSize),b,std::max(0,bSize),payload,sequence,slot);
  return game.initialize(found?payload:nullptr,found?wander::kSaveSize:0)?1:0;
}
EMSCRIPTEN_KEEPALIVE void wander_tick(int ms) {
  game.pointer(pointerDown,pointerX,pointerY);
  game.advance(unsigned(std::clamp(ms,0,100)));
}
EMSCRIPTEN_KEEPALIVE void wander_pointer(int down,int x,int y) {
  pointerDown=down!=0;pointerX=x;pointerY=y;
  game.pointer(pointerDown,x,y);
}
EMSCRIPTEN_KEEPALIVE void wander_key(int key,int down) {
  if(key>=0&&key<int(wander::Key::Count))game.key(wander::Key(key),down!=0);
}
EMSCRIPTEN_KEEPALIVE void wander_menu(){game.menu();}
EMSCRIPTEN_KEEPALIVE void wander_tool(int tool) {
  const auto screen=game.ui().screen;
  if(tool==0){if(screen!=wander::Screen::Title)game.menu();return;}
  if(tool==3&&(screen==wander::Screen::Title||screen==wander::Screen::Explore||screen==wander::Screen::Pause)) {
    game.activate(wander::UiAction::Help);return;
  }
  if(screen!=wander::Screen::Explore&&screen!=wander::Screen::Pause)return;
  if(tool==1)game.activate(wander::UiAction::Atlas);
  if(tool==2)game.activate(wander::UiAction::Journal);
}
EMSCRIPTEN_KEEPALIVE void wander_blur() {
  pointerDown=false;game.cancelInput();
  if(game.ui().screen==wander::Screen::Explore)game.menu();
}
EMSCRIPTEN_KEEPALIVE const uint8_t* wander_frame() {
  game.prepareFrame();
  for(int y=0;y<240;++y) {
    game.renderSpan(0,y,320,row);
    for(int x=0;x<320;++x) {
      const uint16_t p=row[x];const int i=(y*320+x)*4;
      rgba[i]=uint8_t(((p>>11)*255+15)/31);
      rgba[i+1]=uint8_t((((p>>5)&63)*255+31)/63);
      rgba[i+2]=uint8_t(((p&31)*255+15)/31);rgba[i+3]=255;
    }
  }
  return rgba;
}
EMSCRIPTEN_KEEPALIVE int wander_needs_save(){return game.needsSave()?1:0;}
EMSCRIPTEN_KEEPALIVE const uint8_t* wander_record() {
  uint8_t payload[wander::kSaveSize];game.save(payload,sizeof(payload));
  wander::storage::encodeRecord(saveRecord,sizeof(saveRecord),payload,sequence+1);
  return saveRecord;
}
EMSCRIPTEN_KEEPALIVE int wander_record_size(){return int(wander::storage::kRecordSize);}
EMSCRIPTEN_KEEPALIVE int wander_legacy_record_size(){return int(wander::storage::kLegacyRecordSize);}
EMSCRIPTEN_KEEPALIVE const uint8_t* wander_legacy_record() {
  uint8_t payload[wander::kLegacySaveSize];
  if(game.campaign().serializeLegacy(payload,sizeof(payload))!=sizeof(payload))return nullptr;
  if(wander::storage::encodeLegacyRecord(legacyRecord,sizeof(legacyRecord),payload,sequence+1)!=sizeof(legacyRecord))return nullptr;
  return legacyRecord;
}
EMSCRIPTEN_KEEPALIVE int wander_save_slot(){return int(slot^1u);}
EMSCRIPTEN_KEEPALIVE void wander_saved(int success) {
  if(success){++sequence;slot^=1u;}
  game.saved(success!=0);
}
EMSCRIPTEN_KEEPALIVE int wander_import(const uint8_t* record,int size) {
  uint8_t payload[wander::kSaveSize];uint32_t readSequence=0;
  if(!wander::storage::decodeRecord(record,std::max(size,0),payload,readSequence))return 0;
  // Keep this installation's journal sequence. The imported payload is saved
  // into its next slot so recovery order cannot be confused by another device.
  if(!game.initialize(payload,sizeof(payload)))return 0;
  game.activate(wander::UiAction::Save);pointerDown=false;return 1;
}
// Read-only authoring/qualification metadata. Movement and discoveries still
// require the same public keys/pointers and authoritative controller as play.
EMSCRIPTEN_KEEPALIVE int wander_site_x(unsigned region,unsigned site){return region<wander::kRegionCount&&site<3?wander::regionDefinition(region).landmarks[site].xQ8:-1;}
EMSCRIPTEN_KEEPALIVE int wander_site_lane(unsigned region,unsigned site){return region<wander::kRegionCount&&site<3?wander::regionDefinition(region).landmarks[site].laneQ8:0;}
EMSCRIPTEN_KEEPALIVE int wander_relic_x(unsigned region){return region<wander::kRegionCount?wander::regionDefinition(region).relicXQ8:-1;}
EMSCRIPTEN_KEEPALIVE int wander_relic_lane(unsigned region){return region<wander::kRegionCount?wander::regionDefinition(region).relicLaneQ8:0;}
EMSCRIPTEN_KEEPALIVE int wander_beacon_x(unsigned region){return region<wander::kRegionCount?wander::regionDefinition(region).beaconXQ8:-1;}
EMSCRIPTEN_KEEPALIVE unsigned wander_region(){return game.campaign().currentRegion();}
EMSCRIPTEN_KEEPALIVE unsigned wander_beacons(){unsigned n=0;for(unsigned r=0;r<wander::kOriginalRegionCount;++r)n+=game.campaign().lit(r);return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_surveys(){unsigned n=0;for(unsigned r=0;r<wander::kOriginalRegionCount;++r)n+=game.campaign().surveyCount(r);return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_relics(){unsigned n=0;for(unsigned r=0;r<wander::kOriginalRegionCount;++r)n+=game.campaign().hasRelic(r);return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_far_beacons(){unsigned n=0;for(unsigned r=wander::kOriginalRegionCount;r<wander::kRegionCount;++r)n+=game.campaign().lit(r);return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_far_surveys(){unsigned n=0;for(unsigned r=wander::kOriginalRegionCount;r<wander::kRegionCount;++r)n+=game.campaign().surveyCount(r);return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_far_relics(){unsigned n=0;for(unsigned r=wander::kOriginalRegionCount;r<wander::kRegionCount;++r)n+=game.campaign().hasRelic(r);return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_far_started(){return game.campaign().state().continuationStarted?1u:0u;}
EMSCRIPTEN_KEEPALIVE unsigned wander_far_complete(){return game.campaign().state().continuationCompleted?1u:0u;}
EMSCRIPTEN_KEEPALIVE unsigned wander_unlocked(){return game.campaign().unlockedMask();}
EMSCRIPTEN_KEEPALIVE unsigned wander_nearby_kind(){return unsigned(game.campaign().nearby().kind);}
EMSCRIPTEN_KEEPALIVE unsigned wander_nearby_index(){return game.campaign().nearby().index;}
EMSCRIPTEN_KEEPALIVE unsigned wander_atlas_page(){return game.ui().atlasPage;}
EMSCRIPTEN_KEEPALIVE unsigned wander_selected_region(){return game.ui().selectedRegion;}
EMSCRIPTEN_KEEPALIVE unsigned wander_choice_mask(){return game.ui().choiceEnabledMask;}
EMSCRIPTEN_KEEPALIVE const char* wander_action(){return game.ui().action;}
EMSCRIPTEN_KEEPALIVE const char* wander_mechanism_status(){return game.ui().mechanismStatus;}
EMSCRIPTEN_KEEPALIVE unsigned wander_complete(){return game.campaign().state().completed?1u:0u;}
EMSCRIPTEN_KEEPALIVE unsigned wander_screen(){return unsigned(game.ui().screen);}
EMSCRIPTEN_KEEPALIVE int wander_x(){return game.campaign().state().xQ8;}
EMSCRIPTEN_KEEPALIVE int wander_lane(){return game.campaign().state().laneQ8;}
EMSCRIPTEN_KEEPALIVE const char* wander_objective(){return game.campaign().objective();}
}
