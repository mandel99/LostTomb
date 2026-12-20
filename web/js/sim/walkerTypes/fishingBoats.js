/**
 * Fishing boats: a boat waits at its wharf, sails to a fishing point, fishes, sails back to unload the catch and sinks
 * when it is lost or its wharf is gone. Also the wharf wait of a boat that lies at a building (FishingWaitAtBuilding).
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/FishingBoatLive.c (WalkerFishingBoatActionLive, Sink, HeadToWharf, RouteEnd, Sail,
 * Unload, Image), game/walker/FishingLive.c (FishingWaitAtBuilding; FishingSelectDestination belongs to the docker
 * walkers and is not ported here), game/walker/WalkerMotionIds.h (FishingBoatAction values).
 *
 * Water is not modelled in the city state yet. The hooks are: state.walkerHooks.findWharf(state, walker) (a wharf
 * building id with a free berth, 0 for none), findFishingPoint(state, walker) (a sea tile to sail to, 0 for none),
 * waterTileNextTo(state, building) (a sea tile {x, y} beside a building, or null), spaceBlocked(state, walker)
 * (whether the water ahead is blocked), and sweepCountdown (state.sweepCountdown, 0 when absent). The route steps
 * use the land route search, one step per tick, and the catch of a wharf is wharfCatches. Without the water hooks
 * a boat waits at its wharf.
 */
import { BuildingState } from "../cityState.js";
import { WalkerDirection } from "../walkers.js";
import { buildingOf } from "../storage.js";
import { setImage, routeStep, imageFacing, advanceAnimation } from "./common.js";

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
  const tile = state.walkerHooks?.waterTileNextTo ? state.walkerHooks.waterTileNextTo(state, wharf) : null;
  if (!tile) return;
  walker.destinationX = tile.x;
  walker.destinationY = tile.y;
  walker.sourceX = tile.x;
  walker.sourceY = tile.y;
  walker.destinationGridOffset = 0;
}

/**
 * Ends a sea route: a finished route leaves the wharf slot, a lost route sinks the boat (native RouteEnd).
 * @param {Object} walker boat walker record
 * @returns {void}
 */
function routeEnd(walker) {
  if (walker.direction === ROUTE_FINISHED) walker.destinationGridOffset = 0;
  else if (walker.direction === ROUTE_LOST) sink(walker);
}

/**
 * Sails a boat one step on its route (native Sail): at the fishing point it fishes or returns to sail on.
 * @param {Object} state city state
 * @param {Object} walker boat walker record
 * @returns {void}
 */
function sail(state, walker) {
  routeStep(state, walker);
  walker.heightAdjustedTicks = 0;
  if (walker.direction === ROUTE_REACHED) {
    const blocked = state.walkerHooks?.spaceBlocked ? state.walkerHooks.spaceBlocked(state, walker) : false;
    if (!blocked) {
      walker.destinationGridOffset = 0;
      const point = state.walkerHooks?.findFishingPoint ? state.walkerHooks.findFishingPoint(state, walker) : null;
      if (point) {
        walker.destinationX = point.x;
        walker.destinationY = point.y;
      }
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
  const percent = laborers > 0 ? Math.min(100, Math.floor(((wharf.numWorkers ?? 0) * 100) / laborers)) : 0;
  const limit = (102 - percent) * 5;
  const catches = wharf.wharfCatches ?? 0;
  const effective = catches > 0 ? 0 : percent;
  if ((state.sweepCountdown ?? 0) !== 0 || effective <= 0) return;
  walker.waitTicks += 1;
  if (walker.waitTicks < limit) return;
  walker.waitTicks = 0;
  const point = state.walkerHooks?.findFishingPoint ? state.walkerHooks.findFishingPoint(state, walker) : null;
  if (!point) return;
  walker.actionState = FishingBoatAction.sailing;
  walker.destinationX = point.x;
  walker.destinationY = point.y;
  walker.destinationGridOffset = 0;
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
    const found = state.walkerHooks?.findWharf ? state.walkerHooks.findWharf(state, walker) : 0;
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
      walker.destinationGridOffset = 0;
      break;
    case FishingBoatAction.toWharf:
      routeStep(state, walker);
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
      routeStep(state, walker);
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
  if (walker.actionState === DYING) state.walkerHooks?.corpseTick?.(state, walker);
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
