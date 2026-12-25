import { test } from "node:test";
import assert from "node:assert/strict";
import { updateFishingBoat, FishingBoatAction } from "../js/sim/walkerTypes/fishingBoats.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const SIDE = 228;

/**
 * Builds a small water city: all tiles water, one fishing wharf with ten of ten workers.
 * @returns {Object} the state
 */
function waterCity() {
  const terrain = new Int32Array(SIDE * SIDE).fill(4);
  const walkerIds = new Int16Array(SIDE * SIDE);
  const buildings = [null, { state: BuildingState.InUse, buildingType: BuildingType.FishingWharf, x: 10, y: 10, size: 2,
    numWorkers: 10, boatWalkerId: 0 }];
  return {
    grids: { terrain, walkerIds }, buildings, mapOrigin: 0, mapWidth: 50, mapHeight: 50,
    buildingModels: { [BuildingType.FishingWharf]: { laborers: 10 } },
    fishingPoints: [{ x: 0, y: 0 }, { x: 30, y: 30 }, { x: 14, y: 12 }, { x: 0, y: 0 }],
  };
}

test("a boat that lost its wharf claims a free wharf and heads to its water tile", () => {
  const state = waterCity();
  state.buildings[1].boatWalkerId = 7;
  state.buildings.push({ state: BuildingState.InUse, buildingType: BuildingType.FishingWharf, x: 20, y: 20, size: 2,
    numWorkers: 0, boatWalkerId: 0 });
  const walker = { id: 9, buildingId: 1, actionState: FishingBoatAction.sailing, hitPoints: 10, x: 5, y: 5,
    gridOffset: 5 * SIDE + 5, direction: 0, previousDirection: 0, animationFrame: 0, waitTicks: 0 };
  state.walkers = [null, walker];
  updateFishingBoat(state, walker);
  assert.equal(walker.buildingId, 2);
  assert.equal(state.buildings[2].boatWalkerId, 9);
});

test("unloading sends the boat to the nearest used fishing point after the labor wait", () => {
  const state = waterCity();
  const walker = { id: 3, buildingId: 1, actionState: FishingBoatAction.unloading, hitPoints: 10, x: 12, y: 12,
    gridOffset: 12 * SIDE + 12, direction: 0, previousDirection: 0, animationFrame: 0, waitTicks: 9 };
  state.buildings[1].boatWalkerId = 3;
  updateFishingBoat(state, walker);
  assert.equal(walker.actionState, FishingBoatAction.sailing);
  assert.deepEqual([walker.destinationX, walker.destinationY], [14, 12]);
});

test("a fully staffed wharf holds its boat for ten ticks, a half staffed one for two hundred and sixty", () => {
  // Native Unload: the limit is (102 - staffing percent) * 5 ticks, and the boat sails on the tick that reaches it.
  const state = waterCity();
  const walker = { id: 3, buildingId: 1, actionState: FishingBoatAction.unloading, hitPoints: 10, x: 12, y: 12,
    gridOffset: 12 * SIDE + 12, direction: 0, previousDirection: 0, animationFrame: 0, waitTicks: 0 };
  state.buildings[1].boatWalkerId = 3;
  for (let tick = 1; tick < 10; tick += 1) {
    updateFishingBoat(state, walker);
    assert.equal(walker.actionState, FishingBoatAction.unloading, `still unloading on tick ${tick}`);
    assert.equal(walker.waitTicks, tick);
  }
  updateFishingBoat(state, walker);
  assert.equal(walker.actionState, FishingBoatAction.sailing);
  assert.equal(walker.waitTicks, 0);

  walker.actionState = FishingBoatAction.unloading;
  state.buildings[1].numWorkers = 5;
  for (let tick = 1; tick < 260; tick += 1) updateFishingBoat(state, walker);
  assert.equal(walker.actionState, FishingBoatAction.unloading);
  assert.equal(walker.waitTicks, 259);
  updateFishingBoat(state, walker);
  assert.equal(walker.actionState, FishingBoatAction.sailing);
});

test("a boat does not count its wait while the wharf holds a catch or has no workers", () => {
  const state = waterCity();
  const walker = { id: 3, buildingId: 1, actionState: FishingBoatAction.unloading, hitPoints: 10, x: 12, y: 12,
    gridOffset: 12 * SIDE + 12, direction: 0, previousDirection: 0, animationFrame: 0, waitTicks: 0 };
  state.buildings[1].boatWalkerId = 3;
  state.buildings[1].wharfCatches = 1;
  for (let tick = 0; tick < 30; tick += 1) updateFishingBoat(state, walker);
  assert.equal(walker.waitTicks, 0);
  assert.equal(walker.actionState, FishingBoatAction.unloading);
  state.buildings[1].wharfCatches = 0;
  state.buildings[1].numWorkers = 0;
  for (let tick = 0; tick < 30; tick += 1) updateFishingBoat(state, walker);
  assert.equal(walker.waitTicks, 0);
  assert.equal(walker.actionState, FishingBoatAction.unloading);
});
