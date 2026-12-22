/**
 * Enemy guard of the construction commit (native WalkerEnemyNearBuildingSite, game/walker/RecordQueries.c): a live enemy
 * soldier close to either corner of a site stops the construction with the too-close-to-enemy-troops warning.
 */

import { WalkerState } from "./cityState.js";

/** Walker types counted as enemies near a site: enemy archer to kingdom soldier, and the bedouin infantry. */
const FIRST_ENEMY_WALKER = 43;
const LAST_ENEMY_WALKER = 57;
const BEDOUIN_INFANTRY = 99;
/** Distance in tiles on each axis within which an enemy stops a construction (native 12). */
const ENEMY_SITE_DISTANCE = 12;

/**
 * Whether an enemy soldier is within 12 tiles on both axes of either corner of a site (native
 * WalkerEnemyNearBuildingSite): live walkers from the enemy archer to the kingdom soldier, and the bedouin infantry.
 * @param {Object} state city state with walkers
 * @param {number} firstX first corner column in map tiles
 * @param {number} firstY first corner row in map tiles
 * @param {number} secondX second corner column in map tiles
 * @param {number} secondY second corner row in map tiles
 * @returns {boolean} true when an enemy is near
 */
export function enemyNearBuildingSite(state, firstX, firstY, secondX, secondY) {
  const walkers = state.walkers ?? [];
  for (let id = 1; id < walkers.length; id++) {
    const w = walkers[id];
    if (!w || w.state !== WalkerState.Alive) continue;
    if (!((w.type >= FIRST_ENEMY_WALKER && w.type <= LAST_ENEMY_WALKER) || w.type === BEDOUIN_INFANTRY)) continue;
    if (Math.abs(w.x - firstX) <= ENEMY_SITE_DISTANCE && Math.abs(w.y - firstY) <= ENEMY_SITE_DISTANCE) return true;
    if (Math.abs(w.x - secondX) <= ENEMY_SITE_DISTANCE && Math.abs(w.y - secondY) <= ENEMY_SITE_DISTANCE) return true;
  }
  return false;
}
