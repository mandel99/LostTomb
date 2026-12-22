// Tests for the bridge construction preview (js/render/bridgeGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawBridgeGhost, largeBridgePeak, largeBridgePiece } from "../js/render/bridgeGhost.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const WATER = 4;

/**
 * Builds a state whose grids hold water over the given inclusive rectangle.
 * @param {number} x1 left column
 * @param {number} y1 top row
 * @param {number} x2 right column
 * @param {number} y2 bottom row
 * @returns {Object} city state with grids and a treasury
 */
function channelState(x1, y1, x2, y2) {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  for (let y = y1; y <= y2; y++) for (let x = x1; x <= x2; x++) terrain[gridIndex(x, y)] = WATER;
  return { grids: { terrain, orientation: 0 }, city: { treasury: 1000 } };
}

/**
 * A renderer stand-in that records the pictures drawn.
 * @returns {Object} the renderer with its draw log
 */
function recorder() {
  return {
    viewTurn: 0, tint: 0, log: [], runtimeImages: [],
    tileCentre: (x, y) => ({ sx: (x - y) * 29, sy: (x + y) * 15 }),
    groupRuntimeId: () => 100,
    drawPlainImage(image, x, y) { this.log.push(["plain", image - 100, x, y, this.tint]); },
    drawIsometricLayer(image, x, y) { this.log.push(["iso", image - 100, x, y, this.tint]); },
  };
}

test("the large bridge peak follows the span length", () => {
  assert.equal(largeBridgePeak(9), 4);
  assert.equal(largeBridgePeak(12), 5);
  assert.equal(largeBridgePeak(14), 6);
  assert.equal(largeBridgePeak(16), 7);
  assert.equal(largeBridgePeak(5), 8);
  assert.equal(largeBridgePiece(1, 5, 4), null);
  assert.deepEqual(largeBridgePiece(3, 5, 4), [11, -34, -35]);
  assert.deepEqual(largeBridgePiece(2, 6, 2), [7, 7, -38]);
});

test("a small bridge draws its pieces in the valid tint", () => {
  const state = channelState(49, 50, 51, 54);
  const renderer = recorder();
  const ctx = { getImageData() {}, putImageData() {} };
  drawBridgeGhost(ctx, renderer, state, { x: 50, y: 50 }, BuildingType.SmallBridge);
  assert.deepEqual(renderer.log.map((row) => row[1]), [5, 4, 4, 4, 3]);
  assert.ok(renderer.log.every((row) => row[0] === "plain" && row[4] === 8163));
  assert.equal(renderer.tint, 0);
});

test("a refused span draws the end masks", () => {
  const state = channelState(49, 50, 51, 54);
  state.city.treasury = -5000;
  const renderer = recorder();
  let fills = 0;
  const ctx = { beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { fills++; } };
  drawBridgeGhost(ctx, renderer, state, { x: 50, y: 50 }, BuildingType.SmallBridge);
  assert.equal(fills, 2);
  assert.equal(renderer.log.length, 0);
});
