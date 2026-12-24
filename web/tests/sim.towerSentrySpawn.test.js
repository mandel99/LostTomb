// Tests for the tower sentry spawn of the recruiter (js/sim/military/recruiterSpawn.js, native RecruiterCreateTowerSentry).
import { test } from "node:test";
import assert from "node:assert/strict";
import { createTowerSentry, SENTRY_WALKER_TYPE, ACTION_GOING_TO_TOWER } from "../js/sim/military/recruiterSpawn.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/**
 * City state with a recruiter (id 1) and a staffed tower without a sentry (id 2) on one road network.
 * @param {number} highestBuildingId highest building id of the city
 * @returns {Object} city state
 */
function makeState(highestBuildingId) {
  const blank = { state: BuildingState.Unused };
  const recruiter = {
    id: 1, state: BuildingState.InUse, buildingType: BuildingType.Recruiter, x: 10, y: 10, size: 3, roadNetworkId: 1,
    player: 0, numWorkers: 5, walkerId: 0,
  };
  const tower = {
    id: 2, state: BuildingState.InUse, buildingType: BuildingType.Tower, x: 20, y: 10, size: 2, roadNetworkId: 1,
    player: 0, numWorkers: 5, walkerId: 0,
  };
  const walkers = Array.from({ length: 5 }, (_, id) => ({ id, state: WalkerState.Unused }));
  return { buildings: [blank, recruiter, tower, { ...blank }], walkers, soldiersAvailable: 1, highestBuildingId, mapOrigin: 0 };
}

test("a staffed tower without a sentry gets one from the recruiter", () => {
  const state = makeState(3);
  assert.equal(createTowerSentry(state, 1), 1);
  const sentry = state.walkers[state.buildings[2].walkerId];
  assert.equal(sentry.type, SENTRY_WALKER_TYPE);
  assert.equal(sentry.actionState, ACTION_GOING_TO_TOWER);
  assert.equal(sentry.buildingId, 2);
});

test("a tower no road reaches gets a dead sentry that keeps the recruiter's tile and no grid destination", () => {
  const state = makeState(3);
  createTowerSentry(state, 1);
  const sentry = state.walkers[state.buildings[2].walkerId];
  assert.equal(sentry.state, WalkerState.Dead);
  assert.deepEqual([sentry.destinationX, sentry.destinationY], [10, 10]);
  assert.equal(sentry.destinationGridOffset, 0);
});

test("the building with the highest id is never the tower (the native loop stops one record short)", () => {
  const state = makeState(2);
  assert.equal(createTowerSentry(state, 1), 0);
  assert.equal(state.buildings[2].walkerId, 0);
});

test("no sentry is sent without available soldiers", () => {
  const state = makeState(3);
  state.soldiersAvailable = 0;
  assert.equal(createTowerSentry(state, 1), 0);
});
