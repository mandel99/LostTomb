import { test } from "node:test";
import assert from "node:assert/strict";
import { WALKER_UPDATES, MinorWalkerType } from "../js/sim/walkerTypes/minorWalkers.js";
import { WalkerState } from "../js/sim/cityState.js";

test("a schoolchild is removed after 21 ticks", () => {
  const walker = { id: 1, type: MinorWalkerType.schoolchild, state: WalkerState.Alive, waitTicks: 21 };
  WALKER_UPDATES[MinorWalkerType.schoolchild]({}, walker);
  assert.equal(walker.state, WalkerState.Alive);
  assert.equal(walker.imageOffset, 23);
  WALKER_UPDATES[MinorWalkerType.schoolchild]({}, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

test("a fishing spot rests on its last frame and starts again", () => {
  const state = { rng: { advance: () => ({}) }, crtRandom: null, crtSeed: 1 };
  const walker = { id: 1, type: MinorWalkerType.fishingSpot, animationFrame: 24, waitTicks: 0, fishingRestTicks: 0 };
  for (let tick = 0; tick < 25; tick += 1) WALKER_UPDATES[MinorWalkerType.fishingSpot](state, walker);
  assert.equal(walker.animationFrame, 0);
  WALKER_UPDATES[MinorWalkerType.fishingSpot](state, walker);
  assert.equal(walker.animationFrame, 1);
  assert.ok(walker.fishingRestTicks < 100);
});
