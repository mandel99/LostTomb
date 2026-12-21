// Tests for the gatehouse annex draw tint (js/render/gatehouseAnnex.js, native TempleComplexDrawAnnex).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawGatehouseAnnex } from "../js/render/gatehouseAnnex.js";
import { BuildingState } from "../js/sim/cityState.js";

/** Renderer stub recording the tint seen by each picture draw. */
function stubRenderer() {
  const draws = [];
  const renderer = {
    orientation: 0, tint: 0,
    tileCentre: () => ({ sx: 0, sy: 0 }),
    groupRuntimeId: (group) => group * 10,
    drawRuntimeImage: (image) => draws.push({ image, tint: renderer.tint }),
  };
  return { renderer, draws };
}

test("a gatehouse deleted by the player draws both annex pictures with the deleted tint, then resets it", () => {
  const { renderer, draws } = stubRenderer();
  drawGatehouseAnnex(renderer, { x: 5, y: 5, orientation: 0, state: BuildingState.DeletedByPlayer }, [], 0);
  assert.equal(draws.length, 2);
  assert.ok(draws.every((d) => d.tint === 63587));
  assert.equal(renderer.tint, 0);
});

test("a gatehouse in use draws the annex untinted", () => {
  const { renderer, draws } = stubRenderer();
  drawGatehouseAnnex(renderer, { x: 5, y: 5, orientation: 0, state: BuildingState.InUse }, [], 0);
  assert.ok(draws.every((d) => d.tint === 0));
});
