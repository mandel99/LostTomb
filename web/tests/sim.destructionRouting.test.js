// Tests for the routing refresh after a destruction (js/sim/destruction.js refreshRouting): the destroyed tile area is
// recorded and the citizen routing grid is rebuilt around it.
import { test } from "node:test";
import assert from "node:assert/strict";
import { createFireHooks } from "../js/sim/destruction.js";
import { buildCitizenRouting } from "../js/sim/routingGrids.js";

const SIZE = 228;

/**
 * Builds a city with terrain, building ids and images grids, one building of size 2 at (5, 5).
 * @returns {Object} city state
 */
function makeCity() {
  const grids = {
    terrain: new Uint32Array(SIZE * SIZE), buildingIds: new Uint16Array(SIZE * SIZE),
    images: new Int32Array(SIZE * SIZE), footprints: new Uint8Array(SIZE * SIZE),
    edges: new Uint8Array(SIZE * SIZE), random: new Uint8Array(SIZE * SIZE),
  };
  const buildings = [null, { id: 1, state: 1, buildingType: 0, x: 5, y: 5, size: 2, gridOffset: 5 * SIZE + 5 }];
  for (const [dx, dy] of [[0, 0], [1, 0], [0, 1], [1, 1]]) {
    const index = (5 + dy) * SIZE + 5 + dx;
    grids.terrain[index] = 8;
    grids.buildingIds[index] = 1;
  }
  return { grids, buildings, mapOrigin: 0, mapWidth: SIZE, mapHeight: SIZE, highestBuildingId: 1, city: {} };
}

test("clearing a building records its rectangle and the refresh consumes it", () => {
  const state = makeCity();
  state.fireHooks = createFireHooks();
  state.fireHooks.clearBuildingTiles(state, 1, 5, 5);
  assert.deepEqual(state.routingDirty, { x1: 5, y1: 5, x2: 6, y2: 6 });
  buildCitizenRouting(state);
  state.fireHooks.refreshRouting(state);
  assert.equal(state.routingDirty, null);
  assert.equal(state.grids.citizenRouting.length, SIZE * SIZE);
});

test("refresh without destroyed tiles does nothing", () => {
  const state = makeCity();
  state.fireHooks = createFireHooks();
  state.fireHooks.refreshRouting(state);
  assert.equal(state.routingDirty, undefined);
});
