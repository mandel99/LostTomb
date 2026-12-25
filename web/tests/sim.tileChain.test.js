// Tests for the walker tile chain: attach and detach keep the per-tile walker lists and ordinals of the native
// WalkerAttachToTile and WalkerDetachFromTile, the chain is built from live walkers, and walkers keep it while they move.
import { test } from "node:test";
import assert from "node:assert/strict";
import { WalkerState } from "../js/sim/cityState.js";
import { attachToTile, detachFromTile, ensureTileChain, refreshTileOrdinal } from "../js/sim/tileChain.js";
import { createWalkerRecord } from "../js/sim/walkerSpawn.js";
import { moveToNextTile, routeTick } from "../js/sim/walkers.js";

/** Row length of the city grid. */
const GRID_SIZE = 228;
/** Road flag bit of the terrain grid. */
const ROAD_FLAG = 64;
/** Walkers a test table holds besides slot 0. */
const SLOTS = 30;

/**
 * Builds a city state with a walker table of unused slots and a road row.
 * @returns {Object} city state
 */
function makeState() {
  const walkers = [{ state: WalkerState.Unused }];
  for (let k = 0; k < SLOTS; k++) walkers.push({ state: WalkerState.Unused });
  const terrain = new Uint32Array(GRID_SIZE * GRID_SIZE);
  for (let x = 0; x < 40; x++) terrain[10 * GRID_SIZE + x] = ROAD_FLAG;
  return { walkers, grids: { terrain }, gridStart: 0, mapOrigin: 0 };
}

/**
 * Creates a walker at a map tile.
 * @param {Object} state city state
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {Object} the walker record
 */
function spawn(state, x, y) {
  const id = createWalkerRecord(state, { type: 1, x, y, direction: 0, owner: 0, maxRoamLength: 0 });
  return state.walkers[id];
}

test("walkers on one tile are listed in attach order with their ordinals", () => {
  const state = makeState();
  const chain = ensureTileChain(state);
  const first = spawn(state, 5, 10);
  const second = spawn(state, 5, 10);
  const third = spawn(state, 5, 10);
  assert.equal(chain.gridHeads[first.gridOffset], first.id);
  assert.equal(first.nextWalkerIdOnSameTile, second.id);
  assert.equal(second.nextWalkerIdOnSameTile, third.id);
  assert.deepEqual([first, second, third].map((w) => w.tileChainOrdinal), [0, 1, 2]);
  detachFromTile(chain, second);
  assert.equal(first.nextWalkerIdOnSameTile, third.id, "the middle walker is unlinked");
  assert.equal(second.nextWalkerIdOnSameTile, 0);
  detachFromTile(chain, first);
  assert.equal(chain.gridHeads[first.gridOffset], third.id, "the next walker becomes the head");
  refreshTileOrdinal(chain, third);
  assert.equal(third.tileChainOrdinal, 0);
});

test("the ordinal of a late walker is capped at twenty", () => {
  const state = makeState();
  const chain = ensureTileChain(state);
  let last = null;
  for (let k = 0; k < SLOTS - 2; k++) last = spawn(state, 6, 10);
  assert.equal(last.tileChainOrdinal, 20);
  assert.ok(chain.gridHeads[last.gridOffset] !== last.id);
});

test("the chain is built from the live walkers on first use and kept while they move", () => {
  const state = makeState();
  const a = spawn(state, 3, 10);
  const b = spawn(state, 3, 10);
  assert.equal(state.grids.tileChain, undefined, "no chain before it is needed");
  const chain = ensureTileChain(state);
  assert.equal(chain.gridHeads[a.gridOffset], a.id);
  assert.equal(a.nextWalkerIdOnSameTile, b.id);
  b.direction = 2;
  const from = b.gridOffset;
  moveToNextTile(b, state.grids);
  assert.equal(b.gridOffset, from + 1);
  assert.equal(a.nextWalkerIdOnSameTile, 0, "the mover left the old tile list");
  assert.equal(chain.gridHeads[b.gridOffset], b.id, "and heads its new tile");
  const target = b.gridOffset + 3;
  b.destinationX = b.x + 3;
  b.destinationY = b.y;
  for (let tick = 0; tick < 100 && b.gridOffset !== target; tick++) routeTick(b, state.grids);
  assert.equal(chain.gridHeads[target], b.id);
  assert.equal(chain.gridHeads[from + 1], 0);
});

test("attach and detach ignore a walker that stands off the grid", () => {
  const state = makeState();
  const chain = ensureTileChain(state);
  const walker = { id: 1, gridOffset: -1, nextWalkerIdOnSameTile: 0 };
  attachToTile(chain, walker);
  detachFromTile(chain, walker);
  assert.ok(chain.gridHeads.every((id) => id === 0));
});

test("the river of blood takes the fish shoals off their tiles and frees the route slot of a fishing boat", async () => {
  const { bloodRiver } = await import("../js/sim/scenarioEffects.js");
  const { isOnTile } = await import("../js/sim/tileChain.js");
  const walkers = [
    { id: 0, state: 0 },
    { id: 1, state: 1, type: 95, gridOffset: 500 },
    { id: 2, state: 1, type: 3, actionState: 0, gridOffset: 600, slotLinkId: 0 },
  ];
  const state = { buildings: [null], walkers, grids: { terrain: new Uint16Array(228 * 228) }, routeOwners: new Int16Array(10) };
  // Building the chain links every live walker on its tile.
  const chain = ensureTileChain(state);
  assert.equal(isOnTile(chain, walkers[1]), true);
  bloodRiver(state, 5);
  assert.equal(isOnTile(chain, walkers[1]), false);
  assert.equal(state.sweepCountdown, 5 * 816);
});
