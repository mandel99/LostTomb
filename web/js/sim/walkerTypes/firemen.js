/**
 * Firemen: a fireman waits in its firehouse, crosses the country to the road access, roams the roads and walks back.
 * Every 20 ticks of roaming or returning it looks for the closest burning ruin; it then walks to the ruin's road
 * access and douses it, resetting the ruin timer, for 36 frames.
 *
 * Original owners: game/walker/FiremanLive.c (WalkerFiremanActionLive, LeaveFor, ReturnHome, Douse),
 * game/walker/WalkerMoreActions.c (WalkerDispatchToFire), game/building/TypeQueries.c
 * (BuildingMaintenanceGetClosestBurningRuin), game/walker/WalkerActionIds.h (FiremanAction values). The douse sound
 * hook of the binding (SpearSound) returns at once, so no sound is played.
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { WalkerDirection, roamTick, removeHeldRoute, generalDirection } from "../walkers.js";
import { moveWalker, findRoadWithin, setImage } from "./common.js";
import { meleeTick, corpseWaitTick } from "../military/combat.js";
import { setCrossCountry } from "../military/projectiles.js";
import { advanceCrossCountry } from "../pyramidLevelling.js";
import { patrolSetTarget } from "../walkerSpawn.js";
import { detachRouteSlot } from "../walkerRouteSlots.js";
import { TerrainUsage } from "../routeSearch.js";
import { BuildingType } from "../buildMenu.js";
import { MIGRANT_CORPSE_OFFSETS } from "../walkerImages.js";

/** Walker type id of the fireman (WalkerTypeIds.h). */
export const FIREMAN_TYPE = 10;

/** Action states of a fireman (WalkerActionIds.h). */
export const FiremanAction = Object.freeze({ atHome: 8, leaving: 9, roaming: 10, returning: 11, goingToFire: 12, dousing: 13 });

/** Native action states of a fighting and a dying walker. */
const FIGHTING = 5;
const DYING = 4;
/** Action states the dispatch also skips besides the fireman's own (WalkerDispatchToFire cases 14 and 15). */
const UNDISPATCHED_EXTRA = Object.freeze([14, 15]);
/** Roam length of a fireman (MaxRoam). */
const MAX_ROAM = 640;
/** Walk, corpse and douse image groups (WalkGroup, CorpseGroup, DouseGroup). */
const WALK_GROUP = 45;
const CORPSE_GROUP = 46;
const DOUSE_GROUP = 47;
/** Frames of the douse animation (DouseFrames). */
const DOUSE_FRAMES = 36;
/** Ruin timer a douse sets (ruinTimer 32). */
const DOUSED_RUIN_TIMER = 32;
/** Ticks between two fire searches and the walker count limit of a dispatch. */
const DISPATCH_TICKS = 20;
const DISPATCH_LIMIT = 25;
/** Distance a dispatched fireman takes an already assigned ruin within, and the empty search distance. */
const ASSIGNED_RANGE = 3;
const NO_DISTANCE = 10000;
/** Wait of a fireman that reaches the ruin. */
const DOUSE_WAIT = 50;
/** Animation frames, facings and tile pixels of the cross-country position. */
const ANIMATION_FRAMES = 12;
const DIRECTIONS = 8;
const CROSS_COUNTRY_TILE = 15;
/** Road search distance around the home. */
const HOME_ROAD_DISTANCE = 2;

/**
 * Finds the burning ruin a fireman at (x, y) should douse (native BuildingMaintenanceGetClosestBurningRuin): the
 * closest unassigned ruin, else an assigned ruin closer than 3 tiles. Plague ruins and ruins without an entry distance
 * are skipped. The best unassigned distance is kept in state.burning.bestDistance (the dispatch count of the caller).
 * @param {Object} state city state with buildings and burning
 * @param {number} x fireman column
 * @param {number} y fireman row
 * @returns {number} the ruin id, or 0
 */
export function closestBurningRuin(state, x, y) {
  const burning = state.burning ?? (state.burning = { list: [], count: 0, total: 0, scratch: 0 });
  burning.bestDistance = NO_DISTANCE;
  burning.scratch = 0;
  if (burning.count <= 0) return 0;
  burning.scratch = burning.count;
  let unassigned = 0;
  let assigned = 0;
  let assignedDistance = NO_DISTANCE;
  for (let index = 0; index < burning.count; index += 1) {
    const id = burning.list[index];
    const ruin = state.buildings[id];
    if (!ruin || ruin.state !== BuildingState.InUse || ruin.buildingType !== BuildingType.BurningRuin
      || (ruin.ruinHasPlague ?? 0) !== 0 || (ruin.distanceFromEntry ?? 0) === 0) continue;
    const distance = Math.max(Math.abs(x - ruin.x), Math.abs(y - ruin.y));
    if ((ruin.walkerId4 ?? 0) !== 0) {
      if (distance < assignedDistance) {
        assignedDistance = distance;
        assigned = id;
      }
    } else if (distance < burning.bestDistance) {
      burning.bestDistance = distance;
      unassigned = id;
    }
  }
  if (unassigned === 0 && assignedDistance < ASSIGNED_RANGE) return assigned;
  return unassigned;
}

/**
 * Sends a roaming or returning fireman to the closest burning ruin every 20 ticks (native WalkerDispatchToFire).
 * @param {Object} state city state with buildings, walkers and burning
 * @param {Object} walker fireman walker record
 * @returns {boolean} true when the fireman was dispatched
 */
export function dispatchToFire(state, walker) {
  if ((state.burning?.total ?? 0) <= 0) return false;
  const action = walker.actionState;
  if (action === DYING || action === FIGHTING || action === FiremanAction.atHome || action === FiremanAction.leaving
    || action === FiremanAction.goingToFire || action === FiremanAction.dousing || UNDISPATCHED_EXTRA.includes(action)) {
    return false;
  }
  walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & 255;
  if (walker.attackTimer < DISPATCH_TICKS) return false;
  const target = closestBurningRuin(state, walker.x, walker.y);
  if (target <= 0 || state.burning.bestDistance > DISPATCH_LIMIT) return false;
  const ruin = state.buildings[target];
  walker.attackTimer = 0;
  walker.actionState = FiremanAction.goingToFire;
  walker.destinationX = ruin.roadAccessX;
  walker.destinationY = ruin.roadAccessY;
  walker.entertainmentBuildingId = target;
  detachRouteSlot(state, walker);
  ruin.walkerId4 = walker.id;
  return true;
}

/**
 * Starts the cross-country trip to (x, y) (native LeaveFor).
 * @param {Object} walker fireman walker record
 * @param {number} x destination column
 * @param {number} y destination row
 * @returns {void}
 */
function leaveFor(walker, x, y) {
  walker.actionState = FiremanAction.leaving;
  walker.destinationX = x;
  walker.destinationY = y;
  setCrossCountry(walker, walker.crossCountryX ?? walker.x * CROSS_COUNTRY_TILE,
    walker.crossCountryY ?? walker.y * CROSS_COUNTRY_TILE, x * CROSS_COUNTRY_TILE, y * CROSS_COUNTRY_TILE, false);
  walker.roamLength = 0;
}

/**
 * Turns the fireman back to the road tile next to its home, or removes it when none exists (native ReturnHome).
 * @param {Object} state city state
 * @param {Object} walker fireman walker record
 * @param {Object|undefined} home firehouse record
 * @returns {boolean} true when the fireman walks home
 */
function returnHome(state, walker, home) {
  const road = home ? findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_DISTANCE) : null;
  if (!road) {
    walker.state = WalkerState.Dead;
    return false;
  }
  walker.actionState = FiremanAction.returning;
  walker.destinationX = road.x;
  walker.destinationY = road.y;
  removeHeldRoute(walker);
  return true;
}

/**
 * One douse tick (native Douse): a ruin within one tile has its timer reset; the fireman faces the ruin, and after
 * its wait and the 36 douse frames it looks for the next fire or walks home.
 * @param {Object} state city state
 * @param {Object} walker fireman walker record
 * @returns {void}
 */
function douse(state, walker) {
  const fire = state.buildings[walker.entertainmentBuildingId];
  const distance = fire ? Math.max(Math.abs(walker.x - fire.x), Math.abs(walker.y - fire.y)) : NO_DISTANCE;
  if (!fire || fire.state !== BuildingState.InUse || fire.buildingType !== BuildingType.BurningRuin || distance >= 2) {
    walker.waitTicks = 1;
  } else {
    fire.ruinTimer = DOUSED_RUIN_TIMER;
  }
  const direction = fire ? generalDirection(walker.x, walker.y, fire.x, fire.y) & 255 : 0;
  walker.attackDirection = direction >= DIRECTIONS ? 0 : direction;
  walker.waitTicks -= 1;
  if (walker.waitTicks > 0 || ((walker.carriedAmount << 16) >> 16) < DOUSE_FRAMES) return;
  walker.attackTimer = DISPATCH_TICKS;
  if (dispatchToFire(state, walker)) return;
  returnHome(state, walker, state.buildings[walker.buildingId]);
}

/**
 * One tick of a fireman (native WalkerFiremanActionLive).
 * @param {Object} state city state with buildings, grids, burning, orientation and figureSpeeds
 * @param {Object} walker fireman walker record
 * @returns {void}
 */
export function updateFireman(state, walker) {
  const home = state.buildings[walker.buildingId];
  walker.terrainUsage = TerrainUsage.roads;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = MAX_ROAM;
  if (!home || home.state !== BuildingState.InUse || home.walkerId !== walker.id) walker.state = WalkerState.Dead;
  walker.animationFrame += 1;
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
  dispatchToFire(state, walker);
  switch (walker.actionState) {
    case FIGHTING:
      meleeTick(state, walker);
      break;
    case DYING:
      corpseWaitTick(state, walker);
      break;
    case FiremanAction.atHome:
      walker.isGhost = 1;
      walker.animationFrame = 0;
      walker.waitTicks -= 1;
      if (walker.waitTicks > 0) break;
      if (!home || !findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_DISTANCE)) {
        walker.state = WalkerState.Dead;
        break;
      }
      leaveFor(walker, home.roadAccessX, home.roadAccessY);
      break;
    case FiremanAction.leaving:
      walker.useCrossCountry = 1;
      walker.isGhost = 1;
      if (advanceCrossCountry(state, walker) !== 1) break;
      if (state.grids?.buildingIds?.[walker.gridOffset] === walker.buildingId) {
        walker.state = WalkerState.Dead;
        break;
      }
      walker.actionState = FiremanAction.roaming;
      patrolSetTarget(state, walker);
      walker.roamLength = 0;
      break;
    case FiremanAction.roaming:
      walker.isGhost = 0;
      walker.roamLength += 1;
      if (walker.roamLength >= walker.maxRoamLength) returnHome(state, walker, home);
      if (state.grids?.terrain) roamTick(walker, state.grids, false);
      break;
    case FiremanAction.returning:
      moveWalker(state, walker, 1, true);
      if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        walker.state = WalkerState.Dead;
      } else if (walker.direction === WalkerDirection.arrived && home) {
        leaveFor(walker, home.x, home.y);
      }
      break;
    case FiremanAction.goingToFire:
      walker.terrainUsage = TerrainUsage.any;
      moveWalker(state, walker, 1, true);
      if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        walker.state = WalkerState.Dead;
      } else if (walker.direction === WalkerDirection.arrived) {
        walker.actionState = FiremanAction.dousing;
        removeHeldRoute(walker);
        walker.roamLength = 0;
        walker.waitTicks = DOUSE_WAIT;
        walker.carriedAmount = 0;
      }
      break;
    case FiremanAction.dousing:
      douse(state, walker);
      break;
    default:
      walker.actionState = FiremanAction.atHome;
      break;
  }
  setFiremanImage(state, walker);
}

/**
 * Sets the douse, fight, corpse or walk image of a fireman (the image tail of WalkerFiremanActionLive).
 * @param {Object} state city state with orientation
 * @param {Object} walker fireman walker record
 * @returns {void}
 */
function setFiremanImage(state, walker) {
  const signed = (value) => (value << 24) >> 24;
  let direction;
  if (walker.actionState === FiremanAction.dousing || walker.actionState === FIGHTING) direction = signed(walker.attackDirection ?? 0);
  else direction = signed(walker.direction) < DIRECTIONS ? signed(walker.direction) : signed(walker.previousDirection ?? 0);
  direction -= state.orientation ?? 0;
  if (direction < 0) direction += DIRECTIONS;
  if (walker.actionState === FiremanAction.dousing) {
    const frame = (((walker.carriedAmount ?? 0) + 1) << 16) >> 16;
    walker.carriedAmount = frame & 65535;
    setImage(walker, DOUSE_GROUP, (frame >= DOUSE_FRAMES ? 0 : frame * DIRECTIONS) + direction);
  } else if (walker.actionState === FIGHTING) {
    setImage(walker, WALK_GROUP, direction);
  } else if (walker.actionState === DYING) {
    setImage(walker, CORPSE_GROUP, MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2)]);
  } else {
    setImage(walker, WALK_GROUP, walker.animationFrame * DIRECTIONS + direction);
  }
}

/**
 * Update function per fireman type id; the walker tick uses it instead of the generic roam step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({ [FIREMAN_TYPE]: updateFireman });
