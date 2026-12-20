/**
 * Walker tick of the city simulation: roaming service walkers on the roads, walkers that move toward a route
 * destination, the progress-on-tile steps, the facing and the animation frame, and the removal of finished walkers.
 * Original owners: game/walker/ServiceRoamLive.c (WalkerServiceRoamLive), game/walker/ServiceChoicesLive.c
 * (WalkerServiceChoicesLive), game/walker/RecordQueries.c (WalkerMovementAdvanceTick), game/map/RouteExtensions.c
 * (WalkerMoveToNextTile), game/walker/WalkerMotionIds.h (directions) and game/walker/WalkerStateIds.h (states).
 *
 * Not ported yet: cross-country walkers (useCrossCountry), the random generator (the
 * roam turn uses roamRandomCounter as a stand-in), the service visit counts that thin out crowded crossings, the
 * road-turn chooser, bridge heights, contact with other walkers, combat. The speed and wait schedules are ported
 * (speedScheduleStep, waitScheduleStep) but not yet called by the tick: the per-type speed mode is not traced yet.
 * Image groups are read from state.walkerImageGroups when the city screen supplies them; otherwise imageId is kept.
 */
import { WalkerState } from "./cityState.js";

/** Width and height of the city grids (game/map: 228 cells per row). */
const GRID_SIZE = 228;
/** Number of cells in one city grid. */
const GRID_CELLS = GRID_SIZE * GRID_SIZE;
/** Terrain flag of a road tile (TerrainFlag.road in the renderer). */
const ROAD_FLAG = 64;
/** Progress steps of one tile; the walker chooses its next tile when the progress reaches this value. */
export const PROGRESS_PER_TILE = 15;
/** Progress at which the walker steps onto the next tile (half-way through the tile). */
export const PROGRESS_MOVE_TILE = 8;
/** Ticks a roaming walker keeps its direction before it considers a road turn (ServiceRoamLive.c). */
export const ROAM_TURN_TICKS = 100;
/** Number of facings of a figure (WalkerMotionIds.h). */
export const DIRECTION_COUNT = 8;

/** Walker directions (WalkerMotionIds.h): 0 to 7 are the facings, then the route results. */
export const WalkerDirection = Object.freeze({
  top: 0,
  topRight: 1,
  right: 2,
  bottomRight: 3,
  bottom: 4,
  bottomLeft: 5,
  left: 6,
  topLeft: 7,
  arrived: 8,
  reroute: 9,
  lost: 10,
});

/** Walker type ids used by the roaming and route rules (WalkerTypeIds.h). */
export const WalkerType = Object.freeze({
  taxCollector: 7,
  architect: 8,
  fireman: 10,
  priest: 27,
  teacher: 29,
  librarian: 30,
  missionary: 64,
});

/** Service walker types that roam the roads (ServiceRoamLive.c through the WindowsSimulation roam table). */
export const ROAMING_TYPES = Object.freeze([
  WalkerType.taxCollector,
  WalkerType.architect,
  WalkerType.fireman,
  WalkerType.priest,
  WalkerType.teacher,
  WalkerType.librarian,
  WalkerType.missionary,
]);

/** Column step per facing (the order of the neighbour offsets in WalkerMoveToNextTile). */
const DIRECTION_DX = Object.freeze([0, 1, 1, 1, 0, -1, -1, -1]);
/** Row step per facing. */
const DIRECTION_DY = Object.freeze([-1, -1, 0, 1, 1, 1, 0, -1]);
/** Grid index step per facing. */
const DIRECTION_DELTA = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Orthogonal facings, in the order the roam chooser reads them (top, right, bottom, left). */
const ORTHOGONAL_DIRECTIONS = Object.freeze([0, 2, 4, 6]);

/** Visit stamps for the route search; a generation number avoids clearing the arrays on every search. */
const visitStamp = new Uint32Array(GRID_CELLS);
/** Route search parent cell of each visited cell. */
const routeParent = new Int32Array(GRID_CELLS);
/** Route search queue. */
const routeQueue = new Int32Array(GRID_CELLS);
/** Current route search generation. */
let routeGeneration = 0;

/**
 * Whether a grid index is a road tile.
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @param {number} index grid index (0 to GRID_CELLS - 1)
 * @returns {boolean} true when the tile carries the road flag
 */
export function isRoadTile(grids, index) {
  if (index < 0 || index >= GRID_CELLS) return false;
  return (grids.terrain[index] & ROAD_FLAG) !== 0;
}

/**
 * Whether stepping from a grid index in a facing stays on the grid.
 * @param {number} index grid index of the tile
 * @param {number} direction facing (0 to 7)
 * @returns {boolean} true when the neighbour exists
 */
function hasNeighbour(index, direction) {
  const x = index % GRID_SIZE;
  const y = (index - x) / GRID_SIZE;
  const nx = x + DIRECTION_DX[direction];
  const ny = y + DIRECTION_DY[direction];
  return nx >= 0 && nx < GRID_SIZE && ny >= 0 && ny < GRID_SIZE;
}

/**
 * Returns the facing a walker is drawn with: its direction, else its previous direction, else the top.
 * @param {{direction: number, previousDirection: number}} walker walker record fields
 * @returns {number} facing in 0 to 7
 */
export function walkerFacing(walker) {
  if (walker.direction < DIRECTION_COUNT) return walker.direction;
  if (walker.previousDirection < DIRECTION_COUNT) return walker.previousDirection;
  return WalkerDirection.top;
}

/**
 * Moves a walker one tile in its current direction (WalkerMoveToNextTile): updates x, y, the grid offset,
 * the previous position and the on-road flag.
 * @param {Object} walker walker record fields
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @returns {void}
 */
export function moveToNextTile(walker, grids) {
  const direction = walker.direction;
  if (direction < 0 || direction >= DIRECTION_COUNT) return;
  walker.previousX = walker.x;
  walker.previousY = walker.y;
  walker.x += DIRECTION_DX[direction];
  walker.y += DIRECTION_DY[direction];
  walker.gridOffset += DIRECTION_DELTA[direction];
  walker.isOnRoad = isRoadTile(grids, walker.gridOffset) ? 1 : 0;
}

/**
 * Advances the progress of a walker by one tick, clamped to the tile length, and returns true when the walker
 * has reached the tile length and must choose its next direction.
 * @param {Object} walker walker record fields
 * @returns {boolean} true when the walker has to choose a new direction this tick
 */
export function advanceProgress(walker) {
  walker.progressOnTile += 1;
  if (walker.progressOnTile >= PROGRESS_PER_TILE) {
    walker.progressOnTile = PROGRESS_PER_TILE;
    return true;
  }
  return false;
}

/**
 * Chooses the facing a roaming walker takes at the end of a tile (WalkerServiceRoamLive). It takes an orthogonal
 * road neighbour, preferring the ones that are not behind it; a dead end returns the reverse facing; a walker with
 * no road returns -1.
 * @param {Object} walker walker record fields (previousDirection, roamRandomCounter)
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @returns {number} facing 0 to 7, or -1 when no road leads on
 */
export function chooseRoamDirection(walker, grids) {
  const reverse = (walker.previousDirection + 4) % DIRECTION_COUNT;
  const roads = ORTHOGONAL_DIRECTIONS.filter((d) => hasNeighbour(walker.gridOffset, d)
    && isRoadTile(grids, walker.gridOffset + DIRECTION_DELTA[d]));
  if (roads.length === 0) return -1;
  if (roads.length === 1) return roads[0];
  const forward = roads.filter((d) => d !== reverse);
  if (forward.length === 0) return reverse;
  return forward[walker.roamRandomCounter % forward.length];
}

/**
 * Starts the roaming of a walker that has arrived, got lost or must reroute (ServiceRoamLive start step).
 * @param {Object} walker walker record fields
 * @returns {boolean} true when the walker now roams and moves this tick
 */
export function startRoaming(walker) {
  if (walker.roamChoseDestination) return true;
  if (walker.direction === WalkerDirection.arrived) {
    walker.roamChoseDestination = 1;
    walker.roamLength = 0;
  } else if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
    walker.roamChoseDestination = 1;
  }
  if (!walker.roamChoseDestination) return false;
  walker.roamTicksUntilTurn = ROAM_TURN_TICKS;
  walker.direction = walker.previousDirection;
  return true;
}

/**
 * One tick of a roaming service walker: progress on its tile, a new direction at the tile end, and the step onto
 * the next tile at half progress. A walker with no road ahead is finished and removed.
 * @param {Object} walker walker record fields
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @returns {void}
 */
export function roamTick(walker, grids) {
  if (!startRoaming(walker)) return;
  if (advanceProgress(walker)) {
    walker.roamRandomCounter = (walker.roamRandomCounter + 1) & 255;
    const next = chooseRoamDirection(walker, grids);
    if (next < 0) {
      walker.roamLength = walker.maxRoamLength;
      walker.state = WalkerState.Dead;
      return;
    }
    walker.direction = next;
    walker.previousDirection = next;
    walker.routeProgress += 1;
    walker.progressOnTile = 0;
  }
  if (walker.progressOnTile === PROGRESS_MOVE_TILE) {
    moveToNextTile(walker, grids);
    walker.roamLength += 1;
    walker.animationFrame = (walker.animationFrame + 1) & 255;
    walker.roamTicksUntilTurn = (walker.roamTicksUntilTurn - 1) & 255;
    if (walker.roamLength >= walker.maxRoamLength) walker.state = WalkerState.Dead;
  }
}

/**
 * Finds the facing of the first step of a shortest road route from a tile to a destination tile. The search
 * walks the road tiles in all eight facings and stops when the destination is reached.
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @param {number} start grid index of the walker's tile
 * @param {number} destination grid index of the destination tile
 * @returns {number} facing 0 to 7 of the first step, or -1 when the destination cannot be reached
 */
export function routeFirstDirection(grids, start, destination) {
  if (start === destination) return -1;
  routeGeneration += 1;
  let head = 0;
  let tail = 0;
  visitStamp[start] = routeGeneration;
  routeQueue[tail++] = start;
  let found = false;
  while (head < tail && !found) {
    const cell = routeQueue[head++];
    for (let d = 0; d < DIRECTION_COUNT && !found; d += 1) {
      if (!hasNeighbour(cell, d)) continue;
      const next = cell + DIRECTION_DELTA[d];
      if (visitStamp[next] === routeGeneration) continue;
      if (next !== destination && !isRoadTile(grids, next)) continue;
      visitStamp[next] = routeGeneration;
      routeParent[next] = cell;
      routeQueue[tail++] = next;
      if (next === destination) found = true;
    }
  }
  if (!found) return -1;
  let cell = destination;
  while (routeParent[cell] !== start) cell = routeParent[cell];
  for (let d = 0; d < DIRECTION_COUNT; d += 1) {
    if (hasNeighbour(start, d) && start + DIRECTION_DELTA[d] === cell) return d;
  }
  return -1;
}

/**
 * One tick of a walker that moves toward its route destination. It arrives when it stands on the destination,
 * chooses the next facing at each tile end, and is lost when no road route exists.
 * @param {Object} walker walker record fields (gridOffset, destinationGridOffset, direction)
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @returns {void}
 */
export function routeTick(walker, grids) {
  if (walker.gridOffset === walker.destinationGridOffset) {
    walker.direction = WalkerDirection.arrived;
    return;
  }
  if (walker.direction >= DIRECTION_COUNT) walker.progressOnTile = PROGRESS_PER_TILE;
  if (advanceProgress(walker)) {
    const next = routeFirstDirection(grids, walker.gridOffset, walker.destinationGridOffset);
    if (next < 0) {
      walker.direction = WalkerDirection.lost;
      walker.state = WalkerState.Dead;
      return;
    }
    walker.direction = next;
    walker.previousDirection = next;
    walker.progressOnTile = 0;
  }
  if (walker.progressOnTile === PROGRESS_MOVE_TILE) {
    moveToNextTile(walker, grids);
    walker.animationFrame = (walker.animationFrame + 1) & 255;
    if (walker.gridOffset === walker.destinationGridOffset) walker.direction = WalkerDirection.arrived;
  }
}

/** Signed 16-bit range bounds of the native wait counter (WalkerWaitScheduleLive keeps an int16). */
const INT16_RANGE = 65536;
const INT16_MAX = 32767;
/** Wait counter value above which the native counter resets to 0 (WalkerWaitScheduleLive). */
const WAIT_RESET_TICKS = 100;
/** Speed modes that leave the phase untouched and advance by 0, 1, 2 or 3 steps (WalkerSpeedScheduleLive). */
const SPEED_MODE_ZERO = 0;
const SPEED_MODE_SIX = 6;
const SPEED_MODE_TWELVE = 12;
const SPEED_MODE_LAST_PLAIN = 17;
/** Speed modes 4 to 17 use one rule each, indexed by mode - SPEED_MODE_FIRST_RULE. */
const SPEED_MODE_FIRST_RULE = 4;
/** Phase rules of speed modes 4 to 17: threshold (phase below it advances), active steps, reset steps (-1 none). */
const SPEED_RULES = Object.freeze([
  { threshold: 2, active: 1, reset: -1 }, { threshold: 3, active: 1, reset: -1 }, { threshold: 0, active: 0, reset: -1 },
  { threshold: 3, active: 1, reset: 2 }, { threshold: 2, active: 1, reset: 2 }, { threshold: 1, active: 1, reset: 2 },
  { threshold: 2, active: 2, reset: 1 }, { threshold: 3, active: 2, reset: 1 }, { threshold: 0, active: 0, reset: -1 },
  { threshold: 3, active: 2, reset: 3 }, { threshold: 2, active: 2, reset: 3 }, { threshold: 1, active: 3, reset: 2 },
  { threshold: 2, active: 3, reset: 2 }, { threshold: 3, active: 3, reset: 2 },
]);

/**
 * Wraps a number into the signed 16-bit range, the native int16 store of the wait counter.
 * @param {number} value integer to wrap
 * @returns {number} the value as a signed 16-bit integer
 */
function wrapInt16(value) {
  const wrapped = ((value % INT16_RANGE) + INT16_RANGE) % INT16_RANGE;
  return wrapped > INT16_MAX ? wrapped - INT16_RANGE : wrapped;
}

/**
 * Speed schedule of a walker (WalkerSpeedScheduleLive): each mode decides how many progress steps the walker
 * advances this tick, using the walker's speedPhase. Modes 0, 6, 12 and above 17 advance by a fixed count (0, 1,
 * 2 or 3) and leave the phase untouched.
 * @param {{speedPhase: number}} walker walker record fields (speedPhase is updated)
 * @param {number} mode speed mode of the walker type
 * @param {(walker: Object, steps: number) => number} advance advances the walker by steps and returns its result
 * @returns {number} the value returned by advance
 */
export function speedScheduleStep(walker, mode, advance) {
  if (mode === SPEED_MODE_ZERO || mode === SPEED_MODE_SIX || mode === SPEED_MODE_TWELVE || mode > SPEED_MODE_LAST_PLAIN) {
    const fixed = mode === SPEED_MODE_ZERO ? 0 : mode === SPEED_MODE_SIX ? 1 : mode === SPEED_MODE_TWELVE ? 2 : 3;
    return advance(walker, fixed);
  }
  if (mode === 1) {
    if (walker.speedPhase > 2) {
      const result = advance(walker, 1);
      walker.speedPhase = 0;
      return result;
    }
    walker.speedPhase += 1;
    return 0;
  }
  if (mode === 2) {
    if (walker.speedPhase > 1) {
      walker.speedPhase = 0;
      return advance(walker, 1);
    }
    walker.speedPhase += 1;
    return 0;
  }
  if (mode === 3) {
    if (walker.speedPhase === 0) {
      const result = advance(walker, 1);
      walker.speedPhase = 1;
      return result;
    }
    walker.speedPhase = 0;
    return 0;
  }
  const rule = SPEED_RULES[mode - SPEED_MODE_FIRST_RULE];
  if (walker.speedPhase < rule.threshold) {
    const result = advance(walker, rule.active);
    walker.speedPhase += 1;
    return result;
  }
  const result = rule.reset >= 0 ? advance(walker, rule.reset) : 0;
  walker.speedPhase = 0;
  return result;
}

/**
 * Wait schedule of a walker (WalkerWaitScheduleLive): counts the walker's wait ticks and advances it once every
 * interval ticks. An interval of 1 or less advances every tick.
 * @param {{waitTicks: number}} walker walker record fields (waitTicks is updated)
 * @param {number} interval ticks between two advances
 * @param {(walker: Object, steps: number) => number} advance advances the walker by steps and returns its result
 * @returns {number} the value returned by advance, or the number of advances due this tick
 */
export function waitScheduleStep(walker, interval, advance) {
  if (interval <= 1) return advance(walker, 1);
  walker.waitTicks = wrapInt16(walker.waitTicks + 1);
  const count = walker.waitTicks;
  if (count % interval !== 0) return advance(walker, 1);
  if (count > WAIT_RESET_TICKS) walker.waitTicks = 0;
  return Math.trunc(count / interval);
}

/**
 * Picks the image of a walker from its image group: the group's base image plus the facing times the frame count,
 * plus the animation frame. A group has the form { base, frames } with eight facings per type.
 * @param {Object} walker walker record fields (direction, previousDirection, animationFrame)
 * @param {{base: number, frames: number}} group image group of the walker's type
 * @returns {number} the image id of the current facing and frame
 */
export function selectWalkerImage(walker, group) {
  const frames = Math.max(1, group.frames | 0);
  const frame = walker.animationFrame % frames;
  return (group.base + walkerFacing(walker) * frames + frame) | 0;
}

/**
 * Runs the walker tick for every live walker of the city, in record order: roaming service walkers roam, walkers
 * with a route destination walk to it, and finished walkers are removed. Image ids are updated for the types that
 * have an image group in state.walkerImageGroups.
 * @param {Object} state city state with walkers, and grids (terrain) once the city screen sets them
 * @returns {void}
 */
export function updateWalkers(state) {
  const grids = state.grids;
  const walkers = state.walkers;
  if (!grids || !grids.terrain || !walkers) return;
  const groups = state.walkerImageGroups || {};
  for (let id = 1; id < walkers.length; id += 1) {
    const walker = walkers[id];
    if (!walker || walker.state !== WalkerState.Alive) continue;
    if (ROAMING_TYPES.includes(walker.type)) {
      roamTick(walker, grids);
    } else if (walker.destinationGridOffset !== 0) {
      routeTick(walker, grids);
    }
    if (walker.state !== WalkerState.Alive) continue;
    const group = groups[walker.type];
    if (group) walker.imageId = selectWalkerImage(walker, group);
  }
}
