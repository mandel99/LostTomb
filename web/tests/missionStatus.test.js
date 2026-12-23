/** Tests of the mission status line of the city view and of the policy of the mediocre flood prediction. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { missionStatus, monthsLeft } from "../js/ui/city/missionStatus.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { shouldPopup, MessageId, WarningId } from "../js/sim/cityMessages.js";

test("the months left count whole years after the current one", () => {
  assert.equal(monthsLeft(-2590, -2592, 3), 21);
  assert.equal(monthsLeft(-2592, -2592, 3), 9);
});

test("the status line follows the native priorities", () => {
  const state = { year: 0, month: 0, city: { difficulty: 0 }, scenario: { deadlineYear: 1, survival: { enabled: true }, deadline: { enabled: true } } };
  assert.deepEqual(missionStatus(state, 0), { entry: 2, months: 96 });
  state.city.difficulty = 2;
  assert.deepEqual(missionStatus(state, 0), { entry: 2, months: 12 });
  state.scenario.survival.enabled = false;
  assert.deepEqual(missionStatus(state, 0), { entry: 3, months: 12 });
  state.city.countdownActive = 1;
  assert.deepEqual(missionStatus(state, 0), { entry: 5 });
  assert.deepEqual(missionStatus(state, BuildingType.SmallRoyalTomb), { entry: 6 });
  assert.equal(missionStatus({ city: {}, scenario: { kingdomFixed: 1, survival: { enabled: true } } }, 0), null);
});

test("a plain mediocre flood prediction always becomes a warning", () => {
  assert.deepEqual(shouldPopup(0, MessageId.NilometerPredictionMediocre, null), { popup: false, warning: WarningId.FloodMediocre, dispatchCompliance: false });
  assert.equal(shouldPopup(0, MessageId.NilometerPredictionMediocreOsiris, null).popup, true);
});
