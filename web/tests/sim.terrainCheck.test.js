/** Tests of the terrain check of the next step (walkerRouteSlots.js checkNextTerrain) and of its use by the route tick. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { checkNextTerrain } from "../js/sim/walkerRouteSlots.js";
import { routeTick, setTerrainCheckHook, WalkerDirection } from "../js/sim/walkers.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";

const SIDE = 228;
const RIGHT = 2;
const TERRAIN_ROAD = 64;
const TERRAIN_BUILDING = 8;
const TERRAIN_WALL = 16384;

/**
 * Builds a state with a road row at y = 10 from x = 10 to 14.
 * @returns {Object} city state
 */
function makeState() {
  const terrain = new Uint32Array(SIDE * SIDE);
  const citizenRouting = new Int8Array(SIDE * SIDE).fill(-1);
  for (let x = 10; x <= 14; x += 1) {
    terrain[10 * SIDE + x] = TERRAIN_ROAD;
    citizenRouting[10 * SIDE + x] = 0;
  }
  return {
    grids: { terrain, citizenRouting, noncitizenRouting: new Int8Array(SIDE * SIDE), wallRouting: new Int8Array(SIDE * SIDE), buildingIds: new Uint16Array(SIDE * SIDE) },
    buildings: [null], walkers: [null], gridStart: 0,
  };
}

/**
 * Makes a walker on the first road tile that faces right.
 * @param {number} usage terrain usage
 * @returns {Object} walker record
 */
function makeWalker(usage = 0) {
  return { id: 1, type: 20, x: 10, y: 10, gridOffset: 10 * SIDE + 10, direction: RIGHT, terrainUsage: usage, state: WalkerState.Alive };
}

test("a road tile is open, a building or wall tile forces a reroute", () => {
  const state = makeState();
  const walker = makeWalker();
  checkNextTerrain(state, walker);
  assert.equal(walker.direction, RIGHT);
  state.grids.terrain[10 * SIDE + 11] = TERRAIN_BUILDING;
  checkNextTerrain(state, walker);
  assert.equal(walker.direction, WalkerDirection.reroute);
  walker.direction = RIGHT;
  state.grids.terrain[10 * SIDE + 11] = TERRAIN_WALL;
  checkNextTerrain(state, walker);
  assert.equal(walker.direction, WalkerDirection.reroute);
});

test("the walls usage reads the wall grid and the attack usage turns to the attack direction", () => {
  const state = makeState();
  const wall = makeWalker(4);
  state.grids.wallRouting[10 * SIDE + 11] = -1;
  checkNextTerrain(state, wall);
  assert.equal(wall.direction, WalkerDirection.reroute);
  const attacker = makeWalker(2);
  state.grids.noncitizenRouting[10 * SIDE + 11] = 3;
  const heat = [];
  state.tick = 4;
  state.walkerHooks = { addHeat: (s, tile, amount) => heat.push([tile, amount]) };
  checkNextTerrain(state, attacker);
  assert.equal(attacker.direction, 11);
  assert.equal(attacker.attackDirection, RIGHT);
  assert.deepEqual(heat, [[10 * SIDE + 11, 200]]);
  const blocked = makeWalker(2);
  state.grids.noncitizenRouting[10 * SIDE + 11] = -1;
  checkNextTerrain(state, blocked);
  assert.equal(blocked.direction, WalkerDirection.reroute);
});

/**
 * Adds a staffed ferry landing pair on the road row: landing 1 at the tile after the walker and landing 2 further on.
 * @param {Object} state city state
 * @returns {void}
 */
function addLandings(state) {
  state.buildings[1] = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.FerryLanding, numWorkers: 5, linkedFerryBuildingId: 2, ferryQueueId: 1, walkerId: 0 };
  state.buildings[2] = { id: 2, state: BuildingState.InUse, buildingType: BuildingType.FerryLanding, numWorkers: 5, linkedFerryBuildingId: 1, ferryQueueId: 2, walkerId: 0 };
  state.grids.terrain[10 * SIDE + 11] = TERRAIN_BUILDING;
  state.grids.buildingIds[10 * SIDE + 11] = 1;
  state.grids.terrain[10 * SIDE + 13] = TERRAIN_BUILDING;
  state.grids.buildingIds[10 * SIDE + 13] = 2;
  state.ferryQueues = [null, { passengers: [] }, { passengers: [] }];
}

test("a walker of a boarding kind queues for the ferry when its route reaches the linked landing", () => {
  const state = makeState();
  addLandings(state);
  const walker = makeWalker();
  walker.type = 4;
  walker.actionState = 1;
  state.walkers[1] = walker;
  const route = Uint8Array.from([RIGHT, RIGHT, RIGHT, RIGHT]);
  let detached = 0;
  const link = { progress: 0, length: 4, facingAt: (p) => route[p], detach: () => { detached += 1; }, advance() {} };
  checkNextTerrain(state, walker, link);
  assert.equal(walker.actionState, 7);
  assert.equal(walker.actionStateBeforeWait, 1);
  assert.deepEqual(state.ferryQueues[1].passengers, [1]);
  assert.equal(detached, 1);
});

test("a walker of a kind that does not board reroutes at a landing, one that walks on crosses it", () => {
  const state = makeState();
  addLandings(state);
  const rerouted = makeWalker();
  rerouted.type = 20;
  checkNextTerrain(state, rerouted, null);
  assert.equal(rerouted.direction, WalkerDirection.reroute);
  const walker = makeWalker();
  walker.type = 1;
  checkNextTerrain(state, walker, null);
  assert.equal(walker.direction, RIGHT);
});

test("the route tick passes the reroute of the terrain check on and keeps its route", () => {
  const state = makeState();
  setTerrainCheckHook(checkNextTerrain);
  try {
    const walker = { ...makeWalker(), progressOnTile: 14, destinationGridOffset: 10 * SIDE + 14, animationFrame: 0, previousDirection: RIGHT };
    state.grids.terrain[10 * SIDE + 11] = TERRAIN_BUILDING;
    routeTick(walker, state.grids, undefined, state);
    assert.equal(walker.direction, WalkerDirection.reroute);
    assert.equal(walker.state, WalkerState.Alive);
    state.grids.terrain[10 * SIDE + 11] = TERRAIN_ROAD;
    routeTick(walker, state.grids, undefined, state);
    assert.equal(walker.direction, RIGHT);
  } finally {
    setTerrainCheckHook(null);
  }
});
