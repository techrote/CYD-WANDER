#include "wander/ui.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>

using namespace wander;
namespace {
constexpr uint16_t guard=0xa65b;
using Row=std::array<uint16_t,kUiWidth>;
void seed(Row& row,int y){for(unsigned x=0;x<row.size();++x)row[x]=uint16_t(x*193u+unsigned(y)*71u);}
void assertAction(const UiModel& m,int x,int y,UiAction expected){assert(hitTest(m,x,y)==expected);}
uint64_t frameHash(const UiModel& m){
  uint64_t hash=1469598103934665603ull;Row row{};
  for(int y=0;y<kUiHeight;++y){drawRow(m,y,row.data());for(uint16_t p:row){
    hash^=uint8_t(p);hash*=1099511628211ull;
    hash^=uint8_t(p>>8);hash*=1099511628211ull;
  }}return hash;
}
void endings(){
  UiModel original;original.screen=Screen::Ending;
  original.beaconMask=63;original.surveys=18;original.relics=6;
  // Captured from unchanged e376edd06ef5416a61dbdeb195a496d0c8812784
  // ui.cpp, same model and little-endian RGB565 byte stream.
  assert(frameHash(original)==3732190068609581791ull);
  UiModel continuation=original;continuation.continuationCompleted=true;
  continuation.body="The far lanterns answer the first six. Both journeys remain open.";
  const auto expanded=frameHash(continuation);
  assert(expanded!=frameHash(original));
  continuation.body="Leave an empty page for the next traveller.";
  assert(frameHash(continuation)!=expanded); // The actual supplied story is drawn.
  UiModel hidden=continuation;hidden.hiddenCompleted=true;
  hidden.body="The last crossing is open. Every earlier journey remains yours.";
  assert(frameHash(hidden)!=frameHash(original));assert(frameHash(hidden)!=frameHash(continuation));
  const auto hiddenStory=frameHash(hidden);hidden.body="The quiet service roads now belong to everyone.";
  assert(frameHash(hidden)!=hiddenStory);
  UiModel living=hidden;living.livingCompleted=true;living.body="A valley can work after its keeper leaves.";
  assert(frameHash(living)!=frameHash(hidden));const auto livingStory=frameHash(living);
  living.body="The wheel can rest and the roots hold the bank.";assert(frameHash(living)!=livingStory);
}
void spans(){
  for(unsigned mode=0;mode<=unsigned(Screen::RouteMap);++mode){
    for(unsigned variant=0;variant<8;++variant){
      UiModel m;
      m.screen=Screen(mode);m.settingsPage=uint8_t(variant);m.hasSave=(variant!=0);m.region=uint8_t(variant+2);
      m.selectedRegion=uint8_t(variant+3);m.unlockedMask=1023;m.beaconMask=455;m.canTravel=true;
      m.atlasPage=uint8_t(variant>=3);m.continuationAvailable=variant>=2;
      m.continuationStarted=variant>=4;m.continuationCompleted=variant==5;
      if(variant==6){m.atlasPage=2;m.region=12;m.selectedRegion=13;m.hiddenStarted=true;m.hiddenCompleted=true;m.livingAvailable=true;}
      if(variant==7){m.atlasPage=3;m.region=14;m.selectedRegion=15;m.livingStarted=true;m.livingCompleted=true;m.rainRepairs=3;m.rainIntake=2;m.rainBypass=2;}
      m.choiceEnabledMask=uint8_t(variant%2?7:5);m.selectedChoice=uint8_t(variant%3);
      m.mechanismTitle="THE WATER INTAKE";m.mechanismBody="Three old settings share the water. The channel can be restored without a time limit. Every choice can be tried again.";
      m.mechanismStatus="INTAKE: HIGH / BYPASS: DIVERT";m.choice0="CLOSE INTAKE";m.choice1="LOW FLOW";m.choice2="HIGH FLOW";
      m.navigationSign=variant==5?"LEFT upper / CENTRE shortcut / RIGHT lower":"";
      m.notice=variant==1?"Your discoveries are safe. Keep exploring.":"";
      m.highContrast=variant==2;m.leftHanded=variant==1;
      m.title="A DISCOVERY THAT SPANS TWO LINES";
      m.body="A long field record wraps at word boundaries. The remembered path crosses the crystal floodlands and turns beneath an ancient arch. Every strip must draw exactly the same pixels.";
      m.journalTitle=m.title;m.journalBody=m.body;
      for(int y=0;y<kUiHeight;++y){
        Row full,segmented;seed(full,y);segmented=full;
        drawRow(m,y,full.data());
        for(int x=0;x<kUiWidth;){
          const int count=std::min(kUiWidth-x,1+((x*7+y*11)%47));
          drawSpan(m,x,y,count,segmented.data()+x);x+=count;
        }
        assert(full==segmented);
        std::array<uint16_t,kUiWidth+16> bounded;bounded.fill(guard);
        Row source;seed(source,y);std::copy(source.begin(),source.end(),bounded.begin()+8);
        drawSpan(m,0,y,kUiWidth+100,bounded.data()+8);
        assert(std::equal(full.begin(),full.end(),bounded.begin()+8));
        assert(std::all_of(bounded.begin(),bounded.begin()+8,[](uint16_t p){return p==guard;}));
        assert(std::all_of(bounded.end()-8,bounded.end(),[](uint16_t p){return p==guard;}));
        bounded.fill(guard);bounded[8]=source.back();drawSpan(m,kUiWidth-1,y,50,bounded.data()+8);
        assert(bounded[8]==full.back());
        assert(std::all_of(bounded.begin(),bounded.begin()+8,[](uint16_t p){return p==guard;}));
        assert(std::all_of(bounded.begin()+9,bounded.end(),[](uint16_t p){return p==guard;}));
      }
    }
  }
  for(unsigned region=10;region<16;++region){
    UiModel map;map.screen=Screen::RouteMap;map.region=uint8_t(region);map.mapRegion=uint8_t(region);map.localRoutes=routeGraph(region);
    map.routeEdge=2;map.routeOpenMask=allRouteEdges(region)&~(1u<<7);map.routeVisitedMask=7;
    UiModel inspected=map;inspected.routeEdge=kNoRoute;
    const auto sameReach=frameHash(inspected);inspected.region=0;
    assert(frameHash(inspected)==sameReach); // The inspected graph owns map geometry.
    const auto point=routeSample(region,2,60*256);map.mapXQ8=int16_t(point.xQ8);map.mapYQ8=int16_t(point.yQ8);
    for(int y=0;y<kUiHeight;++y){
      Row full{},split{};drawRow(map,y,full.data());
      for(int x=0;x<kUiWidth;x+=23)drawSpan(map,x,y,std::min(23,kUiWidth-x),split.data()+x);
      assert(full==split);
    }
  }
  UiModel m;m.screen=Screen::Atlas;m.selectedRegion=255;m.region=255;m.unlockedMask=255;m.beaconMask=255;
  Row row{};for(int y=0;y<kUiHeight;++y)drawRow(m,y,row.data());
  // A stale UI selection must stay within its displayed atlas page. In
  // particular, a third-page selection below 10 must never underflow a shift.
  for(unsigned page=0;page<4;++page)for(unsigned selected:{0u,255u}){
    UiModel invalid;invalid.screen=Screen::Atlas;invalid.atlasPage=uint8_t(page);
    invalid.selectedRegion=uint8_t(selected);invalid.region=255;
    invalid.unlockedMask=16383;invalid.beaconMask=1023;invalid.hiddenSolvedMask=15;
    invalid.continuationStarted=true;invalid.hiddenStarted=true;invalid.livingStarted=true;
    UiModel canonical=invalid;
    const unsigned first=page==3?14:page==2?10:page==1?6:0,last=page==3?15:page==2?13:page==1?9:5;
    canonical.selectedRegion=uint8_t(std::clamp(selected,first,last));
    assert(frameHash(invalid)==frameHash(canonical));
  }
  row.fill(guard);
  drawSpan(m,-1,12,320,row.data());drawSpan(m,320,12,1,row.data());
  drawSpan(m,0,-1,320,row.data());drawSpan(m,0,240,320,row.data());
  drawSpan(m,0,12,0,row.data());drawSpan(m,0,12,-3,row.data());
  drawSpan(m,0,12,320,nullptr);
  assert(std::all_of(row.begin(),row.end(),[](uint16_t p){return p==guard;}));
}
void buttons(){
  UiModel m;
  assertAction(m,100,170,UiAction::NewJourney);assertAction(m,160,214,UiAction::Help);
  m.hasSave=true;assertAction(m,160,170,UiAction::Continue);assertAction(m,90,208,UiAction::NewJourney);
  assertAction(m,220,208,UiAction::Help);
  m.screen=Screen::Explore;
  assertAction(m,298,12,UiAction::Pause);assertAction(m,32,219,UiAction::Reverse);
  assertAction(m,160,219,UiAction::Interact);assertAction(m,288,219,UiAction::Atlas);
  assertAction(m,160,120,UiAction::None);
  m.leftHanded=true;assertAction(m,32,219,UiAction::Atlas);assertAction(m,288,219,UiAction::Reverse);
  m.screen=Screen::Pause;
  assertAction(m,160,62,UiAction::Resume);assertAction(m,80,104,UiAction::Atlas);
  assertAction(m,240,104,UiAction::Journal);assertAction(m,80,146,UiAction::Settings);
  assertAction(m,240,146,UiAction::Help);assertAction(m,80,188,UiAction::Save);
  assertAction(m,240,188,UiAction::ReturnCamp);
  m.screen=Screen::Atlas;
  constexpr int xs[]={36,115,115,201,281,281},ys[]={88,60,123,88,60,123};
  for(unsigned i=0;i<6;++i)assertAction(m,xs[i],ys[i],UiAction(unsigned(UiAction::SelectRegion0)+i));
  assertAction(m,160,220,UiAction::None);m.canTravel=true;assertAction(m,160,220,UiAction::Travel);
  assertAction(m,40,220,UiAction::Back);
  assertAction(m,220,16,UiAction::None);
  m.continuationAvailable=true;assertAction(m,220,16,UiAction::AtlasContinuation);
  m.atlasPage=1;m.selectedRegion=6;
  constexpr int fxs[]={42,128,128,266},fys[]={92,64,122,92};
  for(unsigned i=0;i<4;++i)assertAction(m,fxs[i],fys[i],UiAction(unsigned(UiAction::SelectRegion6)+i));
  assertAction(m,220,16,UiAction::AtlasOriginal);
  assertAction(m,160,220,UiAction::BeginContinuation);
  m.continuationAvailable=false;assertAction(m,160,220,UiAction::None);
  m.continuationStarted=true;assertAction(m,160,220,UiAction::Travel);
  m.canTravel=false;assertAction(m,160,220,UiAction::None);
  m.atlasPage=1;m.hiddenAvailable=true;
  assertAction(m,250,177,UiAction::AtlasHidden);
  m.atlasPage=2;m.selectedRegion=10;
  assertAction(m,220,16,UiAction::AtlasContinuation);
  assertAction(m,250,177,UiAction::AtlasOriginal);
  for(unsigned i=0;i<4;++i)assertAction(m,fxs[i],fys[i],UiAction(unsigned(UiAction::SelectRegion10)+i));
  assertAction(m,160,220,UiAction::BeginHidden);
  m.hiddenAvailable=false;assertAction(m,160,220,UiAction::None);
  m.hiddenStarted=true;m.localRoutes=routeGraph(10);m.canTravel=true;
  assertAction(m,130,220,UiAction::LocalMap);assertAction(m,230,220,UiAction::Travel);
  assertAction(m,250,141,UiAction::None);m.livingAvailable=true;
  assertAction(m,250,141,UiAction::AtlasLiving);
  m.atlasPage=3;m.selectedRegion=14;
  assertAction(m,85,82,UiAction::SelectRegion14);assertAction(m,236,111,UiAction::SelectRegion15);
  assertAction(m,220,16,UiAction::AtlasHidden);assertAction(m,250,177,UiAction::AtlasOriginal);
  assertAction(m,160,220,UiAction::BeginLiving);m.livingAvailable=false;
  assertAction(m,160,220,UiAction::None);m.livingStarted=true;m.localRoutes=routeGraph(14);
  assertAction(m,130,220,UiAction::LocalMap);assertAction(m,230,220,UiAction::Travel);
  m.canTravel=false;assertAction(m,230,220,UiAction::None);
  m.screen=Screen::Pause;assertAction(m,240,146,UiAction::LocalMap);
  m.screen=Screen::RouteMap;assertAction(m,160,220,UiAction::Back);assertAction(m,297,16,UiAction::Back);
  m.screen=Screen::Mechanism;
  for(unsigned i=0;i<3;++i)assertAction(m,160,117+int(i)*35,UiAction(unsigned(UiAction::Choice0)+i));
  m.choiceEnabledMask=5;assertAction(m,160,152,UiAction::None);
  assertAction(m,160,220,UiAction::Back);assertAction(m,297,16,UiAction::Back);
  assertAction(m,160,100,UiAction::None);assertAction(m,160,133,UiAction::None);
  m.screen=Screen::Journal;
  assertAction(m,30,220,UiAction::Previous);assertAction(m,160,220,UiAction::Back);assertAction(m,290,220,UiAction::Next);
  m.screen=Screen::Settings;
  constexpr UiAction first[]={UiAction::CycleSpeed,UiAction::CycleBrightness,UiAction::CycleSensitivity,UiAction::ToggleLeftHanded,UiAction::ToggleInvert};
  constexpr UiAction second[]={UiAction::ToggleCompass,UiAction::ToggleHints,UiAction::ToggleMotion,UiAction::ToggleContrast,UiAction::None};
  for(unsigned page=0;page<2;++page){m.settingsPage=uint8_t(page);for(unsigned row=0;row<5;++row)assertAction(m,160,50+int(row)*32,(page?second:first)[row]);}
  m.screen=Screen::Dialogue;assertAction(m,160,219,UiAction::Resume);assertAction(m,160,120,UiAction::None);
  m.screen=Screen::Ending;assertAction(m,160,219,UiAction::Resume);
  m.screen=Screen::ConfirmNew;assertAction(m,80,217,UiAction::Cancel);assertAction(m,240,217,UiAction::ConfirmNew);
  m.screen=Screen::Help;assertAction(m,160,220,UiAction::Back);
  for(int i=0;i<240;++i){assertAction(m,-1,i,UiAction::None);assertAction(m,320,i,UiAction::None);}
  for(int i=0;i<320;++i){assertAction(m,i,-1,UiAction::None);assertAction(m,i,240,UiAction::None);}
}
}
int main(){spans();buttons();endings();std::cout<<"PASS UI: 24,480 full/segmented rows, guarded clipping, four atlases and authoritative local maps, explicit expeditions, three-choice instruments, handedness, settings pages, original ending golden and three distinct authored later endings\n";}
