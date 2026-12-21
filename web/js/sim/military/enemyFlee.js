/**
 * Enemy flee after the Ra-style enemies-to-leave god effect: the invaders on the map leave at once. Up to the
 * `city.enemiesToLeave` count of living invading walkers (kingdom soldiers, bedouins and the enemy and Egyptian
 * infantry, archers and chariots) turns into a corpse, the count is then cleared, and a leaving message is posted
 * with the first walker's grid offset.
 * Original owner: game/military/EnemyQueries.c (SetEnemiesFleeing, called through ArmyFlee in
 * game/platform/WindowsSimulation.c). The enemy type table is the one of game/walker/WalkerTypeIds.h.
 */
import { WalkerState } from "../cityState.js";
import { WalkerAction } from "./combat.js";
import { InvaderType } from "./invasionLaunch.js";
import { publish } from "../cityMessages.js";

/** Walker type of the kingdom soldiers that also leave (WalkerTypeIds.h KingdomSoldier). */
const KINGDOM_SOLDIER = 57;
/** First and last enemy walker types of the range that leaves (WalkerTypeIds.h EnemyTypeFirst, EnemyTypeLast). */
const ENEMY_TYPE_FIRST = 43;
const ENEMY_TYPE_LAST = 53;
/** Message posted when the enemies leave (MessageEnemiesLeaving). */
const MESSAGE_ENEMIES_LEAVING = 304;

/**
 * Tells whether a walker type is an invader that the flee removes (SetEnemiesFleeing type test).
 * @param {number} type walker type id
 * @returns {boolean} true for an invader type
 */
export function isFleeingEnemyType(type) {
  return (type >= ENEMY_TYPE_FIRST && type <= ENEMY_TYPE_LAST) || type === KINGDOM_SOLDIER ||
    type === InvaderType.bedouinInfantry || type === InvaderType.egyptianInfantry ||
    type === InvaderType.egyptianArcher || type === InvaderType.egyptianChariot;
}

/**
 * Makes the enemies to leave of the city leave: the first living invaders in walker order die (corpse action), the
 * enemies-to-leave count is set to 0 and the leaving message is posted when any walker left.
 * @param {Object} state city state with city.enemiesToLeave, walkers and optional cityMessages
 * @returns {number} the number of walkers that left
 */
export function setEnemiesFleeing(state) {
  const city = state.city;
  let left = city?.enemiesToLeave ?? 0;
  if (left <= 0 || !state.walkers) return 0;
  let first = 0;
  let count = 0;
  for (let id = 1; id < state.walkers.length && left > 0; id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state !== WalkerState.Alive || !isFleeingEnemyType(walker.type)) continue;
    left -= 1;
    count += 1;
    walker.actionState = WalkerAction.dying;
    if (first === 0) first = walker.gridOffset ?? 0;
  }
  city.enemiesToLeave = 0;
  if (state.cityMessages) publish(state, MESSAGE_ENEMIES_LEAVING, { forcePopup: true, location: first });
  return count;
}
