// Tests for the mausoleum stage progression (js/sim/mausoleumProgress.js): the progress report, the subtile and block
// layout, the work ticks of laborers, stonemasons and carpenters, and the part image choice.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  mausoleumProgress, mausoleumNextSubtile, mausoleumBlockOffset, mausoleumWorkTick, mausoleumPartImage,
  mausoleumPartKind, MausoleumStage, MausoleumWorker, MausoleumFlag, MAUSOLEUM_DONE, MAUSOLEUM_WORK_TICKS,
} from "../js/sim/mausoleumProgress.js";
import { MAUSOLEUM_PART_ROWS, MAUSOLEUM_PART_COUNT } from "../js/sim/mausoleumParts.js";

/**
 * Building records of a mausoleum run with the root at index 1 (index 0 unused, as in the native record table).
 * @param {number} [workerId=0] worker id written on every part
 * @returns {Array<Object>} building records
 */
function mausoleumRecords(workerId = 0) {
  const buildings = [null];
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    buildings.push({ subtype: part, monumentStage: 0, monumentWorkerId: workerId, complexProgressFlags: 0 });
  }
  return buildings;
}

/**
 * Index of the first part whose full row kind equals a value.
 * @param {number} kind full row kind
 * @returns {number} part index
 */
function partWithKind(kind) {
  return MAUSOLEUM_PART_ROWS.findIndex((row) => row[3] === kind);
}

test("progress of an empty run has the native cost and tile counts", () => {
  const buildings = mausoleumRecords();
  const report = mausoleumProgress(buildings, 1);
  assert.equal(report.phase, 1);
  assert.equal(report.tiles, 4 * 16);
  assert.equal(report.cost, report.tiles * 400);
  assert.ok(report.missing > 0);
  assert.ok(report.percent >= 0 && report.percent < 100);
});

test("a finished run reports one hundred percent", () => {
  const buildings = mausoleumRecords();
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    const kind = mausoleumPartKind(part);
    buildings[part + 1].monumentStage = kind <= 3 ? 65535 : MausoleumStage.foundation;
  }
  const report = mausoleumProgress(buildings, 1);
  assert.equal(report.percent, 100);
  assert.equal(report.missing, 0);
  assert.equal(report.cost, 0);
});

test("the remaining steps follow the carpenter flags of the root", () => {
  const buildings = mausoleumRecords();
  buildings[1].complexProgressFlags = MausoleumFlag.lowDone | MausoleumFlag.carpenterSecond;
  assert.equal(mausoleumProgress(buildings, 1).remaining, 3);
  buildings[1].complexProgressFlags = MausoleumFlag.lowDone;
  assert.equal(mausoleumProgress(buildings, 1).remaining, 4);
  buildings[1].complexProgressFlags = MausoleumFlag.lowDone | MausoleumFlag.fullDone;
  assert.equal(mausoleumProgress(buildings, 1).phase, 3);
});

test("the next subtile follows the native order and stops when the part is full", () => {
  const kind = 4096;
  assert.equal(mausoleumNextSubtile(kind, 0), 1);
  assert.equal(mausoleumNextSubtile(kind, 1), 2);
  assert.equal(mausoleumNextSubtile(kind, 3), 256);
  assert.equal(mausoleumNextSubtile(kind, 259), 512);
  assert.equal(mausoleumNextSubtile(kind, 771), 0);
  assert.equal(mausoleumNextSubtile(0, 0), 0);
});

test("the block offset reads the 256-step field of the descriptor", () => {
  assert.equal(mausoleumBlockOffset(256), 0);
  assert.equal(mausoleumBlockOffset(512), 1);
  assert.equal(mausoleumBlockOffset(1024), 2);
  assert.equal(mausoleumBlockOffset(2048), 3);
  assert.equal(mausoleumBlockOffset(0), -1);
});

test("a laborer raises a single part after the wait and releases its worker", () => {
  const buildings = mausoleumRecords(9);
  const partId = 1 + partWithKind(MAUSOLEUM_PART_ROWS[4][3]);
  const worker = { type: MausoleumWorker.laborer, waitTicks: 0 };
  for (let tick = 1; tick < MAUSOLEUM_WORK_TICKS; tick++) {
    assert.equal(mausoleumWorkTick(buildings, partId, worker), false);
  }
  assert.equal(mausoleumWorkTick(buildings, partId, worker), true);
  assert.equal(buildings[partId].monumentStage, 1);
  assert.equal(buildings[partId].monumentWorkerId, 0);
});

test("a stonemason adds a subtile to the corner block", () => {
  const buildings = mausoleumRecords(9);
  const partId = 1 + partWithKind(4356);
  const worker = { type: MausoleumWorker.stoneMason, waitTicks: 0 };
  for (let tick = 0; tick < MAUSOLEUM_WORK_TICKS; tick++) mausoleumWorkTick(buildings, partId, worker);
  assert.equal(buildings[1].monumentStage, 1);
  assert.equal(buildings[partId].monumentWorkerId, 0);
});

test("a carpenter sets the block flag on the root", () => {
  const buildings = mausoleumRecords(9);
  const partId = 1 + partWithKind(4356);
  const worker = { type: MausoleumWorker.carpenter, waitTicks: 0 };
  for (let tick = 0; tick < MAUSOLEUM_WORK_TICKS; tick++) mausoleumWorkTick(buildings, partId, worker);
  assert.equal(buildings[1].complexProgressFlags & (1 << 4), 1 << 4);
});

test("a walker of another kind is released at once", () => {
  const buildings = mausoleumRecords(9);
  assert.equal(mausoleumWorkTick(buildings, 2, { type: "other", waitTicks: 0 }), true);
  assert.equal(buildings[2].monumentWorkerId, 0);
});

test("part images follow the stage: ground, foundation and the directional foundation pieces", () => {
  assert.deepEqual(mausoleumPartImage(4, MausoleumStage.foundation, 0, 0), { group: 568, offset: 0 });
  assert.deepEqual(mausoleumPartImage(7, MausoleumStage.foundation, 0, 0), { group: 568, offset: 3 });
  assert.deepEqual(mausoleumPartImage(5, MausoleumStage.ground, 0, 0), { group: 500, offset: 0 });
  assert.equal(mausoleumPartImage(4, MausoleumStage.missing, 0, 0), null);
  assert.deepEqual(mausoleumPartImage(8, MausoleumStage.foundation, 0, 0), { group: 568, offset: 4 });
  assert.deepEqual(mausoleumPartImage(12, MausoleumStage.foundation, 0, 0), { group: 568, offset: 8 });
  assert.equal(mausoleumPartImage(0, MausoleumStage.foundation, 0, 0), null);
  assert.equal(MAUSOLEUM_DONE, 65535);
});
