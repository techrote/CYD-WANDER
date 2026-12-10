#include "wander/living.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace wander {
namespace {
constexpr uint16_t bit(unsigned n){return uint16_t(1u<<n);}
constexpr int16_t q8(int n){return int16_t(n*256);}
constexpr HiddenSiteDef crown[] = {
  {"Raincatcher Headgate", "HOLD drains the spillway. MILL feeds the wheel below; GARDENS feeds the terraces. The downstream valve shares this water.",0,q8(30),0,HiddenAction::RainIntake,false},
  {"The Pressure Scale", "A carved wheel joins MILL to RETURN. A leaf joins GARDENS to TERRACES. Both lines leave this reservoir; follow their channels into the valley.",1,q8(49),0,HiddenAction::Record,false},
  {"Rainward Lookout", "The high return road joins the lift and garden paths. Walk it when both repairs hold. The valley should keep working after its keeper leaves.",5,q8(106),0,HiddenAction::RainwardEnd,false},
  {"A Cup for the Rain", "A glazed cup waits below a broken gutter. Its owner marked every season inside, then stopped counting and planted a willow beside the channel.",6,q8(73),0,HiddenAction::Keepsake,true},
  {"The Exposed Spillway", "In the dry bed, small footprints cross the old silt. HOLD reveals this path; sending water onward covers it again. The high bank is always safe.",2,q8(49),0,HiddenAction::Record,true},
  {"The Returning Water", "The maintenance stair rises when the mill has power. Once repaired, its counterweight holds it safely through every later change of water.",7,q8(93),0,HiddenAction::Record,true}
};
constexpr HiddenSiteDef willow[] = {
  {"Willow Distribution", "BASIN rests the water. RETURN carries MILL flow to the wheel. TERRACES carries GARDENS flow to the planted banks.",0,q8(30),0,HiddenAction::RainBypass,false},
  {"The Wheel Bearings", "The wheel can lift the old crossing, but its catch is worn. Route MILL through RETURN, then pin the counterweight at the far service platform.",1,q8(49),0,HiddenAction::Record,false},
  {"The Thirsty Bank", "Roots hold this bank together. Route GARDENS through TERRACES before packing the retaining wall. The lower walk remains open while you work.",2,q8(52),0,HiddenAction::Record,false},
  {"Counterweight Catch", "With MILL flowing through RETURN, pin the counterweight. The repaired crossing stays safe when water is diverted elsewhere.",5,q8(96),0,HiddenAction::MillRepair,false},
  {"Garden Retaining Wall", "With GARDENS flowing through TERRACES, seat the root-wall stones. The restored steps keep their strength after diversion.",8,q8(97),0,HiddenAction::GardenRepair,false},
  {"The Willow Spindle", "A child's spinning toy uses the same axle as the mill. The makers left room for play in every useful thing. It turns gently in your palm.",6,q8(73),0,HiddenAction::Keepsake,true},
  {"The Shared Table", "A table stands between the planted rows. One place faces the reservoir; another faces the wheel. Nobody had to choose between water and bread.",8,q8(106),0,HiddenAction::Record,true},
  {"The Dry Service Cut", "This path links the high wheel bank to the garden walk. Even when either crossing is closed, the workers can reach both repairs without a leap.",9,q8(64),0,HiddenAction::Record,true}
};
bool found(const Progress& p,unsigned region,unsigned site){return (p.livingFound[region-14]&bit(site))!=0;}
bool mark(Progress& p,unsigned site){auto& mask=p.livingFound[p.region-14];const bool changed=!(mask&bit(site));mask|=bit(site);return changed;}
bool instrument(HiddenAction a){return a==HiddenAction::RainIntake||a==HiddenAction::RainBypass||a==HiddenAction::MillRepair||a==HiddenAction::GardenRepair;}
void count(Progress& p,const Event& event){if(event.changed&&p.interactions!=std::numeric_limits<uint32_t>::max())++p.interactions;}
unsigned bits(unsigned value){unsigned n=0;for(;value;value&=value-1)++n;return n;}
bool bounded(const char* text,unsigned limit){return text&&*text&&std::strlen(text)<=limit;}
}
const HiddenReachDef kLivingReaches[kLivingRegionCount]={
  {crown,uint8_t(sizeof crown/sizeof *crown),"Follow the channels; return with both repairs",
   "Water returns to useful work. The wheel can rest without closing the road, and roots hold the garden through a dry season. The common valley no longer waits for a keeper."},
  {willow,uint8_t(sizeof willow/sizeof *willow),"Restore wheel and garden in either order",
   "The lift and garden both hold. Return to the Raincatcher Crown and walk the high road. Its open view belongs to everyone who helped the valley live."}
};
uint16_t explorationFound(const Progress& p,unsigned r){return isLivingRegion(r)?p.livingFound[r-14]:isHiddenRegion(r)?p.hiddenFound[r-10]:0;}
uint16_t explorationRoutes(const Progress& p,unsigned r){return isLivingRegion(r)?p.livingRoutes[r-14]:isHiddenRegion(r)?p.hiddenRoutes[r-10]:0;}
bool millPowered(const Progress& p){return p.rainIntake==1&&p.rainBypass==1;}
bool gardensWatered(const Progress& p){return p.rainIntake==2&&p.rainBypass==2;}
uint16_t livingOpenEdges(const Progress& p,unsigned r){
  const auto* graph=routeGraph(r);if(!isLivingRegion(r)||!graph)return 0;
  uint16_t mask=0;
  for(unsigned i=0;i<graph->edgeCount;++i){
    bool open=false;
    switch(graph->edges[i].gate){
      case RouteGate::Open:open=true;break;
      case RouteGate::DrySpillway:open=p.rainIntake==0;break;
      case RouteGate::MillLift:open=millPowered(p)||(p.rainRepairs&1u);break;
      case RouteGate::GardenSteps:open=gardensWatered(p)||(p.rainRepairs&2u);break;
      case RouteGate::RainwardReturn:open=p.rainRepairs==3;break;
      default:break;
    }
    if(open)mask|=bit(i);
  }
  return mask;
}
Interaction livingNearby(const Progress& p){
  if(!p.livingStarted||!isLivingRegion(p.region))return {};
  const auto& reach=kLivingReaches[p.region-14];
  for(unsigned i=0;i<reach.siteCount;++i){const auto& s=reach.sites[i];
    if(s.edge==p.routeEdge&&std::abs(int(s.xQ8)-p.xQ8)<=512&&std::abs(int(s.lateralQ8)-p.routeLateralQ8)<=256)
      return {instrument(s.action)?InteractionKind::Instrument:s.action==HiddenAction::Keepsake?InteractionKind::Relic:InteractionKind::Landmark,uint8_t(i),true,found(p,p.region,i),s.name};
  }
  if(p.routeEdge==0&&p.xQ8<=26*256)return {InteractionKind::Camp,p.region,true,p.livingCompleted,"Rainward Camp"};
  return {};
}
Event livingInteract(Progress& p){
  const auto near=livingNearby(p);if(near.kind==InteractionKind::None)return {};
  if(near.kind==InteractionKind::Camp)return {EventKind::Rested,near.name,"The reservoir and valley share one water network. Inspect either reach first. The high banks and service cut stay open through every setting.",0,false};
  const auto& site=kLivingReaches[p.region-14].sites[near.index];
  if(instrument(site.action))return {EventKind::Revisited,site.name,site.text,0,false};
  Event event{near.completed?EventKind::Revisited:site.action==HiddenAction::Keepsake?EventKind::RelicFound:EventKind::Surveyed,site.name,site.text,0,false};
  if(site.action==HiddenAction::RainwardEnd){
    if(p.rainRepairs!=3)return {EventKind::BeaconLocked,site.name,"The return road needs the lift and garden repairs. Either can be restored first.",0,false};
    event.changed=!p.livingCompleted||!near.completed;mark(p,near.index);p.livingCompleted=true;
    event.kind=near.completed?EventKind::Revisited:EventKind::LivingComplete;event.text=kLivingReaches[0].solvedText;
  }else event.changed=mark(p,near.index);
  count(p,event);return event;
}
MechanismView livingMechanism(const Progress& p){
  const auto near=livingNearby(p);if(near.kind!=InteractionKind::Instrument)return {};
  const auto& s=kLivingReaches[p.region-14].sites[near.index];MechanismView v;
  v.active=true;v.title=s.name;v.body=s.text;
  if(s.action==HiddenAction::RainIntake){
    v.choices[0]="HOLD";v.choices[1]="MILL";v.choices[2]="GARDENS";
    v.status=p.rainIntake==0?"Spillway dry. Valley supply resting.":p.rainIntake==1?"Mill supply flowing down to the valley.":"Garden supply flowing down to the valley.";
  }else if(s.action==HiddenAction::RainBypass){
    v.choices[0]="BASIN";v.choices[1]="RETURN";v.choices[2]="TERRACES";
    v.status=millPowered(p)?"Wheel supplied. Lift crossing raised.":gardensWatered(p)?"Terraces watered. Garden steps exposed.":p.rainIntake==0?"No supply. Change the headgate above.":"Water rests in the basin. Match its channel.";
  }else{
    const bool mill=s.action==HiddenAction::MillRepair;const unsigned repair=mill?1u:2u;
    v.choices[0]=mill?"PIN THE CATCH":"SEAT THE STONES";v.choices[1]="INSPECT";v.choices[2]="READ WATER";
    v.status=p.rainRepairs&repair?"Repair holds through every water setting.":mill?(millPowered(p)?"Wheel powered. Inspect its bearings first.":"Needs MILL above and RETURN below."):(gardensWatered(p)?"Roots watered. Inspect the thirsty bank first.":"Needs GARDENS above and TERRACES below.");
  }
  return v;
}
Event livingChoose(Progress& p,unsigned choice){
  const auto near=livingNearby(p);const auto view=livingMechanism(p);
  if(!view.active||choice>2)return {};
  const auto action=kLivingReaches[p.region-14].sites[near.index].action;
  Event event{EventKind::MechanismChanged,near.name,"Water setting retained.",0,false};
  if(action==HiddenAction::RainIntake||action==HiddenAction::RainBypass){
    auto& state=action==HiddenAction::RainIntake?p.rainIntake:p.rainBypass;
    event.changed=state!=choice;state=uint8_t(choice);event.changed=mark(p,near.index)||event.changed;
    event.text=livingMechanism(p).status;
  }else{
    const bool mill=action==HiddenAction::MillRepair;const unsigned repair=mill?1u:2u;
    const bool observed=mill?(found(p,14,1)&&found(p,15,1)):found(p,15,2);
    const bool supplied=mill?millPowered(p):gardensWatered(p);
    if(choice!=0){event.text=choice==1?(mill?"Inspect the pressure scale and wheel bearings.":"Inspect the thirsty bank beside the lower walk."):view.status;}
    else if(p.rainRepairs&repair)event.text="Repair already holds. Water stays reversible.";
    else if(!observed)event.text=mill?"Read the pressure scale and wheel bearings first.":"Inspect the thirsty bank on the lower walk first.";
    else if(!supplied)event.text=mill?"Route MILL above through RETURN below.":"Route GARDENS above through TERRACES below.";
    else{p.rainRepairs|=uint8_t(repair);mark(p,near.index);event.changed=true;event.kind=EventKind::LivingRestored;
      event.text=mill?"Catch pinned. Lift and maintenance stair stay open.":"Wall seated. Garden steps stay open in dry weather.";}
  }
  count(p,event);return event;
}
unsigned livingObjectiveRegion(const Progress& p){
  if(p.livingCompleted)return p.region;
  if(p.rainRepairs==3||!found(p,14,1))return 14;
  // A live source tells the player which repair can be supplied next. Once
  // that job holds, guide the return to its physical upstream diversion.
  if(p.rainIntake==1&&!(p.rainRepairs&1u))return 15;
  if(p.rainIntake==2&&!(p.rainRepairs&2u))return 15;
  return 14;
}
unsigned livingObjectiveSite(const Progress& p){
  if(!isLivingRegion(p.region))return 0;
  if(p.livingCompleted){
    const auto& reach=kLivingReaches[p.region-14];
    for(unsigned i=0;i<reach.siteCount;++i){
      if(!found(p,p.region,i)&&(livingOpenEdges(p,p.region)&bit(reach.sites[i].edge)))return i;
    }
    return 0;
  }
  if(p.region==14){if(p.rainRepairs==3)return 2;if(!found(p,14,1))return 1;return 0;}
  if(p.rainIntake==2&&!(p.rainRepairs&2u)){
    if(!found(p,15,2))return 2;
    return gardensWatered(p)?4:0;
  }
  if(p.rainIntake==1&&!(p.rainRepairs&1u)){
    if(!found(p,15,1))return 1;
    return millPowered(p)?3:0;
  }
  return 0;
}
uint8_t livingVisualState(const Progress& p){return uint8_t(p.rainIntake|(p.rainBypass<<2)|(p.rainRepairs<<4));}
bool validateLivingState(const Progress& p){
  if(p.rainIntake>2||p.rainBypass>2||p.rainRepairs>3)return false;
  if(p.livingStarted&&!p.hiddenCompleted)return false;
  if(p.livingCompleted&&(!p.livingStarted||p.rainRepairs!=3))return false;
  if(!p.livingStarted&&(p.livingCompleted||p.rainIntake||p.rainBypass||p.rainRepairs||(p.visitedMask&kAllLivingRegions)))return false;
  if((p.beaconMask|p.relicMask)&kAllLivingRegions)return false;
  unsigned records=0;
  for(unsigned local=0;local<2;++local){const unsigned r=14+local;const auto& reach=kLivingReaches[local];const unsigned seen=p.livingFound[local],walked=p.livingRoutes[local];
    if(p.surveys[r]||(seen&~((1u<<reach.siteCount)-1u))||(walked&~allRouteEdges(r)))return false;
    if((seen||walked)&&(!(p.visitedMask&bit(r))||!p.livingStarted))return false;
    if((p.visitedMask&bit(r))&&!(walked&1u))return false;
    for(unsigned i=0;i<reach.siteCount;++i)if(seen&bit(i)){if(!(walked&bit(reach.sites[i].edge)))return false;++records;}
  }
  if(p.rainIntake&&!found(p,14,0))return false;
  if(p.rainBypass&&!found(p,15,0))return false;
  if(bool(p.rainRepairs&1u)!=found(p,15,3)||bool(p.rainRepairs&2u)!=found(p,15,4))return false;
  if((p.rainRepairs&1u)&&(!found(p,14,1)||!found(p,15,1)||!found(p,14,0)||!found(p,15,0)))return false;
  if((p.rainRepairs&2u)&&(!found(p,15,2)||!found(p,14,0)||!found(p,15,0)))return false;
  if(p.livingCompleted!=found(p,14,2))return false;
  if((p.livingRoutes[0]&bit(5))&&p.rainRepairs!=3)return false;
  // Historical reversible crossings prove the associated controls were used;
  // their present water setting need not still match the old visit.
  if(((p.livingRoutes[0]&bit(7))||(p.livingRoutes[1]&(bit(3)|bit(7))))&&(!found(p,14,0)||!found(p,15,0)))return false;
  unsigned prior=bits(p.beaconMask)+bits(p.relicMask)+unsigned(p.completed)+unsigned(p.continuationStarted)+unsigned(p.continuationCompleted)+std::min(unsigned(p.resonanceStep),2u)+unsigned(p.hiddenStarted);
  for(unsigned i=0;i<10;++i)prior+=bits(p.surveys[i]);
  for(auto v:p.hiddenFound)prior+=bits(v);
  if(p.interactions<prior+records+unsigned(p.livingStarted))return false;
  if(isLivingRegion(p.region)){
    if(!p.livingStarted||!routePositionValid(p.region,{p.xQ8,p.routeLateralQ8,p.routeEdge},livingOpenEdges(p,p.region))||!(p.livingRoutes[p.region-14]&bit(p.routeEdge)))return false;
    if(routeSample(p.region,p.routeEdge,p.xQ8,p.routeLateralQ8).yQ8-64*256!=p.laneQ8)return false;
  }
  return true;
}
bool validateLivingContent(){
  if(!validateRouteGraphs())return false;
  for(unsigned r=14;r<16;++r){const auto& reach=kLivingReaches[r-14];unsigned keepsakes=0;
    if(!reach.siteCount||reach.siteCount>kMaxHiddenSites||!bounded(reach.goal,70)||!bounded(reach.solvedText,180))return false;
    for(unsigned i=0;i<reach.siteCount;++i){const auto& s=reach.sites[i];
      if(!bounded(s.name,24)||!bounded(s.text,instrument(s.action)?125u:180u)||!routePositionValid(r,{s.xQ8,s.lateralQ8,s.edge},allRouteEdges(r)))return false;
      if(s.action==HiddenAction::Keepsake){if(!s.optional)return false;++keepsakes;}
      for(unsigned j=0;j<i;++j)if(std::strcmp(s.name,reach.sites[j].name)==0)return false;
    }if(keepsakes!=1)return false;
  }return true;
}
} // namespace wander
