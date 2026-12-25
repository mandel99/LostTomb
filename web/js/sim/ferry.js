/**
 * Ferry crossings: the shore pattern of a landing, the crossing scan from a landing across the water, the water
 * distance field and the four-way path over it, and the ferry boat walker (WalkerFerryActionLive).
 *
 * Original owners: game/map/FerryRouting.c (MapShorePattern, MapFerryWaterDistances, MapWaterPath4dir),
 * game/map/FerryCrossingLive.c (FerryScanCrossing), game/walker/NavalWalkersLive.c (WalkerFerryActionLive and its
 * helpers), game/walker/WalkerMotionIds.h (ferry action states).
 *
 * Landing geometry (shore patterns, water tile beside a landing, road access) lives in ferryLanding.js and the ring
 * tables in ringTables.js. Linking a landing pair (linkFerryLanding), its crossing road (ferryUpdateTiles), the
 * queues and the boarding and unloading of passengers, and the boat spawn (spawnFerryBoat, stepFerryBoats) are here.
 *
 * The route test of the preview is ferryRouteIsValid; the link step of the preview on an existing landing is
 * ferryLandingPreview. The commit takes the route result of the drawn preview (state.ferryLandingOk, native
 * ferryLandingOk of FerryGhostDraw in render/ferryGhost.js) and the link-accepted flag (state.ferryLinkAccepted).
 * The boat image takes the swept groups once a map sweep has passed it (FerryImage). The removal of a crossing when a
 * landing is demolished does not exist natively either (the crossing road stays).
 */
import { MAP_SIDE, gridIndex, gridTileOfMap, mapTileGridIndex, mapTileOfGrid } from "../render/cityGeometry.js";
import { captureUndoBuilding } from "./undoArming.js";
import { WalkerDirection, waitScheduleStep, routeTicks, routeCellsTo } from "./walkers.js";
import { WalkerState, BuildingState } from "./cityState.js";
import { nearestFreeLand } from "./shipLanding.js";
import { attachToTile, detachFromTile, ensureTileChain } from "./tileChain.js";
import { BuildingType } from "./buildMenu.js";
import { postCityWarning } from "./cityWarnings.js";
import { registerFerryLinkUpdate } from "./routingGrids.js";
import { FERRY_RECORD_COUNT } from "./savedFerry.js";
import { shorePattern, NO_SHORE_PATTERN, waterTileNextTo, roadAccessTile } from "./ferryLanding.js";
import { ferryBoatImage } from "./walkerImages.js";
import { sweepHasPassed, sweepOfState } from "./mapSweep.js";
import {
  laborShare, createWalkerRecord, hasValidSlot, registerBuildingSpawn, spawnFloodplainWalker, spawnedRecord,
} from "./walkerSpawn.js";
import { corpseWaitTick } from "./military/combat.js";
import { detachRouteSlot } from "./walkerRouteSlots.js";
import { removeHeldRoute } from "./walkers.js";
import {
  TERRAIN_TREE, TERRAIN_WATER, TERRAIN_BUILDING, TERRAIN_ROAD, TERRAIN_FLOODPLAIN,
} from "./constructionRequirements.js";

/** Shore placement helpers, re-exported for the callers that read the crossing geometry from this module. */
export { shorePattern, NO_SHORE_PATTERN };

/** Walker type id of the ferry boat (native WalkerTypeFerryBoat). */
export const FERRY_BOAT_TYPE = 76;

/** Passengers one ferry carries (native FerryCapacity). */
export const FERRY_CAPACITY = 4;

/** Ticks a boat waits for a full load before it sails with what it has (native FerryPatience). */
export const FERRY_PATIENCE = 100;

/** Animation frames of one sailing cycle (native ShipFrames). */
export const SHIP_FRAMES = 12;

/** Frames of the sinking animation and of the wreck (native SinkFrames and WreckFrames). */
export const SINK_FRAMES = 33;
export const WRECK_FRAMES = 22;

/** Action states of the ferry boat (native FerryAction, WalkerMotionIds.h). */
export const FerryAction = Object.freeze({
  idle: 8,
  toFarDock: 9,
  toHomeDock: 10,
  loading: 11,
  unloadingHome: 12,
  loadingFar: 13,
  unloadingFar: 14,
});

/** Walker action of a sinking boat (native WalkerActionDying). */
const ACTION_DYING = 4;

/** Native direction that a boat on its way is blocked by (WalkerDirection Blocked in NavalWalkersLive.c). */
const DIRECTION_BLOCKED = 9;

/** Native limit on the steps of one water path: a longer path is refused. */
const PATH_LIMIT = 500;

/** Native limit on the tiles one distance search may process. */
const SEARCH_LIMIT = 50000;

/** Four-way steps [dx, dy] by walker direction (top, right, bottom, left). */
const STEP_BY_DIRECTION = new Map([
  [WalkerDirection.top, [0, -1]],
  [WalkerDirection.right, [1, 0]],
  [WalkerDirection.bottom, [0, 1]],
  [WalkerDirection.left, [-1, 0]],
]);

/** Four-way neighbour steps in the native search order: north, east, south, west. */
const STEPS_4 = Object.freeze([[0, -1], [1, 0], [0, 1], [-1, 0]]);

/** Eight neighbour steps around a tile, in the native order (MapFerryWaterDistances). */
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
 * Tells whether a tile is inside the map.
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true for a tile on the map
 */
function inMap(x, y) {
  return x >= 0 && y >= 0 && x < MAP_SIDE && y < MAP_SIDE;
}

/**
 * Scans from a landing across the water in the direction of its shore pattern (native FerryScanCrossing). The scan
 * stops at a tree or an obstruction; it reports the last water tile when the far shore is reached. The native code
 * returns length 40 once an endpoint is found; that value is kept.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {number} orientation view orientation, a WalkerDirection value
 * @param {number} x landing column
 * @param {number} y landing row
 * @param {{restrictWater?: boolean, obstructed?: (x: number, y: number) => boolean}} [options] scan options
 * @returns {{endpoint: {x: number, y: number} | null, direction: number, length: number}} the scan result
 */
export function scanCrossing(grids, orientation, x, y, options = {}) {
  const pattern = shorePattern(grids, orientation, x, y);
  const direction = pattern * 2;
  const step = STEP_BY_DIRECTION.get(direction);
  if (!step) return { endpoint: null, direction: WalkerDirection.top, length: 0 };
  const [dx, dy] = step;
  const restrictWater = options.restrictWater === true;
  const obstructed = options.obstructed ?? (() => false);
  let cx = x;
  let cy = y;
  let distance = 1;
  for (let i = 0; i < 40; i += 1) {
    cx += dx;
    cy += dy;
    distance += 1;
    const px = cx + dx;
    const py = cy + dy;
    const flags = terrainAt(grids, px, py);
    if ((flags & TERRAIN_TREE) !== 0 || obstructed(px, py)) break;
    if ((flags & TERRAIN_WATER) === 0) return { endpoint: { x: cx, y: cy }, direction, length: 40 };
    if (restrictWater && (flags & (TERRAIN_BUILDING | TERRAIN_ROAD)) !== 0) break;
  }
  return { endpoint: null, direction, length: distance };
}

/**
 * Builds the water distance field between two water tiles (native MapFerryWaterDistances). The start has distance 1
 * and each reached tile one more than its predecessor. A tile is entered only when it is not blocked, not floodplain
 * and not a road, and when its eight neighbours hold no road and no blocked or floodplain tile before the start or
 * end is seen.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {{x: number, y: number}} start first water tile
 * @param {{x: number, y: number}} end last water tile
 * @param {(x: number, y: number) => boolean} [blocked] tiles the boat may not enter (native waterCost 255)
 * @returns {{distances: Int32Array, reached: boolean}} the field by grid index, and false when the start is blocked
 */
export function waterDistances(grids, start, end, blocked = () => false) {
  const distances = new Int32Array(MAP_SIDE * MAP_SIDE);
  if (blocked(start.x, start.y)) return { distances, reached: false };
  const isEdge = (x, y) => (x === start.x && y === start.y) || (x === end.x && y === end.y);
  distances[gridIndex(start.x, start.y)] = 1;
  const queue = [gridIndex(start.x, start.y)];
  let head = 0;
  let processed = 0;
  while (head < queue.length) {
    processed += 1;
    if (processed > SEARCH_LIMIT) break;
    const cell = queue[head];
    head += 1;
    const cx = cell % MAP_SIDE;
    const cy = Math.floor(cell / MAP_SIDE);
    const next = distances[cell] + 1;
    for (const [sx, sy] of STEPS_4) {
      const nx = cx + sx;
      const ny = cy + sy;
      if (!inMap(nx, ny)) continue;
      const index = gridIndex(nx, ny);
      if (distances[index] !== 0) continue;
      if (!isEdge(nx, ny) && !canEnterWater(grids, nx, ny, blocked, isEdge)) continue;
      distances[index] = next;
      queue.push(index);
    }
  }
  return { distances, reached: true };
}

/**
 * Tells whether the boat may enter a water tile of the distance search (the destination checks of
 * MapFerryWaterDistances): not blocked, not floodplain, not a road, and the neighbour ring is clear.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {(x: number, y: number) => boolean} blocked tiles the boat may not enter
 * @param {(x: number, y: number) => boolean} isEdge true for the start and end tiles
 * @returns {boolean} true when the tile may be entered
 */
function canEnterWater(grids, x, y, blocked, isEdge) {
  if (blocked(x, y)) return false;
  const flags = terrainAt(grids, x, y);
  if ((flags & (TERRAIN_FLOODPLAIN | TERRAIN_ROAD)) !== 0) return false;
  for (const [sx, sy] of NEARBY_8) {
    const ax = x + sx;
    const ay = y + sy;
    const around = terrainAt(grids, ax, ay);
    if ((around & TERRAIN_ROAD) !== 0) return false;
    if (isEdge(ax, ay)) return true;
    if (blocked(ax, ay) || (around & TERRAIN_FLOODPLAIN) !== 0) return false;
  }
  return true;
}

/**
 * Walks the distance field downhill from a tile to the start (native MapWaterPath4dir with variation 0). Equal
 * neighbours are taken as well, as the native preference test does. The directions come back in the order from the
 * start to the tile.
 * @param {Int32Array} distances distance field from waterDistances, by grid index
 * @param {number} x tile column to walk from
 * @param {number} y tile row to walk from
 * @returns {number[]} the walker directions of the path, or an empty list when there is no path
 */
export function waterPath(distances, x, y) {
  let cx = x;
  let cy = y;
  let level = distances[gridIndex(cx, cy)];
  const path = [];
  if (level <= 0) return path;
  let opposite = -1;
  while (level > 1) {
    let current = distances[gridIndex(cx, cy)];
    let best = -1;
    for (const direction of STEP_BY_DIRECTION.keys()) {
      if (direction === opposite) continue;
      const [sx, sy] = STEP_BY_DIRECTION.get(direction);
      const nx = cx + sx;
      const ny = cy + sy;
      const neighbor = inMap(nx, ny) ? distances[gridIndex(nx, ny)] : 0;
      if (neighbor !== 0 && neighbor <= current) {
        best = direction;
        current = neighbor;
      }
    }
    if (best === -1) return [];
    const [mx, my] = STEP_BY_DIRECTION.get(best);
    cx += mx;
    cy += my;
    opposite = (best + 4) % 8;
    path.push(opposite);
    if (path.length >= PATH_LIMIT) return [];
    level = current;
  }
  return path.reverse();
}

/**
 * Builds the boat update of the ferry (native WalkerFerryActionLive), bound to the hooks of the city. The hooks
 * supply what the native code reads from the city: the buildings, the ferry queues and the passengers.
 * @param {Object | ((state: Object) => Object)} hooks ferry hooks, or a factory that builds them from the city state
 *   (createFerryHooks, the form that simulationTick.js registers)
 * @param {(id: number) => Object | null} hooks.building building record by id, or null
 * @param {(id: number) => Object | null} hooks.walker walker record by id, or null
 * @param {(queueId: number) => number} hooks.queueSize passengers waiting in a ferry queue
 * @param {(walkerId: number, buildingId: number, count: number) => void} hooks.boardPassengers loads passengers
 * @param {(walkerId: number) => number} hooks.passengerCount passengers on the boat
 * @param {(walkerId: number, buildingId: number) => void} hooks.unload unloads the passengers at a landing
 * @param {(walkerId: number, limit: number) => void} hooks.waitSchedule advances the wait of the boat
 * @param {(x: number, y: number, size: number) => {x: number, y: number} | null} hooks.waterTileNextTo the water
 *   tile by a building footprint
 * @param {(numWorkers: number, buildingType: number) => number} hooks.laborPercent staffing percent of a landing
 * @param {(walkerId: number, pathId: number) => void} hooks.endPath ends the route path of the boat
 * @returns {(state: Object, walker: Object) => void} the update, for registerWalkerUpdate
 */
export function createFerryBoatUpdate(hooks) {
  return (state, walker) => updateFerryBoat(state, walker, typeof hooks === "function" ? hooks(state) : hooks);
}

/**
 * Runs one tick of a ferry boat (native WalkerFerryActionLive).
 * @param {Object} state city state (unused; kept for the walker update signature)
 * @param {Object} walker ferry boat walker record
 * @param {Object} hooks ferry hooks, see createFerryBoatUpdate
 * @returns {void}
 */
function updateFerryBoat(state, walker, hooks) {
  void state;
  walker.isBoat = 1;
  const homeId = walker.buildingId;
  const home = hooks.building(homeId);
  if (!home) {
    walker.state = WalkerState.Dead;
    return;
  }
  const farId = home.linkedFerryBuildingId ?? 0;
  const far = hooks.building(farId) ?? EMPTY_LANDING;
  const waitLimit = Math.trunc((100 - hooks.laborPercent(home.numWorkers, home.buildingType)) / 10);
  const path = walker.ferryPathId;
  walker.animationFrame += 1;
  if (walker.animationFrame >= SHIP_FRAMES) walker.animationFrame = 0;
  const action = walker.actionState;
  const sink = (fromAction) => sinkBoat(hooks, walker, fromAction, path);
  const abandoned = docksAbandoned(home, far);
  switch (action) {
    case ACTION_DYING:
      walker.state = WalkerState.Dead;
      break;
    case FerryAction.idle:
      walker.actionState = hooks.passengerCount(walker.id) > 0 ? FerryAction.toFarDock : FerryAction.toHomeDock;
      if (abandoned || home.numWorkers === 0 || far.numWorkers === 0) sink(walker.actionState);
      break;
    case FerryAction.toFarDock:
      hooks.waitSchedule(walker.id, waitLimit);
      if (abandoned) sink(walker.actionState);
      else afterCrossing(walker, FerryAction.unloadingFar);
      break;
    case FerryAction.toHomeDock:
      hooks.waitSchedule(walker.id, waitLimit);
      if (abandoned) sink(walker.actionState);
      else afterCrossing(walker, FerryAction.unloadingHome);
      break;
    case FerryAction.loading:
      if (farId <= 0 || home.state === DOCK_ABANDONED || far.state === DOCK_ABANDONED ||
        home.numWorkers === 0 || far.numWorkers === 0) {
        sink(action);
      } else {
        loadAtHome(hooks, walker, homeId, farId, far, home.ferryQueueId, far.walkerId);
      }
      break;
    case FerryAction.unloadingHome:
      hooks.unload(walker.id, homeId);
      walker.actionState = FerryAction.loading;
      break;
    case FerryAction.loadingFar: {
      const count = Math.min(hooks.queueSize(far.ferryQueueId), FERRY_CAPACITY);
      if (hooks.queueSize(far.ferryQueueId) !== 0) hooks.boardPassengers(walker.id, farId, count);
      walker.criminalTargetId = walker.buildingId;
      walker.actionState = FerryAction.toHomeDock;
      walker.waitTicks = 0;
      walker.destinationX = walker.sourceX;
      walker.destinationY = walker.sourceY;
      break;
    }
    case FerryAction.unloadingFar:
      hooks.unload(walker.id, farId);
      walker.actionState = FerryAction.loadingFar;
      break;
    default:
      break;
  }
  if (walker.actionState === ACTION_DYING) sinkStep(state, walker, hooks);
  // Native FerryImage: the facing turned by the view, the swept groups once a map sweep has passed the boat's column.
  const image = ferryBoatImage(walker, state.orientation ?? 0, sweepHasPassed(sweepOfState(state), walker.x));
  const base = state.imageGroupBases?.[image.group];
  if (base !== undefined) walker.imageId = base + image.offset;
}

/**
 * The step of a sinking boat (the dying part of native FerryImage): the boat is dead at once and counts its wait, and
 * the passengers of its first slots leave their slots and count their wait. The native loop reads the passenger count
 * again on every round, so it ends early as the slots empty; the passengers stay in the on-ferry action.
 * @param {Object} state city state with walkers and ferryPaths
 * @param {Object} walker the sinking boat
 * @param {Object} hooks ferry hooks (passengerCount)
 * @returns {void}
 */
function sinkStep(state, walker, hooks) {
  walker.state = WalkerState.Dead;
  corpseWaitTick(state, walker);
  const slots = state.ferryPaths?.[walker.ferryPathId]?.children;
  if (!slots) return;
  for (let slot = 0; slot < hooks.passengerCount(walker.id); slot += 1) {
    const passenger = slots[slot];
    if (passenger > 0) {
      slots[slot] = EMPTY_PASSENGER_SLOT;
      corpseWaitTick(state, spawnedRecord(state, passenger));
    }
  }
}

/** Landing record for a missing linked landing: the zeroed entry of the native building table. */
const EMPTY_LANDING = Object.freeze({
  state: 0, numWorkers: 0, x: 0, y: 0, size: 0, ferryQueueId: 0, walkerId: 0, linkedFerryBuildingId: 0,
});

/** Building state of an abandoned dock (native DockAbandoned in NavalWalkersLive.c). */
const DOCK_ABANDONED = 2;

/**
 * Tells whether both landings of a crossing are abandoned (native DocksAbandoned).
 * @param {Object} a one landing
 * @param {Object} b the other landing
 * @returns {boolean} true when both are abandoned
 */
function docksAbandoned(a, b) {
  return a.state === DOCK_ABANDONED && b.state === DOCK_ABANDONED;
}

/**
 * Ends the crossing of a boat that cannot sail on (native FerrySink): a boat that was not already dying waits
 * from the sink, its action becomes dying and its path ends.
 * @param {Object} hooks ferry hooks
 * @param {Object} walker ferry boat walker record
 * @param {number} fromAction the action the boat was in when it was stopped
 * @param {number} path route path id of the boat
 * @returns {void}
 */
function sinkBoat(hooks, walker, fromAction, path) {
  if (fromAction !== ACTION_DYING) walker.waitTicks = -1;
  walker.actionState = ACTION_DYING;
  hooks.endPath(walker.id, path);
}

/**
 * Sets the next action after a crossing (native FerryAfterCrossing): an arrival starts the given action, a blocked
 * or lost boat goes back to idle.
 * @param {Object} walker ferry boat walker record
 * @param {number} arrivedAction the action to start on arrival
 * @returns {void}
 */
function afterCrossing(walker, arrivedAction) {
  if (walker.direction === WalkerDirection.arrived) walker.actionState = arrivedAction;
  else if (walker.direction === DIRECTION_BLOCKED || walker.direction === WalkerDirection.lost) {
    walker.actionState = FerryAction.idle;
  }
}

/**
 * Loads the passengers at the home landing and sets the boat on its way to the far landing (native FerryLoadHome).
 * The boat leaves when the queue is full, when it has waited past FERRY_PATIENCE, or when the lead walker of the far
 * landing is already sailing.
 * @param {Object} hooks ferry hooks
 * @param {Object} walker ferry boat walker record
 * @param {number} homeId home landing id
 * @param {number} farId far landing id
 * @param {Object} far far landing record
 * @param {number} homeQueue ferry queue id of the home landing
 * @param {number} leader walker id of the far landing's lead boat
 * @returns {void}
 */
function loadAtHome(hooks, walker, homeId, farId, far, homeQueue, leader) {
  const leaderWalker = hooks.walker(leader);
  let board = leaderWalker !== null && leaderWalker.actionState === FerryAction.toFarDock;
  if (hooks.queueSize(homeQueue) !== 0) {
    walker.waitTicks += 1;
    if (walker.waitTicks > FERRY_PATIENCE || hooks.queueSize(homeQueue) >= FERRY_CAPACITY) board = true;
  }
  if (!board) return;
  hooks.boardPassengers(walker.id, homeId, Math.min(hooks.queueSize(homeQueue), FERRY_CAPACITY));
  walker.criminalTargetId = farId;
  const water = hooks.waterTileNextTo(far.x, far.y, far.size);
  if (water) {
    walker.destinationX = water.x;
    walker.destinationY = water.y;
  }
  walker.sourceX = walker.x;
  walker.sourceY = walker.y;
  walker.actionState = FerryAction.toFarDock;
  walker.waitTicks = 0;
}

/** Ferry link stages (native FerryLinkState, building/FerryLinkIds.h). */
export const FerryLink = Object.freeze({ none: 0, firstPlaced: 1, existingFirst: 2, secondLinked: 3 });

/** Walker actions of a passenger that waits for a ferry or sits on one (native WalkerActionWaiting and OnFerry). */
export const PassengerAction = Object.freeze({ onFerry: 6, waitingForFerry: 7 });

/**
 * Tells whether a tile is water a boat may sail on (not water-blocked by a building).
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when the tile is open water
 */
function isOpenWater(grids, x, y) {
  const flags = terrainAt(grids, x, y);
  return (flags & TERRAIN_WATER) !== 0 && (flags & TERRAIN_BUILDING) === 0;
}

/**
 * Finds the water path between two landings: the water tile beside each, the distance field and the path from the
 * second to the first (native ConstructionFerryRouteIsValid and FerryUpdateTiles, which share that search).
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {{x: number, y: number, size: number}} first first landing
 * @param {{x: number, y: number, size: number}} second second landing
 * @returns {{start: {x: number, y: number}, end: {x: number, y: number}, path: number[]} | null} the two water tiles
 *   and the directions from the start to the end, or null when a landing has no water tile or no path joins them
 */
export function findCrossingPath(grids, first, second, gridStart = 0) {
  const a = gridTileOfMap(first.x, first.y, gridStart);
  const b = gridTileOfMap(second.x, second.y, gridStart);
  return crossingBetweenGridTiles(grids, { x: a.x, y: a.y, size: first.size }, { x: b.x, y: b.y, size: second.size });
}

/**
 * Water tile beside a landing given as a grid tile. waterTileNextTo takes and returns map tiles and adds the map origin
 * itself, so the grid tile is turned into a map tile before the search and the result back after it.
 * @param {{terrain: ArrayLike<number>, mapOrigin?: number}} grids city grids with the terrain flags
 * @param {number} x landing column in the grid
 * @param {number} y landing row in the grid
 * @param {number} size footprint size
 * @returns {{x: number, y: number} | null} the grid tile of the water, or null when the ring holds none
 */
function landingWaterGridTile(grids, x, y, size) {
  const origin = grids?.mapOrigin ?? 0;
  const at = mapTileOfGrid(x, y, origin);
  const water = waterTileNextTo(grids, at.x, at.y, size);
  return water ? gridTileOfMap(water.x, water.y, origin) : null;
}

/**
 * Water path between two landings given as grid tiles (the search of findCrossingPath).
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {{x: number, y: number, size: number}} first first landing, grid tile
 * @param {{x: number, y: number, size: number}} second second landing, grid tile
 * @returns {{start: {x: number, y: number}, end: {x: number, y: number}, path: number[]} | null} see findCrossingPath
 */
function crossingBetweenGridTiles(grids, first, second) {
  const start = landingWaterGridTile(grids, first.x, first.y, first.size);
  const end = landingWaterGridTile(grids, second.x, second.y, second.size);
  if (!start || !end) return null;
  const blocked = (x, y) => !isOpenWater(grids, x, y);
  const { distances, reached } = waterDistances(grids, start, end, blocked);
  if (!reached) return null;
  const path = waterPath(distances, end.x, end.y);
  if (path.length === 0) return null;
  return { start, end, path };
}

/**
 * The route test of the ferry landing preview (native ConstructionFerryRouteIsValid): the water tile beside each
 * landing (the first one moved from the cursor corner to its top-left tile, the second one too while no landing is
 * placed yet), the water path between them, and the search cone of the first landing that must hold the second; the
 * shore facing must be the wanted one.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {number} x1 first landing column (cursor tile)
 * @param {number} y1 first landing row
 * @param {number} x2 second landing column
 * @param {number} y2 second landing row
 * @param {number} layout landing side
 * @param {number} orientation shore facing of the route, a WalkerDirection value
 * @param {number} wanted facing the route must have
 * @param {number} ferryState link stage of the placement (native ferryState; 0 before a landing is placed)
 * @param {number} radius crossing length of the last crossing scan (native ferryCrossing length)
 * @param {number} viewOrientation view orientation, a WalkerDirection value
 * @returns {{valid: boolean, path: number[]}} whether the route is valid, and the water path found
 */
export function ferryRouteIsValid(grids, x1, y1, x2, y2, layout, orientation, wanted, ferryState, radius, viewOrientation) {
  const corner = (x, y) => {
    if (viewOrientation === WalkerDirection.top) return { x, y };
    if (viewOrientation === WalkerDirection.left) return { x, y: y - 1 };
    return { x: x - 1, y: viewOrientation === WalkerDirection.bottom ? y - 1 : y };
  };
  const first = corner(x1, y1);
  const second = ferryState === 0 ? corner(x2, y2) : { x: x2, y: y2 };
  const start = landingWaterGridTile(grids, first.x, first.y, layout);
  if (!start) return { valid: false, path: [] };
  const end = landingWaterGridTile(grids, second.x, second.y, layout);
  if (!end) return { valid: false, path: [] };
  const { distances } = waterDistances(grids, start, end, (x, y) => !isOpenWater(grids, x, y));
  const path = waterPath(distances, end.x, end.y);
  const matched = ferryRadiusCovers(x1, y1, x2, y2, orientation, radius);
  return { valid: orientation === wanted && path.length !== 0 && matched, path };
}

/**
 * Whether a tile lies in the search cone of a ferry route (native ConstructionFerryRouteIsValid, the width loop). The
 * cone starts at (x1, y1) and runs forward up to twice the radius; its width grows to 5 tiles. A view orientation
 * other than top turns the cone.
 * @param {number} x1 cone origin column
 * @param {number} y1 cone origin row
 * @param {number} x2 tile column to find
 * @param {number} y2 tile row to find
 * @param {number} orientation view orientation, a WalkerDirection value
 * @param {number} radius crossing length from the last scan (native *radius)
 * @returns {boolean} true when (x2, y2) lies in the cone
 */
export function ferryRadiusCovers(x1, y1, x2, y2, orientation, radius) {
  const limit = radius * 2;
  let width = 0;
  let forward = 0;
  let backward = 0;
  while (forward <= limit) {
    for (let a = -width, b = width; a <= width; a += 1, b -= 1) {
      let dx = a;
      let dy = backward;
      if (orientation !== WalkerDirection.top) {
        if (orientation === WalkerDirection.right) { dx = forward; dy = b; }
        else if (orientation === WalkerDirection.bottom) { dx = b; dy = forward; }
        else { dx = backward; dy = a; }
      }
      if (x1 + dx === x2 && y1 + dy === y2) return true;
    }
    width = Math.min(width + 1, 5);
    forward += 1;
    backward -= 1;
  }
  return false;
}

/**
 * Top-left tile of the landing whose cursor tile is (x, y) (native RotatePoint and MapFerryLandingAt shift).
 * @param {number} x cursor column
 * @param {number} y cursor row
 * @param {number} view view orientation, a WalkerDirection value
 * @returns {{x: number, y: number}} the top-left tile
 */
export function ferryLandingCorner(x, y, view) {
  if (view === WalkerDirection.left) return { x, y: y - 1 };
  if (view === WalkerDirection.bottom) return { x: x - 1, y: y - 1 };
  if (view === WalkerDirection.right) return { x: x - 1, y };
  return { x, y };
}

/**
 * Result of ferryLandingAt when the square reaches past the map edge (native 999). It is true to the callers, which all
 * test for zero, as in the original.
 */
export const LANDING_OFF_MAP = 999;

/**
 * Whether the square whose cursor tile is (x, y) holds one whole ferry landing (native MapIsFerryLandingAtOffset).
 * @param {Object} state city state with grids, buildings, gridStart, mapWidth and mapHeight
 * @param {number} x cursor column
 * @param {number} y cursor row
 * @param {number} view view orientation, a WalkerDirection value
 * @returns {number} 1 on a landing, 0 elsewhere, LANDING_OFF_MAP when the square is not inside the map
 */
export function ferryLandingAt(state, x, y, view) {
  const at = ferryLandingCorner(x, y, view);
  const map = mapTileOfGrid(at.x, at.y, state.gridStart ?? 0);
  if (map.x < 0 || map.y < 0 || map.x + 1 >= (state.mapWidth ?? 0) || map.y + 1 >= (state.mapHeight ?? 0)) return LANDING_OFF_MAP;
  const ids = state.grids.buildingIds;
  const tile = gridIndex(at.x, at.y);
  const id = ids[tile];
  if (!id || state.buildings?.[id]?.buildingType !== BuildingType.FerryLanding) return 0;
  return ids[tile + 1] === id && ids[tile + MAP_SIDE] === id && ids[tile + MAP_SIDE + 1] === id ? 1 : 0;
}

/**
 * Cancels a ferry link under way when the construction is cancelled (native ConstructionCancelLive): a first landing
 * just placed is deleted by the player, and a waiting first landing only returns the link stage to none.
 * @param {Object} state city state with buildings and ferryLink
 * @returns {void}
 */
export function cancelFerryLink(state) {
  const link = state.ferryLink;
  if (link.ferryState === FerryLink.firstPlaced) {
    link.ferryState = FerryLink.none;
    state.buildings[link.firstFerry].state = BuildingState.DeletedByPlayer;
  }
  if (link.ferryState === FerryLink.existingFirst) link.ferryState = FerryLink.none;
}

/**
 * The link step of the landing preview on an existing landing (native ConstructionPreview, FerryLanding case). With no
 * landing placed, a landing that waits for its partner becomes the first landing (stage existingFirst). With a first
 * landing placed, a waiting landing whose route to the first is valid is linked to it at once, and the link stage
 * returns to none (ConstructionFerryLandingPlaced, which also takes an undo copy of the first landing).
 * At the map edge the landing test is true for any tile (LANDING_OFF_MAP): the record of the cursor tile decides, and
 * empty ground (the empty record 0, link 0) refuses the link.
 * @param {Object} state city state with grids, buildings, ferryLink, gridStart, mapWidth and mapHeight
 * @param {number} x cursor column (grid)
 * @param {number} y cursor row (grid)
 * @param {number} radius crossing length of the last crossing scan (native ferryCrossing length)
 * @param {number} view view orientation, a WalkerDirection value
 * @returns {boolean | null} the new link-accepted flag, or null when the native leaves it unchanged (no landing under
 *   the cursor, or a link stage past the first landing)
 */
export function ferryLandingPreview(state, x, y, radius, view) {
  if (!ferryLandingAt(state, x, y, view)) return null;
  const link = state.ferryLink;
  const buildings = state.buildings;
  const id = state.grids.buildingIds[gridIndex(x, y)];
  if (link.ferryState === FerryLink.none) {
    if ((buildings[id]?.linkedFerryBuildingId ?? 0) >= 0) return false;
    link.ferryState = FerryLink.existingFirst;
    link.firstFerry = id;
    return true;
  }
  if (link.ferryState !== FerryLink.firstPlaced) return null;
  const sourceId = link.firstFerry;
  const source = buildings[sourceId];
  if ((buildings[id]?.linkedFerryBuildingId ?? 0) >= 0) return false;
  const sourceOrientation = ((source.industryOrientation ?? 0) * 2 + 4) & 7;
  const targetOrientation = (buildings[id].industryOrientation ?? 0) * 2;
  const at = gridTileOfMap(source.x, source.y, state.gridStart ?? 0);
  if (!ferryRouteIsValid(state.grids, x, y, at.x, at.y, source.size, targetOrientation, sourceOrientation,
    link.ferryState, radius, view).valid) return false;
  buildings[id].linkedFerryBuildingId = sourceId;
  source.linkedFerryBuildingId = id;
  // Native ConstructionFerryLandingPlaced with the second-linked stage: back to none, and an undo copy of the first.
  link.ferryState = FerryLink.none;
  captureUndoBuilding(state, sourceId);
  return true;
}

/**
 * Allocates a ferry queue slot for a landing (native ConstructionFerryQueueAllocate): the first slot from 1 whose queue is
 * not in use is cleared and taken. Slot 0 is reserved.
 * @param {Object} state city state with ferryQueues
 * @param {number} buildingId landing building id that owns the queue
 * @returns {number} the slot index, or 0 when every slot is in use
 */
export function ferryQueueAllocate(state, buildingId) {
  for (let slot = 1; slot < state.ferryQueues.length; slot += 1) {
    const queue = state.ferryQueues[slot];
    if ((queue.state ?? 0) !== 0) continue;
    state.ferryQueues[slot] = { state: 1, buildingId, passengers: [] };
    return slot;
  }
  return 0;
}

/**
 * Frees a ferry queue slot. Each waiting passenger resumes the action it had before the wait, as native
 * FerryQueueRelease does, and the queue is emptied.
 * @param {Object} state city state with ferryQueues and walkers
 * @param {number} slot queue slot, 0 is ignored
 * @returns {void}
 */
export function ferryQueueRelease(state, slot) {
  if (slot <= 0 || !state.ferryQueues[slot]) return;
  for (const id of state.ferryQueues[slot].passengers) {
    const walker = state.walkers[id];
    if (walker) walker.actionState = walker.actionStateBeforeWait;
  }
  state.ferryQueues[slot] = { state: state.ferryQueues[slot].state ?? 0, buildingId: 0, passengers: [] };
}

/** Warning of a first landing that waits for its partner (native WarningPlaceOtherFerryLanding, WarningIds.h). */
const WARNING_PLACE_OTHER_FERRY_LANDING = 67;
/** Link update markers of SceneRouting: both landings staffed, and every other case. */
const FERRY_MARKER_STAFFED = 1;
const FERRY_MARKER_OTHER = 3;
/** Citizen routing value of a blocked tile (native 255 as a signed byte). */
const BLOCKED_COST = -1;

/** Passenger queue capacity: the native queue is a RingQueue of 50 walkers (RingQueueCapacity). */
export const FERRY_QUEUE_CAPACITY = 50;

/** Outcomes of a walker that reaches a ferry landing (native TerrainCheckLive FerryLanding branch). */
export const FerryArrival = Object.freeze({
  queued: "queued", turnedAway: "turnedAway", onRoute: "onRoute", reroute: "reroute",
});

/**
 * Finds whether the rest of a walker's road route reaches the linked landing of a landing, with both landings staffed
 * (native WalkerRouteFindFerryOnPath).
 * @param {Object} state city state with grids, buildings
 * @param {number[]} cells grid cells of the remaining route, in walking order (routeCellsTo)
 * @param {number} landingId landing the walker stands on
 * @returns {number} 1 when the linked landing is reached and both are staffed, 0 when it is reached unstaffed, 2 when
 *   the route does not reach it
 */
export function findFerryOnRoute(state, cells, landingId) {
  const linked = state.buildings[landingId]?.linkedFerryBuildingId ?? 0;
  if (linked <= 0 || !state.buildings[linked]) return 2;
  for (const cell of cells) {
    if (state.grids.buildingIds[cell] !== linked) continue;
    if (state.buildings[landingId].numWorkers > 0 && state.buildings[linked].numWorkers > 0) return 1;
    return 0;
  }
  return 2;
}

/**
 * Lets a walker that reaches a ferry landing join the landing's queue and cross (native TerrainCheckLive FerryLanding
 * branch). A walker whose route reaches the linked staffed landing waits in the queue with the wait action, and the
 * boat's wait counter is reset. A walker that is already waiting is left alone. A full queue turns the walker away;
 * relocateTurnedAwayWalker applies the native relocation of that walker.
 * @param {Object} state city state with grids, buildings, walkers, ferryLink and ferryQueues
 * @param {number} walkerId walker that reached the landing
 * @param {number} landingId landing the walker stands on
 * @param {number[]} cells grid cells of the walker's remaining route (routeCellsTo)
 * @returns {string} one of FerryArrival: queued, turnedAway, onRoute (keep walking) or reroute (pick a new route)
 */
export function ferryLandingArrival(state, walkerId, landingId, cells) {
  const walker = state.walkers[walkerId];
  const landing = state.buildings[landingId];
  if (!walker || !landing || landing.buildingType !== BuildingType.FerryLanding) return FerryArrival.reroute;
  const result = findFerryOnRoute(state, cells, landingId);
  if (result === 2) return FerryArrival.onRoute;
  if (result === 0) return FerryArrival.reroute;
  if (walker.actionState === PassengerAction.waitingForFerry) return FerryArrival.queued;
  const queue = state.ferryQueues[landing.ferryQueueId ?? 0];
  if (!queue || queue.passengers.length >= FERRY_QUEUE_CAPACITY) return FerryArrival.turnedAway;
  if (!enqueueFerryPassenger(state, landing.ferryQueueId, walkerId)) return FerryArrival.turnedAway;
  walker.actionStateBeforeWait = walker.actionState;
  walker.actionState = PassengerAction.waitingForFerry;
  const boat = state.walkers[landing.walkerId];
  if (boat) boat.waitTicks = 0;
  return FerryArrival.queued;
}

/**
 * Route arrival step of a walker that stands on a ferry landing tile, run before its route move (installed by the
 * simulation tick as the route arrival hook). A passenger that waits for or sits on a ferry holds its position; a walker
 * whose route reaches a staffed linked landing joins the queue and holds; other walkers keep their route.
 * @param {Object} state city state with grids, buildings, walkers, ferryQueues
 * @param {number} walkerId walker index in state.walkers
 * @returns {boolean} true when the walker holds its position this tick
 */
export function ferryRouteArrival(state, walkerId) {
  const walker = state.walkers[walkerId];
  if (!walker || !state.grids?.buildingIds) return false;
  if (walker.actionState === PassengerAction.onFerry || walker.actionState === PassengerAction.waitingForFerry) return true;
  const landingId = state.grids.buildingIds[walker.gridOffset] ?? 0;
  if (landingId === 0 || walker.gridOffset === walker.destinationGridOffset) return false;
  if (state.buildings[landingId]?.buildingType !== BuildingType.FerryLanding) return false;
  const cells = routeCellsTo(state.grids, walker.gridOffset, walker.destinationGridOffset);
  if (!cells) return false;
  const arrival = ferryLandingArrival(state, walkerId, landingId, cells);
  if (arrival === FerryArrival.turnedAway) {
    relocateTurnedAwayWalker(state, walkerId);
    return false;
  }
  return arrival === FerryArrival.queued;
}

/** Fallback action kinds of a walker turned away from a ferry (native fallbackKind switch). */
export const FerryFallback = Object.freeze({ actionEight: 0, dead: 1, actionNine: 2, actionFourteen: 3, keep: 4 });

/** First walker type that has a fallback entry (native fallbackKind index 0 is type 4). */
const FERRY_FALLBACK_FIRST_TYPE = 4;
/** Last walker type with a fallback entry (Zookeeper). */
const FERRY_FALLBACK_LAST_TYPE = 105;
/** Fallback kind per walker type from FERRY_FALLBACK_FIRST_TYPE (native fallbackKind table, 102 entries). */
const FERRY_FALLBACK_KIND = Object.freeze([
  0, 4, 4, 4, 4, 0, 4, 1, 1, 1, 4, 0, 0, 0, 0, 0, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0, 2, 4, 4, 1, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 4, 0, 4, 4, 4, 0, 0, 0, 4, 4,
  4, 0, 4, 4, 4, 4, 0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 0,
]);

/**
 * Relocates a walker turned away from a full ferry queue (native TerrainCheckLive Relocate): the walker moves to the
 * nearest free land tile and takes progress 15 on it. Then the walker type's fallback applies (native switch): the
 * action state 8 or 9 or 14 is set, or the walker dies, or nothing changes.
 * @param {Object} state city state with grids, walkers
 * @param {number} walkerId walker index in state.walkers
 * @returns {void}
 */
export function relocateTurnedAwayWalker(state, walkerId) {
  const walker = state.walkers[walkerId];
  if (!walker) return;
  const tile = nearestFreeLand(state, walker.x, walker.y);
  const chain = state.grids?.tileChain;
  if (chain) detachFromTile(chain, walker);
  walker.x = tile.x;
  walker.y = tile.y;
  walker.gridOffset = mapTileGridIndex(tile.x, tile.y, state.gridStart ?? 0);
  walker.progressOnTile = PROGRESS_ON_LANDING;
  if (chain) attachToTile(chain, walker);
  const type = walker.type ?? 0;
  if (type < FERRY_FALLBACK_FIRST_TYPE || type > FERRY_FALLBACK_LAST_TYPE) return;
  const kind = FERRY_FALLBACK_KIND[type - FERRY_FALLBACK_FIRST_TYPE];
  if (kind === FerryFallback.actionEight) walker.actionState = 8;
  else if (kind === FerryFallback.dead) walker.state = WalkerState.Dead;
  else if (kind === FerryFallback.actionNine) walker.actionState = 9;
  else if (kind === FerryFallback.actionFourteen) walker.actionState = 14;
}

/**
 * Number of passengers waiting in a ferry queue (native FerryQueueSize).
 * @param {Object} state city state with ferryQueues
 * @param {number} slot queue slot
 * @returns {number} the waiting passengers
 */
export function ferryQueueSize(state, slot) {
  return state.ferryQueues[slot]?.passengers.length ?? 0;
}

/**
 * Adds a walker to the end of a ferry queue, as a passenger that waits for the boat.
 * @param {Object} state city state with ferryQueues
 * @param {number} slot queue slot
 * @param {number} walkerId walker that waits
 * @returns {boolean} true when the walker was queued
 */
export function enqueueFerryPassenger(state, slot, walkerId) {
  const queue = state.ferryQueues[slot];
  if (!queue || slot <= 0) return false;
  queue.passengers.push(walkerId);
  return true;
}

/** Passenger slot of a boat path that holds nobody (the value the native boat spawn and the unloading write). */
const EMPTY_PASSENGER_SLOT = -1;

/** Words of a boat path record behind its four passenger slots; the native boat spawn fills them with the slots. */
const PATH_SPARE_WORDS = 6;

/**
 * Allocates the first inactive boat path (native FerryPathAllocate): the record is zeroed and marked active.
 * @param {Object} state city state with ferryPaths
 * @returns {number} the path index, from 1, or 0 when all paths are in use
 */
function allocateFerryPath(state) {
  if (state.ferryPaths.length === 0) state.ferryPaths.push(null);
  for (let path = 1; path < FERRY_RECORD_COUNT; path += 1) {
    if (!state.ferryPaths[path]?.active) {
      state.ferryPaths[path] = {
        active: 1, children: new Array(FERRY_CAPACITY).fill(0), spare: new Array(PATH_SPARE_WORDS).fill(0),
      };
      return path;
    }
  }
  return 0;
}

/**
 * Empties the passenger slots of the path of a new boat (the fill of ten words in native SpawnFerryBoat). When no
 * path is free the native fills the unused record zero, which the port does not keep.
 * @param {{children: number[], spare?: number[]}|null|undefined} path boat path record
 * @returns {void}
 */
function emptyPassengerSlots(path) {
  if (!path) return;
  path.children.fill(EMPTY_PASSENGER_SLOT);
  path.spare = new Array(PATH_SPARE_WORDS).fill(EMPTY_PASSENGER_SLOT);
}

/**
 * Counts the passengers on a boat (native FerryPassengers): the positive passenger slots of its path.
 * @param {Object} state city state with walkers and ferryPaths
 * @param {number} walkerId boat walker id
 * @returns {number} the passengers aboard
 */
export function ferryPassengerCount(state, walkerId) {
  const path = state.ferryPaths[state.walkers[walkerId]?.formationId ?? 0];
  if (!path) return 0;
  return path.children.filter((id) => id > 0).length;
}

/**
 * Loads passengers from a landing's queue onto a boat (native FerryBoardPassengers). A queued walker that is no
 * longer waiting is skipped; the others board in queue order and take the next passenger slot of the boat.
 * @param {Object} state city state with buildings, walkers, ferryQueues and ferryPaths
 * @param {number} ferryId boat walker id
 * @param {number} buildingId landing whose queue is loaded
 * @param {number} count passengers to take at most
 * @returns {void}
 */
export function boardFerryPassengers(state, ferryId, buildingId, count) {
  const queue = state.ferryQueues[state.buildings[buildingId]?.ferryQueueId ?? 0];
  const path = state.ferryPaths[state.walkers[ferryId]?.formationId ?? 0];
  if (!queue || !path) return;
  const taken = Math.min(count, queue.passengers.length);
  for (let i = 0; i < taken; i += 1) {
    const id = queue.passengers.shift();
    const walker = state.walkers[id];
    if (!walker || walker.state !== WalkerState.Alive || walker.actionState !== PassengerAction.waitingForFerry) continue;
    walker.actionState = PassengerAction.onFerry;
    walker.imageId = 0;
    path.children[i] = id;
    if (walker.cartImageId) walker.cartImageId = 0;
    detachFromRoad(state, walker);
    for (const follower of followersOf(state, id)) detachFromRoad(state, follower);
  }
}

/**
 * Takes a walker off the road and the map (native Detach of FerryBoarding.c): it gives up its route and leaves the tile list
 * of its tile.
 * @param {Object} state city state with the walkers and the tile chain
 * @param {Object} walker walker record
 * @returns {void}
 */
function detachFromRoad(state, walker) {
  detachRouteSlot(state, walker);
  removeHeldRoute(walker);
  const chain = ensureTileChain(state);
  if (chain) detachFromTile(chain, walker);
}

/** Walker types that follow a leader (native CaravanDonkey, DeliveryBoy, Sled and SledPuller of WalkerTypeIds.h). */
const FollowerType = Object.freeze({ caravanDonkey: 21, deliveryBoy: 66, sled: 86, sledPuller: 96 });
/** Walker types of the leaders they look for (TradeCaravan, BazaarBuyer, Laborer). */
const LeaderType = Object.freeze({ tradeCaravan: 19, bazaarBuyer: 39, laborer: 85 });
/** Links a follower chain is followed up (native loops of eight). */
const CHAIN_LINKS = 8;

/**
 * The leader of a following walker (native CaravanLeaderOfDonkey, DeliveryBoyFindBuyer and WalkerTrainLeader).
 * @param {Object} state city state with walkers
 * @param {Object} walker the follower
 * @returns {number} the leader walker id, or 0 when the walker has none or is no follower
 */
function leaderOf(state, walker) {
  const typeOf = (id) => state.walkers[id]?.type ?? 0;
  const leadingOf = (id) => state.walkers[id]?.leadingWalkerId ?? 0;
  if (walker.type === FollowerType.caravanDonkey) {
    const leader = walker.leadingWalkerId ?? 0;
    if (typeOf(leader) === LeaderType.tradeCaravan) return leader;
    return typeOf(leader) === FollowerType.caravanDonkey ? leadingOf(leader) : 0;
  }
  if (walker.type === FollowerType.deliveryBoy || walker.type === FollowerType.sled || walker.type === FollowerType.sledPuller) {
    const wanted = walker.type === FollowerType.deliveryBoy ? LeaderType.bazaarBuyer : LeaderType.laborer;
    let current = walker.leadingWalkerId ?? 0;
    for (let link = 0; link < CHAIN_LINKS; link += 1) {
      if (typeOf(current) === wanted) return current;
      current = leadingOf(current);
    }
  }
  return 0;
}

/**
 * Lists the walkers that follow a leader (donkeys, delivery boys, sleds and their pullers).
 * @param {Object} state city state with walkers
 * @param {number} leaderId the leader walker id
 * @returns {Object[]} the follower records
 */
function followersOf(state, leaderId) {
  const followers = [];
  for (let id = 1; id < state.walkers.length; id += 1) {
    const walker = state.walkers[id];
    if (walker && leaderOf(state, walker) === leaderId) followers.push(walker);
  }
  return followers;
}

/**
 * Puts a walker on a tile (native Position of TransportUnloadLive): both positions, the grid offset and the pixel position.
 * @param {Object} state city state with gridStart
 * @param {Object} walker walker record
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {void}
 */
function placeWalker(state, walker, x, y) {
  walker.previousX = x;
  walker.x = x;
  walker.previousY = y;
  walker.y = y;
  walker.gridOffset = mapTileGridIndex(x, y, state.gridStart ?? 0);
  walker.crossCountryX = x * PIXELS_PER_TILE;
  walker.crossCountryY = y * PIXELS_PER_TILE;
}

/**
 * Unloads the passengers of a boat at a landing (native TransportUnloadLive): each passenger that is still on the
 * boat stands on the road access of the landing and resumes the action it had before the wait. The native loop covers
 * as many slots, from the first, as hold a passenger: a passenger behind an empty slot stays aboard.
 * @param {Object} state city state with grids, buildings, walkers and ferryPaths
 * @param {number} ferryId boat walker id
 * @param {number} buildingId landing where the boat unloads
 * @returns {void}
 */
export function unloadFerryPassengers(state, ferryId, buildingId) {
  const path = state.ferryPaths[state.walkers[ferryId]?.formationId ?? 0];
  const building = state.buildings[buildingId];
  if (!path || !building) return;
  const access = roadAccessTile(state.grids, state, building.x, building.y, 2);
  const count = ferryPassengerCount(state, ferryId);
  for (let i = 0; i < count; i += 1) {
    const id = path.children[i];
    path.children[i] = EMPTY_PASSENGER_SLOT;
    const walker = state.walkers[id];
    if (!walker || walker.state !== WalkerState.Alive || walker.actionState !== PassengerAction.onFerry) continue;
    if (access) placeWalker(state, walker, access.x, access.y);
    walker.actionState = walker.actionStateBeforeWait;
    walker.progressOnTile = PROGRESS_ON_LANDING;
    const chain = ensureTileChain(state);
    if (chain) attachToTile(chain, walker);
    for (const follower of followersOf(state, id)) {
      placeWalker(state, follower, walker.x, walker.y);
      walker.progressOnTile = PROGRESS_ON_LANDING;
      if (chain) attachToTile(chain, follower);
    }
  }
}

/** Progress along a tile given to a passenger that steps off a boat (native progressOnTile 15). */
const PROGRESS_ON_LANDING = 15;
/** Pixels of one tile in the cross-country position (native x * 15). */
const PIXELS_PER_TILE = 15;

/**
 * Sets the road tiles of a crossing, or clears them when the crossing is removed (native FerryUpdateTiles). The water
 * tiles of the path and the start tile become road, so land walkers can route across the water.
 * @param {Object} state city state with buildings
 * @param {{terrain: Uint32Array}} grids city grids to mark
 * @param {number} buildingId landing whose crossing is marked
 * The citizen routing cost of the crossing follows the native marker: 1 (both landings staffed) costs 1, any other marker
 * costs 3, a removed crossing blocks (255).
 * @param {boolean} enabled true to lay the road, false to remove it
 * @param {number} [marker=3] 1 when both landings have workers, else 3 (the SceneRouting link update)
 * @returns {boolean} true when a crossing was marked
 */
export function ferryUpdateTiles(state, grids, buildingId, enabled, marker = FERRY_MARKER_OTHER) {
  const landing = state.buildings[buildingId];
  const linked = landing?.linkedFerryBuildingId ?? 0;
  if (!grids || linked <= 0 || !state.buildings[linked]) return false;
  const far = state.buildings[linked];
  const crossing = findCrossingPath(grids, landing, far, state.gridStart ?? 0);
  if (!crossing) return false;
  let cx = crossing.start.x;
  let cy = crossing.start.y;
  const cost = enabled ? (marker === FERRY_MARKER_STAFFED ? 1 : FERRY_MARKER_OTHER) : BLOCKED_COST;
  const mark = (first) => {
    const index = gridIndex(cx, cy);
    const flags = grids.terrain[index];
    grids.terrain[index] = (enabled ? flags | TERRAIN_ROAD : flags & ~TERRAIN_ROAD) >>> 0;
    if (grids.citizenRouting) grids.citizenRouting[index] = first && !enabled ? BLOCKED_COST : cost;
  };
  mark(true);
  for (const direction of crossing.path) {
    if (direction === WalkerDirection.top) cy -= 1;
    else if (direction === WalkerDirection.right) cx += 1;
    else if (direction === WalkerDirection.bottom) cy += 1;
    else cx -= 1;
    mark(false);
  }
  return true;
}

/**
 * Empties the queues of a landing and of its linked landing (native FerryQueuesRelease): every waiting passenger resumes
 * the action it had before the wait and gives up its route slot, and the queue is cleared. The queue slots stay allocated.
 * @param {Object} state city state with buildings, walkers and ferryQueues
 * @param {number} buildingId landing whose queues are released
 * @returns {void}
 */
export function ferryQueuesRelease(state, buildingId) {
  const linked = state.buildings[buildingId]?.linkedFerryBuildingId ?? 0;
  for (const id of linked > 0 ? [buildingId, linked] : [buildingId]) {
    const queue = state.ferryQueues[state.buildings[id]?.ferryQueueId ?? 0];
    if (!queue) continue;
    // Native FerryQueueRelease pops while its count is below the shrinking queue size, so only the first half of the
    // passengers (rounded up) resume; the queue is then cleared.
    let released = 0;
    while (released < queue.passengers.length - released) {
      const walker = state.walkers[queue.passengers[released]];
      released += 1;
      if (!walker) continue;
      walker.actionState = walker.actionStateBeforeWait;
      detachRouteSlot(state, walker);
    }
    queue.passengers = [];
  }
}

/**
 * The ferry link update of a citizen routing refresh (native MapRoutingUpdateCitizenRect with updateLinks): a landing in use
 * whose own and linked landing both have workers marks its crossing with cost 1, any other landing marks it with cost 3 and
 * empties its queues.
 * @param {Object} state city state with buildings
 * @param {Object} grids city grids with terrain and citizenRouting
 * @returns {void}
 */
export function updateFerryLinks(state, grids) {
  for (let id = 0; id < state.buildings.length; id += 1) {
    const landing = state.buildings[id];
    if (!landing || landing.buildingType !== BuildingType.FerryLanding) continue;
    if (landing.state !== BuildingState.InUse && landing.state !== BuildingState.Created) continue;
    if (landing.numWorkers !== 0 && (state.buildings[landing.linkedFerryBuildingId]?.numWorkers ?? 0) > 0) {
      ferryUpdateTiles(state, grids, id, true, FERRY_MARKER_STAFFED);
    } else {
      ferryUpdateTiles(state, grids, id, true, FERRY_MARKER_OTHER);
      ferryQueuesRelease(state, id);
    }
  }
}

/**
 * The ferry pass at the end of the labor assignment (native Labor.c, after the second worker pass): every landing in use
 * whose own and linked landing both have workers marks its crossing with cost 1, any other landing marks it with cost 3
 * and empties its queues. Unlike updateFerryLinks a landing that is only created is skipped.
 * @param {Object} state city state with buildings
 * @param {Object} grids city grids with terrain and citizenRouting
 * @returns {void}
 */
export function updateFerryLinksOfLabor(state, grids) {
  for (let id = 1; id < state.buildings.length; id += 1) {
    const landing = state.buildings[id];
    if (!landing || landing.state !== BuildingState.InUse || landing.buildingType !== BuildingType.FerryLanding) continue;
    if (landing.numWorkers !== 0 && (state.buildings[landing.linkedFerryBuildingId]?.numWorkers ?? 0) > 0) {
      ferryUpdateTiles(state, grids, id, true, FERRY_MARKER_STAFFED);
    } else {
      ferryUpdateTiles(state, grids, id, true, FERRY_MARKER_OTHER);
      ferryQueuesRelease(state, id);
    }
  }
}

/**
 * Places a ferry landing in the link state (native ConstructionFerryLandingPlaced with Allocation.c). The first
 * landing waits for its partner; the second one (after a placed first landing, or a waiting landing the preview took
 * as the first) links to the first, marks the crossing and returns the link state to none. The landing gets a queue
 * slot in both cases.
 * @param {Object} state city state with ferryLink, ferryQueues and buildings
 * @param {{terrain: Uint32Array}} grids city grids, for the road marking of a new pair
 * @param {number} buildingId the landing record just placed
 * @returns {{linked: boolean}} linked is true when this landing completed a pair
 */
export function linkFerryLanding(state, grids, buildingId) {
  const landing = state.buildings[buildingId];
  const link = state.ferryLink;
  landing.linkedFerryBuildingId = 0;
  landing.ferryQueueId = ferryQueueAllocate(state, buildingId);
  if (link.ferryState === FerryLink.firstPlaced || link.ferryState === FerryLink.existingFirst) {
    const first = link.firstFerry;
    landing.linkedFerryBuildingId = first;
    state.buildings[first].linkedFerryBuildingId = buildingId;
    link.ferryState = FerryLink.none;
    ferryUpdateTiles(state, grids, buildingId, true, FERRY_MARKER_OTHER);
    return { linked: true };
  }
  if (link.ferryState === FerryLink.none) postCityWarning(state, WARNING_PLACE_OTHER_FERRY_LANDING);
  link.firstFerry = buildingId;
  link.ferryState = FerryLink.firstPlaced;
  return { linked: false };
}

/** Houses-covered limit of the labor seeker check of the landing road access (native HasRoadAccess 50). */
const SPAWN_ROAD_LIMIT = 50;

/**
 * Tries to spawn a ferry boat at a linked landing (native SpawnFerryBoat). The landing needs road access and a water
 * tile beside it; the boat comes after a delay that shortens with the staffing of the landing.
 * @param {Object} state city state with grids, buildings, walkers and ferryPaths
 * @param {number} landingId landing building id
 * @returns {number} the new boat walker id, or 0 when no boat was spawned this tick
 */
export function spawnFerryBoat(state, landingId) {
  const landing = state.buildings[landingId];
  const grids = state.grids;
  const road = landing && grids ? roadAccessTile(grids, state, landing.x, landing.y, landing.size) : null;
  if (!road) return 0;
  if ((landing.housesCovered ?? 0) <= SPAWN_ROAD_LIMIT) spawnFloodplainWalker(state, landing, road);
  const share = laborShare(state, landing);
  const other = landing.linkedFerryBuildingId ?? 0;
  if (other < 0 || share < 1) return 0;
  const delay = share >= 100 ? 3 : share >= 75 ? 7 : share >= 50 ? 15 : share >= 25 ? 29 : -1;
  landing.walkerSpawnDelay = (landing.walkerSpawnDelay + 1) % 256;
  if (landing.walkerSpawnDelay <= delay) return 0;
  landing.walkerSpawnDelay = 0;
  if (hasValidSlot(state, landing, FERRY_BOAT_TYPE)) return 0;
  const water = waterTileNextTo(grids, landing.x, landing.y, landing.size);
  if (!water) return 0;
  const walkerId = createWalkerRecord(state, {
    type: FERRY_BOAT_TYPE,
    x: water.x,
    y: water.y,
    direction: 0,
    owner: landing.player ?? 0,
    maxRoamLength: 0,
  });
  // The native step does not test the new id: with a full walker table it writes the unused record zero, the landing
  // slot takes id 0 and the path it took stays in use.
  const walker = spawnedRecord(state, walkerId);
  const path = allocateFerryPath(state);
  landing.walkerId = walkerId;
  walker.formationId = path;
  walker.actionState = FerryAction.idle;
  emptyPassengerSlots(state.ferryPaths[path]);
  walker.buildingId = landingId;
  return walkerId;
}

/* The walker generation pass runs the boat spawn of each landing once a day in building order (native Pass case
 * FerryLanding). */
registerBuildingSpawn(BuildingType.FerryLanding, (state, landing) => spawnFerryBoat(state, landing.id));

/**
 * Runs the boat spawn of every landing in use, as one walker generation pass would (tests and tools).
 * @param {Object} state city state
 * @returns {void}
 */
export function stepFerryBoats(state) {
  for (let id = 1; id < state.buildings.length; id += 1) {
    const landing = state.buildings[id];
    if (!landing || landing.state !== BuildingState.InUse || landing.buildingType !== BuildingType.FerryLanding) continue;
    spawnFerryBoat(state, id);
  }
}

/**
 * Builds the boat hooks of a city state (the production hooks behind createFerryBoatUpdate). Passengers and queues
 * are the city's own records; the water tile search uses the city grids.
 * @param {Object} state city state
 * @returns {Object} the hooks object of createFerryBoatUpdate
 */
export function createFerryHooks(state) {
  return {
    building: (id) => state.buildings[id] ?? null,
    walker: (id) => state.walkers[id] ?? null,
    queueSize: (slot) => ferryQueueSize(state, slot),
    boardPassengers: (walkerId, buildingId, count) => boardFerryPassengers(state, walkerId, buildingId, count),
    passengerCount: (walkerId) => ferryPassengerCount(state, walkerId),
    unload: (walkerId, buildingId) => unloadFerryPassengers(state, walkerId, buildingId),
    waitSchedule: (walkerId, limit) => {
      const walker = state.walkers[walkerId];
      if (walker) {
        // Native FerryWaitSchedule advances by WalkerRouteTicksLive: the boat sails its water route.
        waitScheduleStep(walker, limit, (target, steps) => {
          routeTicks(target, state.grids, steps, undefined, state);
          return 0;
        });
      }
    },
    waterTileNextTo: (x, y, size) => waterTileNextTo(state.grids, x, y, size),
    laborPercent: (numWorkers, buildingType) => laborShare(state, { numWorkers, buildingType }),
    endPath: (walkerId, path) => {
      if (state.ferryPaths[path]) state.ferryPaths[path].active = 0;
      void walkerId;
    },
  };
}

registerFerryLinkUpdate(updateFerryLinks);
