/**
 * Army tick for the invading enemy companies (ArmyUpdate.c, FormationEnemyUpdate and UpdateEnemy). Each in-use
 * enemy company counts its timers down, takes the stance chosen by the phase timers (enemyArmyTiming.js) and,
 * when it halts, stops on its current tile. Native sources: game/military/ArmyUpdate.c.
 * Not ported yet: the army destination planning (PlanArmy), the walker resets (resetEnemyWalkers), the regroup
 * and attack moves, the flee of a company without morale, the missile attack and the player legion update.
 * The caller supplies the invasion armies (state.invasionArmies, keyed by invasion event id) and the Roman
 * distance of a company (state.romanDistanceOf(formation)); without both, the step does nothing.
 */
import { isEnemyCompany } from "./formations.js";
import { stepEnemyCycleTimers } from "./enemyArmyTiming.js";

/**
 * Counts down the one-shot timers that the native UpdateEnemy decrements before the phase timers run.
 * @param {{missileFired: number, missileAttackTimeout: number, recentFight: number}} f company record, updated in place
 */
function countDownFightTimers(f) {
  if (f.missileFired !== 0) f.missileFired -= 1;
  if (f.missileAttackTimeout !== 0) f.missileAttackTimeout -= 1;
  if (f.recentFight !== 0) f.recentFight -= 1;
}

/**
 * Runs one enemy company of the army tick: the wait counter, the timers and the halt stop.
 * @param {Object} f company record (formations.js field names), updated in place
 * @param {{layout: number, ignoreSoldiers: number, formationCount: number}} army the invasion army of the company
 * @param {number} romanDistance 0, 1 or 2 from the Roman soldiers near the company
 */
export function updateEnemyCompany(f, army, romanDistance) {
  if (f.monthsVeryLowMorale !== 0 || f.monthsLowMorale !== 0) return;
  countDownFightTimers(f);
  f.enemyLegionIndex = army.formationCount;
  army.formationCount += 1;
  f.waitTicks += 1;
  const stance = stepEnemyCycleTimers(f, army, romanDistance, () => {});
  if (stance.halt) {
    f.destinationX = f.x;
    f.destinationY = f.y;
  }
}

/**
 * Runs the enemy-company part of the army tick over every formation record of the state (ArmyUpdate.c, FormationEnemyUpdate).
 * @param {{formations?: Object[], invasionArmies?: Object<number, Object>, romanDistanceOf?: (f: Object) => number}} state city state
 */
export function stepEnemyCompanies(state) {
  const formations = state.formations;
  if (!formations || !state.invasionArmies || !state.romanDistanceOf) return;
  for (let id = 1; id < formations.length; id += 1) {
    const f = formations[id];
    if (!isEnemyCompany(f)) continue;
    const army = state.invasionArmies[f.invasionEventId];
    if (!army) continue;
    updateEnemyCompany(f, army, state.romanDistanceOf(f));
  }
}
