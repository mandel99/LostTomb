import { test } from "node:test";
import assert from "node:assert/strict";
import { WALKER_UPDATES, ServiceRoamerType, ServiceRoamerAction } from "../js/sim/walkerTypes/serviceRoamers.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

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

test("a priest of a Ra temple walks with the Ra priest images and a blocked temple removes it", () => {
  const state = clinicCity();
  state.buildings[1].buildingType = BuildingType.TempleRa;
  const walker = { id: 1, type: ServiceRoamerType.priest, buildingId: 1, state: WalkerState.Alive,
    actionState: ServiceRoamerAction.starting, roamLength: 0, animationFrame: 0, x: 10, y: 11, direction: 2 };
  WALKER_UPDATES[ServiceRoamerType.priest](state, walker);
  assert.equal(walker.actionState, ServiceRoamerAction.roaming);
  assert.equal(walker.imageGroup, 249);
  assert.equal(walker.imageOffset, 8 + 2);
  state.buildings[1].ruinTimer = 5;
  WALKER_UPDATES[ServiceRoamerType.priest](state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

test("a noble dies once its manor is gone and draws the noble corpse", () => {
  const state = clinicCity();
  const walker = { id: 1, type: ServiceRoamerType.noble, buildingId: 1, state: WalkerState.Alive,
    actionState: 4, waitTicks: 2, roamLength: 0, animationFrame: 0, x: 10, y: 11, direction: 2 };
  state.buildings[1].state = 0;
  WALKER_UPDATES[ServiceRoamerType.noble](state, walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(walker.maxRoamLength, 128);
});

test("a labor seeker roams while its home lists it in the second walker slot", () => {
  const state = clinicCity();
  state.buildings[1].walkerId = 0;
  state.buildings[1].walkerId2 = 1;
  const walker = { id: 1, type: ServiceRoamerType.laborSeeker, buildingId: 1, state: WalkerState.Alive,
    actionState: ServiceRoamerAction.roaming, roamLength: 0, animationFrame: 11, x: 10, y: 11, direction: 0 };
  WALKER_UPDATES[ServiceRoamerType.laborSeeker](state, walker);
  assert.equal(walker.state, WalkerState.Alive);
  assert.equal(walker.maxRoamLength, 384);
  assert.equal(walker.roamLength, 1);
  assert.equal(walker.animationFrame, 0);
  state.buildings[1].walkerId2 = 2;
  WALKER_UPDATES[ServiceRoamerType.laborSeeker](state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});
