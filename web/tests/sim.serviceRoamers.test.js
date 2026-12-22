import { test } from "node:test";
import assert from "node:assert/strict";
import { WALKER_UPDATES, ServiceRoamerType, ServiceRoamerAction } from "../js/sim/walkerTypes/serviceRoamers.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";

const SIDE = 228;

/**
 * A city without roads and one clinic that lists walker 1.
 * @returns {Object} the state
 */
function clinicCity() {
  return {
    grids: { terrain: new Int32Array(SIDE * SIDE), walkerIds: new Int16Array(SIDE * SIDE) },
    buildings: [null, { state: BuildingState.InUse, x: 10, y: 10, size: 1, walkerId: 1 }],
    mapOrigin: 0,
  };
}

test("a dentist whose home lists another walker is removed", () => {
  const state = clinicCity();
  state.buildings[1].walkerId = 2;
  const walker = { id: 1, type: ServiceRoamerType.dentist, buildingId: 1, state: WalkerState.Alive,
    actionState: ServiceRoamerAction.roaming, roamLength: 0, animationFrame: 0, x: 10, y: 11 };
  WALKER_UPDATES[ServiceRoamerType.dentist](state, walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(walker.maxRoamLength, 384);
});

test("a missionary at its short roam length with no road near home is removed", () => {
  const state = clinicCity();
  const walker = { id: 1, type: ServiceRoamerType.missionary, buildingId: 1, state: WalkerState.Alive,
    actionState: ServiceRoamerAction.roaming, roamLength: 191, animationFrame: 0, x: 10, y: 11, direction: 0 };
  WALKER_UPDATES[ServiceRoamerType.missionary](state, walker);
  assert.equal(walker.maxRoamLength, 192);
  assert.equal(walker.state, WalkerState.Dead);
});
