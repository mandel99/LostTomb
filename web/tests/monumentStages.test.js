// Tests for the construction-stage lift of pyramid parts (js/render/monumentStages.js): the layer heights, the
// lift rule of the native PyramidDrawPart, and the tile lookup used by the city renderer's monumentLift hook.
import { test } from "node:test";
import assert from "node:assert/strict";
import { pyramidLayerHeight, pyramidPartLift, monumentLiftAt } from "../js/render/monumentStages.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const PYRAMID = 4;
const BENT = 1;
const MASTABA = 5;

/** Builds a pyramid part record with the draw fields the lift reads. */
function part(extra = {}) {
  return { buildingType: BuildingType.Pyramid, subtype: 5, pyramidSizeVariant: 0, pyramidWorkPhase: 2, ...extra };
}

test("a regular pyramid layer is 90 pixels and the bent style reads its own height table", () => {
  assert.equal(pyramidLayerHeight(PYRAMID, 0, 3), 270);
  assert.equal(pyramidLayerHeight(BENT, 0, 1), 90);
  assert.equal(pyramidLayerHeight(BENT, 1, 1), 90);
  assert.equal(pyramidLayerHeight(BENT, 1, 3), 180);
  assert.equal(pyramidLayerHeight(BENT, 2, 4), 0);
});

test("a finished part (stage 2 or more) is drawn in place", () => {
  assert.equal(pyramidPartLift(part({ pyramidWorkRow: 2 }), PYRAMID), 0);
});

test("a part under construction is lifted by its layer", () => {
  assert.equal(pyramidPartLift(part({ pyramidWorkPhase: 0, pyramidWorkRow: 2 }), PYRAMID), 180);
  assert.equal(pyramidPartLift(part({ pyramidWorkPhase: 1, pyramidWorkRow: 0, pyramidWorkColumn: 1 }), PYRAMID), 0);
});

test("an empty upper part with no work is not lifted, but a mastaba part always is", () => {
  const upper = part({ pyramidWorkPhase: 0, subtype: 9 });
  assert.equal(pyramidPartLift(upper, PYRAMID), 0);
  assert.equal(pyramidPartLift(part({ pyramidWorkPhase: 0, subtype: 9 }), MASTABA), 0);
  assert.equal(pyramidPartLift(part({ pyramidWorkPhase: 0, subtype: 2 }), PYRAMID), 0);
});

test("non-pyramid records and missing records give no lift", () => {
  assert.equal(pyramidPartLift({ buildingType: BuildingType.House, pyramidWorkPhase: 0, pyramidWorkRow: 1 }, PYRAMID), 0);
  assert.equal(pyramidPartLift(null, PYRAMID), 0);
});

test("the renderer hook reads the record of the tile's building id", () => {
  const state = { pyramidStyle: PYRAMID, buildings: [{}, part({ pyramidWorkPhase: 0, pyramidWorkRow: 1 })] };
  const buildingIds = [0, 1, 0];
  assert.equal(monumentLiftAt(state, buildingIds, 1), 90);
  assert.equal(monumentLiftAt(state, buildingIds, 0), 0);
  assert.equal(monumentLiftAt(state, null, 1), 0);
});
