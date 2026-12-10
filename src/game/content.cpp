#include "wander/campaign.h"

namespace wander {
namespace {
constexpr int q8(int cells) { return cells * 256; }
constexpr uint16_t rgb(unsigned r, unsigned g, unsigned b) {
  return uint16_t(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
}

constexpr RegionDef kRegions[kRegionCount] = {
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
  },
  {
    "Aether Terraces", "Bearings beyond the old map", "continuation", 0, 4,
    0x41455448u, rgb(230, 207, 142),
    "The blank star chart has led here. Compare the two sighting shelves, then align the receiver. A second network waits beyond the familiar lights.",
    "The Listening Relay",
    "The receiver turns east. Two replies emerge: a foundry asking for water and a garden waiting for its song. Both routes belong on the new chart.",
    "A Folded Horizon",
    "A paper panorama unfolds into a tiny room. Its owner carried a view of these terraces through every narrow place. You leave its last panel blank.",
    {
      {"Western Sighting Shelf", "The left shelf frames the sunrise pillar. Its keeper wrote: the first bearing faces EAST. Compare it with the far shelf before setting the receiver.", q8(33), q8(-2)},
      {"Eastern Sighting Shelf", "The right shelf confirms EAST. Two views separate a distant signal from a nearby reflection. At the receiver, choose the direction both agree on.", q8(52), q8(2)},
      {"The Patient Receiver", "Choose the shared bearing of the two shelves. The wheel can be reset without losing a discovery. East is a direction; agreement is the instrument.", q8(74), 0}
    }, q8(61), q8(-2), q8(90)
  },
  {
    "Silent Foundry", "Water remembers its work", "continuation", 1, 1,
    0x464f554eu, rgb(236, 169, 103),
    "The furnaces made lantern housings. Route water through the two valves and test the gauge. Nothing here needs haste; every valve can be changed again.",
    "The Tempering Light",
    "Water follows the cooling channel. The kiln answers with a steady amber line. The foundry makes one final gift: a lamp that can wait through a long night.",
    "The Apprentice's Stamp",
    "The first impression is crooked; the second is careful. A master saved both. On the reverse: making something useful is allowed to begin imperfectly.",
    {
      {"Reservoir Intake", "The left supply channel feeds the reservoir. Its scale reads CLOSED, TRICKLE, FULL. Use FULL intake, then DIVERT the bypass into the right cooling run.", q8(33), q8(-1)},
      {"Cooling Bypass", "The channel splits here. HOLD starves the kiln, OPEN loses the flow. DIVERT balances FULL intake. Adjust either valve, then read the downstream gauge.", q8(49), q8(1)},
      {"The Quiet Gauge", "Test after changing both valves: FULL intake and DIVERT bypass. A failed test harms nothing. Reset the valves here or walk back to adjust them.", q8(74), 0}
    }, q8(62), q8(2), q8(91)
  },
  {
    "Verdant Mechanism", "A garden built to listen", "continuation", 2, 7,
    0x56455244u, rgb(167, 221, 142),
    "Root terraces surround a rain instrument. Learn the garden's three-part call, then play it at the resonator. The patient mechanism remembers every correct note.",
    "The Returning Rain",
    "Three terraces answer together. Water reaches the smallest beds first. The garden was keeping a place for someone willing to listen.",
    "A Copper Seed",
    "The seed is a weight from the rain instrument. A child polished it until the metal shone, then labelled it: a promise with somewhere to grow.",
    {
      {"Rootward Bed", "The deepest bed carries the first word: ROOT. Beneath it: shelter what holds you before asking for the sky. You copy the opening note into the journal.", q8(32), q8(-1)},
      {"Rainward Crown", "The upper terrace completes the call: after ROOT, send SKY, then RAIN. The resonator keeps correct notes; a wrong note simply asks you to listen again.", q8(51), q8(1)},
      {"The Rain Resonator", "Offer ROOT, SKY, RAIN in that order. Correct notes remain between visits. No timing matters. Watch the three root beds wake in reply.", q8(75), 0}
    }, q8(63), q8(-2), q8(92)
  },
  {
    "Far Lantern Observatory", "A light that points home", "continuation", 3, 3,
    0x4641524cu, rgb(204, 181, 243),
    "Foundry and garden have opened the high observatory. Compare its two bearings and choose what the far lantern should guide. Carry its reply to Aether camp.",
    "The Far Lantern",
    "The meridian shines toward HOME. The lantern promises that distance will not erase the way back. Return to Aether camp to finish this new page.",
    "An Unnamed Star",
    "A brass plate has room for a name, but none was engraved. You leave it that way. The sky is larger when every traveller may discover it again.",
    {
      {"The Outward Lens", "The lens points through a gap in the crater rim. Its inscription asks what a lantern is for: not to own the stars, but to show a traveller HOME.", q8(34), q8(-2)},
      {"The Homeward Meridian", "The bearings cross above the old six lights. Both agree on HOME. Set the meridian there, light the far lantern, then return to the terrace camp.", q8(54), q8(2)},
      {"The Last Alignment", "The wheel offers HOME, STARS, HORIZON. Choose the destination shared by both bearings. Your earlier ending remains complete; this is a new, freely chosen page.", q8(76), 0}
    }, q8(65), q8(2), q8(94)
  }
  ,{
    "Broken Meridian", "The paths between the lines", "hidden", 0, 4,
    0x4d455249u, rgb(223, 195, 139),
    "A service map lies beneath the old chart. At each fork, follow the marks in the ground. Restore the junction receiver to find the workers' unrecorded ways.",
    "The Open Junction",
    "The receiver answers along two service roads. Water and signal kept these paths alive together. Follow either first; the other will wait.",
    "The Surveyor's Lunch",
    "A dented tin holds a stone shaped like a pear. Beside it: back after the crossing is safe. The grand map forgot the hand that drew its smallest lines.",
    {
      {"The Fallen Scale", "Three grooves continue beyond a fallen measuring stone. The broad groove follows the work road; the thin line returns to camp. Look where they meet.", q8(36), 0},
      {"The Service Ledger", "No kingdoms are marked here: only water, shelter and the way home after work. The pencilled detour saved a long climb. Maps can remember kindness.", q8(56), 0},
      {"Junction Receiver", "The line from the first fork reaches this receiver. Connect the outward road to the answering mark; the return line leads only to the camp.", q8(78), 0}
    }, q8(66), 0, q8(94)
  },
  {
    "Copperglass Delta", "A road beneath the water", "hidden", 1, 2,
    0x44454c54u, rgb(130, 220, 206),
    "Water crosses the old work road. Read the basin and overflow, then change its route. A solid causeway waits below; the long bank path is always safe.",
    "The Dry Crossing",
    "Water rests in its holding basin. The causeway emerges, shortening a walk once made every evening. Its keeper's last repair belongs to the road again.",
    "A Small Ferry Bell",
    "The bell was rung for one passenger as carefully as for twenty. Its worn handle still carries a thumbprint. Somebody always waited on the far bank.",
    {
      {"Head Sluice", "The gate's grooves show three destinations: the road, the basin, the outfall. A road can be crossed only when its water has somewhere safe to go.", q8(36), 0},
      {"Overflow Gauge", "A line cut into the basin wall marks its spare capacity. Follow the channel to see whether water is held or still crossing the work road.", q8(56), 0},
      {"Crossing Lever", "This lever latches a safe route after the road has drained. It cannot close on a traveller. The embankment remains an alternative in every setting.", q8(78), 0}
    }, q8(66), 0, q8(94)
  },
  {
    "Ashen Signal Works", "An answer passed by hand", "hidden", 2, 1,
    0x4153484eu, rgb(235, 169, 115),
    "The work yards are quiet, but the relay lines remain. Walk the upper and lower routes, watch each connection, and carry the signal through the works.",
    "The Answering Line",
    "A steady signal passes from one keeper's station to the next. It carries no command, only a promise: the road is open, and somebody knows you are coming.",
    "A Relief Shift Token",
    "Two names share one brass token. Its edge is polished where it passed from hand to hand. A place to rest began with someone willing to take a turn.",
    {
      {"Yard Relay", "The low station sees the central relay across the yard. A return notch points back to camp; a broken groove ends against the old furnace wall.", q8(36), 0},
      {"Exit Relay", "From this shelf, the exit marker stands beyond the last roofless shed. The outgoing groove is doubled; the single groove folds the signal back.", q8(56), 0},
      {"Return Board", "Two small windows show the path of the signal. A bright first window means the lower link works. Both must answer before the far road can be trusted.", q8(78), 0}
    }, q8(66), 0, q8(94)
  },
  {
    "The Last Crossing", "A map with room for everyone", "hidden", 3, 3,
    0x43524f53u, rgb(211, 207, 241),
    "Water and signal have answered. The final road crosses a quiet high basin. Connect their assurances at the wayhouse, then walk the route they kept safe.",
    "The Common Road",
    "The way opens. Beyond it, the old lights and the service paths belong to one landscape. The map is finished only enough for the next traveller to begin.",
    "An Unclaimed Key",
    "The wayhouse keeper removed the lock, then left its key in the window. On the tag: if the road brings you here, you are already welcome.",
    {
      {"Freight Register", "The ledger lists flour, lamp glass, letters, seedlings. These hidden roads carried the ordinary things that made the great lantern routes possible.", q8(36), 0},
      {"The Wayhouse Dial", "The crossing asks two questions: is the road safe, and can someone answer from its far end? Water and signal give different halves of one reply.", q8(56), 0},
      {"Crossing Assembly", "Set the assurances together. No new lantern is needed here. Walk across when the marks agree; the path itself is the gift that will remain.", q8(78), 0}
    }, q8(66), 0, q8(94)
  },
  {
    "Raincatcher Crown", "A shared source above the valley", "hidden", 4, 4,
    0x5241494eu, rgb(168,218,207),
    "A reservoir crowns the valley. Follow its two carved channels, inspect the pressure scale and visit the willow works below. Every diversion changes both reaches.",
    "Rainward Lookout", "The valley can keep working after its keeper leaves. Walk the high return road when both repairs hold.",
    "A Cup for the Rain", "A cup waits below a gutter, beside a willow planted for the next season.",
    {{"Headgate", "One source serves wheel and garden.",q8(36),0},
     {"Pressure Scale", "Follow the carved water lines into the valley.",q8(56),0},
     {"Return Road", "A safe road joins two lasting repairs.",q8(78),0}},q8(66),0,q8(94)
  },
  {
    "The Willow Engine", "Wheel, roots and a useful river", "hidden", 5, 5,
    0x57494c4cu, rgb(203,218,148),
    "A waterwheel stands above planted terraces. Its distribution valve shares the reservoir supply. Repair the lift and garden in either order; the dry service cut stays open.",
    "The Shared Valley", "Water changes its route. Repaired stone and counterweight keep both crossings safe.",
    "The Willow Spindle", "A child's toy uses the same axle as the mill. Useful things left room for play.",
    {{"Distribution", "Route the supply arriving from the reservoir.",q8(36),0},
     {"Wheel Bearings", "The pinned catch holds the crossing without water.",q8(56),0},
     {"Root Wall", "Water lets the roots seat a lasting wall.",q8(78),0}},q8(66),0,q8(94)
  }

};

namespace {
constexpr bool boundedText(const char* text, unsigned limit) {
  if (!text || !text[0]) return false;
  for (unsigned n = 0; n <= limit; ++n) if (!text[n]) return true;
  return false;
}
constexpr bool sameText(const char* a, const char* b) {
  for (unsigned n = 0;; ++n) {
    if (a[n] != b[n]) return false;
    if (!a[n]) return true;
  }
}
constexpr bool withinRoute(int x, int lane) {
  return x >= kRouteStartQ8 && x <= kRouteEndQ8 &&
         lane >= -kMaxLaneQ8 && lane <= kMaxLaneQ8;
}
constexpr bool validContent() {
  for (unsigned r = 0; r < kRegionCount; ++r) {
    const auto& region = kRegions[r];
    if (!boundedText(region.name, 24) || !boundedText(region.subtitle, 36) ||
        !boundedText(region.introduction, 180) || !boundedText(region.beaconName, 24) ||
        !boundedText(region.beaconText, 180) || !boundedText(region.relicName, 24) ||
        !boundedText(region.relicText, 180) || !region.seed || !region.accent ||
        region.palette > 7 ||
        region.preset != (r < kOriginalRegionCount ? r % 3 : r < 10 ? r - kOriginalRegionCount : r - 10) ||
        !sameText(region.sceneId, r < 3 ? "renaissance" : r < 6 ? "expedition" : r < 10 ? "continuation" : "hidden") ||
        !withinRoute(region.relicXQ8, region.relicLaneQ8) ||
        !withinRoute(region.beaconXQ8, 0)) return false;
    int previous = kCampQ8;
    for (const auto& site : region.landmarks) {
      if (!boundedText(site.name, 24) || !boundedText(site.text, 180) ||
          !withinRoute(site.xQ8, site.laneQ8) || site.xQ8 <= previous + q8(4)) return false;
      previous = site.xQ8;
    }
    if (region.beaconXQ8 <= previous + q8(4)) return false;
    for (unsigned earlier = 0; earlier < r; ++earlier)
      if (sameText(region.name, kRegions[earlier].name)) return false;
  }
  return true;
}
static_assert(kRegionCount <= 16, "Region IDs must fit the persisted mask");
static_assert(validContent(), "Invalid content: text, region preset, route anchor or ordering");
}

const RegionDef& regionDefinition(unsigned region) {
  return kRegions[region < kRegionCount ? region : 0];
}

} // namespace wander
