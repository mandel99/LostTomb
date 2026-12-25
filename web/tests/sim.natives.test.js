/** Tests of the indigenous natives (sim/natives.js): the guard state machine, the hut and meeting links, the spawn delay,
 * the missionary calm and the per-cycle counters. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  updateIndigenousNative, linkNativeHuts, pacifyNativeBuilding, beginNativeCycle, stepNativeSpawns,
  IndigenousNativeAction, INDIGENOUS_NATIVE_TYPE,
} from "../js/sim/natives.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { WalkerDirection } from "../js/sim/walkers.js";

/** Cells of the native 228 by 228 grid; the ring search of a hut reads its tiles, so the fixture covers the grid. */
const GRID_CELLS = 228 * 228;

/**
 * Builds a small city with one native hut linked to a meeting place and one guard walker in the hut.
 * @param {Object} [options] overrides: restless flag, city guards target, and the guard's action state
 * @returns {{state: Object, hut: Object, guard: Object}} the city state, the hut and the guard
 */
function makeCity(options = {}) {
  const buildings = Array.from({ length: 8 }, () => ({ state: BuildingState.Unused, buildingType: 0, x: 0, y: 0, size: 1 }));
  const hut = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.NativeHut, x: 10, y: 10, size: 1, subtype: 2, walkerId: 1, walkerSpawnDelay: 0, houseSentiment: 100 };
  const meeting = { id: 2, state: BuildingState.InUse, buildingType: BuildingType.NativeMeeting, x: 12, y: 10, size: 2, houseSentiment: 100 };
  buildings[1] = hut;
  buildings[2] = meeting;
  const guard = {
    id: 1, state: WalkerState.Alive, type: INDIGENOUS_NATIVE_TYPE, buildingId: 1, gridOffset: 0, direction: WalkerDirection.arrived,
    previousDirection: 0, attackDirection: 0, actionState: options.actionState ?? IndigenousNativeAction.atRest, animationFrame: 0,
    waitTicks: 0, sourceX: 10, sourceY: 10, destinationGridOffset: 0, criminalTargetId: 0,
  };
  const state = {
    buildings, walkers: [null, guard], grids: { terrain: new Array(GRID_CELLS).fill(0) }, gridStart: 0, orientation: 0,
    city: { attackingNatives: 0, lawBreach: 0, nativesRestless: options.restless ? 1 : 0 },
    cityGuards: options.cityGuards,
  };
  return { state, hut, guard };
}

test("a guard on a blocked tile dies", () => {
  const { state, guard } = makeCity();
  state.grids.terrain[0] = 65540;
  updateIndigenousNative(state, guard);
  assert.equal(guard.state, WalkerState.Dead);
});

test("a guard whose hut no longer holds it dies", () => {
  const { state, guard, hut } = makeCity();
  hut.walkerId = 0;
  updateIndigenousNative(state, guard);
  assert.equal(guard.state, WalkerState.Dead);
});

test("a guard going to alert breaches the law and counts an attacking native", () => {
  const { state, guard } = makeCity({ actionState: IndigenousNativeAction.goingToAlert });
  updateIndigenousNative(state, guard);
  assert.equal(state.city.lawBreach, 10);
  assert.equal(state.city.attackingNatives, 1);
  assert.equal(guard.terrainUsage, 2);
  assert.equal(guard.actionState, IndigenousNativeAction.atRest);
});

test("a restless city sends the guard to the city guards after its rest", () => {
  const cityGuards = { x: 20, y: 21, buildingId: 9 };
  const { state, guard } = makeCity({ restless: true, cityGuards });
  guard.direction = WalkerDirection.top;
  guard.waitTicks = 11;
  updateIndigenousNative(state, guard);
  assert.equal(guard.actionState, IndigenousNativeAction.goingToAlert);
  assert.deepEqual([guard.destinationX, guard.destinationY], [20, 21]);
  assert.equal(guard.destinationGridOffset, 0);
  assert.equal(guard.criminalTargetId, 9);
});

test("a calm city keeps the guard at rest before the rest interval passes", () => {
  const { state, guard } = makeCity();
  guard.direction = WalkerDirection.top;
  updateIndigenousNative(state, guard);
  assert.equal(guard.actionState, IndigenousNativeAction.atRest);
  assert.equal(guard.waitTicks, 1);
  assert.equal(guard.destinationGridOffset, 0);
});

test("a hut links to the nearest meeting place by the larger axis distance", () => {
  const { state, hut } = makeCity();
  state.buildings[3] = { id: 3, state: BuildingState.InUse, buildingType: BuildingType.NativeMeeting, x: 10, y: 9, size: 2 };
  linkNativeHuts(state);
  assert.equal(hut.subtype, 3);
});

test("a hut with no meeting place keeps no link", () => {
  const { state, hut } = makeCity();
  state.buildings[2].state = BuildingState.Unused;
  state.buildings[2].buildingType = 0;
  hut.subtype = 0;
  linkNativeHuts(state);
  assert.equal(hut.subtype, 0);
});

test("a missionary calms a native building and ignores other buildings", () => {
  const { hut } = makeCity();
  assert.equal(pacifyNativeBuilding(hut), true);
  assert.equal(hut.houseSentiment, 0);
  assert.equal(pacifyNativeBuilding({ buildingType: BuildingType.NativeMeeting }), true);
  assert.equal(pacifyNativeBuilding({ buildingType: 0 }), false);
});

test("the cycle resets attacking natives and counts down the law breach", () => {
  const { state } = makeCity();
  state.city.attackingNatives = 3;
  state.city.lawBreach = 2;
  beginNativeCycle(state);
  assert.equal(state.city.attackingNatives, 0);
  assert.equal(state.city.lawBreach, 1);
});

test("a hut sends its guard out on the free tile beside it, without a road", () => {
  const { state, hut, guard } = makeCity();
  hut.walkerId = 0;
  guard.state = WalkerState.Unused;
  for (let i = 0; i < 4; i += 1) stepNativeSpawns(state);
  assert.equal(hut.walkerId, 0);
  assert.equal(hut.walkerSpawnDelay, 4);
  stepNativeSpawns(state);
  assert.equal(hut.walkerId, 1);
  assert.equal(hut.walkerSpawnDelay, 0);
  const spawned = state.walkers[1];
  assert.deepEqual([spawned.type, spawned.x, spawned.y, spawned.sourceX, spawned.sourceY], [INDIGENOUS_NATIVE_TYPE, 10, 9, 10, 9]);
  assert.deepEqual([spawned.actionState, spawned.buildingId], [IndigenousNativeAction.atRest, 1]);
});

test("a hut that finds the walker table full clears its slot and restarts its delay", () => {
  const { state, hut } = makeCity();
  hut.walkerId = 0;
  for (let i = 0; i < 5; i += 1) stepNativeSpawns(state);
  assert.equal(hut.walkerId, 0);
  assert.equal(hut.walkerSpawnDelay, 0);
});
