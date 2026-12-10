#include "wander/game.h"
#include "wander/hidden.h"
#include "wander/living.h"
#include <array>
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>

using namespace wander;
namespace {
unsigned records=0;
unsigned wrappedLines(const char* source,unsigned columns){
  // Independent word-oriented layout check: each whole word occupies the
  // current line if it fits, otherwise the next. Long words consume columns.
  unsigned lines=1,used=0;
  const std::string text=source?source:"";
  size_t pos=0;
  while(pos<text.size()){
    if(text[pos]=='\n'){++lines;used=0;++pos;continue;}
    if(text[pos]==' '){++pos;continue;}
    size_t end=pos;while(end<text.size()&&text[end]!=' '&&text[end]!='\n')++end;
    unsigned length=unsigned(end-pos);
    if(used&&used+1+length>columns){++lines;used=0;}
    if(used)++used;
    while(length>columns-used){length-=columns-used;++lines;used=0;}
    used+=length;pos=end;
  }
  return lines;
}
void fit(const char* title,const char* text,bool journal=false){
  const unsigned titleLines=wrappedLines(title,journal?44:46);
  const unsigned bodyLines=wrappedLines(text,journal?43:46);
  if(titleLines>2||bodyLines>(journal?8u:6u)){
    std::cerr<<"Text overflow: "<<title<<" title="<<titleLines<<" body="<<bodyLines<<"\n";
    assert(false);
  }
  ++records;
}
void fit(const Event& event){assert(event.kind!=EventKind::None);fit(event.title,event.text);}
}
int main(){
  Game game;assert(game.initialize());game.activate(UiAction::NewJourney);
  assert(game.ui().screen==Screen::Dialogue);fit(game.ui().title,game.ui().body);
  Campaign campaign;
  for(unsigned region=0;region<kOriginalRegionCount;++region){
    const auto& def=kRegions[region];assert(campaign.enterRegion(region));
    fit(def.name,def.introduction);fit(campaign.interact());
    campaign.updateLocation(def.beaconXQ8,0,0);const auto locked=campaign.interact();
    assert(locked.kind==EventKind::BeaconLocked);fit(locked);
    for(unsigned landmark=0;landmark<kLandmarksPerRegion;++landmark){
      const auto& item=def.landmarks[landmark];campaign.updateLocation(item.xQ8,item.laneQ8,0);
      fit(campaign.interact());fit(campaign.interact());
      assert(wrappedLines(campaign.objective(),37)<=2);
    }
    campaign.updateLocation(def.relicXQ8,def.relicLaneQ8,0);fit(campaign.interact());
    campaign.updateLocation(def.beaconXQ8,0,0);fit(campaign.interact());
    assert(wrappedLines(campaign.objective(),37)<=2);
  }
  assert(campaign.enterRegion(0));fit(campaign.interact());assert(campaign.state().completed);
  fit(campaign.interact());
  std::array<uint8_t,kSaveSize> save{};assert(campaign.serialize(save.data(),save.size())==save.size());
  assert(game.initialize(save.data(),save.size()));game.activate(UiAction::Continue);game.activate(UiAction::Journal);
  const unsigned pages=game.ui().journalPages;assert(pages==32);
  for(unsigned page=0;page<pages;++page){
    assert(game.ui().journalPage==page);fit(game.ui().journalTitle,game.ui().journalBody,true);game.activate(UiAction::Next);
  }
  assert(game.ui().journalPage==pages-1);
  for(unsigned region=0;region<6;++region){
    assert(campaign.enterRegion(region));assert(wrappedLines(campaign.objective(),37)<=2);
  }
  fit(campaign.beginContinuation());
  for(unsigned region=6;region<kHiddenFirstRegion;++region){
    assert(campaign.enterRegion(region));const auto& def=campaign.region();
    fit(def.name,def.introduction);fit(def.beaconName,def.beaconText);fit(def.relicName,def.relicText);
    for(unsigned landmark=0;landmark<3;++landmark){
      const auto& point=def.landmarks[landmark];fit(point.name,point.text);
      campaign.updateLocation(point.xQ8,point.laneQ8,0);
      if(region!=7&&landmark<2)fit(campaign.interact());
      else{
        const auto view=campaign.mechanism();assert(view.active);
        assert(wrappedLines(view.title,47)<=1&&wrappedLines(view.body,47)<=3&&wrappedLines(view.status,47)<=2);
        for(const auto* choice:view.choices)assert(std::strlen(choice)<=36);
        if(region==7)fit(campaign.chooseMechanism(landmark==0?2:landmark==1?1:0));
        else if(region==8){fit(campaign.chooseMechanism(0));fit(campaign.chooseMechanism(2));fit(campaign.chooseMechanism(1));}
        else fit(campaign.chooseMechanism(region==6?1:0));
      }
      assert(wrappedLines(campaign.objective(),37)<=2);
    }
    campaign.updateLocation(def.relicXQ8,def.relicLaneQ8,0);fit(campaign.interact());
    campaign.updateLocation(def.beaconXQ8,0,0);fit(campaign.interact());
  }
  assert(campaign.enterRegion(6));fit(campaign.interact());assert(campaign.state().continuationCompleted);
  assert(campaign.serialize(save.data(),save.size())==save.size());
  assert(game.initialize(save.data(),save.size()));game.activate(UiAction::Continue);game.activate(UiAction::Journal);
  assert(game.ui().journalPages==54);
  for(unsigned page=0;page<game.ui().journalPages;++page){fit(game.ui().journalTitle,game.ui().journalBody,true);game.activate(UiAction::Next);}
  fit(campaign.beginHidden());
  const auto hiddenAt=[&](unsigned site){
    const auto* def=hiddenSite(campaign.currentRegion(),site);assert(def);
    const auto point=hiddenSitePoint(campaign.currentRegion(),site);
    campaign.updateRouteLocation(def->xQ8,point.yQ8-64*256,def->lateralQ8,def->edge,0);
    assert(campaign.nearby().index==site&&campaign.nearby().kind!=InteractionKind::None);
  };
  const auto choice=[&](unsigned selection){
    const auto view=campaign.mechanism();assert(view.active);
    if(wrappedLines(view.body,47)>3){std::cerr<<"Mechanism body clips: "<<view.title<<" / "<<view.body<<'\n';assert(false);}
    assert(wrappedLines(view.title,47)<=1&&wrappedLines(view.status,47)<=2);
    for(const auto* label:view.choices)assert(std::strlen(label)<=36);
    const auto event=campaign.chooseMechanism(selection);
    if(event.kind!=EventKind::None){
      fit(event);
      if(wrappedLines(event.text,47)>2){std::cerr<<"Mechanism feedback clips: "<<event.title<<" / "<<event.text<<'\n';assert(false);}
    }
  };
  for(unsigned region=10;region<kLivingFirstRegion;++region){
    assert(campaign.enterRegion(region));fit(campaign.region().name,campaign.region().introduction);
    const auto& reach=hiddenReach(region);
    for(unsigned site=0;site<reach.siteCount;++site)fit(reach.sites[site].name,reach.sites[site].text);
    if(region==10){hiddenAt(0);fit(campaign.interact());hiddenAt(2);choice(0);choice(2);choice(1);}
    if(region==11){hiddenAt(2);choice(0);choice(1);choice(2);hiddenAt(0);choice(0);choice(2);choice(1);hiddenAt(1);fit(campaign.interact());hiddenAt(2);choice(1);}
    if(region==12){hiddenAt(2);choice(0);choice(1);choice(2);hiddenAt(0);choice(1);choice(2);choice(0);hiddenAt(1);choice(0);choice(2);choice(1);hiddenAt(2);choice(0);}
    if(region==13){hiddenAt(0);fit(campaign.interact());hiddenAt(1);choice(0);choice(1);choice(2);hiddenAt(2);fit(campaign.interact());}
    for(unsigned site=0;site<reach.siteCount;++site)if(reach.sites[site].action==HiddenAction::Record||reach.sites[site].action==HiddenAction::Keepsake){hiddenAt(site);fit(campaign.interact());}
    assert(wrappedLines(campaign.objective(),37)<=2);
  }
  assert(campaign.state().hiddenCompleted);
  assert(campaign.serialize(save.data(),save.size())==save.size());
  assert(game.initialize(save.data(),save.size()));game.activate(UiAction::Continue);game.activate(UiAction::Journal);
  assert(game.ui().journalPages==77);
  for(unsigned page=0;page<game.ui().journalPages;++page){fit(game.ui().journalTitle,game.ui().journalBody,true);game.activate(UiAction::Next);}
  fit(campaign.beginLiving());
  for(unsigned region=14;region<16;++region){
    assert(campaign.enterRegion(region));fit(campaign.region().name,campaign.region().introduction);
    const auto& reach=hiddenReach(region);fit("Conclusion",reach.solvedText);
    for(unsigned site=0;site<reach.siteCount;++site)fit(reach.sites[site].name,reach.sites[site].text);
    if(region==14){hiddenAt(0);for(unsigned c=0;c<3;++c)choice(c);hiddenAt(1);fit(campaign.interact());}
    else{hiddenAt(0);for(unsigned c=0;c<3;++c)choice(c);for(unsigned site=1;site<3;++site){hiddenAt(site);fit(campaign.interact());}
      for(unsigned site=3;site<5;++site){hiddenAt(site);for(unsigned c=0;c<3;++c)choice(c);}}
    for(unsigned site=0;site<reach.siteCount;++site)if(reach.sites[site].optional&&(campaign.hiddenOpenEdges(region)&(1u<<reach.sites[site].edge))){hiddenAt(site);fit(campaign.interact());}
    assert(wrappedLines(campaign.objective(),37)<=2);
  }
  for(unsigned route=1;route<3;++route){
    assert(campaign.enterRegion(14));hiddenAt(0);choice(route);
    assert(campaign.enterRegion(15));hiddenAt(0);choice(route);hiddenAt(route==1?3:4);choice(0);
  }
  assert(campaign.enterRegion(14));hiddenAt(0);choice(0);
  for(unsigned site=3;site<hiddenReach(14).siteCount;++site){hiddenAt(site);fit(campaign.interact());}
  hiddenAt(2);fit(campaign.interact());assert(campaign.state().livingCompleted);
  assert(campaign.serialize(save.data(),save.size())==save.size());
  assert(game.initialize(save.data(),save.size()));game.activate(UiAction::Continue);game.activate(UiAction::Journal);
  assert(game.ui().journalPages==93);
  for(unsigned page=0;page<game.ui().journalPages;++page){fit(game.ui().journalTitle,game.ui().journalBody,true);game.activate(UiAction::Next);}
  std::cout<<"PASS narrative: "<<records<<" live story/event/journal layouts, all 93 journal pages and instrument text, objectives fit without clipping\n";
}
