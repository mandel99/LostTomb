// Tests for the map sweep of the river of blood (js/sim/mapSweep.js) and its service effects (serviceProvision.js).
import test from "node:test";
import assert from "node:assert/strict";
import { sweepHasPassed, sweepMatchesColumn, sweepOfState } from "../js/sim/mapSweep.js";
import { crimeService, healthService } from "../js/sim/serviceProvision.js";

test("sweepHasPassed and sweepMatchesColumn follow MapSweepHasPassed and MapSweepMatchesTile", () => {
  const sweep = sweepOfState({ sweepCountdown: 100, sweepTotal: 300 });
  assert.deepEqual(sweep, { countdown: 100, start: 300 });
  // (300 - 100) / 2 = 100: columns with 228 - column < 100 have been passed.
  assert.equal(sweepHasPassed(sweep, 129), true);
  assert.equal(sweepHasPassed(sweep, 128), false);
  assert.equal(sweepMatchesColumn(sweep, 128), true);
  assert.equal(sweepHasPassed({ countdown: 0, start: 300 }, 200), false);
});

/** Builds a state with one house at (5, 5) on a 10 x 10 map. */
function houseState(extra) {
  const ids = new Uint16Array(228 * 228);
  ids[5 * 228 + 5] = 1;
  return {
    mapWidth: 10, mapHeight: 10, mapOrigin: 0, grids: { buildingIds: ids },
    houseModels: [{ crimeBase: 20 }],
    buildings: [null, { houseSize: 1, subtype: 0, state: 1, buildingType: 10, houseCrimeRisk: 500, houseMalariaRisk: 30, ...extra }],
  };
}

test("crimeService cuts the crime risk down to the model base and reports the highest risk", () => {
  const state = houseState({});
  assert.equal(crimeService(state, 5, 5, 100), 500);
  assert.equal(state.buildings[1].houseCrimeRisk, 400);
  crimeService(state, 5, 5, 1000);
  assert.equal(state.buildings[1].houseCrimeRisk, 20);
});

test("healthService lowers a risk field and stops at zero", () => {
  const state = houseState({ buildingType: 20 });
  healthService(state, 5, 5, "houseMalariaRisk", 12);
  assert.equal(state.buildings[1].houseMalariaRisk, 18);
  healthService(state, 5, 5, "houseMalariaRisk", 100);
  assert.equal(state.buildings[1].houseMalariaRisk, 0);
});
