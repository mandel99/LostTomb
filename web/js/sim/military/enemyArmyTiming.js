/**
 * Phase timers of an invading enemy company (ArmyUpdate.c, UpdateEnemy): the halt, regroup and advance cycle
 * that paces the company toward its army destination, and the missile and melee overrides that pre-empt it.
 * Original owner: game/military/ArmyUpdate.c (UpdateEnemy and its duration block). The destination choice,
 * the regroup offset table and the walker operations are not ported here; the caller applies them.
 */
import { FormationLayout } from "./formationIds.js";

/** Ticks of waiting before the company starts its cycle (the native waitTicks gate). */
export const WAIT_BEFORE_CYCLE = 32;
/** Advance duration used while the company regroups before its first advance. */
export const REGROUP_ADVANCE = 4;
/** Layout number of the second mob layout (unnamed in FormationIds.h; compared directly by the native code). */
export const LAYOUT_MOB_ALTERNATE = 12;
/** Enemy company index bounds that take the first mob row (`enemyLegionIndex` 0 and 1). */
const FIRST_MOB_ROW_MAX = 1;
/** Enemy company index that, with the one after it, takes the second mob row. */
const SECOND_MOB_ROW = 2;
/** Mob row durations in ticks: [advance, halt] for the first, second and third rows. */
const MOB_ROW_FIRST = Object.freeze({ advance: 4, halt: 2 });
const MOB_ROW_SECOND = Object.freeze({ advance: 5, halt: 3 });
const MOB_ROW_THIRD = Object.freeze({ advance: 6, halt: 4 });
/** Extra advance and halt reduction for companies at the Roman side (romanDistance 0). */
const MOB_CLOSE_ADVANCE_BONUS = 6;
const MOB_CLOSE_HALT_CUT = 1;

/**
 * Chooses the durations of the next cycle: the regroup, advance and halt ticks of the company.
 * @param {number} layout the army layout (FormationLayout)
 * @param {number} romanDistance 0 when the company is adjacent to Roman soldiers, 1 or 2 otherwise
 * @param {number} enemyLegionIndex index of the company within its army
 * @returns {{regroup: number, advance: number, halt: number}} the durations for the next cycle
 */
export function chooseCycleDurations(layout, romanDistance, enemyLegionIndex) {
  if (layout === FormationLayout.Mob || layout === LAYOUT_MOB_ALTERNATE) {
    const row = enemyLegionIndex >= 0 && enemyLegionIndex <= FIRST_MOB_ROW_MAX ? MOB_ROW_FIRST
      : (enemyLegionIndex === SECOND_MOB_ROW || enemyLegionIndex === SECOND_MOB_ROW + 1 ? MOB_ROW_SECOND : MOB_ROW_THIRD);
    const durations = { regroup: 2, advance: row.advance, halt: row.halt };
    if (romanDistance === 0) {
      durations.advance += MOB_CLOSE_ADVANCE_BONUS;
      durations.halt -= MOB_CLOSE_HALT_CUT;
      durations.regroup = 1;
    }
    return durations;
  }
  if (romanDistance === 0) return { regroup: 1, advance: 12, halt: 1 };
  return { regroup: 6, advance: 4, halt: 2 };
}

/**
 * Runs one tick of the company's phase timers. The formation record `f` keeps the countdowns (durationAdvance,
 * durationRegroup, durationHalt, missileFired, missileAttackTimeout, waitTicks) and is updated in place; `army`
 * carries the layout and the ignoreSoldiers flag. `onReset` runs whenever a countdown finishes (the native
 * resetEnemyWalkers call).
 * @param {{waitTicks: number, durationAdvance: number, durationRegroup: number, durationHalt: number, missileFired: number, missileAttackTimeout: number, enemyLegionIndex: number}} f company record
 * @param {{layout: number, ignoreSoldiers: number}} army the invasion army
 * @param {number} romanDistance 0, 1 or 2
 * @param {() => void} onReset called when a countdown finishes
 * @returns {{halt: boolean, regroup: boolean, attack: boolean}} the stance for this tick
 */
export function stepEnemyCycleTimers(f, army, romanDistance, onReset) {
  if (f.missileFired !== 0) return { halt: true, regroup: false, attack: false };
  if (f.missileAttackTimeout !== 0) return { halt: false, regroup: false, attack: true };
  if (f.waitTicks < WAIT_BEFORE_CYCLE) {
    f.durationAdvance = REGROUP_ADVANCE;
    return { halt: false, regroup: true, attack: false };
  }
  if (army.ignoreSoldiers !== 0) return { halt: false, regroup: false, attack: false };

  const next = chooseCycleDurations(army.layout, romanDistance, f.enemyLegionIndex);
  if (f.durationHalt !== 0) {
    f.durationAdvance = 0;
    f.durationRegroup = 0;
    f.durationHalt -= 1;
    if (f.durationHalt <= 0) {
      f.durationRegroup = next.regroup;
      onReset();
    }
    return { halt: true, regroup: false, attack: false };
  }
  if (f.durationRegroup !== 0) {
    f.durationAdvance = 0;
    f.durationHalt = 0;
    f.durationRegroup -= 1;
    if (f.durationRegroup <= 0) {
      f.durationAdvance = next.advance;
      onReset();
      return { halt: false, regroup: false, attack: false };
    }
    return { halt: false, regroup: true, attack: false };
  }
  f.durationRegroup = 0;
  f.durationHalt = 0;
  f.durationAdvance -= 1;
  if (f.durationAdvance <= 0) {
    f.durationHalt = next.halt;
    onReset();
    return { halt: true, regroup: false, attack: false };
  }
  return { halt: false, regroup: false, attack: false };
}
