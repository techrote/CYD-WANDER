#include "wander/game.h"
#include "wander/storage.h"
#include "wander/living.h"
#include <emscripten/emscripten.h>
#include <algorithm>
#include <cstdint>

namespace {
wander::Game game;
uint8_t rgba[320*240*4];
uint16_t row[320];
uint8_t saveRecord[wander::storage::kRecordSize];
uint8_t legacyRecord[wander::storage::kLegacyRecordSize];
uint8_t farRecord[wander::storage::kFarRecordSize];
uint8_t hiddenRecord[wander::storage::kHiddenRecordSize];
uint8_t pendingImport[wander::storage::kRecordSize];
uint32_t pendingSequence=0;
unsigned pendingSlot=0;
bool importPrepared=false;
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
EMSCRIPTEN_KEEPALIVE int wander_far_record_size(){return int(wander::storage::kFarRecordSize);}
EMSCRIPTEN_KEEPALIVE const uint8_t* wander_far_record() {
  uint8_t payload[wander::kFarSaveSize];
  if(game.campaign().serializeFarLanterns(payload,sizeof payload)!=sizeof payload)return nullptr;
  if(wander::storage::encodeFarRecord(farRecord,sizeof farRecord,payload,sequence+1)!=sizeof farRecord)return nullptr;
  return farRecord;
}
EMSCRIPTEN_KEEPALIVE const uint8_t* wander_legacy_record() {
  uint8_t payload[wander::kLegacySaveSize];
  if(game.campaign().serializeLegacy(payload,sizeof(payload))!=sizeof(payload))return nullptr;
  if(wander::storage::encodeLegacyRecord(legacyRecord,sizeof(legacyRecord),payload,sequence+1)!=sizeof(legacyRecord))return nullptr;
  return legacyRecord;
}
EMSCRIPTEN_KEEPALIVE int wander_hidden_record_size(){return int(wander::storage::kHiddenRecordSize);}
EMSCRIPTEN_KEEPALIVE const uint8_t* wander_hidden_record(){
  uint8_t payload[wander::kHiddenSaveSize];
  if(game.campaign().serializeHiddenWays(payload,sizeof payload)!=sizeof payload)return nullptr;
  if(wander::storage::encodeHiddenRecord(hiddenRecord,sizeof hiddenRecord,payload,sequence+1)!=sizeof hiddenRecord)return nullptr;
  return hiddenRecord;
}
EMSCRIPTEN_KEEPALIVE unsigned wander_living_started(){return game.campaign().state().livingStarted;}
EMSCRIPTEN_KEEPALIVE unsigned wander_living_complete(){return game.campaign().state().livingCompleted;}
EMSCRIPTEN_KEEPALIVE unsigned wander_living_repairs(){return game.campaign().state().rainRepairs;}
EMSCRIPTEN_KEEPALIVE unsigned wander_living_setting(unsigned i){return i==0?game.campaign().state().rainIntake:i==1?game.campaign().state().rainBypass:0;}
EMSCRIPTEN_KEEPALIVE int wander_save_slot(){return int(slot^1u);}
EMSCRIPTEN_KEEPALIVE void wander_saved(int success) {
  if(success){++sequence;slot^=1u;}
  game.saved(success!=0);
}
// A restore has three separate phases: semantic validation, verified platform
// persistence, then live replacement. Preparing bytes never mutates the Game.
EMSCRIPTEN_KEEPALIVE const uint8_t* wander_prepare_import(const uint8_t* record,int size) {
  importPrepared=false;
  uint8_t payload[wander::kSaveSize];uint32_t readSequence=0;
  if(!wander::storage::decodeRecord(record,std::max(size,0),payload,readSequence))return nullptr;
  if(wander::storage::encodeRecord(pendingImport,sizeof pendingImport,payload,sequence+1)!=sizeof pendingImport)return nullptr;
  pendingSequence=sequence;pendingSlot=slot;importPrepared=true;
  return pendingImport;
}
EMSCRIPTEN_KEEPALIVE int wander_commit_import() {
  if(!importPrepared||pendingSequence!=sequence||pendingSlot!=slot)return 0;
  importPrepared=false;
  // initialize stages the decoded Campaign and replacement terrain before it
  // commits. A failed scene allocation therefore preserves the live journey.
  if(!game.initialize(pendingImport+12,wander::kSaveSize))return 0;
  ++sequence;slot^=1u;pointerDown=false;game.cancelInput();game.saved(true);
  return 1;
}
EMSCRIPTEN_KEEPALIVE void wander_cancel_import(){importPrepared=false;}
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
EMSCRIPTEN_KEEPALIVE unsigned wander_far_beacons(){unsigned n=0;for(unsigned r=wander::kOriginalRegionCount;r<wander::kHiddenFirstRegion;++r)n+=game.campaign().lit(r);return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_far_surveys(){unsigned n=0;for(unsigned r=wander::kOriginalRegionCount;r<wander::kHiddenFirstRegion;++r)n+=game.campaign().surveyCount(r);return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_far_relics(){unsigned n=0;for(unsigned r=wander::kOriginalRegionCount;r<wander::kHiddenFirstRegion;++r)n+=game.campaign().hasRelic(r);return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_far_started(){return game.campaign().state().continuationStarted?1u:0u;}
EMSCRIPTEN_KEEPALIVE unsigned wander_far_complete(){return game.campaign().state().continuationCompleted?1u:0u;}
EMSCRIPTEN_KEEPALIVE unsigned wander_hidden_started(){return game.campaign().state().hiddenStarted?1u:0u;}
EMSCRIPTEN_KEEPALIVE unsigned wander_hidden_complete(){return game.campaign().state().hiddenCompleted?1u:0u;}
EMSCRIPTEN_KEEPALIVE unsigned wander_hidden_restored(){unsigned n=0;for(unsigned m=game.campaign().state().hiddenSolvedMask;m;m>>=1)n+=m&1u;return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_hidden_discoveries(){unsigned n=0;for(unsigned mask:game.campaign().state().hiddenFound)for(;mask;mask>>=1)n+=mask&1u;return n;}
EMSCRIPTEN_KEEPALIVE unsigned wander_hidden_solved(){return game.campaign().state().hiddenSolvedMask;}
EMSCRIPTEN_KEEPALIVE unsigned wander_hidden_found(unsigned region){return wander::explorationFound(game.campaign().state(),region);}
EMSCRIPTEN_KEEPALIVE unsigned wander_hidden_routes(unsigned region){return wander::explorationRoutes(game.campaign().state(),region);}
EMSCRIPTEN_KEEPALIVE unsigned wander_route_edge(){return game.campaign().state().routeEdge;}
EMSCRIPTEN_KEEPALIVE int wander_route_lateral(){return game.campaign().state().routeLateralQ8;}
EMSCRIPTEN_KEEPALIVE unsigned wander_route_open(unsigned region){return wander::hiddenOpenEdges(game.campaign().state(),region);}
EMSCRIPTEN_KEEPALIVE unsigned wander_hidden_site_count(unsigned region){return wander::isRoutedRegion(region)?wander::hiddenReach(region).siteCount:0;}
EMSCRIPTEN_KEEPALIVE int wander_hidden_site_x(unsigned region,unsigned site){const auto* p=wander::hiddenSite(region,site);return p?p->xQ8:-1;}
EMSCRIPTEN_KEEPALIVE int wander_hidden_site_lateral(unsigned region,unsigned site){const auto* p=wander::hiddenSite(region,site);return p?p->lateralQ8:0;}
EMSCRIPTEN_KEEPALIVE int wander_hidden_site_edge(unsigned region,unsigned site){const auto* p=wander::hiddenSite(region,site);return p?p->edge:-1;}
EMSCRIPTEN_KEEPALIVE int wander_hidden_site_action(unsigned region,unsigned site){const auto* p=wander::hiddenSite(region,site);return p?int(p->action):-1;}
EMSCRIPTEN_KEEPALIVE int wander_hidden_site_optional(unsigned region,unsigned site){const auto* p=wander::hiddenSite(region,site);return p&&p->optional?1:0;}
EMSCRIPTEN_KEEPALIVE unsigned wander_route_edge_count(unsigned region){const auto* g=wander::routeGraph(region);return g?g->edgeCount:0;}
EMSCRIPTEN_KEEPALIVE int wander_route_edge_from(unsigned region,unsigned edge){const auto* g=wander::routeGraph(region);return g&&edge<g->edgeCount?g->edges[edge].from:-1;}
EMSCRIPTEN_KEEPALIVE int wander_route_edge_to(unsigned region,unsigned edge){const auto* g=wander::routeGraph(region);return g&&edge<g->edgeCount?g->edges[edge].to:-1;}
EMSCRIPTEN_KEEPALIVE int wander_route_node_x(unsigned region,unsigned node){const auto* g=wander::routeGraph(region);return g&&node<g->nodeCount?g->nodes[node].xQ8:-1;}
EMSCRIPTEN_KEEPALIVE int wander_route_node_y(unsigned region,unsigned node){const auto* g=wander::routeGraph(region);return g&&node<g->nodeCount?g->nodes[node].yQ8:-1;}
EMSCRIPTEN_KEEPALIVE int wander_route_sample_y(unsigned region,unsigned edge,int x){return wander::routeSample(region,edge,x).yQ8;}
EMSCRIPTEN_KEEPALIVE unsigned wander_heading(){return game.world().pose().heading;}
EMSCRIPTEN_KEEPALIVE unsigned wander_blocked(){return game.world().blocked()?1u:0u;}
EMSCRIPTEN_KEEPALIVE unsigned wander_hidden_setting(unsigned index){const auto& p=game.campaign().state();switch(index){case 0:return p.meridianBearing;case 1:return p.deltaGate;case 2:return p.worksRelayA;case 3:return p.worksRelayB;case 4:return p.crossingSetting;default:return 0;}}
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
