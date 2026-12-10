#include "wander/game.h"
#include "wander/journal_transfer.h"
#include "wander/hidden.h"
#include <array>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <new>

namespace {
bool counting=false;
bool failNothrow=false;
unsigned allocations=0;
}
void* operator new(std::size_t n){if(counting)++allocations;if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
// Keep nothrow construction on the same malloc/free path. Otherwise sanitizer
// runtimes may provide their own nothrow new while our ordinary delete uses
// free, reporting a genuine allocator-family mismatch in this test harness.
void* operator new(std::size_t n,const std::nothrow_t&) noexcept{if(failNothrow){failNothrow=false;return nullptr;}if(counting)++allocations;return std::malloc(n?n:1);}
void* operator new[](std::size_t n,const std::nothrow_t& tag) noexcept{return ::operator new(n,tag);}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete[](void* p) noexcept{std::free(p);}
void operator delete(void* p,const std::nothrow_t&) noexcept{std::free(p);}
void operator delete[](void* p,const std::nothrow_t&) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
void operator delete[](void* p,std::size_t) noexcept{std::free(p);}
namespace {
using namespace wander;
#define CHECK(x) do{if(!(x)){counting=false;std::cerr<<"hotpath failure "<<__LINE__<<": "<<#x<<'\n';std::exit(1);}}while(false)
void at(Campaign& c,unsigned i){const auto& p=c.region().landmarks[i];c.updateLocation(p.xQ8,p.laneQ8,0);}
void light(Campaign& c){c.updateLocation(c.region().beaconXQ8,0,0);CHECK(c.interact().kind==EventKind::BeaconLit);}
Campaign completed(){
  // State setup is separate from the real-input witness in continuation_test.
  Campaign c;for(unsigned r=0;r<6;++r){CHECK(c.enterRegion(r));for(unsigned i=0;i<3;++i){at(c,i);c.interact();}light(c);}
  CHECK(c.enterRegion(0));c.interact();c.beginContinuation();
  for(unsigned r=6;r<10;++r){CHECK(c.enterRegion(r));for(unsigned i=0;i<3;++i){at(c,i);if(r==7)c.chooseMechanism(i==0?2:i==1?1:0);else if(i<2)c.interact();else if(r==8){c.chooseMechanism(0);c.chooseMechanism(2);c.chooseMechanism(1);}else c.chooseMechanism(r==6?1:0);}light(c);}
  CHECK(c.enterRegion(6));c.interact();
  // Allocation fixture only: authoritative Campaign transitions prepare all
  // regions. The separate hidden input witness walks every required route.
  CHECK(c.beginHidden().changed);
  const auto hiddenAt=[&](unsigned site){
    const auto* def=hiddenSite(c.currentRegion(),site);CHECK(def);
    const auto point=hiddenSitePoint(c.currentRegion(),site);
    c.updateRouteLocation(def->xQ8,point.yQ8-64*256,def->lateralQ8,def->edge,0);
    CHECK(c.nearby().index==site&&c.nearby().kind!=InteractionKind::None);
  };
  CHECK(c.enterRegion(10));hiddenAt(0);c.interact();hiddenAt(2);c.chooseMechanism(1);
  CHECK(c.enterRegion(11));hiddenAt(0);c.chooseMechanism(1);hiddenAt(1);c.interact();hiddenAt(2);c.chooseMechanism(1);
  CHECK(c.enterRegion(12));hiddenAt(0);c.chooseMechanism(0);hiddenAt(1);c.chooseMechanism(1);hiddenAt(2);c.chooseMechanism(0);
  CHECK(c.enterRegion(13));hiddenAt(0);c.interact();hiddenAt(1);c.chooseMechanism(2);hiddenAt(2);c.interact();
  CHECK(c.state().hiddenCompleted&&c.state().hiddenSolvedMask==15);CHECK(c.beginLiving().changed);return c;
}
void initializationIsAtomic(){
  Game game;CHECK(game.initialize());game.activate(UiAction::NewJourney);
  game.activate(UiAction::Back);game.activate(UiAction::Back);
  CHECK(game.ui().screen==Screen::Explore);game.key(Key::Forward,true);game.advance(17);game.prepareFrame();
  std::array<uint8_t,kSaveSize> before{},incoming{},after{};
  CHECK(game.save(before.data(),before.size())==before.size());
  const auto pose=game.world().pose();const auto worldHash=game.world().stateHash();const auto ticks=game.simulationTicks();
  Campaign other;other.newJourney(0x12345678u);CHECK(other.serialize(incoming.data(),incoming.size())==incoming.size());CHECK(before!=incoming);
  failNothrow=true;CHECK(!game.initialize(incoming.data(),incoming.size()));CHECK(!failNothrow);
  CHECK(game.save(after.data(),after.size())==after.size()&&after==before);
  CHECK(game.ui().screen==Screen::Explore&&game.ui().walking&&game.simulationTicks()==ticks);
  CHECK(game.world().stateHash()==worldHash&&game.world().pose().xQ8==pose.xQ8);
  auto corrupt=incoming;corrupt[12]^=1;
  CHECK(!game.initialize(corrupt.data(),corrupt.size()));CHECK(!game.initialize(nullptr,kSaveSize));CHECK(!game.initialize(incoming.data(),0));
  CHECK(game.save(after.data(),after.size())==after.size()&&after==before);CHECK(game.world().stateHash()==worldHash);
  game.advance(17);CHECK(game.world().pose().xQ8>pose.xQ8);game.key(Key::Forward,false);
  CHECK(game.initialize(incoming.data(),incoming.size()));CHECK(game.ui().screen==Screen::Title&&game.ui().hasSave);
  CHECK(game.save(after.data(),after.size())==after.size()&&after==incoming);
  game.activate(UiAction::Continue);game.activate(UiAction::Pause);game.activate(UiAction::Settings);
  for(UiAction action:{UiAction::CycleSpeed,UiAction::CycleBrightness,UiAction::CycleSensitivity,UiAction::ToggleLeftHanded,UiAction::ToggleInvert,
      UiAction::ToggleCompass,UiAction::ToggleHints,UiAction::ToggleMotion,UiAction::ToggleContrast})game.activate(action);
  CHECK(game.save(before.data(),before.size())==before.size());CHECK(game.initialize(before.data(),before.size()));
  game.activate(UiAction::NewJourney);CHECK(game.ui().screen==Screen::ConfirmNew);
  const auto retainedWorld=game.world().stateHash();failNothrow=true;game.activate(UiAction::ConfirmNew);CHECK(!failNothrow);
  CHECK(game.ui().screen==Screen::ConfirmNew&&game.world().stateHash()==retainedWorld);
  CHECK(game.save(after.data(),after.size())==after.size()&&after==before);
  game.activate(UiAction::ConfirmNew);CHECK(game.ui().screen==Screen::Dialogue);CHECK(game.save(after.data(),after.size())==after.size());
  for(unsigned offset=39;offset<=42;++offset)CHECK(after[offset]==before[offset]);
}
void transferDoesNotAllocate(){
  Campaign campaign;std::array<uint8_t,kSaveSize> payload{};std::array<uint8_t,kLegacySaveSize> old{};
  std::array<uint8_t,storage::kRecordSize> current{};std::array<uint8_t,storage::kLegacyRecordSize> legacy{};
  CHECK(campaign.serialize(payload.data(),payload.size())==payload.size());CHECK(campaign.serializeLegacy(old.data(),old.size())==old.size());
  CHECK(storage::encodeRecord(current.data(),current.size(),payload.data(),17)==current.size());CHECK(storage::encodeLegacyRecord(legacy.data(),legacy.size(),old.data(),16)==legacy.size());
  journal_transfer::Parser parser;constexpr char hex[]="0123456789abcdef";
  counting=true;
  for(unsigned which=0;which<2;++which){
    for(char c:"IMPORT ")if(c)CHECK(parser.feed(c)==journal_transfer::Command::None);
    const uint8_t* bytes=which?legacy.data():current.data();const size_t size=which?legacy.size():current.size();
    for(size_t i=0;i<size;++i){CHECK(parser.feed(hex[bytes[i]>>4])==journal_transfer::Command::None);CHECK(parser.feed(hex[bytes[i]&15])==journal_transfer::Command::None);}
    CHECK(parser.feed('\n')==journal_transfer::Command::Import);CHECK(std::memcmp(parser.payload(),payload.data(),payload.size())==0);parser.reset();
  }
  counting=false;CHECK(allocations==0);
}
}
int main(){
  initializationIsAtomic();
  transferDoesNotAllocate();
  Campaign c=completed();std::array<uint8_t,kSaveSize> bytes{};std::array<uint16_t,kWidth+2> row{};
  unsigned frames=0;
  for(unsigned region=0;region<kRegionCount;++region){
    CHECK(c.enterRegion(region));CHECK(c.serialize(bytes.data(),bytes.size())==bytes.size());Game game;CHECK(game.initialize(bytes.data(),bytes.size()));game.activate(UiAction::Continue);
    counting=true;
    for(unsigned frame=0;frame<(isRoutedRegion(region)?720u:48u);++frame){
      game.key(Key::Forward,true);game.key(Key::Left,frame%16<4);game.key(Key::Right,frame%16>=12);game.advance(17);game.prepareFrame();
      row.front()=0x1234;row.back()=0x5678;
      for(int y=0;y<kHeight;++y){game.renderSpan(0,y,kWidth,row.data()+1);CHECK(row.front()==0x1234&&row.back()==0x5678);}
      CHECK(game.save(bytes.data(),bytes.size())==bytes.size());++frames;
    }
    counting=false;CHECK(allocations==0);
  }
  std::cout<<"PASS hot paths: "<<frames<<" full frames across all sixteen reaches, including physical graph transitions; zero C++ heap allocations during input/tick/projection/overlay/row/save and journal parsing; failed-load atomicity; sizeof(Game)="<<sizeof(Game)<<", sizeof(Campaign)="<<sizeof(Campaign)<<", sizeof(Progress)="<<sizeof(Progress)<<'\n';
}
