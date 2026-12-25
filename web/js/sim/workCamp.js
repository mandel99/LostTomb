/**
 * Work camp laborer spawning: a camp with its laborer share spawns one laborer each time its delay counter passes the
 * band delay, up to four laborers at once. Original owner: game/building/WorkCamp.c (WorkCampSpawnLaborers).
 * The labor seeker of a camp (WorkCampSpawnFloodplainWalker) is spawnFloodplainWalker of walkerSpawn.js; spawnCampLaborers
 * below is the camp's step of the walker generation (WorkCampSpawnLaborers) and registers itself there.
 */
import { BuildingType } from "./buildMenu.js";
import { createWalkerRecord, findRoadAccess, registerBuildingSpawn, laborShare, spawnFloodplainWalker, spawnedRecord } from "./walkerSpawn.js";

/** Walker type of the laborer (walker/WalkerTypeIds.h: Laborer). */
const LABORER_WALKER_TYPE = 85;
/** Action state of a new laborer (walker/WalkerActionIds.h: LaborerActionIdle). */
const LABORER_ACTION_IDLE = 8;
/** Houses covered below which the camp shows the no-houses problem, and the limit (exclusive, 51) of the labor seeker. */
const PROBLEM_NO_HOUSES = 2;
const SEEKER_COVERED_LIMIT = 51;

/** Most laborers one work camp keeps assigned at once (native MaxLaborers). */
export const MAX_CAMP_LABORERS = 4;

/** Delay bands by laborer share in percent, highest band first (native WorkCampSpawnLaborers). */
const CAMP_DELAY_BANDS = Object.freeze([
  { minPercent: 100, delay: 3 },
  { minPercent: 75, delay: 7 },
  { minPercent: 50, delay: 15 },
  { minPercent: 25, delay: 29 },
  { minPercent: 1, delay: 47 },
]);

/**
 * Delay limit of a camp for its laborer share (native delayLimit bands).
 * @param {number} percent laborer share of the camp in percent
 * @returns {number} delay limit in ticks, or -1 when the share is below one percent and nothing spawns
 */
export function campDelayLimit(percent) {
  const band = CAMP_DELAY_BANDS.find((item) => percent >= item.minPercent);
  return band ? band.delay : -1;
}

/**
 * Advances a camp's spawn counter for one tick and reports whether a laborer spawns. The counter resets when a laborer
 * spawns. Nothing advances when the share is below one percent or the camp already has the maximum laborers.
 * @param {{walkerSpawnDelay: number, assignedWalkerCount: number}} camp camp building record (counter updated)
 * @param {number} percent laborer share of the camp in percent
 * @returns {boolean} true when a laborer spawns this tick
 */
export function campSpawnTick(camp, percent) {
  const limit = campDelayLimit(percent);
  if (limit < 0 || camp.assignedWalkerCount >= MAX_CAMP_LABORERS) return false;
  camp.walkerSpawnDelay = (camp.walkerSpawnDelay ?? 0) + 1;
  if (camp.walkerSpawnDelay > limit) {
    camp.walkerSpawnDelay = 0;
    camp.assignedWalkerCount = (camp.assignedWalkerCount ?? 0) + 1;
    return true;
  }
  return false;
}

/**
 * Walker generation step of a work camp (WorkCampSpawnLaborers): marks the problem without covered houses, keeps the camp's
 * labor seeker while it covers fewer than 51 houses, and spawns a laborer at the camp's road access at the rate its staffing
 * allows (campSpawnTick). The new laborer is the camp's walker and starts idle; with a full walker table the camp's slot
 * takes id 0 and the camp still counts a laborer, as the native step does.
 * @param {Object} state city state with buildings, walkers, grids and laborConfig
 * @param {Object} camp work camp building record
 * @returns {void}
 */
export function spawnCampLaborers(state, camp) {
  if ((camp.housesCovered ?? 0) < 1) camp.problemFlag = PROBLEM_NO_HOUSES;
  const road = findRoadAccess(state.grids, camp, state.mapOrigin ?? 0, state);
  if (!road) return;
  if ((camp.housesCovered ?? 0) < SEEKER_COVERED_LIMIT) spawnFloodplainWalker(state, camp, road);
  if (!campSpawnTick(camp, laborShare(state, camp))) return;
  const id = createWalkerRecord(state, { type: LABORER_WALKER_TYPE, x: road.x, y: road.y, direction: 0, owner: camp.player ?? 0, maxRoamLength: 0 });
  camp.walkerId = id;
  const laborer = spawnedRecord(state, id);
  laborer.actionState = LABORER_ACTION_IDLE;
  laborer.buildingId = camp.id;
}

registerBuildingSpawn(BuildingType.WorkCamp, spawnCampLaborers);
