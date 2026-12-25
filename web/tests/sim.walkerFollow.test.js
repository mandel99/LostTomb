// Tests for the follow-closely step: a follower stays a fixed number of ticks behind its leader, takes the leader's
// facing and animation frame, and keeps the tile chain.
import { test } from "node:test";
import assert from "node:assert/strict";
import { WalkerState } from "../js/sim/cityState.js";
import { ensureTileChain } from "../js/sim/tileChain.js";
import { followClosely } from "../js/sim/walkerFollow.js";
import { createWalkerRecord } from "../js/sim/walkerSpawn.js";
import { routeTick, WalkerDirection } from "../js/sim/walkers.js";

/** Row length of the city grid. */
const GRID_SIZE = 228;
/** Road flag bit of the terrain grid. */
const ROAD_FLAG = 64;
/** Ticks the follower stays behind the leader. */
const DELAY = 7;
/** Ticks the leader walks. */
const WALK_TICKS = 140;

/**
 * Builds a city state with a road row and a leader that walks along it, plus a follower on the leader's tile.
 * @returns {{state: Object, leader: Object, follower: Object}} the scenario
 */
function makeScenario() {
  const walkers = [{ state: WalkerState.Unused }];
  for (let k = 0; k < 8; k++) walkers.push({ state: WalkerState.Unused });
  const terrain = new Uint32Array(GRID_SIZE * GRID_SIZE);
  for (let x = 0; x < 60; x++) terrain[10 * GRID_SIZE + x] = ROAD_FLAG;
  const state = { walkers, grids: { terrain }, gridStart: 0, mapOrigin: 0 };
  ensureTileChain(state);
  const leader = walkers[createWalkerRecord(state, { type: 85, x: 2, y: 10, direction: 0, owner: 0, maxRoamLength: 0 })];
  const follower = walkers[createWalkerRecord(state, { type: 96, x: 2, y: 10, direction: 0, owner: 0, maxRoamLength: 0 })];
  leader.destinationX = 50;
  leader.destinationY = 10;
  return { state, leader, follower };
}

test("a follower steps onto its leader's tile seven ticks later and takes its facing", () => {
  const { state, leader, follower } = makeScenario();
  let checked = 0;
  for (let tick = 0; tick < WALK_TICKS; tick++) {
    routeTick(leader, state.grids);
    leader.animationFrame = tick % 12;
    followClosely(state, follower, leader, 1, DELAY);
    assert.equal(follower.animationFrame, leader.animationFrame, "the follower copies the animation frame");
    if (tick > 30 && leader.progressOnTile === 0) {
      assert.equal(follower.x, leader.x, "the follower stands on the leader's tile when its progress restarts");
      assert.equal(follower.gridOffset, leader.gridOffset);
      assert.equal(follower.direction, leader.direction);
      checked += 1;
    }
  }
  assert.ok(checked >= 5, "several tiles were compared");
  assert.notEqual(leader.direction, WalkerDirection.lost);
});

test("a follower stays a tile list member of the tile it stands on", () => {
  const { state, leader, follower } = makeScenario();
  const chain = state.grids.tileChain;
  for (let tick = 0; tick < WALK_TICKS; tick++) {
    routeTick(leader, state.grids);
    followClosely(state, follower, leader, 1, DELAY);
    let id = chain.gridHeads[follower.gridOffset];
    let found = false;
    while (id !== 0 && !found) {
      found = id === follower.id;
      id = state.walkers[id].nextWalkerIdOnSameTile;
    }
    assert.ok(found, `tick ${tick}: the follower is in the list of its tile`);
  }
});

test("a follower that is on a monument while its leader is not leaves the monument", () => {
  const { state, leader, follower } = makeScenario();
  follower.monumentWalkMode = 2;
  leader.monumentWalkMode = 0;
  followClosely(state, follower, leader, 1, DELAY);
  assert.equal(follower.monumentWalkMode, 0);
});

test("a follower off a monument counts its progress while its leader climbs one", () => {
  const { state, leader, follower } = makeScenario();
  leader.monumentWalkMode = 3;
  follower.progressOnTile = 0;
  for (let tick = 0; tick < 8; tick++) followClosely(state, follower, leader, 1, DELAY);
  assert.equal(follower.progressOnTile, 8, "the follower waits while its progress is at most eight");
});
