import { test } from "node:test";
import assert from "node:assert/strict";
import { WALKER_UPDATES, WaterWalkerType, RiverBoatAction, findUnoccupiedCrossWater } from "../js/sim/walkerTypes/waterWalkers.js";
import { WalkerState } from "../js/sim/cityState.js";

/** @returns {Object} a 228-wide city of water with one walker slot */
function waterCity() {
  const terrain = new Uint32Array(228 * 228).fill(4);
  return { grids: { terrain }, walkers: [null], mapOrigin: 0, mapWidth: 40, mapHeight: 40, crtSeed: 1 };
}

test("a waiting river boat sails to the river exit once its wait ends", () => {
  const state = waterCity();
  state.city = { riverEntryX: 2, riverEntryY: 3, riverExitX: 30, riverExitY: 31, riverBoatPendingCargo: 1 };
  const boat = { id: 1, type: WaterWalkerType.riverBoat, state: WalkerState.Alive, actionState: RiverBoatAction.waiting,
    waitTicks: 1, resourceId: 0, animationFrame: 0, x: 2, y: 3, gridOffset: 3 * 228 + 2 };
  state.walkers.push(boat);
  WALKER_UPDATES[WaterWalkerType.riverBoat](state, boat);
  assert.equal(boat.actionState, RiverBoatAction.sailing);
  assert.equal(boat.destinationX, 30);
  assert.equal(boat.hasSail, 1);
  assert.equal(state.city.riverBoatPendingCargo, 0);
  assert.equal(boat.imageGroup, 432);
});

test("the cross water search needs open water two tiles around", () => {
  const state = waterCity();
  const walker = { id: 1, x: 10, y: 10, gridOffset: 10 * 228 + 10 };
  state.walkers.push(walker);
  state.grids.terrain[walker.gridOffset] = 0;
  const result = { x: 0, y: 0 };
  assert.equal(findUnoccupiedCrossWater(state, walker, result), 1);
  assert.deepEqual(result, { x: 9, y: 9 });
});
