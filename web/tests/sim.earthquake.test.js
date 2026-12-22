// Tests of the earthquake ground breaking (earthquake.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { earthquakeBreakTile, earthquakeTileFree } from "../js/sim/earthquake.js";
import { WalkerState } from "../js/sim/cityState.js";

const SIDE = 228;
const CELLS = SIDE * SIDE;

/**
 * A city state with blank grids, an empty walker table and no buildings.
 * @returns {Object} the state
 */
function quakeState() {
  const grids = {
    images: new Uint32Array(CELLS), terrain: new Uint32Array(CELLS), footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS), buildingIds: new Uint16Array(CELLS), random: new Uint8Array(CELLS),
    elevation: new Uint8Array(CELLS), routing: new Int8Array(CELLS), noncitizenRouting: new Int8Array(CELLS),
  };
  const walkers = [null];
  for (let i = 1; i < 30; i += 1) walkers.push({ id: i, state: WalkerState.Unused });
  return { grids, buildings: [null], walkers, mapOrigin: 0, mapWidth: 20, mapHeight: 20, currentPlayer: 0 };
}

test("a crack stops at rock, water and raised ground", () => {
  const state = quakeState();
  assert.equal(earthquakeTileFree(state, 3, 4), true);
  for (const flag of [2, 4, 512]) {
    state.grids.terrain[4 * SIDE + 3] = flag;
    assert.equal(earthquakeTileFree(state, 3, 4), false);
  }
});

test("a broken tile becomes an open fault and raises sixteen clouds with the collapse sound", () => {
  const state = quakeState();
  const sounds = [];
  state.soundEffect = (st, id) => sounds.push(id);
  state.grids.terrain[5 * SIDE + 6] = 64;
  earthquakeBreakTile(state, 6, 5);
  assert.equal(state.grids.terrain[5 * SIDE + 6], 2);
  assert.equal(state.grids.footprints[5 * SIDE + 6] & 128, 128);
  assert.equal(state.walkers.filter((w) => w && w.state === WalkerState.Alive).length, 16);
  assert.deepEqual(sounds, [17]);
});
