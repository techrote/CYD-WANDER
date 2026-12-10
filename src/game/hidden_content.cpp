#include "wander/living.h"
#include <cstring>

namespace wander {
namespace {
constexpr int16_t q8(int cells) { return int16_t(cells * 256); }
constexpr HiddenSiteDef meridian[] = {
  {"The Upper Bearing", "The upper road follows a double groove THROUGH the split stone. A single groove returns to camp. The receiver's marks use the same shapes.", 1, q8(48), 0, HiddenAction::Record, false},
  {"The Lower Bearing", "Here the double groove passes THROUGH the broken scale. CROSS ends against its face; RETURN leads home. Either sighting explains the receiver.", 2, q8(48), 0, HiddenAction::Record, false},
  {"Junction Receiver", "The double groove continues THROUGH the split stone. Either bearing records it. CROSS ends at stone; RETURN leads to camp.", 5, q8(90), 0, HiddenAction::MeridianReceiver, false},
  {"The Service Ledger", "No kingdoms are marked: only water, shelter and the way home after work. A pencilled detour saved a long climb. Maps can remember kindness.", 6, q8(66), 0, HiddenAction::Record, true},
  {"The Surveyor's Lunch", "A dented tin holds a stone shaped like a pear. Beside it: back when the crossing is safe. The great map forgot the hand that drew its smallest lines.", 6, q8(73), 0, HiddenAction::Keepsake, true}
};
constexpr HiddenSiteDef delta[] = {
  {"Head Sluice", "CHANNEL leads away from the work road. BASIN holds the flood above it; RELEASE spills over it. Watch the blue channel.", 0, q8(30), 0, HiddenAction::DeltaSluice, false},
  {"Overflow Gauge", "The twin bank marks show the safe water line. When the channel carries the flow away, the old road dries. The long embankment remains open.", 4, q8(64), 0, HiddenAction::Record, false},
  {"Crossing Winch", "CHECK the road, then LATCH its safe route. CHANNEL drains the causeway. The longer bank path stays open in every setting.", 5, q8(90), 0, HiddenAction::DeltaWinch, false},
  {"The Waiting Shelter", "The ferry shelter has seats facing both banks. In its wall, two sets of initials share a rain mark. Nobody was asked to wait out a storm alone.", 6, q8(66), 0, HiddenAction::Record, true},
  {"A Small Ferry Bell", "The bell was rung for one passenger as carefully as for twenty. Its worn handle still carries a thumbprint. Someone always waited on the far bank.", 6, q8(73), 0, HiddenAction::Keepsake, true}
};
constexpr HiddenSiteDef works[] = {
  {"Yard Relay", "MID receives the first line across the yard. HOME returns to camp; LOOP reaches the furnace wall. Inspect both relays.", 1, q8(48), 0, HiddenAction::RelayNear, false},
  {"Exit Relay", "The double groove goes HOME beyond the roofless shed. SKY ends in an empty socket; LOOP sends the line back.", 4, q8(82), 0, HiddenAction::RelayFar, false},
  {"Return Board", "TEST the whole line. The first window shows the yard relay; the second shows the exit relay. RESET is always safe.", 5, q8(98), 0, HiddenAction::RelayTest, false},
  {"The Shift Diagram", "The old work diagram reads: source to MID, then HOME. Two stations pass an answer through the yard. Each relay can be inspected and changed again.", 2, q8(47), 0, HiddenAction::Record, false},
  {"The Unhurried Shift", "A clock face has been replaced with a painted chair. Its note says: wait until your relief arrives, then sit together a moment before setting out.", 6, q8(66), 0, HiddenAction::Record, true},
  {"A Relief Shift Token", "Two names share one brass token. Its edge is polished where it passed from hand to hand. Rest began with someone willing to take a turn.", 6, q8(73), 0, HiddenAction::Keepsake, true}
};
constexpr HiddenSiteDef crossing[] = {
  {"Freight Register", "Flour, lamp glass, letters, seedlings. These hidden roads carried the ordinary things that made the lantern routes possible. Their keepers left no grand names.", 1, q8(48), 0, HiddenAction::Record, false},
  {"The Wayhouse Dial", "WATER says the road is safe. SIGNAL says someone can answer from its far end. The crossing needs BOTH assurances.", 4, q8(82), 0, HiddenAction::CrossingDial, false},
  {"The Common Road", "The open crossing holds the old lights and the small service paths in one view. Step onward. A map is a welcome left for somebody you may never meet.", 5, q8(102), 0, HiddenAction::CrossingEnd, false},
  {"A Place at the Window", "There is no keeper's name over the wayhouse door. A cup stands beside a spare chair. On the sill: stay until the road looks kind again.", 6, q8(66), 0, HiddenAction::Record, true},
  {"An Unclaimed Key", "The keeper removed the lock, then left its key in the window. On the tag: if the road brings you here, you are already welcome.", 6, q8(73), 0, HiddenAction::Keepsake, true}
};
constexpr bool bounded(const char* text, unsigned limit) {
  if (!text || !*text) return false;
  for (unsigned i = 0; i <= limit; ++i) if (!text[i]) return true;
  return false;
}
template<size_t N> constexpr bool boundedSites(const HiddenSiteDef (&sites)[N]) {
  if (N > kMaxHiddenSites) return false;
  for (const auto& site : sites)
    if (!bounded(site.name, 24) || !bounded(site.text, 180) ||
        (site.action!=HiddenAction::Record&&site.action!=HiddenAction::Keepsake&&
         site.action!=HiddenAction::CrossingEnd&&!bounded(site.text, 125))) return false;
  return true;
}
static_assert(boundedSites(meridian) && boundedSites(delta) && boundedSites(works) && boundedSites(crossing),
              "Hidden Ways site prose must fit the native display");
}

const HiddenReachDef kHiddenReaches[kHiddenRegionCount] = {
  {meridian, uint8_t(sizeof(meridian)/sizeof(*meridian)), "Read a bearing; connect the receiver",
    "The junction connects two old work roads. Water and signal belong on the same map. Visit either first; each will wait for the other."},
  {delta, uint8_t(sizeof(delta)/sizeof(*delta)), "Route water; latch the dry crossing",
    "The causeway is safe. The longer bank path and the short work road are both yours. A small repair has given the landscape back its choice."},
  {works, uint8_t(sizeof(works)/sizeof(*works)), "Connect both relays; test the line",
    "The two relay windows answer together. The line carries no command, only a promise: the road is open, and somebody knows you are coming."},
  {crossing, uint8_t(sizeof(crossing)/sizeof(*crossing)), "Open the wayhouse road; cross over",
    "The hidden ways join the familiar lights. You have added the lives between the landmarks to the atlas. Every route remains open for the next journey."}
};

const HiddenReachDef& hiddenReach(unsigned region) {
  return region>=kLivingFirstRegion&&region<kLivingFirstRegion+kLivingRegionCount ? kLivingReaches[region-kLivingFirstRegion] : kHiddenReaches[isHiddenRegion(region) ? region - kHiddenFirstRegion : 0];
}
const HiddenSiteDef* hiddenSite(unsigned region,unsigned site) {
  if (!isRoutedRegion(region)) return nullptr;
  const auto& reach=hiddenReach(region);
  return site<reach.siteCount ? &reach.sites[site] : nullptr;
}
RoutePoint hiddenSitePoint(unsigned region,unsigned site) {
  const auto* definition=hiddenSite(region,site);
  return definition ? routeSample(region,definition->edge,definition->xQ8,definition->lateralQ8) : RoutePoint{};
}
bool validateHiddenContent() {
  if (!validateRouteGraphs()) return false;
  for (unsigned region=kHiddenFirstRegion;region<kHiddenFirstRegion+kHiddenRegionCount;++region) {
    const auto& reach=hiddenReach(region);
    const auto* graph=routeGraph(region);
    if (!graph || !reach.sites || reach.siteCount==0 || reach.siteCount>kMaxHiddenSites ||
        !bounded(reach.goal, 70) || !bounded(reach.solvedText,180)) return false;
    unsigned keepsakes=0;
    for(unsigned i=0;i<reach.siteCount;++i) {
      const auto& site=reach.sites[i];
      if(!bounded(site.name,24)||!bounded(site.text,180)||site.edge>=graph->edgeCount||
         !routePositionValid(region,{site.xQ8,site.lateralQ8,site.edge},allRouteEdges(region)))return false;
      if(site.action==HiddenAction::Keepsake) {
        if(!site.optional)return false;
        ++keepsakes;
      }
      for(unsigned previous=0;previous<i;++previous)
        if(std::strcmp(site.name,reach.sites[previous].name)==0)return false;
    }
    if(keepsakes!=1)return false;
  }
  return true;
}
} // namespace wander
