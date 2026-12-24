// Tests for the walker lists of a loaded game (js/render/savedTileChain.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { adoptSavedTileChain } from "../js/render/savedTileChain.js";
import { ensureTileChain } from "../js/sim/tileChain.js";

test("the walkers of a tile keep the order of the file", () => {
  const walkers = [null, { id: 1, state: 1, type: 14, gridOffset: 5, nextWalkerIdOnSameTile: 0 }, { id: 2, state: 1, type: 12, gridOffset: 5, nextWalkerIdOnSameTile: 1 }];
  const heads = new Int16Array(10);
  heads[5] = 2;
  const state = { walkers, grids: {} };
  assert.ok(adoptSavedTileChain(state, state.grids, heads));
  const chain = ensureTileChain(state);
  assert.equal(chain.gridHeads[5], 2);
  assert.equal(chain.walkers[2].nextWalkerIdOnSameTile, 1);
  assert.equal(state.grids.walkerIds, heads);
});

test("a chain in use and a file without a walker grid stay as they are", () => {
  const grids = {};
  assert.equal(adoptSavedTileChain({ walkers: [] }, grids, null), false);
  assert.equal(grids.tileChain, undefined);
  const tileChain = {};
  assert.equal(adoptSavedTileChain({ walkers: [] }, { tileChain }, new Int16Array(1)), false);
});
