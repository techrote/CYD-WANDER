// Exact-source renderer setup comparison. The scalar route-distance path and
// copied sky expression are frozen to qualified 003 commit 1b17d352, tree
// 7e49b4d9. They deliberately do not use the candidate column/row setup.
#include "../src/render/hidden_landscapes.h"
#include <cstdio>
#include <cstdlib>
using namespace wander;
using namespace wander::hidden_landscape;
namespace {
unsigned checks=0;
#define CHECK(e) do{++checks;if(!(e)){std::fprintf(stderr,"render_setup:%d %s\n",__LINE__,#e);std::exit(1);}}while(false)
uint16_t referenceSky(unsigned region,int x,int y,int horizon,uint16_t angle) {
  using visions::population::mix;
  using visions::population::mix565;
  using visions::population::sine;
  static constexpr uint8_t top[6][3]={{13,29,46},{6,38,49},{28,20,33},{7,12,35},{18,44,56},{24,45,39}};
  static constexpr uint8_t low[6][3]={{123,148,151},{103,159,158},{167,117,92},{116,112,157},{167,191,180},{181,188,134}};
  const unsigned r=region-kHiddenFirstRegion,f=unsigned(std::min(y,horizon+25))*256u/unsigned(horizon+25);
  uint16_t color=visions::rgb565((top[r][0]*(256-f)+low[r][0]*f)/256,
    (top[r][1]*(256-f)+low[r][1]*f)/256,(top[r][2]*(256-f)+low[r][2]*f)/256);
  const int heading=int(int16_t(angle));
  const int celestial=(region==12?237:region==13?77:254)-heading*190/16384;
  const int cy=region==11?33:region==12?49:28,radius=region==11?11:region==12?21:13;
  const int dx=x-celestial,dy=y-cy,d2=dx*dx+dy*dy;
  const uint16_t warm=visions::rgb565(248,225,182),cool=visions::rgb565(224,237,237);
  if(d2<radius*radius*3)color=mix565(color,region==12?warm:cool,unsigned(radius*radius*3-d2)*38u/unsigned(radius*radius*3));
  if(d2<radius*radius)color=mix565(color,region==12?warm:cool,region==12?125:220);
  if(region==13&&y<83) {
    const unsigned sx=unsigned(x+heading*190/16384)&511u;
    if((mix(sx*271u+unsigned(y)*353u)&1023u)==7u)color=visions::rgb565(225,226,242);
  }
  // A single stationary cloud band distinguishes the low delta sky. It carries
  // no required clue; no hidden landscape introduces involuntary sky movement.
  if(region==11) {
    const int band=std::abs(y-65-sine(unsigned(x*112))/11000);
    if(band<4)color=mix565(color,visions::rgb565(161,196,182),unsigned(4-band)*12u);
  }
  return color;
}
}
int main() {
  for(unsigned region=10;region<16;++region)for(int x=0;x<128;++x) {
    const RouteColumn column(region,x);CHECK(column.count<=kMaxRouteEdges);
    for(int y=0;y<128;++y)CHECK(column.distance(y)==routeDistance(region,x,y));
  }
  for(unsigned region=10;region<16;++region)
  for(uint16_t angle:{uint16_t(0),uint16_t(123),uint16_t(8192),uint16_t(16384),uint16_t(32768),uint16_t(49152),uint16_t(65535)})
  for(int horizon:{52,56,80})for(int y=0;y<240;++y) {
    const SkyRow row(region,y,horizon,angle);
    for(int x=0;x<320;++x)CHECK(row.pixel(x)==referenceSky(region,x,y,horizon,angle));
  }
  std::printf("PASS renderer setup: %u exact scalar-reference comparisons; six routed reaches, all map cells, full native skies, seven headings, three horizons; local route cache %zu bytes\n",checks,sizeof(RouteColumn));
}
