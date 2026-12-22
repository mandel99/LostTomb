/**
 * Water routing of the sea ships: the native water distance field (WaterRouting.c) over the water tiles of the city terrain grid, and the
 * ship hooks (state.shipHooks, see walkerTypes/tradeShips.js) that send the trade ships from the river entry to a
 * free dock and back to the river exit.
 *
 * Original owners: game/map/SceneRouting.c (MapRoutingInitializeWater: the water routing grid, water tiles are
 * passable), game/platform/WindowsSimulation.c (ShipClaimDock, ShipDockIndex, ShipCanLeave, the ship water hooks),
 * game/walker/RecordQueries.c (TradeShipCanLeaveDock), game/walker/TraderLive.c (ShipClaimDock, ShipRequeue).
 *
 * Routing: the FIFO distance field of WaterRouting.c from the ship tile with the native routing classes (land passable, coastal
 * water and closed bridge-direction tiles blocked, outer-ring water deferred with +4 cost and four passes), then the native
 * backtrack from the destination (MapRouteBuildWater, and MapBacktrackDirectional for a warship moving to attack).
 * The river boats (isBoat 2) fill the field over the eight neighbours (WaterRoutingFillEight, findWaterRoute eightFrom);
 * the editor branch of the native fill has no web owner. A ship takes one
 * visit to a dock per trip, then sails back to the river exit; the dock has no waiting point, so a ship without a free
 * dock leaves. canLeaveDock uses the native can-leave rule only.
 */
import { WalkerDirection, generalDirection, setBoatRouteHook } from "./walkers.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { TRADE_HOOKS } from "./trade.js";
import { landFarthestOnLine, nearestFreeLand } from "./shipLanding.js";
import { legionMoveTo } from "./legionRoute.js";
import { dockOrderRank } from "./shipyardQueue.js";
import { floodMoveWalkerToDryTile } from "./floodWalkers.js";
import { attachToTile, detachFromTile, ensureTileChain } from "./tileChain.js";

/** Terrain flag bit of a water tile (native TerrainFlagWater). */
export const TERRAIN_WATER = 4;
/** Ticks a ship spends at a dock before it can cast off (native TradeShipCanLeaveDock dockWaitTicks limit). */
const DOCK_LEAVE_TICKS = 10;
/** Action state of an idle dock pusher (native DockerActionIdle). */
const DOCKER_IDLE = 8;
/** Neighbour order of the native water routing blocks: north, east, south, west (WaterRouting.c WaterRoutingBuildDistance). */
const NEIGHBOURS = Object.freeze([[0, -1], [1, 0], [0, 1], [-1, 0]]);
/** The eight neighbours of a tile, used to find a land tile beside a water tile. */
const NEIGHBOURS_EIGHT = Object.freeze([[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1]]);
/** Native routing classes of the water distance field (WaterRouting.c; values of MapRoutingUpdateWaterRect). */
const ROUTE_OPEN = 0;
const ROUTE_LAND = 252;
const ROUTE_DEFERRED = 254;
const ROUTE_BLOCKED = 255;
const ROUTE_CLOSED = 253;
/** Terrain bit of a tile outside the map (native TerrainFlagOutsideMap) and of a floodplain tile (TerrainFlagFloodplain). */
const TERRAIN_OUTSIDE_MAP = 524288;
const TERRAIN_FLOODPLAIN = 65536;
/** Tile direction values that block or close a water tile (MapRoutingUpdateWaterRect). */
const TILE_DIRECTION_BLOCKED = 13;
const TILE_DIRECTION_CLOSED_A = 5;
const TILE_DIRECTION_CLOSED_B = 2;
/** Cell offsets of the eight route directions (native walkerSteps) and the longest stored route. */
const STEP_CELLS = Object.freeze([-MAP_SIDE, -MAP_SIDE + 1, 1, MAP_SIDE + 1, MAP_SIDE, MAP_SIDE - 1, -1, -MAP_SIDE - 1]);
const ROUTE_STEP_LIMIT = 500;
/** Column and row steps of the eight route directions. */
const DIRECTION_DX = Object.freeze([0, 1, 1, 1, 0, -1, -1, -1]);
const DIRECTION_DY = Object.freeze([-1, -1, 0, 1, 1, 1, 0, -1]);
/** Value of a walker's isBoat that marks a river boat (native isBoat 2). */
const RIVER_BOAT_KIND = 2;
/** Warship type, its moving-to-attack action state and its attack patrol order (they select the directional route). */
const WARSHIP_TYPE_ID = 78;
const WARSHIP_MOVING_TO_ATTACK = 9;
const WARSHIP_ATTACK_ORDER = 9;
/** Extra distance of a deferred tile (WaterNeighbor adds 4) and the passes before it is expanded (deferredVisits < 4). */
const DEFERRED_COST = 4;
const DEFERRED_PASSES = 4;
/** Native iteration bound of the search (WaterRoutingBuildDistance: more than 50000 stops). */
const MAX_ROUTING_ITERATIONS = 50000;

/** Distance field scratch arrays, sized to the terrain grid (allocated on first use). */
let fieldDistance = null;
let fieldStamp = null;
let fieldQueue = null;
let fieldDeferred = null;
let fieldGeneration = 0;

/** Remaining water route per ship, keyed by the walker record. */
const routes = new WeakMap();

/**
 * Tells whether a tile is a water tile of the terrain grid.
 * @param {{terrain: ArrayLike<number>}|undefined} grids city grids holding the terrain flags
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true for an on-grid water tile
 */
export function isWaterTile(grids, x, y) {
  const origin = grids?.mapOrigin ?? 0;
  const ax = x + (origin % MAP_SIDE);
  const ay = y + Math.trunc(origin / MAP_SIDE);
  if (!grids?.terrain || ax < 0 || ay < 0 || ax >= MAP_SIDE || ay >= MAP_SIDE) return false;
  return (grids.terrain[gridIndex(ax, ay)] & TERRAIN_WATER) !== 0;
}

/**
 * Grid index of a map tile: the map origin of the grids (grids.mapOrigin, the scenario grid start) plus the tile.
 * @param {{mapOrigin?: number}|undefined} grids city grids
 * @param {number} x map column
 * @param {number} y map row
 * @returns {number} the grid index
 */
export function cellOf(grids, x, y) {
  return (grids?.mapOrigin ?? 0) + gridIndex(x, y);
}

/**
 * Map tile of a grid index (the inverse of cellOf).
 * @param {{mapOrigin?: number}|undefined} grids city grids
 * @param {number} cell grid index
 * @returns {{x: number, y: number}} the map column and row
 */
export function pointOf(grids, cell) {
  const origin = grids?.mapOrigin ?? 0;
  return { x: (cell % MAP_SIDE) - (origin % MAP_SIDE), y: Math.trunc(cell / MAP_SIDE) - Math.trunc(origin / MAP_SIDE) };
}

/**
 * Whether a map tile lies on the 228 x 228 grid.
 * @param {{mapOrigin?: number}|undefined} grids city grids
 * @param {number} x map column
 * @param {number} y map row
 * @returns {boolean} true when the tile has a grid cell
 */
function onGrid(grids, x, y) {
  const origin = grids?.mapOrigin ?? 0;
  const ax = x + (origin % MAP_SIDE);
  const ay = y + Math.trunc(origin / MAP_SIDE);
  return ax >= 0 && ay >= 0 && ax < MAP_SIDE && ay < MAP_SIDE;
}

/**
 * Routing class of a grid tile for the water distance field (native routing tile values of MapRoutingUpdateWaterRect):
 * land (252) is passed through, a water tile outside the map or with a land neighbour (255) is blocked, a water tile on
 * the outer ring of the map (254) is deferred, a bridge-direction tile of the tile direction grid is blocked (13) or
 * closed (5 and 2, value 253), and other water tiles are open (0).
 * @param {{terrain: ArrayLike<number>, tileDirection?: ArrayLike<number>, width?: number, height?: number}|undefined} grids city grids
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {number} the routing class: ROUTE_LAND, ROUTE_BLOCKED, ROUTE_CLOSED, ROUTE_DEFERRED or ROUTE_OPEN
 */
function routingClass(grids, x, y) {
  if (!isWaterTile(grids, x, y)) return ROUTE_LAND;
  const cell = cellOf(grids, x, y);
  if ((grids.terrain[cell] & TERRAIN_OUTSIDE_MAP) !== 0) return ROUTE_BLOCKED;
  for (const [dx, dy] of NEIGHBOURS_EIGHT) {
    if (!isWaterTile(grids, x + dx, y + dy)) return ROUTE_BLOCKED;
  }
  const width = grids?.width ?? MAP_SIDE;
  const height = grids?.height ?? MAP_SIDE;
  if (x < 1 || y < 1 || y > height - 2 || x > width - 2) return ROUTE_DEFERRED;
  const direction = grids.tileDirection?.[cell] ?? 0;
  if (direction === TILE_DIRECTION_BLOCKED) return ROUTE_BLOCKED;
  if (direction === TILE_DIRECTION_CLOSED_A || direction === TILE_DIRECTION_CLOSED_B) return ROUTE_CLOSED;
  return ROUTE_OPEN;
}

/**
 * Signed water routing value of a grid cell as the native boat terrain check reads it (int8 of the routing tile value):
 * 0 for open water, negative for every other class.
 * @param {{terrain: ArrayLike<number>, tileDirection?: ArrayLike<number>}} grids city grids
 * @param {number} cell grid index of the cell
 * @returns {number} the int8 routing value
 */
export function waterRoutingValue(grids, cell) {
  const { x, y } = pointOf(grids, cell);
  const value = routingClass(grids, x, y);
  return value > 127 ? value - 256 : value;
}

/**
 * Builds the water distance field from a destination tile (native WaterRoutingBuildDistance): the destination has
 * distance 1 and is the source of a first-in first-out search. A tile is entered unless it is blocked; a deferred tile
 * costs DEFERRED_COST more and is passed over DEFERRED_PASSES times (re-queued at the tail) before it is expanded.
 * A destination on land has no field (native routing value 252 at the source).
 * @param {{terrain: ArrayLike<number>}|undefined} grids city grids holding the terrain flags
 * @param {number} startCell grid index of the ship tile
 * @param {number} destCell grid index of the destination water tile
 * @returns {boolean} true when the ship tile received a distance
 */
function buildWaterDistance(grids, startCell, destCell) {
  const cells = MAP_SIDE * MAP_SIDE;
  if (!fieldStamp) {
    fieldDistance = new Uint32Array(cells);
    fieldStamp = new Uint32Array(cells);
    fieldQueue = new Int32Array(cells);
    fieldDeferred = new Uint8Array(cells);
  }
  fieldGeneration += 1;
  const generation = fieldGeneration;
  fieldDeferred.fill(0);
  const dest = pointOf(grids, destCell);
  if (routingClass(grids, dest.x, dest.y) === ROUTE_LAND) return false;
  let head = 0;
  let tail = 0;
  let queued = 0;
  fieldStamp[destCell] = generation;
  fieldDistance[destCell] = 1;
  fieldQueue[tail] = destCell;
  tail = (tail + 1) % cells;
  queued += 1;
  let iterations = 0;
  while (queued > 0 && iterations < MAX_ROUTING_ITERATIONS) {
    iterations += 1;
    const cell = fieldQueue[head];
    const { x: cx, y: cy } = pointOf(grids, cell);
    if (routingClass(grids, cx, cy) === ROUTE_DEFERRED) {
      const passes = fieldDeferred[cell];
      fieldDeferred[cell] = (passes + 1) & 255;
      if (passes < DEFERRED_PASSES) {
        head = (head + 1) % cells;
        fieldQueue[tail] = cell;
        tail = (tail + 1) % cells;
        continue;
      }
    }
    head = (head + 1) % cells;
    queued -= 1;
    for (const [dx, dy] of NEIGHBOURS) {
      const nx = cx + dx;
      const ny = cy + dy;
      if (!onGrid(grids, nx, ny)) continue;
      const next = cellOf(grids, nx, ny);
      if (fieldStamp[next] === generation) continue;
      const nextClass = routingClass(grids, nx, ny);
      if (nextClass === ROUTE_BLOCKED || nextClass === ROUTE_CLOSED) continue;
      fieldStamp[next] = generation;
      fieldDistance[next] = fieldDistance[cell] + 1 + (nextClass === ROUTE_DEFERRED ? DEFERRED_COST : 0);
      fieldQueue[tail] = next;
      tail = (tail + 1) % cells;
      queued += 1;
    }
  }
  return fieldStamp[startCell] === generation;
}

/** Neighbour order of the eight-neighbour fill: north, east, south, west, then the diagonals (WaterRoutingFillEight steps). */
const NEIGHBOURS_FILL_EIGHT = Object.freeze([[0, -1], [1, 0], [0, 1], [-1, 0], [1, -1], [1, 1], [-1, 1], [-1, -1]]);

/**
 * Builds the distance field of the river boats (native WaterRoutingFillEight, called for a boat with isBoat 2 or while the
 * editor is active): a first-in first-out search over the eight neighbours from the source tile, which has distance 1.
 * Only a blocked tile (routing value 255) stops it; land, closed and deferred tiles are entered at one step each. A blocked
 * source leaves no field. Tiles outside the grid are treated as blocked.
 * @param {{terrain: ArrayLike<number>}|undefined} grids city grids holding the terrain flags
 * @param {number} startCell grid index of the source tile
 * @returns {boolean} true when the source tile is not blocked and the field was built
 */
function buildWaterDistanceEight(grids, startCell) {
  const cells = MAP_SIDE * MAP_SIDE;
  if (!fieldStamp) {
    fieldDistance = new Uint32Array(cells);
    fieldStamp = new Uint32Array(cells);
    fieldQueue = new Int32Array(cells);
    fieldDeferred = new Uint8Array(cells);
  }
  fieldGeneration += 1;
  const generation = fieldGeneration;
  const start = pointOf(grids, startCell);
  if (routingClass(grids, start.x, start.y) === ROUTE_BLOCKED) return false;
  let head = 0;
  let tail = 1;
  fieldStamp[startCell] = generation;
  fieldDistance[startCell] = 1;
  fieldQueue[0] = startCell;
  for (let iteration = 0; iteration < MAX_ROUTING_ITERATIONS; iteration += 1) {
    const cell = fieldQueue[head];
    const { x: cx, y: cy } = pointOf(grids, cell);
    const distance = fieldDistance[cell] + 1;
    for (const [dx, dy] of NEIGHBOURS_FILL_EIGHT) {
      const nx = cx + dx;
      const ny = cy + dy;
      if (!onGrid(grids, nx, ny)) continue;
      const next = cellOf(grids, nx, ny);
      if (fieldStamp[next] === generation || routingClass(grids, nx, ny) === ROUTE_BLOCKED) continue;
      fieldStamp[next] = generation;
      fieldDistance[next] = distance;
      fieldQueue[tail] = next;
      tail = (tail + 1) % cells;
    }
    head = (head + 1) % cells;
    if (head === tail) break;
  }
  return true;
}

/**
 * Finds the water route between two tiles (native WalkerRouteToDestinationLive boat branch): the distance field is built
 * from the ship tile (WaterRoutingBuildDistance), then the route is backtracked from the destination to the ship over the
 * eight neighbours (MapRouteBuildWater): the smallest distance wins, and a tie goes to the later direction when
 * the tie value equals the random value (mode 0: always; mode 1: the tile random of the tile), or to a water tile when
 * the current tile is floodplain. The start tile is not part of the result; the destination is. A route of 500 steps
 * or more fails.
 * @param {{terrain: ArrayLike<number>, random?: ArrayLike<number>}|undefined} grids city grids holding the terrain flags
 * @param {number} startX start tile column
 * @param {number} startY start tile row
 * @param {number} destX destination tile column
 * @param {number} destY destination tile row
 * @param {{random?: number, mode?: number, directionalBias?: number, eightFrom?: {x: number, y: number}}} [options] random: the 7-bit game random (random1_7Bit); mode 1 uses the tile random; eightFrom: source of the eight-neighbour fill of the river boats
 * @returns {number[]|null} grid indices of the route tiles in order, or null when no water route exists
 */
export function findWaterRoute(grids, startX, startY, destX, destY, options = {}) {
  const start = cellOf(grids, startX, startY);
  const goal = cellOf(grids, destX, destY);
  if (start === goal) return [];
  const fillFrom = options.eightFrom;
  if (fillFrom) {
    if (!buildWaterDistanceEight(grids, cellOf(grids, fillFrom.x, fillFrom.y))) return null;
  } else if (!buildWaterDistance(grids, start, start)) return null;
  if (options.directionalBias !== undefined) {
    const directional = backtrackDirectional(goal, startX, startY, destX, destY, options.directionalBias);
    if (directional) return directional;
  }
  return backtrackWater(grids, goal, options.random ?? 0, options.mode ?? 0);
}

/**
 * Walks from the destination down the distance field with a bias toward the ship for the first steps (native
 * MapBacktrackDirectional, used by a warship that moves to attack): while the step count is within the bias the step
 * must follow the general direction from the destination to the ship; later steps take the smallest distance and prefer
 * that direction on a tie.
 * @param {number} goal grid index of the destination
 * @param {number} shipX ship column
 * @param {number} shipY ship row
 * @param {number} destX destination column
 * @param {number} destY destination row
 * @param {number} bias number of biased steps (the walker's fast-run tile limit)
 * @returns {number[]|null} route cells from the ship to the destination (without the ship tile), or null
 */
function backtrackDirectional(goal, shipX, shipY, destX, destY, bias) {
  let tile = goal;
  let best = fieldValue(tile);
  if (best <= 0) return null;
  let cx = destX;
  let cy = destY;
  let previous = -1;
  const visited = [];
  while (best > 1) {
    best = fieldValue(tile);
    const biased = visited.length <= bias;
    const preferred = generalDirection(biased ? destX : cx, biased ? destY : cy, shipX, shipY) & 255;
    let chosen = -1;
    for (let i = 0; i < 8; i += 1) {
      if (i === previous) continue;
      const v = fieldValue(tile + STEP_CELLS[i]);
      if (v === 0) continue;
      const take = biased ? (v <= best && i === preferred) : (v < best || (v === best && (i === preferred || chosen === -1)));
      if (take) {
        best = v;
        chosen = i;
      }
    }
    if (chosen < 0) return null;
    visited.push(tile);
    cx += DIRECTION_DX[chosen];
    cy += DIRECTION_DY[chosen];
    tile += STEP_CELLS[chosen];
    previous = (chosen + 4) & 7;
    if (visited.length >= ROUTE_STEP_LIMIT) return null;
  }
  return visited.reverse();
}

/**
 * Reads the distance of a cell in the field of the last build (native distance grid: zero where unreached).
 * @param {number} cell grid index
 * @returns {number} the distance, 0 when the cell was not reached
 */
function fieldValue(cell) {
  return cell >= 0 && cell < fieldStamp.length && fieldStamp[cell] === fieldGeneration ? fieldDistance[cell] : 0;
}

/**
 * Walks from the destination down the distance field to the ship (native MapRouteBuildWater).
 * @param {{terrain: ArrayLike<number>, random?: ArrayLike<number>}} grids city grids
 * @param {number} goal grid index of the destination
 * @param {number} random the game random, masked to two bits
 * @param {number} mode 0 for the shared random, 1 for the tile random
 * @returns {number[]|null} route cells from the ship to the destination (without the ship tile), or null
 */
function backtrackWater(grids, goal, random, mode) {
  const randomBits = random & 3;
  let tile = goal;
  let best = fieldValue(tile);
  if (best <= 0) return null;
  const visited = [];
  let exclude = -1;
  while (best > 1) {
    best = fieldValue(tile);
    let land = (grids.terrain[tile] & TERRAIN_FLOODPLAIN) !== 0 ? 1 : 0;
    const tie = mode === 1 ? (grids.random?.[tile] ?? 0) & 3 : randomBits;
    let chosen = -1;
    for (let d = 0; d < 8; d += 1) {
      if (d === exclude) continue;
      const next = tile + STEP_CELLS[d];
      const value = fieldValue(next);
      const nextLand = ((grids.terrain[next] ?? 0) & TERRAIN_FLOODPLAIN) !== 0 ? 1 : 0;
      if (value === 0) continue;
      if (value < best || (value === best && ((land !== 0 && nextLand === 0) || randomBits === tie))) {
        chosen = d;
        best = value;
        land = nextLand;
      }
    }
    if (chosen === -1) return null;
    visited.push(tile);
    tile += STEP_CELLS[chosen];
    exclude = (chosen + 4) & 7;
    if (visited.length >= ROUTE_STEP_LIMIT) return null;
  }
  return visited.reverse();
}

/**
 * Returns the remaining route of a ship to its destination, reusing the cached route while the ship keeps to it.
 * @param {Object} state city state with grids and rng
 * @param {Object} walker ship walker record (x, y, destinationX, destinationY)
 * @returns {number[]|null} remaining grid indices, or null when the destination cannot be reached by water
 */
function remainingRoute(state, walker) {
  const grids = state.grids;
  const cached = routes.get(walker);
  if (cached && cached.destX === walker.destinationX && cached.destY === walker.destinationY
    && cached.cells.length > 0 && isAdjacent(grids, walker, cached.cells[0])) {
    return cached.cells;
  }
  const cells = findWaterRoute(grids, walker.x, walker.y, walker.destinationX, walker.destinationY,
    {
      random: state.rng?.values?.random1_7Bit ?? 0,
      /* A boat with isBoat 2 (the river boats) fills the field over the eight neighbours and routes by the tile random. */
      ...(walker.isBoat === RIVER_BOAT_KIND ? { eightFrom: { x: walker.x, y: walker.y }, mode: 1 } : {}),
      directionalBias: walker.type === WARSHIP_TYPE_ID
        && (walker.actionState === WARSHIP_MOVING_TO_ATTACK || walker.shipOrder === WARSHIP_ATTACK_ORDER)
        ? (walker.fastRunTileLimit ?? 0) : undefined,
    });
  if (!cells) return null;
  routes.set(walker, { destX: walker.destinationX, destY: walker.destinationY, cells });
  return cells;
}

/**
 * Facings of the water route of a boat walker that moves with the walker route tick (native
 * WalkerRouteToDestinationLive boat branch, read by the fishing boats through GathererMove): the route of
 * findWaterRoute with the options of the boat, turned into one facing per step. The flood fill from the flood point
 * (native suppressFlood) is not ported.
 * @param {Object} state city state with grids and rng
 * @param {Object} walker boat walker record (x, y, destinationX, destinationY, isBoat, type)
 * @returns {number[]|null} the facings, or null when the destination cannot be reached by water
 */
export function boatRouteDirections(state, walker) {
  const grids = state.grids;
  const cells = findWaterRoute(grids, walker.x, walker.y, walker.destinationX, walker.destinationY, {
    random: state.rng?.values?.random1_7Bit ?? 0,
    ...(walker.isBoat === RIVER_BOAT_KIND ? { eightFrom: { x: walker.x, y: walker.y }, mode: 1 } : {}),
    directionalBias: walker.type === WARSHIP_TYPE_ID
      && (walker.actionState === WARSHIP_MOVING_TO_ATTACK || walker.shipOrder === WARSHIP_ATTACK_ORDER)
      ? (walker.fastRunTileLimit ?? 0) : undefined,
  });
  if (!cells || cells.length === 0) return null;
  const facings = [];
  let from = { x: walker.x, y: walker.y };
  for (const cell of cells) {
    const to = pointOf(grids, cell);
    facings.push(generalDirection(from.x, from.y, to.x, to.y));
    from = to;
  }
  return facings;
}

setBoatRouteHook(boatRouteDirections);

/**
 * Tells whether a walker stands next to a grid tile (eight neighbours).
 * @param {{x: number, y: number}} walker walker record
 * @param {number} cell grid index of the tile
 * @returns {boolean} true when the tile is adjacent to the walker
 */
function isAdjacent(grids, walker, cell) {
  const { x: cx, y: cy } = pointOf(grids, cell);
  return Math.max(Math.abs(cx - walker.x), Math.abs(cy - walker.y)) === 1;
}

/**
 * Moves a ship one tile along its water route (native ShipMoved): the ship stands still on arrival, is lost when no
 * water route exists, and otherwise steps to the next water tile.
 * @param {Object} state city state with the terrain grid (state.grids)
 * @param {Object} walker ship walker record with its destination
 * @returns {number} the facing of the step (WalkerDirection 0 to 7), arrived, or lost
 */
export function stepShipOnWater(state, walker) {
  const step = peekShipStep(state, walker);
  if (step.cell >= 0) enterShipCell(state, walker, step.cell);
  return step.facing;
}

/**
 * Looks at the next water tile of a ship without moving it (native WalkerRouteStep: the facing is chosen at the tile
 * end, the tile is entered later at the middle of the tile).
 * @param {Object} state city state with the terrain grid (state.grids)
 * @param {Object} walker ship walker record with its destination
 * @returns {{facing: number, cell: number}} the facing (WalkerDirection 0 to 7, arrived or lost) and the grid index of
 *   the next water tile, or -1 when the ship does not enter a tile
 */
export function peekShipStep(state, walker) {
  if (walker.x === walker.destinationX && walker.y === walker.destinationY) {
    return { facing: WalkerDirection.arrived, cell: -1 };
  }
  const cells = remainingRoute(state, walker);
  if (!cells || cells.length === 0) return { facing: WalkerDirection.lost, cell: -1 };
  const next = cells[0];
  const { x: nx, y: ny } = pointOf(state.grids, next);
  return { facing: generalDirection(walker.x, walker.y, nx, ny), cell: next };
}

/**
 * Enters the water tile that peekShipStep returned: the ship stands on it, and its grid offset is the city grid start
 * plus the tile index.
 * @param {Object} state city state with the terrain grid and gridStart
 * @param {Object} walker ship walker record, updated in place
 * @param {number} cell grid index of the tile (the first cell of the remaining route)
 * @returns {void}
 */
export function enterShipCell(state, walker, cell) {
  const cells = remainingRoute(state, walker);
  if (cells && cells[0] === cell) cells.shift();
  const { x, y } = pointOf(state.grids, cell);
  // The native walker move (WalkerMoveTicks) leaves the tile chain of the old tile and joins the new one.
  const chain = ensureTileChain(state);
  if (chain) detachFromTile(chain, walker);
  walker.x = x;
  walker.y = y;
  walker.gridOffset = cell;
  if (chain) attachToTile(chain, walker);
}

/**
 * Drops the cached water route of a ship, so that its next step routes again (native WalkerDetachSlot and the
 * removeRoute of the ship actions).
 * @param {Object} walker ship walker record
 * @returns {void}
 */
export function detachShipRoute(walker) {
  routes.delete(walker);
}

/**
 * Lists the docks of the city in building id order; a dock's index in this list is its registry slot (native
 * DockRegistryIndex).
 * @param {Object} state city state with buildings
 * @returns {number[]} building ids of the docks in use
 */
export function dockIds(state) {
  const ids = [];
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    if (b.buildingType === BuildingType.Dock || b.buildingType === BuildingType.DockUp) ids.push(id);
  }
  return ids;
}

/**
 * Finds the water tile beside a dock: the first water tile around its footprint (native waterNextTo).
 * @param {Object} state city state with buildings and the terrain grid
 * @param {number} dockId dock building id
 * @returns {{x: number, y: number}|null} the sea tile, or null when no water touches the dock
 */
export function dockWaterPoint(state, dockId) {
  const b = state.buildings[dockId];
  if (!b) return null;
  const size = b.size || 1;
  for (let y = b.y - 1; y <= b.y + size; y += 1) {
    for (let x = b.x - 1; x <= b.x + size; x += 1) {
      const inside = x >= b.x && x < b.x + size && y >= b.y && y < b.y + size;
      if (!inside && isWaterTile(state.grids, x, y)) return { x, y };
    }
  }
  return null;
}

/**
 * Creates the ship hooks of the trade ships (state.shipHooks). The hooks read the city state, the terrain grid and the
 * dock buildings; they hold no state of their own.
 * @returns {Object} hooks: claimDock, dockPoint, waitingPoint, dockSlot, canLeaveDock, step
 */
export function createShipHooks() {
  return {
    /**
     * Claims a free dock with a water route for a ship that has not visited one on this trip.
     * @param {Object} state city state
     * @param {Object} walker ship walker record
     * @returns {number} the dock building id, or 0 when no dock can be claimed
     */
    claimDock(state, walker) {
      if ((walker.dockVisits ?? 0) >= 1) return 0;
      for (const id of dockIds(state)) {
        const dock = state.buildings[id];
        if (dock.boatWalkerId) continue;
        const point = dockWaterPoint(state, id);
        if (!point || !findWaterRoute(state.grids, walker.x, walker.y, point.x, point.y)) continue;
        dock.boatWalkerId = walker.id ?? 0;
        walker.dockVisits = (walker.dockVisits ?? 0) + 1;
        walker.dockWaitTicks = 0;
        return id;
      }
      return 0;
    },
    /**
     * The sea tile beside a dock.
     * @param {Object} state city state
     * @param {number} dockId dock building id
     * @returns {{x: number, y: number}|null} the sea tile, or null
     */
    dockPoint: (state, dockId) => dockWaterPoint(state, dockId),
    /**
     * No waiting point is modelled: a ship without a dock leaves.
     * @returns {null} always null
     */
    waitingPoint: () => null,
    /**
     * The registry slot of a dock: its index among the docks of the city.
     * @param {Object} state city state
     * @param {number} dockId dock building id
     * @returns {number} the slot, 0 when the dock is unknown
     */
    dockSlot: (state, dockId) => Math.max(0, dockIds(state).indexOf(dockId)),
    /**
     * Native TradeShipAssignmentInvalid: the ship's dock is gone, is not a dock, has no workers or lists another boat.
     * @param {Object} state city state
     * @param {Object} walker ship walker record (entertainmentBuildingId is its dock)
     * @returns {boolean} true when the ship has no valid dock
     */
    assignmentInvalid(state, walker) {
      const dock = state.buildings[walker.entertainmentBuildingId];
      if (!dock || dock.state !== BuildingState.InUse) return true;
      if (dock.buildingType !== BuildingType.Dock && dock.buildingType !== BuildingType.DockUp) return true;
      if ((dock.numWorkers ?? 0) <= 0) return true;
      return dock.boatWalkerId !== walker.id;
    },
    /**
     * Native TradeShipCanLeaveDock: a ship may cast off at once from a dock that is not in use or has no workers; else it
     * waits while a pusher of the dock still works, then counts ten ticks (the count stays at eleven).
     * @param {Object} state city state
     * @param {Object} walker ship walker record (entertainmentBuildingId is its dock)
     * @returns {boolean} true when the ship may cast off
     */
    canLeaveDock(state, walker) {
      const dock = state.buildings[walker.entertainmentBuildingId];
      if (!dock || dock.state !== BuildingState.InUse || (dock.buildingType !== BuildingType.Dock
        && dock.buildingType !== BuildingType.DockUp) || (dock.numWorkers ?? 0) <= 0) return true;
      for (const pusherId of dock.dockWalkerIds ?? [dock.dockPusherId ?? 0]) {
        const pusher = pusherId ? state.walkers[pusherId] : null;
        if (pusher && pusher.state === WalkerState.Alive && pusher.actionState !== DOCKER_IDLE) return false;
      }
      walker.dockWaitTicks = (walker.dockWaitTicks ?? 0) + 1;
      if (walker.dockWaitTicks < DOCK_LEAVE_TICKS) return false;
      walker.dockWaitTicks = DOCK_LEAVE_TICKS + 1;
      return true;
    },
    /**
     * Moves the ship one tile on water (see stepShipOnWater).
     * @param {Object} state city state
     * @param {Object} walker ship walker record
     * @returns {number} the facing, arrived or lost
     */
    step: (state, walker) => stepShipOnWater(state, walker),
  };
}

/**
 * Builds the water distance field from a tile (native WaterRoutingBuildDistance with the tile as the source) and returns
 * the reach test of the ships: a tile is reached when the field gives it a distance and its routing class is not blocked
 * (native WaterReachable). The test reads the field of the last build, so it is valid until the next field is built.
 * @param {{terrain: ArrayLike<number>}|undefined} grids city grids holding the terrain flags
 * @param {number} x source column
 * @param {number} y source row
 * @returns {(x: number, y: number) => boolean} the reach test; always false for a land source
 */
export function waterFieldFrom(grids, x, y) {
  if (!isWaterTile(grids, x, y)) return () => false;
  const cell = cellOf(grids, x, y);
  if (!buildWaterDistance(grids, cell, cell)) return () => false;
  const generation = fieldGeneration;
  return (tx, ty) => isWaterTile(grids, tx, ty) && fieldStamp[cellOf(grids, tx, ty)] === generation
    && routingClass(grids, tx, ty) !== ROUTE_BLOCKED;
}

/**
 * Trade hooks and ship hooks of a city state, set once: the ships sell and buy through the storage yards (TRADE_HOOKS)
 * and sail on the water routes (createShipHooks). The legion march and the shipyard queue rank of the transports and
 * the flood hook of the walkers on the water (floodMoveWalkerToDryTile) are supplied when missing. Existing hooks are kept.
 * @param {Object} state city state
 * @returns {Object} the same state
 */
export function attachShipServices(state) {
  state.tradeHooks ??= TRADE_HOOKS;
  state.shipHooks ??= createShipHooks();
  state.shipHooks.landFarthestOnLine ??= landFarthestOnLine;
  state.shipHooks.nearestFreeLand ??= nearestFreeLand;
  state.shipHooks.legionMoveTo ??= legionMoveTo;
  state.shipHooks.dockOrderRank ??= dockOrderRank;
  if (state.flood) {
    state.flood.hooks ??= {};
    state.flood.hooks.moveWalkerToDryTile ??= floodMoveWalkerToDryTile;
  }
  return state;
}
