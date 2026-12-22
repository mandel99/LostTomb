/** Tests of the closest road search of the migrants and the kingdom access (sim/migration.js roadNear). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { roadNear } from "../js/sim/migration.js";

const SIDE = 228;
const ROAD = 64;
const WATER = 4;

/**
 * Builds a city with the given road tiles and network labels.
 * @param {Array<[number, number, number]>} roads column, row and network label of each road
 * @returns {Object} city state for roadNear
 */
function city(roads) {
  const terrain = new Uint32Array(SIDE * SIDE);
  const roadNetwork = new Uint8Array(SIDE * SIDE);
  for (const [x, y, label] of roads) {
    terrain[y * SIDE + x] = ROAD;
    roadNetwork[y * SIDE + x] = label;
  }
  return { grids: { terrain, roadNetwork }, mapWidth: 100, mapHeight: 100, gridStart: 0, largestRoadNetworks: [{ id: 2 }, { id: 1 }] };
}

test("the radius grows from one tile before a farther road counts", () => {
  const state = city([[10, 7, 2], [12, 9, 1]]);
  // The house at (10, 10) of size 1: radius 1 covers columns 9 to 11 and rows 9 to 11 and finds no road.
  assert.equal(roadNear(state, 10, 10, 1, 1), -1);
  assert.equal(roadNear(state, 10, 10, 1, 2), 9 * SIDE + 12);
  assert.equal(roadNear(state, 11, 10, 1, 2), 9 * SIDE + 12, "the network of rank 1 at radius 1");
  assert.equal(roadNear(state, 10, 9, 1, 2), 7 * SIDE + 10, "radius 2 reaches the best ranked network first");
});

test("a better ranked network wins over the first road in scan order, and a water road does not count", () => {
  const state = city([[9, 9, 1], [11, 11, 2]]);
  assert.equal(roadNear(state, 10, 10, 1, 1), 11 * SIDE + 11);
  state.grids.terrain[11 * SIDE + 11] |= WATER;
  assert.equal(roadNear(state, 10, 10, 1, 1), 9 * SIDE + 9);
});
