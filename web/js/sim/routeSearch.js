/**
 * Native land route search of the walkers: a first-in first-out distance fill over the routing grid in the facing order
 * top, right, bottom, left, followed by the path build that walks back from the destination to the start along the
 * falling distances. Original owners: game/map/ReachabilityVariants.c (Search and the MapReachable variants),
 * game/map/RouteExtensions.c (MapReachableUnrestricted, MapReachableLandCostSix), game/map/RouteTargetsAndPaths.c
 * (MapRouteBuildLand) and the terrain usage switch of game/walker/RouteToDestinationLive.c.
 *
 * Unresolved against the native code: the usages Attack, Animal and Legion have their own searches that are not ported
 * (nativeLandRoute returns null for them); the friendly-fighting test of the Extended, ExcludeThree, RoadOrFive and
 * CostSix fills (MapNoFightingFriendly) is not applied, because the web has no fighting grid.
 */
import { generalDirection } from "./walkers.js";

/** Side of the square grid (native row stride). */
const GRID_SIDE = 228;
/** Number of grid cells. */
const GRID_CELLS = GRID_SIDE * GRID_SIDE;
/** Number of steps a route may reach before the path build gives up (native route row length). */
export const ROUTE_PATH_LIMIT = 500;
/** Grid offset of the neighbour in each facing, clockwise from the top. */
const FACING_DELTA = Object.freeze([-GRID_SIDE, -GRID_SIDE + 1, 1, GRID_SIDE + 1, GRID_SIDE, GRID_SIDE - 1, -1, -GRID_SIDE - 1]);
/** Column step per facing. */
const FACING_DX = Object.freeze([0, 1, 1, 1, 0, -1, -1, -1]);
/** Row step per facing. */
const FACING_DY = Object.freeze([-1, -1, 0, 1, 1, 1, 0, -1]);
/** Facings of the orthogonal fill, in native order (top, right, bottom, left). */
const FILL_FACINGS = Object.freeze([0, 2, 4, 6]);
/** Terrain flags the fill rules read. */
const TERRAIN_WATER = 4;
const TERRAIN_RUBBLE = 4096;
const TERRAIN_FLOODPLAIN = 65536;

/** Terrain usages of the walkers (native TerrainUsage). */
export const TerrainUsage = Object.freeze({
  any: 0, roads: 1, attack: 2, preferRoads: 3, walls: 4, animal: 5, openTerrain: 6, roadsOrSite: 7, legion: 9, soldier: 10,
  unrestricted: 11,
});

/** Cost rules of the distance fills (native ReachCostRule). */
export const ReachRule = Object.freeze({
  road: 1, excludeThree: 2, roadOrFive: 3, extended: 4, extendedExcludeThree: 5, costSix: 6, openTerrain: 7, unrestricted: 8,
});

/** Distance grid of the last fill (native search distance table). */
const distance = new Int32Array(GRID_CELLS);
/** Fill queue; every cell is queued once, so no ring is needed. */
const queue = new Int32Array(GRID_CELLS);
/** Facings of the path build, last step first (native reversePath). */
const reversePath = new Uint8Array(ROUTE_PATH_LIMIT);

/**
 * Whether a rule lets the fill enter a tile (native CostAllowed and the cost tests of MapReachableLandCostSix).
 * @param {number} rule ReachRule
 * @param {number} cost signed routing cost of the tile
 * @param {number} flags terrain flags of the tile
 * @param {number} building building id on the tile (0 when none)
 * @returns {boolean} true when the tile is entered
 */
export function costAllowed(rule, cost, flags, building) {
  switch (rule) {
    case ReachRule.road: return cost >= 0 && cost <= 2;
    case ReachRule.excludeThree: return cost >= 0 && cost !== 3;
    case ReachRule.roadOrFive: return cost >= 0 && (cost <= 2 || cost === 5);
    case ReachRule.openTerrain:
      return cost >= 0 || (cost === -1 && (flags & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) !== 0 && building === 0);
    case ReachRule.unrestricted: return true;
    default: {
      if (!(cost >= 0 || cost === -3 || (cost === -1 && (flags & TERRAIN_RUBBLE) !== 0))) return false;
      if (rule === ReachRule.costSix) return cost <= 4 || cost === 6;
      if (rule === ReachRule.extendedExcludeThree && cost === 3) return false;
      return cost <= 4;
    }
  }
}

/**
 * Fills the distance grid from a start tile in the orthogonal facing order until the destination is dequeued (native
 * Search: the start has distance 1, a tile entered from a tile of distance d has d + 1).
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>}} grids city grids
 * @param {ArrayLike<number>} costGrid routing grid read by the rule
 * @param {number} rule ReachRule
 * @param {number} start grid index of the start tile
 * @param {number} destination grid index of the destination tile
 * @returns {boolean} true when the destination got a distance
 */
function fillDistances(grids, costGrid, rule, start, destination) {
  distance.fill(0);
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  const terrain = grids.terrain;
  const buildingIds = grids.buildingIds;
  while (head < tail) {
    const tile = queue[head++];
    if (tile === destination) break;
    const next = distance[tile] + 1;
    for (let k = 0; k < FILL_FACINGS.length; k += 1) {
      const cell = tile + FACING_DELTA[FILL_FACINGS[k]];
      if (cell < 0 || cell >= GRID_CELLS || distance[cell] !== 0) continue;
      if (rule !== ReachRule.unrestricted && !costAllowed(rule, costGrid[cell], terrain[cell], buildingIds?.[cell] ?? 0)) continue;
      distance[cell] = next;
      queue[tail++] = cell;
    }
  }
  return distance[destination] !== 0;
}

/**
 * Walks back from the destination to the start along the falling distances (native MapRouteBuildLand). Of the
 * neighbours with a smaller distance the first of the lowest wins; an equal distance wins when it lies in the general
 * direction of the start or when nothing was chosen yet.
 * @param {number} start grid index of the walker's tile
 * @param {number} destination grid index of the destination tile
 * @param {number} directions 4 for the orthogonal facings, 8 for all
 * @returns {Uint8Array | null} the facings from the start to the destination, or null without a route (a route of
 *   ROUTE_PATH_LIMIT steps or more counts as none)
 */
function buildPath(start, destination, directions) {
  let tile = destination;
  let x = destination % GRID_SIDE;
  let y = Math.floor(destination / GRID_SIDE);
  const toX = start % GRID_SIDE;
  const toY = Math.floor(start / GRID_SIDE);
  let best = distance[tile];
  if (best <= 0) return null;
  const stride = directions === 8 ? 1 : 2;
  let count = 0;
  let exclude = -1;
  while (best > 1) {
    best = distance[tile];
    const preferred = generalDirection(x, y, toX, toY) & 255;
    let chosen = -1;
    for (let d = 0; d < 8; d += stride) {
      if (d === exclude) continue;
      const cell = tile + FACING_DELTA[d];
      const value = cell >= 0 && cell < GRID_CELLS ? distance[cell] : 0;
      if (value === 0) continue;
      if (value < best || (value === best && (d === preferred || chosen === -1))) {
        chosen = d;
        best = value;
      }
    }
    if (chosen === -1) return null;
    tile += FACING_DELTA[chosen];
    x += FACING_DX[chosen];
    y += FACING_DY[chosen];
    exclude = (chosen + 4) & 7;
    reversePath[count++] = exclude;
    if (count >= ROUTE_PATH_LIMIT) return null;
  }
  const path = new Uint8Array(count);
  for (let i = 0; i < count; i += 1) path[i] = reversePath[count - 1 - i];
  return path;
}

/**
 * The fills a terrain usage tries, in native order (RouteToDestinationLive switch): each attempt names the routing grid,
 * the rule and whether a found route is built with the four orthogonal facings first. A later attempt runs only when
 * the earlier ones found no route.
 * @param {number} usage TerrainUsage
 * @returns {Array<{wall: boolean, rule: number, four: boolean}> | null} the attempts, or null for an unported usage
 */
function usageAttempts(usage) {
  switch (usage) {
    case TerrainUsage.walls: return [{ wall: true, rule: ReachRule.road, four: true }];
    case TerrainUsage.preferRoads:
      return [{ wall: false, rule: ReachRule.road, four: true }, { wall: false, rule: ReachRule.extendedExcludeThree, four: false }];
    case TerrainUsage.openTerrain:
      return [{ wall: false, rule: ReachRule.openTerrain, four: false }, { wall: false, rule: ReachRule.extended, four: false }];
    case TerrainUsage.roads: return [{ wall: false, rule: ReachRule.road, four: true }];
    case TerrainUsage.any: return [{ wall: false, rule: ReachRule.extended, four: false }];
    case TerrainUsage.soldier: return [{ wall: false, rule: ReachRule.costSix, four: false }];
    case TerrainUsage.roadsOrSite:
      return [{ wall: false, rule: ReachRule.roadOrFive, four: true }, { wall: false, rule: ReachRule.excludeThree, four: false }];
    case TerrainUsage.unrestricted: return [{ wall: false, rule: ReachRule.unrestricted, four: false }];
    default: return null;
  }
}

/**
 * Whether a terrain usage has a ported native search.
 * @param {number} usage TerrainUsage
 * @returns {boolean} true when nativeLandRoute handles the usage
 */
export function hasNativeLandRoute(usage) {
  return usageAttempts(usage) !== null;
}

/**
 * Finds the native land route of a walker: the facing of every step from its tile to the destination (native
 * WalkerRouteToDestinationLive land branch). The orthogonal build is tried first for the usages that ask for it, then
 * the eight-facing build over the same distance grid.
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>, citizenRouting?: ArrayLike<number>,
 *   wallRouting?: ArrayLike<number>}} grids city grids
 * @param {number} start grid index of the walker's tile
 * @param {number} destination grid index of the destination tile
 * @param {number} usage TerrainUsage of the walker
 * @returns {Uint8Array | null} the facings, or null without a route or for an unported usage or a missing grid
 */
export function nativeLandRoute(grids, start, destination, usage) {
  const attempts = usageAttempts(usage);
  if (!attempts || !grids?.terrain || start === destination) return null;
  let four = false;
  let found = false;
  for (const attempt of attempts) {
    const costGrid = attempt.wall ? grids.wallRouting : grids.citizenRouting;
    if (!costGrid && attempt.rule !== ReachRule.unrestricted) return null;
    if (fillDistances(grids, costGrid, attempt.rule, start, destination)) {
      found = true;
      four = attempt.four;
      break;
    }
  }
  if (!found) return null;
  let path = four ? buildPath(start, destination, 4) : null;
  if (!path || path.length === 0) path = buildPath(start, destination, 8);
  return path && path.length > 0 ? path : null;
}
