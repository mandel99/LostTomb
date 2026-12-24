// Tests for the formation record model (js/sim/military/formations.js) and the enemy company army tick
// (js/sim/military/armyUpdate.js) on synthetic records.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  decodeFormations, isEnemyCompany, FORMATION_RECORD_SIZE, FORMATION_CAPACITY, LEGION_WALKER_COUNT,
} from "../js/sim/military/formations.js";
import { updateEnemyCompany, stepEnemyCompanies, invasionArmy, beginEnemyArmyTick } from "../js/sim/military/armyUpdate.js";
import { WAIT_BEFORE_CYCLE } from "../js/sim/military/enemyArmyTiming.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";

/**
 * Builds a section of `count` formation records, every byte set to `fill`.
 * @param {number} count number of records
 * @param {number} fill byte value
 * @returns {{data: Uint8Array}} section
 */
function section(count, fill) {
  return { data: new Uint8Array(count * FORMATION_RECORD_SIZE).fill(fill) };
}

test("record size matches the saved-game schema and the table is capped", () => {
  assert.equal(FORMATION_RECORD_SIZE, 144);
  assert.equal(decodeFormations(section(FORMATION_CAPACITY + 5, 0)).length, FORMATION_CAPACITY);
  assert.deepEqual(decodeFormations(undefined), []);
});

test("records are index addressed and decode named fields", () => {
  const formations = decodeFormations(section(3, 0));
  assert.equal(formations[0].id, 0);
  assert.equal(formations[2].id, 2);
  assert.equal(formations[1].memberIds.length, LEGION_WALKER_COUNT);
  assert.equal(formations[1].state, 0);
  assert.equal(formations[1].invasionEventId, 0);
});

test("signed fields and the union partners read the same bytes with their own types", () => {
  const f = decodeFormations(section(1, 255))[0];
  assert.equal(f.waitTicks, -1);
  assert.equal(f.alertTicks, 65535);
  assert.equal(f.durationRegroup, -1);
  assert.equal(f.herdMoveTicks, -1);
  assert.equal(f.targetFormationId, -1);
  assert.equal(f.shipWalkerId, -1);
  assert.equal(f.state, 255);
  assert.deepEqual(f.reserved2, [255, 255]);
});

test("enemy company test excludes player legions, herds and unused records", () => {
  const enemy = { state: 1, isLegion: 0, herdKind: 0 };
  assert.equal(isEnemyCompany(enemy), true);
  assert.equal(isEnemyCompany({ ...enemy, state: 0 }), false);
  assert.equal(isEnemyCompany({ ...enemy, isLegion: 1 }), false);
  assert.equal(isEnemyCompany({ ...enemy, herdKind: 2 }), false);
});

/**
 * Builds an enemy company that has finished its wait.
 * @param {object} [over] field overrides
 * @returns {object} company record
 */
function company(over = {}) {
  return {
    state: 1, isLegion: 0, herdKind: 0, invasionEventId: 1, x: 10, y: 12, destinationX: 0, destinationY: 0,
    waitTicks: WAIT_BEFORE_CYCLE - 1, durationAdvance: 0, durationRegroup: 0, durationHalt: 0,
    missileFired: 0, missileAttackTimeout: 0, recentFight: 0, enemyLegionIndex: 0,
    monthsLowMorale: 0, monthsVeryLowMorale: 0, ...over,
  };
}

test("an enemy company that is still waiting regroups and counts its index", () => {
  const army = { layout: FormationLayout.LooseLine, ignoreSoldiers: 0, formationCount: 4, destinationX: 3, destinationY: 4, destinationBuildingId: 5 };
  const f = company({ waitTicks: WAIT_BEFORE_CYCLE - 2 });
  updateEnemyCompany(f, army, 2);
  assert.equal(f.enemyLegionIndex, 4);
  assert.equal(army.formationCount, 5);
  assert.equal(f.waitTicks, WAIT_BEFORE_CYCLE - 1);
  assert.equal(f.durationAdvance, 4);
  assert.deepEqual([f.destinationX, f.destinationY, f.destinationBuildingId], [3, 4, 5]);
});

test("the army view reads and writes the invasion event, and the slot is created on demand", () => {
  const events = [{ type: 2, invasionLayout: 7, invasionFormationCount: 1 }];
  const army = invasionArmy(events, 0);
  assert.equal(army.layout, 7);
  army.formationCount += 1;
  assert.equal(events[0].invasionFormationCount, 2);
  assert.equal(invasionArmy(events, 1), null);
  assert.equal(invasionArmy(events, 140).ignoreSoldiers, 0);
  invasionArmy(events, 140).formationCount = 3;
  assert.equal(invasionArmy(events, 140).formationCount, 3);
  assert.equal(events.length, 1, "the reserved slot does not extend the counted events");
});

test("the army tick start resets the invasion events or clears the ignore flag without enemy figures", () => {
  const events = [{ type: 2, invasionFirstFormationId: 3, invasionFormationCount: 2, invasionIgnoreSoldiers: 1 }, { type: 1 }];
  assert.equal(beginEnemyArmyTick({ scenarioEvents: events, formationTotals: [0, 0, 0, 0] }), false);
  assert.equal(events[0].invasionIgnoreSoldiers, 0);
  assert.equal(events[0].invasionFormationCount, 2);
  assert.equal(beginEnemyArmyTick({ scenarioEvents: events, formationTotals: [0, 0, 0, 5] }), true);
  assert.equal(events[0].invasionFirstFormationId, 0);
  assert.equal(events[0].invasionFormationCount, 0);
});

test("a halting company stops on its current tile", () => {
  const army = { layout: FormationLayout.LooseLine, ignoreSoldiers: 0, formationCount: 0 };
  const f = company({ waitTicks: WAIT_BEFORE_CYCLE, durationHalt: 2 });
  updateEnemyCompany(f, army, 2);
  assert.equal(f.destinationX, 10);
  assert.equal(f.destinationY, 12);
});

test("companies with low morale are left to the flee step", () => {
  const army = { layout: FormationLayout.LooseLine, ignoreSoldiers: 0, formationCount: 0 };
  const f = company({ monthsLowMorale: 1 });
  updateEnemyCompany(f, army, 2);
  assert.equal(f.waitTicks, WAIT_BEFORE_CYCLE - 1);
  assert.equal(army.formationCount, 0);
});

test("stepEnemyCompanies does nothing without armies or the Roman distance", () => {
  const formations = [{}, company()];
  stepEnemyCompanies({ formations });
  assert.equal(formations[1].waitTicks, WAIT_BEFORE_CYCLE - 1);
  stepEnemyCompanies({ formations, invasionArmies: { 1: { layout: 0, ignoreSoldiers: 0, formationCount: 0 } } });
  assert.equal(formations[1].waitTicks, WAIT_BEFORE_CYCLE - 1);
});

test("stepEnemyCompanies runs every enemy company with a known army", () => {
  const formations = [{}, company(), company({ isLegion: 1 })];
  const armies = { 1: { layout: FormationLayout.LooseLine, ignoreSoldiers: 0, formationCount: 0, destinationX: 0, destinationY: 0, destinationBuildingId: 0 } };
  stepEnemyCompanies({ formations, invasionArmies: armies, romanDistanceOf: () => 2 });
  assert.equal(formations[1].waitTicks, WAIT_BEFORE_CYCLE);
  assert.equal(formations[2].waitTicks, WAIT_BEFORE_CYCLE - 1);
});
