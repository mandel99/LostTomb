/** Tests of the water bridges (sim/waterBridges.js): the span probe, the piece bytes, the cost and the preview. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { placeWaterBridge, probeWaterSpan, bridgePreview } from "../js/sim/waterBridges.js";
import { ROUTE_BLOCKED, ROUTE_UNDER_BRIDGE, buildFloodDepth } from "../js/sim/floodDepth.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const WATER = 4;
const ROAD = 64;

/**
 * Builds grids with water over the given inclusive rectangle.
 * @param {number} x1 left column
 * @param {number} y1 top row
 * @param {number} x2 right column
 * @param {number} y2 bottom row
 * @returns {Object} grids with terrain, buildingIds and a tile direction grid
 */
function channelGrids(x1, y1, x2, y2) {
  const terrain = new Uint32Array(CELLS);
  for (let y = y1; y <= y2; y++) for (let x = x1; x <= x2; x++) terrain[gridIndex(x, y)] = WATER;
  return { terrain, buildingIds: new Int16Array(CELLS), images: new Uint32Array(CELLS) };
}

/**
 * Lists the tile values of a column segment.
 * @param {Object} grids grids holding tileDirection
 * @param {number} x column
 * @param {number} y1 first row
 * @param {number} y2 last row
 * @returns {number[]} the piece bytes top to bottom
 */
function pieces(grids, x, y1, y2) {
  const out = [];
  for (let y = y1; y <= y2; y++) out.push(grids.tileDirection[gridIndex(x, y)]);
  return out;
}

test("probe finds a five-tile span down a water channel", () => {
  const grids = channelGrids(49, 50, 51, 54);
  const span = probeWaterSpan(grids, 50, 50);
  assert.equal(span.length, 5);
  assert.equal(span.tileStep, MAP_SIDE);
  assert.equal(span.end, gridIndex(50, 54));
});

test("probe refuses a pointer tile that is not water", () => {
  const grids = channelGrids(49, 50, 51, 54);
  assert.equal(probeWaterSpan(grids, 10, 10).end, 0);
});

test("low bridge writes its piece bytes and charges length times cost", () => {
  const grids = channelGrids(49, 50, 51, 54);
  const state = { city: { treasury: 1000 } };
  const result = placeWaterBridge(grids, state, BuildingType.SmallBridge, 50, 50, { [BuildingType.SmallBridge]: { cost: 10 } });
  assert.deepEqual(result, { placed: true, length: 5, cost: 50 });
  assert.equal(state.city.treasury, 950);
  assert.deepEqual(pieces(grids, 50, 50, 54), [6, 5, 5, 5, 4]);
  assert.equal(grids.terrain[gridIndex(50, 52)] & ROAD, ROAD);
});

test("large bridge needs five tiles and writes ship pieces", () => {
  const short = channelGrids(49, 50, 51, 52);
  const refused = placeWaterBridge(short, { city: { treasury: 500 } }, BuildingType.LargeBridge, 50, 50, {});
  assert.equal(refused.placed, false);
  assert.equal(refused.cost, 0);
  const lowOnly = placeWaterBridge(short, { city: { treasury: 500 } }, BuildingType.SmallBridge, 50, 50, { [BuildingType.SmallBridge]: { cost: 10 } });
  assert.equal(lowOnly.length, 3);
  assert.deepEqual(pieces(short, 50, 50, 52), [6, 5, 4]);
  const grids = channelGrids(49, 50, 51, 54);
  placeWaterBridge(grids, { city: { treasury: 500 } }, BuildingType.LargeBridge, 50, 50, { [BuildingType.LargeBridge]: { cost: 1 } });
  assert.deepEqual(pieces(grids, 50, 50, 54), [9, 13, 11, 13, 7]);
});

test("refused pointer leaves the grids and the treasury alone", () => {
  const grids = channelGrids(49, 50, 51, 54);
  const state = { city: { treasury: 300 } };
  const result = placeWaterBridge(grids, state, BuildingType.SmallBridge, 10, 10, { [BuildingType.SmallBridge]: { cost: 10 } });
  assert.equal(result.placed, false);
  assert.equal(state.city.treasury, 300);
  assert.equal(grids.tileDirection, undefined);
});

test("preview lists the span tiles and its cost when accepted", () => {
  const grids = channelGrids(49, 50, 51, 54);
  const preview = bridgePreview(grids, BuildingType.SmallBridge, 50, 50, { [BuildingType.SmallBridge]: { cost: 7 } });
  assert.equal(preview.cells.length, 5);
  assert.equal(preview.anchors.length, 5);
  assert.equal(preview.cost, 35);
  assert.equal(preview.routed, true);
});

test("a placed bridge closes the water under its pieces to the free water search and opens the land routing", () => {
  const grids = channelGrids(45, 50, 55, 54);
  const state = { city: { treasury: 1000 }, grids, buildings: [undefined], walkers: [undefined] };
  grids.floodDepth = buildFloodDepth(state);
  grids.noncitizenRouting = new Int8Array(CELLS).fill(99);
  assert.equal(grids.floodDepth[gridIndex(50, 52)], 0);
  placeWaterBridge(grids, state, BuildingType.SmallBridge, 50, 50, { [BuildingType.SmallBridge]: { cost: 10 } });
  assert.equal(state.grids.floodDepth[gridIndex(50, 52)], ROUTE_UNDER_BRIDGE);
  assert.equal(state.grids.floodDepth[gridIndex(51, 52)], 0);
  assert.notEqual(state.grids.noncitizenRouting[gridIndex(50, 52)], 99);
  grids.tileDirection[gridIndex(52, 52)] = 13;
  assert.equal(buildFloodDepth(state)[gridIndex(52, 52)], ROUTE_BLOCKED);
});
