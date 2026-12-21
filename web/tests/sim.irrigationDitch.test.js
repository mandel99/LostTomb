// Tests of the irrigation ditch pass (js/sim/irrigationDitchImages.js, native MapRefreshCanals) and of the ferry
// landing preview order (js/sim/construction.js canPlace, native existing landing before the footprint test).
import { test } from "node:test";
import assert from "node:assert/strict";
import { refreshIrrigationDitches } from "../js/sim/irrigationDitchImages.js";
import { DITCH_RECORDS, DITCH_FLOOD_RECORDS } from "../js/sim/ditchMatchTables.js";
import { canPlace, placeBuilding } from "../js/sim/construction.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const WALL = 16384;
const BUILDING = 8;

/**
 * Builds empty city grids with the given terrain flags.
 * @param {Array<[number, number, number]>} tiles [x, y, flags] entries
 * @returns {Object} grids with terrain, images, footprints, edges and buildingIds
 */
function makeGrids(tiles) {
  const size = MAP_SIDE * MAP_SIDE;
  const grids = {
    terrain: new Uint32Array(size), images: new Uint32Array(size), footprints: new Uint8Array(size).fill(255),
    edges: new Uint8Array(size), buildingIds: new Uint16Array(size),
  };
  for (const [x, y, flags] of tiles) grids.terrain[gridIndex(x, y)] = flags;
  return grids;
}

test("ditch table sizes match the native wall tables", () => {
  assert.equal(DITCH_RECORDS.length, 48);
  assert.equal(DITCH_FLOOD_RECORDS.length, 15);
});

test("a wall tile with a building is not re-imaged", () => {
  const grids = makeGrids([[5, 5, WALL | BUILDING]]);
  grids.images[gridIndex(5, 5)] = 77;
  refreshIrrigationDitches(grids, null);
  assert.equal(grids.images[gridIndex(5, 5)], 77);
  assert.equal(grids.edges[gridIndex(5, 5)], 0);
});

test("a free wall tile is re-imaged and marked for drawing without a sprite group", () => {
  const grids = makeGrids([[5, 5, WALL]]);
  refreshIrrigationDitches(grids, null);
  assert.equal(grids.images[gridIndex(5, 5)], 0);
  assert.notEqual(grids.edges[gridIndex(5, 5)] & 64, 0);
  assert.equal(grids.footprints[gridIndex(5, 5)], 240);
});

test("a ferry landing already waiting under the cursor is an accepted preview", () => {
  const grids = makeGrids([]);
  const state = { buildings: [null, { id: 1, buildingType: BuildingType.FerryLanding, linkedFerryBuildingId: -1,
    state: BuildingState.InUse, x: 10, y: 10 }] };
  grids.buildingIds[gridIndex(10, 10)] = 1;
  assert.equal(canPlace(grids, BuildingType.FerryLanding, 10, 10, state).ok, true);
  const placed = placeBuilding(grids, state, BuildingType.FerryLanding, 10, 10, {});
  assert.equal(placed.ok, false);
  assert.equal(placed.id, 0);
});
