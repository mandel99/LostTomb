// Tests for the house map position repair (houseEvolve.js) and the soldier strength map (military/soldierStrength.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { repairHouseMapPosition } from "../js/sim/houseEvolve.js";
import { updateSoldierStrength, addSoldierStrength } from "../js/sim/military/soldierStrength.js";
import { BuildingState } from "../js/sim/cityState.js";

const SIDE = 228;

/**
 * Builds a state with a 10 by 10 map and one house.
 * @param {Object} house fields of the house record
 * @returns {Object} city state
 */
function makeState(house = {}) {
  return {
    gridStart: 0, mapWidth: 10, mapHeight: 10, gridBorder: SIDE - 10,
    buildings: [undefined, { state: BuildingState.InUse, x: 2, y: 3, gridOffset: 3 * SIDE + 2, houseNoSpaceToExpand: 1, ...house }],
    grids: { buildingIds: new Uint16Array(SIDE * SIDE) },
    walkers: [undefined],
    formations: [],
  };
}

test("a house on its tile only has the no-space flag cleared", () => {
  const state = makeState();
  state.grids.buildingIds[3 * SIDE + 2] = 1;
  repairHouseMapPosition(state, 1, state.grids);
  assert.equal(state.buildings[1].houseNoSpaceToExpand, 0);
  assert.equal(state.repairAttempts, undefined);
});

test("a house that moved is found on the id grid and counted as one attempt", () => {
  const state = makeState();
  state.grids.buildingIds[5 * SIDE + 7] = 1;
  repairHouseMapPosition(state, 1, state.grids);
  const house = state.buildings[1];
  assert.deepEqual([house.x, house.y, house.gridOffset], [7, 5, 5 * SIDE + 7]);
  assert.equal(state.repairAttempts, 1);
  assert.equal(state.repairFailures, undefined);
});

test("a house that is nowhere on the id grid becomes rubble and counts a failure", () => {
  const state = makeState();
  repairHouseMapPosition(state, 1, state.grids);
  assert.equal(state.buildings[1].state, BuildingState.Rubble);
  assert.deepEqual([state.repairAttempts, state.repairFailures], [1, 1]);
});

test("a legion adds one point per ring of three members, from radius 7 down", () => {
  const state = makeState();
  state.formations[1] = { state: 1, isLegion: 1, memberCount: 4, x: 20, y: 20 };
  updateSoldierStrength(state);
  assert.equal(state.soldierStrength[20 * SIDE + 20], 0, "the map is 10 by 10, the centre lies outside");
  state.formations[1].x = 5;
  state.formations[1].y = 5;
  updateSoldierStrength(state);
  assert.equal(state.soldierStrength[5 * SIDE + 5], 2, "two rings: radius 7 and radius 6");
  assert.equal(state.soldierStrength[0], 2, "the corner is inside both squares");
  state.formations[1].isLegion = 0;
  updateSoldierStrength(state);
  assert.equal(state.soldierStrength[5 * SIDE + 5], 0);
});

test("a tile with a soldier walker takes the protection bonus", () => {
  const state = makeState();
  state.soldierStrength = new Uint8Array(SIDE * SIDE);
  state.walkers[1] = { id: 1, type: 12, state: 1, gridOffset: 4 * SIDE + 4 };
  state.grids.walkerIds = new Int16Array(SIDE * SIDE);
  state.grids.walkerIds[4 * SIDE + 4] = 1;
  state.grids.tileChain = { walkers: state.walkers, gridHeads: state.grids.walkerIds };
  addSoldierStrength(state, 4, 4, 1, 1);
  assert.equal(state.soldierStrength[4 * SIDE + 4], 3);
  assert.equal(state.soldierStrength[4 * SIDE + 5], 1);
});
