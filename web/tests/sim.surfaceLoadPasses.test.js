import test from "node:test";
import assert from "node:assert/strict";
import { attachSurfaceBounds, diamondRows, inSurfaceDiamond } from "../js/sim/surfaceBounds.js";
import { markerFacing, plazaSquareFits, refreshRubbleImages } from "../js/sim/surfaceLoadPasses.js";
import { shrubsToTrees } from "../js/sim/savedGameImages.js";

const SIDE = 228;

/** Builds blank city grids with surface bounds for a map of the given size at the grid start. */
function makeGrids(width, height, gridStart) {
  const grids = {
    images: new Uint32Array(SIDE * SIDE), terrain: new Uint32Array(SIDE * SIDE), footprints: new Uint8Array(SIDE * SIDE),
    edges: new Uint8Array(SIDE * SIDE), buildingIds: new Uint16Array(SIDE * SIDE), random: new Uint8Array(SIDE * SIDE),
  };
  attachSurfaceBounds(grids, { mapWidth: width, mapHeight: height, gridStart });
  return grids;
}

test("diamondRows lists one row per map row and counts the inside tiles", () => {
  const rows = diamondRows(112, 112);
  assert.equal(rows.reduce((sum, row) => sum + row.count, 0), 6384);
});

test("marker facing follows the map edge", () => {
  assert.equal(markerFacing(0, 5, 44, 44), 2);
  assert.equal(markerFacing(43, 5, 44, 44), 6);
  assert.equal(markerFacing(5, 0, 44, 44), 0);
  assert.equal(markerFacing(5, 43, 44, 44), 4);
  assert.equal(markerFacing(5, 5, 44, 44), -1);
});

test("a plaza square needs three bare fixed-image road tiles", () => {
  const grids = makeGrids(112, 112, 13282);
  const at = 13282 + 60 * SIDE + 60;
  for (const delta of [1, SIDE, SIDE + 1]) {
    grids.terrain[at + delta] = 64;
    grids.footprints[at + delta] = 128;
  }
  assert.equal(plazaSquareFits(grids, at), true);
  grids.images[at + 1] = 5;
  assert.equal(plazaSquareFits(grids, at), false);
});

test("shrub tiles of the diamond become trees and outside tiles stay", () => {
  const grids = makeGrids(112, 112, 13282);
  const inside = 13282 + 56 * SIDE + 56;
  grids.terrain[inside] = 16;
  grids.terrain[0] = 16;
  shrubsToTrees(grids);
  assert.equal(grids.terrain[inside], 1);
  assert.equal(grids.terrain[0], 16);
});

test("rubble tiles take a rubble group image only inside the diamond", () => {
  const grids = makeGrids(112, 112, 13282);
  const context = { imageTags: [{ group: 531, image: 100 }], runtimeImages: [] };
  const inside = 13282 + 56 * SIDE + 56;
  grids.terrain[inside] = 4096;
  grids.terrain[0] = 4096;
  refreshRubbleImages(grids, context);
  assert.equal(inSurfaceDiamond(grids, 56 + 13282 % SIDE, 56 + Math.floor(13282 / SIDE)), true);
  assert.equal(grids.images[0], 0);
});
