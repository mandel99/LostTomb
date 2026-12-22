// Tests for the pyramid construction preview (js/render/pyramidGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawPyramidGhost, pyramidPreviewPart } from "../js/render/pyramidGhost.js";
import { PyramidStyle, pyramidPartCount } from "../js/sim/pyramidPlacement.js";
import { mapGridGeometry } from "../js/sim/mapGeometry.js";

test("the preview part rows come from the native table", () => {
  assert.deepEqual(pyramidPreviewPart(PyramidStyle.pyramid, 0, 0, 0), { x: 0, y: -2, index: 4 });
  assert.deepEqual(pyramidPreviewPart(PyramidStyle.pyramid, 0, 0, 4), { x: 0, y: 0, index: 0 });
});

test("every part draws its samples, green on a free site", () => {
  const fills = [];
  const ctx = { set fillStyle(v) { this.style = v; }, beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { fills.push(this.style); } };
  const renderer = { viewTurn: 0, tileCentre: () => ({ sx: 0, sy: 0 }) };
  const state = { grids: { terrain: new Uint32Array(228 * 228) }, city: { treasury: 0 } };
  const spec = { style: PyramidStyle.pyramid, size: 0, sampleCount: 4, geometry: mapGridGeometry(228, 228) };
  drawPyramidGhost(ctx, renderer, state, { x: 114, y: 114 }, spec);
  assert.equal(fills.length, pyramidPartCount(PyramidStyle.pyramid, 0) * 4);
  assert.equal(new Set(fills).size, 1);
  const green = fills[0];
  fills.length = 0;
  state.city.treasury = -5000;
  drawPyramidGhost(ctx, renderer, state, { x: 114, y: 114 }, spec);
  assert.equal(fills.length, pyramidPartCount(PyramidStyle.pyramid, 0) * 4);
  assert.ok(fills.every((style) => style !== green));
});
