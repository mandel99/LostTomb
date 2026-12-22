// Tests for the fort construction preview (js/render/fortGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawFortGhost } from "../js/render/fortGhost.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** City with free ground and no legions. */
function makeState() {
  return { grids: { terrain: new Uint32Array(228 * 228) }, walkers: [null], formations: [], city: { treasury: 1000 } };
}

/** Renderer stub at the view turn that records the pictures and their corners. */
function stubRenderer(viewTurn) {
  const draws = [];
  return {
    draws, viewTurn, tint: 0, tileCentre: () => ({ sx: 100, sy: 100 }), groupRuntimeId: (group) => group * 1000,
    drawFootprintImage(image, x, y) { draws.push([image, x, y, this.tint]); },
  };
}

const ctx = { fillStyle: "", beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { ctx.fills++; }, fills: 0 };

test("a free site draws the fort, its flag and the parade ground", () => {
  const renderer = stubRenderer(0);
  drawFortGhost(ctx, renderer, makeState(), { x: 40, y: 40 }, BuildingType.FortInfantry);
  assert.deepEqual(renderer.draws, [
    [335000, 70, 85, 8163],
    [335004, 70 + 29 + 4, 85 + 15 - 5, 8163],
    [335001, 2 * 58 + 4 + 70, 30 - 15 + 85 + 15, 8163],
  ]);
  const turned = stubRenderer(1);
  drawFortGhost(ctx, turned, makeState(), { x: 40, y: 40 }, BuildingType.FortArchers);
  assert.equal(turned.draws[0][0], 335001, "turned right, the ground is drawn first");
});

test("a taken tile of the parade ground shows the masks of both parts", () => {
  const state = makeState();
  state.grids.terrain[39 * 228 + 43] = 8;
  const renderer = stubRenderer(0);
  ctx.fills = 0;
  drawFortGhost(ctx, renderer, state, { x: 40, y: 40 }, BuildingType.FortCharioteers);
  assert.equal(renderer.draws.length, 0);
  assert.equal(ctx.fills, 25);
});
