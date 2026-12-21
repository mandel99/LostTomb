// Tests for the mausoleum part table and its placement (js/sim/mausoleumParts.js and the monument definition in
// js/sim/monumentPlacement.js): the 116 parts, the per-view and per-orientation description, the footprint, the site
// check with the city orientation, and the 240-block stone of the site.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  MAUSOLEUM_PART_COUNT, MAUSOLEUM_PART_ROWS, MAUSOLEUM_STONE, MausoleumView, mausoleumPartDescribe, mausoleumParts,
} from "../js/sim/mausoleumParts.js";
import {
  monumentFootprint, checkMonumentSite, registerMonumentSite, isMonumentPlacementType,
} from "../js/sim/monumentPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MonumentKind } from "../js/sim/monuments.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const ANCHOR_X = 40;
const ANCHOR_Y = 40;

/** Grid object with every tile free of terrain bits. */
function freeGrids() {
  return { terrain: new Array(CELLS).fill(0) };
}

test("mausoleum table has 116 parts and the top view keeps its rows", () => {
  assert.equal(MAUSOLEUM_PART_ROWS.length, MAUSOLEUM_PART_COUNT);
  const first = mausoleumPartDescribe(0, MausoleumView.top, MausoleumView.top);
  assert.deepEqual(first, { dx: 2, dy: 2, size: 4, kind: 0 });
  const last = mausoleumPartDescribe(115, MausoleumView.top, MausoleumView.top);
  assert.deepEqual(last, { dx: 21, dy: 7, size: 1, kind: 65543 });
});

test("front orientation reflects the part in the box for the bottom and right views", () => {
  // Box is 22 wide and 8 deep: a 4-square at (2, 2) reflects to (22 - 2 - 4, 8 - 2 - 4) = (16, 2).
  assert.deepEqual(mausoleumPartDescribe(0, MausoleumView.bottom, MausoleumView.bottom), { dx: 16, dy: 2, size: 4, kind: 0 });
  assert.deepEqual(mausoleumPartDescribe(0, MausoleumView.right, MausoleumView.top), { dx: 16, dy: 2, size: 4, kind: 0 });
  assert.deepEqual(mausoleumPartDescribe(0, MausoleumView.left, MausoleumView.top), { dx: 2, dy: 2, size: 4, kind: 0 });
});

test("side orientation swaps the offsets and reflects for the bottom and left views", () => {
  // Part 1 is (6, 2) size 4: swapped to (2, 6); for the left view it reflects to (22 - 6 - 4, 8 - 2 - 4) = (12, 2), then swaps.
  assert.deepEqual(mausoleumPartDescribe(1, MausoleumView.top, MausoleumView.right), { dx: 2, dy: 6, size: 4, kind: 1 });
  assert.deepEqual(mausoleumPartDescribe(1, MausoleumView.left, MausoleumView.right), { dx: 2, dy: 12, size: 4, kind: 1 });
});

test("mausoleumParts describes every part in native order", () => {
  const parts = mausoleumParts(MausoleumView.top, MausoleumView.top);
  assert.equal(parts.length, MAUSOLEUM_PART_COUNT);
  assert.deepEqual(parts[4], { dx: 0, dy: 0, size: 1, kind: 65540 });
});

test("mausoleum footprint follows the orientation and covers 116 parts", () => {
  assert.ok(isMonumentPlacementType(BuildingType.Mausoleum));
  const top = monumentFootprint(BuildingType.Mausoleum, ANCHOR_X, ANCHOR_Y, MausoleumView.top);
  const side = monumentFootprint(BuildingType.Mausoleum, ANCHOR_X, ANCHOR_Y, MausoleumView.right);
  assert.equal(top.length, MAUSOLEUM_PART_COUNT);
  assert.equal(side.length, MAUSOLEUM_PART_COUNT);
  assert.deepEqual(top[0].tiles[0], { x: ANCHOR_X + 2, y: ANCHOR_Y + 2 });
  assert.deepEqual(side[1].tiles[0], { x: ANCHOR_X + 2, y: ANCHOR_Y + 6 });
});

test("mausoleum site is free on clear ground and blocked by a blocking tile", () => {
  const grids = freeGrids();
  assert.equal(checkMonumentSite(grids, BuildingType.Mausoleum, ANCHOR_X, ANCHOR_Y, MausoleumView.top).ok, true);
  const footprint = monumentFootprint(BuildingType.Mausoleum, ANCHOR_X, ANCHOR_Y, MausoleumView.top);
  const tile = footprint[0].tiles[0];
  grids.terrain[tile.y * MAP_SIDE + tile.x] = 2;
  const blocked = checkMonumentSite(grids, BuildingType.Mausoleum, ANCHOR_X, ANCHOR_Y, MausoleumView.top);
  assert.deepEqual(blocked, { ok: false, reason: "terrain" });
});

test("mausoleum site registers with 240 blocks of stone", () => {
  const state = { monumentSites: [] };
  const site = registerMonumentSite(state, BuildingType.Mausoleum, 7);
  assert.equal(MAUSOLEUM_STONE, 240);
  assert.equal(site.kind, MonumentKind.mausoleum);
  assert.equal(site.stoneNeeded, 240);
  assert.equal(state.monumentSites.length, 1);
});
