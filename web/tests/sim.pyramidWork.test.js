// Tests for the pyramid block progress (js/sim/pyramidWork.js): layer and stage advance, the bent pyramid's one-layer
// rule, the mastaba root and the stepped ramp reset.
import { test } from "node:test";
import assert from "node:assert/strict";
import { advancePyramidBlock } from "../js/sim/pyramidWork.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";

const NO_ONE_LAYER = () => false;

/** Building records of a monument: the root (id 0) and parts with the given subtypes and target layers. */
function monument(pieceCount, targetLayers, remaining) {
  const buildings = [{
    subtype: 0, pyramidSizeVariant: 0, monumentRemainingBlocks: remaining, pyramidWorkPhase: 0,
    pyramidWorkRow: 0, pyramidWorkColumn: 0, pyramidTargetLayers: targetLayers,
    pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0,
  }];
  for (let subtype = 1; subtype < pieceCount; subtype++) {
    buildings.push({
      subtype, pyramidSizeVariant: 0, pyramidWorkPhase: 0, pyramidWorkRow: 0, pyramidWorkColumn: 0,
      pyramidTargetLayers: targetLayers, pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0,
    });
  }
  return buildings;
}

test("a pyramid part lays six blocks a layer and moves up after the target layers", () => {
  const buildings = monument(2, 1, 100);
  const options = { style: PyramidStyle.pyramid, partCount: 2, oneLayerFlag: NO_ONE_LAYER };
  for (let block = 0; block < 6; block++) advancePyramidBlock(buildings, 1, options);
  assert.equal(buildings[1].pyramidWorkRow, 0);
  assert.equal(buildings[1].pyramidWorkColumn, 6);
  advancePyramidBlock(buildings, 1, options);
  assert.equal(buildings[1].pyramidWorkRow, 1, "the seventh block starts the next layer");
  assert.equal(buildings[1].pyramidWorkColumn, 1);
  for (let block = 0; block < 5; block++) advancePyramidBlock(buildings, 1, options);
  assert.equal(buildings[1].pyramidWorkPhase, 1, "after the last target layer the part is taken down");
  assert.equal(buildings[1].pyramidWorkColumn, 6);
  assert.equal(buildings[0].monumentRemainingBlocks, 100 - 12);
  assert.equal(buildings[1].pyramidWorkerId, 0);
});

test("the bent pyramid's flagged layer takes three blocks", () => {
  const buildings = monument(2, 2, 50);
  const options = { style: PyramidStyle.bent, partCount: 2, oneLayerFlag: (kind, row) => row === 0 };
  for (let block = 0; block < 4; block++) advancePyramidBlock(buildings, 1, options);
  assert.equal(buildings[1].pyramidWorkRow, 1, "a flagged layer ends after three blocks");
  assert.equal(buildings[1].pyramidWorkColumn, 1);
});

test("the mastaba root takes one block a layer", () => {
  const buildings = monument(1, 1, 10);
  const options = { style: PyramidStyle.mastaba, partCount: 1, oneLayerFlag: NO_ONE_LAYER };
  advancePyramidBlock(buildings, 0, options);
  advancePyramidBlock(buildings, 0, options);
  assert.equal(buildings[0].pyramidWorkRow, 1, "the root's count is one, so each block moves the layer");
});

test("taking a block down clears the ramp heights the column passed", () => {
  const buildings = monument(2, 1, 20);
  buildings[1].pyramidWorkPhase = 1;
  buildings[1].pyramidWorkColumn = 3;
  buildings[1].pyramidRamp1Height = 2;
  buildings[1].pyramidRamp2Height = 5;
  const result = advancePyramidBlock(buildings, 1, { style: PyramidStyle.pyramid, partCount: 2,
    oneLayerFlag: NO_ONE_LAYER });
  assert.equal(buildings[1].pyramidWorkColumn, 2);
  assert.equal(buildings[1].pyramidRamp1Height, 2, "a ramp below the column stays");
  assert.equal(buildings[1].pyramidRamp2Height, 0, "a ramp above the column is cleared");
  assert.deepEqual(result.ramped, []);
});

test("a finished stepped pyramid clears the ramps of all its pieces and releases the reservation", () => {
  const buildings = monument(2, 1, 1);
  buildings[1].pyramidWorkPhase = 1;
  buildings[1].pyramidWorkColumn = 6;
  buildings[0].pyramidRamp1Height = 0;
  buildings[1].pyramidRamp1Height = 1;
  const result = advancePyramidBlock(buildings, 1, { style: PyramidStyle.stepped, partCount: 2,
    oneLayerFlag: NO_ONE_LAYER });
  assert.equal(result.remaining, 0);
  assert.equal(result.released, true);
  assert.deepEqual(result.ramped, [1]);
  assert.equal(buildings[1].pyramidRamp1Height, 0);
});
