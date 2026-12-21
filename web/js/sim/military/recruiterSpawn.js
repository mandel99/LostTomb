/**
 * Recruiter spawns of the daily tick (native SpawnFromRecruiter, game/building/WalkerGenerationLive.c, and
 * RecruiterCreateTowerSentry, game/military/RecruiterSpawn.c): the recruiter first sends a sentry to an idle tower of
 * its road network, and otherwise creates a recruit for the legion that asks for one (createRecruitSoldier).
 *
 * The spawn waits for road access and for the spawn delay of the labor share (spawnDelayPassed). Not ported: the
 * warning popup of the building and the native road query side effects on the shared result tile.
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { BuildingType } from "../buildMenu.js";
import { createWalkerRecord, findRoadAccess, spawnDelayPassed } from "../walkerSpawn.js";
import { createRecruitSoldier } from "./recruitment.js";

/** Spawn delay table of the recruiter (native SpawnFromRecruiter ticks, by labor share). */
const RECRUITER_SPAWN_TICKS = Object.freeze([8, 12, 16, 32, 48]);
/** Walker type of a tower sentry (native WalkerTypeIds.h Sentry). */
export const SENTRY_WALKER_TYPE = 42;
/** Action of a sentry that walks to its tower (native ActionGoingToTower). */
export const ACTION_GOING_TO_TOWER = 12;
/** Walker direction facing the top of the map (native WalkerDirectionTop). */
const DIRECTION_TOP = 0;

/**
 * Sends a tower sentry from a recruiter to an idle tower of its road network (native RecruiterCreateTowerSentry).
 * The tower must be in use, have workers and no sentry yet. A sentry whose tower cannot be reached is marked dead.
 * @param {Object} state city state with buildings, walkers, grids, soldiersAvailable and mapOrigin
 * @param {number} recruiterId building id of the recruiter
 * @returns {number} 1 when a sentry was sent, 0 otherwise
 */
export function createTowerSentry(state, recruiterId) {
  const recruiter = state.buildings[recruiterId];
  if (!recruiter || (state.soldiersAvailable ?? 0) <= 0) return 0;
  const origin = state.mapOrigin ?? 0;
  const at = findRoadAccess(state.grids, recruiter, origin) ?? { x: recruiter.x, y: recruiter.y };
  for (let id = 1; id < state.buildings.length; id += 1) {
    const tower = state.buildings[id];
    if (!tower || tower.state !== BuildingState.InUse || tower.roadNetworkId !== recruiter.roadNetworkId ||
        tower.buildingType !== BuildingType.Tower || tower.numWorkers <= 0 || tower.walkerId2 !== 0) continue;
    const walkerId = createWalkerRecord(state, {
      owner: recruiter.player ?? 0, type: SENTRY_WALKER_TYPE, x: at.x, y: at.y, direction: DIRECTION_TOP, maxRoamLength: 0,
    });
    const sentry = state.walkers[walkerId];
    if (!sentry || walkerId === 0) return 0;
    sentry.actionState = ACTION_GOING_TO_TOWER;
    const reach = findRoadAccess(state.grids, tower, origin);
    if (reach) {
      sentry.destinationX = reach.x;
      sentry.destinationY = reach.y;
    } else {
      sentry.state = WalkerState.Dead;
    }
    sentry.buildingId = id;
    tower.walkerId2 = walkerId;
    return 1;
  }
  return 0;
}

/**
 * Daily recruiter spawn (native SpawnFromRecruiter): once the road access and the spawn delay allow it, a tower
 * sentry is sent when one is due, and otherwise a recruit is created for a legion that needs one.
 * @param {Object} state city state with buildings, walkers, grids and formations
 * @param {number} buildingId building id of the recruiter
 * @returns {void}
 */
export function spawnFromRecruiter(state, buildingId) {
  const building = state.buildings[buildingId];
  if (!building || findRoadAccess(state.grids, building, state.mapOrigin ?? 0) === null) return;
  if (!spawnDelayPassed(state, building, RECRUITER_SPAWN_TICKS)) return;
  building.walkerSpawnDelay = 0;
  if (!createTowerSentry(state, buildingId)) createRecruitSoldier(state, buildingId);
}
