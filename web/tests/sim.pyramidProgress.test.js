// Tests for the pyramid build progress report (js/sim/pyramidProgress.js): the construction totals of a fresh
// pyramid, the progress band, the monument hurry and the remainder entry of the info page.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  monumentHurryWork, pyramidBuildProgressReport, pyramidProgressBand,
} from "../js/sim/pyramidProgress.js";
import { createGodEffects } from "../js/sim/godEffects.js";
import { pyramidRemainderEntry } from "../js/ui/buildingInfo/pages/monumentsPage.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";

/** Building records of a fresh pyramid of size variant 0: the root at id 1 and its 16 parts after it. */
function freshPyramid(style = PyramidStyle.pyramid) {
  const buildings = [undefined];
  for (let subtype = 0; subtype < 16; subtype++) {
    buildings.push({
      buildingType: BuildingType.Pyramid, state: BuildingState.InUse, subtype, pyramidSizeVariant: 0,
      pyramidWorkPhase: 0, pyramidWorkRow: 0, pyramidWorkColumn: 0, monumentStage: 0, pyramidWorkerId: 0,
      pyramidPrepMask: 0, monumentRemainingBlocks: subtype === 0 ? 216 : 0,
    });
  }
  return { buildings, walkers: [], pyramidStyle: style, highestBuildingId: 16, cityOrientation: 0 };
}

test("a fresh pyramid reports the construction phase with the halved totals", () => {
  const report = pyramidBuildProgressReport(freshPyramid(), 1);
  assert.equal(report.phase, 2);
  assert.equal(report.percent, 5);
  assert.equal(report.prepTotal, 401);
  assert.equal(report.mainTotal, 12);
  assert.equal(report.casingTotal, 48);
  assert.equal(report.mainRemaining, 12);
  assert.equal(report.casingRemaining, 48);
  assert.equal(report.frontierCasing + report.frontierMain, 8);
});

test("a record that is not a pyramid part reports nothing", () => {
  const state = freshPyramid();
  state.buildings[1].buildingType = BuildingType.Pyramid + 1;
  assert.equal(pyramidBuildProgressReport(state, 1).mainTotal, 0);
});

test("the progress band is 2 for a young pyramid and 0 without a pyramid", () => {
  assert.equal(pyramidProgressBand(freshPyramid()), 2);
  const none = freshPyramid();
  for (const b of none.buildings.slice(1)) b.state = BuildingState.Unused;
  assert.equal(pyramidProgressBand(none), 0);
  const noStyle = freshPyramid(0);
  assert.equal(pyramidProgressBand(noStyle), 0);
});

test("the hurry records the work of a pyramid that is not ready and the god effect table reaches it", () => {
  const state = freshPyramid();
  createGodEffects().monumentHurryWork(state, 2);
  assert.equal(state.pyramidSpeedupActive, 1);
  assert.equal(state.pyramidSpeedupCountdown, 32);
  const direct = freshPyramid();
  // A bricklayer bound for a part of the pyramid dies, a walker without a part in it does not.
  direct.highestBuildingId = 17;
  direct.walkers = [null, { id: 1, state: 1, type: 80, actionState: 9, entertainmentBuildingId: 3 },
    { id: 2, state: 1, type: 80, actionState: 9, entertainmentBuildingId: 40 }];
  monumentHurryWork(direct, 1, () => false);
  assert.equal(direct.pyramidSpeedupCountdown, 16);
  assert.deepEqual(direct.walkers.slice(1).map((w) => [w.state, w.actionState]), [[1, 4], [1, 9]]);
});

test("the remainder entry follows the native order of the info page texts", () => {
  assert.equal(pyramidRemainderEntry({ percent: 100, mainRemaining: 0, casingRemaining: 0, casingTotal: 4 }), 72);
  assert.equal(pyramidRemainderEntry({ percent: 100, mainRemaining: 0, casingRemaining: 0, casingTotal: 0 }), 71);
  assert.equal(pyramidRemainderEntry({ percent: 50, mainRemaining: 3, casingRemaining: 2, casingTotal: 4 }), 70);
  assert.equal(pyramidRemainderEntry({ percent: 50, mainRemaining: 3, casingRemaining: 0, casingTotal: 4 }), 68);
  assert.equal(pyramidRemainderEntry({ percent: 50, mainRemaining: 0, casingRemaining: 2, casingTotal: 4 }), 69);
  assert.equal(pyramidRemainderEntry({ percent: 50, mainRemaining: 0, casingRemaining: 0, casingTotal: 4 }), -1);
});

test("a laborer of the preparation counts once and the other workers are not counted", () => {
  const state = freshPyramid();
  for (const b of state.buildings.slice(1)) b.pyramidWorkPhase = 4;
  state.walkers = [null, { id: 1, state: 1, type: 85, actionState: 15, leadingWalkerId: 0 }];
  state.buildings[2].pyramidWorkerId = 1;
  const report = pyramidBuildProgressReport(state, 1);
  assert.deepEqual([report.phase, report.laborers, report.blockWorkers], [1, 1, 0]);
});

test("the block phase measures the placed blocks against the blocks without the casing", () => {
  const state = freshPyramid();
  state.buildings[1].monumentRemainingBlocks = 156;
  const report = pyramidBuildProgressReport(state, 1);
  assert.equal(report.phase, 2);
  // 216 blocks, 96 of them casing: 60 of the 120 blocks of this phase are placed.
  assert.equal(report.phasePercent, 50);
  assert.equal(report.percent, 31);
});

test("the casing phase measures the placed casing against the casing blocks", () => {
  const state = freshPyramid();
  // A part of the casing phase is on the frontier while it has a casing block of its layer placed.
  for (const part of state.buildings.slice(1)) {
    part.pyramidWorkPhase = 1;
    part.pyramidWorkColumn = 3;
  }
  state.buildings[1].monumentRemainingBlocks = 48;
  const report = pyramidBuildProgressReport(state, 1);
  assert.equal(report.phase, 3);
  assert.equal(report.phasePercent, 50);
  assert.equal(report.percent, 78);
});
