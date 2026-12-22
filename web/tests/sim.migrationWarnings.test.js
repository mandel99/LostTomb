// Tests of the migration warning (migrationWarnings.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { postMigrationMessage, NO_TOOL } from "../js/sim/migrationWarnings.js";

/**
 * A city state whose warning strip is open, with city fields.
 * @param {Object} city city fields
 * @param {Object} [extra] state fields
 * @returns {Object} the state
 */
function warningState(city, extra = {}) {
  return {
    warningGate: { enabled: 1, constructionEnabled: 1, editorActive: 0 }, scenarioMode: 1, missionId: 5,
    city: { population: 100, migrationState: 0, migrationReason: 2, roomInHouses: 10, ...city }, ...extra,
  };
}

/**
 * The warning ids on the strip.
 * @param {Object} state city state
 * @returns {number[]} the posted ids
 */
function posted(state) {
  return (state.cityWarnings ?? []).filter((slot) => slot.inUse).map((slot) => slot.warningId);
}

test("the migration warning names the immigration reason, enemies or the housing shortage", () => {
  const reason = warningState({});
  postMigrationMessage(reason, NO_TOOL);
  assert.deepEqual(posted(reason), [126]);
  const enemies = warningState({ enemiesInCity: 4 });
  postMigrationMessage(enemies, NO_TOOL);
  assert.deepEqual(posted(enemies), [216]);
  const housing = warningState({ roomInHouses: 0 });
  postMigrationMessage(housing, NO_TOOL);
  assert.deepEqual(posted(housing), [123]);
  const leaving = warningState({ migrationState: 1, migrationReason: 3 });
  postMigrationMessage(leaving, NO_TOOL);
  assert.deepEqual(posted(leaving), [134]);
});

test("small cities, the quiet tutorial reasons and a placed hut without a reason post nothing", () => {
  const small = warningState({ population: 19 });
  postMigrationMessage(small, NO_TOOL);
  assert.deepEqual(posted(small), []);
  const tutorial = warningState({ migrationReason: 1 }, { scenarioMode: 0, missionId: 1 });
  postMigrationMessage(tutorial, NO_TOOL);
  assert.deepEqual(posted(tutorial), []);
  const hut = warningState({ migrationNewcomers: 6 });
  postMigrationMessage(hut, 10);
  assert.deepEqual(posted(hut), []);
});
