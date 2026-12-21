// Tests for the relocation of a walker turned away from a full ferry queue (js/sim/ferry.js): the nearest free land
// tile, the progress on it and the fallback action by walker type (native TerrainCheckLive Relocate).
import { test } from "node:test";
import assert from "node:assert/strict";
import { relocateTurnedAwayWalker, FerryFallback } from "../js/sim/ferry.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/**
 * Builds a city state whose land routing blocks the start tile and leaves its neighbour free.
 * @param {number} walkerType walker type of the walker to relocate
 * @returns {Object} state with grids, walkers and a walker at tile (20, 10)
 */
function relocationState(walkerType) {
  const size = MAP_SIDE * MAP_SIDE;
  const citizenRouting = new Int8Array(size).fill(-1);
  citizenRouting[gridIndex(20, 10)] = 1;
  citizenRouting[gridIndex(21, 10)] = 0;
  return {
    gridStart: 0,
    grids: { citizenRouting, buildingIds: new Uint16Array(size), terrain: new Uint32Array(size) },
    walkers: [null, {
      state: 1, type: walkerType, actionState: 3, x: 20, y: 10, gridOffset: gridIndex(20, 10), progressOnTile: 0,
    }],
  };
}

test("a turned-away walker moves to the nearest free land tile with progress 15", () => {
  const state = relocationState(5);
  relocateTurnedAwayWalker(state, 1);
  const walker = state.walkers[1];
  assert.equal(walker.x, 21);
  assert.equal(walker.y, 10);
  assert.equal(walker.gridOffset, gridIndex(21, 10));
  assert.equal(walker.progressOnTile, 15);
});

test("a walker type with the fallback action state 8 takes that state after relocation", () => {
  const state = relocationState(4);
  relocateTurnedAwayWalker(state, 1);
  assert.equal(state.walkers[1].actionState, 8);
  assert.equal(state.walkers[1].state, 1);
});

test("a walker type with the dead fallback dies after relocation", () => {
  const state = relocationState(11);
  relocateTurnedAwayWalker(state, 1);
  assert.equal(state.walkers[1].state, 2);
  assert.equal(FerryFallback.dead, 1);
});

test("a walker type without a fallback keeps its action state", () => {
  const state = relocationState(5);
  state.walkers[1].actionState = 3;
  relocateTurnedAwayWalker(state, 1);
  assert.equal(state.walkers[1].actionState, 3);
});
