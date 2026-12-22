// Tests for the speedup step of the pyramids (js/sim/pyramidConstructionTick.js, native PyramidConstructionTick): a
// pyramid in its block phase lays one block a tick on a frontier part, and a pyramid still preparing levels instead.
import { test } from "node:test";
import assert from "node:assert/strict";
import { stepPyramidConstruction } from "../js/sim/pyramidConstructionTick.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** Parts of a size-0 pyramid (native pyramidPartCounts[0]); part k is building id k + 1. */
const PART_COUNT = 16;

/** A pyramid of size 0 whose parts are all in the given work phase. */
function pyramid(phase, remaining) {
  const buildings = [{ state: BuildingState.Unused }];
  for (let subtype = 0; subtype < PART_COUNT; subtype++) {
    buildings.push({
      state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype, pyramidSizeVariant: 0,
      pyramidWorkPhase: phase, pyramidPrepMask: 15, pyramidWorkRow: 0, pyramidWorkColumn: 0,
      pyramidTargetLayers: 2, pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 7,
      monumentRemainingBlocks: subtype === 0 ? remaining : 0, x: 20 + (subtype % 4), y: 20 + Math.floor(subtype / 4) * 2,
    });
  }
  return buildings;
}

test("a pyramid in its block phase lays one block a tick and keeps the part's worker claim", () => {
  const buildings = pyramid(0, 50);
  const state = { buildings, pyramidStyle: PyramidStyle.pyramid };
  stepPyramidConstruction(state);
  assert.equal(buildings[1].monumentRemainingBlocks, 49);
  const laid = buildings.filter((b) => b.pyramidWorkColumn === 1);
  assert.equal(laid.length, 1, "exactly one part received the block");
  assert.equal(laid[0].pyramidWorkerId, 7, "native PyramidAddBlock does not clear the claim");
  stepPyramidConstruction(state);
  assert.equal(buildings[1].monumentRemainingBlocks, 48);
});

test("a pyramid still preparing its site levels a corner instead of laying a block", () => {
  const buildings = pyramid(2, 50);
  const state = { buildings, pyramidStyle: PyramidStyle.pyramid };
  stepPyramidConstruction(state);
  assert.equal(buildings[1].monumentRemainingBlocks, 50);
  assert.ok(buildings.some((b) => b.pyramidPrepMask !== undefined && b.pyramidPrepMask !== 15), "a corner was levelled");
});
