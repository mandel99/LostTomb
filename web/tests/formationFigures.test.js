// Tests for the formation recount (js/sim/military/formationFigures.js): rosters, soldier totals, player counters, removed
// enemy companies, the soldier strength ticks and the saved total chunks.
import { test } from "node:test";
import assert from "node:assert/strict";
import { calculateFigures, stepSoldierStrengthTicks } from "../js/sim/military/formationFigures.js";
import { FORMATION_FIELDS } from "../js/sim/military/formations.js";
import { SOLDIER_TYPES } from "../js/sim/military/soldiers.js";
import { buildSavedChunks } from "../js/sim/saveGameWriter.js";

/**
 * Builds a formation record with every decoded field at zero.
 * @param {Object} over field overrides
 * @returns {Object} record
 */
function record(over = {}) {
  const base = {};
  for (const field of FORMATION_FIELDS) base[field.name] = field.count ? new Array(field.count).fill(0) : 0;
  return { ...base, ...over };
}

/**
 * Builds a living walker of a formation.
 * @param {number} type walker type
 * @param {number} formationIndex formation id
 * @param {Object} over overrides
 * @returns {Object} walker
 */
function walker(type, formationIndex, over = {}) {
  return { type, state: 1, actionState: 0, damage: 2, formationIndex, direction: 8, formationAtRest: 1, indexInFormation: 0, ...over };
}

/**
 * Builds a state with one legion (id 1), one enemy company (id 2) and a state with the given walkers.
 * @param {Object[]} walkers walkers after the unused slot 0
 * @returns {Object} city state
 */
function stateWith(walkers) {
  return {
    formations: [record(), record({ state: 1, isLegion: 1, walkerType: SOLDIER_TYPES.charioteer, empireService: 1 }),
      record({ state: 1, isLegion: 0, invasionEventId: 0 })],
    walkers: [null, ...walkers],
    walkerTypes: { 11: { maximumDamage: 10 }, 13: { maximumDamage: 30 }, 44: { maximumDamage: 20 } },
    city: { militaryCounts: new Uint8Array(11) },
    scenarioEvents: [{ isActive: 1 }],
  };
}

test("the recount rebuilds rosters, hit points, damage and the soldier totals", () => {
  const state = stateWith([walker(13, 1), walker(13, 1), walker(44, 2), walker(13, 1, { actionState: 4 })]);
  calculateFigures(state);
  const legion = state.formations[1];
  assert.deepEqual(legion.memberIds.slice(0, 3), [1, 2, 0]);
  assert.equal(legion.memberCount, 2);
  assert.equal(legion.hitPointsTotal, 60);
  assert.equal(legion.damageTotal, 4);
  assert.equal(legion.isAtFort, 1);
  assert.equal(state.walkers[2].indexInFormation, 1);
  assert.deepEqual(state.formationTotals, [3, 1, 1, 1]);
  assert.deepEqual(Array.from(state.city.militaryCounts), [0, 1, 0, 0, 0, 0, 1, 1, 1, 0, 2]);
  assert.equal(state.scenarioEvents[0].isActive, 1);
});

test("an enemy company without members is cleared and its event ends", () => {
  const state = stateWith([walker(13, 1)]);
  calculateFigures(state);
  assert.equal(state.formations[2].state, 0);
  assert.equal(state.scenarioEvents[0].isActive, 0);
  assert.deepEqual(state.formationTotals, [1, 1, 0, 0]);
});

test("the soldier strength ticks count while enemy companies have members and wrap after four", () => {
  const state = { formationTotals: [0, 0, 0, 0], soldierStrengthTicks: 0 };
  stepSoldierStrengthTicks(state);
  assert.equal(state.soldierStrengthTicks, 0);
  state.formationTotals[3] = 1;
  const calls = [];
  state.soldierHooks = { updateSoldierStrength: () => calls.push(1) };
  for (let i = 0; i < 4; i += 1) stepSoldierStrengthTicks(state);
  assert.equal(state.soldierStrengthTicks, 4);
  stepSoldierStrengthTicks(state);
  assert.equal(state.soldierStrengthTicks, 0);
  assert.equal(calls.length, 1);
});

test("the saved chunks carry the totals and the tick counter", () => {
  const state = { formationTotals: [5, 4, 3, 2], soldierStrengthTicks: 3 };
  const chunks = Object.fromEntries(buildSavedChunks({ state }).map((chunk) => [chunk.name, chunk.data]));
  const word = (name) => new DataView(chunks[name].buffer, chunks[name].byteOffset).getInt32(0, true);
  assert.deepEqual([0, 1, 2, 3].map((index) => word(`formationTotal${index}`)), [5, 4, 3, 2]);
  assert.equal(word("soldierStrengthTicks"), 3);
});

test("the floodplain chunk loads into the city state, changes by god effects and saves back", async () => {
  const { floodQualityAdd } = await import("../js/sim/godEffects.js");
  const { loadFloodSettings, floodSettingsOf } = await import("../js/sim/floodSettings.js");
  const bytes = new Uint8Array(36);
  new DataView(bytes.buffer).setInt32(28, 60, true);
  const state = { floodSettings: loadFloodSettings({ data: bytes }) };
  assert.equal(floodSettingsOf(state).nextQuality, 60);
  assert.equal(floodQualityAdd(state, 70), 100);
  const chunk = buildSavedChunks({ state }).find((entry) => entry.name === "floodplain");
  assert.equal(new DataView(chunk.data.buffer, chunk.data.byteOffset).getInt32(28, true), 100);
});

test("the burning pass clears the scratch word and the chunk carries it", async () => {
  const { updateBurningRuins } = await import("../js/sim/fire.js");
  const state = { buildings: [null], grids: {}, highestBuildingId: 0, burning: { list: [], count: 3, total: 3, scratch: 9 } };
  updateBurningRuins(state);
  assert.equal(state.burning.scratch, 0);
  const chunk = buildSavedChunks({ state }).find((entry) => entry.name === "burningScratch");
  assert.equal(new DataView(chunk.data.buffer, chunk.data.byteOffset).getInt32(0, true), 0);
});
