#include "wander/living.h"
#include <algorithm>
#include <cstdlib>
#include <limits>

namespace wander {
namespace {
constexpr uint16_t bit(unsigned n){return uint16_t(1u<<n);}
unsigned countBits(unsigned n){unsigned count=0;for(;n;n&=n-1)++count;return count;}
bool found(const Progress& p,unsigned region,unsigned site){return (p.hiddenFound[region-10]&bit(site))!=0;}
bool actionFound(const Progress& p,unsigned region,HiddenAction action,bool requiredOnly=false) {
  const auto& reach=hiddenReach(region);
  for(unsigned i=0;i<reach.siteCount;++i)
    if(reach.sites[i].action==action&&(!requiredOnly||!reach.sites[i].optional)&&found(p,region,i))return true;
  return false;
}
unsigned actionSite(unsigned region,HiddenAction action) {
  const auto& reach=hiddenReach(region);
  for(unsigned i=0;i<reach.siteCount;++i)if(reach.sites[i].action==action)return i;
  return 0;
}
bool instrument(HiddenAction action){return action!=HiddenAction::Record&&action!=HiddenAction::Keepsake&&action!=HiddenAction::CrossingEnd;}
void countEvent(Progress& p,const Event& event) {
  if(event.changed&&p.interactions!=std::numeric_limits<uint32_t>::max())++p.interactions;
}
bool mark(Progress& p,unsigned site){auto& bits=p.hiddenFound[p.region-10];const bool changed=!(bits&bit(site));bits|=bit(site);return changed;}
const char* relayStatus(const Progress& p) {
  const bool first=actionFound(p,12,HiddenAction::RelayNear)&&p.worksRelayA==0;
  const bool second=first&&actionFound(p,12,HiddenAction::RelayFar)&&p.worksRelayB==1;
  return second?"Two windows lit: MID then HOME.":first?"First window lit; outgoing window dark.":"Both windows dark. Inspect the source line.";
}
}
uint16_t hiddenUnlockedMask(const Progress& p) {
  if(!p.hiddenStarted)return 0;
  uint16_t mask=bit(10);
  if(p.hiddenSolvedMask&1u)mask|=bit(11)|bit(12);
  if((p.hiddenSolvedMask&6u)==6u)mask|=bit(13);
  return mask;
}
uint16_t hiddenOpenEdges(const Progress& p,unsigned region) {
  if(isLivingRegion(region))return livingOpenEdges(p,region);
  const auto* graph=routeGraph(region);if(!graph)return 0;
  uint16_t mask=0;
  for(unsigned i=0;i<graph->edgeCount;++i) {
    bool open=false;
    switch(graph->edges[i].gate) {
      case RouteGate::Open:open=true;break;
      case RouteGate::MeridianLink:open=p.hiddenSolvedMask&1u;break;
      case RouteGate::DeltaCauseway:open=p.deltaGate==1||(p.hiddenSolvedMask&2u);break;
      case RouteGate::WorksService:open=p.hiddenSolvedMask&4u;break;
      case RouteGate::LastCrossing:open=p.hiddenSolvedMask&8u;break;
      default:break;
    }
    if(open)mask|=bit(i);
  }
  return mask;
}
Interaction hiddenNearby(const Progress& p) {
  if(isLivingRegion(p.region))return livingNearby(p);
  if(!isHiddenRegion(p.region)||!p.hiddenStarted)return {};
  const auto& reach=hiddenReach(p.region);
  for(unsigned i=0;i<reach.siteCount;++i) {
    const auto& site=reach.sites[i];
    if(site.edge!=p.routeEdge||std::abs(int(site.xQ8)-p.xQ8)>512||
      std::abs(int(site.lateralQ8)-p.routeLateralQ8)>256)continue;
    return {instrument(site.action)?InteractionKind::Instrument:
      site.action==HiddenAction::Keepsake?InteractionKind::Relic:InteractionKind::Landmark,
      uint8_t(i),true,found(p,p.region,i),site.name};
  }
  if(p.routeEdge==0&&p.xQ8<=26*256)return {InteractionKind::Camp,uint8_t(p.region),true,p.hiddenCompleted,"Hidden Ways Camp"};
  return {};
}
Event hiddenInteract(Progress& p) {
  if(isLivingRegion(p.region))return livingInteract(p);
  const auto near=hiddenNearby(p);if(near.kind==InteractionKind::None)return {};
  if(near.kind==InteractionKind::Camp)return {EventKind::Rested,near.name,
    "Every route you found stays on the local map. You may return to camp or travel freely; the work roads and their small stories will wait.",0,false};
  const auto& site=*hiddenSite(p.region,near.index);
  if(instrument(site.action))return {EventKind::Revisited,site.name,site.text,0,false};
  Event event{near.completed?EventKind::Revisited:site.action==HiddenAction::Keepsake?EventKind::RelicFound:EventKind::Surveyed,
    site.name,site.text,0,false};
  if(site.action==HiddenAction::CrossingEnd) {
    if((p.hiddenSolvedMask&15u)!=15u)return {EventKind::BeaconLocked,site.name,"The road still needs both water and signal. Return to the wayhouse dial.",0,false};
    event.changed=!p.hiddenCompleted||!near.completed;mark(p,near.index);p.hiddenCompleted=true;
    event.kind=near.completed?EventKind::Revisited:EventKind::HiddenComplete;
    event.text=hiddenReach(p.region).solvedText;
  } else event.changed=mark(p,near.index);
  countEvent(p,event);return event;
}
MechanismView hiddenMechanism(const Progress& p) {
  if(isLivingRegion(p.region))return livingMechanism(p);
  const auto near=hiddenNearby(p);if(near.kind!=InteractionKind::Instrument)return {};
  const auto& site=*hiddenSite(p.region,near.index);MechanismView view;
  view.active=true;view.title=site.name;view.body=site.text;
  switch(site.action) {
    case HiddenAction::MeridianReceiver:
      view.choices[0]="CROSS";view.choices[1]="THROUGH";view.choices[2]="RETURN";
      view.enabledMask=actionFound(p,10,HiddenAction::Record,true)?7:0;
      view.status=p.hiddenSolvedMask&1u?"The work-road link is safely recorded.":view.enabledMask?"A bearing is recorded. Follow its groove.":"Read either upper or lower bearing first.";
      break;
    case HiddenAction::DeltaSluice:
      view.choices[0]="BASIN";view.choices[1]="CHANNEL";view.choices[2]="RELEASE";
      view.status=p.deltaGate==0?"Basin held: water covers the short road.":p.deltaGate==1?"Channel flowing: the causeway is dry.":"Spillway open: the short road is wet.";
      if(p.hiddenSolvedMask&2u)view.status="Road latched safe; water remains reversible.";
      break;
    case HiddenAction::DeltaWinch:
      view.choices[0]="CHECK ROAD";view.choices[1]="LATCH ROAD";view.choices[2]="READ MARKS";
      view.status=p.hiddenSolvedMask&2u?"Road latched. Both ways remain open.":p.deltaGate==1?"Dry channel. Read the gauge; latch safely.":"Road wet. The long embankment stays open.";
      break;
    case HiddenAction::RelayNear:
      view.choices[0]="MID";view.choices[1]="HOME";view.choices[2]="LOOP";view.status=relayStatus(p);break;
    case HiddenAction::RelayFar:
      view.choices[0]="SKY";view.choices[1]="HOME";view.choices[2]="LOOP";view.status=relayStatus(p);break;
    case HiddenAction::RelayTest:
      view.choices[0]="TEST LINE";view.choices[1]="RESET LINE";view.choices[2]="READ WINDOWS";view.status=relayStatus(p);break;
    case HiddenAction::CrossingDial:
      view.choices[0]="WATER";view.choices[1]="SIGNAL";view.choices[2]="BOTH";
      view.enabledMask=actionFound(p,13,HiddenAction::Record,true)?7:0;
      view.status=p.hiddenSolvedMask&8u?"Road open. Walk across to the other shore.":view.enabledMask?"Water and signal wait for the same road.":"Read the freight register on the upper road.";
      break;
    default:return {};
  }
  return view;
}
Event hiddenChoose(Progress& p,unsigned choice) {
  if(isLivingRegion(p.region))return livingChoose(p,choice);
  const auto near=hiddenNearby(p);const auto view=hiddenMechanism(p);
  if(!view.active||choice>2||!(view.enabledMask&bit(choice)))return {};
  const auto& site=*hiddenSite(p.region,near.index);const uint16_t before=hiddenUnlockedMask(p);
  Event event{EventKind::MechanismChanged,site.name,"Setting retained.",0,mark(p,near.index)};
  const auto configure=[&](uint8_t& state){if(state!=choice){state=uint8_t(choice);event.changed=true;}};
  const auto solve=[&](uint8_t mask){
    if(!(p.hiddenSolvedMask&mask)){p.hiddenSolvedMask|=mask;event.changed=true;}
    event.kind=EventKind::HiddenRestored;
    static constexpr const char* feedback[]={
      "Receiver connected. Water and signal reaches are open; choose either on the atlas.",
      "Road latched safe. The shortcut stays open; water settings remain reversible.",
      "Both windows answer. The service road is open; the crossing has its signal.",
      "Water and signal agree. Walk across the open road to the other shore."
    };
    event.text=feedback[p.region-10];
  };
  switch(site.action) {
    case HiddenAction::MeridianReceiver:
      configure(p.meridianBearing);
      if(choice==1)solve(1);else event.text="The groove misses. THROUGH follows the double line.";
      break;
    case HiddenAction::DeltaSluice:configure(p.deltaGate);event.text=hiddenMechanism(p).status;break;
    case HiddenAction::DeltaWinch:
      if(choice==1) {
        if(p.deltaGate==1&&actionFound(p,11,HiddenAction::Record,true))solve(2);
        else event.text=p.deltaGate==1?"Read the overflow gauge before latching the road.":"Road wet. Select CHANNEL at the sluice; the long bank path stays open.";
      } else event.text=choice==0?view.status:"Twin gauge marks show the safe level. The winch holds the dry road open.";
      break;
    case HiddenAction::RelayNear:configure(p.worksRelayA);event.text=relayStatus(p);break;
    case HiddenAction::RelayFar:configure(p.worksRelayB);event.text=relayStatus(p);break;
    case HiddenAction::RelayTest:
      if(choice==0) {
        if(actionFound(p,12,HiddenAction::RelayNear)&&actionFound(p,12,HiddenAction::RelayFar)&&p.worksRelayA==0&&p.worksRelayB==1)solve(4);
        else event.text=relayStatus(p);
      } else if(choice==1) {
        event.changed=event.changed||p.worksRelayA||p.worksRelayB;
        p.worksRelayA=p.worksRelayB=0;
        event.text="Relays reset safely. Records and the latched service road remain yours.";
      } else event.text=relayStatus(p);
      break;
    case HiddenAction::CrossingDial:
      configure(p.crossingSetting);
      if(choice==2&&(p.hiddenSolvedMask&6u)==6u)solve(8);
      else event.text="The crossing needs BOTH: a safe road and an answering signal.";
      break;
    default:return {};
  }
  event.newlyUnlocked=uint16_t(hiddenUnlockedMask(p)&~before);countEvent(p,event);return event;
}
unsigned hiddenObjectiveSite(const Progress& p) {
  if(isLivingRegion(p.region))return livingObjectiveSite(p);
  if(!isHiddenRegion(p.region))return 0;
  const auto& reach=hiddenReach(p.region);const unsigned local=p.region-10;
  if((p.hiddenSolvedMask&bit(local))&&(local!=3||p.hiddenCompleted)) {
    for(unsigned i=0;i<reach.siteCount;++i)if(!found(p,p.region,i))return i;
    return 0;
  }
  if(local==0)return !actionFound(p,10,HiddenAction::Record,true)?(p.routeEdge==2?1:0):actionSite(10,HiddenAction::MeridianReceiver);
  if(local==1) {
    if(p.deltaGate!=1)return actionSite(11,HiddenAction::DeltaSluice);
    if(!actionFound(p,11,HiddenAction::Record,true))return actionSite(11,HiddenAction::Record);
    return actionSite(11,HiddenAction::DeltaWinch);
  }
  if(local==2) {
    if(!actionFound(p,12,HiddenAction::RelayNear)||p.worksRelayA!=0)return actionSite(12,HiddenAction::RelayNear);
    if(!actionFound(p,12,HiddenAction::RelayFar)||p.worksRelayB!=1)return actionSite(12,HiddenAction::RelayFar);
    return actionSite(12,HiddenAction::RelayTest);
  }
  if(!actionFound(p,13,HiddenAction::Record,true))return actionSite(13,HiddenAction::Record);
  return actionSite(13,p.hiddenSolvedMask&8u?HiddenAction::CrossingEnd:HiddenAction::CrossingDial);
}
uint8_t hiddenVisualState(const Progress& p,unsigned region) {
  if(isLivingRegion(region))return livingVisualState(p);
  if(!isHiddenRegion(region))return 0;
  const unsigned local=region-10;const uint8_t solved=p.hiddenSolvedMask&bit(local)?16:0;
  if(local==0)return uint8_t(p.meridianBearing|solved);
  if(local==1)return uint8_t(p.deltaGate|solved);
  if(local==2)return uint8_t(p.worksRelayA|(p.worksRelayB<<2)|solved|
    (actionFound(p,12,HiddenAction::RelayNear)?32u:0u)|(actionFound(p,12,HiddenAction::RelayFar)?64u:0u));
  return uint8_t(p.crossingSetting|solved);
}
bool validateHiddenState(const Progress& p) {
  if(p.hiddenSolvedMask&~15u||p.meridianBearing>2||p.deltaGate>2||p.worksRelayA>2||p.worksRelayB>2||p.crossingSetting>2)return false;
  if(p.hiddenStarted&&!p.continuationCompleted)return false;
  if(p.hiddenCompleted&&(!p.hiddenStarted||p.hiddenSolvedMask!=15u))return false;
  if((p.hiddenSolvedMask&6u)&&!(p.hiddenSolvedMask&1u))return false;
  if((p.hiddenSolvedMask&8u)&&(p.hiddenSolvedMask&7u)!=7u)return false;
  if(!p.hiddenStarted&&(p.hiddenCompleted||p.hiddenSolvedMask||p.meridianBearing||p.deltaGate||p.worksRelayA||p.worksRelayB||p.crossingSetting))return false;
  if((p.beaconMask|p.relicMask)&kAllHiddenRegions)return false;
  unsigned hiddenRecords=0;
  for(unsigned local=0;local<4;++local) {
    const unsigned region=10+local;const auto& reach=hiddenReach(region);
    const unsigned discovered=p.hiddenFound[local],walked=p.hiddenRoutes[local];
    if(p.surveys[region]||discovered&~((1u<<reach.siteCount)-1u)||walked&~allRouteEdges(region))return false;
    if((discovered||walked||p.hiddenSolvedMask&bit(local))&&!(p.visitedMask&bit(region)))return false;
    if((p.visitedMask&bit(region))&&(!p.hiddenStarted||!(hiddenUnlockedMask(p)&bit(region))||!(walked&1u)))return false;
    for(unsigned i=0;i<reach.siteCount;++i)if(discovered&bit(i)) {
      if(!(walked&bit(reach.sites[i].edge)))return false;
      ++hiddenRecords;
    }
    if(!p.hiddenStarted&&(walked||discovered))return false;
  }
  if((p.meridianBearing||p.hiddenSolvedMask&1u)&&!actionFound(p,10,HiddenAction::MeridianReceiver))return false;
  if(actionFound(p,10,HiddenAction::MeridianReceiver)&&!actionFound(p,10,HiddenAction::Record,true))return false;
  if((p.hiddenSolvedMask&1u)&&!(p.visitedMask&bit(10)))return false;
  if(p.deltaGate&&!actionFound(p,11,HiddenAction::DeltaSluice))return false;
  if((p.hiddenSolvedMask&2u)&&(!actionFound(p,11,HiddenAction::DeltaWinch)||!actionFound(p,11,HiddenAction::Record,true)||!actionFound(p,11,HiddenAction::DeltaSluice)))return false;
  if(p.worksRelayA&&!actionFound(p,12,HiddenAction::RelayNear))return false;
  if(p.worksRelayB&&!actionFound(p,12,HiddenAction::RelayFar))return false;
  if((p.hiddenSolvedMask&4u)&&(!actionFound(p,12,HiddenAction::RelayNear)||!actionFound(p,12,HiddenAction::RelayFar)||!actionFound(p,12,HiddenAction::RelayTest)))return false;
  if((p.crossingSetting||p.hiddenSolvedMask&8u)&&!actionFound(p,13,HiddenAction::CrossingDial))return false;
  if(actionFound(p,13,HiddenAction::CrossingDial)&&!actionFound(p,13,HiddenAction::Record,true))return false;
  if(p.hiddenCompleted!=actionFound(p,13,HiddenAction::CrossingEnd))return false;
  if((p.hiddenRoutes[0]&bit(7))&&!(p.hiddenSolvedMask&1u))return false;
  if((p.hiddenRoutes[1]&bit(7))&&!actionFound(p,11,HiddenAction::DeltaSluice))return false;
  if((p.hiddenRoutes[2]&bit(7))&&!(p.hiddenSolvedMask&4u))return false;
  if((p.hiddenRoutes[3]&bit(5))&&!(p.hiddenSolvedMask&8u))return false;
  unsigned oldRecords=countBits(p.beaconMask)+countBits(p.relicMask)+unsigned(p.completed)+unsigned(p.continuationStarted)+unsigned(p.continuationCompleted)+std::min(unsigned(p.resonanceStep),2u);
  for(unsigned i=0;i<10;++i)oldRecords+=countBits(p.surveys[i]);
  if(p.interactions<oldRecords+hiddenRecords+unsigned(p.hiddenStarted))return false;
  if(isHiddenRegion(p.region)) {
    if(!p.hiddenStarted||!routePositionValid(p.region,{p.xQ8,p.routeLateralQ8,p.routeEdge},hiddenOpenEdges(p,p.region))||!(p.hiddenRoutes[p.region-10]&bit(p.routeEdge)))return false;
    const auto point=routeSample(p.region,p.routeEdge,p.xQ8,p.routeLateralQ8);
    if(point.yQ8-64*256!=p.laneQ8)return false;
  } else if(!isLivingRegion(p.region)&&(p.routeEdge||p.routeLateralQ8))return false;
  return true;
}
} // namespace wander
