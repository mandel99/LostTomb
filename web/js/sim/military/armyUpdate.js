/**
 * Army tick for the invading enemy companies (ArmyUpdate.c, FormationEnemyUpdate and UpdateEnemy). Each in-use
 * enemy company counts its timers down, takes the stance chosen by the phase timers (enemyArmyTiming.js) and,
 * when it halts, stops on its current tile. Native sources: game/military/ArmyUpdate.c.
 * Not ported yet: the army destination planning (PlanArmy), the walker resets (resetEnemyWalkers), the regroup
 * and attack moves, the flee of a company without morale and the missile attack. legionUpdate (the player legions)
 * is ported; the positions, morale and regroup of the legions are other natives, not this function.
 * The caller supplies the invasion armies (state.invasionArmies, keyed by invasion event id) and the Roman
 * distance of a company (state.romanDistanceOf(formation)); without both, the step does nothing.
 */
import { isEnemyCompany, LEGION_WALKER_COUNT } from "./formations.js";
import { stepEnemyCycleTimers } from "./enemyArmyTiming.js";
import { SoldierAction } from "./soldiers.js";
import { FormationLayout } from "./formationIds.js";
import { WalkerAction } from "./combat.js";

/** Formation state of a record in use (BuildingStateInUse) and the count of player legions (records 1 to 6). */
const FORMATION_IN_USE = 1;
const LEGION_COUNT = 6;
/** Recent-fight timer after a member fights (the native value is 6). */
const RECENT_FIGHT_TICKS = 6;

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

/**
 * Counts one of the one-shot timers of a legion down to zero (the native decrements are skipped at zero).
 * @param {Object} legion legion record, updated in place
 * @param {string} field name of the timer field
 */
function countDown(legion, field) {
  if (legion[field] !== 0) legion[field] -= 1;
}

/**
 * Runs the native legionUpdate of one player legion (FormationLegionUpdate, LegionOrders.c): the timers count down,
 * a legion without enemies clears its fight and missile timers, a legion with a member in a fight keeps its recent
 * fight timer, a healthy legion in mop-up returns to its previous layout when nothing is left to mop up (and
 * otherwise sends its idle members to mop up), and a legion with low morale sends its idle members back to the rest
 * spot (retreating, and detached from its slot).
 * @param {{formations: Object[], walkers: Object[], soldierHooks?: {detachSlot?: Function}}} state city state
 * @param {{enemies: number, rioters: number, attackingNatives: number, enemyFormations: number}} threats counts of
 *   enemies, rioters, attacking natives and enemy formations; the caller supplies them
 * @returns {void}
 */
export function legionUpdate(state, threats) {
  const detach = state.soldierHooks && state.soldierHooks.detachSlot;
  const mopUpTargets = threats.rioters + threats.attackingNatives + threats.enemyFormations;
  for (let legionId = 1; legionId <= LEGION_COUNT; legionId += 1) {
    const legion = state.formations[legionId];
    if (!legion || legion.state !== FORMATION_IN_USE || legion.isLegion === 0) continue;
    countDown(legion, "cursedBySeth");
    countDown(legion, "missileFired");
    countDown(legion, "missileAttackTimeout");
    countDown(legion, "recentFight");
    if (threats.enemies < 1) {
      legion.recentFight = 0;
      legion.missileAttackTimeout = 0;
      legion.missileFired = 0;
    }
    for (let member = 0; member < LEGION_WALKER_COUNT; member += 1) {
      const walker = state.walkers[legion.memberIds[member]];
      if (walker && walker.actionState === WalkerAction.fighting) legion.recentFight = RECENT_FIGHT_TICKS;
    }
    if (legion.monthsVeryLowMorale === 0 && legion.monthsLowMorale === 0) {
      if (legion.layout !== FormationLayout.MopUp) continue;
      if (mopUpTargets < 1) {
        legion.layout = legion.previousLayout;
        continue;
      }
      for (let member = 0; member < LEGION_WALKER_COUNT; member += 1) {
        const walker = state.walkers[legion.memberIds[member]];
        if (walker && walker.actionState !== WalkerAction.fighting && walker.actionState !== WalkerAction.dying) {
          walker.actionState = SoldierAction.moppingUp;
        }
      }
    } else {
      for (let member = 0; member < LEGION_WALKER_COUNT; member += 1) {
        const walker = state.walkers[legion.memberIds[member]];
        if (!walker) continue;
        const action = walker.actionState;
        if (action !== WalkerAction.fighting && action !== WalkerAction.dying && action !== SoldierAction.retreating) {
          walker.actionState = SoldierAction.retreating;
          if (detach) detach(state, walker);
        }
      }
    }
  }
}
