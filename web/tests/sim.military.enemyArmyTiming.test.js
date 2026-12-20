// Tests for the enemy company phase timers (js/sim/military/enemyArmyTiming.js) on synthetic records.
import { test } from "node:test";
import assert from "node:assert/strict";
import { chooseCycleDurations, stepEnemyCycleTimers, WAIT_BEFORE_CYCLE } from "../js/sim/military/enemyArmyTiming.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";

/**
 * Builds a company record that has finished its wait and is ready for the cycle.
 * @param {object} [over] field overrides
 * @returns {object} company record
 */
function company(over = {}) {
  return {
    waitTicks: WAIT_BEFORE_CYCLE, durationAdvance: 0, durationRegroup: 0, durationHalt: 0,
    missileFired: 0, missileAttackTimeout: 0, enemyLegionIndex: 0, ...over,
  };
}

test("wait gate starts a regroup with the regroup advance", () => {
  const f = company({ waitTicks: 1 });
  const stance = stepEnemyCycleTimers(f, { layout: FormationLayout.Column, ignoreSoldiers: 0 }, 1, () => {});
  assert.deepEqual(stance, { halt: false, regroup: true, attack: false });
  assert.equal(f.durationAdvance, 4);
});

test("missile fire halts and a missile timeout attacks before the cycle", () => {
  const army = { layout: FormationLayout.Column, ignoreSoldiers: 0 };
  assert.deepEqual(stepEnemyCycleTimers(company({ missileFired: 2 }), army, 1, () => {}),
    { halt: true, regroup: false, attack: false });
  assert.deepEqual(stepEnemyCycleTimers(company({ missileAttackTimeout: 2 }), army, 1, () => {}),
    { halt: false, regroup: false, attack: true });
});

test("ignored soldiers leave the stance untouched", () => {
  const stance = stepEnemyCycleTimers(company(), { layout: FormationLayout.Column, ignoreSoldiers: 1 }, 1, () => {});
  assert.deepEqual(stance, { halt: false, regroup: false, attack: false });
});

test("advance countdown ends in a halt and resets the walkers", () => {
  const f = company({ durationAdvance: 1 });
  let resets = 0;
  const stance = stepEnemyCycleTimers(f, { layout: FormationLayout.Column, ignoreSoldiers: 0 }, 1, () => { resets += 1; });
  assert.equal(stance.halt, true);
  assert.equal(resets, 1);
  assert.equal(f.durationHalt, 2);
});

test("halt countdown ends by scheduling the regroup", () => {
  const f = company({ durationHalt: 1 });
  let resets = 0;
  const stance = stepEnemyCycleTimers(f, { layout: FormationLayout.Column, ignoreSoldiers: 0 }, 1, () => { resets += 1; });
  assert.equal(stance.halt, true);
  assert.equal(f.durationRegroup, 6);
  assert.equal(resets, 1);
});

test("regroup countdown runs out into the next advance", () => {
  const f = company({ durationRegroup: 1 });
  const stance = stepEnemyCycleTimers(f, { layout: FormationLayout.Column, ignoreSoldiers: 0 }, 1, () => {});
  assert.deepEqual(stance, { halt: false, regroup: false, attack: false });
  assert.equal(f.durationAdvance, 4);
});

test("mob durations depend on the company row and the Roman distance", () => {
  assert.deepEqual(chooseCycleDurations(FormationLayout.Mob, 1, 0), { regroup: 2, advance: 4, halt: 2 });
  assert.deepEqual(chooseCycleDurations(FormationLayout.Mob, 1, 3), { regroup: 2, advance: 5, halt: 3 });
  assert.deepEqual(chooseCycleDurations(FormationLayout.Mob, 1, 5), { regroup: 2, advance: 6, halt: 4 });
  assert.deepEqual(chooseCycleDurations(FormationLayout.Mob, 0, 5), { regroup: 1, advance: 12, halt: 3 });
});

test("non-mob durations depend only on the Roman distance", () => {
  assert.deepEqual(chooseCycleDurations(FormationLayout.Column, 0, 0), { regroup: 1, advance: 12, halt: 1 });
  assert.deepEqual(chooseCycleDurations(FormationLayout.Column, 2, 0), { regroup: 6, advance: 4, halt: 2 });
});
