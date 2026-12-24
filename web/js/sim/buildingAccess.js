/**
 * Building access search: the road tile a non-house building takes its access from (native BuildingFindAccess and
 * BuildingFindWideAccess), the kingdom sphinx access tile (native MapSphinxAccessTile) and the perimeter tables the
 * searches walk.
 *
 * Original owners: game/map/BuildingAccessQueries.c (the searches), game/building/KingdomAccess.c (PublishNeighbor,
 * which stores the result), game/scenario/MissionSceneProgram.c (the perimeter tables).
 *
 * Coordinates: the grid index of a tile is origin + y * MAP_SIDE + x, where origin is the scenario's grid start.
 * Records store map x and y; the searches take the same x and y and return the access tile in both forms.
 * Also here: the monument position finders (native SunTempleAccessTile, LibraryWorkTile, AbuSimbelEntranceTile,
 * CaesareumWorkTile, LighthouseWorkTile, MausoleumGetWorkTile and the royal tomb queries) and BuildingSpecialEntry
 * (the pyramid entrance). Each finder takes the building records and returns {x, y} map tiles, or null where the
 * native code would publish stale scratch values. The dispatcher monumentAccessPosition feeds state.kingdomHooks.findPosition.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { TERRAIN_ROAD, TERRAIN_WATER } from "./roadNetworks.js";
import { SUN_TEMPLE_PARTS } from "./monumentPlacement.js";
import { BuildingType } from "./buildMenu.js";
import { WalkerDirection } from "./walkers.js";

/** Pyramid style value of the mastaba (native PyramidStyleMastaba), which uses the mastaba entrance rows. */
const MASTABA_STYLE = 5;
/** Pyramid layout entries per size variant (native layoutDirections stride: 144 subtypes per variant). */
const PYRAMID_LAYOUT_STRIDE = 144;
/** Rule index of a small royal tomb part past its table (native fallbackRule 9). */
const SMALL_TOMB_FALLBACK_RULE = 9;
/** Caesareum work tile offsets from the root record, by map view quarter turn (native CaesareumWorkTile). */
const CAESAREUM_OFFSETS = Object.freeze([[8, 15], [-1, 8], [6, -1], [15, 6]]);
/** Royal tomb access rules as [dx, dy] record offsets (native tombAccessRules; the result source is not needed). */
const TOMB_ACCESS_RULES = Object.freeze([
  [2, 1], [3, 2], [3, 1], [2, -1], [2, -1], [1, -1], [1, -1], [-1, 0], [-1, 0], [0, 0], [3, 0], [1, 0], [3, 2],
  [1, 3], [0, 1], [3, 5], [-1, 1], [0, -1], [3, -1], [2, 0], [-1, 1], [0, 1], [1, 3], [0, 2], [5, 4], [3, 6],
]);
/** Rule index per part subtype of each royal tomb kind (native small, medium, large and grand access rule tables). */
const TOMB_RULE_TABLES = Object.freeze({
  small: Object.freeze([0, 1, 2, 3, 4, 5, 6, 7, 8]),
  medium: Object.freeze([0, 1, 10, 11, 12, 13, 14, 15, 8, 16]),
  large: Object.freeze([6, 3, 6, 17, 6, 11, 2, 3, 6, 3, 18, 11, 19, 7, 8, 11, 0, 7, 20, 17, 4]),
  grand: Object.freeze([
    0, 1, 0, 11, 0, 11, 2, 21, 22, 23, 12, 1, 24, 21, 25, 11, 0, 7, 8, 7, 20, 11, 19, 21, 22, 21, 22, 7, 20, 21, 22,
  ]),
});

/**
 * Map tile {x, y} from record-relative coordinates.
 * @param {number} x map column
 * @param {number} y map row
 * @returns {{x: number, y: number}} the map position
 */
function mapTile(x, y) {
  return { x, y };
}

/**
 * Sun temple access tile (native SunTempleAccessTile): the offset depends on the kind of the part's table row
 * (the native part view starts at the kind field, which its C type names size).
 * @param {ReadonlyArray<Object>} buildings building records by id
 * @param {number} id sun temple part id
 * @returns {{x: number, y: number}} the access tile
 */
export function sunTempleAccessTile(buildings, id) {
  const b = buildings[id];
  switch (SUN_TEMPLE_PARTS[b.subtype]?.kind) {
    case 0: return mapTile(b.x + 2, b.y + 5);
    case 1: return mapTile(b.x + 1, b.y + 2);
    case 2: return mapTile(b.x + 1, b.y + 1);
    case 3: return mapTile(b.x - 1, b.y + 1);
    case 4: return mapTile(b.x - 1, b.y - 1);
    case 5: return mapTile(b.x + 1, b.y - 1);
    case 6: return mapTile(b.x + ((b.subtype & 1) === 0 ? 1 : -1), b.y);
    case 12: return mapTile(b.x + 1, b.y + 1);
    default: return mapTile(b.x, b.y);
  }
}

/**
 * Alexandria library work tile (native LibraryWorkTile). Before stage 3 the tile is the centre of the part, which needs
 * the library part width table; from stage 3 it is fixed on the root.
 * The width table (LIBRARY_PART_WIDTHS, monumentPlacement.js) is set by the host; without it a part before stage 3 returns null.
 * @param {ReadonlyArray<Object>} buildings building records by id
 * @param {ReadonlyArray<number> | null} widths library part width per subtype, or null when not available
 * @param {number} id library part id
 * @returns {{x: number, y: number} | null} the work tile, or null when the width is missing
 */
export function libraryWorkTile(buildings, widths, id) {
  const b = buildings[id];
  if ((b.monumentStage ?? 0) < 3) {
    const width = widths?.[b.subtype];
    if (width === undefined) return null;
    const half = Math.trunc(width / 2);
    return mapTile(b.x + half, b.y + half);
  }
  const root = buildings[id - b.subtype];
  return mapTile(root.x + 3, root.y + 11);
}

/**
 * Abu Simbel entrance tile (native AbuSimbelEntranceTile): a fixed offset from the root record.
 * @param {ReadonlyArray<Object>} buildings building records by id
 * @param {number} id Abu Simbel part id
 * @returns {{x: number, y: number}} the entrance tile
 */
export function abuSimbelEntranceTile(buildings, id) {
  const root = buildings[id - buildings[id].subtype];
  return mapTile(root.x + 6, root.y - 8);
}

/**
 * Caesareum work tile (native CaesareumWorkTile): the offset from the root depends on the map view quarter turn.
 * @param {ReadonlyArray<Object>} buildings building records by id
 * @param {number} orientation map view orientation (0 to 7)
 * @param {number} id Caesareum part id
 * @returns {{x: number, y: number} | null} the work tile, or null for an orientation outside the four views
 */
export function caesareumWorkTile(buildings, orientation, id) {
  const root = buildings[id - buildings[id].subtype];
  const offset = CAESAREUM_OFFSETS[Math.trunc(orientation / 2)];
  if (offset === undefined) return null;
  return mapTile(root.x + offset[0], root.y + offset[1]);
}

/**
 * Lighthouse work tile (native LighthouseWorkTile): a fixed offset from the record.
 * @param {ReadonlyArray<Object>} buildings building records by id
 * @param {number} id lighthouse id
 * @returns {{x: number, y: number}} the work tile
 */
export function lighthouseWorkTile(buildings, id) {
  return mapTile(buildings[id].x + 2, buildings[id].y + 6);
}

/**
 * Mausoleum work tile (native MausoleumGetWorkTile): the record position itself.
 * @param {ReadonlyArray<Object>} buildings building records by id
 * @param {number} id mausoleum id
 * @returns {{x: number, y: number}} the work tile
 */
export function mausoleumWorkTile(buildings, id) {
  return mapTile(buildings[id].x, buildings[id].y);
}

/**
 * Royal tomb access tile (native RoyalTombGetAccessTile for the small, medium, large and grand kinds). The rule index
 * comes from the part subtype; a small tomb past its table uses the fallback rule, the other kinds return null there.
 * The native code leaves the outputs untouched for a part without a rule; null is returned for that case instead.
 * @param {ReadonlyArray<Object>} buildings building records by id
 * @param {number} id tomb part id
 * @param {"small" | "medium" | "large" | "grand"} kind royal tomb size class
 * @returns {{x: number, y: number} | null} the access tile, or null when the part has no rule
 */
export function royalTombAccessTile(buildings, id, kind) {
  const part = buildings[id];
  const table = TOMB_RULE_TABLES[kind];
  const subtype = part.subtype;
  let rule = null;
  if (subtype >= 0 && subtype < table.length) rule = table[subtype];
  else if (kind === "small") rule = SMALL_TOMB_FALLBACK_RULE;
  if (rule === null) return null;
  const [dx, dy] = TOMB_ACCESS_RULES[rule];
  return mapTile(part.x + dx, part.y + dy);
}

/**
 * Pyramid entrance tile (native BuildingSpecialEntry). The entry part is found from the root and the size variant
 * of the root; a mastaba uses the fixed row below its entry, a pyramid shifts the entry by the layout direction.
 * The tables are passed in: mastabaEntries and pyramidEntries hold the entry offset per size variant, and
 * layoutDirections holds the walker direction per (variant * 144 + subtype); pyramidEntranceTables.js supplies them.
 * @param {{buildings: ReadonlyArray<Object>, mastabaEntries: ReadonlyArray<number>, pyramidEntries: ReadonlyArray<number>,
 *   layoutDirections: ReadonlyArray<number>, pyramidStyle: number, origin: number}} map entrance tables and style
 * @param {number} id pyramid part id
 * @returns {{tile: number, x: number, y: number}} the entrance grid index and its map position
 */
export function buildingSpecialEntry(map, id) {
  const { buildings } = map;
  const root = id - buildings[id].subtype;
  let entry;
  let x;
  let y;
  if (map.pyramidStyle === MASTABA_STYLE) {
    entry = root + map.mastabaEntries[buildings[root].pyramidSizeVariant];
    x = buildings[entry].x;
    y = buildings[entry].y + 2;
  } else {
    entry = root + map.pyramidEntries[buildings[root].pyramidSizeVariant];
    const index = buildings[entry].pyramidSizeVariant * PYRAMID_LAYOUT_STRIDE + buildings[entry].subtype;
    const direction = map.layoutDirections[index];
    x = buildings[entry].x;
    y = buildings[entry].y;
    if (direction === WalkerDirection.bottom) x -= 1;
    else if (direction === WalkerDirection.bottomLeft) y += 2;
    else if (direction === WalkerDirection.left) x += 2;
    else if (direction === WalkerDirection.topLeft) y -= 1;
  }
  return { tile: y * MAP_SIDE + x + map.origin, x, y };
}

/**
 * Map position of a monument's access tile for the position finder hook (native PositionFinder dispatch on the
 * building type). Sun temple and mausoleum store the position; the library's width table is needed before stage 3.
 * @param {Object} state city state with buildings and mapOrientation; libraryWidths is optional
 * @param {number} id building id
 * @returns {{x: number, y: number} | null} the access map position, or null when no finder applies
 */
export function monumentAccessPosition(state, id) {
  const kind = state.buildings[id].buildingType;
  switch (kind) {
    case BuildingType.SunTemple: return sunTempleAccessTile(state.buildings, id);
    case BuildingType.AlexandriaLibrary: return libraryWorkTile(state.buildings, state.libraryWidths ?? null, id);
    case BuildingType.AbuSimbel: return abuSimbelEntranceTile(state.buildings, id);
    case BuildingType.Caesareum: return caesareumWorkTile(state.buildings, state.mapOrientation ?? 0, id);
    case BuildingType.Lighthouse: return lighthouseWorkTile(state.buildings, id);
    case BuildingType.Mausoleum: return mausoleumWorkTile(state.buildings, id);
    case BuildingType.SmallRoyalTomb: return royalTombAccessTile(state.buildings, id, "small");
    case BuildingType.MediumRoyalTomb: return royalTombAccessTile(state.buildings, id, "medium");
    case BuildingType.LargeRoyalTomb: return royalTombAccessTile(state.buildings, id, "large");
    case BuildingType.GrandRoyalTomb: return royalTombAccessTile(state.buildings, id, "grand");
    default: return null;
  }
}

/** Footprint sizes with a perimeter table: 0 (no ring) to 6. */
export const ACCESS_FOOTPRINT_SIZES = 7;
/** Ring slots per footprint size; a zero delta ends the ring early. */
export const ACCESS_RING_SLOTS = 24;
/** Ranked road regions consulted by the rank search (native RoadRegionRank, ten entries). */
export const ACCESS_RANKED_REGIONS = 10;
/** Rank of a road region that is not among the ranked ones (native RoadRegionRank, 11). */
export const ACCESS_RANK_UNRANKED = 11;
/** Rank sentinel meaning no road was found by the rank search (native bestRank 12). */
export const ACCESS_RANK_NONE = 12;
/** Initial routing distance of the nearest-road fallback (native bestDistance 100000). */
export const ACCESS_DISTANCE_NONE = 100000;
/** Shifts tried by the wide search, in order (native BuildingFindWideAccess, shift 0, 3, 6). */
export const ACCESS_WIDE_SHIFTS = Object.freeze([0, 3, 6]);
/** Sphinx access tile offset from the building record, in x and y (native MapSphinxAccessTile). */
export const SPHINX_ACCESS_DX = 9;
export const SPHINX_ACCESS_DY = 6;

/** Perimeter tile deltas per footprint size (native roadOffsets, 168 DWORDs). Row = footprint size, slot = ring
 * position; a zero delta ends the ring. Deltas are grid offsets from the footprint origin tile. */
export const PERIMETER_TILE_DELTAS = Object.freeze([
  Object.freeze([0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]), // size 0 (no ring)
  Object.freeze([-228, 1, 228, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]), // size 1
  Object.freeze([-228, -227, 2, 230, 457, 456, 227, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]), // size 2
  Object.freeze([-228, -227, -226, 3, 231, 459, 686, 685, 684, 455, 227, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]), // size 3
  Object.freeze([-228, -227, -226, -225, 4, 232, 460, 688, 915, 914, 913, 912, 683, 455, 227, -1, 0, 0, 0, 0, 0, 0, 0, 0]), // size 4
  Object.freeze([-228, -227, -226, -225, -224, 5, 233, 461, 689, 917, 1144, 1143, 1142, 1141, 1140, 911, 683, 455, 227, -1, 0, 0, 0, 0]), // size 5
  Object.freeze([-228, -227, -226, -225, -224, -223, 6, 234, 462, 690, 918, 1146, 1373, 1372, 1371, 1370, 1369, 1368, 1139, 911, 683, 455, 227, -1]), // size 6
]);

/** Perimeter steps [dx, dy] per footprint size and slot (native roadXy, 336 DWORDs), same layout as the deltas. */
export const PERIMETER_STEP_OFFSETS = Object.freeze([
  Object.freeze([[0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0]]), // size 0 (no ring)
  Object.freeze([[0, -1], [1, 0], [0, 1], [-1, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0]]), // size 1
  Object.freeze([[0, -1], [1, -1], [2, 0], [2, 1], [1, 2], [0, 2], [-1, 1], [-1, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0]]), // size 2
  Object.freeze([[0, -1], [1, -1], [2, -1], [3, 0], [3, 1], [3, 2], [2, 3], [1, 3], [0, 3], [-1, 2], [-1, 1], [-1, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0]]), // size 3
  Object.freeze([[0, -1], [1, -1], [2, -1], [3, -1], [4, 0], [4, 1], [4, 2], [4, 3], [3, 4], [2, 4], [1, 4], [0, 4], [-1, 3], [-1, 2], [-1, 1], [-1, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0]]), // size 4
  Object.freeze([[0, -1], [1, -1], [2, -1], [3, -1], [4, -1], [5, 0], [5, 1], [5, 2], [5, 3], [5, 4], [4, 5], [3, 5], [2, 5], [1, 5], [0, 5], [-1, 4], [-1, 3], [-1, 2], [-1, 1], [-1, 0], [0, 0], [0, 0], [0, 0], [0, 0]]), // size 5
  Object.freeze([[0, -1], [1, -1], [2, -1], [3, -1], [4, -1], [5, -1], [6, 0], [6, 1], [6, 2], [6, 3], [6, 4], [6, 5], [5, 6], [4, 6], [3, 6], [2, 6], [1, 6], [0, 6], [-1, 5], [-1, 4], [-1, 3], [-1, 2], [-1, 1], [-1, 0]]), // size 6
]);

/**
 * Rank of a road region among the ranked regions (native RoadRegionRank). The preferred list holds region ids in
 * rank order; a region missing from the first ten ranks is ACCESS_RANK_UNRANKED.
 * @param {ReadonlyArray<{id: number} | undefined>} ranked ranked road networks, best first
 * @param {number} color region label of the tile
 * @returns {number} the rank, 0 (best) to ACCESS_RANK_UNRANKED
 */
export function roadRegionRank(ranked, color) {
  for (let rank = 0; rank < ACCESS_RANKED_REGIONS; rank += 1) {
    if (ranked[rank]?.id === color) return rank;
  }
  return ACCESS_RANK_UNRANKED;
}

/**
 * Whether a grid tile is a road that routing reaches (the road test of BuildingFindAccess and the first pass of
 * the wide search checks only the road flag).
 * @param {{terrain: ArrayLike<number>, routingDistance: ArrayLike<number>}} map access map with grids
 * @param {number} tile grid index
 * @param {boolean} requireDry also reject water tiles (BuildingFindAccess does, the wide search does not)
 * @returns {boolean} true when the tile is a routed road
 */
function isRoutedRoad(map, tile, requireDry) {
  const flags = map.terrain[tile];
  if ((flags & TERRAIN_ROAD) === 0) return false;
  if (requireDry && (flags & TERRAIN_WATER) !== 0) return false;
  return map.routingDistance[tile] > 0;
}

/**
 * Finds the access road of a footprint (native BuildingFindAccess): the ring road of the best ranked region wins, the
 * first one on a tie; when no ring road is ranked, the nearest routed ring tile is taken.
 * @param {{origin: number, terrain: ArrayLike<number>, routingDistance: ArrayLike<number>,
 *   regionColor: ArrayLike<number>, ranked: ReadonlyArray<{id: number} | undefined>}} map access map
 * @param {number} x footprint column in map tiles
 * @param {number} y footprint row in map tiles
 * @param {number} size footprint size, 0 to 6
 * @returns {{tile: number, x: number, y: number} | null} the access tile (grid index) and its map position, or null
 */
export function buildingFindAccess(map, x, y, size) {
  const base = map.origin + y * MAP_SIDE + x;
  const deltas = PERIMETER_TILE_DELTAS[size];
  const steps = PERIMETER_STEP_OFFSETS[size];
  let bestRank = ACCESS_RANK_NONE;
  let bestIndex = 0;
  for (let index = 0; index < ACCESS_RING_SLOTS; index += 1) {
    if (deltas[index] === 0) break;
    const tile = base + deltas[index];
    if (!isRoutedRoad(map, tile, true)) continue;
    const rank = roadRegionRank(map.ranked, map.regionColor[tile]);
    if (rank < bestRank) { bestRank = rank; bestIndex = index; }
  }
  if (bestRank < ACCESS_RANK_NONE) {
    return { tile: base + deltas[bestIndex], x: x + steps[bestIndex][0], y: y + steps[bestIndex][1] };
  }
  let bestDistance = ACCESS_DISTANCE_NONE;
  let found = null;
  for (let index = 0; index < ACCESS_RING_SLOTS; index += 1) {
    if (deltas[index] === 0) break;
    const tile = base + deltas[index];
    const distance = map.routingDistance[tile];
    if (distance > 0 && distance < bestDistance) {
      bestDistance = distance;
      found = { tile, x: x + steps[index][0], y: y + steps[index][1] };
    }
  }
  return found;
}

/**
 * Finds the access road of a wide footprint (native BuildingFindWideAccess): the ring is also tried shifted by
 * ACCESS_WIDE_SHIFTS. The rank search keeps the shift of the winning tile. The nearest fallback adds the winning shift
 * twice to the map position and once to the tile, as the native code does; that asymmetry is kept.
 * @param {{origin: number, terrain: ArrayLike<number>, routingDistance: ArrayLike<number>,
 *   regionColor: ArrayLike<number>, ranked: ReadonlyArray<{id: number} | undefined>}} map access map
 * @param {number} x footprint column in map tiles
 * @param {number} y footprint row in map tiles
 * @param {number} size footprint size, 0 to 6
 * @returns {{tile: number, x: number, y: number} | null} the access tile (grid index) and its map position, or null
 */
export function buildingFindWideAccess(map, x, y, size) {
  const base = map.origin + y * MAP_SIDE + x;
  const deltas = PERIMETER_TILE_DELTAS[size];
  const steps = PERIMETER_STEP_OFFSETS[size];
  let bestRank = ACCESS_RANK_NONE;
  let bestIndex = 0;
  let bestShift = 0;
  for (const shift of ACCESS_WIDE_SHIFTS) {
    for (let index = 0; index < ACCESS_RING_SLOTS; index += 1) {
      if (deltas[index] === 0) break;
      const tile = base + shift + deltas[index];
      if (!isRoutedRoad(map, tile, false)) continue;
      const rank = roadRegionRank(map.ranked, map.regionColor[tile]);
      if (rank < bestRank) { bestRank = rank; bestIndex = index; bestShift = shift; }
    }
  }
  if (bestRank < ACCESS_RANK_NONE) {
    return {
      tile: base + bestShift + deltas[bestIndex],
      x: x + bestShift + steps[bestIndex][0],
      y: y + steps[bestIndex][1],
    };
  }
  let bestDistance = ACCESS_DISTANCE_NONE;
  let found = null;
  for (const shift of ACCESS_WIDE_SHIFTS) {
    for (let index = 0; index < ACCESS_RING_SLOTS; index += 1) {
      if (deltas[index] === 0) break;
      const tile = base + shift + deltas[index];
      const distance = map.routingDistance[tile];
      if (distance > 0 && distance < bestDistance) {
        bestDistance = distance;
        found = {
          tile: tile + shift,
          x: x + shift + steps[index][0] + shift,
          y: y + steps[index][1],
        };
      }
    }
  }
  return found;
}

/**
 * Grid index of a monument's access position reported by its position finder (native PublishPosition, tile =
 * origin + y * MAP_SIDE + x). The finder itself is a host callback: state.kingdomHooks.findPosition.
 * @param {number} origin grid index of the map's first tile
 * @param {number} x access column in map tiles
 * @param {number} y access row in map tiles
 * @returns {number} the grid index of the access tile
 */
export function positionFinderTile(origin, x, y) {
  return origin + y * MAP_SIDE + x;
}

/**
 * The sphinx access tile of a sphinx record (native MapSphinxAccessTile). The native result is the zero-based tile
 * itself; the publishing step reads it one tile earlier (see kingdomAccess.js), which is kept there.
 * @param {number} origin grid index of the map's first tile
 * @param {number} x sphinx record column
 * @param {number} y sphinx record row
 * @returns {{tile: number, x: number, y: number}} the access tile (grid index) and its map position
 */
export function mapSphinxAccessTile(origin, x, y) {
  const accessX = x + SPHINX_ACCESS_DX;
  const accessY = y + SPHINX_ACCESS_DY;
  return { tile: origin + accessY * MAP_SIDE + accessX, x: accessX, y: accessY };
}
