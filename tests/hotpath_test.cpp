#include "wander/game.h"
#include <array>
#include <cstdlib>
#include <iostream>
#include <new>

namespace {
bool counting=false;
unsigned allocations=0;
}
void* operator new(std::size_t n){if(counting)++allocations;if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
// Keep nothrow construction on the same malloc/free path. Otherwise sanitizer
// runtimes may provide their own nothrow new while our ordinary delete uses
// free, reporting a genuine allocator-family mismatch in this test harness.
void* operator new(std::size_t n,const std::nothrow_t&) noexcept{if(counting)++allocations;return std::malloc(n?n:1);}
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
  CHECK(c.enterRegion(6));c.interact();return c;
}
}
int main(){
  Campaign c=completed();std::array<uint8_t,kSaveSize> bytes{};std::array<uint16_t,kWidth+2> row{};
  unsigned frames=0;
  for(unsigned region=0;region<kRegionCount;++region){
    CHECK(c.enterRegion(region));CHECK(c.serialize(bytes.data(),bytes.size())==bytes.size());Game game;CHECK(game.initialize(bytes.data(),bytes.size()));game.activate(UiAction::Continue);
    counting=true;
    for(unsigned frame=0;frame<48;++frame){
      game.key(Key::Forward,true);game.key(Key::Left,frame%16<4);game.key(Key::Right,frame%16>=12);game.advance(17);game.prepareFrame();
      row.front()=0x1234;row.back()=0x5678;
      for(int y=0;y<kHeight;++y){game.renderSpan(0,y,kWidth,row.data()+1);CHECK(row.front()==0x1234&&row.back()==0x5678);}
      CHECK(game.save(bytes.data(),bytes.size())==bytes.size());++frames;
    }
    counting=false;CHECK(allocations==0);
  }
  std::cout<<"PASS hot paths: "<<frames<<" full frames across all ten reaches, zero C++ heap allocations during input/tick/projection/overlay/row/save spans; sizeof(Game)="<<sizeof(Game)<<", sizeof(Campaign)="<<sizeof(Campaign)<<", sizeof(Progress)="<<sizeof(Progress)<<'\n';
}
