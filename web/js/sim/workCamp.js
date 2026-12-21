/**
 * Work camp laborer spawning: a camp with its laborer share spawns one laborer each time its delay counter passes the
 * band delay, up to four laborers at once. Original owner: game/building/WorkCamp.c (WorkCampSpawnLaborers).
 * The labor seeker of a camp (WorkCampSpawnFloodplainWalker) is spawnFloodplainWalker of walkerSpawn.js; the camp spawn
 * loop that calls it is not in this module.
 */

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
