#pragma once
#include <cstdint>

namespace wander {
constexpr unsigned kHiddenFirstRegion = 10;
constexpr unsigned kHiddenRegionCount = 4;
constexpr unsigned kLivingFirstRegion = 14;
constexpr unsigned kLivingRegionCount = 2;
constexpr unsigned kMaxRouteNodes = 8;
constexpr unsigned kMaxRouteEdges = 10;
constexpr int kRouteLateralLimitQ8 = 384;
constexpr uint8_t kNoRoute = 255;

enum class RouteGate : uint8_t { Open, MeridianLink, DeltaCauseway, WorksService, LastCrossing,
  DrySpillway, MillLift, GardenSteps, RainwardReturn };
struct RouteNode { int16_t xQ8, yQ8; const char* name; };
struct RouteEdge {
  uint8_t from, to;
  int8_t bendCells;
  RouteGate gate;
  const char* name;
};
struct RouteGraph {
  const RouteNode* nodes;
  const RouteEdge* edges;
  uint8_t nodeCount, edgeCount, campEdge;
};
struct RoutePoint { int xQ8=0,yQ8=0; uint16_t heading=0; };
struct RoutePosition { int16_t xQ8=24*256,lateralQ8=0; uint8_t edge=0; };
struct RouteStep { RoutePosition position; bool blocked=false,changedEdge=false; };

// All graph queries are immutable and bounded. IDs 0..9 have no graph.
bool isHiddenRegion(unsigned region);
bool isLivingRegion(unsigned region);
bool isRoutedRegion(unsigned region);
const RouteGraph* routeGraph(unsigned region);
RoutePoint routeSample(unsigned region,unsigned edge,int xQ8,int lateralQ8=0);
bool routePositionValid(unsigned region,const RoutePosition& position,uint16_t openEdges);
RouteStep stepRoute(unsigned region,const RoutePosition& position,int deltaQ8,int steer,uint16_t openEdges);
uint16_t allRouteEdges(unsigned region);
// Shortest open-path axial travel cost. This is the same distance coordinate
// consumed by fixed-step walking, including both ends of the current edge.
// Returns -1 for an unavailable target. No heap storage or mutable graph.
int routeDistanceQ8(unsigned region,const RoutePosition& position,unsigned targetEdge,int targetXQ8,uint16_t openEdges);
bool validateRouteGraphs();
// Returns a short immutable sign for the next junction / dead end, independent
// of optional guidance. direction is the direction of travel along world x.
const char* routeSign(unsigned region,const RoutePosition& position,int direction,uint16_t openEdges);
} // namespace wander
