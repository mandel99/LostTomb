// Tests for the ferry landing construction preview (js/render/ferryGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawFerryGhost } from "../js/render/ferryGhost.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/**
 * A city state on dry land.
 * @returns {Object} state with grids, buildings and the map size
 */
function dryState() {
  const cells = MAP_SIDE * MAP_SIDE;
  return {
    grids: { terrain: new Uint32Array(cells), buildingIds: new Int16Array(cells), orientation: 0 },
    buildings: [{}], city: { treasury: 1000 }, mapWidth: MAP_SIDE, mapHeight: MAP_SIDE, gridStart: 0,
    ferryLink: { ferryState: 0, firstFerry: 0 },
  };
}

test("a landing on dry land shows the four red masks", () => {
  const fills = [];
  const ctx = { set fillStyle(v) { this.style = v; }, beginPath() {}, moveTo() {}, lineTo() {}, closePath() {},
    fill() { fills.push(this.style); } };
  const renderer = { viewTurn: 0, tint: 0, tileCentre: () => ({ sx: 0, sy: 0 }), groupRuntimeId: () => 100,
    drawFootprintImage() { throw new Error("no picture expected"); } };
  const result = drawFerryGhost(ctx, renderer, dryState(), { x: 100, y: 100 });
  assert.equal(result.routeOk, false);
  assert.equal(fills.length, 4);
  assert.equal(new Set(fills).size, 1);
});

test("nothing is drawn before the landing pictures are loaded", () => {
  const ctx = { fill() { throw new Error("no mask expected"); } };
  const renderer = { viewTurn: 0, tileCentre: () => ({ sx: 0, sy: 0 }), groupRuntimeId: () => null };
  assert.equal(drawFerryGhost(ctx, renderer, dryState(), { x: 100, y: 100 }).routeOk, false);
});
