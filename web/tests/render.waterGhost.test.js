// Tests for the waterside construction previews (js/render/waterGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawWaterGhost, waterGhostCursor, waterGhostImage } from "../js/render/waterGhost.js";
import { BuildingType, BuildMenuRow } from "../js/sim/buildMenu.js";

const first = (group) => group * 1000;
const SIDE = 228;
/** First dry row below the river. */
const SHORE = 30;

/** @returns {Object} a city state with a river over the rows above SHORE */
function riverState(treasury = 500) {
  const terrain = new Uint32Array(SIDE * SIDE);
  for (let y = 0; y < SHORE; y++) for (let x = 0; x < SIDE; x++) terrain[y * SIDE + x] = 4;
  return { grids: { terrain }, city: { treasury }, gridStart: 0, mapWidth: SIDE, mapHeight: SIDE };
}

/** @returns {{renderer: Object, draws: Array, centres: Array}} a renderer that records its draws */
function recorder(viewTurn = 0) {
  const draws = [];
  const centres = [];
  const renderer = {
    viewTurn, tint: 0, groupRuntimeId: first,
    tileCentre: (x, y) => { centres.push([x, y]); return { sx: 0, sy: 0 }; },
    drawFootprintImage(image) { draws.push([image, this.tint]); },
  };
  return { renderer, draws, centres };
}

const ctx = () => ({ fillStyle: "", beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { this.fills++; }, fills: 0 });

test("the cursor is the corner the view faces", () => {
  assert.deepEqual(waterGhostCursor(10, 20, 3, 0), { x: 10, y: 20 });
  assert.deepEqual(waterGhostCursor(10, 20, 3, 1), { x: 12, y: 20 });
  assert.deepEqual(waterGhostCursor(10, 20, 2, 2), { x: 11, y: 21 });
  assert.deepEqual(waterGhostCursor(10, 20, 2, 3), { x: 10, y: 21 });
});

test("the picture is the tool group turned to the shore; the lift reads the lift picture state", () => {
  assert.equal(waterGhostImage(first, BuildingType.Dock, 2, null, false), 546002);
  assert.equal(waterGhostImage(first, BuildingType.FishingWharf, 1, null, false), 515001);
  const lift = { primary: [10, 20, 30, 40], variantHigh: 1 };
  assert.equal(waterGhostImage(first, BuildMenuRow.WaterLiftTool, 1, lift, false), 20);
  assert.equal(waterGhostImage(first, BuildMenuRow.WaterLiftTool, 1, lift, true), 28);
  assert.equal(waterGhostImage(first, BuildMenuRow.WaterLiftTool, 1, { ...lift, variantHigh: 0 }, true), 24);
  assert.equal(waterGhostImage(first, BuildMenuRow.WaterLiftTool, 1, null, false), null);
});

test("a shore site draws the picture and an inland site or the credit limit draws red masks", () => {
  const state = riverState();
  const { renderer, draws } = recorder();
  const red = ctx();
  drawWaterGhost(red, renderer, state, { x: 50, y: SHORE - 1 }, BuildingType.Shipwright);
  assert.deepEqual(draws, [[523000, 8163]]);
  drawWaterGhost(red, renderer, state, { x: 50, y: SHORE }, BuildingType.Shipwright);
  assert.equal(red.fills, 9);
  drawWaterGhost(red, renderer, riverState(-5000), { x: 50, y: SHORE - 1 }, BuildingType.TransportWharf);
  assert.equal(red.fills, 13);
  assert.equal(draws.length, 1);
});

test("a turned view draws at the facing corner with the turned facing", () => {
  const { renderer, draws, centres } = recorder(1);
  drawWaterGhost(ctx(), renderer, riverState(), { x: 50, y: SHORE - 1 }, BuildingType.Dock);
  assert.deepEqual(centres, [[52, SHORE - 1]]);
  assert.deepEqual(draws, [[546003, 8163]]);
});
