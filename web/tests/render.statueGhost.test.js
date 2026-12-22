// Tests for the statue construction preview (js/render/statueGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawStatueGhost, statueGhostImage, statueRotation } from "../js/render/statueGhost.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const first = (group) => group * 1000;

test("the R key steps the rotation through sixteen values", () => {
  assert.equal(statueRotation(0), 1);
  assert.equal(statueRotation(14), 15);
  assert.equal(statueRotation(15), 0);
});

test("the rotation picks the variant block and the facing frame", () => {
  assert.equal(statueGhostImage(first, BuildingType.SmallStatue, 0), 330000 + 1);
  assert.equal(statueGhostImage(first, BuildingType.SmallStatue, 1), 330000 + 4 + 1);
  assert.equal(statueGhostImage(first, BuildingType.MediumStatue, 2), 746000 - 8 + 8 + 1);
  assert.equal(statueGhostImage(first, BuildingType.LargeStatue, 7), 745000 - 8 + 12 + 2);
  assert.equal(statueGhostImage(first, BuildingType.SmallStatue, 12), 330000 + 0);
});

test("a free site draws the statue and a taken tile shows the masks", () => {
  const cells = 228 * 228;
  const state = {
    grids: { terrain: new Uint32Array(cells) }, walkers: [null], city: { treasury: 500 }, gridStart: 0,
    mapWidth: 160, mapHeight: 160, buildRotation: 0,
  };
  const draws = [];
  const renderer = {
    viewTurn: 0, tint: 0, tileCentre: () => ({ sx: 0, sy: 0 }), groupRuntimeId: first,
    drawFootprintImage(image) { draws.push([image, this.tint]); },
  };
  const ctx = { fillStyle: "", beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { ctx.fills++; }, fills: 0 };
  drawStatueGhost(ctx, renderer, state, { x: 20, y: 20 }, BuildingType.MediumStatue);
  assert.deepEqual(draws, [[277001, 8163]]);
  state.grids.terrain[21 * 228 + 21] = 8;
  drawStatueGhost(ctx, renderer, state, { x: 20, y: 20 }, BuildingType.MediumStatue);
  assert.equal(draws.length, 1);
  assert.equal(ctx.fills, 4);
});
