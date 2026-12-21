// Tests for the library part widths (monumentPlacement.js) and the pyramid entrance tables (pyramidEntranceTables.js),
// wired through the access finders of buildingAccess.js.
import { test } from "node:test";
import assert from "node:assert/strict";
import { LIBRARY_PARTS, LIBRARY_PART_WIDTHS } from "../js/sim/monumentPlacement.js";
import { libraryWorkTile, buildingSpecialEntry } from "../js/sim/buildingAccess.js";
import {
  PYRAMID_ENTRY_ENTRIES, MASTABA_ENTRY_ENTRIES, PYRAMID_LAYOUT_DIRECTIONS, pyramidEntranceMap,
} from "../js/sim/pyramidEntranceTables.js";
import { PYRAMID_PART_LAYOUTS } from "../js/sim/pyramidPlacementData.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { WalkerDirection } from "../js/sim/walkers.js";

/**
 * Builds an empty building record list with the given count.
 * @param {number} count number of records
 * @returns {Array<Object>} records with zeroed fields
 */
function records(count) {
  return Array.from({ length: count }, (_, id) => ({ id, x: 0, y: 0, subtype: 0, pyramidSizeVariant: 0, monumentStage: 0 }));
}

test("library part widths are the sizes of the 25 library parts", () => {
  assert.equal(LIBRARY_PARTS.length, 25);
  assert.equal(LIBRARY_PART_WIDTHS.length, 25);
  assert.equal(LIBRARY_PART_WIDTHS[2], 6);
  assert.equal(LIBRARY_PART_WIDTHS[3], 4);
  assert.equal(LIBRARY_PART_WIDTHS[0], 1);
  assert.ok(LIBRARY_PART_WIDTHS.every((w) => w >= 1 && w <= 6));
});

test("library work tile before stage 3 is the centre of the part, from stage 3 the root offset", () => {
  const buildings = records(26);
  buildings[5].x = 20; buildings[5].y = 30; buildings[5].subtype = 2; buildings[5].monumentStage = 1;
  // subtype 2 has width 6: centre is the anchor plus 3 in both directions.
  assert.deepEqual(libraryWorkTile(buildings, LIBRARY_PART_WIDTHS, 5), { x: 23, y: 33 });
  buildings[5].monumentStage = 3;
  buildings[3].x = 40; buildings[3].y = 50; // root = id - subtype = 3
  assert.deepEqual(libraryWorkTile(buildings, LIBRARY_PART_WIDTHS, 5), { x: 43, y: 61 });
  buildings[5].monumentStage = 1;
  assert.equal(libraryWorkTile(buildings, null, 5), null);
});

test("pyramid entry rows and layout directions match the native tables", () => {
  assert.deepEqual([...PYRAMID_ENTRY_ENTRIES], [13, 31, 57, 91, 133]);
  assert.deepEqual([...MASTABA_ENTRY_ENTRIES], [8, 19, 33]);
  assert.equal(PYRAMID_LAYOUT_DIRECTIONS.length, 5 * 144);
  assert.equal(PYRAMID_LAYOUT_DIRECTIONS[13], PYRAMID_PART_LAYOUTS[0][13][0]);
  assert.equal(PYRAMID_LAYOUT_DIRECTIONS[144 + 5], PYRAMID_PART_LAYOUTS[1][5][0]);
});

test("pyramid entrance tile is the entry part of the root, shifted by its layout direction", () => {
  const buildings = records(160);
  buildings[0].x = 60; buildings[0].y = 70; // root of a variant 0 pyramid
  const entry = buildings[13];
  Object.assign(entry, { x: 30, y: 40, subtype: 13, pyramidSizeVariant: 0 });
  const map = { ...pyramidEntranceMap({ buildings, pyramidStyle: 1, gridStart: 1000 }) };
  const direction = PYRAMID_LAYOUT_DIRECTIONS[13];
  const expected = { x: 30, y: 40 };
  if (direction === WalkerDirection.bottom) expected.x -= 1;
  else if (direction === WalkerDirection.bottomLeft) expected.y += 2;
  else if (direction === WalkerDirection.left) expected.x += 2;
  else if (direction === WalkerDirection.topLeft) expected.y -= 1;
  const got = buildingSpecialEntry(map, 0 + 0);
  assert.equal(got.x, expected.x);
  assert.equal(got.y, expected.y);
  assert.equal(got.tile, expected.y * MAP_SIDE + expected.x + 1000);
});

test("mastaba entrance uses the fixed row below its entry", () => {
  const buildings = records(40);
  buildings[0].x = 10; buildings[0].y = 10; buildings[0].pyramidSizeVariant = 1;
  Object.assign(buildings[19], { x: 14, y: 22 });
  const map = pyramidEntranceMap({ buildings, pyramidStyle: 5, gridStart: 0 });
  const got = buildingSpecialEntry(map, 0);
  assert.deepEqual([got.x, got.y], [14, 24]);
});
