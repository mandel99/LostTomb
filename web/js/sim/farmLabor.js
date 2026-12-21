/**
 * Laborers at the floodplain farms: the farm candidates and the farm assignment of the laborer's work search, and the
 * arrival at a farm that gives the farm its workers. Original owners: game/walker/LaborerWorkLive.c (CollectFarms,
 * Assign, the retry loop of LaborerFindWorkLive), game/walker/RecordQueries.c (LaborerArriveAtFarm) and
 * game/map/ReachabilityVariants.c (MapReachableLandRoad, used as the route test of a farm).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { isFarmType, onFloodplain } from "./farmTypes.js";
import { FloodState } from "./flood.js";
import { findRoadAccess } from "./walkerSpawn.js";
import { findRoadWithin } from "./walkerTypes/common.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";

/** Largest distance of a farm candidate (CollectFarms), the farm labor days limit, and the candidate table size. */
const FARM_DISTANCE_LIMIT = 40;
const FARM_LABOR_DAYS_LIMIT = 48;
const CANDIDATE_LIMIT = 500;
/** Initial nearest-distance bound of the search. */
const NO_DISTANCE = 10000;
/** Road radius of the farm assignment. */
const FARM_ROAD_RADIUS = 2;
/** Labor days of the camp and of the farm after a laborer arrives (LaborerArriveAtFarm). */
const CAMP_LABOR_DAYS = 32;
const FARM_LABOR_DAYS = 96;
/** Laborer action state while walking to a farm (WalkerActionIds.h LaborerActionGoingToFarm). */
const GOING_TO_FARM = 10;
/** Labor days a laborer arrival leaves on a camp whose site is no farm (LaborerArriveAtFarm). */
const MONUMENT_LABOR_DAYS = 32;
/** Map side, ring size of the reachability queue and the routing cost range of a road (ReachRoad: 0 to 2). */
const GRID_SIDE = 228;
const ROAD_COST_MAX = 2;
const STEPS = Object.freeze([-GRID_SIDE, 1, GRID_SIDE, -1]);

/**
 * Whether a land road connects two tiles (MapReachableLandRoad): a flood fill over the land routing grid from the first
 * tile that enters tiles with a cost from 0 to 2, up to the destination tile.
 * @param {Object} state city state with grids.noncitizenRouting and gridStart
 * @param {number} x start column
 * @param {number} y start row
 * @param {number} destX destination column
 * @param {number} destY destination row
 * @returns {boolean} true when the destination is reached
 */
export function reachableLandRoad(state, x, y, destX, destY) {
  const routing = state.grids?.noncitizenRouting;
  if (!routing) return false;
  const origin = state.gridStart ?? state.mapOrigin ?? 0;
  const source = mapTileGridIndex(x, y, origin);
  const destination = mapTileGridIndex(destX, destY, origin);
  const visited = new Uint8Array(routing.length);
  const queue = [source];
  visited[source] = 1;
  for (let head = 0; head < queue.length; head += 1) {
    const tile = queue[head];
    if (tile === destination) return true;
    for (const step of STEPS) {
      const next = tile + step;
      if (next < 0 || next >= routing.length || visited[next] !== 0) continue;
      const cost = routing[next];
      if (cost < 0 || cost > ROAD_COST_MAX) continue;
      visited[next] = 1;
      queue.push(next);
    }
  }
  return false;
}

/**
 * Whether a farm's resource is stopped by the city (BuildingResourceIsPermitted, which the farm search skips).
 * @param {Object} state city state with city.resourcePermissions
 * @param {Object} building farm record
 * @returns {boolean} true when the permission word is nonzero
 */
function resourceStopped(state, building) {
  return (state.city?.resourcePermissions?.[building.resourceId] ?? 0) !== 0;
}

/**
 * Farms a laborer may walk to (CollectFarms): in use, on floodplain, without a laborer, resource not stopped, with a
 * road, no more than 40 tiles away, no locusts and fewer than 48 labor days.
 * @param {Object} state city state with buildings, grids and locustCountdown
 * @param {Object} walker laborer walker record
 * @returns {Array<number>} building ids in building order, at most 499
 */
function collectFarms(state, walker) {
  const ids = [];
  const last = Math.min(state.highestBuildingId ?? state.buildings.length - 1, state.buildings.length - 1);
  const origin = state.gridStart ?? state.mapOrigin ?? 0;
  for (let id = 1; id <= last; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !isFarmType(b.buildingType) || !onFloodplain(state, id) ||
        b.farmLaborerId !== 0 || resourceStopped(state, b) || b.distanceFromEntry === 0 ||
        !findRoadAccess(state.grids, b, origin, state)) continue;
    if (Math.max(Math.abs(walker.x - b.x), Math.abs(walker.y - b.y)) > FARM_DISTANCE_LIMIT ||
        (state.locustCountdown ?? 0) > 0 || b.farmLaborDays >= FARM_LABOR_DAYS_LIMIT) continue;
    ids.push(id);
    if (ids.length >= CANDIDATE_LIMIT) ids.length = CANDIDATE_LIMIT - 1;
  }
  return ids;
}

/**
 * Sends a laborer to a farm (the farm branch of Assign): the farm needs a road within 2 tiles, whose tile becomes the
 * destination; otherwise the laborer dies.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {number} id farm building id
 * @returns {void}
 */
function assignFarm(state, walker, id) {
  const b = state.buildings[id];
  const road = findRoadWithin(state, b.x, b.y, b.size, FARM_ROAD_RADIUS);
  if (!road) {
    walker.state = WalkerState.Dead;
    return;
  }
  b.farmLaborerId = walker.id;
  walker.entertainmentBuildingId = id;
  walker.actionState = GOING_TO_FARM;
  walker.destinationX = road.x;
  walker.destinationY = road.y;
  walker.destinationGridOffset = mapTileGridIndex(road.x, road.y, state.gridStart ?? 0);
  walker.roamLength = 0;
}

/**
 * The farm part of the laborer's work search (LaborerFindWorkLive): farms are candidates unless the flood is imminent,
 * rising or at its crest. The nearest farm wins (distance plus the farm labor days); a farm without a land route is
 * marked (farmLaborerId -1) and the search repeats without it. With no farm candidate the caller looks at the monuments.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @returns {boolean} true when the farm search ended the work search (the laborer is sent or dead)
 */
export function findFarmWork(state, walker) {
  const floodState = state.flood?.state;
  if (floodState === FloodState.Imminent || floodState === FloodState.Rising || floodState === FloodState.Crest) return false;
  if ((state.highestBuildingId ?? state.buildings.length - 1) < 1) return false;
  for (;;) {
    const candidates = collectFarms(state, walker);
    if (candidates.length === 0) return false;
    let best = 0;
    let bestDistance = NO_DISTANCE;
    let retry = false;
    for (const id of candidates) {
      const b = state.buildings[id];
      const distance = Math.max(Math.abs(walker.x - b.x), Math.abs(walker.y - b.y)) + b.farmLaborDays;
      if (distance >= bestDistance) continue;
      if (!reachableLandRoad(state, walker.x, walker.y, b.roadAccessX, b.roadAccessY)) {
        b.farmLaborerId = -1;
        retry = true;
        continue;
      }
      bestDistance = distance;
      best = id;
    }
    if (best) {
      assignFarm(state, walker, best);
      return true;
    }
    if (!retry) {
      walker.state = WalkerState.Dead;
      return true;
    }
  }
}

/**
 * Clears the farm marks of a failed route search (the last loop of LaborerFindWorkLive): farmLaborerId -1 becomes 0.
 * @param {Object} state city state
 * @returns {void}
 */
export function clearFarmMarks(state) {
  const last = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id <= last; id += 1) {
    const b = state.buildings[id];
    if (b && b.state === BuildingState.InUse && isFarmType(b.buildingType) && b.farmLaborerId < 0) b.farmLaborerId = 0;
  }
}

/**
 * A laborer arrives at its farm (LaborerArriveAtFarm). A site that is not a farm sets the monument labor days of the
 * camp. At a farm the laborer ends; without locusts the camp and the farm get their labor days, the farm counts the
 * laborer and gets its full laborer count as workers.
 * @param {Object} state city state with buildings and foodConfig.laborersOf
 * @param {Object} walker laborer walker record (entertainmentBuildingId names the farm, buildingId the camp)
 * @returns {void}
 */
export function laborerArriveAtFarm(state, walker) {
  const destination = state.buildings[walker.entertainmentBuildingId];
  const source = state.buildings[walker.buildingId];
  if (!destination || !isFarmType(destination.buildingType)) {
    if (source) source.monumentLaborDays = MONUMENT_LABOR_DAYS;
    return;
  }
  walker.state = WalkerState.Dead;
  if ((state.locustCountdown ?? 0) !== 0) return;
  if (source) source.farmLaborDays = CAMP_LABOR_DAYS;
  destination.farmLaborDays = FARM_LABOR_DAYS;
  destination.assignedWalkerCount += 1;
  destination.farmLaborerId = 0;
  destination.numWorkers = state.foodConfig?.laborersOf(destination.buildingType) ?? 0;
}
