// Tests of the legion records carried between missions (missionStart.js storeMissionSavings).
import { test } from "node:test";
import assert from "node:assert/strict";
import { storeMissionSavings } from "../js/sim/missionStart.js";

test("the best legion of each kind is stored with its strength and member count", () => {
  const legion = (walkerType, strength, memberCount, legionId) => ({ state: 1, isLegion: 1, walkerType, strength, memberCount, legionId });
  const formations = [null, legion(12, 30, 9, 4), legion(12, 30, 12, 5), legion(11, 10, 3, 7), { state: 1, isLegion: 0, walkerType: 13, strength: 99 }];
  const context = {};
  storeMissionSavings(context, { city: { personalSavings: 5 }, formations });
  assert.equal(context.missionRecords.savings, 5);
  assert.deepEqual(context.missionRecords.legions, [
    { legionId: 5, experience: 30, soldiers: 12 },
    { legionId: 7, experience: 10, soldiers: 3 },
    { legionId: 255, experience: -1, soldiers: 0 },
  ]);
});
