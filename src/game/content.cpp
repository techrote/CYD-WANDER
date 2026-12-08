#include "wander/campaign.h"

namespace wander {
namespace {
constexpr int q8(int cells) { return cells * 256; }
constexpr uint16_t rgb(unsigned r, unsigned g, unsigned b) {
  return uint16_t(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
}

const RegionDef kRegions[kRegionCount] = {
  {
    "Crystal Floodlands", "Where the journey begins", "renaissance", 0, 2,
    0x52454e41u, rgb(101, 224, 193),
    "The lantern routes have gone dark. Read three traces of the old keepers, then wake the shore beacon. Its light will reveal two paths beyond the water.",
    "The First Light",
    "A thread of mint light crosses the flood. Two answers return: one from the basalt nave, one from the living hills. The atlas begins to remember.",
    "Tideglass Compass",
    "The needle points toward a remembered home, not north. Someone scratched a promise into its rim: no traveller will be left without a way back.",
    {
      {"Moonwell", "Rain rests inside a ring of crystal. The first keepers measured tides here. Their final mark says: a path survives as long as someone walks it.", q8(32), 0},
      {"The Listening Stones", "These pillars carry sound through the shallows. Three patient notes unlock the lantern's memory. You sketch their spacing in the atlas.", q8(49), q8(-1)},
      {"Keeper's Anchorage", "A mooring still holds an empty boat. Its log names six distant beacons and a shared home. The last page has space for the traveller who returns.", q8(70), q8(1)}
    }, q8(58), q8(-2), q8(89)
  },
  {
    "Basalt Cathedral", "A song held in stone", "renaissance", 1, 6,
    0x52454e41u, rgb(231, 183, 100),
    "Follow the dark nave between the organ columns. The keeper left a song in three places; the stone lantern will answer when you have heard them all.",
    "The Resonant Light",
    "The columns answer in a deep, steady chord. You have restored the atlas's voice. Beyond the nave, the returning echo asks for the light of living things.",
    "Hollow Chime",
    "A tiny bell without a clapper. Held to your ear, it carries the entire cathedral. Its maker knew that silence could be a kind of music.",
    {
      {"Procession Steps", "The worn steps carry no royal names. Every pilgrim carved a different sign, but all point toward the same open doorway. You copy the oldest three.", q8(33), q8(1)},
      {"The Organ Pipes", "Wind presses through basalt columns cut to unequal heights. Their intervals match the listening stones on the shore. The keepers built a conversation.", q8(51), 0},
      {"Unfinished Arch", "One stone was never placed. Through the gap, the sky completes the arch. The inscription reads: leave room for the world to answer.", q8(72), q8(-1)}
    }, q8(60), q8(2), q8(90)
  },
  {
    "Mycelial Expanse", "The hills remember rain", "renaissance", 2, 7,
    0x52454e41u, rgb(168, 213, 115),
    "The living hills glow beneath their broad crowns. Read the three traces of the garden keeper and carry their patient light back to the network.",
    "The Growing Light",
    "Light spreads through the roots, slow and certain. Stone and garden now answer together. A clear blue route appears, descending toward Cloudfall Gorge.",
    "Seed of Tomorrow",
    "The seed is warm despite the cool air. A paper sleeve says: plant this after the last storm. For now, the atlas will keep it safe.",
    {
      {"Spore Lanterns", "Each small glow belongs to a larger hidden thread. The keeper charted their pulses and found that the hills shared water with their driest neighbour.", q8(31), q8(-1)},
      {"Root Library", "Marks on living bark record seasons rather than dates. A difficult winter takes only one line; the first flower after it fills an entire page.", q8(50), q8(1)},
      {"The Patient Crown", "The oldest crown shelters a circle of saplings. Nothing grows beneath it in haste. Its keeper's lesson is simple: shelter first, then reach for light.", q8(73), 0}
    }, q8(61), q8(-2), q8(91)
  },
  {
    "Cloudfall Gorge", "Follow the falling sky", "expedition", 0, 2,
    0x45585045u, rgb(114, 186, 241),
    "Stone and garden have opened the blue descent. Three watermarks hold the canyon keeper's route. Read them before you call the beacon below.",
    "The Flowing Light",
    "The gorge carries your light downstream. Across the atlas, two final paths unfold: the city's patient towers and the dunes that hold the evening sky.",
    "Cloud in a Vial",
    "A breath of mist circles inside the sealed glass. It never settles. The keeper carried it into the desert to remember the sound of falling water.",
    {
      {"Rainward Ledge", "The stone is polished by rain arriving sideways. Small channels guide every drop toward the route below. Even the narrowest ledge has a purpose.", q8(32), q8(1)},
      {"The Blue Descent", "Stripes in the canyon wall count forgotten floods. Between two great storms, someone carved a small house. People lived here; they were not only passing.", q8(52), q8(-1)},
      {"Farwater Gauge", "The gauge marks the safe depth for travellers. Its final line reads: when the way is uncertain, send a light ahead, and wait for its reply.", q8(74), 0}
    }, q8(62), q8(2), q8(92)
  },
  {
    "Obsidian Metropolis", "A city waiting for dawn", "expedition", 1, 0,
    0x45585045u, rgb(240, 151, 131),
    "The broad avenues are quiet, but the city has kept its windows lit. Three records explain who the lights were for. Find them, then wake the civic beacon.",
    "The Welcoming Light",
    "Windows answer from tower to tower. The city was never waiting for a ruler. It was waiting for a traveller to see the light and know there was room inside.",
    "An Unsent Letter",
    "The address is simply: whoever comes next. Inside is a map, a pressed leaf and one sentence: I hope the road was kind to you.",
    {
      {"Lantern Avenue", "Each lamp carries a different household's mark. On the first night of winter, the whole avenue lit together so no returning worker would walk alone.", q8(34), 0},
      {"The Empty Station", "The departure board has been carefully erased. Beside it, an arrival time remains: whenever you are ready. You add the station to the atlas.", q8(53), q8(1)},
      {"Common Sky Plaza", "The tallest towers step back from this open square. The city's first rule reserved a piece of sky for everyone, including those with no roof of their own.", q8(75), q8(-1)}
    }, q8(63), q8(-2), q8(93)
  },
  {
    "Spectral Dunes", "Where distance becomes light", "expedition", 2, 3,
    0x45585045u, rgb(200, 164, 243),
    "Beyond the last stone, the ridges hold the colours of evening. Read three traces of the horizon keeper. The final lantern waits where the dunes open out.",
    "The Horizon Light",
    "The beacon sends a violet line across the ridges. No light is brightest alone. When all six answer, return to the shore camp and complete the lantern atlas.",
    "The Last Star Chart",
    "The chart has one empty constellation. Its margin says: leave a place for what you have not seen yet. You keep the empty space.",
    {
      {"Glasswind Ridge", "The wind has sorted the sand into bands of glass. The keeper read their colours as a weather map, then shared the route with everyone who arrived.", q8(35), q8(-1)},
      {"The Buried Dial", "Only the upper arc remains above the sand. It measures the length of a shadow, not the hour. Travel, its maker thought, should leave time for looking.", q8(54), 0},
      {"Unwritten Horizon", "At the last marker, the keeper left no directions. Instead: you now know enough to choose. Carry your light home, then follow a path of your own.", q8(76), q8(1)}
    }, q8(64), q8(2), q8(94)
  }
};

const RegionDef& regionDefinition(unsigned region) {
  return kRegions[region < kRegionCount ? region : 0];
}

} // namespace wander
