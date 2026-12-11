#pragma once
// Hidden Ways only. Pure fixed-capacity authoring helpers; the original ten
// terrain recipes, projection samples and palettes do not enter this path.
#include "wander/living.h"
#include "visions/population/common.h"
#include <algorithm>
#include <cstdint>

namespace wander { namespace hidden_landscape {
enum Material : unsigned { Air, Sand, Stone, Verdant, Crystal, River, WetBank,
  Building, Avenue, Spire, BuildingLit, FlowChannel, RootChannel, RouteMark, ClosedGate, MillWheel };
inline void material(uint8_t* map,unsigned index,unsigned value) {
  auto& packed=map[index>>1];
  packed=uint8_t(index&1u ? (packed&15u)|((value&15u)<<4) : (packed&240u)|(value&15u));
}
inline unsigned material(const uint8_t* map,unsigned index) {
  return (map[index>>1]>>((index&1u)*4u))&15u;
}
inline int floor(unsigned region,unsigned x) {
  using visions::population::sine;
  x&=127u;
  switch(region) {
    case 10:return 39+sine(x*512u)/8192;
    case 11:return 38;
    case 12:return 45+sine(x*512u)/16384;
    case 14:return 43+int(x)/12;
    case 15:return 39+int(x)/24;
    default:return 48+int(std::min(x,128u-x))/8;
  }
}
inline int routeDistance(unsigned region,int x,int y) {
  const auto* graph=routeGraph(region);if(!graph)return 128;
  int closest=128;
  for(unsigned e=0;e<graph->edgeCount;++e) {
    const auto& edge=graph->edges[e];
    const int first=graph->nodes[edge.from].xQ8,last=graph->nodes[edge.to].xQ8;
    const int clamped=std::clamp(x*256,first,last);
    if(std::abs(x*256-clamped)>5*256)continue;
    const auto point=routeSample(region,e,clamped);
    const int distance=(std::abs(y*256-point.yQ8)+std::abs(x*256-clamped)+127)/256;
    closest=std::min(closest,distance);
  }
  return closest;
}
// A column uses the same immutable route samples for all 128 terrain cells.
// Keep the exact Q8 distance/rounding oracle above; this 42-byte local cache
// avoids re-evaluating curved routes for each y. No persistent arena grows.
struct RouteColumn {
  int16_t yQ8[kMaxRouteEdges]{};
  uint16_t dxQ8[kMaxRouteEdges]{};
  uint8_t count=0;
  RouteColumn(unsigned region,int x) {
    const auto* graph=routeGraph(region);if(!graph)return;
    for(unsigned e=0;e<graph->edgeCount;++e) {
      const auto& edge=graph->edges[e];
      const int clamped=std::clamp(x*256,int(graph->nodes[edge.from].xQ8),int(graph->nodes[edge.to].xQ8));
      const int dx=std::abs(x*256-clamped);if(dx>5*256)continue;
      yQ8[count]=int16_t(routeSample(region,e,clamped).yQ8);
      dxQ8[count++]=uint16_t(dx);
    }
  }
  int distance(int y) const {
    int closest=128;
    for(unsigned i=0;i<count;++i)
      closest=std::min(closest,(std::abs(y*256-yQ8[i])+dxQ8[i]+127)/256);
    return closest;
  }
};
static_assert(sizeof(RouteColumn)<=42,"Route column cache must stay bounded");
inline void cell(uint8_t* heights,uint8_t* materials,int x,int y,int h,unsigned m) {
  if(x<0||y<0||x>=128||y>=128)return;
  const unsigned index=unsigned(y*128+x);
  heights[index]=uint8_t(std::clamp(h,1,250));material(materials,index,m);
}
inline void landform(unsigned region,uint8_t* heights,uint8_t* materials,
                     int cx,int cy,int rx,int ry,int rise,unsigned m,bool rounded=false) {
  for(int y=cy-ry;y<=cy+ry;++y)for(int x=cx-rx;x<=cx+rx;++x) {
    if(x<0||y<0||x>=128||y>=128)continue;
    const int near=routeDistance(region,x,y);
    if(near<=4)continue;
    const int dx=x-cx,dy=y-cy;
    const int shape=rounded?dx*dx*256/(rx*rx)+dy*dy*256/(ry*ry):
      std::max(std::abs(dx)*256/rx,std::abs(dy)*256/ry);
    if(shape>256)continue;
    int relief=rounded?(region>=14?rise*(256-shape)/256:rise*(320-shape)/320):rise*(384-(shape/64)*40)/384;
    // The first mineral fork used to read as a sheer wall beside an otherwise
    // clear lane. Low shoulders reveal the actual split at walking height.
    if(region==10&&near<10)relief=relief*(near-4)/6;
    cell(heights,materials,x,y,floor(region,unsigned(x))+relief,m);
  }
}
inline void build(unsigned region,uint32_t seed,uint8_t* heights,uint8_t* materials) {
  using visions::population::sine;
  using visions::population::mix;
  for(int x=0;x<128;++x) {
    const RouteColumn column(region,x);
    for(int y=0;y<128;++y) {
    const int base=floor(region,unsigned(x)),near=column.distance(y);
    const unsigned key=mix(seed^unsigned(x/8)*73244475u^unsigned(y/8)*15267329u);
    int h=base;unsigned m=Stone;
    if(region==10) {
      // Long displaced mineral ridges leave an open survey valley. Broad
      // diagonal relief replaces the predecessor's paired vertical posts.
      const int ridge=std::abs(((y*3+x+22)&63)-32);
      const int band=std::max(0,15-ridge);
      h=base+band*3+(sine(unsigned(x*384+y*128))+32768)/12000;
      h=(h/3)*3;m=band>8?Stone:Sand;
      if((y<25||y>98)&&((x+2*y)&31)<6){h+=18;m=Crystal;}
    } else if(region==11) {
      // A broad delta basin, stepped retaining banks and three honest solid
      // embankments. Water is a discrete route state, not a fluid solver.
      const int shore=std::abs(y-64);
      h=base-2;m=River;
      if(shore>27){h=base+std::min(30,(shore-27)*2);m=(shore/6)&1?Stone:WetBank;}
      if((x>82&&x<91)||(x>14&&x<20)){h=base+9;m=Sand;}
      if(y>100&&((x+7)&15)<9){h+=10+int(key&15u);m=Verdant;}
    } else if(region==12) {
      // Ash yards have low broad floor slabs and roofless industrial shells.
      // The large silhouettes are asymmetric, away from all route corridors.
      const int shelf=std::abs(y-66)/11;
      h=base+std::min(4,shelf)*5;m=shelf&1?Stone:Avenue;
      if((y<30||y>99)&&((x+9)&31)>8&&((x+9)&31)<24) {
        h+=23+int(key&23u);m=Building;
      }
      if((x+2*y)%29==0&&near>9){h+=3;m=WetBank;}
    } else if(region==14) {
      // A mountain reservoir: pale striated ridges, an asymmetric dam and a
      // low spillway. Protected banks reveal the two downstream channels.
      const int shoulder=std::abs(y-64);
      h=base+std::max(0,shoulder-20)*2;m=shoulder>38?Stone:Sand;
      if(y>91&&x>44&&x<109){h=base-3;m=River;}
      if(y<27){h+=10+(sine(unsigned(x*550))+32768)/2200;m=Stone;}
      if(y>111&&x<71){h+=21;m=Verdant;}
      if((x/7+y/11)%9==0&&near>10){h+=5;m=WetBank;}
    } else if(region==15) {
      // Broad planted terraces descend around the solid millworks. Crowned
      // willow banks and low retaining walls remain legible at 320 by 240.
      const int terrace=std::abs(y-65)/13;
      h=base+std::min(4,terrace)*6;m=(terrace&1)?Verdant:WetBank;
      if(y<30&&((x+5)%24)<16){h+=10+int(key&15u);m=Verdant;}
      if(y>96&&x>75){h=base+7+(y-96)/6*3;m=WetBank;}
      if(x>96&&y<48){h+=17;m=Building;}
    } else {
      // A quiet high basin. A low rim and a far stepped crossing frame the
      // homeward view; no suspended surface, cave or hidden underpass exists.
      const int dx=x-86,dy=y-66;
      const int ring=std::max(std::abs(dx),std::abs(dy))+std::min(std::abs(dx),std::abs(dy))/3;
      h=base+std::max(0,10-std::abs(ring-39))*2;m=ring>34?Stone:Sand;
      if(ring<29){h=base-1;m=Avenue;}
      if(y<22||y>109){h+=8+int(key&7u);m=Stone;}
    }
    // Every immutable edge gets a protected corridor, including currently
    // closed edges. The authoritative gate is painted separately below.
    if(near<=4) {h=base;m=near<=2?Avenue:Sand;}
    else if(region==10&&near<10)h=base+(h-base)*(near-4)/6;
    cell(heights,materials,x,y,h,m);
    }
  }
  if(region==10) {
    landform(region,heights,materials,47,26,18,5,55,Stone);
    landform(region,heights,materials,65,93,20,6,66,Stone);
    landform(region,heights,materials,91,36,10,6,76,Crystal);
    // Fallen meridian: a low diagonal scale, entirely solid and climb-free.
    for(int x=53;x<=76;++x)for(int dy=-2;dy<=2;++dy) {
      const int y=61+(x-53)/3+dy;
      if(routeDistance(region,x,y)>4)cell(heights,materials,x,y,floor(region,x)+10+(x-53)/3,Stone);
    }
  } else if(region==11) {
    landform(region,heights,materials,50,21,15,7,36,Stone);
    landform(region,heights,materials,91,101,18,7,40,Building);
    landform(region,heights,materials,108,39,9,7,64,Stone);
    // A retaining-wall reservoir is a basin in solid terrain, without a roof.
    for(int y=88;y<=102;++y)for(int x=43;x<=67;++x) {
      if(routeDistance(region,x,y)<=4)continue;
      const bool rim=x<46||x>64||y<91||y>99;
      cell(heights,materials,x,y,floor(region,x)+(rim?12:-2),rim?Stone:WetBank);
    }
  } else if(region==12) {
    landform(region,heights,materials,36,26,13,8,54,Building);
    landform(region,heights,materials,72,16,19,5,76,Building);
    landform(region,heights,materials,105,89,10,8,83,Building);
    landform(region,heights,materials,109,36,3,6,112,Spire);
    // The old furnace is an open square shell rather than a suspended roof.
    for(int y=93;y<=109;++y)for(int x=51;x<=76;++x) {
      if(routeDistance(region,x,y)<=4)continue;
      const bool wall=x<54||x>73||y<96||y>106;
      cell(heights,materials,x,y,floor(region,x)+(wall?31:5),Building);
    }
  } else if(region==14) {
    landform(region,heights,materials,53,15,19,9,58,Stone,true);
    landform(region,heights,materials,96,108,13,7,51,Stone);
    landform(region,heights,materials,111,43,9,7,78,Stone,true);
    // The reservoir has a solid retaining rim. It is never an overhang.
    for(int y=91;y<=112;++y)for(int x=55;x<=102;++x){
      if(routeDistance(region,x,y)<=4)continue;
      const bool rim=x<58||x>99||y<94||y>109;
      cell(heights,materials,x,y,floor(region,x)+(rim?14:-3),rim?Stone:River);
    }
  } else if(region==15) {
    landform(region,heights,materials,43,19,12,8,49,Verdant,true);
    landform(region,heights,materials,89,14,16,7,57,Verdant,true);
    landform(region,heights,materials,112,39,10,8,68,Building);
    landform(region,heights,materials,96,40,4,7,43,Stone);
    // Rooted orchard crowns, stepped banks and an open stone mill channel.
    for(int y=99;y<=118;y+=7)for(int x=82;x<=116;++x)
      if(routeDistance(region,x,y)>4)cell(heights,materials,x,y,floor(region,x)+12+(y-99)/3,Stone);
    for(int y=32;y<=47;++y)for(int x=83;x<=91;++x)
      if(routeDistance(region,x,y)>4)cell(heights,materials,x,y,floor(region,x)+(x==83||x==91?20:3),x==83||x==91?Stone:WetBank);
  } else {
    landform(region,heights,materials,58,17,22,7,36,Stone);
    landform(region,heights,materials,111,105,11,9,50,Stone,true);
    landform(region,heights,materials,112,33,13,9,42,Stone,true);
    // Low, roofless wayhouse walls keep its doorway and the route visible.
    for(int y=92;y<=105;++y)for(int x=70;x<=89;++x) {
      if(routeDistance(region,x,y)<=4)continue;
      const bool wall=x<73||x>86||y>102||(y<95&&(x<78||x>82));
      cell(heights,materials,x,y,floor(region,x)+(wall?23:2),Building);
    }
  }
  // Consoles and story shelves are intentionally low and asymmetric. Their
  // protected approaches are carved by the same immutable graph as movement.
  const auto& reach=hiddenReach(region);
  for(unsigned i=0;i<reach.siteCount;++i) {
    const auto& site=reach.sites[i];const auto point=hiddenSitePoint(region,i);
    const int x=point.xQ8/256,y=point.yQ8/256;
    const int side=site.optional?-1:(i&1u?1:-1);
    const int raised=site.action==HiddenAction::Record?9:site.action==HiddenAction::Keepsake?7:19;
    landform(region,heights,materials,x,y+side*7,3,2,raised,site.optional?Stone:Building);
  }
}
inline void update(unsigned region,uint8_t* heights,uint8_t* materials,
                   uint16_t openEdges,uint8_t visualState,uint16_t foundMask) {
  const auto* graph=routeGraph(region);if(!graph)return;
  const bool solved=(visualState&16u)!=0;
  // Ground signals run beside the roads and survive calm mode / hints off.
  // Reset each affected cell before applying its current discrete state, so
  // wrong settings and reversals cannot leave stale bright channel fragments.
  for(unsigned e=0;e<graph->edgeCount;++e) {
    const auto& edge=graph->edges[e];
    const int first=graph->nodes[edge.from].xQ8/256,last=graph->nodes[edge.to].xQ8/256;
    for(int x=first;x<=last;++x) {
      const int y=routeSample(region,e,x*256).yQ8/256;
      const bool gate=(openEdges&(1u<<e))!=0;
      bool signal=false;
      if(region==10)signal=(visualState&3u)==1&&e!=6;
      else if(region==11)signal=(visualState&3u)==1?(e==7):(visualState&3u)==2?(e==2||e==4):e==0;
      else if(region==12) {
        const bool nearConfigured=(visualState&32u)!=0,farConfigured=(visualState&64u)!=0;
        const bool first=nearConfigured&&(visualState&3u)==0;
        signal=(e==1||e==8)?first:(e==4||e==5)?(first&&farConfigured&&((visualState>>2)&3u)==1):false;
      }
      else if(region==14)signal=(visualState&3u)==1?(e==1||e==3||e==7):(visualState&3u)==2?(e==2||e==4):false;
      else if(region==15){
        const unsigned intake=visualState&3u,bypass=(visualState>>2)&3u;
        // Live inflow reaches this fork even when a wrong bypass pools it.
        signal=e==0?intake!=0:intake==1&&bypass==1?(e==1||e==3||e==5):intake==2&&bypass==2?(e==2||e==7||e==8):false;
      }else signal=solved&&(e==4||e==5);
      for(int side:{-3,3}) {
        const int py=y+side;if(py<0||py>=128||x<0||x>=128)continue;
        const unsigned index=unsigned(py*128+x);
        if(heights[index]<=floor(region,x)+2)
          material(materials,index,signal?FlowChannel:Sand);
      }
      // Repeated paired marks and filled bands are shape cues, not color-only
      // indications. They show every actual fork, including optional spurs.
      if(x>=first+2&&x<=first+6)for(int dy=-1;dy<=1;++dy) {
        const int py=y+dy;const unsigned index=unsigned(py*128+x);
        if(py>=0&&py<128&&heights[index]<=floor(region,x)+2)
          material(materials,index,gate?(dy==0?Avenue:RouteMark):ClosedGate);
      }
    }
    if(edge.gate!=RouteGate::Open) {
      // The long spillway diverges slowly from the all-weather bank. Its
      // barrier belongs beyond that shared shoulder, not across the bank.
      const int at=first+std::max(5,(last-first)*(edge.gate==RouteGate::DrySpillway?2:1)/3);
      const int y=routeSample(region,e,at*256).yQ8/256;
      const bool opened=(openEdges&(1u<<e))!=0;
      for(int dx=-1;dx<=1;++dx)for(int dy=-3;dy<=3;++dy) {
        const int x=at+dx,py=y+dy;
        cell(heights,materials,x,py,floor(region,x)+(opened?0:25),opened?RouteMark:ClosedGate);
      }
      // Capped green posts distinguish lasting repairs from live cyan supply.
      const bool repaired=region>=14&&((edge.gate==RouteGate::MillLift&&(visualState&16u))||
        (edge.gate==RouteGate::GardenSteps&&(visualState&32u))||
        (edge.gate==RouteGate::RainwardReturn&&(visualState&48u)==48u));
      for(int side:{-5,5})for(int dy=-1;dy<=1;++dy)
        cell(heights,materials,at,y+side+dy,floor(region,at)+(repaired?16:13),opened?(repaired?RootChannel:FlowChannel):Stone);
    }
  }
  // Optional finds never become barriers. Their low in-world lamp changes
  // shape/material after discovery but does not depend on HUD guidance.
  const auto& reach=hiddenReach(region);
  for(unsigned i=0;i<reach.siteCount;++i) {
    const auto& site=reach.sites[i];const auto point=hiddenSitePoint(region,i);
    const int x=point.xQ8/256,y=point.yQ8/256+(site.optional?-7:(i&1u?7:-7));
    const unsigned index=unsigned(y*128+x);
    if(x>=0&&x<128&&y>=0&&y<128&&routeDistance(region,x,y)>4)
      material(materials,index,(foundMask&(1u<<i))?RootChannel:Crystal);
  }
  // The channel/receiver states also change visible landforms ahead of the
  // interaction, so clues remain readable above the real bottom controls.
  if(region==11)for(int y=91;y<=99;++y)for(int x=46;x<=64;++x)
    material(materials,unsigned(y*128+x),(visualState&3u)==0?FlowChannel:WetBank);
  if(region==12)for(int y=93;y<=109;++y)for(int x=51;x<=76;++x)
    if(heights[y*128+x]>floor(region,x)+10)material(materials,unsigned(y*128+x),solved?BuildingLit:Building);
  if(region==14)for(int y=94;y<=109;++y)for(int x=58;x<=99;++x)
    if(routeDistance(region,x,y)>4){
      // Three actual levels expose successively broader wet-bank shelves.
      // HOLD retains the crown; MILL/GARDENS draw the middle/low outlets.
      // This is an authored discrete supply model, not a fluid simulation.
      const unsigned intake=visualState&3u;
      const int shore=std::min(std::min(x-58,99-x),std::min(y-94,109-y));
      const bool water=shore>=int(intake);
      cell(heights,materials,x,y,floor(region,x)+(water?5-int(intake)*4:5-shore*4),water?FlowChannel:WetBank);
    }
  if(region==15){
    const bool wheel=(visualState&15u)==5u,water=(visualState&15u)==10u,garden=(visualState&32u)!=0;
    const bool pooled=(visualState&3u)!=0&&!wheel&&!water;
    // A wrong or resting downstream route visibly collects the live supply
    // in a shallow basin. The safe lower walk stays above its retaining rim.
    for(int y=88;y<=97;++y)for(int x=48;x<=67;++x)if(routeDistance(region,x,y)>4){
      const bool rim=x==48||x==67||y==88||y==97;
      const bool supplied=(visualState&3u)!=0;
      // Unrouted inflow raises the receiver; correct routing keeps a shallow
      // through-flow. HOLD exposes its dry bed without blocking the service way.
      cell(heights,materials,x,y,floor(region,x)+(rim?5:pooled?3:supplied?0:-3),rim?Stone:supplied?FlowChannel:WetBank);
    }
    for(int y=33;y<=46;++y)for(int x=84;x<=90;++x)
      if(routeDistance(region,x,y)>4)material(materials,unsigned(y*128+x),wheel?FlowChannel:WetBank);
    for(int y=101;y<=117;++y)for(int x=82;x<=116;++x)
      if(routeDistance(region,x,y)>4&&y%7!=1)material(materials,unsigned(y*128+x),water?RootChannel:garden?Verdant:WetBank);
    // A solid stepped wheel profile stands beside its trough. This terrain
    // renderer has no suspended spokes or holes; the silhouette and timber
    // material identify machinery without pretending to volumetric geometry.
    static constexpr uint8_t rim[]={0,13,20,25,28,30,31,30,28,25,20,13,0};
    for(int y=40;y<=43;++y)for(int x=92;x<=104;++x)
      if(routeDistance(region,x,y)>4)cell(heights,materials,x,y,
        floor(region,x)+10+rim[x-92]+(wheel&&((x+y)&3)==0?3:0),MillWheel);
    for(int y=33;y<=45;++y)for(int x=105;x<=118;++x)
      if(routeDistance(region,x,y)>4&&heights[y*128+x]>floor(region,x)+20)
        material(materials,unsigned(y*128+x),wheel?BuildingLit:Building);
  }
}
inline void palette(unsigned region,visions::Palette& palette) {
  static constexpr uint8_t colors[6][6][3]={
    {{7,17,28},{33,53,66},{82,104,113},{146,153,137},{211,193,135},{251,238,195}},
    {{5,23,31},{15,62,73},{43,111,117},{105,160,146},{196,204,157},{241,244,208}},
    {{15,14,23},{46,42,52},{92,77,80},{143,116,100},{210,164,110},{250,224,181}},
    {{8,12,31},{34,45,79},{84,96,130},{148,151,177},{212,200,196},{250,239,219}},
    {{8,23,32},{31,66,76},{81,115,123},{141,167,155},{203,214,175},{248,243,214}},
    {{8,22,27},{43,60,64},{112,117,106},{118,145,86},{189,208,142},{246,238,190}}
  };
  const auto& c=colors[region-kHiddenFirstRegion];
  for(unsigned i=0;i<240;++i) {
    const unsigned segment=std::min(i/48u,4u),f=i-segment*48u;
    palette.colors[i]=visions::rgb565((c[segment][0]*(48-f)+c[segment+1][0]*f+24)/48,
      (c[segment][1]*(48-f)+c[segment+1][1]*f+24)/48,
      (c[segment][2]*(48-f)+c[segment+1][2]*f+24)/48);
  }
  if(region==15)for(unsigned i=0;i<16;++i)palette.colors[224+i]=visions::rgb565(94+i*8,65+i*6,39+i*4);
  for(unsigned i=0;i<8;++i) {
    palette.colors[240+i]=visions::rgb565(119+i*16,166+i*11,143+i*12);
    palette.colors[248+i]=visions::rgb565(114+i*17,187+i*9,211+i*6);
    if(region>=14){
      palette.colors[240+i]=visions::rgb565(72+i*10,115+i*15,64+i*9);
      palette.colors[248+i]=visions::rgb565(50+i*11,116+i*15,142+i*14);
    }
  }
}
// Sky geometry and gradient are invariant within one rendered row. This
// local value is shared by partial-span and full-row rendering and has no
// persistent buffer. pixel() preserves the old integer blend order exactly.
struct SkyRow {
  unsigned region;
  int y,heading,celestial,dy2,radius2;
  uint16_t base;
  SkyRow(unsigned r,int row,int horizon,uint16_t angle):region(r),y(row),heading(int(int16_t(angle))) {
    static constexpr uint8_t top[6][3]={{13,29,46},{6,38,49},{28,20,33},{7,12,35},{18,44,56},{24,45,39}};
    static constexpr uint8_t low[6][3]={{123,148,151},{103,159,158},{167,117,92},{116,112,157},{167,191,180},{181,188,134}};
    const unsigned variant=region-kHiddenFirstRegion,f=unsigned(std::min(y,horizon+25))*256u/unsigned(horizon+25);
    base=visions::rgb565((top[variant][0]*(256-f)+low[variant][0]*f)/256,
      (top[variant][1]*(256-f)+low[variant][1]*f)/256,(top[variant][2]*(256-f)+low[variant][2]*f)/256);
    celestial=(region==12?237:region==13?77:254)-heading*190/16384;
    const int cy=region==11?33:region==12?49:28,radius=region==11?11:region==12?21:13;
    dy2=(y-cy)*(y-cy);radius2=radius*radius;
  }
  uint16_t pixel(int x) const {
    using visions::population::mix;
    using visions::population::mix565;
    using visions::population::sine;
    uint16_t color=base;
    const int dx=x-celestial,d2=dx*dx+dy2;
    const uint16_t warm=visions::rgb565(248,225,182),cool=visions::rgb565(224,237,237);
    if(d2<radius2*3)color=mix565(color,region==12?warm:cool,unsigned(radius2*3-d2)*38u/unsigned(radius2*3));
    if(d2<radius2)color=mix565(color,region==12?warm:cool,region==12?125:220);
    if(region==13&&y<83) {
      const unsigned sx=unsigned(x+heading*190/16384)&511u;
      if((mix(sx*271u+unsigned(y)*353u)&1023u)==7u)color=visions::rgb565(225,226,242);
    }
    // A single stationary cloud band distinguishes the low delta sky. It
    // carries no required clue or involuntary movement.
    if(region==11) {
      const int band=std::abs(y-65-sine(unsigned(x*112))/11000);
      if(band<4)color=mix565(color,visions::rgb565(161,196,182),unsigned(4-band)*12u);
    }
    return color;
  }
};
inline uint16_t sky(unsigned region,int x,int y,int horizon,uint16_t angle) {
  return SkyRow(region,y,horizon,angle).pixel(x);
}

}} // namespace wander::hidden_landscape
