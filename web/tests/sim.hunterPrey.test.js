// Tests for the hunter's prey search (js/sim/walkerTypes/hunters.js findPrey, native HerdFindReachableTarget).
import { test } from "node:test";
import assert from "node:assert/strict";
import { findPrey } from "../js/sim/walkerTypes/hunters.js";
import { WalkerState } from "../js/sim/cityState.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** Antelope walker type (WalkerTypeIds.h). */
const ANTELOPE = 70;

/**
 * City with open ground and the given herd animals at walker ids 1 and up.
 * @param {Array<Object>} animals walker field overrides
 * @returns {Object} city state
 */
function makeState(animals) {
  const walkers = [{ state: WalkerState.Unused }, ...animals.map((a) => ({ state: WalkerState.Alive, type: ANTELOPE, actionState: 8, ...a }))];
  return {
    walkers, mapOrigin: 0,
    grids: { citizenRouting: new Int8Array(MAP_SIDE * MAP_SIDE), terrain: new Uint32Array(MAP_SIDE * MAP_SIDE) },
  };
}

test("the prey search returns the first reachable herd animal and drops the hunter's route", () => {
  const state = makeState([{ x: 20, y: 20 }]);
  const hunter = { buildingId: 3, routeLength: 5, destinationGridOffset: 99 };
  const released = [];
  state.cargoHooks = { detachSlot: (st, walker) => released.push(walker) };
  assert.equal(findPrey(state, 10, 10, 1000, hunter), 1);
  assert.deepEqual(released, [hunter]);
});

test("an animal reserved by another lodge is skipped, one reserved by the own lodge is taken", () => {
  const state = makeState([{ x: 20, y: 20, hunterBuildingId: 9 }, { x: 30, y: 30, hunterBuildingId: 3 }]);
  assert.equal(findPrey(state, 10, 10, 1000, { buildingId: 3, routeLength: 0 }), 2);
});

test("a hunter whose own route is longer than the range finds no prey", () => {
  const state = makeState([{ x: 20, y: 20 }]);
  assert.equal(findPrey(state, 10, 10, 6, { buildingId: 3, routeLength: 7 }), 0);
});

test("a dying or killed animal is not prey", () => {
  const state = makeState([{ x: 20, y: 20, actionState: 4 }, { x: 21, y: 20, actionState: 12 }]);
  assert.equal(findPrey(state, 10, 10, 1000, { buildingId: 3, routeLength: 0 }), 0);
});
