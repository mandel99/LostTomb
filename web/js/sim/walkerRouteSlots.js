/**
 * Route slots of the walkers: a walker that walks a route holds one of the route slots (slotLinkId) with the length of
 * its route (routeLength) and the steps it has made (routeProgress). Original owners: game/walker/RouteToDestinationLive.c
 * (WalkerRouteToDestinationLive), game/walker/RecordQueries.c (WalkerRouteGetFirstAvailable, WalkerDetachSlotLink),
 * game/walker/RouteDirectionLive.c and game/walker/UpdateCycleLive.c (WalkerRouteTicksLive).
 *
 * A slot stores the facing of every step of its route (native routeBytes, one row of the step limit per slot) and a walker
 * on a slot follows the stored facings, arriving when its steps are used up (slotMoveTick, game/walker/TerrainCheckLive.c
 * for the terrain check of each step).
 *
 * The stored path is the native land route (routeSearch.js nativeLandRoute: distance fill, path build, step limit). Unresolved
 * against the native code: the boat routes are not held in slots, shipRouting.js ports them (the native water branch of
 * WalkerRouteToDestinationLive) and steps the ships along the route each one holds; a city without routing grids has no native route and the
 * web route search stands in. The terrain check (checkNextTerrain, also used by the route
 * tick of walkers.js through setTerrainCheckHook) is complete for land walkers, with the ferry landing branch. The heat that an
 * attacking walker adds to a building tile is cellHeat.js addHeat (state.walkerHooks.addHeat overrides it). The boat branch of the
 * check reroutes a boat off open water (shipRouting.js waterRoutingValue).
 */
import { WalkerState } from "./cityState.js";
import {
  routeCellsTo, moveToNextTile, advanceMovementPixels, generalDirection, WalkerDirection, DIRECTION_COUNT, PROGRESS_PER_TILE,
  PROGRESS_MOVE_TILE, removeHeldRoute, speedScheduleStep,
} from "./walkers.js";
import { nativeLandRoute, hasNativeLandRoute } from "./routeSearch.js";
import { BuildingType } from "./buildMenu.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { nearestFreeLand } from "./shipLanding.js";
import { attachToTile, detachFromTile } from "./tileChain.js";
import { addHeat } from "./cellHeat.js";
import { waterRoutingValue } from "./shipRouting.js";
import { FERRY_QUEUE_CAPACITY, enqueueFerryPassenger, relocateTurnedAwayWalker } from "./ferry.js";

/** Number of route slots; slot 0 means no slot (native routeOwners table size). */
export const ROUTE_SLOT_COUNT = 1000;
/** Steps one slot stores (native route row length). */
export const ROUTE_STEP_LIMIT = 500;
/** Grid offset of the neighbour in each facing. */
const FACING_DELTA = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Terrain flags the step check reads (native TerrainFlag). */
const TERRAIN_WATER = 4;
const TERRAIN_BUILDING = 8;
const TERRAIN_ROAD = 64;
const TERRAIN_ACCESS_RAMP = 1024;
const TERRAIN_WALL = 16384;
const TERRAIN_GATEHOUSE = 32768;
const TERRAIN_MONUMENT_SITE = 268435456;
const TERRAIN_MONUMENT_FLOOR = 1073741824;
/** Terrain flags that never block a step (native TerrainMaskNotClear without garden and rubble: the bits cleared here). */
const TERRAIN_NOT_CLEAR = ~(128 | 2048 | 8192 | 65536 | 16777216 | 268435456 | 32 | 4096) >>> 0;
/** Buildings on a road that turn away a service roamer heading for its patrol target (native WalkerCheckNextTerrainLive). */
const ROAMER_BLOCKING_TYPES = new Set([
  BuildingType.MudGatehouse, BuildingType.BrickGatehouse, BuildingType.Gatehouse, BuildingType.MudGatehouseUp,
  BuildingType.BrickGatehouseUp, BuildingType.GatehouseUp, BuildingType.Roadblock,
]);
/** Terrain usages the step check reads (native TerrainUsage). */
const USAGE_ANY = 0;
const USAGE_ATTACK = 2;
const USAGE_WALLS = 4;
const USAGE_ROADS_OR_SITE = 7;
const USAGE_OPEN_TERRAIN = 6;
const USAGE_UNRESTRICTED = 11;
/** Walker types the land relocation reads (native WalkerTypeIds). */
const WALKER_TYPE_HOMELESS = 3;
const WALKER_TYPE_FUNERAL = 94;
const TERRAIN_FLOODPLAIN = 65536;
/** Route steps a walker takes at once across a ferry landing without boarding (native loop of three). */
const FERRY_CROSSING_STEPS = 3;

/**
 * Route owner table of the city: the walker that holds each slot.
 * @param {{routeOwners?: Int16Array}} state city state (the table is created on first use)
 * @returns {Int16Array} owner walker id per slot
 */
function routeOwners(state) {
  if (!state.routeOwners) state.routeOwners = new Int16Array(ROUTE_SLOT_COUNT);
  return state.routeOwners;
}

/**
 * Gives up the route slot of a walker (native WalkerDetachSlotLink): the slot is freed when the walker still owns it.
 * @param {{routeOwners?: Int16Array}} state city state
 * @param {{id: number, slotLinkId?: number}} walker walker record
 * @returns {void}
 */
export function detachRouteSlot(state, walker) {
  // The route the walker follows without a slot is dropped as well (native WalkerDetachSlotLink ends the route).
  removeHeldRoute(walker);
  const slot = walker.slotLinkId ?? 0;
  if (slot <= 0) return;
  const owners = routeOwners(state);
  if (owners[slot] === walker.id) owners[slot] = 0;
  walker.slotLinkId = 0;
}

/**
 * Finds the first free route slot (native WalkerRouteGetFirstAvailable). A slot whose owner no longer holds it, or is not
 * alive, is free again.
 * @param {{walkers: Array<Object>, routeOwners?: Int16Array}} state city state
 * @param {Object} walker walker record asking for the slot
 * @returns {number} the slot, or 0 when all slots are taken
 */
function firstAvailableSlot(state, walker) {
  const owners = routeOwners(state);
  const own = walker.slotLinkId ?? 0;
  if (own !== 0) {
    if (owners[own] === walker.id) {
      walker.slotLinkId = 0;
      owners[own] = 0;
      return own;
    }
    walker.slotLinkId = 0;
  }
  for (let slot = 1; slot < ROUTE_SLOT_COUNT; slot += 1) {
    const owner = owners[slot];
    if (owner === 0) return slot;
    if (owner < 0 || owner >= state.walkers.length) {
      owners[slot] = 0;
      return slot;
    }
    const holder = state.walkers[owner];
    if (holder.slotLinkId !== slot) {
      owners[slot] = 0;
      return slot;
    }
    if (holder.state !== WalkerState.Alive) {
      holder.slotLinkId = 0;
      owners[slot] = 0;
      return slot;
    }
  }
  return 0;
}

/**
 * Assigns the walker a route slot to its destination tile (native WalkerRouteToDestinationLive, road route): the slot, the
 * route length and a zero progress are stored. A walker without a free slot or without a route keeps no slot.
 * @param {{walkers: Array<Object>, grids?: Object, gridStart?: number, routeOwners?: Int16Array}} state city state
 * @param {Object} walker walker record (destinationX and destinationY name the destination tile)
 * @returns {void}
 */
export function routeToDestination(state, walker) {
  walker.slotLinkId = 0;
  walker.routeProgress = 0;
  walker.routeLength = 0;
  if (!state.grids?.terrain) return;
  const slot = firstAvailableSlot(state, walker);
  if (slot === 0) return;
  const destination = mapTileGridIndex(walker.destinationX, walker.destinationY, state.gridStart ?? 0);
  const usage = walker.terrainUsage ?? 0;
  let facings = nativeLandRoute(state.grids, walker.gridOffset, destination, usage, state);
  if (!facings && (!hasNativeLandRoute(usage) || !state.grids.citizenRouting)) {
    /* A city without routing grids has no native route: the web route search stands in. */
    const cells = routeCellsTo(state.grids, walker.gridOffset, destination);
    if (cells && cells.length > 0 && cells.length < ROUTE_STEP_LIMIT) {
      let previous = walker.gridOffset;
      facings = Uint8Array.from(cells, (cell) => {
        const facing = FACING_DELTA.indexOf(cell - previous);
        previous = cell;
        return facing;
      });
    }
  }
  const length = facings ? facings.length : 0;
  if (length === 0) return;
  routeBytes(state).set(facings, slot * ROUTE_STEP_LIMIT);
  walker.slotLinkId = slot;
  walker.routeLength = length;
  routeOwners(state)[slot] = walker.id;
}

/**
 * Stored step facings of all route slots (native routeBytes).
 * @param {{routeBytes?: Uint8Array}} state city state (the table is created on first use)
 * @returns {Uint8Array} ROUTE_SLOT_COUNT rows of ROUTE_STEP_LIMIT facings
 */
function routeBytes(state) {
  if (!state.routeBytes) state.routeBytes = new Uint8Array(ROUTE_SLOT_COUNT * ROUTE_STEP_LIMIT);
  return state.routeBytes;
}

/**
 * Facing of the next step of a walker from its slot (native WalkerUpdateRouteDirection): a walker without a slot arrives
 * on its destination tile and is lost anywhere else; a walker that used up its steps gives up the slot and arrives.
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {number} facing, or the arrived or lost direction
 */
function slotDirection(state, walker) {
  if ((walker.slotLinkId ?? 0) <= 0) {
    return generalDirection(walker.x, walker.y, walker.destinationX, walker.destinationY) === WalkerDirection.arrived
      ? WalkerDirection.arrived : WalkerDirection.lost;
  }
  if (walker.routeProgress >= walker.routeLength) {
    detachRouteSlot(state, walker);
    return WalkerDirection.arrived;
  }
  return routeBytes(state)[walker.slotLinkId * ROUTE_STEP_LIMIT + walker.routeProgress];
}

/** Walker action of a walker that waits for a ferry (WalkerMotionIds.h WalkerActionWaitingForFerry). */
const ACTION_WAITING_FOR_FERRY = 7;
/** Direction a soldier takes when its next tile is an enemy building to attack (native 11). */
const DIRECTION_ATTACK = 11;
/** Largest walker type of the ferry kind table (native TombArtisan). */
const FERRY_KIND_LAST_TYPE = 108;
/** Ferry kind per walker type from type 1 (native switch byte map at 4B3B70): 0 keeps walking, 1 boards, 2 reroutes. */
const FERRY_KIND = Object.freeze([
  0, 0, 0, 1, 2, 2, 2, 2, 1, 2, 1, 1, 1, 2, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 2,
  2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 1, 2, 2, 2, 1, 1,
  1, 2, 2, 2, 1, 2, 2, 2, 2, 1, 2, 2, 2, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 1,
]);
/** Heat a tile gets from an attacking walker in the attack check: 10 for classes 1 and 2, 200 for class 3, else 400. */
const HEAT_LIGHT = 10;
const HEAT_CLASS_THREE = 200;
const HEAT_OTHER = 400;

/**
 * The route link of a walker on a route slot, as the ferry branch of the terrain check reads and moves it.
 * @param {Object} state city state
 * @param {Object} walker walker record with a route slot
 * @returns {{progress: number, length: number, facingAt: Function, detach: Function, advance: Function}} the link
 */
function slotLink(state, walker) {
  return {
    progress: walker.routeProgress ?? 0,
    length: walker.routeLength ?? 0,
    facingAt: (position) => routeBytes(state)[walker.slotLinkId * ROUTE_STEP_LIMIT + position],
    detach: () => detachRouteSlot(state, walker),
    advance: () => {
      walker.direction = slotDirection(state, walker);
      walker.previousDirection = walker.direction;
      walker.routeProgress = (walker.routeProgress ?? 0) + 1;
    },
  };
}

/**
 * Finds whether the rest of a walker's route reaches the linked landing of a ferry landing (native
 * WalkerRouteFindFerryOnPath): the route is followed from the walker's tile.
 * @param {Object} state city state with buildings and grids
 * @param {Object} walker walker record
 * @param {{progress: number, length: number, facingAt: Function}} link route link of the walker
 * @param {number} landingId the landing on the next tile
 * @returns {number} 1 when the linked landing is reached and both are staffed, 0 when it is reached unstaffed, 2 when not reached
 */
function findFerryOnPath(state, walker, link, landingId) {
  let position = link.progress;
  let tile = walker.gridOffset;
  const linked = state.buildings[landingId]?.linkedFerryBuildingId ?? 0;
  while (position < link.length) {
    const onTile = state.grids.buildingIds?.[tile] ?? 0;
    if (state.buildings[onTile]?.buildingType === BuildingType.FerryLanding && onTile === linked) {
      return (state.buildings[landingId].numWorkers > 0 && state.buildings[linked].numWorkers > 0) ? 1 : 0;
    }
    tile += FACING_DELTA[link.facingAt(position)];
    position += 1;
  }
  return 2;
}

/**
 * The ferry landing branch of the terrain check: a walker of a boarding kind queues for the ferry when its route reaches the
 * staffed linked landing (and is turned away when the queue is full), a walker of the walking kind crosses the landing in
 * three route steps, the others reroute.
 * @param {Object} state city state with buildings, grids, walkers and ferryQueues
 * @param {Object} walker walker record
 * @param {number} landingId building id of the landing on the next tile
 * @param {Object | null} link route link of the walker, or null when it has no route
 * @returns {void}
 */
function checkFerryLanding(state, walker, landingId, link) {
  const type = walker.type ?? 0;
  if (type === 0 || type > FERRY_KIND_LAST_TYPE) {
    walker.direction = WalkerDirection.reroute;
    return;
  }
  const kind = FERRY_KIND[type - 1];
  if (kind === 0) return;
  if (kind === 2 || !link) {
    walker.direction = WalkerDirection.reroute;
    return;
  }
  const landing = state.buildings[landingId];
  const result = findFerryOnPath(state, walker, link, landingId);
  if (result === 1) {
    const queue = state.ferryQueues?.[landing.ferryQueueId ?? 0];
    const full = !queue || queue.passengers.length >= FERRY_QUEUE_CAPACITY;
    if (!full && landing.numWorkers > 0 && state.buildings[landing.linkedFerryBuildingId].numWorkers > 0) {
      if (walker.actionState === ACTION_WAITING_FOR_FERRY) return;
      enqueueFerryPassenger(state, landing.ferryQueueId, walker.id);
      walker.actionStateBeforeWait = walker.actionState;
      walker.actionState = ACTION_WAITING_FOR_FERRY;
      link.detach();
      const boat = state.walkers[landing.walkerId];
      if (boat) boat.waitTicks = 0;
      return;
    }
    link.detach();
    relocateTurnedAwayWalker(state, walker.id);
    return;
  }
  if (result !== 2) {
    walker.direction = WalkerDirection.reroute;
    return;
  }
  for (let step = 0; step < FERRY_CROSSING_STEPS; step += 1) {
    link.advance();
    moveToNextTile(walker, state.grids);
    if (walker.direction >= DIRECTION_COUNT) return;
  }
}

/**
 * Checks the tile of the next step (native WalkerCheckNextTerrainLive, land walker): roads, access ramps and monument floor
 * are open, walls, gatehouses, water and buildings force a reroute, except a monument site tile, a pyramid for a walker
 * that may cross it and some buildings. The attack usage reads the noncitizen grid (a tile of a building to attack turns the
 * walker to the attack direction), the walls usage the wall grid, and a ferry landing queues or lets the walker cross.
 * @param {Object} state city state with grids
 * @param {Object} walker walker record whose direction is a facing
 * @param {Object | null} [link] route link of the walker (progress, length, facingAt, detach, advance); default: its route slot
 * @returns {void}
 */
export function checkNextTerrain(state, walker, link = null) {
  const direction = walker.direction;
  if (direction >= DIRECTION_COUNT || walker.terrainUsage === USAGE_UNRESTRICTED) return;
  const tile = walker.gridOffset + FACING_DELTA[direction];
  const raw = state.grids.terrain[tile];
  const masked = (raw & TERRAIN_NOT_CLEAR) >>> 0;
  if (walker.isBoat) {
    if ((raw & TERRAIN_WATER) === 0 || waterRoutingValue(state.grids, tile) < 0) walker.direction = WalkerDirection.reroute;
    return;
  }
  const usage = walker.terrainUsage ?? USAGE_ANY;
  if (usage === USAGE_ATTACK) {
    const value = state.grids.noncitizenRouting?.[tile] ?? 0;
    if (value < 0) walker.direction = WalkerDirection.reroute;
    else if (value !== 0 && value !== 5 && !(value === 2 && (raw & TERRAIN_ACCESS_RAMP) !== 0)) {
      walker.attackDirection = direction;
      walker.direction = DIRECTION_ATTACK;
      if (((state.tick ?? 0) & 3) === 0) {
        (state.walkerHooks?.addHeat ?? addHeat)(state, tile, (value === 1 || value === 2) ? HEAT_LIGHT : value === 3 ? HEAT_CLASS_THREE : HEAT_OTHER);
      }
    }
    return;
  }
  if (usage === USAGE_WALLS) {
    if ((state.grids.wallRouting?.[tile] ?? 0) < 0) walker.direction = WalkerDirection.reroute;
    return;
  }
  const land = state.grids.citizenRouting?.[tile] ?? 0;
  if (usage === USAGE_OPEN_TERRAIN) {
    if (land === -1 && (raw & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) === 0) walker.direction = WalkerDirection.reroute;
    return;
  }
  const type = walker.type ?? 0;
  if ((land === 1 || land === 3) && (type === 0 || (type > WALKER_TYPE_HOMELESS && type !== WALKER_TYPE_FUNERAL))) {
    relocateWalker(state, walker);
    (link ?? slotLink(state, walker)).detach();
    walker.direction = WalkerDirection.reroute;
  }
  const buildingId = state.grids.buildingIds?.[tile] ?? 0;
  const buildingType = state.buildings?.[buildingId]?.buildingType;
  // A service roamer heading for its patrol target (native walker move mode 1) is turned away by a gatehouse or a
  // roadblock on the road.
  const roamerRoute = (state.walkerMoveMode ?? 0) !== 0;
  if ((masked & (TERRAIN_ROAD | TERRAIN_ACCESS_RAMP | TERRAIN_MONUMENT_FLOOR)) !== 0) {
    if (roamerRoute && (masked & TERRAIN_BUILDING) !== 0 && ROAMER_BLOCKING_TYPES.has(buildingType)) {
      walker.direction = WalkerDirection.reroute;
    }
    return;
  }
  if ((masked & (TERRAIN_WALL | TERRAIN_GATEHOUSE)) !== 0) {
    walker.direction = WalkerDirection.reroute;
    return;
  }
  if ((masked & TERRAIN_BUILDING) === 0) {
    if ((masked & TERRAIN_WATER) !== 0) walker.direction = WalkerDirection.reroute;
    return;
  }
  if ((raw & TERRAIN_MONUMENT_SITE) !== 0) return;
  if (buildingType === BuildingType.TriumphalArch || buildingType === BuildingType.FestivalSquare
    || (buildingType === BuildingType.FortGround && usage !== USAGE_ANY)
    || (buildingType === BuildingType.Pyramid && usage === USAGE_ROADS_OR_SITE)) return;
  if (buildingType !== BuildingType.FerryLanding || roamerRoute) {
    walker.direction = WalkerDirection.reroute;
    return;
  }
  checkFerryLanding(state, walker, buildingId, link ?? (walker.slotLinkId > 0 ? slotLink(state, walker) : null));
}

/**
 * Moves a walker to the nearest free land tile with progress 15 (native TerrainCheckLive Relocate): it leaves the tile
 * chain of its old tile and joins the one of the new tile.
 * @param {Object} state city state with grids
 * @param {Object} walker walker record
 * @returns {void}
 */
function relocateWalker(state, walker) {
  const tile = nearestFreeLand(state, walker.x, walker.y);
  const chain = state.grids.tileChain;
  if (chain) detachFromTile(chain, walker);
  walker.x = tile.x;
  walker.y = tile.y;
  walker.gridOffset = mapTileGridIndex(tile.x, tile.y, state.gridStart ?? 0);
  walker.progressOnTile = PROGRESS_PER_TILE;
  if (chain) attachToTile(chain, walker);
}

/** Speed mode of one progress step per tick, used by a state without the figure table (tests and tools). */
const SPEED_MODE_WITHOUT_TABLE = 6;

/**
 * Moves a walker along its route slot for one tick at the speed of its type (native WalkerSpeedScheduleLive into
 * WalkerRouteTicksLive); the native walker move mode is cleared whenever the schedule reaches the route ticks.
 * @param {Object} state city state with grids and figureSpeeds
 * @param {Object} walker walker record (destinationX and destinationY name the destination tile)
 * @returns {number} the walker direction after the move
 */
export function moveOnSlot(state, walker) {
  const mode = state.figureSpeeds ? state.figureSpeeds[walker.type] ?? 0 : SPEED_MODE_WITHOUT_TABLE;
  walker.speedPhase ??= 0;
  speedScheduleStep(walker, mode, (w, steps) => {
    for (let step = 0; step < steps; step += 1) if (slotMoveTick(state, w) >= DIRECTION_COUNT) break;
    state.walkerMoveMode = 0;
    return w.direction;
  });
  return walker.direction;
}

/**
 * One progress step of a walker on its route slot (the loop body of native WalkerRouteTicksLive): the progress on the
 * tile grows; at the tile end a walker without a slot is given one, the next facing is read from the slot and checked,
 * and a facing counts one route step; halfway the walker steps onto the next tile.
 * @param {Object} state city state with grids
 * @param {Object} walker walker record (destinationX and destinationY name the destination tile)
 * @returns {number} the direction after the step
 */
export function slotMoveTick(state, walker) {
  walker.progressOnTile += 1;
  if (walker.progressOnTile >= PROGRESS_PER_TILE) {
    walker.progressOnTile = PROGRESS_PER_TILE;
    if ((walker.slotLinkId ?? 0) <= 0) routeToDestination(state, walker);
    walker.direction = slotDirection(state, walker);
    checkNextTerrain(state, walker);
    if (walker.direction >= DIRECTION_COUNT) return walker.direction;
    walker.routeProgress = (walker.routeProgress ?? 0) + 1;
    walker.previousDirection = walker.direction;
    walker.progressOnTile = 0;
  }
  if (walker.progressOnTile === PROGRESS_MOVE_TILE) moveToNextTile(walker, state.grids);
  advanceMovementPixels(walker, walker.direction);
  return walker.direction;
}
