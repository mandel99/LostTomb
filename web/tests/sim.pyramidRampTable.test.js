// Tests for the pyramid ramp descriptor table (js/sim/pyramidRampTable.js), the ramp-based claim of a part
// (claimPyramidWorkPart with rampEntries), and the stone gate of a block (tickPyramidWork with hasStone): a small
// pyramid completes only once stone has been delivered for each of its blocks.
import { test } from "node:test";
import assert from "node:assert/strict";
import { PYRAMID_RAMP_COUNTS, PYRAMID_RAMP_TABLE, PyramidRampField } from "../js/sim/pyramidRampTable.js";
import { claimPyramidRampPart, claimPyramidWorkPart, tickPyramidWork, PyramidWorkPhase } from "../js/sim/pyramidCrew.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

const NO_ONE_LAYER = () => false;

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
  // The plain scan (no ramp table) visits the root part first, which is free, so walker 9 claims it.
  assert.equal(claimPyramidWorkPart(buildings, 9, options), 1);
});

test("a mastaba has no ramp work", () => {
  const buildings = [{ state: BuildingState.Unused }, part(0, 5)];
  const options = { style: PyramidStyle.mastaba, partCountOf: () => 10 };
  assert.equal(claimPyramidRampPart(buildings, 3, options), 0);
});

test("a small pyramid completes only when stone is delivered for each block", () => {
  // Three parts (single-layer pyramid), two blocks left on the root; blocks are laid only with stone on hand.
  const buildings = [{ state: BuildingState.Unused }];
  for (let subtype = 0; subtype < 3; subtype++) buildings.push(part(subtype, subtype === 0 ? 2 : 0));
  const options = { style: PyramidStyle.pyramid, partCount: 3, oneLayerFlag: NO_ONE_LAYER };
  const walker = { id: 4, waitTicks: 0 };
  let stones = 0;
  const gate = { hasStone: () => stones > 0 };
  let placed = 0;
  let status = "";

  // No stone for a long time: the delay runs out, the mason waits, and no block is laid.
  for (let tick = 0; tick < 500; tick++) {
    status = tickPyramidWork(buildings, 1, walker, { ...options, ...gate }).status;
    assert.notEqual(status, "placed");
  }
  assert.equal(status, "noStone");
  assert.equal(buildings[1].monumentRemainingBlocks, 2);

  // Deliver stone one block at a time; each placed block uses one stone.
  stones = 2;
  let ticks = 0;
  while (status !== "done" && ticks < 1000) {
    status = tickPyramidWork(buildings, 1, walker, { ...options, ...gate }).status;
    if (status === "placed") {
      placed += 1;
      stones -= 1;
    }
    ticks += 1;
  }
  assert.equal(status, "done");
  assert.equal(placed, 2);
  assert.equal(buildings[1].monumentRemainingBlocks, 0);
});
