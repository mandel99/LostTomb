// Tests for the pyramid ramp descriptor table (js/sim/pyramidRampTable.js), the ramp-based claim of a part
// (claimPyramidRampPart).
import { test } from "node:test";
import assert from "node:assert/strict";
import { PYRAMID_RAMP_COUNTS, PYRAMID_RAMP_TABLE, PyramidRampField } from "../js/sim/pyramidRampTable.js";
import { claimPyramidRampPart, PyramidWorkPhase } from "../js/sim/pyramidCrew.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";


/** A pyramid part record in use, with no worker and no ramp heights. */
function part(subtype, remaining) {
  return {
    state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype, pyramidSizeVariant: 0,
    pyramidWorkPhase: PyramidWorkPhase.laying, pyramidWorkRow: 0, pyramidWorkColumn: 0, pyramidTargetLayers: 1,
    pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0, monumentRemainingBlocks: remaining,
  };
}

test("the ramp counts and row contents match the native descriptor table", () => {
  assert.deepEqual([...PYRAMID_RAMP_COUNTS], [6, 12, 18, 24, 30]);
  PYRAMID_RAMP_COUNTS.forEach((count, variant) => assert.equal(PYRAMID_RAMP_TABLE[variant].length, count));
  // Native row 0 starts with parts 13, 14, 11, 9, 6, 5; row 1 starts with parts 31, 32, 33.
  assert.deepEqual(PYRAMID_RAMP_TABLE[0].slice(0, 2).map((e) => e[PyramidRampField.part]), [13, 14]);
  assert.deepEqual(PYRAMID_RAMP_TABLE[0][1], [14, 2, 0, 15, 0]);
  assert.equal(PYRAMID_RAMP_TABLE[1][0][PyramidRampField.part], 31);
});

test("the claim scans only ramp parts, in table order, and skips a part that is not on the ramp", () => {
  const buildings = [{ state: BuildingState.Unused }];
  for (let i = 0; i < 20; i++) buildings.push(part(i, i === 0 ? 5 : 0));
  // Root id 1 with blocks left; the first ramp part of variant 0 is part 13 (buildings index 1 + 13 = 14).
  // A laborer claims a ramp part only once its worker slot is open (native LaborerFindPyramidRampJob): part 13 opens at
  // position 1, so its first block is laid here.
  buildings[14].pyramidWorkColumn = 1;
  const options = { style: PyramidStyle.pyramid, partCountOf: () => 16 };
  assert.equal(claimPyramidRampPart(buildings, 7, options), 14);
  assert.equal(buildings[14].pyramidWorkerId, 7);
  // The ramp part is held by walker 7, so walker 8 gets nothing from this root (the native scan breaks here).
  assert.equal(claimPyramidRampPart(buildings, 8, options), 0);
  // Walker 7 keeps its own part.
  assert.equal(claimPyramidRampPart(buildings, 7, options), 14);
});

test("a mastaba has no ramp work", () => {
  const buildings = [{ state: BuildingState.Unused }, part(0, 5)];
  const options = { style: PyramidStyle.mastaba, partCountOf: () => 10 };
  assert.equal(claimPyramidRampPart(buildings, 3, options), 0);
});
