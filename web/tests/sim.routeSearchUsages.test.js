/**
 * Tests of the fills of the attack, animal and legion usages and of the fighting test of the extended fills
 * (js/sim/routeSearch.js; native MapRoutingWeightedDistances, MapRoutingAnimalCanTravel, MapNoFightingFriendly).
 */
import { test } from "node:test";
import assert from "node:assert/strict";
import { nativeLandRoute, TerrainUsage } from "../js/sim/routeSearch.js";

const SIDE = 228;
const RIGHT = 2;
const BOTTOM = 4;
const FIGHTING = 5;

/**
 * Builds grids with a citizen grid, a noncitizen grid and a walker tile chain.
 * @param {number} cost routing class of the open rectangle
 * @returns {Object} grids with tileChain
 */
function makeGrids(cost = 0) {
  const citizenRouting = new Int8Array(SIDE * SIDE).fill(-1);
  const noncitizenRouting = new Int8Array(SIDE * SIDE).fill(-1);
  for (let y = 10; y <= 14; y += 1) {
    for (let x = 10; x <= 14; x += 1) {
      citizenRouting[y * SIDE + x] = cost;
      noncitizenRouting[y * SIDE + x] = cost;
    }
  }
  return {
    terrain: new Uint32Array(SIDE * SIDE), buildingIds: new Uint16Array(SIDE * SIDE), citizenRouting, noncitizenRouting,
    tileChain: { walkers: [null], gridHeads: new Int16Array(SIDE * SIDE) },
  };
}

/** Grid offset of the neighbour in each facing. */
const DELTA = [-SIDE, -SIDE + 1, 1, SIDE + 1, SIDE, SIDE - 1, -1, -SIDE - 1];

/**
 * Lists the tiles a route enters.
 * @param {number} start grid index of the start tile
 * @param {Uint8Array} path facings of the route
 * @returns {number[]} the grid indices after the start
 */
function cellsOf(start, path) {
  const cells = [];
  let cell = start;
  for (const facing of path) {
    cell += DELTA[facing];
    cells.push(cell);
  }
  return cells;
}

/**
 * Puts a fighting walker on a tile of the chain.
 * @param {Object} grids grids with the chain
 * @param {number} tile grid index
 * @param {number} friendly isFriendly value
 * @returns {void}
 */
function addFighter(grids, tile, friendly) {
  const id = grids.tileChain.walkers.length;
  grids.tileChain.walkers.push({ id, isFriendly: friendly, actionState: FIGHTING, nextWalkerIdOnSameTile: 0 });
  grids.tileChain.gridHeads[tile] = id;
}

test("the any usage does not enter a tile where a friendly soldier fights", () => {
  const grids = makeGrids();
  const start = 10 * SIDE + 10;
  const goal = 10 * SIDE + 12;
  assert.equal(nativeLandRoute(grids, start, goal, TerrainUsage.any).length, 2);
  addFighter(grids, 10 * SIDE + 11, 1);
  const path = nativeLandRoute(grids, start, goal, TerrainUsage.any);
  assert.ok(!cellsOf(start, path).includes(10 * SIDE + 11));
});

test("the roads usage ignores fighting, as its native fill does not test it", () => {
  const grids = makeGrids();
  addFighter(grids, 10 * SIDE + 11, 1);
  assert.equal(nativeLandRoute(grids, 10 * SIDE + 10, 10 * SIDE + 12, TerrainUsage.roads).length, 2);
});

test("the legion usage refuses classes 1 and 3 and tiles with friendly fighters", () => {
  const grids = makeGrids();
  const start = 10 * SIDE + 10;
  const goal = 10 * SIDE + 12;
  grids.citizenRouting[10 * SIDE + 11] = 3;
  assert.ok(!cellsOf(start, nativeLandRoute(grids, start, goal, TerrainUsage.legion)).includes(10 * SIDE + 11));
  grids.citizenRouting[10 * SIDE + 11] = 0;
  addFighter(grids, 10 * SIDE + 11, 0);
  assert.deepEqual(Array.from(nativeLandRoute(grids, start, goal, TerrainUsage.legion)), [RIGHT, RIGHT]);
  addFighter(grids, 10 * SIDE + 11, 1);
  assert.ok(!cellsOf(start, nativeLandRoute(grids, start, goal, TerrainUsage.legion)).includes(10 * SIDE + 11));
});

test("the animal usage tests fighting on the left step only", () => {
  const grids = makeGrids();
  const start = 10 * SIDE + 12;
  const goal = 10 * SIDE + 10;
  addFighter(grids, 10 * SIDE + 11, 1);
  const path = nativeLandRoute(grids, start, goal, TerrainUsage.animal);
  assert.ok(!cellsOf(start, path).includes(10 * SIDE + 11));
  const reverse = nativeLandRoute(grids, goal, start, TerrainUsage.animal);
  assert.deepEqual(Array.from(reverse), [RIGHT, RIGHT]);
});

test("the animal usage refuses classes 1 and 3", () => {
  const grids = makeGrids();
  for (let y = 10; y <= 14; y += 1) grids.citizenRouting[y * SIDE + 11] = 1;
  assert.equal(nativeLandRoute(grids, 10 * SIDE + 10, 10 * SIDE + 12, TerrainUsage.animal), null);
});

test("the attack usage walks the noncitizen grid by weighted cost and avoids tiles with enemy fighters", () => {
  const grids = makeGrids();
  const start = 10 * SIDE + 10;
  const goal = 12 * SIDE + 10;
  assert.deepEqual(Array.from(nativeLandRoute(grids, start, goal, TerrainUsage.attack)), [BOTTOM, BOTTOM]);
  addFighter(grids, 11 * SIDE + 10, 0);
  const around = nativeLandRoute(grids, start, goal, TerrainUsage.attack);
  assert.ok(!cellsOf(start, around).includes(11 * SIDE + 10));
});

test("the attack usage prefers a cheaper way around a class 3 tile and falls back to any nonnegative class", () => {
  const grids = makeGrids();
  const start = 10 * SIDE + 10;
  const goal = 10 * SIDE + 12;
  grids.noncitizenRouting[10 * SIDE + 11] = 3;
  const path = nativeLandRoute(grids, start, goal, TerrainUsage.attack);
  assert.ok(!cellsOf(start, path).includes(10 * SIDE + 11));
  grids.noncitizenRouting[10 * SIDE + 11] = 7;
  for (let y = 11; y <= 14; y += 1) grids.noncitizenRouting[y * SIDE + 11] = -1;
  assert.equal(nativeLandRoute(grids, start, goal, TerrainUsage.attack).length, 2);
});
