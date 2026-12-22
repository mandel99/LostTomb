/**
 * Ferry landing geometry: the shore pattern of a landing, the water tile beside a landing and the road access of a
 * footprint. These are the leaf helpers that constructionRequirements.js (placement rule) and ferry.js (crossings,
 * boat spawn and routes) share.
 *
 * Original owners: game/map/FerryRouting.c (MapShorePattern, MapWaterTileNextTo) and game/map/RoadAccess.c
 * (MapHasRoadAccess). The ring tables are in ringTables.js.
 *
 * The road access ranks the road networks (largestRoadNetworks) and keeps the best rank, the first ring tile on a tie.
 * The native water test of a ring tile counts its eight neighbours as water; the same count is used here.
 */
import { MAP_SIDE, gridIndex, gridTileOfMap, mapTileOfGrid } from "../render/cityGeometry.js";
import { WalkerDirection } from "./walkers.js";
import { BuildingType } from "./buildMenu.js";
import { roadRingOffset, roadRingStep, RING_SLOTS } from "./ringTables.js";
import { TERRAIN_WATER, TERRAIN_BUILDING, TERRAIN_ROAD } from "./constructionRequirements.js";

/** Corner offsets [dx, dy] of a landing footprint: tile, east, south, south-east (native cornerOffsets). */
const CORNERS = Object.freeze([[0, 0], [1, 0], [0, 1], [1, 1]]);

/** Shore patterns: the water flag wanted at each corner, in CORNERS order (native shorePatterns, four patterns). */
const SHORE_PATTERNS = Object.freeze([
  Object.freeze([1, 1, 0, 0]),
  Object.freeze([0, 1, 0, 1]),
  Object.freeze([0, 0, 1, 1]),
  Object.freeze([1, 0, 1, 0]),
]);

/** Result of a shore pattern that matches no pattern (native 999). */
export const NO_SHORE_PATTERN = 999;

/** Neighbour count that accepts a ring tile as a landing water tile (native MapAdjacentFlagsCount >= 8). */
const WATER_NEIGHBOURS_NEEDED = 8;

/** Eight neighbour steps around a tile, in the native order. */
const NEARBY_8 = Object.freeze([[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1]]);

/**
 * Reads the terrain word of a tile, treating tiles off the map as land without flags.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {number} the terrain flags, or 0 off the map
 */
function terrainAt(grids, x, y) {
  if (x < 0 || y < 0 || x >= MAP_SIDE || y >= MAP_SIDE) return 0;
  return grids.terrain[gridIndex(x, y)] ?? 0;
}

/**
 * Finds the shore pattern of a landing at (x, y) (native MapShorePattern). The tile is first moved to the corner
 * that the view orientation faces, then the first pattern whose four corners all match the water flags is returned.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {number} orientation view orientation, a WalkerDirection value (top, right, bottom or left)
 * @param {number} x landing column
 * @param {number} y landing row
 * @returns {number} the pattern index 0..3, or NO_SHORE_PATTERN when none matches
 */
export function shorePattern(grids, orientation, x, y) {
  let px = x;
  let py = y;
  if (orientation === WalkerDirection.left) py -= 1;
  else if (orientation === WalkerDirection.bottom) { px -= 1; py -= 1; }
  else if (orientation === WalkerDirection.right) px -= 1;
  for (let pattern = 0; pattern < SHORE_PATTERNS.length; pattern += 1) {
    let matches = 0;
    for (let side = 0; side < CORNERS.length; side += 1) {
      const [dx, dy] = CORNERS[side];
      const water = (terrainAt(grids, px + dx, py + dy) & TERRAIN_WATER) !== 0;
      if ((SHORE_PATTERNS[pattern][side] !== 0) === water) matches += 1;
    }
    if (matches === CORNERS.length) return pattern;
  }
  return NO_SHORE_PATTERN;
}

/**
 * Placement rule of a ferry landing on its shore (native FerryLanding case of the preview): the tile must match one
 * of the shore patterns for the view orientation.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {number} orientation view orientation, a WalkerDirection value
 * @param {number} x landing column
 * @param {number} y landing row
 * @returns {boolean} true when the landing sits on a shore
 */
export function landingShoreOk(grids, orientation, x, y) {
  return shorePattern(grids, orientation, x, y) !== NO_SHORE_PATTERN;
}

/**
 * Tells whether a ring tile of the water search may hold the landing's water tile: water without a building, and
 * eight water neighbours (native MapWaterTileNextTo).
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {number} x ring tile column
 * @param {number} y ring tile row
 * @returns {boolean} true when the tile is a usable water tile for a landing
 */
function isLandingWaterTile(grids, x, y) {
  const flags = terrainAt(grids, x, y);
  if ((flags & TERRAIN_WATER) === 0 || (flags & TERRAIN_BUILDING) !== 0) return false;
  let water = 0;
  for (const [sx, sy] of NEARBY_8) {
    if ((terrainAt(grids, x + sx, y + sy) & TERRAIN_WATER) !== 0) water += 1;
  }
  return water >= WATER_NEIGHBOURS_NEEDED;
}

/**
 * Finds the water tile beside a footprint by walking its ring in order (native MapWaterTileNextTo). The ring ends at
 * the first zero offset.
 * The footprint and the result are map positions of the building records; the grid cells add the map origin
 * (grids.mapOrigin).
 * @param {{terrain: ArrayLike<number>, mapOrigin?: number}} grids city grids with the terrain flags
 * @param {number} x footprint origin map column
 * @param {number} y footprint origin map row
 * @param {number} size footprint size, 0 to 6
 * @returns {{x: number, y: number} | null} the water tile, or null when the ring holds none
 */
export function waterTileNextTo(grids, x, y, size) {
  const origin = grids?.mapOrigin ?? 0;
  const ox = origin % MAP_SIDE;
  const oy = Math.trunc(origin / MAP_SIDE);
  for (let slot = 0; slot < RING_SLOTS; slot += 1) {
    if (roadRingOffset(size, slot) === 0) return null;
    const [dx, dy] = roadRingStep(size, slot);
    if (isLandingWaterTile(grids, x + ox + dx, y + oy + dy)) return { x: x + dx, y: y + dy };
  }
  return null;
}

/**
 * Tells whether a ring tile can serve as road access: a road tile that is not water and not a roadblock or a ferry
 * landing (native Usable with rejectWater).
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>}} grids city grids
 * @param {Object | null} state city state with the buildings records, or null
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when the tile gives road access
 */
function isUsableRoadAccess(grids, state, x, y) {
  if (x < 0 || y < 0 || x >= MAP_SIDE || y >= MAP_SIDE) return false;
  const index = gridIndex(x, y);
  const flags = grids.terrain[index] ?? 0;
  if ((flags & TERRAIN_BUILDING) !== 0 && state?.buildings) {
    const kind = state.buildings[grids.buildingIds?.[index] ?? 0]?.buildingType;
    if (kind === BuildingType.Roadblock || kind === BuildingType.FerryLanding) return false;
  }
  return (flags & TERRAIN_ROAD) !== 0 && (flags & TERRAIN_WATER) === 0;
}

/** Ranked road networks of the city (native RoadNetworkRanks). */
const ROAD_NETWORK_RANKS = 10;
/** Rank of a road tile whose network is not ranked (native RankUnlisted). */
const ROAD_RANK_UNLISTED = 11;
/** Rank a search starts with before any road tile is found (native RankNone). */
const ROAD_RANK_NONE = 12;

/**
 * Rank of a road tile among the largest road networks (native Rank).
 * @param {{roadNetwork?: ArrayLike<number>}} grids city grids with the road network labels
 * @param {Object | null} state city state with largestRoadNetworks, or null
 * @param {number} index absolute grid index of the tile
 * @returns {number} the position in the ranked networks, or ROAD_RANK_UNLISTED
 */
function roadNetworkRank(grids, state, index) {
  const label = grids.roadNetwork ? grids.roadNetwork[index] : 0;
  const ranks = state?.largestRoadNetworks ?? [];
  for (let i = 0; i < ranks.length && i < ROAD_NETWORK_RANKS; i += 1) {
    if (ranks[i].id === label) return i;
  }
  return ROAD_RANK_UNLISTED;
}

/**
 * Finds the road tile that gives a footprint access, walking its road ring in order (native MapHasRoadAccess):
 * the usable tile of the best road network rank wins, the first one on a tie.
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>}} grids city grids
 * @param {Object | null} state city state with the buildings records, or null
 * @param {number} x footprint origin column
 * @param {number} y footprint origin row
 * @param {number} size footprint size, 0 to 6
 * @returns {{x: number, y: number} | null} the access tile, or null when the ring holds no usable road
 */
export function roadAccessTile(grids, state, x, y, size) {
  /* x and y are the map coordinates of a building record; the ring is searched in grid tiles and returned as map tiles. */
  const gridStart = state?.gridStart ?? 0;
  const origin = gridTileOfMap(x, y, gridStart);
  let best = ROAD_RANK_NONE;
  let found = null;
  for (let slot = 0; slot < RING_SLOTS; slot += 1) {
    if (roadRingOffset(size, slot) === 0) break;
    const [dx, dy] = roadRingStep(size, slot);
    if (!isUsableRoadAccess(grids, state, origin.x + dx, origin.y + dy)) continue;
    const rank = roadNetworkRank(grids, state, gridIndex(origin.x + dx, origin.y + dy));
    if (rank < best) {
      best = rank;
      found = mapTileOfGrid(origin.x + dx, origin.y + dy, gridStart);
    }
  }
  return best > ROAD_RANK_UNLISTED ? null : found;
}
