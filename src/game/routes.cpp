#include "wander/routes.h"
#include <algorithm>
#include <cstdlib>

namespace wander {
namespace {
constexpr int q8(int n) { return n*256; }
constexpr RouteNode meridianNodes[] = {
  {q8(24),q8(64),"Meridian Camp"},{q8(36),q8(64),"Forked Scale"},
  {q8(58),q8(48),"Upper Survey"},{q8(58),q8(77),"Service Bend"},
  {q8(80),q8(64),"Receiver Join"},{q8(104),q8(64),"East Boundary"},
  {q8(74),q8(34),"Omitted Path"}
};
constexpr RouteNode deltaNodes[] = {
  {q8(24),q8(64),"Delta Camp"},{q8(36),q8(64),"Headwater Fork"},
  {q8(58),q8(52),"Upper Embankment"},{q8(58),q8(78),"Basin Walk"},
  {q8(80),q8(64),"Winch Join"},{q8(104),q8(64),"Dry Crossing"},
  {q8(74),q8(36),"Keeper's Shelf"}
};
constexpr RouteNode worksNodes[] = {
  {q8(24),q8(64),"Signal Camp"},{q8(36),q8(64),"Cable Fork"},
  {q8(54),q8(46),"Relay Shoulder"},{q8(72),q8(80),"Service Yard"},
  {q8(88),q8(64),"Return Join"},{q8(104),q8(64),"Return Board"},
  {q8(74),q8(28),"Listening Shelf"}
};
constexpr RouteNode crossingNodes[] = {
  {q8(24),q8(64),"Wayhouse Camp"},{q8(36),q8(64),"Old Road Fork"},
  {q8(54),q8(53),"Register Terrace"},{q8(72),q8(74),"Workers' Walk"},
  {q8(88),q8(64),"Crossing Gate"},{q8(104),q8(64),"The Other Shore"},
  {q8(74),q8(40),"Names on Stone"}
};
constexpr RouteEdge meridianEdges[] = {
  {0,1,0,RouteGate::Open,"Camp approach"},{1,2,-1,RouteGate::Open,"Upper survey way"},
  {1,3,1,RouteGate::Open,"Lower service way"},{2,4,-1,RouteGate::Open,"Receiver ridge"},
  {3,4,1,RouteGate::Open,"Return service way"},{4,5,0,RouteGate::Open,"Receiver approach"},
  {2,6,-1,RouteGate::Open,"Ledger spur"},{1,4,0,RouteGate::MeridianLink,"Survey shortcut"}
};
constexpr RouteEdge deltaEdges[] = {
  {0,1,0,RouteGate::Open,"Sluice approach"},{1,2,-2,RouteGate::Open,"High embankment"},
  {1,3,2,RouteGate::Open,"Basin inspection"},{2,4,-1,RouteGate::Open,"Dry service rim"},
  {3,4,1,RouteGate::Open,"Overflow return"},{4,5,0,RouteGate::Open,"Winch approach"},
  {2,6,-1,RouteGate::Open,"Keeper's shelf"},{1,4,0,RouteGate::DeltaCauseway,"Drained causeway"}
};
constexpr RouteEdge worksEdges[] = {
  {0,1,0,RouteGate::Open,"Works approach"},{1,2,-1,RouteGate::Open,"Near relay way"},
  {1,3,1,RouteGate::Open,"Cable inspection"},{2,4,-1,RouteGate::Open,"Upper relay return"},
  {3,4,1,RouteGate::Open,"Far relay way"},{4,5,0,RouteGate::Open,"Return board walk"},
  {2,6,-1,RouteGate::Open,"Listening spur"},{1,4,0,RouteGate::WorksService,"Reopened service road"},
  {2,3,0,RouteGate::Open,"Cross-yard service path"}
};
constexpr RouteEdge crossingEdges[] = {
  {0,1,0,RouteGate::Open,"Wayhouse approach"},{1,2,-1,RouteGate::Open,"Freight register way"},
  {1,3,1,RouteGate::Open,"Workers' approach"},{2,4,-1,RouteGate::Open,"Terrace return"},
  {3,4,1,RouteGate::Open,"Wayhouse dial walk"},{4,5,0,RouteGate::LastCrossing,"The last crossing"},
  {2,6,-1,RouteGate::Open,"Name-stone spur"},{1,4,0,RouteGate::Open,"Old public road"},
  {2,3,0,RouteGate::Open,"Wayhouse connecting walk"}
};
constexpr RouteNode crownNodes[] = {
  {q8(24),q8(64),"Rainward Camp"},{q8(38),q8(64),"Headgate Fork"},
  {q8(54),q8(44),"Pressure Crest"},{q8(78),q8(80),"Spillway Bed"},
  {q8(90),q8(64),"Return Gate"},{q8(110),q8(64),"Rainward Lookout"},
  {q8(78),q8(24),"Rain Cup Shelf"},{q8(108),q8(24),"Maintenance Stair"}
};
constexpr RouteNode willowNodes[] = {
  {q8(24),q8(64),"Willow Camp"},{q8(38),q8(64),"Distribution Fork"},
  {q8(54),q8(44),"Wheel Bank"},{q8(78),q8(80),"Garden Bank"},
  {q8(90),q8(64),"Mill Platform"},{q8(108),q8(64),"Counterweight Catch"},
  {q8(78),q8(24),"Willow Seat"},{q8(110),q8(91),"Garden Table"}
};
constexpr RouteEdge crownEdges[] = {
  {0,1,0,RouteGate::Open,"Headgate approach"},{1,2,-1,RouteGate::Open,"High pressure crest"},
  {1,3,1,RouteGate::DrySpillway,"Exposed spillway"},{2,4,-1,RouteGate::Open,"Crest return"},
  {3,4,1,RouteGate::Open,"Reed-bank return"},{4,5,0,RouteGate::RainwardReturn,"Rainward high road"},
  {2,6,-1,RouteGate::Open,"Rain cup shelf"},{6,7,0,RouteGate::MillLift,"Maintenance stair"},
  {1,4,0,RouteGate::Open,"All-weather bank"},{2,3,0,RouteGate::Open,"Crest service cut"}
};
constexpr RouteEdge willowEdges[] = {
  {0,1,0,RouteGate::Open,"Distribution approach"},{1,2,-1,RouteGate::Open,"High wheel bank"},
  {1,3,1,RouteGate::Open,"Lower garden walk"},{2,4,-1,RouteGate::MillLift,"Counterweight crossing"},
  {3,4,1,RouteGate::Open,"Dry service return"},{4,5,0,RouteGate::Open,"Mill repair platform"},
  {2,6,-1,RouteGate::Open,"Willow seat spur"},{1,4,0,RouteGate::GardenSteps,"Restored garden steps"},
  {3,7,1,RouteGate::Open,"Root-wall garden"},{2,3,0,RouteGate::Open,"Dry service cut"}
};
constexpr RouteGraph graphs[] = {
  {meridianNodes,meridianEdges,7,8,0},{deltaNodes,deltaEdges,7,8,0},
  {worksNodes,worksEdges,7,9,0},{crossingNodes,crossingEdges,7,9,0},
  {crownNodes,crownEdges,8,10,0},{willowNodes,willowEdges,8,10,0}
};
int centerY(const RouteGraph& graph,unsigned edge,int x) {
  const auto& e=graph.edges[edge];const auto& a=graph.nodes[e.from];const auto& b=graph.nodes[e.to];
  const int64_t t=int64_t(std::clamp(x,int(a.xQ8),int(b.xQ8))-a.xQ8)*65536/(b.xQ8-a.xQ8);
  const int64_t t2=t*t/65536, inverse=65536-t;
  const int64_t smooth=t2*(196608-2*t)/65536;
  const int64_t bump=16*t2*(inverse*inverse/65536)/65536;
  return a.yQ8+int((int64_t(b.yQ8-a.yQ8)*smooth+int64_t(e.bendCells*256)*bump)/65536);
}
uint16_t tangent(int dx,int dy) {
  if(!dy||dx<=0)return 0;
  const bool negative=dy<0;const int ay=std::abs(dy);
  const bool steep=ay>dx;
  const int scale=steep?dx*32768/ay:ay*32768/dx;
  int angle=(8192*scale+int(int64_t(2847)*scale*(32768-scale)/32768))/32768;
  if(steep)angle=16384-angle;
  return uint16_t(negative?-angle:angle);
}
unsigned candidates(const RouteGraph& graph,unsigned node,int direction,uint8_t* edges) {
  unsigned count=0;
  for(unsigned i=0;i<graph.edgeCount;++i) {
    const auto& e=graph.edges[i];
    if((direction>0?e.from:e.to)==node)edges[count++]=uint8_t(i);
  }
  // Sort by the physical side shortly after leaving this junction. Left/right
  // input therefore chooses visible space, independent of edge numbering.
  for(unsigned i=1;i<count;++i)for(unsigned j=i;j>0;--j) {
    const auto& nodeDef=graph.nodes[node];const int x=nodeDef.xQ8+direction*q8(4);
    if(centerY(graph,edges[j-1],x)<=centerY(graph,edges[j],x))break;
    std::swap(edges[j-1],edges[j]);
  }
  return count;
}
}
bool isHiddenRegion(unsigned region){return region>=kHiddenFirstRegion&&region<kHiddenFirstRegion+kHiddenRegionCount;}
bool isLivingRegion(unsigned region){return region>=kLivingFirstRegion&&region<kLivingFirstRegion+kLivingRegionCount;}
bool isRoutedRegion(unsigned region){return isHiddenRegion(region)||isLivingRegion(region);}
const RouteGraph* routeGraph(unsigned region){return isRoutedRegion(region)?&graphs[region-kHiddenFirstRegion]:nullptr;}
RoutePoint routeSample(unsigned region,unsigned edge,int x,int lateral) {
  const auto* g=routeGraph(region);if(!g||edge>=g->edgeCount)return {};
  const auto& e=g->edges[edge];const int a=g->nodes[e.from].xQ8,b=g->nodes[e.to].xQ8;
  x=std::clamp(x,a,b);
  const int64_t t=int64_t(x-a)*65536/(b-a),factor=t*(65536-t)/65536;
  const int dy=int((int64_t(g->nodes[e.to].yQ8-g->nodes[e.from].yQ8)*6*factor+
    int64_t(e.bendCells*256)*32*factor*(65536-2*t)/65536)/65536);
  return {x,centerY(*g,edge,x)+std::clamp(lateral,-kRouteLateralLimitQ8,kRouteLateralLimitQ8),
    tangent(b-a,dy)};
}
uint16_t allRouteEdges(unsigned region){const auto* g=routeGraph(region);return g?uint16_t((1u<<g->edgeCount)-1u):0;}
bool routePositionValid(unsigned region,const RoutePosition& p,uint16_t open) {
  const auto* g=routeGraph(region);if(!g||p.edge>=g->edgeCount||!(open&(1u<<p.edge))||
    std::abs(int(p.lateralQ8))>kRouteLateralLimitQ8)return false;
  const auto& e=g->edges[p.edge];return p.xQ8>=g->nodes[e.from].xQ8&&p.xQ8<=g->nodes[e.to].xQ8;
}
RouteStep stepRoute(unsigned region,const RoutePosition& position,int delta,int steer,uint16_t open) {
  RouteStep result{position,false,false};const auto* g=routeGraph(region);
  if(!g||!routePositionValid(region,position,open)){result.blocked=true;return result;}
  delta=std::clamp(delta,-64,64);if(!delta)return result;
  const int direction=delta>0?1:-1;const auto& e=g->edges[position.edge];
  const int endpoint=g->nodes[direction>0?e.to:e.from].xQ8;
  const int desired=int(position.xQ8)+delta;
  if((direction>0&&desired<=endpoint)||(direction<0&&desired>=endpoint)) {
    result.position.xQ8=int16_t(desired);return result;
  }
  uint8_t edges[kMaxRouteEdges]{};const unsigned count=candidates(*g,direction>0?e.to:e.from,direction,edges);
  if(!count){result.position.xQ8=int16_t(endpoint);result.blocked=true;return result;}
  // No steering follows an already open through route. A deliberate held side
  // chooses the outer branch; the centre choice is used for an opened shortcut.
  unsigned selected=0;
  const int side=std::clamp(steer,-1,1)*direction;
  if(side>0)selected=count-1;
  else if(side==0) {
    const int y=g->nodes[direction>0?e.to:e.from].yQ8;int best=0x7fffffff;
    for(unsigned i=0;i<count;++i)if(open&(1u<<edges[i])) {
      const int error=std::abs(centerY(*g,edges[i],endpoint+direction*q8(4))-y);
      if(error<best){best=error;selected=i;}
    }
  }
  if(!(open&(1u<<edges[selected]))) {result.position.xQ8=int16_t(endpoint);result.blocked=true;return result;}
  result.position.edge=edges[selected];result.position.xQ8=int16_t(desired);result.changedEdge=true;
  return result;
}
const char* routeSign(unsigned region,const RoutePosition& p,int direction,uint16_t open) {
  const auto* g=routeGraph(region);if(!g||p.edge>=g->edgeCount)return "";
  direction=direction<0?-1:1;const auto& e=g->edges[p.edge];const unsigned node=direction>0?e.to:e.from;
  if(std::abs(int(g->nodes[node].xQ8)-p.xQ8)>q8(6))return "";
  uint8_t edges[kMaxRouteEdges]{};const unsigned count=candidates(*g,node,direction,edges);
  if(!count)return direction>0?"End of path. Reverse to return.":"Camp. Explore or open the atlas.";
  if(count==1)return open&(1u<<edges[0])?g->edges[edges[0]].name:"Closed crossing. Inspect its mechanism.";
  if(direction<0) {
    if(count==3)return open&(1u<<edges[1])?"BACK: LEFT lower / CENTRE short / RIGHT upper":
      "BACK: LEFT lower / RIGHT upper. Centre closed.";
    return "BACK: LEFT lower / RIGHT upper";
  }
  if(count==3) {
    if(node==2)return "LEFT story spur / CENTRE ridge / RIGHT link";
    return open&(1u<<edges[1])?"LEFT upper / CENTRE shortcut / RIGHT lower":
      "LEFT upper / RIGHT lower. Centre is closed.";
  }
  return node==2?"LEFT story spur / RIGHT return path":"Fork: LEFT upper / RIGHT lower";
}
int routeDistanceQ8(unsigned region,const RoutePosition& p,unsigned target,int targetX,uint16_t open) {
  const auto* graph=routeGraph(region);
  if(!graph||target>=graph->edgeCount||!(open&(1u<<target))||!routePositionValid(region,p,open))return -1;
  const auto& destination=graph->edges[target];
  if(targetX<graph->nodes[destination.from].xQ8||targetX>graph->nodes[destination.to].xQ8)return -1;
  constexpr int infinity=1000000000;
  int distance[kMaxRouteNodes];bool used[kMaxRouteNodes]{};
  std::fill_n(distance,kMaxRouteNodes,infinity);
  const auto& current=graph->edges[p.edge];
  distance[current.from]=p.xQ8-graph->nodes[current.from].xQ8;
  distance[current.to]=graph->nodes[current.to].xQ8-p.xQ8;
  for(unsigned pass=0;pass<graph->nodeCount;++pass) {
    unsigned node=kMaxRouteNodes;
    for(unsigned n=0;n<graph->nodeCount;++n)if(!used[n]&&(node==kMaxRouteNodes||distance[n]<distance[node]))node=n;
    if(node==kMaxRouteNodes||distance[node]==infinity)break;
    used[node]=true;
    for(unsigned e=0;e<graph->edgeCount;++e)if(open&(1u<<e)) {
      const auto& edge=graph->edges[e];
      const unsigned other=edge.from==node?edge.to:edge.to==node?edge.from:kMaxRouteNodes;
      if(other==kMaxRouteNodes)continue;
      const int cost=graph->nodes[edge.to].xQ8-graph->nodes[edge.from].xQ8;
      distance[other]=std::min(distance[other],distance[node]+cost);
    }
  }
  int best=p.edge==target?std::abs(targetX-p.xQ8):infinity;
  best=std::min(best,distance[destination.from]+targetX-graph->nodes[destination.from].xQ8);
  best=std::min(best,distance[destination.to]+graph->nodes[destination.to].xQ8-targetX);
  return best>=infinity?-1:best;
}
bool validateRouteGraphs() {
  for(unsigned r=kHiddenFirstRegion;r<kLivingFirstRegion+kLivingRegionCount;++r) {
    const auto& g=*routeGraph(r);if(g.nodeCount>kMaxRouteNodes||g.edgeCount>kMaxRouteEdges||g.campEdge>=g.edgeCount)return false;
    uint16_t reached=1u<<g.edges[g.campEdge].from;
    for(unsigned pass=0;pass<g.nodeCount;++pass)for(unsigned e=0;e<g.edgeCount;++e) {
      const auto& edge=g.edges[e];if(edge.from>=g.nodeCount||edge.to>=g.nodeCount)return false;
      const auto& a=g.nodes[edge.from];const auto& b=g.nodes[edge.to];
      if(a.xQ8<q8(16)||b.xQ8>q8(112)||b.xQ8-a.xQ8<q8(8)||std::abs(edge.bendCells)>4)return false;
      if(reached&(1u<<edge.from))reached|=uint16_t(1u<<edge.to);
      for(int x=a.xQ8;x<=b.xQ8;x+=64) {
        const auto point=routeSample(r,e,x);if(point.yQ8<q8(16)||point.yQ8>q8(112))return false;
      }
      if(routeSample(r,e,a.xQ8).yQ8!=a.yQ8||routeSample(r,e,b.xQ8).yQ8!=b.yQ8)return false;
    }
    if(reached!=uint16_t((1u<<g.nodeCount)-1u))return false;
  }
  return true;
}
} // namespace wander
