// Tests for the flood depth grid (js/sim/floodDepth.js), its use by the free water search (js/sim/shipWaterLine.js), the
// transport ship's flood move and boat state (js/sim/warships.js) and the legion march of the members (js/sim/legionRoute.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { buildFloodDepth, refreshFloodDepthAround, ROUTE_BLOCKED, ROUTE_NOT_WATER, ROUTE_OUTER_RING } from "../js/sim/floodDepth.js";
import { waterFindFreeTile } from "../js/sim/shipWaterLine.js";
import { legionMoveTo } from "../js/sim/legionRoute.js";
import { updateFloodTile } from "../js/sim/flood.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/** Water flag of a sea tile (TerrainFlags.h). */
const WATER = 4;

/**
 * Builds a city state with an empty map: no water, no walkers.
 * @returns {Object} the state
 */
function makeState() {
  const cells = MAP_SIDE * MAP_SIDE;
  return {
    grids: { terrain: new Int32Array(cells), buildingIds: new Int32Array(cells), citizenRouting: new Int8Array(cells) },
    walkers: [null],
    buildings: [null],
    formations: [null],
    flood: { hooks: {} },
  };
}

/**
 * Paints a rectangle of water onto the terrain grid.
 * @param {Object} state city state
 * @param {number} x1 first column
 * @param {number} y1 first row
 * @param {number} x2 last column
 * @param {number} y2 last row
 * @returns {void}
 */
function paintWater(state, x1, y1, x2, y2) {
  for (let y = y1; y <= y2; y += 1) {
    for (let x = x1; x <= x2; x += 1) state.grids.terrain[gridIndex(x, y)] |= WATER;
  }
}

test("buildFloodDepth marks land, coastal water and interior water with the native routing values", () => {
  const state = makeState();
  paintWater(state, 50, 50, 52, 52);
  const depth = buildFloodDepth(state);
  assert.equal(depth, state.grids.floodDepth);
  assert.equal(depth[gridIndex(10, 10)], ROUTE_NOT_WATER);
  assert.equal(depth[gridIndex(50, 50)], ROUTE_BLOCKED);
  assert.equal(depth[gridIndex(51, 51)], 0);
});

test("refreshFloodDepthAround follows a tile that drains", () => {
  const state = makeState();
  paintWater(state, 50, 50, 52, 52);
  buildFloodDepth(state);
  state.grids.terrain[gridIndex(51, 51)] &= ~WATER;
  refreshFloodDepthAround(state, 51, 51);
  assert.equal(state.grids.floodDepth[gridIndex(51, 51)], ROUTE_NOT_WATER);
  assert.equal(state.grids.floodDepth[gridIndex(50, 50)], ROUTE_BLOCKED);
});

test("updateFloodTile refreshes the flood depth grid when a tile floods", () => {
  const state = makeState();
  buildFloodDepth(state);
  const tile = { gridOffset: gridIndex(60, 60), x: 60, y: 60, depth: 1, isFloodplain: true };
  updateFloodTile(state, tile, true);
  assert.equal(state.grids.floodDepth[gridIndex(60, 60)], ROUTE_BLOCKED);
  updateFloodTile(state, tile, false);
  assert.equal(state.grids.floodDepth[gridIndex(60, 60)], ROUTE_NOT_WATER);
});

test("waterFindFreeTile searches the flood depth grid when it exists", () => {
  const state = makeState();
  state.grids.floodDepth = new Int8Array(MAP_SIDE * MAP_SIDE).fill(ROUTE_NOT_WATER);
  state.grids.floodDepth[gridIndex(20, 20)] = 0;
  assert.deepEqual(waterFindFreeTile(state, 5, 5), { x: 20, y: 20 });
  state.walkers.push({ x: 20, y: 20 });
  assert.notDeepEqual(waterFindFreeTile(state, 5, 5), { x: 20, y: 20 });
});

test("legionMoveTo sends the eligible members on the march and leaves a fighting one", () => {
  const state = makeState();
  state.walkers.push({ x: 5, y: 5, actionState: 0 });
  state.walkers.push({ x: 5, y: 5, actionState: 5, alternativeLocationIndex: 3 });
  state.walkers.push({ x: 6, y: 5, actionState: 0, alternativeLocationIndex: 2 });
  state.formations.push({ x: 5, y: 5, orderX: 0, orderY: 0, isAtFort: 1, shipWalkerId: 0, standardWalkerId: 1,
    cursedBySeth: 0, memberIds: [1, 2, 3], monthsLowMorale: 0, monthsVeryLowMorale: 0, morale: 50 });
  assert.equal(legionMoveTo(state, 9, 9, 1, 0), 1);
  assert.equal(state.walkers[1].actionState, 11);
  assert.equal(state.walkers[2].actionState, 5);
  assert.equal(state.walkers[3].actionState, 11);
  assert.equal(state.walkers[3].alternativeLocationIndex, 0);
});

test("legionMoveTo with quiet set only sets the formation order", () => {
  const state = makeState();
  state.walkers.push({ x: 5, y: 5, actionState: 0 });
  state.formations.push({ x: 5, y: 5, orderX: 0, orderY: 0, isAtFort: 1, shipWalkerId: 0, standardWalkerId: 1,
    cursedBySeth: 0, memberIds: [1], monthsLowMorale: 0, monthsVeryLowMorale: 0, morale: 50 });
  assert.equal(legionMoveTo(state, 9, 9, 1, 1), 1);
  assert.equal(state.walkers[1].actionState, 0);
});

test("a water tile on the outer ring of the map is coastal only when a cell beside it holds no water, on the map or past it", () => {
  /** Terrain flag of a cell outside the map (TerrainFlags.h). */
  const OUTSIDE_MAP = 524288;
  const state = makeState();
  state.gridStart = gridIndex(10, 10);
  state.mapWidth = 20;
  state.mapHeight = 20;
  // Water over the whole map and two cells past it on every side, as the border cells of a saved game hold it.
  paintWater(state, 8, 8, 31, 31);
  buildFloodDepth(state);
  const depth = state.grids.floodDepth;
  assert.equal(depth[gridIndex(10, 15)], ROUTE_OUTER_RING, "the west ring tile has water on every side");
  assert.equal(depth[gridIndex(11, 15)], 0);
  assert.equal(depth[gridIndex(9, 15)], ROUTE_BLOCKED, "a cell past the map is never written");
  // Land past the east edge makes the ring tile there coastal.
  for (let y = 8; y <= 31; y += 1) state.grids.terrain[gridIndex(30, y)] = 0;
  buildFloodDepth(state);
  assert.equal(state.grids.floodDepth[gridIndex(29, 15)], ROUTE_BLOCKED);
  assert.equal(state.grids.floodDepth[gridIndex(28, 15)], 0, "the tile beside a coastal ring tile has water on every side");
  // A water tile that carries the outside-map flag is closed whatever lies around it.
  state.grids.terrain[gridIndex(20, 20)] |= OUTSIDE_MAP;
  buildFloodDepth(state);
  assert.equal(state.grids.floodDepth[gridIndex(20, 20)], ROUTE_BLOCKED);
  assert.equal(state.grids.floodDepth[gridIndex(21, 20)], 0, "the flag does not make the tile land for its neighbours");
});
