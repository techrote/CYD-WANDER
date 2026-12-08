// State-matrix tests deliberately use the campaign's position adapter to reach
// authored instruments. They are semantic fixtures, not gameplay witnesses;
// hidden_game_test.cpp independently walks two fresh three-journey campaigns.
#include "wander/hidden.h"
#include "wander/storage.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {
using namespace wander;
using Payload=std::array<uint8_t,kSaveSize>;
using Record=std::array<uint8_t,storage::kRecordSize>;
unsigned checks=0,roundTrips=0,semanticRejections=0;
#define CHECK(e) do {++checks;if(!(e)){std::fprintf(stderr,"hidden_state:%d: %s\n",__LINE__,#e);std::exit(1);}} while(false)
uint32_t crc(const uint8_t* p,size_t n) {
  uint32_t v=0xffffffffu;
  for(size_t i=0;i<n;++i){v^=p[i];for(unsigned b=0;b<8;++b)v=(v>>1)^(0xedb88320u&(0u-(v&1u)));}
  return ~v;
}
void put32(uint8_t* p,uint32_t value){for(unsigned i=0;i<4;++i)p[i]=uint8_t(value>>(8*i));}
Payload save(const Campaign& campaign) {
  Payload result{};CHECK(campaign.serialize(result.data(),result.size())==result.size());return result;
}
void roundTrip(const Campaign& campaign) {
  CHECK(validateHiddenState(campaign.state()));const auto bytes=save(campaign);
  Campaign resumed;CHECK(resumed.deserialize(bytes.data(),bytes.size()));CHECK(save(resumed)==bytes);
  Record record{};CHECK(storage::encodeRecord(record.data(),record.size(),bytes.data(),0xffffffffu)==record.size());
  Payload restored{};uint32_t sequence=17;
  CHECK(storage::decodeRecord(record.data(),record.size(),restored.data(),sequence));
  CHECK(restored==bytes&&sequence==0xffffffffu);++roundTrips;
}
Campaign begin() {
  std::ifstream file("tests/fixtures/far/far-complete-v2.wander.hex");std::string hex;
  CHECK(bool(file>>hex));CHECK(hex.size()==storage::kFarRecordSize*2);
  std::vector<uint8_t> bytes(hex.size()/2);
  for(size_t i=0;i<bytes.size();++i)bytes[i]=uint8_t(std::stoul(hex.substr(i*2,2),nullptr,16));
  Payload payload{};uint32_t sequence=0;
  CHECK(storage::decodeRecord(bytes.data(),bytes.size(),payload.data(),sequence));
  Campaign campaign;CHECK(campaign.deserialize(payload.data(),payload.size()));
  CHECK(campaign.state().completed&&campaign.state().continuationCompleted);
  CHECK(campaign.beginHidden().kind==EventKind::HiddenStarted);CHECK(campaign.enterRegion(10));
  return campaign;
}
void position(Campaign& campaign,unsigned edge,int x,int lateral=0) {
  const auto point=routeSample(campaign.currentRegion(),edge,x,lateral);
  campaign.updateRouteLocation(x,point.yQ8-64*256,lateral,edge,0);
  CHECK(campaign.state().routeEdge==edge&&campaign.state().xQ8==x&&campaign.state().routeLateralQ8==lateral);
}
void at(Campaign& campaign,unsigned region,unsigned site) {
  if(campaign.currentRegion()!=region)CHECK(campaign.enterRegion(region));
  const auto& definition=*hiddenSite(region,site);
  position(campaign,definition.edge,definition.xQ8,definition.lateralQ8);
  CHECK(campaign.nearby().index==site&&campaign.nearby().kind!=InteractionKind::None);
}
void read(Campaign& campaign,unsigned region,unsigned site) {
  at(campaign,region,site);CHECK(campaign.interact().kind==EventKind::Surveyed);
}
Event choose(Campaign& campaign,unsigned region,unsigned site,unsigned choice) {
  at(campaign,region,site);CHECK(campaign.mechanism().active);return campaign.chooseMechanism(choice);
}
Campaign middle() {
  auto campaign=begin();read(campaign,10,0);
  CHECK(choose(campaign,10,2,1).kind==EventKind::HiddenRestored);
  CHECK(campaign.unlocked(11)&&campaign.unlocked(12)&&!campaign.unlocked(13));return campaign;
}
void solveDelta(Campaign& campaign) {
  choose(campaign,11,0,1);read(campaign,11,1);
  CHECK(choose(campaign,11,2,1).kind==EventKind::HiddenRestored);
}
void solveWorks(Campaign& campaign) {
  choose(campaign,12,0,0);choose(campaign,12,1,1);
  CHECK(choose(campaign,12,2,0).kind==EventKind::HiddenRestored);
}
Campaign last() {
  auto campaign=middle();solveDelta(campaign);solveWorks(campaign);
  CHECK(campaign.state().hiddenSolvedMask==7&&campaign.unlocked(13));return campaign;
}
void unchangedChoice(Campaign& campaign,unsigned choice) {
  const auto before=save(campaign);const auto event=campaign.chooseMechanism(choice);
  CHECK(event.kind==EventKind::None&&!event.changed);CHECK(save(campaign)==before);
}
void meridianMatrix() {
  auto locked=begin();at(locked,10,2);CHECK(locked.mechanism().enabledMask==0);
  for(unsigned choice=0;choice<4;++choice)unchangedChoice(locked,choice);
  for(unsigned bearing=0;bearing<2;++bearing)for(unsigned choice=0;choice<3;++choice) {
    auto campaign=begin();read(campaign,10,bearing);const auto event=choose(campaign,10,2,choice);
    CHECK(campaign.state().meridianBearing==choice);
    CHECK(campaign.state().hiddenSolvedMask==(choice==1?1u:0u));
    CHECK((event.kind==EventKind::HiddenRestored)==(choice==1));
    CHECK(bool(campaign.hiddenOpenEdges(10)&(1u<<7))==(choice==1));
    CHECK(campaign.unlocked(11)==(choice==1)&&campaign.unlocked(12)==(choice==1));
    unchangedChoice(campaign,3);roundTrip(campaign);
    const auto stable=save(campaign);CHECK(!campaign.chooseMechanism(choice).changed);CHECK(save(campaign)==stable);
    if(choice==1) {
      choose(campaign,10,2,2);CHECK(campaign.state().hiddenSolvedMask==1);
      CHECK(campaign.hiddenOpenEdges(10)&(1u<<7));roundTrip(campaign);
    }
  }
  CHECK(locked.enterRegion(10));unchangedChoice(locked,1);
}
void deltaMatrix() {
  // Every sluice setting is reversible; checking or reading never latches a road.
  for(unsigned gate=0;gate<3;++gate)for(unsigned winch=0;winch<3;++winch) {
    auto campaign=middle();choose(campaign,11,0,gate);read(campaign,11,1);
    choose(campaign,11,2,winch);const bool solved=gate==1&&winch==1;
    CHECK(bool(campaign.state().hiddenSolvedMask&2u)==solved);
    CHECK(bool(campaign.hiddenOpenEdges(11)&(1u<<7))==(gate==1));roundTrip(campaign);
    CHECK(campaign.enterRegion(11));CHECK(campaign.state().deltaGate==gate);
    CHECK(campaign.state().routeEdge==0&&campaign.state().xQ8==kCampQ8);
    for(unsigned revisit=0;revisit<3;++revisit) {
      choose(campaign,11,0,revisit);
      CHECK(bool(campaign.hiddenOpenEdges(11)&(1u<<7))==(solved||revisit==1));roundTrip(campaign);
    }
  }
  auto missingGauge=middle();choose(missingGauge,11,0,1);
  const auto refusal=choose(missingGauge,11,2,1);
  CHECK(!(missingGauge.state().hiddenSolvedMask&2u));CHECK(std::strstr(refusal.text,"gauge"));roundTrip(missingGauge);
  // A closed branch rejects the position adapter as well as ordinary motion.
  choose(missingGauge,11,0,0);const auto before=save(missingGauge);
  const auto point=routeSample(11,7,55*256);
  missingGauge.updateRouteLocation(point.xQ8,point.yQ8-64*256,0,7,0);CHECK(save(missingGauge)==before);
}
void relayMatrix() {
  for(unsigned near=0;near<3;++near)for(unsigned far=0;far<3;++far)for(unsigned action=0;action<3;++action) {
    auto campaign=middle();CHECK(campaign.enterRegion(12));
    CHECK((hiddenVisualState(campaign.state(),12)&96u)==0);
    choose(campaign,12,0,near);CHECK((hiddenVisualState(campaign.state(),12)&96u)==32u);
    roundTrip(campaign);choose(campaign,12,1,far);
    CHECK((hiddenVisualState(campaign.state(),12)&96u)==96u);
    choose(campaign,12,2,action);const bool solved=near==0&&far==1&&action==0;
    CHECK(bool(campaign.state().hiddenSolvedMask&4u)==solved);
    CHECK(bool(campaign.hiddenOpenEdges(12)&(1u<<7))==solved);
    CHECK(campaign.state().worksRelayA==(action==1?0:near));
    CHECK(campaign.state().worksRelayB==(action==1?0:far));roundTrip(campaign);
    if(solved) {
      choose(campaign,12,2,1);CHECK(campaign.state().worksRelayA==0&&campaign.state().worksRelayB==0);
      CHECK(campaign.state().hiddenSolvedMask&4u);CHECK(campaign.hiddenOpenEdges(12)&(1u<<7));roundTrip(campaign);
    }
  }
  auto uninspected=middle();choose(uninspected,12,1,1);
  CHECK(choose(uninspected,12,2,0).kind!=EventKind::HiddenRestored);
  CHECK((hiddenVisualState(uninspected.state(),12)&96u)==64u);roundTrip(uninspected);
  choose(uninspected,12,0,0);CHECK(choose(uninspected,12,2,0).kind==EventKind::HiddenRestored);roundTrip(uninspected);
}
void crossingMatrix() {
  auto locked=last();at(locked,13,1);CHECK(locked.mechanism().enabledMask==0);
  for(unsigned choice=0;choice<3;++choice)unchangedChoice(locked,choice);
  for(unsigned choice=0;choice<3;++choice) {
    auto campaign=last();read(campaign,13,0);choose(campaign,13,1,choice);
    CHECK(bool(campaign.state().hiddenSolvedMask&8u)==(choice==2));
    CHECK(bool(campaign.hiddenOpenEdges(13)&(1u<<5))==(choice==2));
    CHECK(!campaign.state().hiddenCompleted);roundTrip(campaign);
    if(choice==2) {
      at(campaign,13,2);CHECK(campaign.interact().kind==EventKind::HiddenComplete);
      CHECK(campaign.state().hiddenCompleted&&campaign.state().completed&&campaign.state().continuationCompleted);roundTrip(campaign);
      CHECK(campaign.interact().kind==EventKind::Revisited);
      choose(campaign,13,1,0);CHECK(campaign.state().hiddenCompleted&&campaign.hiddenOpenEdges(13)&(1u<<5));roundTrip(campaign);
      CHECK(campaign.enterRegion(0));roundTrip(campaign);
      CHECK(campaign.enterRegion(13));CHECK(campaign.state().routeEdge==0&&campaign.state().laneQ8==0);
    }
  }
}
void rejects(Payload bad,const Payload& valid) {
  put32(bad.data()+bad.size()-4,crc(bad.data(),bad.size()-4));
  Campaign live;live.newJourney(0x87654321u);auto settings=live.settings();settings.brightness=25;settings.showHints=false;live.setSettings(settings);
  const auto before=save(live);CHECK(!live.deserialize(bad.data(),bad.size()));CHECK(save(live)==before);
  Record record{};CHECK(storage::encodeRecord(record.data(),record.size(),valid.data(),9)==record.size());
  std::memcpy(record.data()+12,bad.data(),bad.size());put32(record.data()+record.size()-4,crc(record.data(),record.size()-4));
  Payload output{};output.fill(0xa5);const auto untouched=output;uint32_t sequence=123;
  CHECK(!storage::decodeRecord(record.data(),record.size(),output.data(),sequence));CHECK(output==untouched&&sequence==123);
  ++semanticRejections;
}
void corrupt(const Campaign& campaign,unsigned offset,uint8_t value) {
  const auto valid=save(campaign);auto bad=valid;bad[offset]=value;CHECK(bad!=valid);rejects(bad,valid);
}
void semanticStates() {
  auto fresh=begin();roundTrip(fresh);
  corrupt(fresh,129,2); // Middle solved without the receiver.
  corrupt(fresh,133,4); // Receiver configured without either bearing or its edge.
  corrupt(fresh,141,0); // Current route absent from traversal history.
  corrupt(fresh,142,128); // Nonexistent edge bit.
  corrupt(fresh,149,1); // Configuration without an inspected receiver.
  auto openRoad=middle();choose(openRoad,11,0,1);position(openRoad,7,55*256);roundTrip(openRoad);
  corrupt(openRoad,150,0); // Current position on a now closed causeway.
  corrupt(openRoad,130,3); // Same x lies outside the substituted edge.
  corrupt(openRoad,26,uint8_t(save(openRoad)[26]^1u)); // Edge/world coordinate disagreement.
  corrupt(openRoad,131,1); // Lateral changed without corresponding world coordinate.
  auto complete=last();read(complete,13,0);choose(complete,13,1,2);at(complete,13,2);complete.interact();roundTrip(complete);
  const auto bytes=save(complete);
  corrupt(complete,128,uint8_t(bytes[128]&~2u)); // End record without ending flag.
  corrupt(complete,128,uint8_t(bytes[128]&~1u)); // Third campaign state without opt-in.
  corrupt(complete,129,7); // End reached without opened last crossing.
  corrupt(complete,139,uint8_t(bytes[139]&~4u)); // Ending flag without its record.
  corrupt(complete,145,uint8_t(bytes[145]&~2u)); // Inspected near relay without its route.
  corrupt(complete,25,0);corrupt(complete,25,127); // Out-of-edge positions with valid CRCs.
  for(unsigned offset:{149u,150u,151u,152u,153u})corrupt(complete,offset,3);
  for(unsigned offset:{133u,135u,137u,139u})corrupt(complete,offset,255);
  // Every raw bit mutation of a rich final state rejects before commit.
  for(size_t byte=0;byte<bytes.size();++byte)for(unsigned bit=0;bit<8;++bit) {
    auto bad=bytes;bad[byte]^=uint8_t(1u<<bit);Campaign live;const auto before=save(live);
    CHECK(!live.deserialize(bad.data(),bad.size()));CHECK(save(live)==before);
  }
}
}
int main() {
  meridianMatrix();deltaMatrix();relayMatrix();crossingMatrix();semanticStates();
  std::printf("PASS hidden state matrices: %u checks; %u complete payload/journal round trips, %u repaired-CRC semantic rejections, all receiver/water/relay/dial choices, disabled/off-site actions, safe reset and latched-road revisits. These are state fixtures, not input playthroughs.\n",checks,roundTrips,semanticRejections);
}
