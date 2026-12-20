// Tests for the sphinx work spots, the work camp laborer spawn and the sled walker helpers.
import { test } from "node:test";
import assert from "node:assert/strict";
import { sphinxWorkPercentages, SphinxWalkerType } from "../js/sim/sphinxWork.js";
import { campDelayLimit, campSpawnTick, MAX_CAMP_LABORERS } from "../js/sim/workCamp.js";
import { leaderKeepsSled, sledFollowGap, sledImageGroup, sledFacing, SledAction, SledWalkerType } from "../js/sim/sledWalkers.js";
import { ResourceId } from "../js/sim/buildMenu.js";

test("sphinx percentages count spots past the current stage per trade", () => {
  const spots = [
    { stage: 1, walkerType: SphinxWalkerType.carpenter },
    { stage: 3, walkerType: SphinxWalkerType.carpenter },
    { stage: 0, walkerType: SphinxWalkerType.stoneMason },
    { stage: 2, walkerType: SphinxWalkerType.stoneMason },
    { stage: 1, walkerType: SphinxWalkerType.stoneMason },
  ];
  const r = sphinxWorkPercentages(spots, 2);
  assert.equal(r.carpenters, 2);
  assert.equal(r.carpentersDone, 1);
  assert.equal(r.carpenterPercent, 50);
  assert.equal(r.masons, 3);
  assert.equal(r.masonsDone, 2);
  assert.equal(r.masonPercent, 66);
});

test("sphinx percentages are zero for a trade without spots", () => {
  const r = sphinxWorkPercentages([], 1);
  assert.equal(r.carpenterPercent, 0);
  assert.equal(r.masonPercent, 0);
});

test("camp delay limit follows the laborer share bands", () => {
  assert.equal(campDelayLimit(100), 3);
  assert.equal(campDelayLimit(75), 7);
  assert.equal(campDelayLimit(50), 15);
  assert.equal(campDelayLimit(25), 29);
  assert.equal(campDelayLimit(1), 47);
  assert.equal(campDelayLimit(0), -1);
});

test("camp spawns a laborer after the delay and resets its counter", () => {
  const camp = { walkerSpawnDelay: 0, assignedWalkerCount: 0 };
  const spawns = [];
  for (let tick = 0; tick < 8; tick += 1) spawns.push(campSpawnTick(camp, 75));
  assert.equal(spawns.indexOf(true), 7);
  assert.equal(camp.assignedWalkerCount, 1);
  assert.equal(camp.walkerSpawnDelay, 0);
});

test("camp stops spawning at the laborer maximum and below one percent", () => {
  const full = { walkerSpawnDelay: 0, assignedWalkerCount: MAX_CAMP_LABORERS };
  assert.equal(campSpawnTick(full, 100), false);
  assert.equal(full.walkerSpawnDelay, 0);
  const idle = { walkerSpawnDelay: 0, assignedWalkerCount: 0 };
  assert.equal(campSpawnTick(idle, 0), false);
  assert.equal(idle.walkerSpawnDelay, 0);
});

test("laborers hauling to a monument keep their sled and other actions do not", () => {
  assert.equal(leaderKeepsSled({ type: SledWalkerType.laborer, actionState: 17 }), true);
  assert.equal(leaderKeepsSled({ type: SledWalkerType.laborer, actionState: 6 }), true);
  assert.equal(leaderKeepsSled({ type: SledWalkerType.laborer, actionState: 8 }), false);
  assert.equal(leaderKeepsSled({ type: SledWalkerType.sledPuller, actionState: SledAction.following }), true);
  assert.equal(leaderKeepsSled({ type: SledWalkerType.sledPuller, actionState: 1 }), false);
});

test("sled gap is twelve unless it is unloading", () => {
  assert.equal(sledFollowGap(0, 2, 0), 12);
  assert.equal(sledFollowGap(SledAction.unloading, 1, 0), 12);
  assert.equal(sledFollowGap(SledAction.unloading, 0, 10), 1);
  assert.equal(sledFollowGap(SledAction.unloading, 1, 4), 8);
});

test("sled image group depends on cargo and motion", () => {
  assert.equal(sledImageGroup(ResourceId.PlainStone, true), 213);
  assert.equal(sledImageGroup(ResourceId.PlainStone, false), 206);
  assert.equal(sledImageGroup(ResourceId.Copper, false), 686);
  assert.equal(sledImageGroup(ResourceId.Wood, true), 218);
  assert.equal(sledImageGroup(ResourceId.Wood, false), 211);
});

test("sled facing wraps into eight directions", () => {
  assert.equal(sledFacing(1, 3), 6);
  assert.equal(sledFacing(7, 0), 7);
});
