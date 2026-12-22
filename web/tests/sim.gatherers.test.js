import test from "node:test";
import assert from "node:assert/strict";
import { findTerrainTarget } from "../js/sim/walkerTypes/gatherers.js";

/** Builds a state with open citizen routing and one grown tree. */
function forest() {
  const cells = 228 * 228;
  const grids = { terrain: new Uint32Array(cells), citizenRouting: new Int8Array(cells), variation: new Uint8Array(cells),
    walkerIds: new Uint16Array(cells) };
  const tree = 100 * 228 + 102;
  grids.terrain[tree] = 1;
  grids.variation[tree] = 255;
  return { grids, walkers: [null], treesFound: true, reedsFound: true };
}

test("a lumberjack finds the grown tree it can reach", () => {
  assert.deepEqual(findTerrainTarget(forest(), 100, 100, 1), { x: 102, y: 100 });
});

test("a tree that is still growing is no target and clears the found flag", () => {
  const state = forest();
  state.grids.variation[100 * 228 + 102] = 200;
  assert.equal(findTerrainTarget(state, 100, 100, 1), null);
  assert.equal(state.treesFound, false);
});

test("a reed tile needs marsh on all eight neighbours", () => {
  const state = forest();
  const centre = 50 * 228 + 120;
  for (const step of [0, -229, -228, -227, -1, 1, 227, 228, 229]) state.grids.terrain[centre + step] = 262144;
  state.grids.variation[centre] = 255;
  state.grids.variation[centre + 1] = 255;
  assert.deepEqual(findTerrainTarget(state, 120, 55, 262144), { x: 120, y: 50 });
});
