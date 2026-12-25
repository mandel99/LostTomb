/** Tests of the road networks (sim/roadNetworks.js): flood fill labels, ranking, citizen classes and the ramp rule. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  ROAD_NETWORK_RANKS, TERRAIN_ACCESS_RAMP, TERRAIN_ROAD, TERRAIN_WATER, roadNetworkAt, updateRoadNetworks,
} from "../js/sim/roadNetworks.js";

const SIDE = 228;

/**
 * Builds a city state with a flat terrain grid, a map of 10 by 10 tiles and the given road tiles.
 * @param {number[][]} roads [x, y] tiles that carry a road
 * @param {Object} [extra] extra grid fields (citizenRouting) and terrain overrides
 * @returns {Object} city state
 */
function stateWithRoads(roads, extra = {}) {
  const terrain = new Uint32Array(SIDE * SIDE);
  for (const [x, y] of roads) terrain[y * SIDE + x] = TERRAIN_ROAD;
  return { grids: { terrain, ...extra }, mapOrigin: 0, mapWidth: 10, mapHeight: 10 };
}

test("two separate road segments form two regions ranked by size", () => {
  const state = stateWithRoads([[2, 2], [3, 2], [4, 2], [5, 2], [2, 8], [3, 8]]);
  const ranks = updateRoadNetworks(state);
  assert.equal(ranks.length, ROAD_NETWORK_RANKS);
  assert.equal(ranks[0].size, 4);
  assert.equal(ranks[1].size, 2);
  assert.equal(ranks[2].size, 0);
  assert.equal(state.roadNetworkCount, 2);
  const first = roadNetworkAt(state.grids, 2 * SIDE + 2);
  assert.equal(roadNetworkAt(state.grids, 2 * SIDE + 5), first);
  assert.notEqual(roadNetworkAt(state.grids, 8 * SIDE + 2), first);
  assert.equal(state.largestRoadNetworks, ranks);
});

test("the ranked regions are the rows of the city record, which a save holds", () => {
  const state = stateWithRoads([[2, 2], [3, 2], [4, 2], [2, 8]]);
  state.city = { largestRoadNetworks: Array.from({ length: ROAD_NETWORK_RANKS }, () => ({ id: 9, size: 99 })) };
  const ranks = updateRoadNetworks(state);
  assert.equal(state.city.largestRoadNetworks, ranks);
  assert.deepEqual(state.city.largestRoadNetworks.slice(0, 3), [{ id: 1, size: 3 }, { id: 2, size: 1 }, { id: 0, size: 0 }]);
  state.grids.terrain[2 * SIDE + 5] = TERRAIN_ROAD;
  updateRoadNetworks(state);
  assert.deepEqual(state.city.largestRoadNetworks[0], { id: 1, size: 4 }, "a road tile more counts at the next rebuild");
});

test("water road tiles and empty tiles are not labelled", () => {
  const state = stateWithRoads([[2, 2], [3, 2]]);
  state.grids.terrain[2 * SIDE + 4] = TERRAIN_ROAD | TERRAIN_WATER;
  state.grids.terrain[2 * SIDE + 3] = TERRAIN_ROAD;
  updateRoadNetworks(state);
  assert.equal(roadNetworkAt(state.grids, 2 * SIDE + 4), 0);
  assert.equal(roadNetworkAt(state.grids, 2 * SIDE + 9), 0);
  assert.notEqual(roadNetworkAt(state.grids, 2 * SIDE + 3), 0);
});

test("a citizen class 2 tile without the access ramp splits the network", () => {
  const citizenRouting = new Int8Array(SIDE * SIDE).fill(-1);
  for (const x of [2, 3, 4]) citizenRouting[2 * SIDE + x] = 0;
  citizenRouting[2 * SIDE + 3] = 2;
  const state = stateWithRoads([[2, 2], [3, 2], [4, 2]], { citizenRouting });
  const ranks = updateRoadNetworks(state);
  assert.equal(ranks[0].size, 2);
  assert.equal(ranks[1].size, 1);
  state.grids.terrain[2 * SIDE + 3] = TERRAIN_ROAD | TERRAIN_ACCESS_RAMP;
  const joined = updateRoadNetworks(state);
  assert.equal(joined[0].size, 3);
  assert.equal(state.roadNetworkCount, 1);
});

test("an empty map yields no regions and no ranks", () => {
  const state = stateWithRoads([]);
  const ranks = updateRoadNetworks(state);
  assert.equal(state.roadNetworkCount, 0);
  assert.ok(ranks.every((rank) => rank.size === 0));
});
