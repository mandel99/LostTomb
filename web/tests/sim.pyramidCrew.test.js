// Tests for the pyramid part helpers (js/sim/pyramidCrew.js): the ramp claim of a laborer, the mastaba exemption, the
// held-part stop and the worker slot of a part. The builders' walker steps are tested in sim.monumentWorkers.test.js.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  claimPyramidRampPart, pyramidAvailableWorkerSlot, pyramidPartIsFreeFor, PyramidWorkPhase,
} from "../js/sim/pyramidCrew.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { pyramidRampEntries } from "../js/sim/pyramidRampTable.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** Parts of a size-0 pyramid (native pyramidPartCounts[0]). */
const PART_COUNT = 16;
/** A work position far above every worker threshold of size 0 (row 5, column 5). */
const HIGH_ROW = 5;

/**
 * Pyramid of one root (id 1) with all parts in use, work position high enough that every ramp part has an open slot.
 * @param {number} remaining blocks left on the root
 * @returns {Array<Object>} building records indexed by id
 */
function pyramid(remaining) {
  const buildings = [{ state: BuildingState.Unused }];
  for (let subtype = 0; subtype < PART_COUNT; subtype++) {
    buildings.push({
      state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype, pyramidSizeVariant: 0,
      pyramidWorkPhase: PyramidWorkPhase.laying, pyramidWorkRow: HIGH_ROW, pyramidWorkColumn: HIGH_ROW,
      pyramidTargetLayers: 1, pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0,
      monumentRemainingBlocks: subtype === 0 ? remaining : 0,
    });
  }
  return buildings;
}

const claimOptions = { style: PyramidStyle.pyramid, partCountOf: () => PART_COUNT };

test("a ramp claim takes the first ramp part with an open slot and stops at a part another walker holds", () => {
  const buildings = pyramid(50);
  const first = 1 + pyramidRampEntries(0)[0].part;
  assert.ok(pyramidAvailableWorkerSlot(buildings, first, PyramidStyle.pyramid) !== 0, "the ramp part has an open slot");
  assert.equal(claimPyramidRampPart(buildings, 7, claimOptions), first);
  assert.equal(buildings[first].pyramidWorkerId, 7);
  assert.equal(claimPyramidRampPart(buildings, 8, claimOptions), 0, "the held part stops the scan");
  assert.equal(claimPyramidRampPart(buildings, 7, claimOptions), first, "the holder keeps its part");
});

test("a mastaba monument has no ramp work and a finished monument gives no part to claim", () => {
  const buildings = pyramid(50);
  assert.equal(claimPyramidRampPart(buildings, 7, { style: PyramidStyle.mastaba, partCountOf: () => PART_COUNT }), 0);
  assert.equal(claimPyramidRampPart(pyramid(0), 7, claimOptions), 0);
});

test("a part is free for a walker when nobody or the walker itself holds it", () => {
  assert.equal(pyramidPartIsFreeFor({ pyramidWorkerId: 0 }, 5), true);
  assert.equal(pyramidPartIsFreeFor({ pyramidWorkerId: 5 }, 5), true);
  assert.equal(pyramidPartIsFreeFor({ pyramidWorkerId: 6 }, 5), false);
});
