// Terrain generation and projection adapted from CYD-VISI0NS 8a5cab55.
// See docs/PROVENANCE.md for owner-directed source lineage and modifications.
#include "wander/world.h"
#include "wander/campaign.h"
#include "hidden_landscapes.h"
#include "wander/living.h"
#include "visions/population/common.h"
#include <array>
#include "visions/population/voxel_projection.h"
#include "visions/population/voxel_route_audit.h"

namespace visions { namespace population {
namespace {
enum Material : uint8_t { Air, Sand, Stone, Verdant, Crystal, River, WetBank, Building, Avenue, Spire, BuildingLit, FlowChannel, RootChannel };

constexpr std::array<uint16_t, 169> makeDepthReciprocals() {
  std::array<uint16_t, 169> values{};
  for (unsigned z = 2; z <= 168; ++z) values[z] = uint16_t(65536u / z);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

// Projection calls this only for depth 2..168 and a bounded height difference
// (|numerator| <= 25,500, including expedition projection); the reciprocal
// product therefore fits in uint32_t.
int divideByDepth(int numerator, unsigned depth) {
  return voxelDivideByDepth(numerator, depth, kDepthReciprocal[depth]);
}

unsigned worldNoise(uint32_t seed, int x, int y, unsigned cell) {
  const unsigned gx = unsigned(x) / cell, gy = unsigned(y) / cell;
  unsigned fx = (unsigned(x) % cell) * 256u / cell;
  unsigned fy = (unsigned(y) % cell) * 256u / cell;
  fx = fx * fx * (768u - 2u * fx) / 65536u;
  fy = fy * fy * (768u - 2u * fy) / 65536u;
  const unsigned period = 128u / cell;
  const auto corner = [&](unsigned cx, unsigned cy) {
    return mix(seed ^ ((cx % period) * 73244475u) ^ ((cy % period) * 15267329u)) & 255u;
  };
  const unsigned a = (corner(gx, gy) * (256u - fx) + corner(gx + 1u, gy) * fx) >> 8;
  const unsigned b = (corner(gx, gy + 1u) * (256u - fx) + corner(gx + 1u, gy + 1u) * fx) >> 8;
  return (a * (256u - fy) + b * fy) >> 8;
}

int wrappedDistance(int a, int b) {
  const int d = std::abs(a - b);
  return std::min(d, 128 - d);
}

// The Rift river and camera route share this centerline. The sine phase closes
// exactly at the 128-cell map seam (128 * 512 == 65536), while worldNoise is
// already periodic at that boundary.
int riftCenterCell(uint32_t seed, unsigned x) {
  x &= 127u;
  const int bend = sine(uint32_t(x * 512u) + uint32_t(worldNoise(seed, int(x), 0, 32) * 19u)) / 9000;
  return 64 + bend;
}

int riftCenterQ8(uint32_t seed, int x_q8) {
  const unsigned wrapped = unsigned(x_q8) & 32767u;
  const unsigned x0 = wrapped >> 8;
  const unsigned frac = wrapped & 255u;
  const int y0 = riftCenterCell(seed, x0);
  const int y1 = riftCenterCell(seed, x0 + 1u);
  return y0 * int(256u - frac) + y1 * int(frac);
}

uint32_t riftTangent(uint32_t seed, int x_q8) {
  // Approximate atan2(dy, 8) in the renderer's 16-bit turn units. The
  // 8-cell baseline keeps this compact table smooth even where the centerline
  // changes between adjacent map cells.
  static constexpr int16_t angle_by_delta[17] = {
    -8192, -7498, -6712, -5826, -4836, -3742, -2555, -1297, 0,
     1297,  2555,  3742,  4836,  5826,  6712,  7498, 8192
  };
  const int before = riftCenterQ8(seed, x_q8 - 4 * 256);
  const int after = riftCenterQ8(seed, x_q8 + 4 * 256);
  const int delta = after - before;
  const int rounded = delta >= 0 ? (delta + 128) / 256 : (delta - 128) / 256;
  const int index = std::max(-8, std::min(8, rounded)) + 8;
  return uint16_t(angle_by_delta[index]);
}

struct Island { int x, y, rx, ry, crown; };
constexpr Island islands[] = {
  {18, 64, 12, 8, 26}, {43, 51, 12, 9, 36}, {69, 72, 13, 9, 42},
  {96, 55, 14, 9, 32}, {120, 73, 11, 8, 44}, {47, 96, 10, 7, 28},
  {91, 101, 10, 7, 33}
};

int materialBase(unsigned material) {
  switch (material) {
    case Sand: return 73;
    case Stone: return 102;
    case Verdant: return 137;
    case Crystal: return 173;
    case River: return 194;
    case WetBank: return 47;
    case Building: return 110;
    case BuildingLit: return 110;
    case Avenue: return 61;
    case Spire: return 168;
    case 13: return 194; // Hidden Ways paired route marks.
    case 14: return 132; // Hidden Ways closed solid gate.
    default: return 0;
  }
}

class Worlds final : public Scene {
  uint8_t *height_ = nullptr, *material_ = nullptr, *image_ = nullptr;
  uint32_t angle_ = 0, route_phase_ = 0, frame_ = 0;
  int camera_x_ = 0, camera_y_ = 0;
  int camera_datum_ = 46, horizon_base_ = 56;
  int horizon_override_ = -1;
  int camera_eye_ = 0;
  unsigned preset_ = 0;
  uint8_t max_height_ = 0;
  const unsigned family_;
  int travel_yaw_=0, travel_lane_=0;
  uint8_t route_edge_=0;
  uint8_t game_surveys_=255;
  bool game_beacon_=false, game_relic_=false, game_calm_=false;
  uint8_t restoration_kind_=0, restoration_state_=0;
  uint16_t hidden_open_edges_=0, hidden_found_mask_=0;
  uint8_t hidden_visual_state_=255;
  // Reuse only a completed native indexed image. The key is 24 bytes on the
  // target; image storage and the World/Game arenas remain unchanged. Terrain
  // mutations below explicitly invalidate it before changing visible cells.
  int prepared_x_=0,prepared_y_=0;
  int16_t prepared_eye_=0,prepared_horizon_=0;
  uint32_t prepared_angle_=0,prepared_ambient_=0;
  bool prepared_valid_=false;
#if !defined(ARDUINO)
  const bool grouped_columns_;
#endif


  // Four authored trail curves; the original six retain their exact donor path.
  int routeCenterCell(unsigned x) const {
    if (preset_ >= 13) return 64;
    if (preset_ < 9) return riftCenterCell(route_phase_, x);
    static constexpr int8_t offsets[4][9] = {
      {0,0,-3,-5,1,5,2,0,0}, {0,0,3,3,-3,-3,1,0,0},
      {0,0,-4,0,5,1,-3,0,0}, {0,0,-2,-4,0,4,2,0,0}
    };
    x &= 127u;
    const unsigned segment=x/16u, fraction=x%16u;
    const auto& knots=offsets[preset_-9];
    return 64+(knots[segment]*int(16-fraction)+knots[segment+1]*int(fraction))/16;
  }
  int routeCenterQ8(int xQ8) const {
    if (preset_ < 9) return riftCenterQ8(route_phase_, xQ8);
    const unsigned x=unsigned(xQ8)&32767u, fraction=x&255u;
    return routeCenterCell(x>>8)*int(256-fraction)+routeCenterCell((x>>8)+1)*int(fraction);
  }
  uint32_t routeTangent(int xQ8) const {
    if (preset_ < 9) return riftTangent(route_phase_, xQ8);
    static constexpr int16_t angles[17]={-8192,-7498,-6712,-5826,-4836,-3742,-2555,-1297,0,1297,2555,3742,4836,5826,6712,7498,8192};
    const int delta=std::clamp(routeCenterQ8(xQ8+4*256)-routeCenterQ8(xQ8-4*256),-8*256,8*256);
    const unsigned scaled=unsigned(delta+8*256), index=std::min(scaled>>8,15u), fraction=scaled-index*256;
    return uint16_t((int(angles[index])*int(256-fraction)+int(angles[index+1])*int(fraction))/256);
  }

  void storeMaterial(unsigned index, unsigned material) {
    uint8_t& packed = material_[index >> 1];
    if (index & 1u) packed = uint8_t((packed & 0x0fu) | ((material & 0x0fu) << 4));
    else packed = uint8_t((packed & 0xf0u) | (material & 0x0fu));
  }

  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1] >> ((index & 1u) * 4u)) & 0x0fu;
  }

  void buildCloudsea(uint32_t seed) {
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) {
      int best = 1000, crown = 0;
      unsigned island_id = 0;
      for (unsigned n = 0; n < sizeof(islands) / sizeof(islands[0]); ++n) {
        const Island& island = islands[n];
        const int dx = wrappedDistance(x, island.x), dy = wrappedDistance(y, island.y);
        const int nx = dx * 256 / island.rx, ny = dy * 256 / island.ry;
        const int q = std::max(nx, ny) + std::min(nx, ny) / 4;
        const int edge = int(worldNoise(seed ^ uint32_t(island.x * 193 + island.y * 71), x, y, 8)) - 128;
        const int distorted = q - edge / 4;
        if (distorted < best) { best = distorted; crown = island.crown; island_id = n; }
      }
      const int i = y * 128 + x;
      if (best > 280) { height_[i] = 0; storeMaterial(unsigned(i), Air); continue; }
      const int coarse = int(worldNoise(seed, x, y, 32));
      const int medium = int(worldNoise(seed ^ 0x51ed270bu, x, y, 16));
      const int fine = int(worldNoise(seed ^ 0x9e3779b9u, x, y, 4));
      const int tier = std::max(0, std::min(7, (280 - best) / 31));
      const int island_height = 52 + tier * 7 + crown * tier / 55;
      const Island& island = islands[island_id];
      const int sx = wrappedDistance(x, (island.x + island.rx / 3) & 127);
      const int sy = wrappedDistance(y, (island.y - island.ry / 4 + 128) & 127);
      const bool pinnacle = (island_id & 1u) == 0u && sx <= 1 && sy <= 1 && tier >= 4;
      const int height = clamp8(island_height + (coarse - 128) / 18 +
        (medium - 128) / 20 + (fine - 128) / 30 + (pinnacle ? 18 : 0));
      height_[i] = uint8_t(height);
      if (best > 230) storeMaterial(unsigned(i), Sand);
      else if (pinnacle) storeMaterial(unsigned(i), Crystal);
      else if (tier >= 5 && height < 118) storeMaterial(unsigned(i), Verdant);
      else storeMaterial(unsigned(i), Stone);
    }
  }

  void buildRift(uint32_t seed) {
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) {
      const int i = y * 128 + x;
      const int center = riftCenterCell(seed, unsigned(x));
      const int dist = wrappedDistance(y, (center + 128) & 127);
      const int coarse = int(worldNoise(seed, x, y, 32));
      const int medium = int(worldNoise(seed ^ 0x68bc21ebu, x, y, 16));
      const int fine = int(worldNoise(seed ^ 0x02e5be93u, x, y, 4));
      const int width = 16 + int(worldNoise(seed ^ uint32_t(x * 977), x, y, 16)) / 48;
      int height;
      if (dist <= 1) {
        height = 46 + medium / 20;
        storeMaterial(unsigned(i), River);
      } else if (dist == 2) {
        height = 49 + medium / 25;
        storeMaterial(unsigned(i), WetBank);
      } else if (dist <= 8) {
        height = 62 + medium / 30 + fine / 34;
        storeMaterial(unsigned(i), Sand);
      } else if (dist < width) {
        const int wall = dist - 8;
        const int terrace = std::min(5, wall / 2);
        height = 74 + terrace * 22 + medium / 24 + fine / 36;
        height = (height / 5) * 5;
        storeMaterial(unsigned(i), (terrace & 1) ? Stone : Sand);
      } else {
        height = 152 + coarse / 7 + medium / 16 + fine / 30;
        height = (height / 12) * 12;
        storeMaterial(unsigned(i), (coarse > 196 && fine > 153) ? Crystal : Stone);
      }
      height_[i] = uint8_t(clamp8(height));
    }
  }

  void buildCity(uint32_t seed) {
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) {
      const int i = y * 128 + x;
      const int dx = wrappedDistance(x, 64), dy = wrappedDistance(y, 64);
      const int radius2 = dx * dx + dy * dy;
      // The inner civic ring is a broad boulevard with room for the camera's
      // collision margin; the outer ring keeps its original narrow profile.
      const bool ring_road = std::abs(radius2 - 29 * 29) < 29 * 10 ||
                             std::abs(radius2 - 51 * 51) < 80;
      const int bx = (x + 128 - 64) & 31, by = (y + 128 - 64) & 31;
      const bool arterial = bx < 6 || by < 6;
      const bool grand_avenue = wrappedDistance(y, 64) < 6;
      const bool plaza = radius2 < 15 * 15 && radius2 > 4 * 4;
      const bool block = bx >= 6 && bx < 27 && by >= 6 && by < 27;
      const unsigned lot_x = unsigned(x >> 3), lot_y = unsigned(y >> 3);
      const uint32_t key = mix(seed ^ (lot_x * 0x45d9f3bu) ^ (lot_y * 0x119de1f3u));
      int h = 58 + int(key & 7u);
      unsigned material = Avenue;
      if (!ring_road && !arterial && !grand_avenue && !plaza && block) {
        const uint32_t block_key = mix(seed ^ (lot_x * 0x9e3779b9u) ^ (lot_y * 0x85ebca6bu));
        const int lx = x & 7, ly = y & 7;
        const bool footprint = lx >= 1 && lx <= 6 && ly >= 1 && ly <= 6;
        const bool tower = footprint && (block_key & 7u) >= 1u;
        if (tower) {
          const int floors = 7 + int((block_key >> 16) % 18u);
          h = 78 + floors * 6;
          if (radius2 < 28 * 28) h += 28;
          if (lx >= 2 && lx <= 5 && ly >= 2 && ly <= 5) h += 18;
          h += (int(worldNoise(seed ^ block_key, x, y, 8)) - 128) / 24;
          material = (radius2 < 15 * 15 && h > 205) ? Spire : Building;
        } else if (footprint) {
          h = 71 + int((block_key >> 4) & 23u);
          material = (block_key & 1u) ? Stone : Verdant;
        }
      }
      if (ring_road || arterial || grand_avenue) { h = 58 + int((key >> 8) & 3u); material = Avenue; }
      if (plaza) { h = 61 + int((key >> 6) & 1u); material = Sand; }
      if (radius2 < 4 * 4) { h = 236; material = Spire; }
      // Store the static lit-window decision in the existing 4-bit material
      // map. Projection no longer runs a 32-bit hash for every Building cell
      // sampled by every ray on every frame.
      if (material == Building && ((mix(uint32_t(x * 79 + y * 131)) >> 5) & 3u) != 0u)
        material = BuildingLit;
      height_[i] = uint8_t(clamp8(h));
      storeMaterial(unsigned(i), material);
    }
  }

  // Two canyon profiles descend over 96 cells and recover over the final 32.
  // The other worlds use the same continuous navigation coordinate but open
  // terrain, not canyon walls. Terrain and eye datum close at the map seam.
  int expeditionFloorCell(unsigned x) const {
    x &= 127u;
    if (preset_ >= 13) return wander::hidden_landscape::floor(preset_-3,x);
    if (preset_ == 4 || preset_ == 6)
      return x <= 96 ? 78 - int(x * 44u / 96u) : 34 + int((x - 96u) * 44u / 32u);
    if (preset_ == 9) return 34 + int(std::min(x,128u-x))/4;
    if (preset_ == 10) return 44 - std::abs(int(x)-64)/10;
    if (preset_ == 11) return 42 + sine(x*512u)/8192;
    if (preset_ == 12) return 50 + int(std::min(x,128u-x))/5;
    return preset_ == 8 ? 36 : 48;
  }

  int expeditionEye(int x_q8, float altitude) const {
    const unsigned x = unsigned(x_q8) & 32767u;
    const unsigned f = x & 255u;
    const int floor = (expeditionFloorCell(x >> 8) * int(256u - f) +
                       expeditionFloorCell((x >> 8) + 1u) * int(f)) / 256;
    const int margin = preset_ >= 13 ? 30 : preset_ >= 9 ? (preset_ == 10 ? 26 : 34) :
                       preset_ == 8 ? 48 : preset_ == 5 ? 34 :
                       preset_ == 7 ? 32 : preset_ == 3 ? 26 : 18;
    return floor + margin + int(unit(altitude) * 24.0f + 0.5f);
  }

  void buildRenaissance(uint32_t seed) {
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) {
      const unsigned i = unsigned(y * 128 + x);
      const int center = riftCenterCell(seed, unsigned(x));
      const int d = wrappedDistance(y, center);
      const int floor = expeditionFloorCell(unsigned(x));
      const int a = int(worldNoise(seed, x, y, 32));
      const int b = int(worldNoise(seed ^ 0x51ed270bu, x, y, 8));
      const int c = int(worldNoise(seed ^ 0x9e3779b9u, x, y, 4));
      const int taper = std::min(20, std::max(0, d - 5));
      const uint32_t key = mix(seed ^ unsigned(x / 8) * 0x9e3779b9u ^ unsigned(y / 8) * 0x85ebca6bu);
      int h = floor, m = Sand;
      switch (preset_) {
        case 3: { // Open water, eroded mineral islands and faceted crystal clusters.
          const int island = std::max(0, a - 120) + std::max(0, b - 155) / 2;
          const int shore = std::min(24, std::max(0, d - 5));
          const int relief = island * shore / 24;
          h = floor + relief / 2;
          m = relief < 12 ? River : relief < 25 ? WetBank : Stone;
          if (m == River) h = floor;
          const int lx = x & 7, ly = y & 7;
          const int facet = std::max(std::abs(lx - 3), std::abs(ly - 3));
          if (d > 9 && relief > 45 && facet < 3 && (key & 3u) != 0) {
            h += (3 - facet) * (12 + int(key & 7u)); m = Crystal;
          }
          break;
        }
        case 4: { // Basalt Cathedral: stepped nave walls and organ-pipe pillars.
          const int column = std::min(x & 7, 8 - (x & 7));
          h = floor + taper * 4 + b / 12;
          h = (h / 8) * 8;
          m = Stone;
          if (d > 9 && d < 36 && column >= 2 && (y & 7) >= 2 && (y & 7) <= 5) {
            h += 35 + int(key & 31u); m = Spire;
          }
          if (d < 9) { h = floor + b / 128; m = Avenue; }
          break;
        }
        case 5: { // Rolling mycelial hills with rounded fruiting bodies.
          const int ridge = 255 - std::abs(b * 2 - 255);
          const int lx = (x & 15) - 8, ly = (y & 15) - 8;
          const int cap = std::max(0, 49 - lx * lx - ly * ly);
          const uint32_t colony = mix(seed ^ unsigned(x / 16) * 0x9e3779b9u ^ unsigned(y / 16) * 0x85ebca6bu);
          const int fringe = std::min(16, std::max(0, d - 4));
          h = floor + a / 22 + b / 48 + cap * fringe * (2 + int(colony & 1u)) / 64;
          m = ridge > 225 ? Crystal : (b > 95 ? Verdant : Stone);
          if (cap > 25 && fringe > 8) m = Verdant;
          break;
        }
        case 6: { // Cloudfall Gorge: long downhill river and stratified walls.
          const int wall = std::min(8, std::max(0, d - 7) / 3);
          h = floor + wall * 14 + a / 16 + b / 24;
          m = (wall & 1) ? Sand : Stone;
          if (d < 6) { h = floor + b / 128; m = River; }
          else if (d < 9) { h = floor + 4 + b / 64; m = WetBank; }
          else if (wall > 4 && c > 215) m = Crystal;
          break;
        }
        case 7: { // Open boulevards and tiered buildings around civic squares.
          const int lx = x & 15, ly = y & 15;
          const uint32_t district = mix(seed ^ unsigned(x / 16) * 0x9e3779b9u ^ unsigned(y / 16) * 0x85ebca6bu);
          h = floor + 3; m = Avenue;
          if (d > 12 && lx >= 3 && lx <= 12 && ly >= 3 && ly <= 12 && (district & 7u) != 0) {
            h += 14 + int((district >> 8) & 47u);
            if (lx >= 5 && lx <= 10 && ly >= 5 && ly <= 10) h += 16;
            if ((district & 3u) == 0 && lx >= 6 && lx <= 9 && ly >= 6 && ly <= 9) h += 40;
            m = (district & 3u) == 0 ? Spire : Building;
          }
          break;
        }
        default: { // Wide periodic dune ridges, with no artificial trench.
          const int phase = sine(unsigned(y * 1536 + x * 512 + a * 48));
          const int ridge = (phase + 32768) / 2048;
          h = floor + ridge + b / 48;
          m = phase > 23000 && c > 180 ? Crystal : (phase > -12000 ? Sand : Stone);
          break;
        }
      }
      // Only the low canyon/water/urban routes need a flattened safety lane.
      // The rolling hills and dunes already have bounded near-route relief.
      if (d <= 4 && preset_ != 5 && preset_ != 8) {
        h = floor + b / 128;
        m = (preset_ == 3 || preset_ == 6) ? River :
            (preset_ == 4 || preset_ == 7) ? Avenue : Sand;
      }
      height_[i] = uint8_t(clamp8(h));
      storeMaterial(i, unsigned(m));
    }
  }


  // Solid heightfield landforms. These functions never imply unsupported
  // overhangs or bridges; every authored column is solid down to its base.
  void terrace(int cx,int side,int rx,int ry,int relief,unsigned material,bool rounded=false) {
    const int cy=routeCenterCell(unsigned(cx))+side;
    for(int dy=-ry;dy<=ry;++dy)for(int dx=-rx;dx<=rx;++dx) {
      const int x=(cx+dx)&127,y=(cy+dy)&127;
      if(wrappedDistance(y,routeCenterCell(unsigned(x)))<=4)continue;
      const int q=rounded?dx*dx*256/(rx*rx)+dy*dy*256/(ry*ry):
        std::max(std::abs(dx)*256/rx,std::abs(dy)*256/ry);
      if(q>256)continue;
      const int rise=rounded?relief*(320-q)/320:relief*(384-(q/64)*48)/384;
      const unsigned index=unsigned(y*128+x);
      height_[index]=uint8_t(std::clamp(expeditionFloorCell(unsigned(x))+rise,1,250));
      storeMaterial(index,material);
    }
  }
  void buildContinuation(uint32_t seed) {
    for(int y=0;y<128;++y)for(int x=0;x<128;++x) {
      const int center=routeCenterCell(unsigned(x)),d=wrappedDistance(y,center);
      const int floor=expeditionFloorCell(unsigned(x));
      const int noise=int(worldNoise(seed,x,y,32));
      const int detail=int(worldNoise(seed^0x61c88647u,x,y,8));
      int h=floor;unsigned material=Sand;
      switch(preset_) {
        case 9: { // Mineral shelves with open sightlines between distant pylons.
          const int tier=std::min(7,std::max(0,d-6)/6);
          h=floor+tier*7+noise/80;
          material=tier%3==0?Sand:Stone;
          if(d>22)h+=std::max(0,sine(unsigned(x*768+y*256))/3600);
          if(x>43&&x<58&&d<26){h=floor+std::max(0,d-7)/2;material=Sand;}
          break;
        }
        case 10: { // Cooling channels, retaining walls and separate factory yards.
          h=floor+std::min(30,std::max(0,d-8)*2)+noise/100;
          material=d>18?Stone:Avenue;
          if(d==5||d==6){h=floor-2;material=WetBank;}
          if(d>34)h+=detail/14;
          break;
        }
        case 11: { // Broad rooted crowns and terraces, not floating mushroom caps.
          const int fringe=std::min(20,std::max(0,d-5));
          h=floor+std::max(0,noise-76)*fringe/90+detail/90;
          material=d<7?Sand:Verdant;
          if(d>10&&(detail&31)<5)material=Stone;
          if(d==6){h=floor;material=WetBank;}
          break;
        }
        default: { // A breached crater rim surrounds the meridian instruments.
          const int dx=wrappedDistance(x,82),dy=wrappedDistance(y,64);
          const int radius=std::max(dx,dy)+std::min(dx,dy)/2;
          const int rim=std::max(0,10-std::abs(radius-27));
          h=floor+rim*4+noise/96;
          material=rim>4?Stone:Sand;
          if(radius<20){h=floor+2;material=Avenue;}
          if(d>36)h+=detail/20;
          break;
        }
      }
      // A nine-cell low corridor protects every legal side lane, including
      // steering transitions at curved centerlines. Landmarks sit beside it.
      if(d<=4){h=floor;material=preset_==11?Sand:Avenue;}
      const unsigned index=unsigned(y*128+x);
      height_[index]=uint8_t(std::clamp(h,1,250));storeMaterial(index,material);
    }
    switch(preset_) {
      case 9:
        terrace(33,-10,7,3,16,Sand);terrace(52,10,7,3,16,Sand);
        terrace(41,-24,3,3,85,Spire);terrace(60,26,3,3,110,Spire);
        terrace(76,-16,6,5,60,Stone);terrace(79,16,4,5,98,Spire);
        terrace(108,-14,3,3,72,Spire);
        break;
      case 10:
        terrace(34,-18,10,7,64,Building);terrace(54,20,9,8,90,Stone);
        terrace(77,-23,13,6,85,Building);terrace(105,14,7,6,124,Spire);
        for(int x=34;x<=58;x+=6)terrace(x,31,1,4,70,Building);
        for(int dy=-7;dy<=7;++dy)for(int dx=-8;dx<=8;++dx) {
          const int q=std::max(std::abs(dx)*256/8,std::abs(dy)*256/7);
          const int x=(64+dx)&127,y=(routeCenterCell(64)-18+dy)&127;
          const unsigned index=unsigned(y*128+x);
          height_[index]=uint8_t(expeditionFloorCell(unsigned(x))+(q>210?6:0));
          storeMaterial(index,q>210?Stone:WetBank);
        }
        break;
      case 11:
        terrace(37,-24,12,8,85,Verdant,true);terrace(51,24,10,10,76,Verdant,true);
        terrace(70,-27,13,9,106,Verdant,true);terrace(83,24,14,11,114,Verdant,true);
        terrace(100,-18,8,11,72,Verdant,true);
        break;
      default:
        terrace(92,-27,3,3,64,Spire);terrace(111,21,4,4,91,Spire);
        terrace(111,-26,7,5,39,Stone);terrace(74,-11,1,5,21,Spire);
        // A concave stepped observing bowl sits on solid terrain. Its sloped
        // floor and rim are real height cells, with no suspended dish surface.
        for(int dy=-12;dy<=12;++dy)for(int dx=-14;dx<=14;++dx) {
          const int q=dx*dx*256/(14*14)+dy*dy*256/(12*12);
          if(q>256)continue;
          const int x=(80+dx)&127,y=(routeCenterCell(80)+26+dy)&127;
          const unsigned index=unsigned(y*128+x);
          height_[index]=uint8_t(expeditionFloorCell(unsigned(x))+9+(q/32)*4);
          storeMaterial(index,q>195?Stone:Avenue);
        }
        break;
    }
  }

  void continuationProgress() {
    const unsigned regionIndex=preset_-3;
    const auto& region=wander::kRegions[regionIndex];
    const auto patch=[&](int xcell,int side,int radius,unsigned material) {
      const int cy=routeCenterCell(unsigned(xcell))+side;
      for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx) {
        const unsigned index=unsigned(((cy+dy)&127)*128+((xcell+dx)&127));
        storeMaterial(index,material);
      }
    };
    const auto routePatch=[&](int x,int side,unsigned material) {
      const unsigned index=unsigned(((routeCenterCell(unsigned(x))+side)&127)*128+x);
      // Water and low root conduits follow the ground; they must never paint
      // an adjacent console as a vertical waterfall or a luminous wall.
      if(height_[index]<=expeditionFloorCell(unsigned(x))+4)storeMaterial(index,material);
    };
    for(unsigned i=0;i<3;++i) {
      const int x=region.landmarks[i].xQ8/256;
      const unsigned material=(game_surveys_&(1u<<i))?Crystal:Stone;
      patch(x,-7,1,material);patch(x,7,1,material);
    }
    patch(region.beaconXQ8/256,-7,1,game_beacon_?Crystal:Spire);
    patch(region.beaconXQ8/256,7,1,game_beacon_?Crystal:Spire);
    patch(region.relicXQ8/256,region.relicLaneQ8<0?-7:7,1,game_relic_?Stone:Crystal);
    if(preset_==9||preset_==12) {
      const bool aligned=restoration_state_!=0;
      const int start=region.landmarks[0].xQ8/256;
      for(int x=start;x<=114;++x)
        for(int side:{-6,-5,-4,-3,3,4,5,6})routePatch(x,side,aligned?FlowChannel:Avenue);
      if(preset_==9)terrace(108,-14,3,3,72,aligned?Crystal:Stone);
      if(preset_==12)for(int dy=-12;dy<=12;++dy)for(int dx=-14;dx<=14;++dx) {
        const int q=dx*dx*256/(14*14)+dy*dy*256/(12*12);
        if(q<=195||q>256)continue;
        const int x=(80+dx)&127,y=(routeCenterCell(80)+26+dy)&127;
        storeMaterial(unsigned(y*128+x),aligned?FlowChannel:Stone);
      }
    } else if(preset_==10) {
      const unsigned intake=restoration_state_&3u,bypass=(restoration_state_>>2)&3u;
      for(int x=33;x<=114;++x) {
        for(int side:{-6,-5,-4,-3,3,4,5,6}) {
          const bool supply=side<0?x<65:x<49;
          const bool flowing=supply?intake!=0:(intake==2&&bypass==1);
          routePatch(x,side,flowing?FlowChannel:WetBank);
        }
      }
      for(int dy=-5;dy<=5;++dy)for(int dx=-6;dx<=6;++dx) {
        const int x=(64+dx)&127,y=(routeCenterCell(64)-18+dy)&127;
        storeMaterial(unsigned(y*128+x),intake?FlowChannel:WetBank);
      }
      // Only the tested, persisted gauge state lights the kiln. Moving water
      // itself is presentation and cannot award any campaign state.
      terrace(105,14,3,3,125,(game_surveys_&4u)?Crystal:Spire);
    } else {
      constexpr int beds[3][2]={{85,-6},{88,6},{92,-6}};
      // Three separate root branches answer the three persistent notes. Their
      // beds stand ahead of the resonator, so each response is visible on exit.
      for(int x=75;x<=112;++x)for(int side:{-6,-5,-4,-3,3,4,5,6})routePatch(x,side,WetBank);
      for(unsigned i=0;i<3;++i) {
        const bool alive=restoration_state_>i;
        terrace(beds[i][0],beds[i][1],2,2,alive?18:7,alive?Verdant:WetBank,true);
        patch(beds[i][0],beds[i][1],0,alive?Verdant:WetBank);
        if(alive)for(int x=75;x<=beds[i][0]+20;++x)for(int offset=0;offset<4;++offset) {
          const int side=beds[i][1]<0?-3-offset:3+offset;
          routePatch(x,side,RootChannel);
        }
        // Low, interlaced garden bands answer each recovered note. The far
        // plots are visible above the exploration HUD from the resonator;
        // their roots cross the existing walkable soil without raising it.
        for(int x=101+int(i)*5;x<=105+int(i)*5;++x)
          for(int side=-3;side<=3;++side)
            routePatch(x,side,alive?((x+side)&3?RootChannel:Verdant):WetBank);
      }
    }
    max_height_=*std::max_element(height_,height_+16384);
  }

  void updateRenaissance(float altitude, float travel) {
    const int speed = 9 + int(unit(travel) * 12.0f + 0.5f);
    const int next_x = (camera_x_ + speed) & 32767;
    const int next_y = routeCenterQ8( next_x);
    const int target_eye = expeditionEye(next_x, altitude);
    const int eye = std::max(camera_eye_ - 2, std::min(camera_eye_ + 2, target_eye));
    if (!blocksCamera(next_x, next_y, eye)) {
      camera_x_ = next_x; camera_y_ = next_y;
      camera_eye_ = eye;
      turnToward(routeTangent( camera_x_));
    }
  }

  int cameraEye(float altitude) const {
    if (preset_ >= 3) return camera_eye_;
    if (preset_ == 2) {
      // The city roads top out around 61 world units. Keep the default view
      // about one-and-a-half building floors above them instead of several
      // floors up, while retaining a useful (but bounded) altitude control.
      return 66 + int(altitude * 18.0f + 0.5f);
    }
    if (preset_ == 0 && camera_eye_ > 0) return camera_eye_;
    if (preset_ == 1) {
      // Keep the eye above the River height range (46..58) at Y=0 while
      // retaining an overall low canyon camera. The old 56..112 range could
      // place the eye below the animated water surface and fill the view.
      return 64 + int(altitude * 48.0f + 0.5f);
    }
    return camera_datum_ + 10 + int(altitude * 56.0f + 0.5f);
  }

  template<int Focal, bool Enhanced>
  void projectColumns(float altitude, unsigned work_begin, unsigned work_end, bool interleave) {
    const int dir_x = sine(angle_ + 16384u), dir_y = sine(angle_);
    const int eye = cameraEye(altitude);
    const int horizon = horizon_override_ >= 0
      ? horizon_override_ : horizon_base_ + sine(angle_ * 2u) / 11000;
    const int fog_target = Enhanced ? (preset_ == 4 || preset_ == 7 ? 48 : 68)
                                    : preset_ == 0 ? 40 : preset_ == 1 ? 48 : 34;
    const int sun_dx = Enhanced ? sine(frame_ * 17u) / 8192 : 0;
    const int sun_dy = Enhanced ? sine(frame_ * 17u + 16384u) / 8192 : 0;
    const int height_budget = (int(max_height_) - eye) * Focal;
    for (unsigned work = work_begin; work < work_end; ++work) {
      const int x = int(voxelColumn(work, interleave,
#if !defined(ARDUINO)
                                    grouped_columns_
#else
                                    false
#endif
                                    ));
      const int ray_x = (dir_x - dir_y * (x - kWidth / 2) / 190) / 128;
      const int ray_y = (dir_y + dir_x * (x - kWidth / 2) / 190) / 128;
      int sample_x = camera_x_ + ray_x * 2;
      int sample_y = camera_y_ + ray_y * 2;
      int ceiling = kHeight;
      int last_depth = 168;
      for (int z = 2; z <= last_depth && ceiling > 0; ++z) {
        const int wx = (sample_x >> 8) & 127;
        const int wy = (sample_y >> 8) & 127;
        sample_x += ray_x;
        sample_y += ray_y;
        const int map_i = wy * 128 + wx;
        const int h = height_[map_i];
        const int numerator = (eye - h) * Focal;
        if (!voxelVisible(numerator, z, ceiling - horizon)) continue;
        const unsigned material = loadMaterial(unsigned(map_i));
        if (material == Air) continue;
        const int top = std::max(0, horizon + divideByDepth(numerator, unsigned(z)));
        if (top >= ceiling) continue;
        const int fog_mix = std::min(224, std::max(0, z - 52) * 3);
        if(preset_>=9&&(material==FlowChannel||material==RootChannel)) {
          // Low-amplitude supply ripples use the effective ambient frame.
          // Calm and a live frame zero must share identical pixels because
          // the completed-image key uses that same effective frame value.
          // Raised gate indicators retain a steady, legible material.
          const int ripple=preset_>=17&&material==FlowChannel&&frame_!=0&&h<=expeditionFloorCell(unsigned(wx))+5
            ? sine(frame_*96u+unsigned(wx*1024+wy*2048))/24576 : 0;
          const unsigned color=(material==RootChannel?240u:248u)+unsigned(std::clamp(7-z/16+ripple,1,6));
          const bool raisedRim=preset_==12&&h>expeditionFloorCell(unsigned(wx))+4;
          for(int y=ceiling-1;y>top;--y)image_[y*kWidth+x]=uint8_t(raisedRim?129:color);
          image_[top*kWidth+x]=uint8_t(std::min(color+1u,255u));
          ceiling=top;last_depth=voxelLastDepth(last_depth,ceiling-horizon,height_budget);continue;
        }
        if(preset_==18&&material==15u) {
          const unsigned color=224u+unsigned(std::clamp(12-z/12,2,12));
          for(int y=ceiling-1;y>top;--y)image_[y*kWidth+x]=uint8_t(color);
          image_[top*kWidth+x]=uint8_t(color+2u);ceiling=top;
          last_depth=voxelLastDepth(last_depth,ceiling-horizon,height_budget);continue;
        }
        const int colorLimit=preset_>=9?239:255;
        int base = materialBase(material);
        // Rainward masonry uses the cooler low palette band; rooted crowns
        // retain the green band. Older scenes keep their exact color mapping.
        if(preset_>=17&&(material==Building||material==BuildingLit))base=78;
        if(preset_==18&&(material==Stone||material==14u))base=65;
        if constexpr (Enhanced) {
          if (preset_ == 3 && material == River) base = 104;
          if (preset_ == 3 && material == Crystal) base = 218;
          if (preset_ == 5 && material == Crystal) base = 208 + sine(frame_ * 73u + unsigned(wx * 1300 + wy * 1900)) / 4096;
          if (preset_ == 8 && material == Sand) base = 111 + sine(frame_ * 41u + unsigned(wx * 512 + wy * 1024)) / 2048;
        }
        const int light_dx = h - height_[wy * 128 + ((wx + 1) & 127)];
        const int light_dy = h - height_[((wy + 1) & 127) * 128 + wx];
        const int light = std::max(0, std::min(38, 15 + light_dx * 2 - light_dy * 2 +
          (light_dx * sun_dx + light_dy * sun_dy) / 4));
        const int river_ripple = material == River
          ? sine(uint32_t(wx * 3100 + wy * 870) + (frame_ >> 2) * 29u) / 5000 : 0;
        const bool building = material == Building || material == BuildingLit;
        const int window_col = building ? (wx * 5 + wy * 11) & 7 : 0;
        const bool windows_lit = material == BuildingLit;
        const int main_avenue_offset = preset_ == 2 && material == Avenue
          ? wrappedDistance(wy, 64) : 99;
        const bool strata = (preset_ == 1 || (Enhanced && preset_ != 8)) &&
                            (material == Sand || material == Stone || material == WetBank);
        const bool needs_elevation = building || material == Spire || strata;
        if (!needs_elevation) {
          int body = base + light;
          if (material == River) body += river_ripple;
          int edge = body;
          if (material == Avenue && main_avenue_offset == 3) edge += 12;
          else if (material == Avenue && main_avenue_offset == 0 && (wx & 7) < 4) edge += 7;
          if (fog_mix) { body = voxelFog(body, fog_target, fog_mix); edge = voxelFog(edge, fog_target, fog_mix); }
          body = std::max(1, std::min(colorLimit, body));
          edge = std::max(1, std::min(colorLimit, edge + 14));
          for (int y = ceiling - 1; y > top; --y)
            image_[y * kWidth + x] = uint8_t(body);
          image_[top * kWidth + x] = uint8_t(edge);
          ceiling = top;
          last_depth = voxelLastDepth(last_depth, ceiling - horizon, height_budget);
          continue;
        }
        // Fog is a function of the small discrete material-shade set, not y.
        // Retain the original signed rounding, and add the silhouette edge
        // after fog, exactly as in the reference path.
        const int flat = base + light - (strata && material == WetBank ? 7 : 0);
        if (strata && ceiling - top <= 3) {
          // Most distant strata spans are only one or two pixels. Computing
          // four fogged shades up front is wasted work for those spans.
          for (int y = ceiling - 1; y >= top; --y) {
            const int elevation = eye - (y - horizon) * z / Focal;
            int color = flat;
            if (((elevation + wx * 3 + wy) & 15) < 2) color -= 20;
            if ((elevation & 31) < 2) color += 10;
            color = voxelFog(color, fog_target, fog_mix) + (y == top ? 14 : 0);
            image_[y * kWidth + x] = uint8_t(std::max(1, std::min(colorLimit, color)));
          }
          ceiling = top;
          last_depth = voxelLastDepth(last_depth, ceiling - horizon, height_budget);
          continue;
        }
        const int plain = voxelFog(flat, fog_target, fog_mix);
        if (strata) {
          const int dark = voxelFog(flat - 20, fog_target, fog_mix);
          const int bright = voxelFog(flat + 10, fog_target, fog_mix);
          const int both = voxelFog(flat - 10, fog_target, fog_mix);
          for (int y = ceiling - 1; y >= top; --y) {
            const int delta = (y - horizon) * z;
            const int elevation = eye - delta / Focal;
            const bool a = ((elevation + wx * 3 + wy) & 15) < 2;
            const bool b = (elevation & 31) < 2;
            const int color = a ? (b ? both : dark) : (b ? bright : plain);
            image_[y * kWidth + x] = uint8_t(std::max(1, std::min(colorLimit, color + (y == top ? 14 : 0))));
          }
        } else {
          const int accent = voxelFog(building ? 219 + int((wx + wy) & 7) : flat + 22,
                                      fog_target, fog_mix);
          const bool has_windows = building && window_col < 5 && windows_lit;
          for (int y = ceiling - 1; y >= top; --y) {
            const int delta = (y - horizon) * z;
            const int elevation = eye - delta / Focal;
            const bool mark = building
              ? has_windows && ((elevation + int((wx * 7 + wy * 3) & 3)) & 7) < 2 && elevation < h - 9
              : ((elevation + wx + wy) & 7) < 2;
            const int color = mark ? accent : plain;
            image_[y * kWidth + x] = uint8_t(std::max(1, std::min(colorLimit, color + (y == top ? 14 : 0))));
          }
        }
        ceiling = top;
        last_depth = voxelLastDepth(last_depth, ceiling - horizon, height_budget);
      }
    }
  }

  void projectRange(float altitude, unsigned begin, unsigned end, bool interleave) {
    if (preset_ < 3) projectColumns<40, false>(altitude, begin, end, interleave);
    else if (preset_ == 4 || preset_ == 6) projectColumns<100, true>(altitude, begin, end, interleave);
    else projectColumns<64, true>(altitude, begin, end, interleave);
  }

  void project(float altitude, ComputeExecutor* compute = nullptr) {
    // General scene updates may also replace this buffer. A Game key becomes
    // valid only after the complete sequential/joined projection returns.
    prepared_valid_=false;
    std::fill(image_, image_ + kWidth * kHeight, uint8_t(0));
    if (!compute) {
      projectRange(altitude, 0, kWidth, false);
      return;
    }
    struct ProjectionJob { Worlds* world; float altitude; } job{this, altitude};
    // Each worker owns disjoint x columns and writes only those image pixels.
    // forRows is a synchronous barrier, so camera/maps remain immutable until
    // the complete projection is ready for display.
    compute->forRows(kWidth, [](void* context, unsigned begin, unsigned end) {
      auto& work = *static_cast<ProjectionJob*>(context);
      work.world->projectRange(work.altitude, begin, end, true);
    }, &job);
  }

  bool blocksCamera(int x, int y, int eye) const {
    const int wx = (x >> 8) & 127, wy = (y >> 8) & 127;
    const unsigned index = unsigned(wy * 128 + wx);
    const unsigned material = loadMaterial(index);
    const int height = height_[index];
    if (preset_ == 2) {
      const auto solid = [](unsigned value) {
        return value == Building || value == BuildingLit || value == Spire || value == Stone || value == Verdant;
      };
      if (solid(material) && height >= eye - 8) return true;
      if (material == Avenue || material == Sand) {
        // Keep two cells from high lot walls. One cell still rendered as a
        // giant near-field slab, while the avenues have enough width for a
        // protected center lane.
        for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) {
          if (!dx && !dy) continue;
          const int nx = (wx + dx) & 127, ny = (wy + dy) & 127;
          const unsigned ni = unsigned(ny * 128 + nx);
          if (solid(loadMaterial(ni)) && height_[ni] >= eye - 8) return true;
        }
      }
      return false;
    }
    if (material == Air || (preset_ == 1 && (material == River || material == WetBank))) return false;
    return height >= eye - 8;
  }

  void turnToward(uint32_t target_angle) {
    int delta = int((target_angle - angle_) & 65535u);
    if (delta > 32767) delta -= 65536;
    const int turn = std::max(-512, std::min(512, delta));
    angle_ += uint32_t(turn);
  }

  void updateRift(float altitude, float steering) {
    // X is forward speed here. The river center is interpolated in Q8, so the
    // camera follows bends and the map seam without stepping between lanes.
    const unsigned speed = 16u + unsigned(steering * 16.0f + 0.5f);
    const int next_x = (camera_x_ + int(speed)) & 32767;
    const int next_y = routeCenterQ8( next_x);
    const int eye = cameraEye(altitude);
    if (!blocksCamera(next_x, next_y, eye)) {
      camera_x_ = next_x;
      camera_y_ = next_y;
      turnToward(routeTangent( camera_x_));
    }
  }

  void updateCloudsea(float altitude, float steering) {
    const int requested_eye = camera_datum_ + 10 + int(altitude * 56.0f + 0.5f);
    if (camera_eye_ < requested_eye) {
      // Move altitude gradually. This avoids an abrupt viewpoint jump when an
      // external control changes Y while the camera is beside an island.
      camera_eye_ = std::min(requested_eye, camera_eye_ + 2);
    } else if (camera_eye_ > requested_eye) {
      const int lower_eye = std::max(requested_eye, camera_eye_ - 2);
      // Do not lower the eye into terrain. The camera keeps its current safe
      // height while it steers back into open air, then descends smoothly.
      if (!blocksCamera(camera_x_, camera_y_, lower_eye)) camera_eye_ = lower_eye;
    }

    angle_ += uint32_t(int((steering - 0.5f) * 420.0f) + 11);
    const int dx = sine(angle_ + 16384u) / 1000;
    const int dy = sine(angle_) / 1000;
    const int next_x = (camera_x_ + dx) & 32767;
    const int next_y = (camera_y_ + dy) & 32767;
    const int eye = cameraEye(altitude);
    if (!blocksCamera(next_x, next_y, eye)) {
      camera_x_ = next_x;
      camera_y_ = next_y;
      return;
    }

    // Preserve the original axis-slide preference when one axis is clear.
    const bool x_clear = !blocksCamera(next_x, camera_y_, eye);
    const bool y_clear = !blocksCamera(camera_x_, next_y, eye);
    if (x_clear && (!y_clear || std::abs(dx) >= std::abs(dy))) {
      camera_x_ = next_x;
      turnToward(dx >= 0 ? 0u : 32768u);
      return;
    }
    if (y_clear) {
      camera_y_ = next_y;
      turnToward(dy >= 0 ? 16384u : 49152u);
      return;
    }

    // Both component probes are blocked. Try one normal-sized step in the
    // eight compass directions, starting nearest the current heading. Every
    // recovery displacement is at most 32 Q8 units, so this cannot teleport.
    static constexpr int8_t dx8[8] = {32, 23, 0, -23, -32, -23, 0, 23};
    static constexpr int8_t dy8[8] = {0, 23, 32, 23, 0, -23, -32, -23};
    const unsigned first = ((angle_ + 4096u) >> 13) & 7u;
    for (unsigned n = 0; n < 8; ++n) {
      const unsigned direction = (first + n) & 7u;
      const int candidate_x = (camera_x_ + dx8[direction]) & 32767;
      const int candidate_y = (camera_y_ + dy8[direction]) & 32767;
      if (blocksCamera(candidate_x, candidate_y, eye)) continue;
      camera_x_ = candidate_x;
      camera_y_ = candidate_y;
      turnToward(direction * 8192u);
      return;
    }
    // A safe current point always has a same-cell escape direction. If a map
    // invariant is violated and all probes fail, stay in place and scan the
    // next heading sector on the following update.
    turnToward((first + 1u) * 8192u);
  }

 public:
  explicit Worlds(unsigned family = 0, bool grouped_columns = false) : family_(family)
#if !defined(ARDUINO)
      , grouped_columns_(grouped_columns)
#endif
  { (void)grouped_columns; }
#if !defined(ARDUINO)
  bool terrainCell(unsigned x,unsigned y,uint8_t& height,uint8_t& material) const {
    if(x>=128||y>=128)return false;
    height=height_[y*128+x];material=uint8_t(loadMaterial(y*128+x));return true;
  }
  int routeCenterYQ8(int xQ8) const {return routeCenterQ8(xQ8);}
  void routeAudit(VoxelRouteAudit& out) const {
    out = {camera_x_, camera_y_, camera_eye_, angle_, frame_};
  }
#endif
  void gameStart(int x,int lane,bool freeWalk) {
    camera_x_=std::clamp(x,wander::kRouteStartQ8,wander::kRouteEndQ8);
    const int limit=freeWalk?wander::kFreeLaneQ8:wander::kMaxLaneQ8;
    travel_lane_=std::clamp(lane,-limit,limit);
    camera_y_=routeCenterQ8(camera_x_)+travel_lane_;
    camera_eye_=expeditionEye(camera_x_,0.5f);
    if(blocksCamera(camera_x_,camera_y_,camera_eye_)) {
      travel_lane_=0;camera_y_=routeCenterQ8(camera_x_);
    }
    angle_=routeTangent(camera_x_);travel_yaw_=0;
    // Authored structures stand beside the continuous safe trail. The six
    // original landscapes remain the terrain; landmarks are real height cells.
    const auto pillar=[&](int xcell,int side,int height,unsigned material) {
      const int cy=routeCenterCell(unsigned(xcell));
      for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy) {
        const unsigned i=unsigned(((cy+side+dy)&127)*128+((xcell+dx)&127));
        height_[i]=uint8_t(std::min(250,expeditionFloorCell(unsigned(xcell))+height-std::abs(dx)*3-std::abs(dy)*3));
        storeMaterial(i,material);
      }
    };
    const auto& region=wander::kRegions[preset_-3];
    if(preset_<9) {
      for(int i=0;i<3;++i) {
        const int xcell=region.landmarks[i].xQ8/256;
        pillar(xcell,-7,46+i*5,i==1?Spire:Crystal);
        pillar(xcell,7,38+i*5,i==1?Spire:Crystal);
      }
      pillar(24,-8,24,Building);pillar(24,8,20,Building);
      const int beacon=region.beaconXQ8/256;
      pillar(beacon,-7,70,Spire);pillar(beacon,7,70,Spire);
      pillar(region.relicXQ8/256,region.relicLaneQ8<0?-7:7,24,Crystal);
    } else {
      // Low, asymmetric consoles preserve sightlines across the new landforms.
      // They are solid terrain beside the usable corridor, not billboard props.
      for(unsigned i=0;i<3;++i) {
        const auto& site=region.landmarks[i];const int xcell=site.xQ8/256;
        const int side=site.laneQ8<0?-7:7;
        pillar(xcell,side,i==2?26:18,Stone);
        pillar(xcell,-side,8,Stone);
      }
      pillar(24,-8,12,Building);pillar(24,8,9,Building);
      const int beacon=region.beaconXQ8/256;
      pillar(beacon,-7,42,Spire);pillar(beacon,7,30,Spire);
      pillar(region.relicXQ8/256,region.relicLaneQ8<0?-7:7,12,Crystal);
    }
    max_height_=*std::max_element(height_,height_+16384);
    project(0.5f);
  }
  void gameHiddenStart(int x,unsigned edge,int lateral) {
    const unsigned region=preset_-3;
    route_edge_=uint8_t(edge);travel_lane_=lateral;travel_yaw_=0;
    const auto point=wander::routeSample(region,edge,x,lateral);
    camera_x_=point.xQ8;camera_y_=point.yQ8;angle_=point.heading;
    camera_eye_=expeditionEye(camera_x_,0.5f);
    project(0.5f);
  }
  wander::RoutePosition gameRoutePosition() const {
    return {int16_t(camera_x_),int16_t(travel_lane_),route_edge_};
  }
  void gameYaw(int steer,unsigned sensitivity,int drag,bool retain,int limit) {
    const int turn=48+int(sensitivity)*24;
    if(retain) {
      const int gain=32+int(sensitivity)*12;
      travel_yaw_=std::clamp(travel_yaw_+std::clamp(steer,-1,1)*turn+
                            std::clamp(drag,-160,160)*gain,-limit,limit);
    } else if(steer)travel_yaw_=std::clamp(travel_yaw_+std::clamp(steer,-1,1)*turn,-limit,limit);
    else travel_yaw_+=std::clamp(-travel_yaw_,-110,110);
  }
  static int courseComponent(int stride,int phase) {
    const int q=stride*sine(uint32_t(phase));
    return (q+(q<0?-16384:16384))/32768;
  }
  bool gameHiddenTick(int steer,int direction,unsigned speed,unsigned sensitivity,bool retain,int drag) {
    const unsigned region=preset_-3;
    sensitivity=std::clamp(sensitivity,1u,5u);
    gameYaw(steer,sensitivity,drag,retain,4800);
    const int stride=speed==0?10:speed==2?23:16;
    const int strideSigned=std::clamp(direction,-1,1)*stride;
    const int delta=retain?courseComponent(strideSigned,travel_yaw_+16384):strideSigned;
    const int lateral=retain?courseComponent(strideSigned,travel_yaw_):strideSigned*sine(uint32_t(travel_yaw_))/32768;
    auto position=gameRoutePosition();
    position.lateralQ8=int16_t(std::clamp(int(position.lateralQ8)+lateral,
      -wander::kRouteLateralLimitQ8,wander::kRouteLateralLimitQ8));
    const int branch=retain&&steer==0?(travel_yaw_>2048?1:travel_yaw_<-2048?-1:0):steer;
    const auto step=wander::stepRoute(region,position,delta,branch,hidden_open_edges_);
    const auto point=wander::routeSample(region,step.position.edge,step.position.xQ8,step.position.lateralQ8);
    const int eye=std::clamp(expeditionEye(point.xQ8,0.5f),camera_eye_-2,camera_eye_+2);
    bool blocked=step.blocked;
    if(!blocksCamera(point.xQ8,point.yQ8,eye)) {
      camera_x_=point.xQ8;camera_y_=point.yQ8;camera_eye_=eye;
      travel_lane_=step.position.lateralQ8;route_edge_=step.position.edge;
    } else blocked=direction!=0;
    turnToward(uint32_t(point.heading)+uint32_t(travel_yaw_));
    ++frame_;return blocked;
  }
  bool gameFreeStep(int turn,int throttle,unsigned pace,unsigned sensitivity,int& velocity,int& remainder) {
    // Roofed Atlas deflection model: hold a horizontal offset to rotate.
    // Angle is world-relative and wraps naturally; terrain never recentres it.
    constexpr int TurnAtDefault=287; // 1.65 rad/s at 60 Hz
    const int gain=TurnAtDefault+(int(std::clamp(sensitivity,1u,5u))-2)*49;
    angle_+=uint32_t(std::clamp(turn,-64,64)*gain/64);
    const int target=(pace==0?16:pace==2?34:24)*8*std::clamp(throttle,-100,100)/100;
    velocity+=std::clamp(target-velocity,-16,16);
    const int pulse=velocity+remainder;
    const int stride=pulse/8;
    remainder=pulse-stride*8;
    if(!stride){++frame_;return false;}
    const int dx=courseComponent(stride,int((angle_+16384u)&65535u));
    const int dy=courseComponent(stride,int(angle_&65535u));
    const auto clear=[this](int x,int y,int eye) {
      constexpr int r=48; // Q8 body radius; never cross the periodic map seam.
      if(x<wander::kRouteStartQ8||x>wander::kRouteEndQ8||y<r||y>32767-r||
         std::abs(y-routeCenterQ8(x))>wander::kFreeLaneQ8)return false;
      return !blocksCamera(x,y,eye)&&!blocksCamera(x+r,y,eye)&&!blocksCamera(x-r,y,eye)&&
             !blocksCamera(x,y+r,eye)&&!blocksCamera(x,y-r,eye);
    };
    const int oldX=camera_x_,oldY=camera_y_;
    const int x=oldX+dx,y=oldY+dy;
    const int eye=std::clamp(expeditionEye(x,0.5f),camera_eye_-2,camera_eye_+2);
    if(clear(x,y,eye)){camera_x_=x;camera_y_=y;camera_eye_=eye;}
    else if(dx&&clear(x,oldY,eye)){camera_x_=x;camera_eye_=eye;}
    else if(dy&&clear(oldX,y,camera_eye_)){camera_y_=y;}
    const bool blocked=oldX==camera_x_&&oldY==camera_y_;
    if(blocked)velocity=remainder=0;
    travel_lane_=camera_y_-routeCenterQ8(camera_x_);
    ++frame_;return blocked;
  }
  int gameObjectiveBearing(int x,int lane) const{
    const int dx=x-camera_x_,dy=routeCenterQ8(x)+lane-camera_y_;
    const int h=int(angle_&65535u);
    // Same camera-space basis as gamePoint. An explicit rear cone keeps
    // the arrow from swapping sides with one noisy sample near straight back.
    const int64_t f=int64_t(dx)*sine(h+16384)+int64_t(dy)*sine(h);
    const int64_t r=int64_t(dy)*sine(h+16384)-int64_t(dx)*sine(h);
    const int64_t side=r<0?-r:r;
    if(dx*dx+dy*dy<=256*256|| (f>0&&side*2<=f))return 0;
    if(f<0&&side*2<=-f)return 2;
    return r<0?-1:1;
  }
  int gameObjectiveRange(int x,int lane) const{
    const int a=std::abs(x-camera_x_);
    const int b=std::abs(routeCenterQ8(x)+lane-camera_y_);
    return (std::max(a,b)+3*std::min(a,b)/8+128)/256;
  }
  int gameViewEye(bool low) const{
    if(!low)return camera_eye_;
    const unsigned index=unsigned(((camera_y_>>8)&127)*128+((camera_x_>>8)&127));
    // Lower only the view, not the collision/step-height authority.
    // Never raise it above the old eye even when brushing a tall cell.
    return std::min(camera_eye_,std::max(camera_eye_-14,int(height_[index])+6));
  }
  bool gameTick(int steer,int direction,unsigned speed,unsigned sensitivity,bool retain,int drag) {
    if(preset_>=13)return gameHiddenTick(steer,direction,speed,sensitivity,retain,drag);
    sensitivity=std::clamp(sensitivity,1u,5u);
    gameYaw(steer,sensitivity,drag,retain,6400);
    const int stride=speed==0?10:speed==2?23:16;
    const int strideSigned=std::clamp(direction,-1,1)*stride;
    const int delta=retain?courseComponent(strideSigned,travel_yaw_+16384):strideSigned;
    const int x=std::clamp(camera_x_+delta,wander::kRouteStartQ8,wander::kRouteEndQ8);
    const int lateral=retain?courseComponent(strideSigned,travel_yaw_):strideSigned*sine(uint32_t(travel_yaw_))/32768;
    const int lane=std::clamp(travel_lane_+lateral,
                              -wander::kMaxLaneQ8,wander::kMaxLaneQ8);
    const int y=routeCenterQ8(x)+lane;
    const int eye=std::clamp(expeditionEye(x,0.5f),camera_eye_-2,camera_eye_+2);
    bool blocked=direction && x==camera_x_;
    if(!blocksCamera(x,y,eye)) {
      camera_x_=x;camera_y_=y;camera_eye_=eye;travel_lane_=lane;
    } else if(!blocksCamera(x,routeCenterQ8(x)+travel_lane_,eye)) {
      camera_x_=x;camera_y_=routeCenterQ8(x)+travel_lane_;camera_eye_=eye;
    } else blocked=direction!=0;
    turnToward(routeTangent(camera_x_)+uint32_t(travel_yaw_));
    ++frame_;return blocked;
  }
  void gameProject(ComputeExecutor* compute,bool calm,bool low) {
    const int viewEye=gameViewEye(low);
    // Calm mode freezes ambient shimmer and horizon drift without slowing
    // controls. It deliberately leaves camera translation smooth and unbobbed.
    game_calm_=calm;
    const uint32_t ambient=calm?0:frame_;
    if(prepared_valid_&&prepared_x_==camera_x_&&prepared_y_==camera_y_&&
       prepared_eye_==viewEye&&prepared_horizon_==horizon_base_&&
       prepared_angle_==angle_&&prepared_ambient_==ambient)return;
    const auto saved=frame_;
    const int collisionEye=camera_eye_;camera_eye_=viewEye;
    if(calm)frame_=0;
    horizon_override_=horizon_base_;
    project(0.5f,compute);
    frame_=saved;camera_eye_=collisionEye;
    prepared_x_=camera_x_;prepared_y_=camera_y_;
    prepared_eye_=int16_t(viewEye);prepared_horizon_=int16_t(horizon_base_);
    prepared_angle_=angle_;prepared_ambient_=ambient;prepared_valid_=true;
  }
  wander::WorldPose gamePose() const {
    return {camera_x_,preset_>=13?camera_y_-64*256:travel_lane_,camera_eye_,uint16_t(angle_)};
  }
  wander::ProjectedPoint gamePoint(int x,int lane,int elevation,bool low) const {
    const int viewEye=gameViewEye(low);
    const int y=(preset_>=13?64*256:routeCenterQ8(x))+lane;
    const int dx=x-camera_x_,dy=y-camera_y_;
    const int co=sine(angle_+16384u),si=sine(angle_);
    const int forward=int((int64_t(dx)*co+int64_t(dy)*si)/32768);
    const int side=int((-int64_t(dx)*si+int64_t(dy)*co)/32768);
    if(forward<256)return {};
    const int depth=forward/256;
    const int focal=preset_==4||preset_==6?100:64;
    const int ground=height_[((y>>8)&127)*128+((x>>8)&127)];
    // Test the actual heightfield along the line of sight. The marker's base
    // follows rolling dunes/hills rather than their nominal route datum, and
    // a nearer ridge must hide it. This runs once per marker per frame.
    const int targetHeight=ground+elevation;
    for(int step=1;step<depth;++step) {
      const int sx=camera_x_+dx*step/depth,sy=camera_y_+dy*step/depth;
      const int sight=viewEye+(targetHeight-viewEye)*step/depth;
      if(height_[((sy>>8)&127)*128+((sx>>8)&127)]>=sight)return {};
    }
    const int screenx=160+side*190/forward;
    const int screeny=horizon_base_+(viewEye-ground-elevation)*focal/depth;
    return {screenx,screeny,depth,screenx>-30&&screenx<350&&screeny>-40&&screeny<230&&depth<100};
  }
  void gameProgress(uint8_t surveys,bool beacon,bool relic) {
    if(surveys==game_surveys_&&beacon==game_beacon_&&relic==game_relic_)return;
    prepared_valid_=false;
    if(preset_>=13) {game_surveys_=surveys;game_beacon_=beacon;game_relic_=relic;return;}
    if(preset_>=9) {
      game_surveys_=surveys;game_beacon_=beacon;game_relic_=relic;
      continuationProgress();return;
    }
    const auto& region=wander::kRegions[preset_-3];
    const auto repaint=[&](int xcell,int side,unsigned material) {
      const int cy=routeCenterCell(unsigned(xcell));
      for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)
        storeMaterial(unsigned(((cy+side+dy)&127)*128+((xcell+dx)&127)),material);
    };
    for(unsigned i=0;i<3;++i) {
      const unsigned m=(surveys&(1u<<i))?Crystal:Stone;
      const int x=region.landmarks[i].xQ8/256;
      repaint(x,-7,m);repaint(x,7,m);
    }
    repaint(region.beaconXQ8/256,-7,beacon?Crystal:Spire);
    repaint(region.beaconXQ8/256,7,beacon?Crystal:Spire);
    repaint(region.relicXQ8/256,region.relicLaneQ8<0?-7:7,relic?Stone:Crystal);
    game_surveys_=surveys;game_beacon_=beacon;game_relic_=relic;
  }
  void gameRestoration(uint8_t kind,uint8_t state) {
    if(preset_<9||preset_>=13||kind!=preset_-8)return;
    if((kind==1||kind==4)&&state>1)return;
    if(kind==3&&state>3)return;
    if(kind==2&&((state&0xf0u)||(state&3u)>2||((state>>2)&3u)>2))return;
    if(restoration_kind_==kind&&restoration_state_==state)return;
    prepared_valid_=false;
    restoration_kind_=kind;restoration_state_=state;continuationProgress();
  }
  void gameHiddenState(uint16_t openEdges,uint8_t visualState,uint16_t foundMask) {
    if(preset_<13)return;
    const unsigned region=preset_-3;
    openEdges &= wander::allRouteEdges(region);
    if(hidden_open_edges_==openEdges&&hidden_visual_state_==visualState&&hidden_found_mask_==foundMask)return;
    prepared_valid_=false;
    hidden_open_edges_=openEdges;hidden_visual_state_=visualState;hidden_found_mask_=foundMask;
    wander::hidden_landscape::update(region,height_,material_,openEdges,visualState,foundMask);
    max_height_=*std::max_element(height_,height_+16384);
  }
  const SceneInfo& info() const override {
    return kInfo[family_ == 1 ? RenaissanceIndex : family_ == 2 ? ExpeditionIndex : WorldsIndex];
  }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(16384);
    material_ = arena.array<uint8_t>(8192);
    image_ = arena.array<uint8_t>(kWidth * kHeight);
    if (!height_ || !material_ || !image_) return false;
    preset_ = family_ == 4 ? 13u + std::min(preset,5u) : family_ == 3 ? 9u + std::min(preset,3u) : preset % 3 + family_ * 3; angle_ = 0; frame_ = 0; horizon_override_ = -1;
    if (preset_ >= 3) {
      route_phase_ = seed ? seed : info().default_seed;
      horizon_base_ = preset_ == 4 || preset_ == 6 ? 67 : preset_ == 7 ? 83 : 105;
      if(preset_>=13) {
        constexpr int horizons[6]={85,83,84,84,86,82};
        horizon_base_=horizons[preset_-13];
        wander::hidden_landscape::build(preset_-3,route_phase_,height_,material_);
        const auto* graph=wander::routeGraph(preset_-3);
        uint16_t open=0;for(unsigned e=0;e<graph->edgeCount;++e)
          if(graph->edges[e].gate==wander::RouteGate::Open)open|=uint16_t(1u<<e);
        gameHiddenState(open,0,0);
      } else if(preset_>=9) {
        constexpr int horizons[4]={96,82,84,92};
        horizon_base_=horizons[preset_-9];buildContinuation(route_phase_);
      } else buildRenaissance(route_phase_);
      camera_x_ = 9 * 256;
      camera_y_ = routeCenterQ8( camera_x_);
      angle_ = routeTangent( camera_x_);
      camera_eye_ = expeditionEye(camera_x_, 0.5f);
    } else if (preset_ == 0) {
      camera_datum_ = 92; horizon_base_ = 52; angle_ = 3650;
      camera_eye_ = camera_datum_ + 10 + int(0.5f * 56.0f + 0.5f);
      buildCloudsea(seed); camera_x_ = 28 * 256; camera_y_ = 32 * 256;
      const unsigned start = unsigned(((camera_y_ >> 8) & 127) * 128 + ((camera_x_ >> 8) & 127));
      if (blocksCamera(camera_x_, camera_y_, camera_eye_))
        camera_eye_ = std::max(camera_eye_, int(height_[start]) + 9);
    } else if (preset_ == 1) {
      camera_datum_ = 46; horizon_base_ = 56;
      route_phase_ = seed;
      buildRift(seed); camera_x_ = 9 * 256; camera_y_ = riftCenterQ8(seed, camera_x_);
      angle_ = riftTangent(seed, camera_x_);
    } else {
      camera_datum_ = 58; horizon_base_ = 58;
      buildCity(seed);
      // Circle the civic core on the new inner boulevard, looking along the
      // tangent so that camera motion and perspective remain in agreement.
      route_phase_ = 0;
      angle_ = 16384u;
      camera_x_ = (64 + 29) * 256;
      camera_y_ = 64 * 256;
    }
    max_height_ = *std::max_element(height_, height_ + 16384);
    project(0.5f); return true;
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    project(unit(parameters.y));
  }

  void update(const FrameContext& f) override {
    horizon_override_ = f.horizon_row;
    const float altitude = unit(f.params.y);
    if (preset_ >= 3) {
      updateRenaissance(altitude, unit(f.params.x));
    } else if (preset_ == 2) {
      // X controls orbit pace (16..32 phase units per frame, never zero).
      // Phase, camera position and tangent yaw advance together. The widened
      // ring and collision test keep the route away from tower lots and the
      // central spire without waypoint state or extra scene memory.
      const unsigned route_step = 16u + unsigned(unit(f.params.x) * 16.0f + 0.5f);
      const uint32_t next_phase = route_phase_ + route_step;
      constexpr int orbit_radius = 29 * 256;
      const int next_x = (64 * 256 + sine(next_phase + 16384u) * orbit_radius / 32768) & 32767;
      const int next_y = (64 * 256 + sine(next_phase) * orbit_radius / 32768) & 32767;
      if (!blocksCamera(next_x, next_y, cameraEye(altitude))) {
        route_phase_ = next_phase;
        camera_x_ = next_x;
        camera_y_ = next_y;
        angle_ = route_phase_ + 16384u;
      }
    } else if (preset_ == 1) {
      updateRift(altitude, unit(f.params.x));
    } else {
      updateCloudsea(altitude, unit(f.params.x));
    }
    ++frame_; project(altitude, f.compute);
  }

  void renderContinuationSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r) const {
    static constexpr uint8_t top[4][3]={{7,23,37},{18,25,33},{7,29,33},{9,12,31}};
    static constexpr uint8_t low[4][3]={{89,130,141},{132,106,86},{113,149,116},{102,91,135}};
    const unsigned variant=preset_-9;
    const int horizon=horizon_base_+24;
    const unsigned f=unsigned(std::min(y,horizon))*256u/unsigned(horizon);
    const uint16_t sky=rgb565((top[variant][0]*(256-f)+low[variant][0]*f)/256,
      (top[variant][1]*(256-f)+low[variant][1]*f)/256,
      (top[variant][2]*(256-f)+low[variant][2]*f)/256);
    const int heading=int(int16_t(angle_));
    const int celestialX=(preset_==12?73:249)-heading*190/16384;
    const int celestialY=preset_==10?54:preset_==11?35:27;
    const int radius=preset_==10?21:preset_==12?12:15;
    const uint16_t glow=rgb565(229,216,178),core=rgb565(253,245,213);
    for(int k=0;k<count;++k) {
      const int px=x+k;const unsigned ground=image_[y*kWidth+px];
      if(ground){dst[k]=r.palette[ground];continue;}
      uint16_t color=sky;
      // Static broad haze is cheap and stable. Ambient motion never carries
      // a gameplay clue, and new skies do not drift while the camera is still.
      const int band=std::abs(y-(horizon_base_-18)-sine(unsigned(px*128))/8192);
      if(band<5)color=mix565(color,low[variant][0]>100?rgb565(175,153,128):rgb565(143,174,177),unsigned(5-band)*7);
      const int dx=px-celestialX,dy=y-celestialY,d2=dx*dx+dy*dy;
      if(d2<radius*radius*4)color=mix565(color,glow,unsigned(radius*radius*4-d2)*72u/unsigned(radius*radius*4));
      if(d2<radius*radius)color=mix565(color,core,preset_==10?130:230);
      if(preset_==12&&y<80) {
        const unsigned skyX=unsigned(px+heading*190/16384)&511u;
        if((mix(skyX*271u+unsigned(y)*353u)&2047u)==7u)color=rgb565(212,220,239);
      }
      dst[k]=color;
    }
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    if(preset_>=13){
      const wander::hidden_landscape::SkyRow sky(preset_-3,y,horizon_base_,uint16_t(angle_));
      for(int i=0;i<count;++i) {
        const unsigned ground=image_[y*kWidth+x+i];
        dst[i]=ground?r.palette[ground]:sky.pixel(x+i);
      }
      return;
    }
    if(preset_>=9){renderContinuationSpan(x,y,count,dst,r);return;}
    const uint32_t visualFrame=game_calm_?0:frame_;
    const int sun_x = preset_ == 2 ? 73 + sine(angle_ / 3u) / 2200 : 225 + sine(angle_ / 2u) / 1650;
    const int sun_y = preset_ == 2 ? 25 + sine(angle_) / 5200 : 34 + sine(angle_) / 4200;
    for (int k = 0; k < count; ++k) {
      const int px = x + k;
      const unsigned ground = image_[y * kWidth + px];
      if (ground) { dst[k] = r.palette[ground]; continue; }
      unsigned sky_index = preset_ == 2 ? unsigned(5 + std::min(y, 100) / 4) : unsigned(9 + std::min(y, 120) / 3);
      if (preset_ >= 3) {
        // Cheap atmospheric gradients and two drifting horizontal haze bands.
        // Only unoccupied pixels evaluate this sky; geometry remains native.
        const int sky_horizon = horizon_base_ + 12;
        const int gradient = 20 + std::min(y, sky_horizon) * 52 / sky_horizon;
        const int shift = int(sine(uint32_t(px * 210) + visualFrame * 23u) / 8192);
        const int haze = std::max(0, 14 - std::abs(y - sky_horizon + 18 + shift));
        const int cloud = std::max(0, 8 - std::abs(y - sky_horizon / 2 + shift));
        sky_index = unsigned(std::min(127, gradient + haze + cloud));
      }
      int cloud_amount = 0;
      if (preset_ == 0 && y > 45 && y < 154) {
        // An anisotropic, two-scale field reads as broad cloud strata rather
        // than isolated blobs. It is evaluated only where terrain left sky
        // visible, so island silhouettes remain a natural foreground mask.
        const int warp = sine(uint32_t(px * 12 - y * 520) + visualFrame * 13u);
        const uint32_t carrier_phase = uint32_t(px * 36 + y * 300) + visualFrame * 19u + uint32_t(warp / 4);
        cloud_amount = sine(carrier_phase) + warp / 2;
      }
      uint16_t color = r.palette[sky_index];
      if (preset_ == 0 && y > 45 && y < 154 && cloud_amount > -20000) {
        const int edge = std::min(y - 45, 154 - y);
        const unsigned fade = unsigned(std::min(256, edge * 8));
        const int density = std::max(0, std::min(38000, cloud_amount + 20000));
        const unsigned strength = unsigned(density * 140 / 38000) * fade / 256u;
        color = mix565(color, r.palette[96], strength);
      }
      if (preset_ == 2 && y < 58 && (mix(uint32_t(px * 271 + y * 353)) & 4095u) == 7u)
        color = mix565(color, r.palette[134], 96);
      const int dx = px - sun_x, dy = y - sun_y, d2 = dx * dx + dy * dy;
      const int radius = preset_ == 2 ? 19 : 31;
      if (d2 < radius * radius) color = mix565(color, r.palette[preset_ == 2 ? 207 : 202],
        unsigned(radius * radius - d2) * 156u / unsigned(radius * radius));
      if (d2 < 104) color = r.palette[preset_ == 2 ? 236 : 246];
      if (preset_ == 0) {
        const int mx = (px + 94) % 320 - 160, my = y - 24;
        if (mx * mx + my * my < 16) color = r.palette[188];
      }
      dst[k] = color;
    }
  }

  uint64_t stateHash() const override {
    uint64_t h = hashBytes(height_, 16384);
    h = hashBytes(material_, 8192, h);
    h = hashBytes(image_, kWidth * kHeight, h);
    h = hashWord(h, angle_); h = hashWord(h, uint32_t(camera_x_));
    h = hashWord(h, uint32_t(camera_y_));
    if (preset_ == 0 || preset_ >= 3) h = hashWord(h, uint32_t(camera_eye_));
    h = hashWord(h, uint32_t(horizon_override_));
    if(preset_>=13) {
      h=hashWord(h,route_edge_);h=hashWord(h,uint32_t(travel_lane_));h=hashWord(h,uint32_t(travel_yaw_));
      h=hashWord(h,hidden_open_edges_);h=hashWord(h,hidden_visual_state_);h=hashWord(h,hidden_found_mask_);
    }
    return hashWord(h, frame_);
  }
};
}

Scene* makeWorlds() { return new(std::nothrow) Worlds; }
Scene* makeRenaissance() { return new(std::nothrow) Worlds(1); }
Scene* makeExpedition() { return new(std::nothrow) Worlds(2); }
#if !defined(ARDUINO)
Scene* makeWorldsGrouped(unsigned family) {
  return family < 3 ? new(std::nothrow) Worlds(family, true) : nullptr;
}
bool inspectExpeditionRoute(const Scene& scene, VoxelRouteAudit& out) {
  if (&scene.info() != &kInfo[RenaissanceIndex] && &scene.info() != &kInfo[ExpeditionIndex]) return false;
  static_cast<const Worlds&>(scene).routeAudit(out);
  return true;
}
#endif
}} // namespace visions::population

namespace wander {
namespace {
visions::population::Worlds* native(visions::Scene* scene) {
  return static_cast<visions::population::Worlds*>(scene);
}
void continuationPalette(unsigned region,visions::Palette& palette) {
  static constexpr uint8_t anchors[4][6][3]={
    {{5,18,30},{24,52,66},{68,104,111},{129,157,147},{214,207,158},{250,242,208}},
    {{7,13,22},{30,43,53},{66,84,88},{126,113,93},{199,145,92},{246,220,168}},
    {{3,19,24},{13,52,49},{37,101,70},{106,157,88},{183,208,126},{240,244,193}},
    {{8,11,29},{31,43,66},{77,84,119},{139,139,168},{206,193,177},{250,239,207}}
  };
  const auto& colors=anchors[region-6];
  for(unsigned i=0;i<256;++i) {
    const unsigned segment=std::min(i/51u,4u),f=i-segment*51u;
    palette.colors[i]=visions::rgb565((colors[segment][0]*(51-f)+colors[segment+1][0]*f+25)/51,
      (colors[segment][1]*(51-f)+colors[segment+1][1]*f+25)/51,
      (colors[segment][2]*(51-f)+colors[segment+1][2]*f+25)/51);
  }
  static constexpr uint8_t channels[4][3]={{125,227,213},{87,191,220},{159,228,145},{246,213,137}};
  const auto& channel=channels[region-6];
  for(unsigned i=0;i<8;++i) {
    const unsigned intensity=112+i*20;
    palette.colors[248+i]=visions::rgb565(channel[0]*intensity/256,channel[1]*intensity/256,channel[2]*intensity/256);
    palette.colors[240+i]=visions::rgb565((94+i*14),(171+i*11),(150+i*12));
  }
}

}
World::~World(){ delete scene_; }
bool World::enter(unsigned region,uint32_t seed,int xQ8,int laneQ8,const Progress* progress,bool freeWalk) {
  if(region>=kRegionCount)return false;
  auto* next=new(std::nothrow) visions::population::Worlds(region<3?1:region<6?2:region<10?3:4);
  if(!next)return false;
  visions::Arena arena(arena_,sizeof(arena_));
  if(!next->init(arena,seed,region<6?region%3:region<10?region-6:region-10)){delete next;return false;}
  if(isRoutedRegion(region)) {
    Progress initial;initial.region=uint8_t(region);
    const auto& state=progress?*progress:initial;
    next->gameHiddenState(wander::hiddenOpenEdges(state,region),hiddenVisualState(state,region),explorationFound(state,region));
    next->gameHiddenStart(xQ8,state.routeEdge,state.routeLateralQ8);
  } else next->gameStart(xQ8,laneQ8,freeWalk&&supportsFreeWalk(region));
  delete scene_;scene_=next;region_=region;arenaUsed_=arena.used();blocked_=false;lowView_=freeWalk&&supportsFreeWalk(region);stopFreeWalk();
  if(region<6)visions::population::makePalette(kRegions[region].palette,palette_);
  else if(region<10)continuationPalette(region,palette_);
  else hidden_landscape::palette(region,palette_);
  return true;
}
void World::tick(int steer,int direction,unsigned speed,unsigned sensitivity,bool retainCourse,int dragX) {
  if(scene_)blocked_=native(scene_)->gameTick(steer,direction,speed,sensitivity,retainCourse,dragX);
}
void World::freeStep(int turn,int throttle,unsigned pace,unsigned sensitivity) {
  if(scene_&&supportsFreeWalk(region_))blocked_=native(scene_)->gameFreeStep(turn,throttle,pace,sensitivity,freeVelocity_,freeRemainder_);
}
void World::stopFreeWalk(){freeVelocity_=freeRemainder_=0;}
int World::objectiveBearing(int x,int lane) const {return scene_?native(scene_)->gameObjectiveBearing(x,lane):0;}
int World::objectiveRange(int x,int lane) const {return scene_?native(scene_)->gameObjectiveRange(x,lane):0;}
int World::viewEye() const {return scene_?native(scene_)->gameViewEye(lowView_):0;}
void World::prepare(visions::ComputeExecutor* compute,bool calm) {
  if(scene_)native(scene_)->gameProject(compute,calm,lowView_);
}
void World::renderSpan(int x,int y,int count,uint16_t* pixels) const {
  if(!pixels||count<=0||y<0||y>=kHeight||x<0||x>=kWidth||count>kWidth-x)return;
  if(scene_)scene_->renderSpan(x,y,count,pixels,{palette_,{0.5f,0.5f},-1});
  else std::fill(pixels,pixels+count,uint16_t(0));
}
WorldPose World::pose() const { return scene_?native(scene_)->gamePose():WorldPose{}; }
ProjectedPoint World::projectPoint(int x,int lane,int elevation) const {
  if(elevation<0||elevation>200)return {};
  if(isRoutedRegion(region_)) {if(x<16*256||x>112*256||lane<-48*256||lane>48*256)return {};}
  else if(x<kRouteStartQ8||x>kRouteEndQ8||lane<-kMaxLaneQ8||lane>kMaxLaneQ8)return {};
  return scene_?native(scene_)->gamePoint(x,lane,elevation,lowView_):ProjectedPoint{};
}
void World::setProgress(uint8_t surveys,bool beacon,bool relic) {
  if(scene_)native(scene_)->gameProgress(surveys,beacon,relic);
}
void World::setRestoration(uint8_t kind,uint8_t state) {
  if(scene_)native(scene_)->gameRestoration(kind,state);
}
void World::setHiddenProgress(uint16_t openEdges,uint8_t visualState,uint16_t foundMask) {
  if(scene_&&isRoutedRegion(region_))native(scene_)->gameHiddenState(openEdges,visualState,foundMask);
}
RoutePosition World::routePosition() const {return scene_&&isRoutedRegion(region_)?native(scene_)->gameRoutePosition():RoutePosition{};}
size_t World::sceneObjectBytes() {return sizeof(visions::population::Worlds);}
#if !defined(ARDUINO)
bool World::terrainCell(unsigned x,unsigned y,uint8_t& height,uint8_t& material) const {
  return scene_&&native(scene_)->terrainCell(x,y,height,material);
}
int World::routeCenterYQ8(int xQ8) const {return scene_?native(scene_)->routeCenterYQ8(xQ8):0;}
#endif
uint64_t World::stateHash() const {return scene_?scene_->stateHash():0;}
} // namespace wander
