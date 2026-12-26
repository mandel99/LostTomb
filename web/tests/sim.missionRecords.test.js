// Tests of the records carried between missions (js/sim/missionRecords.js; the store and the apply of js/sim/missionStart.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { applyMissionRecords, carriedSavings, storeMissionSavings } from "../js/sim/missionStart.js";
import {
  LEGION_KINDS, NO_LEGION, createMissionRecords, encodeMissionRecords, loadMissionRecords, missionRecordsOf, resetMissionRecords,
} from "../js/sim/missionRecords.js";

test("the best legion of each kind is stored with its strength and member count", () => {
  const legion = (walkerType, strength, memberCount, legionId) => ({ state: 1, isLegion: 1, walkerType, strength, memberCount, legionId });
  const formations = [null, legion(12, 30, 9, 4), legion(12, 30, 12, 5), legion(11, 10, 3, 7), { state: 1, isLegion: 0, walkerType: 13, strength: 99 }];
  const context = {};
  storeMissionSavings(context, { city: { personalSavings: 5 }, formations });
  assert.equal(context.missionRecords.finished.savings, 5);
  assert.deepEqual(context.missionRecords.finished.legions, [
    { legionId: 5, experience: 30, soldiers: 12 },
    { legionId: 7, experience: 10, soldiers: 3 },
    { legionId: 255, experience: -1, soldiers: 0 },
  ]);
});

test("a program that has just started holds empty records, and the menu reset keeps the finished savings", () => {
  const context = {};
  const records = missionRecordsOf(context);
  assert.equal(missionRecordsOf(context), records, "the records are made once");
  assert.deepEqual(records, createMissionRecords());
  assert.deepEqual(records.started.legions, new Array(LEGION_KINDS).fill({ legionId: 0, experience: 0, soldiers: 0 }));
  records.finished.savings = 40;
  records.started.savings = 9;
  resetMissionRecords(context);
  assert.equal(records.finished.savings, 40);
  assert.equal(records.started.savings, 0);
  for (const record of [records.started, records.finished]) assert.deepEqual(record.legions, new Array(LEGION_KINDS).fill({ ...NO_LEGION }));
});

test("a game file brings the savings and the first legion of the started record", () => {
  const context = {};
  const records = missionRecordsOf(context);
  Object.assign(records.started.legions[0], { legionId: 1, experience: 2, soldiers: 3 });
  Object.assign(records.started.legions[1], { legionId: 4, experience: 5, soldiers: 6 });
  const data = Uint8Array.from([7, 0, 0, 0, 2, 0, 0, 0, 30, 0, 0, 0]);
  const state = {};
  loadMissionRecords(context, state, { version: 160, sections: { missionRecords: { data } } });
  assert.equal(records.started.savings, 7);
  assert.deepEqual(records.started.legions[0], { legionId: 2, experience: 30, soldiers: 3 });
  assert.deepEqual(records.started.legions[1], { legionId: 4, experience: 5, soldiers: 6 });
  // The city reads the records of the program, and its message flag is the program's.
  assert.equal(state.carriedLegions, records.started.legions);
  assert.equal(state.finishedLegions, records.finished.legions);
  state.tutorialLegionsMessagePosted = 1;
  assert.equal(records.legionsMessagePosted, 1);
  // The saved part is written back over the loaded bytes.
  records.started.legions[0].experience = -1;
  assert.deepEqual([...encodeMissionRecords(data.slice(), records.started)], [7, 0, 0, 0, 2, 0, 0, 0, 255, 255, 255, 255]);
  // A file older than the records resets them.
  loadMissionRecords(context, {}, { version: 153, sections: { missionRecords: { data } } });
  assert.equal(records.started.savings, 0);
  assert.deepEqual(records.started.legions[1], { ...NO_LEGION });
});

test("a start takes the legions of the finished mission only when the mission keeps them", () => {
  /** Records of a program whose finished mission left savings and an infantry legion. */
  const filled = () => {
    const records = createMissionRecords();
    records.finished.savings = 50;
    Object.assign(records.finished.legions[0], { legionId: 3, experience: 9, soldiers: 20 });
    return records;
  };
  /** Starts a mission whose record options are the given text. */
  const startWith = (options) => {
    const context = { texts: { get: () => options }, profile: null, missionRecords: filled() };
    const state = {};
    const savings = carriedSavings(context, 1);
    applyMissionRecords(context, { state, grids: {}, models: {}, missionId: 1 });
    return { context, state, savings };
  };
  const kept = startWith("1,1,0,0");
  assert.equal(kept.savings, 50);
  assert.equal(kept.context.missionRecords.started.savings, 0);
  assert.deepEqual(kept.state.carriedLegions[0], { legionId: 3, experience: 9, soldiers: 20 });
  assert.notEqual(kept.state.carriedLegions[0], kept.context.missionRecords.finished.legions[0], "the started record is a copy");
  assert.equal(kept.state.tutorialLegionsMessagePosted, 0);
  const cleared = startWith("0,0,0,0");
  assert.equal(cleared.savings, 0);
  assert.deepEqual(cleared.state.carriedLegions, new Array(LEGION_KINDS).fill({ ...NO_LEGION }));
  assert.deepEqual(cleared.context.missionRecords.finished.legions[0], { legionId: 3, experience: 9, soldiers: 20 }, "the finished record stays");
  assert.equal(cleared.state.tutorialLegionsMessagePosted, 1);
});
