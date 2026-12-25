// Tests for the routing refresh after a destruction (js/sim/destruction.js refreshRouting): the citizen and the
// noncitizen routing grid are built again over the whole map, the wall grid is left alone.
import { test } from "node:test";
import assert from "node:assert/strict";
import { createFireHooks } from "../js/sim/destruction.js";
import { destroyWithRouting } from "../js/sim/godCurses.js";
import { buildCitizenRouting, buildNoncitizenRouting, buildWallRouting } from "../js/sim/routingGrids.js";

const SIZE = 228;
/** Terrain bits of a rock tile and of a building tile. */
const ROCK = 2;
const BUILDING = 8;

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
    grids.terrain[index] = BUILDING;
    grids.buildingIds[index] = 1;
  }
  return { grids, buildings, mapOrigin: 0, mapWidth: SIZE, mapHeight: SIZE, highestBuildingId: 1, city: {} };
}

test("the refresh after a destruction rebuilds the citizen and the noncitizen grid of the whole map", () => {
  const state = makeCity();
  state.fireHooks = createFireHooks();
  buildCitizenRouting(state);
  buildNoncitizenRouting(state);
  buildWallRouting(state);
  const walls = state.grids.wallRouting;
  const wallCells = walls.slice();
  const own = 5 * SIZE + 5;
  const far = 200 * SIZE + 200;
  const blockedCitizen = state.grids.citizenRouting[own];
  const blockedNoncitizen = state.grids.noncitizenRouting[own];
  const openCitizen = state.grids.citizenRouting[far];
  const openNoncitizen = state.grids.noncitizenRouting[far];
  assert.notEqual(blockedCitizen, openCitizen);
  assert.notEqual(blockedNoncitizen, openNoncitizen);
  // A tile far from the destroyed building changes without a routing update: only a whole-map rebuild reaches it.
  state.grids.terrain[far] = ROCK;
  state.fireHooks.clearBuildingTiles(state, 1, 5, 5);
  // Clearing the tiles alone leaves the routes as they were.
  assert.equal(state.grids.citizenRouting[own], blockedCitizen);
  state.fireHooks.refreshRouting(state);
  assert.equal(state.grids.citizenRouting[own], openCitizen);
  assert.equal(state.grids.noncitizenRouting[own], openNoncitizen);
  assert.notEqual(state.grids.citizenRouting[far], openCitizen);
  assert.notEqual(state.grids.noncitizenRouting[far], openNoncitizen);
  assert.equal(state.grids.wallRouting, walls);
  assert.deepEqual(state.grids.wallRouting, wallCells);
  assert.equal("routingDirty" in state, false);
});

test("a curse that destroys one building refreshes the routes one tile around the ruin's first tile only", () => {
  const state = makeCity();
  const record = state.buildings[1];
  Object.assign(record, { size: 3, houseSize: 0, housePopulation: 0, subtype: 0, prevPartBuildingId: 0, nextPartBuildingId: 0 });
  for (let dy = 0; dy < 3; dy += 1) {
    for (let dx = 0; dx < 3; dx += 1) {
      const index = (5 + dy) * SIZE + 5 + dx;
      state.grids.terrain[index] = BUILDING;
      state.grids.buildingIds[index] = 1;
    }
  }
  state.fireHooks = createFireHooks();
  buildCitizenRouting(state);
  buildNoncitizenRouting(state);
  buildWallRouting(state);
  const walls = state.grids.wallRouting;
  /** A tile inside the refreshed square and outside the building. */
  const near = 4 * SIZE + 4;
  /** The far corner of the building, outside the refreshed square. */
  const corner = 7 * SIZE + 7;
  const far = 200 * SIZE + 200;
  const open = state.grids.citizenRouting[far];
  const standing = state.grids.noncitizenRouting[corner];
  state.grids.terrain[near] = ROCK;
  state.grids.terrain[far] = ROCK;
  destroyWithRouting(state, 1);
  // The record is a one-tile ruin now, and the square is taken from it.
  assert.equal(record.size, 1);
  assert.notEqual(state.grids.citizenRouting[near], open);
  assert.notEqual(state.grids.noncitizenRouting[5 * SIZE + 5], standing);
  // The corner of the old building and a far tile keep their routes: the curse rebuilds no whole map.
  assert.equal(state.grids.noncitizenRouting[corner], standing);
  assert.equal(state.grids.citizenRouting[far], open);
  assert.equal(state.grids.wallRouting, walls);
});

test("the refresh does nothing for a grid that is not built yet", () => {
  const state = makeCity();
  state.fireHooks = createFireHooks();
  state.fireHooks.refreshRouting(state);
  assert.equal(state.grids.citizenRouting, undefined);
  assert.equal(state.grids.noncitizenRouting, undefined);
  assert.equal(state.grids.wallRouting, undefined);
});
