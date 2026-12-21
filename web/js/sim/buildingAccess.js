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
 * Not ported here: the pyramid entrance table (BuildingSpecialEntry) and the position finders of the monuments, which
 * are host callbacks in the native code.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { TERRAIN_ROAD, TERRAIN_WATER } from "./roadNetworks.js";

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
