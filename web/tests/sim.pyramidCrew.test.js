// Tests for the pyramid work crew (js/sim/pyramidCrew.js): the claim of a free part, the mastaba exemption, the laying
// delay before a block is placed, the blocked and done results, and the release of the claim after a block.
import { test } from "node:test";
import assert from "node:assert/strict";
import { claimPyramidWorkPart, tickPyramidWork, pyramidBlockDelay, PyramidWorkPhase } from "../js/sim/pyramidCrew.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

const NO_ONE_LAYER = () => false;
const PART_COUNT = 3;

/** Pyramid of one root (id 1) and two further parts, all in use, with the given blocks left. */
function pyramid(remaining) {
  const buildings = [{ state: BuildingState.Unused }];
  for (let subtype = 0; subtype < PART_COUNT; subtype++) {
    buildings.push({
      state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype, pyramidSizeVariant: 0,
      pyramidWorkPhase: PyramidWorkPhase.laying, pyramidWorkRow: 0, pyramidWorkColumn: 0, pyramidTargetLayers: 1,
      pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0,
      monumentRemainingBlocks: subtype === 0 ? remaining : 0,
    });
  }
  return buildings;
}

const OPTIONS = { style: PyramidStyle.pyramid, partCount: PART_COUNT, oneLayerFlag: NO_ONE_LAYER };
const claimOptions = { style: PyramidStyle.pyramid, partCountOf: () => PART_COUNT };

test("the laying delay is the two build delays and the taking down delay is the remove delay", () => {
  assert.equal(pyramidBlockDelay({ pyramidWorkPhase: PyramidWorkPhase.laying }), 110);
  assert.equal(pyramidBlockDelay({ pyramidWorkPhase: PyramidWorkPhase.removing }), 40);
});

test("a claim takes the first part that is free and skips parts held by another walker", () => {
  const buildings = pyramid(50);
  assert.equal(claimPyramidWorkPart(buildings, 7, claimOptions), 1);
  assert.equal(buildings[1].pyramidWorkerId, 7);
  assert.equal(claimPyramidWorkPart(buildings, 8, claimOptions), 2, "the held part is skipped");
  assert.equal(buildings[2].pyramidWorkerId, 8);
  assert.equal(claimPyramidWorkPart(buildings, 9, { ...claimOptions }), 3);
});

test("a mastaba monument has no pyramid work for the crew", () => {
  const buildings = pyramid(50);
  assert.equal(claimPyramidWorkPart(buildings, 7, { style: PyramidStyle.mastaba, partCountOf: () => PART_COUNT }), 0);
  assert.equal(buildings[1].pyramidWorkerId, 0);
});

test("a monument without blocks left gives no part to claim", () => {
  assert.equal(claimPyramidWorkPart(pyramid(0), 7, claimOptions), 0);
});

test("a mason places a block only after the delay and then releases the part", () => {
  const buildings = pyramid(50);
  const walker = { id: 7, waitTicks: 0 };
  claimPyramidWorkPart(buildings, walker.id, claimOptions);
  for (let tick = 0; tick < 109; tick++) {
    assert.equal(tickPyramidWork(buildings, 1, walker, OPTIONS).status, "waiting");
  }
  const placed = tickPyramidWork(buildings, 1, walker, OPTIONS);
  assert.equal(placed.status, "placed");
  assert.equal(placed.remaining, 49);
  assert.equal(buildings[1].pyramidWorkColumn, 1);
  assert.equal(buildings[1].pyramidWorkerId, 0, "the claim is released after the block");
});

test("another walker's claim blocks the tick, and an empty root finishes the walker", () => {
  const buildings = pyramid(50);
  claimPyramidWorkPart(buildings, 7, claimOptions);
  assert.equal(tickPyramidWork(buildings, 1, { id: 8, waitTicks: 0 }, OPTIONS).status, "blocked");
  buildings[1].monumentRemainingBlocks = 0;
  assert.equal(tickPyramidWork(buildings, 1, { id: 7, waitTicks: 0 }, OPTIONS).status, "done");
});
