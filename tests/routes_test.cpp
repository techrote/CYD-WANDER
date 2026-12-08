#include "wander/hidden.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace {
unsigned checks=0;
#define CHECK(expr) do {++checks;if(!(expr)){std::cerr<<"routes:"<<__LINE__<<": "<<#expr<<'\n';std::exit(1);}}while(false)
using namespace wander;
void geometricContracts() {
  CHECK(validateRouteGraphs());CHECK(validateHiddenContent());
  unsigned maximumSubpixelY=0,maximumSubpixelTurn=0;
  for(unsigned r=10;r<14;++r) {
    const auto& graph=*routeGraph(r);CHECK(graph.edgeCount<=kMaxRouteEdges&&graph.nodeCount<=kMaxRouteNodes);
    for(unsigned e=0;e<graph.edgeCount;++e) {
      const auto& edge=graph.edges[e];const auto& a=graph.nodes[edge.from];const auto& b=graph.nodes[edge.to];
      CHECK(routeSample(r,e,a.xQ8).heading==0&&routeSample(r,e,b.xQ8).heading==0);
      CHECK(routeSample(r,e,a.xQ8).yQ8==a.yQ8&&routeSample(r,e,b.xQ8).yQ8==b.yQ8);
      auto previous=routeSample(r,e,a.xQ8);
      for(int x=a.xQ8+1;x<=b.xQ8;++x) {
        const auto point=routeSample(r,e,x);
        CHECK(point.xQ8==previous.xQ8+1);
        const unsigned dy=unsigned(std::abs(point.yQ8-previous.yQ8));
        const unsigned angle=unsigned(std::abs(int(int16_t(point.heading-previous.heading))));
        maximumSubpixelY=std::max(maximumSubpixelY,dy);maximumSubpixelTurn=std::max(maximumSubpixelTurn,angle);
        CHECK(dy<=4);CHECK(angle<=32);
        CHECK(routePositionValid(r,{int16_t(x),0,uint8_t(e)},allRouteEdges(r)));
        previous=point;
      }
      CHECK(!routePositionValid(r,{int16_t(a.xQ8-1),0,uint8_t(e)},allRouteEdges(r)));
      CHECK(!routePositionValid(r,{a.xQ8,int16_t(kRouteLateralLimitQ8+1),uint8_t(e)},allRouteEdges(r)));
      const auto forward=stepRoute(r,{int16_t(a.xQ8+128),0,uint8_t(e)},10,0,allRouteEdges(r));
      CHECK(forward.position.xQ8==a.xQ8+138&&!forward.changedEdge&&!forward.blocked);
      const auto backward=stepRoute(r,forward.position,-10,0,allRouteEdges(r));
      CHECK(backward.position.xQ8==a.xQ8+128);
      CHECK(!routePositionValid(r,{a.xQ8,0,uint8_t(e)},uint16_t(allRouteEdges(r)&~(1u<<e))));
    }
  }
  std::cout<<"  subpixel sweep max y delta="<<maximumSubpixelY<<" Q8, max analytic heading delta="<<maximumSubpixelTurn<<" /65536 turn per1Q8 axial step\n";
}
void gatesAndForks() {
  Progress state;
  for(unsigned region=10;region<14;++region) {
    const auto& graph=*routeGraph(region);const auto closed=hiddenOpenEdges(state,region);
    for(unsigned e=0;e<graph.edgeCount;++e)CHECK(bool(closed&(1u<<e))==(graph.edges[e].gate==RouteGate::Open));
    const RoutePosition fork{36*256,0,0};
    const auto left=stepRoute(region,fork,10,-1,closed),right=stepRoute(region,fork,10,1,closed);
    CHECK(left.position.edge==1&&right.position.edge==2);
    CHECK(std::abs(routeSample(region,left.position.edge,left.position.xQ8).yQ8-64*256)<=2);
    CHECK(std::abs(routeSample(region,right.position.edge,right.position.xQ8).yQ8-64*256)<=2);
    const auto blocked=stepRoute(region,{36*256,0,7},10,0,uint16_t(closed&~(1u<<7)));
    CHECK(blocked.blocked&&blocked.position.xQ8==36*256);
  }
  state.deltaGate=1;CHECK(hiddenOpenEdges(state,11)&(1u<<7));state.deltaGate=2;CHECK(!(hiddenOpenEdges(state,11)&(1u<<7)));
  state.hiddenSolvedMask=15;state.deltaGate=0;
  for(unsigned r=10;r<14;++r)CHECK(hiddenOpenEdges(state,r)==allRouteEdges(r));
  const auto centre=stepRoute(10,{36*256,300,0},10,0,hiddenOpenEdges(state,10));
  CHECK(centre.position.edge==7&&centre.position.lateralQ8==300);
  // Equal world x on different branches is not zero traversal distance.
  CHECK(routeDistanceQ8(10,{48*256,0,1},2,48*256,allRouteEdges(10))==24*256);
  CHECK(routeDistanceQ8(10,{48*256,0,1},1,52*256,allRouteEdges(10))==4*256);
  CHECK(routeDistanceQ8(10,{48*256,0,1},7,60*256,uint16_t(allRouteEdges(10)&~(1u<<7)))==-1);
  CHECK(std::strstr(routeSign(10,{80*256,0,5},-1,allRouteEdges(10)),"LEFT lower")!=nullptr);
}
}
int main(){geometricContracts();gatesAndForks();std::cout<<"PASS route contracts: "<<checks<<" checks; analytic continuous joins, bounded1Q8 motion, forward/reverse, closed/open gates, physical forks and retained lateral offset\n";}
