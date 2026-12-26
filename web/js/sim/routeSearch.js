/**
 * Native land route search of the walkers: a first-in first-out distance fill over the routing grid in the facing order
 * top, right, bottom, left, followed by the path build that walks back from the destination to the start along the
 * falling distances. Original owners: game/map/ReachabilityVariants.c (Search and the MapReachable variants),
 * game/map/RouteExtensions.c (MapReachableUnrestricted, MapReachableLandCostSix), game/map/RouteTargetsAndPaths.c
 * (MapRouteBuildLand) and the terrain usage switch of game/walker/RouteToDestinationLive.c.
 * The searches for the closest of several target tiles are here too (closestTargetRoute): the target variants of Search and
 * LandSearch, MapRouteFindRoad, MapRouteFindCitizenFallback, MapRouteFindLandFallback, MapRoutingCitizenFindFirstOfAny
 * (game/map/RoutingSearch.c), MapFindWeightedTargetLive (game/map/WeightedTargetLive.c) and the terrain usage switch of
 * game/walker/RouteClosest.c.
 *
 * The fills that test the fighting of friendly soldiers (Extended, ExcludeThree, RoadOrFive, ExtendedExcludeThree, CostSix and
 * the legion fill) read the walker tile chain (tileChain.js) as native MapNoFightingFriendly does; the attack usage
 * (MapRoutingWeightedDistances) tests the fighting of enemies (MapNoFightingEnemy), and the animal usage
 * (MapRoutingAnimalCanTravel, game/map/AnimalRouting.c) tests it on its left step only.
 * Without a tile chain no walker is known to fight.
 * The water routes of boats are not searched here: shipRouting.js ports them (findWaterRoute, the native water branch of
 * WalkerRouteToDestinationLive). Unresolved against the native code: the native MapNoFightingEnemy has no
 * guard against a self-linked chain entry and would not end, here the walk stops at it.
 */
import { generalDirection } from "./walkers.js";
import { ensureTileChain } from "./tileChain.js";
import { countRouteSearch, countWeightedSearch } from "./routeStatistics.js";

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
/** Grid steps of those facings. */
const FILL_STEPS = Int32Array.from(FILL_FACINGS, (facing) => FACING_DELTA[facing]);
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
  nonnegative: 9, legionTarget: 10,
});

/** Rules whose fill refuses tiles where a friendly soldier fights (native checkFighting of Search, restricted of LandSearch). */
const FIGHTING_RULES = new Set([
  ReachRule.excludeThree, ReachRule.roadOrFive, ReachRule.extended, ReachRule.extendedExcludeThree, ReachRule.costSix,
  ReachRule.legionTarget,
]);
/** Walker action of a fighting walker (WalkerMotionIds.h WalkerActionFighting). */
const ACTION_FIGHTING = 5;
/** Last index of the native fill ring (51984 cells, native 51983). */
const RING_LAST = GRID_CELLS - 1;
/** Native step limit of the weighted fill of the attack usage. */
const WEIGHTED_STEP_LIMIT = 100000;
/** Extra distance of a tile of routing class 3 and of class 1 in the weighted fill. */
const WEIGHT_CLASS_THREE = 40;
const WEIGHT_CLASS_ONE = 10;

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
    case ReachRule.nonnegative: return cost >= 0;
    case ReachRule.legionTarget:
      if (!(cost >= 0 || cost === -3 || (cost === -1 && (flags & TERRAIN_RUBBLE) !== 0))) return false;
      return cost !== 1 && cost !== 3 && (cost <= 4 || cost === 6);
    default: {
      if (!(cost >= 0 || cost === -3 || (cost === -1 && (flags & TERRAIN_RUBBLE) !== 0))) return false;
      if (rule === ReachRule.costSix) return cost <= 4 || cost === 6;
      if (rule === ReachRule.extendedExcludeThree && cost === 3) return false;
      return cost <= 4;
    }
  }
}

/**
 * Tells whether no soldier of the given side fights on a tile (native MapNoFightingFriendly and MapNoFightingEnemy,
 * game/map/WaterTargets.c): the walkers of the tile chain are visited from the head of the tile.
 * @param {{gridHeads: Int16Array, walkers: Array<Object>} | null} chain walker tile chain, or null when none is known
 * @param {number} tile grid index
 * @param {number} friendly 1 to test friendly fighters, 0 to test enemy fighters
 * @returns {boolean} true when no walker of that side fights on the tile
 */
function noFighting(chain, tile, friendly) {
  if (!chain) return true;
  let id = chain.gridHeads[tile] ?? 0;
  if (id <= 0) return true;
  do {
    const walker = chain.walkers[id];
    if (walker && walker.isFriendly === friendly && walker.actionState === ACTION_FIGHTING) return false;
    const next = walker?.nextWalkerIdOnSameTile ?? 0;
    if (id === next) return true;
    id = next;
  } while (id !== 0);
  return true;
}

/**
 * Fills the distance grid from a start tile in the orthogonal facing order until the destination is dequeued (native
 * Search: the start has distance 1, a tile entered from a tile of distance d has d + 1). The rules that test fighting
 * refuse a tile with a fighting friendly soldier before they read its cost.
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>}} grids city grids
 * @param {ArrayLike<number>} costGrid routing grid read by the rule
 * @param {number} rule ReachRule
 * @param {number} start grid index of the start tile
 * @param {number} destination grid index of the destination tile
 * @param {{gridHeads: Int16Array, walkers: Array<Object>} | null} chain walker tile chain for the fighting test
 * @returns {boolean} true when the destination got a distance
 */
function fillDistances(grids, costGrid, rule, start, destination, chain) {
  countRouteSearch();
  distance.fill(0);
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  const terrain = grids.terrain;
  const buildingIds = grids.buildingIds;
  const fighting = FIGHTING_RULES.has(rule);
  while (head < tail) {
    const tile = queue[head++];
    if (tile === destination) break;
    const next = distance[tile] + 1;
    for (let k = 0; k < FILL_FACINGS.length; k += 1) {
      const cell = tile + FACING_DELTA[FILL_FACINGS[k]];
      if (cell < 0 || cell >= GRID_CELLS || distance[cell] !== 0) continue;
      if (fighting && !noFighting(chain, cell, 1)) continue;
      if (rule !== ReachRule.unrestricted && !costAllowed(rule, costGrid[cell], terrain[cell], buildingIds?.[cell] ?? 0)) continue;
      distance[cell] = next;
      queue[tail++] = cell;
    }
  }
  return distance[destination] !== 0;
}

/**
 * Whether a tile of the citizen grid lets an animal walk (native LandPassable): classes 0 or more and -3, except 1 and 3.
 * @param {number} cost signed routing class
 * @returns {boolean} true when the tile is passable
 */
function animalPassable(cost) {
  return (cost >= 0 || cost === -3) && cost !== 1 && cost !== 3;
}

/**
 * The animal fill (native MapRoutingAnimalCanTravel): a first-in first-out fill over the citizen grid in the facing
 * order top, right, bottom, left, where only the left step tests the fighting of friendly soldiers.
 * @param {ArrayLike<number>} costGrid citizen routing grid
 * @param {number} start grid index of the start tile
 * @param {number} destination grid index of the destination tile
 * @param {{gridHeads: Int16Array, walkers: Array<Object>} | null} chain walker tile chain
 * @returns {boolean} true when the destination got a distance
 */
function fillAnimal(costGrid, start, destination, chain) {
  countRouteSearch();
  distance.fill(0);
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  while (head < tail) {
    const tile = queue[head++];
    if (tile === destination) break;
    const next = distance[tile] + 1;
    for (let k = 0; k < FILL_FACINGS.length; k += 1) {
      const cell = tile + FACING_DELTA[FILL_FACINGS[k]];
      if (cell < 0 || cell >= GRID_CELLS || distance[cell] !== 0) continue;
      if (k === FILL_FACINGS.length - 1 && !noFighting(chain, cell, 1)) continue;
      if (!animalPassable(costGrid[cell])) continue;
      distance[cell] = next;
      queue[tail++] = cell;
    }
  }
  return distance[destination] !== 0;
}

/**
 * Picks the queue entry with the smallest distance (native PickCheapest of MapRoutingWeightedDistances): the scan starts
 * after the head, stops at the first entry not above the best cost seen so far, and follows the ring when the queue wraps.
 * @param {number} head ring index of the queue head
 * @param {number} tail ring index after the last queued entry
 * @param {{value: number}} best the best cost so far (updated)
 * @returns {number} ring index of the chosen entry
 */
function pickCheapest(head, tail, best) {
  let pick = head;
  let cost = distance[queue[head]];
  if (best.value >= cost) return pick;
  if (head < tail) {
    for (let i = head + 1; i < tail; i += 1) {
      const value = distance[queue[i]];
      if (value < cost) {
        cost = value;
        pick = i;
        if (value <= best.value) break;
      }
    }
    best.value = cost;
    return pick;
  }
  for (let i = head + 1; i < GRID_CELLS; i += 1) {
    const value = distance[queue[i]];
    if (value < cost) {
      cost = value;
      pick = i;
      if (value <= best.value) {
        best.value = cost;
        return pick;
      }
    }
  }
  if (best.value < cost) {
    for (let i = 0; i < tail; i += 1) {
      const value = distance[queue[i]];
      if (value < cost) {
        cost = value;
        pick = i;
      }
    }
  }
  best.value = cost;
  return pick;
}

/**
 * The weighted fill of the attack usage (native MapRoutingWeightedDistances without a building): the cheapest queued tile
 * is expanded first over the noncitizen grid, classes 0 to 4 enter (class 3 costs 40 more, class 1 costs 10 more) and a
 * tile where an enemy fights is refused. The fill ends at the destination or after the step limit.
 * @param {ArrayLike<number>} costGrid noncitizen routing grid
 * @param {number} start grid index of the start tile
 * @param {number} destination grid index of the destination tile
 * @param {{gridHeads: Int16Array, walkers: Array<Object>} | null} chain walker tile chain
 * @param {number} [limit] step limit of the fill (default: the attack limit)
 * @returns {boolean} true when the destination got a distance
 */
function fillWeighted(costGrid, start, destination, chain, limit = WEIGHTED_STEP_LIMIT) {
  countWeightedSearch();
  distance.fill(0);
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  const best = { value: 0 };
  let steps = 0;
  do {
    const pick = pickCheapest(head, tail, best);
    const tile = queue[pick];
    if (pick !== head) queue[pick] = queue[head];
    steps += 1;
    if (tile === destination || steps > limit) break;
    const next = distance[tile] + 1;
    for (let k = 0; k < FILL_FACINGS.length; k += 1) {
      const cell = tile + FACING_DELTA[FILL_FACINGS[k]];
      if (cell < 0 || cell >= GRID_CELLS || distance[cell] !== 0 || !noFighting(chain, cell, 0)) continue;
      const cost = costGrid[cell];
      if (cost < 0 || cost >= 5) continue;
      distance[cell] = next + (cost === 3 ? WEIGHT_CLASS_THREE : cost === 1 ? WEIGHT_CLASS_ONE : 0);
      queue[tail] = cell;
      tail += 1;
      if (tail > RING_LAST) tail = 0;
    }
    head += 1;
    if (head > RING_LAST) head = 0;
  } while (head !== tail);
  return distance[destination] !== 0;
}

/**
 * Tells whether an animal can walk from one tile to another (native MapRoutingAnimalCanTravel over the citizen grid).
 * @param {Object} grids city grids with citizenRouting
 * @param {number} start grid index of the start tile
 * @param {number} destination grid index of the destination tile
 * @param {Object | null} [state] city state for the fighting test of the walker tile chain
 * @returns {boolean} true when the destination is reachable
 */
export function animalCanTravel(grids, start, destination, state = null) {
  if (!grids?.citizenRouting) return false;
  const chain = (state ? ensureTileChain(state) : null) ?? grids.tileChain ?? null;
  return fillAnimal(grids.citizenRouting, start, destination, chain);
}

/**
 * Whether a destination is reachable under one cost rule (native MapReachableLandOpenTerrain and
 * MapReachableLandExtended, the land searches of the amphibious animals).
 * @param {Object} grids city grids with terrain, buildingIds and citizenRouting
 * @param {number} start grid index of the start tile
 * @param {number} destination grid index of the destination tile
 * @param {number} rule ReachRule of the fill
 * @param {Object | null} [state] city state for the fighting test of the walker tile chain
 * @returns {boolean} true when the destination got a distance
 */
export function landReachable(grids, start, destination, rule, state = null) {
  if (!grids?.citizenRouting || !grids.terrain) return false;
  const chain = (state ? ensureTileChain(state) : null) ?? grids.tileChain ?? null;
  return fillDistances(grids, grids.citizenRouting, rule, start, destination, chain);
}

/**
 * Fills the distances over the noncitizen routing grid from a tile without a destination, every tile with a non-negative
 * cost being entered (native MapReachableCitizen, whose "citizen routes" are the noncitizen grid, called with a destination
 * outside the map as BuildEnemyRouting does). The result is the shared distance grid.
 * @param {Object} grids city grids with terrain and noncitizenRouting
 * @param {number} start grid index of the start tile
 * @param {Object | null} [state] city state for the fighting test of the walker tile chain
 * @returns {Int32Array | null} the shared distance grid (0 where not reached), or null without the routing grid
 */
export function nonnegativeDistancesFrom(grids, start, state = null) {
  if (!grids?.noncitizenRouting || !grids.terrain) return null;
  const chain = (state ? ensureTileChain(state) : null) ?? grids.tileChain ?? null;
  fillDistances(grids, grids.noncitizenRouting, ReachRule.nonnegative, start, -1, chain);
  return distance;
}

/**
 * Fills the weighted distances from a tile with a step limit and no destination (native MapRoutingWeightedDistances
 * called with a destination outside the map, as FormationEnemyMoveTo does). The result is the shared distance grid.
 * @param {Object} grids city grids with noncitizenRouting
 * @param {number} start grid index of the start tile
 * @param {number} limit step limit of the fill
 * @param {Object | null} [state] city state for the fighting test of the walker tile chain
 * @returns {Int32Array | null} the distance grid (0 where not reached), or null without the routing grid
 */
export function weightedDistancesFrom(grids, start, limit, state = null) {
  if (!grids?.noncitizenRouting) return null;
  const chain = (state ? ensureTileChain(state) : null) ?? grids.tileChain ?? null;
  fillWeighted(grids.noncitizenRouting, start, -1, chain, limit);
  return distance;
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
 * The fills a terrain usage tries, in native order (RouteToDestinationLive switch): each attempt names the search (a
 * rule fill, the animal fill or the weighted fill), the routing grid, the rule and whether a found route is built with the
 * four orthogonal facings first. A later attempt runs only when the earlier ones found no route.
 * @param {number} usage TerrainUsage
 * @returns {Array<{search: string, grid: string, rule: number, four: boolean}> | null} the attempts, or null for a value that is no usage
 */
function usageAttempts(usage) {
  const fill = (grid, rule, four) => ({ search: "fill", grid, rule, four });
  switch (usage) {
    case TerrainUsage.attack:
      return [{ search: "weighted", grid: "noncitizen", rule: 0, four: false }, fill("noncitizen", ReachRule.nonnegative, false)];
    case TerrainUsage.walls: return [fill("wall", ReachRule.road, true)];
    case TerrainUsage.animal: return [{ search: "animal", grid: "citizen", rule: 0, four: false }];
    case TerrainUsage.preferRoads:
      return [fill("citizen", ReachRule.road, true), fill("citizen", ReachRule.extendedExcludeThree, false)];
    case TerrainUsage.openTerrain:
      return [fill("citizen", ReachRule.openTerrain, false), fill("citizen", ReachRule.extended, false)];
    case TerrainUsage.roads: return [fill("citizen", ReachRule.road, true)];
    case TerrainUsage.any: return [fill("citizen", ReachRule.extended, false)];
    case TerrainUsage.legion: return [fill("citizen", ReachRule.legionTarget, false)];
    case TerrainUsage.soldier: return [fill("citizen", ReachRule.costSix, false)];
    case TerrainUsage.roadsOrSite:
      return [fill("citizen", ReachRule.roadOrFive, true), fill("citizen", ReachRule.excludeThree, false)];
    case TerrainUsage.unrestricted: return [fill("citizen", ReachRule.unrestricted, false)];
    default: return null;
  }
}

/**
 * Whether a terrain usage has a native search.
 * @param {number} usage TerrainUsage
 * @returns {boolean} true when nativeLandRoute handles the usage
 */
export function hasNativeLandRoute(usage) {
  return usageAttempts(usage) !== null;
}

/** Routing grid of each attempt grid name. */
const GRID_FIELD = Object.freeze({ citizen: "citizenRouting", noncitizen: "noncitizenRouting", wall: "wallRouting" });

/**
 * Finds the native land route of a walker: the facing of every step from its tile to the destination (native
 * WalkerRouteToDestinationLive land branch). The orthogonal build is tried first for the usages that ask for it, then
 * the eight-facing build over the same distance grid.
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>, citizenRouting?: ArrayLike<number>,
 *   noncitizenRouting?: ArrayLike<number>, wallRouting?: ArrayLike<number>, tileChain?: Object}} grids city grids
 * @param {number} start grid index of the walker's tile
 * @param {number} destination grid index of the destination tile
 * @param {number} usage TerrainUsage of the walker
 * @param {Object | null} [state] city state; its walker tile chain serves the fighting tests (without it the chain of
 *   the grids is used when one exists)
 * @returns {Uint8Array | null} the facings, or null without a route, without a usage or with a missing grid
 */
export function nativeLandRoute(grids, start, destination, usage, state = null) {
  const attempts = usageAttempts(usage);
  // A walker on its destination tile searches too (the fill is counted); its route has no step.
  if (!attempts || !grids?.terrain) return null;
  const chain = (state ? ensureTileChain(state) : null) ?? grids.tileChain ?? null;
  let four = false;
  let found = false;
  for (const attempt of attempts) {
    const costGrid = grids[GRID_FIELD[attempt.grid]];
    if (!costGrid && attempt.rule !== ReachRule.unrestricted) return null;
    let reached;
    if (attempt.search === "weighted") reached = fillWeighted(costGrid, start, destination, chain);
    else if (attempt.search === "animal") reached = fillAnimal(costGrid, start, destination, chain);
    else reached = fillDistances(grids, costGrid, attempt.rule, start, destination, chain);
    if (reached) {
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

/** Number of the target on each tile (1 based, 0 for none) during a target search; empty between the searches. */
const targetNumbers = new Int32Array(GRID_CELLS);

/**
 * Marks the target tiles for a search. The native compares every tile with the targets from the last one, so of several
 * targets on one tile the last listed wins.
 * @param {ArrayLike<number>} targets grid indices of the target tiles
 * @returns {void}
 */
function markTargets(targets) {
  for (let i = 0; i < targets.length; i += 1) targetNumbers[targets[i]] = i + 1;
}

/**
 * Takes the marks of a search away.
 * @param {ArrayLike<number>} targets the marked targets
 * @returns {void}
 */
function clearTargets(targets) {
  for (let i = 0; i < targets.length; i += 1) targetNumbers[targets[i]] = 0;
}

/**
 * Fills the distance grid from a start tile until one of the target tiles is dequeued (native Search and LandSearch with
 * several targets, MapRouteFindRoad, MapRouteFindCitizenFallback and MapRoutingCitizenFindFirstOfAny, which differ in
 * the routing grid and the cost rule). The search is counted also without a target.
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>}} grids city grids
 * @param {ArrayLike<number>} costGrid routing grid read by the rule
 * @param {number} rule ReachRule
 * @param {number} start grid index of the start tile
 * @param {ArrayLike<number>} targets grid indices of the target tiles
 * @param {{gridHeads: Int16Array, walkers: Array<Object>} | null} chain walker tile chain for the fighting test
 * @returns {number} the 1 based index of the target reached first, or 0 when none is reached
 */
function fillToTargets(grids, costGrid, rule, start, targets, chain) {
  countRouteSearch();
  /* The native fills its grid without a target too, but nothing reads the distances of a search that found none. */
  if (targets.length === 0) return 0;
  markTargets(targets);
  const reached = rule === ReachRule.road ? fillRoadToMarks(costGrid, start) : fillToMarks(grids, costGrid, rule, start, chain);
  clearTargets(targets);
  return reached;
}

/**
 * The fill of fillToTargets over the marked targets.
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>}} grids city grids
 * @param {ArrayLike<number>} costGrid routing grid read by the rule
 * @param {number} rule ReachRule
 * @param {number} start grid index of the start tile
 * @param {{gridHeads: Int16Array, walkers: Array<Object>} | null} chain walker tile chain for the fighting test
 * @returns {number} the 1 based index of the target reached first, or 0 when none is reached
 */
function fillToMarks(grids, costGrid, rule, start, chain) {
  distance.fill(0);
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  const terrain = grids.terrain;
  const buildingIds = grids.buildingIds;
  const fighting = FIGHTING_RULES.has(rule);
  while (head < tail) {
    const tile = queue[head++];
    const reached = targetNumbers[tile];
    if (reached) return reached;
    const next = distance[tile] + 1;
    for (let k = 0; k < FILL_FACINGS.length; k += 1) {
      const cell = tile + FACING_DELTA[FILL_FACINGS[k]];
      if (cell < 0 || cell >= GRID_CELLS || distance[cell] !== 0) continue;
      if (fighting && !noFighting(chain, cell, 1)) continue;
      if (!costAllowed(rule, costGrid[cell], terrain[cell], buildingIds?.[cell] ?? 0)) continue;
      distance[cell] = next;
      queue[tail++] = cell;
    }
  }
  return 0;
}

/**
 * The fill of fillToTargets for the road rule, which most searches of a tick use: the rule only reads the routing cost
 * (0 to 2, as in costAllowed) and tests no fighting.
 * @param {ArrayLike<number>} costGrid routing grid
 * @param {number} start grid index of the start tile
 * @returns {number} the 1 based index of the target reached first, or 0 when none is reached
 */
function fillRoadToMarks(costGrid, start) {
  distance.fill(0);
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  while (head < tail) {
    const tile = queue[head];
    head += 1;
    const reached = targetNumbers[tile];
    if (reached !== 0) return reached;
    const next = distance[tile] + 1;
    for (let k = 0; k < FILL_STEPS.length; k += 1) {
      const cell = tile + FILL_STEPS[k];
      if (cell < 0 || cell >= GRID_CELLS || distance[cell] !== 0) continue;
      const cost = costGrid[cell];
      if (!(cost >= 0 && cost <= 2)) continue;
      distance[cell] = next;
      queue[tail] = cell;
      tail += 1;
    }
  }
  return 0;
}

/**
 * The land fallback search for the closest target (native MapRouteFindLandFallback): every target tile is marked with a
 * negative value first, and the fill over the citizen grid (the extended rule without class 3, no tile where a friendly
 * soldier fights) ends when it steps onto a marked tile. The step to the left returns before the tile gets its distance,
 * so the path build finds no route to such a target. Without a target the search is not counted.
 * @param {{terrain: ArrayLike<number>, citizenRouting: ArrayLike<number>}} grids city grids
 * @param {number} start grid index of the start tile
 * @param {ArrayLike<number>} targets grid indices of the target tiles
 * @param {{gridHeads: Int16Array, walkers: Array<Object>} | null} chain walker tile chain for the fighting test
 * @returns {number} the 1 based index of the target reached first, or 0 when none is reached
 */
function findLandFallback(grids, start, targets, chain) {
  distance.fill(0);
  if (targets.length <= 0) return 0;
  for (let i = 0; i < targets.length; i += 1) distance[targets[i]] = -1 - i;
  countRouteSearch();
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  const costGrid = grids.citizenRouting;
  const terrain = grids.terrain;
  const lastFacing = FILL_FACINGS.length - 1;
  while (head < tail) {
    const tile = queue[head++];
    const next = distance[tile] + 1;
    for (let k = 0; k < FILL_FACINGS.length; k += 1) {
      const cell = tile + FACING_DELTA[FILL_FACINGS[k]];
      if (cell < 0 || cell >= GRID_CELLS || distance[cell] > 0) continue;
      if (!noFighting(chain, cell, 1)) continue;
      if (!costAllowed(ReachRule.extendedExcludeThree, costGrid[cell], terrain[cell], 0)) continue;
      const marked = -1 - distance[cell];
      if (k === lastFacing && marked >= 0) return marked + 1;
      distance[cell] = next;
      if (marked >= 0) return marked + 1;
      queue[tail++] = cell;
    }
  }
  return 0;
}

/**
 * The weighted search for the closest target of the attack usage (native MapFindWeightedTargetLive without a building):
 * the cheapest queued tile is expanded first over the noncitizen grid, classes 0 to 4 enter (class 3 costs 40 more, class 1
 * costs 10 more), a tile where an enemy fights is refused, and the search gives up after the step limit.
 * @param {ArrayLike<number>} costGrid noncitizen routing grid
 * @param {number} start grid index of the start tile
 * @param {ArrayLike<number>} targets grid indices of the target tiles
 * @param {{gridHeads: Int16Array, walkers: Array<Object>} | null} chain walker tile chain for the fighting test
 * @param {number} [limit] step limit of the search (default: the attack limit)
 * @returns {number} the 1 based index of the target reached first, or 0 when none is reached
 */
function findWeightedTarget(costGrid, start, targets, chain, limit = WEIGHTED_STEP_LIMIT) {
  markTargets(targets);
  const reached = findWeightedMark(costGrid, start, chain, limit);
  clearTargets(targets);
  return reached;
}

/**
 * The search of findWeightedTarget over the marked targets.
 * @param {ArrayLike<number>} costGrid noncitizen routing grid
 * @param {number} start grid index of the start tile
 * @param {{gridHeads: Int16Array, walkers: Array<Object>} | null} chain walker tile chain for the fighting test
 * @param {number} limit step limit of the search
 * @returns {number} the 1 based index of the target reached first, or 0 when none is reached
 */
function findWeightedMark(costGrid, start, chain, limit) {
  countWeightedSearch();
  distance.fill(0);
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  const best = { value: 0 };
  let steps = 0;
  do {
    const pick = pickCheapest(head, tail, best);
    const tile = queue[pick];
    if (pick !== head) queue[pick] = queue[head];
    const reached = targetNumbers[tile];
    if (reached) return reached;
    steps += 1;
    if (steps > limit) return 0;
    const next = distance[tile] + 1;
    for (let k = 0; k < FILL_FACINGS.length; k += 1) {
      const cell = tile + FACING_DELTA[FILL_FACINGS[k]];
      if (cell < 0 || cell >= GRID_CELLS || distance[cell] !== 0 || !noFighting(chain, cell, 0)) continue;
      const cost = costGrid[cell];
      if (cost < 0 || cost >= 5) continue;
      distance[cell] = next + (cost === 3 ? WEIGHT_CLASS_THREE : cost === 1 ? WEIGHT_CLASS_ONE : 0);
      queue[tail] = cell;
      tail += 1;
      if (tail > RING_LAST) tail = 0;
    }
    head += 1;
    if (head > RING_LAST) head = 0;
  } while (head !== tail);
  return 0;
}

/**
 * Finds the closest of several target tiles for a walker and the route to it (the land branch of native
 * WalkerRouteToClosest): the terrain usage picks the search, and the route is built over the distances the search left,
 * with the four orthogonal facings first for the road and wall usages. A target can be chosen without a route to it.
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>, citizenRouting?: ArrayLike<number>,
 *   noncitizenRouting?: ArrayLike<number>, wallRouting?: ArrayLike<number>, tileChain?: Object}} grids city grids
 * @param {number} start grid index of the walker's tile
 * @param {ArrayLike<number>} targets grid indices of the target tiles
 * @param {number} usage TerrainUsage of the walker
 * @param {Object | null} [state] city state; its walker tile chain serves the fighting tests
 * @returns {{choice: number, path: Uint8Array | null}} the 1 based index of the chosen target (0 when none is reached, the
 *   usage has no search or its grid is missing) and the facings of the route (null when none could be built)
 */
export function closestTargetRoute(grids, start, targets, usage, state = null) {
  const none = { choice: 0, path: null };
  if (!grids?.terrain) return none;
  const chain = (state ? ensureTileChain(state) : null) ?? grids.tileChain ?? null;
  const land = grids.citizenRouting;
  let choice = 0;
  let eight = true;
  switch (usage) {
    case TerrainUsage.attack:
      if (!grids.noncitizenRouting) return none;
      choice = findWeightedTarget(grids.noncitizenRouting, start, targets, chain);
      if (!choice) choice = fillToTargets(grids, grids.noncitizenRouting, ReachRule.nonnegative, start, targets, chain);
      break;
    case TerrainUsage.walls:
      if (!grids.wallRouting) return none;
      eight = false;
      choice = fillToTargets(grids, grids.wallRouting, ReachRule.road, start, targets, chain);
      break;
    case TerrainUsage.any:
    case TerrainUsage.animal:
      if (!land) return none;
      choice = fillToTargets(grids, land, ReachRule.extended, start, targets, chain);
      break;
    case TerrainUsage.roads:
    case TerrainUsage.preferRoads:
      if (!land) return none;
      eight = false;
      choice = fillToTargets(grids, land, ReachRule.road, start, targets, chain);
      if (!choice && usage === TerrainUsage.preferRoads) {
        eight = true;
        choice = findLandFallback(grids, start, targets, chain);
      }
      break;
    case TerrainUsage.legion:
      if (!land) return none;
      choice = fillToTargets(grids, land, ReachRule.legionTarget, start, targets, chain);
      break;
    case TerrainUsage.soldier:
      if (!land) return none;
      choice = fillToTargets(grids, land, ReachRule.costSix, start, targets, chain);
      break;
    default:
      return none;
  }
  if (!choice) return none;
  const destination = targets[choice - 1];
  let path = eight ? null : buildPath(start, destination, 4);
  if (!path || path.length === 0) path = buildPath(start, destination, 8);
  return { choice, path: path && path.length > 0 ? path : null };
}
