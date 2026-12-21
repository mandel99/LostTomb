/**
 * Water routing of the sea ships: the native water distance field (WaterRouting.c) over the water tiles of the city terrain grid, and the
 * ship hooks (state.shipHooks, see walkerTypes/tradeShips.js) that send the trade ships from the river entry to a
 * free dock and back to the river exit.
 *
 * Original owners: game/map/SceneRouting.c (MapRoutingInitializeWater: the water routing grid, water tiles are
 * passable), game/platform/WindowsSimulation.c (ShipClaimDock, ShipDockIndex, ShipCanLeave, the ship water hooks),
 * game/walker/RecordQueries.c (TradeShipCanLeaveDock), game/walker/TraderLive.c (ShipClaimDock, ShipRequeue).
 *
 * Routing: the FIFO distance field of WaterRouting.c with the native routing classes (land passable, coastal water
 * blocked, outer-ring water deferred with +4 cost and four passes), then a walk to the smallest label. Not ported: the
 * tile-direction blocks (routing values 255 and 253) and the native route table (MapRouteBuildWater). A ship takes one
 * visit to a dock per trip, then sails back to the river exit; the dock has no waiting point, so a ship without a free
 * dock leaves. canLeaveDock uses the native can-leave rule only.
 */
import { WalkerDirection, generalDirection } from "./walkers.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { TRADE_HOOKS } from "./trade.js";
import { landFarthestOnLine, nearestFreeLand } from "./shipLanding.js";
import { legionMoveTo } from "./legionRoute.js";
import { dockOrderRank } from "./shipyardQueue.js";
import { floodMoveWalkerToDryTile } from "./floodWalkers.js";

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
  if (!grids?.terrain || x < 0 || y < 0 || x >= MAP_SIDE || y >= MAP_SIDE) return false;
  return (grids.terrain[gridIndex(x, y)] & TERRAIN_WATER) !== 0;
}

/**
 * Routing class of a grid tile for the water distance field (native routing tile values of MapRoutingUpdateWaterRect):
 * land (252) is passed through, a water tile with a land neighbour (255) is blocked, a water tile on the outer ring of
 * the map (254) is deferred, and other water tiles are open (0). The native tile directions that block or defer more
 * tiles (255 and 253 from tileDirection) are not in the city grid and are not modelled.
 * @param {{terrain: ArrayLike<number>, width?: number, height?: number}|undefined} grids city grids
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {number} the routing class: ROUTE_LAND, ROUTE_BLOCKED, ROUTE_DEFERRED or ROUTE_OPEN
 */
function routingClass(grids, x, y) {
  if (!isWaterTile(grids, x, y)) return ROUTE_LAND;
  for (const [dx, dy] of NEIGHBOURS_EIGHT) {
    if (!isWaterTile(grids, x + dx, y + dy)) return ROUTE_BLOCKED;
  }
  const width = grids?.width ?? MAP_SIDE;
  const height = grids?.height ?? MAP_SIDE;
  if (x < 1 || y < 1 || y > height - 2 || x > width - 2) return ROUTE_DEFERRED;
  return ROUTE_OPEN;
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
  const destX = destCell % MAP_SIDE;
  if (routingClass(grids, destX, (destCell - destX) / MAP_SIDE) === ROUTE_LAND) return false;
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
    const cx = cell % MAP_SIDE;
    const cy = (cell - cx) / MAP_SIDE;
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
      if (nx < 0 || ny < 0 || nx >= MAP_SIDE || ny >= MAP_SIDE) continue;
      const next = gridIndex(nx, ny);
      if (fieldStamp[next] === generation) continue;
      const nextClass = routingClass(grids, nx, ny);
      if (nextClass === ROUTE_BLOCKED) continue;
      fieldStamp[next] = generation;
      fieldDistance[next] = fieldDistance[cell] + 1 + (nextClass === ROUTE_DEFERRED ? DEFERRED_COST : 0);
      fieldQueue[tail] = next;
      tail = (tail + 1) % cells;
      queued += 1;
    }
  }
  return fieldStamp[startCell] === generation;
}

/**
 * Finds the water route between two tiles: the distance field is built from the destination, then the route steps
 * from the start to the neighbour with the smallest smaller distance until the destination. A deferred tile has a
 * larger distance step than its neighbours, so the walk takes the smallest label below the current one instead of
 * only the label one less. The start tile is not part of the result; the destination is. Native tie-breaking is not
 * ported (the first neighbour in north, east, south, west order wins).
 * @param {{terrain: ArrayLike<number>}|undefined} grids city grids holding the terrain flags
 * @param {number} startX start tile column
 * @param {number} startY start tile row
 * @param {number} destX destination tile column (must be a water tile)
 * @param {number} destY destination tile row
 * @returns {number[]|null} grid indices of the route tiles in order, or null when no water route exists
 */
export function findWaterRoute(grids, startX, startY, destX, destY) {
  if (!isWaterTile(grids, destX, destY)) return null;
  const start = gridIndex(startX, startY);
  const goal = gridIndex(destX, destY);
  if (start === goal) return [];
  if (!buildWaterDistance(grids, start, goal)) return null;
  const generation = fieldGeneration;
  const cells = [];
  let cell = start;
  while (cell !== goal) {
    const cx = cell % MAP_SIDE;
    const cy = (cell - cx) / MAP_SIDE;
    let step = -1;
    let best = fieldDistance[cell];
    for (const [dx, dy] of NEIGHBOURS) {
      const nx = cx + dx;
      const ny = cy + dy;
      if (nx < 0 || ny < 0 || nx >= MAP_SIDE || ny >= MAP_SIDE) continue;
      const next = gridIndex(nx, ny);
      if (fieldStamp[next] === generation && fieldDistance[next] < best) {
        best = fieldDistance[next];
        step = next;
      }
    }
    if (step < 0) return null;
    cells.push(step);
    cell = step;
  }
  return cells;
}

/**
 * Returns the remaining route of a ship to its destination, reusing the cached route while the ship keeps to it.
 * @param {{terrain: ArrayLike<number>}|undefined} grids city grids holding the terrain flags
 * @param {Object} walker ship walker record (x, y, destinationX, destinationY)
 * @returns {number[]|null} remaining grid indices, or null when the destination cannot be reached by water
 */
function remainingRoute(grids, walker) {
  const cached = routes.get(walker);
  if (cached && cached.destX === walker.destinationX && cached.destY === walker.destinationY
    && cached.cells.length > 0 && isAdjacent(walker, cached.cells[0])) {
    return cached.cells;
  }
  const cells = findWaterRoute(grids, walker.x, walker.y, walker.destinationX, walker.destinationY);
  if (!cells) return null;
  routes.set(walker, { destX: walker.destinationX, destY: walker.destinationY, cells });
  return cells;
}

/**
 * Tells whether a walker stands next to a grid tile (eight neighbours).
 * @param {{x: number, y: number}} walker walker record
 * @param {number} cell grid index of the tile
 * @returns {boolean} true when the tile is adjacent to the walker
 */
function isAdjacent(walker, cell) {
  const cx = cell % MAP_SIDE;
  const cy = (cell - cx) / MAP_SIDE;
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
  const cells = remainingRoute(state.grids, walker);
  if (!cells || cells.length === 0) return { facing: WalkerDirection.lost, cell: -1 };
  const next = cells[0];
  const nx = next % MAP_SIDE;
  const ny = (next - nx) / MAP_SIDE;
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
  const cells = remainingRoute(state.grids, walker);
  if (cells && cells[0] === cell) cells.shift();
  const nx = cell % MAP_SIDE;
  walker.x = nx;
  walker.y = (cell - nx) / MAP_SIDE;
  walker.gridOffset = (state.gridStart ?? 0) + cell;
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
  const cell = gridIndex(x, y);
  if (!buildWaterDistance(grids, cell, cell)) return () => false;
  const generation = fieldGeneration;
  return (tx, ty) => isWaterTile(grids, tx, ty) && fieldStamp[gridIndex(tx, ty)] === generation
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
