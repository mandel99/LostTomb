/**
 * Fishing boats: a boat waits at its wharf, sails to a fishing point, fishes, sails back to unload the catch and sinks
 * when it is lost or its wharf is gone. Also the wharf wait of a boat that lies at a building (FishingWaitAtBuilding).
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/FishingBoatLive.c (WalkerFishingBoatActionLive, Sink, HeadToWharf, RouteEnd, Sail,
 * Unload, Image), game/walker/FishingLive.c (FishingWaitAtBuilding; FishingSelectDestination is dockPushers.js, the docker
 * walkers), game/walker/WalkerMotionIds.h (FishingBoatAction values).
 *
 * The native hooks of the boat (WindowsSimulation fishingBoat binding) are ported here: findWharf is
 * WaterFindAvailableBuilding, findFishingPoint is WaterFindNearestWaypoint over the scenario fishing points
 * (state.fishingPoints), spaceBlocked is WaterSpaceBlocked (game/map/WaterTargets.c), waterTileNextTo is the ferry
 * water tile of ferryLanding.js, move is GathererMove (the walker speed schedule; a boat routes on water through the
 * boat route of shipRouting.js), detachSlot drops the held route and corpseTick is WalkerWaitTick. The native
 * PublishPoint side effect of WaterFindAvailableBuilding writes only the shared result cells and is not kept.
 */
import { BuildingState } from "../cityState.js";
import { WalkerDirection } from "../walkers.js";
import { buildingOf } from "../storage.js";
import { setImage, imageFacing, advanceAnimation, moveWalker } from "./common.js";
import { removeHeldRoute } from "../walkers.js";
import { BuildingType } from "../buildMenu.js";
import { waterTileNextTo } from "../ferryLanding.js";
import { scaleValueToPercent } from "../percentage.js";
import { corpseWaitTick } from "../military/combat.js";

/** Walker type id of the fishing boat (game/walker/WalkerTypeIds.h FishingBoat). */
export const FISHING_BOAT_TYPE = 25;

/** Fishing boat action states (game/walker/WalkerMotionIds.h FishingBoatAction). */
export const FishingBoatAction = Object.freeze({
  waiting: 8,
  sailing: 9,
  fishing: 10,
  toWharf: 11,
  unloading: 12,
  returning: 13,
});

/** Route results (WalkerDirection values reached, finished and lost, as the boat's routes use them). */
const ROUTE_REACHED = WalkerDirection.arrived;
const ROUTE_FINISHED = WalkerDirection.reroute;
const ROUTE_LOST = WalkerDirection.lost;

/** Motion state of a dying walker (WalkerMotionIds.h dying). */
const DYING = 4;

/** Image groups of the boat (FishingBoatLive.c SailGroup, FishGroup, SinkGroup, IdleGroup, WreckGroup). */
export const BOAT_IMAGES = Object.freeze({ sail: 173, fish: 174, sink: 175, idle: 176, wreck: 588 });

/** Ticks a boat waits at its wharf before it sails (native waitTicks limit of the waiting state). */
const WAIT_TICKS = 50;
/** Ticks a boat fishes at its point (native limit of the fishing state). */
const FISHING_TICKS = 200;
/** Frames of the boat's animation (native wrap of animationFrame). */
const BOAT_FRAMES = 12;
/** Ticks per sink frame and the frame at which the boat turns into its wreck (Image). */
const SINK_STEP = 3;
const SINK_FRAMES = 33;
/** Wreck frames before the last one (Image). */
const WRECK_FRAMES = 23;

/** Highest building id the wharf search reads (native loop bound 4000, exclusive). */
const BUILDING_SEARCH_END = 4000;
/** Distance above every fishing point distance (native start value of WaterFindNearestWaypoint). */
const NO_POINT_DISTANCE = 10000;
/** Largest ring radius of the water search (WaterSearch). */
const SEARCH_RADIUS = 5;
/** Grid row stride and terrain water bit (native 228 and the low terrain bit 4). */
const GRID_STRIDE = 228;
const TERRAIN_WATER = 4;

/**
 * Finds a wharf for a boat: the first wharf in use (fishing, transport or warship wharf) whose boat is none or this
 * boat (native WaterFindAvailableBuilding).
 * @param {Object} state city state with buildings
 * @param {Object} walker boat walker record
 * @returns {number} the building id, or 0 when none is free
 */
function findWharf(state, walker) {
  const buildings = state.buildings;
  const end = Math.min(BUILDING_SEARCH_END, buildings.length);
  for (let id = 1; id < end; id += 1) {
    const b = buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    const type = b.buildingType;
    if (type !== BuildingType.FishingWharf && type !== BuildingType.TransportWharf && type !== BuildingType.WarshipWharf) continue;
    const owner = b.boatWalkerId ?? 0;
    if (owner !== 0 && owner !== walker.id) continue;
    return id;
  }
  return 0;
}

/**
 * Finds the fishing point nearest to a boat (native WaterFindNearestWaypoint): the used slots (x > 0) of the scenario
 * fishing points, by the larger of the column and row distances; the first slot wins a tie. The result keeps the low
 * byte of each coordinate, as the native byte loads do.
 * @param {Object} state city state with fishingPoints (eight {x, y} slots)
 * @param {Object} walker boat walker record
 * @returns {{x: number, y: number}|null} the point, or null when no slot is used
 */
function findFishingPoint(state, walker) {
  const points = state.fishingPoints ?? [];
  let best = NO_POINT_DISTANCE;
  let chosen = -1;
  for (let i = 0; i < points.length; i += 1) {
    const point = points[i];
    if (point.x <= 0) continue;
    const distance = Math.max(Math.abs(walker.x - point.x), Math.abs(walker.y - point.y));
    if (distance < best) {
      best = distance;
      chosen = i;
    }
  }
  if (chosen < 0) return null;
  return { x: points[chosen].x & 255, y: points[chosen].y & 255 };
}

/**
 * Reads the low terrain byte of a grid tile (native TerrainLow).
 * @param {Object} grids city grids with the terrain flags
 * @param {number} tile grid index
 * @returns {number} the low byte, 0 off the grid
 */
function terrainLow(grids, tile) {
  return (grids.terrain[tile] ?? 0) & 255;
}

/**
 * Tells whether a fishing boat fishes where it stands (native WaterSpaceBlocked, the non-cross WaterSearch): it does
 * when it heads the walker chain of its tile; otherwise the rings of radius 1 to 5 around it are read row by row, and
 * the first water tile without a walker gives a new destination in result and the answer 0. A boat with no such tile
 * fishes.
 * @param {Object} state city state with grids (terrain, walkerIds), mapWidth, mapHeight and mapOrigin
 * @param {Object} walker boat walker record
 * @param {{x: number, y: number}} result the free water tile found (map coordinates), written on 0
 * @returns {number} 1 when the boat fishes, 0 when a free water tile was found
 */
function spaceBlocked(state, walker, result) {
  const grids = state.grids;
  const heads = grids.walkerIds;
  if (heads[walker.gridOffset] === walker.id) return 1;
  const origin = state.mapOrigin ?? 0;
  const width = state.mapWidth ?? GRID_STRIDE;
  const height = state.mapHeight ?? GRID_STRIDE;
  for (let radius = 1; radius <= SEARCH_RADIUS; radius += 1) {
    const left = Math.max(0, walker.x - radius);
    const top = Math.max(0, walker.y - radius);
    const right = Math.min(width - 1, walker.x + radius);
    const bottom = Math.min(height - 1, walker.y + radius);
    for (let row = top; row <= bottom; row += 1) {
      for (let column = left; column <= right; column += 1) {
        const tile = origin + row * GRID_STRIDE + column;
        if ((terrainLow(grids, tile) & TERRAIN_WATER) !== 0 && (heads[tile] ?? 0) === 0) {
          result.x = column;
          result.y = row;
          return 0;
        }
      }
    }
  }
  return 1;
}

/**
 * Moves a boat one tick at its type speed (native GathererMove: WalkerSpeedScheduleLive into the route step, which
 * routes a boat on water).
 * @param {Object} state city state
 * @param {Object} walker boat walker record
 * @returns {void}
 */
function move(state, walker) {
  moveWalker(state, walker, 1, true);
}

/**
 * Marks a boat as sinking (native Sink): the wait counter starts at -1 unless it already sinks.
 * @param {Object} walker boat walker record
 * @returns {void}
 */
function sink(walker) {
  if (walker.actionState !== DYING) walker.waitTicks = -1;
  walker.actionState = DYING;
}

/**
 * Sets the boat's destination to a sea tile beside its wharf (native HeadToWharf).
 * @param {Object} state city state with the optional waterTileNextTo hook
 * @param {Object} walker boat walker record
 * @param {Object} wharf wharf building record
 * @returns {void}
 */
function headToWharf(state, walker, wharf) {
  const tile = waterTileNextTo(state.grids, wharf.x, wharf.y, wharf.size);
  if (tile) {
    walker.destinationX = tile.x;
    walker.destinationY = tile.y;
    walker.sourceX = tile.x;
    walker.sourceY = tile.y;
  }
  removeHeldRoute(walker);
}

/**
 * Ends a sea route: a finished route leaves the wharf slot, a lost route sinks the boat (native RouteEnd).
 * @param {Object} walker boat walker record
 * @returns {void}
 */
function routeEnd(walker) {
  if (walker.direction === ROUTE_FINISHED) removeHeldRoute(walker);
  else if (walker.direction === ROUTE_LOST) sink(walker);
}

/**
 * Sails a boat one step on its route (native Sail): at the fishing point it fishes or returns to sail on.
 * @param {Object} state city state
 * @param {Object} walker boat walker record
 * @returns {void}
 */
function sail(state, walker) {
  move(state, walker);
  walker.heightAdjustedTicks = 0;
  if (walker.direction === ROUTE_REACHED) {
    const free = { x: walker.destinationX, y: walker.destinationY };
    if (spaceBlocked(state, walker, free) === 0) {
      removeHeldRoute(walker);
      walker.destinationX = free.x;
      walker.destinationY = free.y;
      walker.direction = walker.previousDirection;
    } else {
      walker.actionState = FishingBoatAction.fishing;
      walker.waitTicks = 0;
    }
  } else if (walker.direction === ROUTE_FINISHED || walker.direction === ROUTE_LOST) {
    if (walker.hitPoints > 0) walker.hitPoints -= 1;
    walker.actionState = FishingBoatAction.unloading;
    walker.destinationX = walker.sourceX;
    walker.destinationY = walker.sourceY;
  }
}

/**
 * Unloads the catch of a boat at its wharf: it waits for the labor-driven limit, then sails to a new fishing point
 * (native Unload).
 * @param {Object} state city state with buildingModels, sweepCountdown and optional hooks
 * @param {Object} walker boat walker record
 * @param {Object} wharf wharf building record
 * @returns {void}
 */
function unload(state, walker, wharf) {
  const laborers = state.buildingModels?.[wharf.buildingType]?.laborers ?? 0;
  const percent = scaleValueToPercent(wharf.numWorkers ?? 0, laborers);
  const limit = (102 - percent) * 5;
  const catches = wharf.wharfCatches ?? 0;
  const effective = catches > 0 ? 0 : percent;
  if ((state.sweepCountdown ?? 0) !== 0 || effective <= 0) return;
  walker.waitTicks += 1;
  if (walker.waitTicks < limit) return;
  walker.waitTicks = 0;
  const point = findFishingPoint(state, walker);
  if (!point) return;
  walker.actionState = FishingBoatAction.sailing;
  walker.destinationX = point.x;
  walker.destinationY = point.y;
  removeHeldRoute(walker);
}

/**
 * Sets the image of a boat: its wreck or sinking frames, the sail, the fishing or the idle frames (native Image).
 * @param {Object} state city state with orientation
 * @param {Object} walker boat walker record
 * @returns {void}
 */
function setBoatImage(state, walker) {
  let dir = imageFacing(walker, state);
  if (walker.actionState === FishingBoatAction.fishing) dir -= 2;
  if (dir < 0) dir += 8;
  switch (walker.actionState) {
    case DYING:
      if (walker.waitTicks < SINK_FRAMES) {
        setImage(walker, BOAT_IMAGES.sink, Math.floor(walker.waitTicks / SINK_STEP) + Math.trunc(dir / 8));
      } else {
        setImage(walker, BOAT_IMAGES.wreck, Math.min(walker.waitTicks - SINK_FRAMES, WRECK_FRAMES - 1));
      }
      break;
    case FishingBoatAction.sailing:
    case FishingBoatAction.toWharf:
    case FishingBoatAction.returning:
      setImage(walker, BOAT_IMAGES.sail, Math.floor(walker.animationFrame / SINK_STEP) * 8 + dir);
      break;
    case FishingBoatAction.fishing:
      setImage(walker, BOAT_IMAGES.fish, (walker.waitTicks % 9) * 8 + dir);
      break;
    default:
      setImage(walker, BOAT_IMAGES.idle, dir);
  }
}

/**
 * Updates one fishing boat for one tick (native WalkerFishingBoatActionLive).
 * @param {Object} state city state with buildings, grids, orientation and optional walkerHooks
 * @param {Object} walker boat walker record (buildingId is its wharf)
 * @returns {void}
 */
export function updateFishingBoat(state, walker) {
  walker.waitTicks ??= 0;
  const wharf = buildingOf(state, walker.buildingId);
  if (!wharf || wharf.state !== BuildingState.InUse) sink(walker);
  if (walker.hitPoints <= 0) sink(walker);
  if (walker.actionState !== FishingBoatAction.waiting && walker.actionState !== DYING && wharf && wharf.boatWalkerId !== walker.id) {
    const found = findWharf(state, walker);
    if (found) {
      state.buildings[found].boatWalkerId = walker.id;
      walker.buildingId = found;
      walker.actionState = FishingBoatAction.toWharf;
      headToWharf(state, walker, state.buildings[found]);
    } else {
      sink(walker);
    }
  }
  walker.isGhost = 0;
  walker.isBoat = 1;
  advanceAnimation(walker, BOAT_FRAMES);
  walker.cartImageId = 0;
  const current = buildingOf(state, walker.buildingId) ?? wharf;
  switch (walker.actionState) {
    case FishingBoatAction.waiting:
      walker.waitTicks += 1;
      if (walker.waitTicks < WAIT_TICKS) break;
      walker.waitTicks = 0;
      if (walker.buildingId === 0) break;
      walker.actionState = FishingBoatAction.toWharf;
      current.boatWalkerId = walker.id;
      headToWharf(state, walker, current);
      break;
    case FishingBoatAction.sailing:
      sail(state, walker);
      break;
    case FishingBoatAction.fishing:
      walker.waitTicks += 1;
      if (walker.waitTicks < FISHING_TICKS) break;
      walker.waitTicks = 0;
      walker.actionState = FishingBoatAction.returning;
      walker.destinationX = walker.sourceX;
      walker.destinationY = walker.sourceY;
      removeHeldRoute(walker);
      break;
    case FishingBoatAction.toWharf:
      move(state, walker);
      walker.heightAdjustedTicks = 0;
      if (walker.direction === ROUTE_REACHED) {
        walker.actionState = FishingBoatAction.unloading;
        walker.waitTicks = 0;
      } else routeEnd(walker);
      break;
    case FishingBoatAction.unloading:
      if (current) unload(state, walker, current);
      break;
    case FishingBoatAction.returning:
      move(state, walker);
      walker.heightAdjustedTicks = 0;
      if (walker.direction === ROUTE_REACHED) {
        walker.actionState = FishingBoatAction.unloading;
        walker.waitTicks = 0;
        if (current) {
          current.walkerSpawnDelay = 1;
          current.wharfCatches = (current.wharfCatches ?? 0) + 1;
        }
      } else routeEnd(walker);
      break;
    case DYING:
      break;
    default:
      walker.actionState = FishingBoatAction.waiting;
      break;
  }
  if (walker.actionState === DYING) corpseWaitTick(state, walker);
  setBoatImage(state, walker);
}

/**
 * Waits for a boat at a building for the wharf wait and then sets it sailing toward the building's water tile
 * (native FishingWaitAtBuilding, the transport ship wait of the same building).
 * @param {Object} state city state with optional waterTileNextTo hook
 * @param {Object} walker boat walker record
 * @param {number} buildingId building id the boat waits at (0 for none)
 * @returns {void}
 */
export function fishingWaitAtBuilding(state, walker, buildingId) {
  walker.waitTicks = (walker.waitTicks ?? 0) + 1;
  if (walker.waitTicks < WAIT_TICKS) return;
  walker.waitTicks = 0;
  walker.animationFrame = 0;
  if (!buildingId) return;
  const building = buildingOf(state, buildingId);
  if (!building) return;
  building.boatWalkerId = walker.id;
  walker.actionState = FishingBoatAction.toWharf;
  headToWharf(state, walker, building);
}

/**
 * Update function per fishing boat type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [FISHING_BOAT_TYPE]: updateFishingBoat,
});
