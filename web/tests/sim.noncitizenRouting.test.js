/**
 * Tests of the route kinds of walkers.js: the road-only search of service roamers, the citizen grid of destination
 * walkers and the noncitizen grid of enemies (routingGrids.js noncitizenCostAt).
 */
import { test } from "node:test";
import assert from "node:assert/strict";
import { routeFirstDirection, RouteKind } from "../js/sim/walkers.js";
import { noncitizenCostAt } from "../js/sim/routingGrids.js";

const SIDE = 228;
const ROAD = 64;
const BLOCKED = -1;
const RIGHT = 2;
const DOWN = 4;

/** Builds city grids of open ground with the given road cells and routing values. */
function makeGrids(roadCells, citizenValue, noncitizenValue = null) {
  const cells = SIDE * SIDE;
  const terrain = new Int32Array(cells);
  for (const cell of roadCells) terrain[cell] = ROAD;
  const citizenRouting = new Int8Array(cells).fill(citizenValue);
  const grids = { terrain, citizenRouting };
  if (noncitizenValue) grids.noncitizenRouting = noncitizenValue(cells);
  return grids;
}

test("road kind walks road tiles only, even when the citizen grid is open", () => {
  const grids = makeGrids([0, 1, 2], BLOCKED);
  assert.equal(routeFirstDirection(grids, 0, 2, RouteKind.road), RIGHT);
  assert.equal(routeFirstDirection(grids, 0, 2, RouteKind.citizen), -1);
});

test("citizen kind uses the citizen grid over open ground", () => {
  const grids = makeGrids([], 0);
  assert.equal(routeFirstDirection(grids, 0, 2, RouteKind.citizen), RIGHT);
  assert.equal(routeFirstDirection(grids, 0, 2, RouteKind.road), -1);
});

test("noncitizen kind routes around a blocked noncitizen tile", () => {
  const grids = makeGrids([], 0, (cells) => {
    const grid = new Int8Array(cells).fill(0);
    grid[1] = BLOCKED;
    return grid;
  });
  assert.equal(routeFirstDirection(grids, 0, 2, RouteKind.noncitizen), DOWN);
});

test("noncitizen cost blocks water tiles and keeps road and open ground cheap", () => {
  const state = {
    grids: {
      terrain: new Int32Array(SIDE * SIDE),
      buildingIds: new Int16Array(SIDE * SIDE),
    },
    buildings: [],
    mapOrigin: 0,
    mapWidth: SIDE,
    mapHeight: SIDE,
  };
  state.grids.terrain[1] = ROAD;
  state.grids.terrain[2] = 4;
  assert.equal(noncitizenCostAt(state, 1), 0);
  assert.equal(noncitizenCostAt(state, 2), BLOCKED);
  assert.equal(noncitizenCostAt(state, 3), 0);
});
