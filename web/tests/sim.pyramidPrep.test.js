// Tests for the pyramid site preparation (js/sim/pyramidPrep.js) and the ramp writer (buildPyramidRamp in
// js/sim/pyramidCrew.js): a fresh pyramid levels its corners until every part starts laying blocks, and a part's ramp is
// raised once its level reaches the first ramp height, which closes its worker slot.
import { test } from "node:test";
import assert from "node:assert/strict";
import { stepPyramidPreparation } from "../js/sim/pyramidPrep.js";
import { buildPyramidRamp, pyramidAvailableWorkerSlot, PyramidWorkPhase } from "../js/sim/pyramidCrew.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** Parts of a size-0 pyramid (native pyramidPartCounts[0]); part k is building id k + 1. */
const PART_COUNT = 16;
/** Ticks the levelling may take before the test gives up. */
const TICK_LIMIT = 5000;

/** A fresh pyramid as the placement writes it: every part in phase 2 with all four corners to level. */
function freshPyramid() {
  const buildings = [{ state: BuildingState.Unused }];
  for (let subtype = 0; subtype < PART_COUNT; subtype++) {
    buildings.push({
      state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype, pyramidSizeVariant: 0,
      pyramidWorkPhase: 2, pyramidPrepMask: 15, pyramidWorkRow: 0, pyramidWorkColumn: 0,
      pyramidTargetLayers: 2, pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0,
      monumentRemainingBlocks: subtype === 0 ? 2 : 0, x: 20 + (subtype % 4), y: 20 + Math.floor(subtype / 4) * 2,
    });
  }
  return buildings;
}

test("a fresh pyramid levels its corners and then starts laying blocks in every part", () => {
  const buildings = freshPyramid();
  const state = { buildings, pyramidStyle: PyramidStyle.pyramid };
  let ticks = 0;
  while (buildings[1].pyramidWorkPhase !== PyramidWorkPhase.laying && ticks < TICK_LIMIT) {
    stepPyramidPreparation(state);
    ticks += 1;
  }
  assert.equal(buildings[1].pyramidWorkPhase, PyramidWorkPhase.laying, "the block phase starts within the limit");
  for (let id = 1; id <= PART_COUNT; id++) assert.equal(buildings[id].pyramidWorkPhase, PyramidWorkPhase.laying);
  assert.ok(ticks > 1, "levelling takes more than one tick");
});

test("a part with no open slot builds no ramp, and an opened ramp closes its slot", () => {
  const buildings = freshPyramid();
  assert.equal(pyramidAvailableWorkerSlot(buildings, 14, PyramidStyle.pyramid), 0, "position 0 admits no worker");
  buildPyramidRamp(buildings, 14, PyramidStyle.pyramid);
  assert.equal(buildings[14].pyramidRamp1Height, 0, "no ramp without an open slot");
  // Part 13 (building id 14) opens its first worker slot at position 1, and its ramp is raised at that height.
  buildings[14].pyramidWorkColumn = 1;
  assert.equal(pyramidAvailableWorkerSlot(buildings, 14, PyramidStyle.pyramid), 1);
  buildPyramidRamp(buildings, 14, PyramidStyle.pyramid);
  assert.equal(buildings[14].pyramidRamp1Height, 1, "the first ramp is raised at its first height");
  assert.equal(pyramidAvailableWorkerSlot(buildings, 14, PyramidStyle.pyramid), 0, "the raised ramp closes the slot");
});
