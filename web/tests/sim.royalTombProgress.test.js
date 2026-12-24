// Tests for the royal tomb stage progression (js/sim/royalTombProgress.js): the stage-finished test, the laborer row
// choice, the work count, the stage advance that opens neighbours, and the completion of a tomb.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  RoyalTombStage, TOMB_CHAMBER_GROUND, TOMB_KEPT_SERIAL, ROYAL_TOMB_PART_COUNTS, advanceRoyalTombPart,
  completeRoyalTomb, deliverTombGoods, isRoyalTombType, royalTombStageFinished, royalTombTakeWork, royalTombWorkerRow,
  royalTombWorkUnit, spendTombSpot, tombWantsGoods, TOMB_LOAD_AMOUNT, TOMB_SPOT_COST,
} from "../js/sim/royalTombProgress.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { ROYAL_TOMB_PART_DATA } from "../js/sim/royalTombPartData.js";

/**
 * Building records for a tomb test: a main part at index 10 and parts after it, all with the given neighbour list.
 * @param {number} count number of part records
 * @param {number[]} neighbours neighbour offsets of the main part
 * @returns {Array<Object>} building records by id (index 0 to 9 are unused placeholders)
 */
function tombRecords(count, neighbours) {
  const buildings = Array.from({ length: 10 + count }, () => ({}));
  for (let k = 0; k < count; k++) {
    buildings[10 + k] = {
      buildingType: BuildingType.SmallRoyalTomb, subtype: k, royalTombProgress: 0, tombCanTakeWorkers: 0,
      royalTombChamberKind: 0, royalTombNeighbourOffsets: [-1, -1, -1, -1, -1, -1], royalTombRemainingWork: [0, 0, 0],
    };
  }
  buildings[10].royalTombNeighbourOffsets = neighbours;
  return buildings;
}

test("royal tomb types map to their part counts", () => {
  assert.equal(ROYAL_TOMB_PART_COUNTS[BuildingType.SmallRoyalTomb], 167);
  assert.equal(ROYAL_TOMB_PART_COUNTS[BuildingType.MediumRoyalTomb], 158);
  assert.equal(ROYAL_TOMB_PART_COUNTS[BuildingType.LargeRoyalTomb], 437);
  assert.equal(ROYAL_TOMB_PART_COUNTS[BuildingType.GrandRoyalTomb], 513);
  assert.equal(isRoyalTombType(BuildingType.Mausoleum), false);
  assert.equal(isRoyalTombType(BuildingType.GrandRoyalTomb), true);
});

test("a stage is finished when its table has no open row for it", () => {
  assert.equal(royalTombStageFinished(null, 1, [5, 0, 0]), true);
  assert.equal(royalTombStageFinished([1, 2, 2], 1, [3, 0, 0]), false);
  assert.equal(royalTombStageFinished([1, 2, 2], 1, [0, 0, 0]), true);
  assert.equal(royalTombStageFinished([2, 2, 2], 1, [3, 0, 0]), true);
});

test("a laborer keeps its own row, takes a free matching row, or moves on", () => {
  const rows = [
    { stage: 1, walkerType: 4, walkerId: 0 },
    { stage: 2, walkerType: 4, walkerId: 7 },
    { stage: 1, walkerType: 5, walkerId: 0 },
  ];
  assert.deepEqual(royalTombWorkerRow(rows, 7, 4, 2, [0, 3, 0]), { index: 1, action: "work" });
  assert.deepEqual(royalTombWorkerRow(rows, 7, 4, 1, [2, 0, 0]), { index: 1, action: "next" });
  assert.deepEqual(royalTombWorkerRow(rows, 9, 4, 1, [2, 0, 0]), { index: 0, action: "attach" });
  assert.deepEqual(royalTombWorkerRow(rows, 9, 4, 1, [0, 0, 0]), { index: -1, action: "next" });
});

test("taking work counts down the stage and reports when it is empty", () => {
  const remaining = [2, 1, 0];
  assert.equal(royalTombTakeWork(remaining, 1), false);
  assert.equal(royalTombTakeWork(remaining, 2), true);
  assert.deepEqual(remaining, [1, 0, 0]);
});

test("advancing to the opening stage marks the neighbours open for workers", () => {
  const buildings = tombRecords(3, [1, 2, -1, -1, -1, -1]);
  buildings[10].royalTombProgress = RoyalTombStage.opensNeighbours - 1;
  const result = advanceRoyalTombPart(buildings, 10, 3, {
    victoryGoalsReached: () => false, progressOf: () => 0,
  });
  assert.equal(buildings[10].royalTombProgress, RoyalTombStage.opensNeighbours);
  assert.equal(buildings[11].royalTombProgress, 1);
  assert.equal(buildings[12].royalTombProgress, 1);
  assert.equal(buildings[11].tombCanTakeWorkers, 1);
  assert.deepEqual(result.updated, [10, 11, 12]);
  assert.equal(result.completed, false);
});

test("a part that finishes its last stage stops taking workers and can complete the tomb", () => {
  const buildings = tombRecords(2, [-1, -1, -1, -1, -1, -1]);
  buildings[10].royalTombProgress = RoyalTombStage.done - 1;
  buildings[10].tombCanTakeWorkers = 0;
  const hooks = { victoryGoalsReached: () => true, progressOf: () => RoyalTombStage.progressComplete };
  const result = advanceRoyalTombPart(buildings, 10, 2, hooks);
  assert.equal(buildings[10].royalTombProgress, RoyalTombStage.done);
  assert.equal(buildings[10].tombCanTakeWorkers, 0);
  assert.equal(result.completed, true);
  assert.equal(buildings[10].monumentStage, 1);
  assert.ok(result.updated.includes(10));
});

test("the tomb does not complete while the goals are missed or its progress is short", () => {
  const buildings = tombRecords(2, [-1, -1, -1, -1, -1, -1]);
  buildings[10].royalTombProgress = RoyalTombStage.done;
  const missed = advanceRoyalTombPart(buildings, 10, 2, {
    victoryGoalsReached: () => false, progressOf: () => RoyalTombStage.progressComplete,
  });
  assert.equal(missed.completed, false);
  const short = advanceRoyalTombPart(buildings, 10, 2, {
    victoryGoalsReached: () => true, progressOf: () => RoyalTombStage.progressComplete - 1,
  });
  assert.equal(short.completed, false);
});

test("completing a tomb fills its stock, finishes the parts past the ground and keeps the serial", () => {
  const buildings = tombRecords(3, [-1, -1, -1, -1, -1, -1]);
  buildings[11].royalTombChamberKind = TOMB_CHAMBER_GROUND;
  const ids = completeRoyalTomb(buildings, 10, 3);
  assert.deepEqual(ids, [10, 11, 12]);
  assert.equal(buildings[10].royalTombStock, RoyalTombStage.stockFull);
  assert.equal(buildings[10].royalTombProgress, RoyalTombStage.done);
  assert.equal(buildings[11].royalTombProgress, 0);
  assert.equal(buildings[12].serialNumber, TOMB_KEPT_SERIAL);
  assert.equal(buildings[12].royalTombCompletionShown, 1);
});

test("a tomb load raises the main part's stock, clears the busy flag and lists the tomb parts", () => {
  const buildings = tombRecords(3, [-1, -1, -1, -1, -1, -1]);
  buildings[12].royalTombBusy = 1;
  assert.equal(tombWantsGoods(buildings, 10), true);
  const result = deliverTombGoods(buildings, 12);
  assert.equal(result.main, 10);
  assert.equal(result.updated.length, ROYAL_TOMB_PART_COUNTS[BuildingType.SmallRoyalTomb]);
  assert.equal(result.updated[2], 12);
  assert.equal(buildings[10].royalTombStock, TOMB_LOAD_AMOUNT);
  assert.equal(buildings[12].royalTombBusy, 0);
  assert.equal(tombWantsGoods(buildings, 10), false);
});

test("a site that is not a royal tomb part takes no load", () => {
  const buildings = tombRecords(1, [-1, -1, -1, -1, -1, -1]);
  buildings[3] = { buildingType: BuildingType.Mausoleum, subtype: 0 };
  assert.equal(deliverTombGoods(buildings, 3), null);
  assert.equal(deliverTombGoods(buildings, 10).main, 10);
});

test("a tomb advances when goods arrive: the spot cost comes from the stock and the stage's work completes", () => {
  const buildings = tombRecords(2, [-1, -1, -1, -1, -1, -1]);
  const hooks = { victoryGoalsReached: () => false, progressOf: () => 0 };
  buildings[10].royalTombProgress = 1;
  buildings[10].royalTombRemainingWork = [2, 0, 0];
  assert.equal(spendTombSpot(buildings, 10), false);
  deliverTombGoods(buildings, 10);
  assert.equal(spendTombSpot(buildings, 10), true);
  assert.equal(buildings[10].royalTombStock, TOMB_LOAD_AMOUNT - TOMB_SPOT_COST);
  assert.equal(royalTombWorkUnit(buildings, 10, 2, hooks), null);
  const done = royalTombWorkUnit(buildings, 10, 2, hooks);
  assert.equal(done.completed, false);
  assert.equal(buildings[10].royalTombProgress, 2);
});

test("work on a part at stage 0 takes nothing", () => {
  const buildings = tombRecords(1, [-1, -1, -1, -1, -1, -1]);
  buildings[10].royalTombRemainingWork = [1, 0, 0];
  assert.equal(royalTombWorkUnit(buildings, 10, 1, { victoryGoalsReached: () => false, progressOf: () => 0 }), null);
  assert.equal(buildings[10].royalTombRemainingWork[0], 1);
});

test("the part tables list neighbours as signed offsets inside the tomb, so opening a chamber never leaves the records", () => {
  const sizes = {
    small: BuildingType.SmallRoyalTomb, medium: BuildingType.MediumRoyalTomb,
    large: BuildingType.LargeRoyalTomb, grand: BuildingType.GrandRoyalTomb,
  };
  for (const [name, type] of Object.entries(sizes)) {
    const count = ROYAL_TOMB_PART_COUNTS[type];
    const { neighbours } = ROYAL_TOMB_PART_DATA[name];
    assert.equal(neighbours.length, count * RoyalTombStage.neighbours);
    assert.ok(neighbours.every((offset) => offset >= -1 && offset < count), name);
    const buildings = tombRecords(count, Array.from(neighbours.slice(0, RoyalTombStage.neighbours)));
    buildings[10].royalTombProgress = RoyalTombStage.opensNeighbours - 1;
    buildings[10].tombCanTakeWorkers = 1;
    advanceRoyalTombPart(buildings, 10, count, { victoryGoalsReached: () => false, progressOf: () => 0 });
    assert.equal(buildings[11].tombCanTakeWorkers, 1);
    assert.equal(buildings[11].royalTombProgress, 1);
  }
});
