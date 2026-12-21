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
 * against the native code: the usages Attack, Animal and Legion have their own searches that are not ported (the web route search stands
 * in, as it does for a city without routing grids); the water and boat routes are not ported. The terrain check leaves out the ferry landing (a ferry landing
 * forces a reroute; ferry.js handles the ferry walkers).
 */
import { WalkerState } from "./cityState.js";
import {
  routeCellsTo, moveToNextTile, advanceMovementPixels, generalDirection, WalkerDirection, DIRECTION_COUNT, PROGRESS_PER_TILE,
  PROGRESS_MOVE_TILE,
} from "./walkers.js";
import { nativeLandRoute, hasNativeLandRoute } from "./routeSearch.js";
import { BuildingType } from "./buildMenu.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { nearestFreeLand } from "./shipLanding.js";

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
/** Terrain usages the step check reads (native TerrainUsage). */
const USAGE_ANY = 0;
const USAGE_ROADS_OR_SITE = 7;
const USAGE_OPEN_TERRAIN = 6;
const USAGE_UNRESTRICTED = 11;
/** Walker types the land relocation reads (native WalkerTypeIds). */
const WALKER_TYPE_HOMELESS = 3;
const WALKER_TYPE_FUNERAL = 94;
const TERRAIN_FLOODPLAIN = 65536;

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
  let facings = nativeLandRoute(state.grids, walker.gridOffset, destination, usage);
  if (!facings && (!hasNativeLandRoute(usage) || !state.grids.citizenRouting)) {
    /* The usages Attack, Animal and Legion are not ported and a city without routing grids has none: the web route
     * search stands in. */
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

/**
 * Checks the tile of the next step (native WalkerCheckNextTerrainLive, land walker): roads, access ramps and monument floor
 * are open, walls, gatehouses, water and buildings force a reroute, except a monument site tile and a pyramid for a walker
 * that may cross it.
 * @param {Object} state city state with grids
 * @param {Object} walker walker record whose direction is a facing
 * @returns {void}
 */
function checkNextTerrain(state, walker) {
  const direction = walker.direction;
  if (direction >= DIRECTION_COUNT || walker.terrainUsage === USAGE_UNRESTRICTED) return;
  const tile = walker.gridOffset + FACING_DELTA[direction];
  const raw = state.grids.terrain[tile];
  const masked = (raw & TERRAIN_NOT_CLEAR) >>> 0;
  const land = state.grids.citizenRouting?.[tile] ?? 0;
  if (walker.terrainUsage === USAGE_OPEN_TERRAIN) {
    if (land === -1 && (raw & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) === 0) walker.direction = WalkerDirection.reroute;
    return;
  }
  const type = walker.type ?? 0;
  if ((land === 1 || land === 3) && (type === 0 || (type > WALKER_TYPE_HOMELESS && type !== WALKER_TYPE_FUNERAL))) {
    relocateWalker(state, walker);
    detachRouteSlot(state, walker);
    walker.direction = WalkerDirection.reroute;
  }
  if ((masked & (TERRAIN_ROAD | TERRAIN_ACCESS_RAMP | TERRAIN_MONUMENT_FLOOR)) !== 0) return;
  if ((masked & (TERRAIN_WALL | TERRAIN_GATEHOUSE)) !== 0) {
    walker.direction = WalkerDirection.reroute;
    return;
  }
  if ((masked & TERRAIN_BUILDING) === 0) {
    if ((masked & TERRAIN_WATER) !== 0) walker.direction = WalkerDirection.reroute;
    return;
  }
  if ((raw & TERRAIN_MONUMENT_SITE) !== 0) return;
  const building = state.buildings?.[state.grids.buildingIds?.[tile] ?? 0];
  const buildingType = building?.buildingType;
  if (buildingType === BuildingType.TriumphalArch || buildingType === BuildingType.FestivalSquare
    || (buildingType === BuildingType.FortGround && walker.terrainUsage !== USAGE_ANY)
    || (buildingType === BuildingType.Pyramid && walker.terrainUsage === USAGE_ROADS_OR_SITE)) return;
  /* A ferry landing is entered by the ferry walkers of ferry.js (ferryLandingArrival); here it forces a reroute. */
  walker.direction = WalkerDirection.reroute;
}

/**
 * Moves a walker to the nearest free land tile with progress 15 (native TerrainCheckLive Relocate).
 * @param {Object} state city state with grids
 * @param {Object} walker walker record
 * @returns {void}
 */
function relocateWalker(state, walker) {
  const tile = nearestFreeLand(state, walker.x, walker.y);
  walker.x = tile.x;
  walker.y = tile.y;
  walker.gridOffset = mapTileGridIndex(tile.x, tile.y, state.gridStart ?? 0);
  walker.progressOnTile = PROGRESS_PER_TILE;
}

/**
 * One movement tick of a walker on its route slot (native WalkerRouteTicksLive, one tick): the progress on the tile grows;
 * at the tile end a walker without a slot is given one, the next facing is read from the slot and checked, and a facing
 * counts one route step; halfway the walker steps onto the next tile.
 * @param {Object} state city state with grids
 * @param {Object} walker walker record (destinationX and destinationY name the destination tile)
 * @returns {number} the direction after the tick
 */
export function slotMoveTick(state, walker) {
  if (walker.direction >= DIRECTION_COUNT) walker.progressOnTile = PROGRESS_PER_TILE;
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
  if (walker.progressOnTile === PROGRESS_MOVE_TILE) {
    moveToNextTile(walker, state.grids);
    walker.animationFrame = (walker.animationFrame + 1) & 255;
  }
  advanceMovementPixels(walker, walker.direction);
  return walker.direction;
}
