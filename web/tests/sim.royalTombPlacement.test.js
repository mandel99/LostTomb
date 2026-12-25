// Tests for the royal tomb site rule (royalTombSiteCheck in js/sim/monumentPlacement.js) and the royal tomb part
// records (js/sim/royalTombRecords.js): the special part's probe, the rock bits of the other parts, the margin, and
// the contiguous record run of a tomb.
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { MonumentTerrain, royalTombSiteCheck, royalTombTileIsAllowed } from "../js/sim/monumentPlacement.js";
import { royalTombRecordIds, writeRoyalTombRecords } from "../js/sim/royalTombRecords.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** Rock bits of a royal tomb tile: rock and monument rock together. */
const ROCK = MonumentTerrain.rock | MonumentTerrain.monumentRock;

/**
 * Terrain grid with every tile free.
 * @returns {{terrain: Uint32Array}} grid object
 */
function freeGrid() {
  return { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE) };
}

/**
 * Sets the terrain word of one tile.
 * @param {{terrain: Uint32Array}} grid grid object
 * @param {number} x column
 * @param {number} y row
 * @param {number} bits terrain word
 * @returns {void}
 */
function setTile(grid, x, y, bits) {
  grid.terrain[gridIndex(x, y)] = bits;
}

/** Two-part tomb: a 2 by 2 rock base (part 0) and a single special tile two columns to its right (part 1). */
const PARTS = Object.freeze([
  Object.freeze({ dx: 0, dy: 0, size: 2 }),
  Object.freeze({ dx: 2, dy: 0, size: 1 }),
]);

/**
 * Builds the rock base the non-special part needs.
 * @param {{terrain: Uint32Array}} grid grid object
 * @param {number} x anchor column
 * @param {number} y anchor row
 * @returns {void}
 */
function rockBase(grid, x, y) {
  for (let r = 0; r < 2; r++) for (let c = 0; c < 2; c++) setTile(grid, x + c, y + r, ROCK);
}

test("the special tile needs no blocking bit, the other parts need the rock bits", () => {
  assert.equal(royalTombTileIsAllowed(0, 1, 1), true);
  assert.equal(royalTombTileIsAllowed(ROCK, 1, 1), false);
  assert.equal(royalTombTileIsAllowed(ROCK, 0, 1), true);
  assert.equal(royalTombTileIsAllowed(0, 0, 1), false);
});

test("a tomb on rock with a free special tile is placeable", () => {
  const grid = freeGrid();
  rockBase(grid, 50, 50);
  assert.deepEqual(royalTombSiteCheck(grid, PARTS, 1, 50, 50), { ok: true, reason: null });
});

test("a tomb is refused when its special tile is blocked", () => {
  const grid = freeGrid();
  rockBase(grid, 50, 50);
  setTile(grid, 52, 50, MonumentTerrain.tree);
  assert.equal(royalTombSiteCheck(grid, PARTS, 1, 50, 50).ok, false);
});

test("the special part passes when a neighbour of its anchor is free", () => {
  const grid = freeGrid();
  rockBase(grid, 50, 50);
  setTile(grid, 52, 49, MonumentTerrain.tree);
  setTile(grid, 52, 51, MonumentTerrain.tree);
  setTile(grid, 51, 50, ROCK);
  assert.equal(royalTombSiteCheck(grid, PARTS, 1, 50, 50).ok, true);
});

test("the special part fails when every anchor neighbour is blocked", () => {
  const grid = freeGrid();
  rockBase(grid, 50, 50);
  setTile(grid, 52, 50, 0);
  for (const [x, y] of [[52, 49], [52, 51], [51, 50], [53, 50]]) setTile(grid, x, y, MonumentTerrain.tree);
  assert.deepEqual(royalTombSiteCheck(grid, PARTS, 1, 50, 50), { ok: false, reason: "terrain" });
});

test("a non-special part without rock is refused", () => {
  const grid = freeGrid();
  assert.deepEqual(royalTombSiteCheck(grid, PARTS, 1, 50, 50), { ok: false, reason: "terrain" });
});

test("a tomb reaching into the map margin is refused as outside the map", () => {
  const grid = freeGrid();
  for (let r = 0; r < 2; r++) for (let c = 0; c < 2; c++) setTile(grid, 1 + c, 50 + r, ROCK);
  assert.deepEqual(royalTombSiteCheck(grid, PARTS, 1, 1, 50), { ok: false, reason: "outside-map" });
});

test("a tomb with no parts is placeable", () => {
  assert.deepEqual(royalTombSiteCheck(freeGrid(), [], 0, 50, 50), { ok: true, reason: null });
});

test("royal tomb record ids take a contiguous free run and refuse a used record", () => {
  const state = { buildings: Array.from({ length: 300 }, (_, id) => ({ id, state: BuildingState.Unused })) };
  assert.equal(royalTombRecordIds(state, 5, 167).length, 167);
  state.buildings[20].state = BuildingState.InUse;
  assert.equal(royalTombRecordIds(state, 5, 167), null);
});

test("writing tomb records stores each part's size, subtype, tile and default stage data", () => {
  const state = { buildings: Array.from({ length: 10 }, (_, id) => ({ id, state: BuildingState.Unused })), gridStart: 0 };
  const ids = royalTombRecordIds(state, 1, 2);
  const parts = [
    { size: 2, tiles: [{ x: 50, y: 50 }, { x: 51, y: 50 }, { x: 50, y: 51 }, { x: 51, y: 51 }] },
    { size: 1, tiles: [{ x: 52, y: 50 }], chamberKind: 3 },
  ];
  writeRoyalTombRecords(state, BuildingType.MediumRoyalTomb, ids, parts, 1);
  const root = state.buildings[1];
  assert.equal(root.state, BuildingState.Created, "a new record keeps the created state until the lifecycle step");
  assert.equal(root.buildingType, BuildingType.MediumRoyalTomb);
  assert.equal(root.subtype, 0);
  assert.equal(root.size, 2);
  assert.equal(root.royalTombProgress, 1);
  assert.equal(root.tombCanTakeWorkers, 1);
  assert.equal(root.royalTombNeighbourOffsets.length, 6);
  assert.equal(root.royalTombRemainingWork.length, 3);
  assert.equal(state.buildings[2].royalTombProgress, 0);
  assert.equal(state.buildings[2].tombCanTakeWorkers, 0);
  assert.equal(state.buildings[2].subtype, 1);
  assert.equal(state.buildings[2].royalTombChamberKind, 3);
});
