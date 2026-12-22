/** Tests of the native guard and missionary port (sim/natives.js, sim/walkerSpawn.js): the ring search of the post and
 * the water gate, the fight and corpse hooks, the guard images, the missionary visit and the mission post spawn. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  updateIndigenousNative, permittedNeighbourTile, missionaryVisit, stepNativeSpawns, IndigenousNativeAction,
  INDIGENOUS_NATIVE_TYPE,
} from "../js/sim/natives.js";
import { spawnMissionary, SpawnWalkerType } from "../js/sim/walkerSpawn.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { NATIVE_SENTRY_IMAGE_GROUP, ENEMY_CORPSE_OFFSETS } from "../js/sim/walkerImages.js";
import { roadRingStep } from "../js/sim/ringTables.js";
import { TERRAIN_BUILDING, TERRAIN_ROAD } from "../js/sim/constructionRequirements.js";

/** Cells of the native 228 by 228 grid. */
const GRID_STRIDE = 228;
const GRID_CELLS = GRID_STRIDE * GRID_STRIDE;
/** Action state of a fighting walker and of a dying walker (WalkerActionIds.h). */
const FIGHTING = 5;
const DYING = 4;

/**
 * Builds a city with a grid of blocked tiles, so only the tiles a test opens are permitted.
 * @param {Object} [extra] fields merged into the state
 * @returns {Object} the city state with grids, buildings, walkers and figure speeds
 */
function makeGridState(extra = {}) {
  return {
    buildings: [null], walkers: [null], grids: { terrain: new Array(GRID_CELLS).fill(TERRAIN_BUILDING), buildingIds: new Array(GRID_CELLS).fill(0) },
    gridStart: 0, mapOrigin: 0, mapWidth: GRID_STRIDE, mapHeight: GRID_STRIDE, city: { population: 100, attackingNatives: 0, lawBreach: 0 },
    ...extra,
  };
}

/**
 * Builds a native guard in a linked hut on a grid of blocked tiles, with the given action state.
 * @param {number} actionState walker action state
 * @returns {{state: Object, hut: Object, guard: Object}} state, hut and guard records
 */
function makeGuard(actionState) {
  const state = makeGridState();
  state.imageGroupBases = { [NATIVE_SENTRY_IMAGE_GROUP]: 9000 };
  const hut = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.NativeHut, x: 10, y: 10, size: 1, subtype: 0, walkerId: 1, walkerSpawnDelay: 0 };
  state.buildings[1] = hut;
  const guard = {
    id: 1, state: WalkerState.Alive, type: INDIGENOUS_NATIVE_TYPE, buildingId: 1, gridOffset: 10 * GRID_STRIDE + 10,
    direction: WalkerDirection.arrived, previousDirection: 0, attackDirection: 0, actionState, animationFrame: 0, waitTicks: 0,
    combatDelay: 0, sourceX: 10, sourceY: 10, destinationGridOffset: 0, criminalTargetId: 0,
  };
  state.walkers[1] = guard;
  return { state, hut, guard };
}

test("the post ring takes the first permitted tile in ring order, skipping blocked tiles", () => {
  const state = makeGridState();
  const x = 10;
  const y = 10;
  state.buildings[2] = { id: 2 };
  const base = y * GRID_STRIDE + x;
  state.grids.terrain[base - GRID_STRIDE] = TERRAIN_BUILDING;
  state.grids.terrain[base + 1] = TERRAIN_ROAD;
  const tile = permittedNeighbourTile(state, x, y, 1);
  assert.deepEqual(tile, { x: x + roadRingStep(1, 1)[0], y: y + roadRingStep(1, 1)[1] });
  assert.deepEqual(tile, { x: 11, y: 10 });
});

test("an open ground tile is permitted as well as a road tile", () => {
  const state = makeGridState();
  state.grids.terrain[10 * GRID_STRIDE + 10 - GRID_STRIDE] = 0;
  assert.deepEqual(permittedNeighbourTile(state, 10, 10, 1), { x: 10, y: 9 });
});

test("a footprint with no permitted ring tile has no post tile", () => {
  assert.equal(permittedNeighbourTile(makeGridState(), 10, 10, 1), null);
});

test("a hut whose ring holds no permitted tile does not count its spawn delay", () => {
  const { state, hut } = makeGuard(IndigenousNativeAction.atRest);
  hut.subtype = 2;
  state.buildings[2] = { id: 2, state: BuildingState.InUse, buildingType: BuildingType.NativeMeeting, x: 12, y: 10, size: 2 };
  state.walkers[1].state = WalkerState.Unused;
  hut.walkerId = 0;
  stepNativeSpawns(state);
  assert.equal(hut.walkerSpawnDelay, 0);
});

test("a fighting guard runs the melee hook of the soldiers", () => {
  const { state, guard } = makeGuard(FIGHTING);
  let calls = 0;
  state.soldierHooks = { melee: () => { calls += 1; } };
  updateIndigenousNative(state, guard);
  assert.equal(calls, 1);
});

test("a dying guard runs the corpse wait hook and keeps its dying image", () => {
  const { state, guard } = makeGuard(DYING);
  let calls = 0;
  state.soldierHooks = { corpseTick: () => { calls += 1; } };
  guard.waitTicks = 6;
  updateIndigenousNative(state, guard);
  assert.equal(calls, 1);
  const frame = guard.imageId - 9000;
  assert.equal(frame, 240 + ENEMY_CORPSE_OFFSETS[3]);
});

test("a fighting guard image adds the combat frame steps after the combat delay", () => {
  const { state, guard } = makeGuard(FIGHTING);
  state.soldierHooks = { melee: () => {} };
  guard.combatDelay = 14;
  updateIndigenousNative(state, guard);
  assert.equal(guard.imageId - 9000, 192 + 8);
});

test("a missionary visit calms native buildings within four tiles only", () => {
  const state = makeGridState();
  const near = { id: 1, buildingType: BuildingType.NativeHut, houseSentiment: 50 };
  const far = { id: 2, buildingType: BuildingType.NativeMeeting, houseSentiment: 50 };
  const house = { id: 3, buildingType: BuildingType.Road, houseSentiment: 50 };
  state.buildings.push(near, far, house);
  state.grids.buildingIds[10 * GRID_STRIDE + 14] = 1;
  state.grids.buildingIds[10 * GRID_STRIDE + 15] = 2;
  state.grids.buildingIds[10 * GRID_STRIDE + 11] = 3;
  assert.equal(missionaryVisit(state, 10, 10), 1);
  assert.equal(near.houseSentiment, 0);
  assert.equal(far.houseSentiment, 50);
  assert.equal(house.houseSentiment, 50);
});

test("a mission post with road access sends a missionary after its delay", () => {
  const state = makeGridState();
  const post = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.MissionPost, x: 10, y: 10, size: 1, player: 0, walkerId: 0, walkerSpawnDelay: 0 };
  state.buildings[1] = post;
  state.walkers = [null, { state: WalkerState.Unused }];
  state.grids.terrain[10 * GRID_STRIDE + 11] = TERRAIN_ROAD;
  assert.equal(spawnMissionary(state, post), 0);
  const walkerId = spawnMissionary(state, post);
  assert.notEqual(walkerId, 0);
  assert.equal(state.walkers[walkerId].type, SpawnWalkerType.missionary);
  assert.equal(post.walkerId, walkerId);
});

test("a mission post without a city population sends no missionary", () => {
  const state = makeGridState({ city: { population: 0 } });
  const post = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.MissionPost, x: 10, y: 10, size: 1, player: 0, walkerId: 0, walkerSpawnDelay: 5 };
  state.buildings[1] = post;
  state.grids.terrain[10 * GRID_STRIDE + 11] = TERRAIN_ROAD;
  assert.equal(spawnMissionary(state, post), 0);
  assert.equal(post.walkerSpawnDelay, 5);
});
