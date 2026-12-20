/**
 * Indigenous natives: the native guard (walker type 41) that leaves its hut's meeting place, guards the post, and goes to
 * alert when the natives are restless; the hut and meeting links; the guard spawn from huts; and the missionary visit
 * that calms a native building.
 * Original owners: game/walker/TowerSentryLive.c (WalkerTowerSentryActionLive), game/population/NativeSettlements.c
 * (NativeSettlementsBuild, nearest meeting place), game/building/WalkerGenerationLive.c (WaterService, native spawn),
 * game/walker/UpdateCycleLive.c (per-cycle reset of attackingNatives and the law breach countdown),
 * game/population/ServiceProvision.c (MissionaryVisit), game/walker/WalkerActionIds.h (IndigenousNativeAction).
 *
 * Simplified:
 * - A walker moves one route step per tick (routeTick), not at the native per-type speed; melee and the dying wait are
 *   not ported, so a fighting or dying guard keeps its state.
 * - The post search takes the nearest road tile within FREE_TILE_RADIUS of the meeting place, not the native free-tile
 *   search. The alert destination is state.cityGuards {x, y} when the city supplies it, else the guard stays at rest.
 * - Leaving the hut frees its walker slot and the guard is then no longer checked against the hut.
 * - The native water neighbour gate of the spawn is not modelled; spawns follow the hut link and the spawn delay.
 * - A missionary visit clears the shared byte that holds both native anger and house sentiment (a union in the record).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { WalkerDirection, routeTick, registerWalkerUpdate } from "./walkers.js";
import { gridOffsetOf } from "./migration.js";
import { hasValidSlot, spawnAtRoad } from "./walkerSpawn.js";
import { findRoadWithin, setDead, advanceAnimation } from "./walkerTypes/common.js";
import { NATIVE_SENTRY_IMAGE_GROUP } from "./walkerImages.js";

/** Walker type id of the indigenous native guard (game/walker/WalkerTypeIds.h IndigenousNative). */
export const INDIGENOUS_NATIVE_TYPE = 41;

/** Indigenous native action states (game/walker/WalkerActionIds.h IndigenousNativeAction). */
export const IndigenousNativeAction = Object.freeze({ goingToPost: 8, returning: 9, atRest: 10, goingToAlert: 11 });

/** Walker action states shared with other walker types (WalkerActionIds.h): fighting and dying. */
const WALKER_ACTION = Object.freeze({ dying: 4, fighting: 5 });
/** Terrain usage that lets a walker attack (game/walker/TerrainUsageIds.h TerrainUsageAttack). */
const TERRAIN_USAGE_ATTACK = 2;
/** Terrain usage that lets a walker go anywhere (TerrainUsageAny). */
const TERRAIN_USAGE_ANY = 0;
/** Terrain flags that block a guard: both bits of the native BlockedTerrain mask must be set. */
const BLOCKED_TERRAIN = 65540;
/** Route length limit of a guard (native maxRoamLength). */
const ROAM_LENGTH = 800;
/** Animation frames of a guard (the frame wraps at this count). */
const ANIMATION_FRAMES = 12;
/** Facing count of a walker (native Directions). */
const DIRECTIONS = 8;
/** Ticks the city law is breached when a guard goes to alert (native SecurityBreachTicks). */
const SECURITY_BREACH_TICKS = 10;
/** Direction value that marks a fighting walker (native DirectionFighting). */
const DIRECTION_FIGHTING = 11;
/** Image offsets of the fighting, dying and alert frames inside the sentry image group (native FightImages, DeathImages, AlertImages). */
const FIGHT_IMAGES = 192;
const DEATH_IMAGES = 240;
const ALERT_IMAGES = 96;
/** Search radius of the post tile around a meeting place (approximates the native free-tile search). */
const FREE_TILE_RADIUS = 4;
/** Spawn delay ticks of a hut before it sends out a guard (native walkerSpawnDelay > 4). */
const NATIVE_HUT_SPAWN_DELAY = 4;
/** Distance that no meeting place can be farther than when a hut links to it (native best = 1000). */
const NO_LINK_DISTANCE = 1000;
/** Meeting places the link search reads (native meetingIds size). */
const MAX_MEETINGS = 499;

/**
 * Whether a walker direction says it has arrived, rerouted or lost its way (native LostOrArrived).
 * @param {number} direction walker direction value
 * @returns {boolean} true when the route is over
 */
function lostOrArrived(direction) {
  return direction === WalkerDirection.arrived || direction === WalkerDirection.reroute || direction === WalkerDirection.lost;
}

/**
 * Sets the walker's route to a tile (the destination grid offset of the route tick).
 * @param {Object} state city state with gridStart
 * @param {Object} walker walker record
 * @param {number} x destination tile x
 * @param {number} y destination tile y
 * @returns {void}
 */
function routeTo(state, walker, x, y) {
  walker.destinationX = x;
  walker.destinationY = y;
  walker.destinationGridOffset = gridOffsetOf(x, y, state.gridStart ?? 0);
}

/**
 * Walks a guard one route step and returns its direction after the step.
 * @param {Object} state city state with grids
 * @param {Object} walker walker record
 * @returns {number} the walker direction after the step
 */
function walkOneStep(state, walker) {
  if (state.grids?.terrain && walker.destinationGridOffset) routeTick(walker, state.grids);
  return walker.direction;
}

/**
 * Leaves the hut: the hut's walker slot is freed and the guard is no longer checked against the hut (see the header).
 * @param {Object} hut hut building record
 * @param {Object} walker walker record
 * @returns {void}
 */
function detachFromHut(hut, walker) {
  if (hut.walkerId === walker.id) hut.walkerId = 0;
  walker.detached = true;
}

/**
 * Facing of a guard for its image, relative to the city orientation (native TowerSentry direction block).
 * @param {Object} state city state with the optional orientation
 * @param {Object} walker walker record
 * @returns {number} facing in 0..7
 */
function guardFacing(state, walker) {
  let direction;
  if (walker.actionState === WALKER_ACTION.fighting || walker.direction === DIRECTION_FIGHTING) {
    direction = walker.attackDirection;
  } else if (walker.direction >= DIRECTIONS) {
    direction = walker.previousDirection;
  } else {
    direction = walker.direction;
  }
  return (direction - (state.orientation ?? 0) + DIRECTIONS) % DIRECTIONS;
}

/**
 * Sets the image id of a guard for its facing and frame (native TowerSentry image block).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function setGuardImage(state, walker) {
  const direction = guardFacing(state, walker);
  let image;
  if (walker.actionState === WALKER_ACTION.dying) {
    image = DEATH_IMAGES + direction;
  } else if (walker.actionState === WALKER_ACTION.fighting) {
    image = direction + FIGHT_IMAGES;
  } else if (walker.direction === DIRECTION_FIGHTING) {
    image = direction + (walker.animationFrame >> 1) * DIRECTIONS + FIGHT_IMAGES;
  } else if (walker.actionState === IndigenousNativeAction.goingToAlert) {
    image = direction + walker.animationFrame * DIRECTIONS + ALERT_IMAGES;
  } else {
    image = direction + walker.animationFrame * DIRECTIONS;
  }
  walker.imageId = image + NATIVE_SENTRY_IMAGE_GROUP;
}

/**
 * Starts a guard toward alert: a restless city sends it to the city guards' tile (native alert branch of AtRest).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {boolean} true when the guard set out (the city supplies a target)
 */
function setAlertRoute(state, walker) {
  const target = state.cityGuards;
  if (!target) return false;
  walker.actionState = IndigenousNativeAction.goingToAlert;
  routeTo(state, walker, target.x, target.y);
  walker.criminalTargetId = target.buildingId ?? 0;
  return true;
}

/**
 * Updates one indigenous native guard for one tick (native WalkerTowerSentryActionLive): a guard on a blocked tile dies,
 * a guard whose hut no longer holds it dies, and the guard rests, goes to its post, returns, or goes to alert.
 * @param {Object} state city state with grids, buildings, city (the active city record) and gridStart
 * @param {Object} walker indigenous native walker record
 * @returns {void}
 */
export function updateIndigenousNative(state, walker) {
  const terrain = state.grids?.terrain;
  if (terrain && (terrain[walker.gridOffset] & BLOCKED_TERRAIN) === BLOCKED_TERRAIN) {
    setDead(walker);
    return;
  }
  const city = state.city;
  walker.terrainUsage = TERRAIN_USAGE_ANY;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = ROAM_LENGTH;
  const hut = state.buildings[walker.buildingId];
  if (!hut || hut.state !== BuildingState.InUse || (!walker.detached && hut.walkerId !== walker.id)) setDead(walker);
  if (walker.state !== WalkerState.Alive) return;
  advanceAnimation(walker, ANIMATION_FRAMES);

  switch (walker.actionState) {
    case WALKER_ACTION.fighting:
    case WALKER_ACTION.dying:
      break;
    case IndigenousNativeAction.goingToAlert:
      city.lawBreach = SECURITY_BREACH_TICKS;
      city.attackingNatives = (city.attackingNatives ?? 0) + 1;
      walker.terrainUsage = TERRAIN_USAGE_ATTACK;
      if (lostOrArrived(walkOneStep(state, walker))) walker.actionState = IndigenousNativeAction.atRest;
      break;
    case IndigenousNativeAction.atRest:
      walker.animationFrame = 0;
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks > (walker.id & 3) + 10) {
        const meeting = state.buildings[hut.subtype];
        walker.waitTicks = 0;
        if (city.nativesRestless !== 0) {
          setAlertRoute(state, walker);
        } else if (meeting) {
          const road = findRoadWithin(state, meeting.x, meeting.y, meeting.size, FREE_TILE_RADIUS);
          if (road) {
            walker.actionState = IndigenousNativeAction.goingToPost;
            routeTo(state, walker, road.x, road.y);
          }
        }
        detachFromHut(hut, walker);
      }
      break;
    case IndigenousNativeAction.goingToPost: {
      const direction = walkOneStep(state, walker);
      if (direction === WalkerDirection.reroute || direction === WalkerDirection.lost) {
        setDead(walker);
      } else if (direction === WalkerDirection.arrived) {
        walker.actionState = IndigenousNativeAction.returning;
        routeTo(state, walker, walker.sourceX, walker.sourceY);
      }
      break;
    }
    case IndigenousNativeAction.returning:
      if (lostOrArrived(walkOneStep(state, walker))) setDead(walker);
      break;
    default:
      walker.actionState = IndigenousNativeAction.atRest;
      break;
  }
  if (walker.state === WalkerState.Alive) setGuardImage(state, walker);
}

/**
 * Starts a guard at the road beside its hut and records where it returns to (native SpawnSlot for IndigenousNative).
 * @param {Object} state city state
 * @param {Object} hut native hut building record, linked to a meeting place
 * @returns {number} the new walker id, or 0 when no road or no slot exists
 */
export function spawnIndigenousNative(state, hut) {
  const walkerId = spawnAtRoad(state, hut, INDIGENOUS_NATIVE_TYPE, IndigenousNativeAction.atRest);
  if (walkerId === 0) return 0;
  const walker = state.walkers[walkerId];
  walker.sourceX = walker.x;
  walker.sourceY = walker.y;
  hut.walkerId = walkerId;
  return walkerId;
}

/**
 * Counts the spawn delay of each native hut and sends a guard out when the delay passes and the hut has no live guard
 * (native WaterService for NativeHut). A hut without a meeting link does not spawn.
 * @param {Object} state city state with buildings and walkers
 * @returns {void}
 */
export function stepNativeSpawns(state) {
  for (let id = 1; id < state.buildings.length; id += 1) {
    const hut = state.buildings[id];
    if (!hut || hut.state !== BuildingState.InUse || hut.buildingType !== BuildingType.NativeHut) continue;
    if (!(hut.subtype > 0) || hasValidSlot(state, hut, INDIGENOUS_NATIVE_TYPE)) continue;
    hut.walkerSpawnDelay = (hut.walkerSpawnDelay ?? 0) + 1;
    if (hut.walkerSpawnDelay > NATIVE_HUT_SPAWN_DELAY) spawnIndigenousNative(state, hut);
  }
}

/**
 * Links each native hut to the nearest native meeting place (native NativeSettlementsBuild). The distance is the larger
 * of the two axis differences; the first meeting place wins ties, and a hut with no meeting place within the limit keeps
 * subtype 0. Only the first MAX_MEETINGS meeting places take part.
 * @param {Object} state city state with buildings
 * @returns {void}
 */
export function linkNativeHuts(state) {
  const meetings = [];
  for (let id = 1; id < state.buildings.length && meetings.length < MAX_MEETINGS; id += 1) {
    const b = state.buildings[id];
    if (b && b.state === BuildingState.InUse && b.buildingType === BuildingType.NativeMeeting) meetings.push(id);
  }
  if (meetings.length === 0) return;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const hut = state.buildings[id];
    if (!hut || hut.state !== BuildingState.InUse || hut.buildingType !== BuildingType.NativeHut) continue;
    let best = NO_LINK_DISTANCE;
    let nearest = 0;
    for (const meetingId of meetings) {
      const m = state.buildings[meetingId];
      const dx = Math.abs(hut.x - m.x);
      const dy = Math.abs(hut.y - m.y);
      const distance = dy <= dx ? dx : dy;
      if (distance < best) {
        nearest = meetingId;
        best = distance;
      }
    }
    hut.subtype = nearest;
  }
}

/**
 * Calms a native hut or meeting place after a missionary visit (native MissionaryVisit). The shared byte is cleared.
 * @param {Object} building building record the missionary reached
 * @returns {boolean} true when the building is a native hut or meeting place
 */
export function pacifyNativeBuilding(building) {
  if (building.buildingType !== BuildingType.NativeHut && building.buildingType !== BuildingType.NativeMeeting) return false;
  building.houseSentiment = 0;
  return true;
}

/**
 * Starts a city tick's walker cycle for natives: resets the attacking native count and counts down the law breach
 * (native WalkerUpdateCycleLive).
 * @param {Object} state city state with the active city record
 * @returns {void}
 */
export function beginNativeCycle(state) {
  const city = state.city;
  city.attackingNatives = 0;
  if ((city.lawBreach ?? 0) > 0) city.lawBreach -= 1;
}

registerWalkerUpdate(INDIGENOUS_NATIVE_TYPE, updateIndigenousNative);
