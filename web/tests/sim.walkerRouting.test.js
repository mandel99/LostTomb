// Tests for the native routing grids used by walker route search (js/sim/walkers.js routeFirstDirection) and the wall
// routing grid (js/sim/routingGrids.js buildWallRouting).
import { test } from "node:test";
import assert from "node:assert/strict";
import { routeFirstDirection, RouteKind, WalkerDirection } from "../js/sim/walkers.js";
import { citizenRouteEnterable, buildWallRouting } from "../js/sim/routingGrids.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** Terrain flags of the fixtures (native TerrainFlags.h). */
const ROAD = 64;
const RUBBLE = 4096;
const WALL = 16384;
const GATEHOUSE = 32768;

/**
 * Builds a grid pair with every tile blocked except the given open cells.
 * @param {number[]} open grid indices that are open ground with the given citizen cost
 * @param {number} cost citizen routing value of the open cells
 * @returns {{terrain: Uint32Array, citizenRouting: Int8Array}} grids for the route search
 */
function gridsWithOpen(open, cost) {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  const citizenRouting = new Int8Array(MAP_SIDE * MAP_SIDE).fill(-1);
  for (const index of open) citizenRouting[index] = cost;
  return { terrain, citizenRouting };
}

test("citizen enterability follows the native class rules", () => {
  assert.equal(citizenRouteEnterable(0, 0), true);
  assert.equal(citizenRouteEnterable(4, 0), true);
  assert.equal(citizenRouteEnterable(5, 0), false);
  assert.equal(citizenRouteEnterable(-3, 0), true);
  assert.equal(citizenRouteEnterable(-1, 0), false);
  assert.equal(citizenRouteEnterable(-1, RUBBLE), true);
  assert.equal(citizenRouteEnterable(-4, 0), false);
});

test("citizen route fill is orthogonal; the road usage builds orthogonal steps, the any usage may cut a corner", () => {
  const start = 10 * MAP_SIDE + 10;
  const target = 11 * MAP_SIDE + 11;
  const diagonalOnly = gridsWithOpen([start, target], 0);
  assert.equal(routeFirstDirection(diagonalOnly, start, target), -1);
  const around = gridsWithOpen([start, start + 1, start + MAP_SIDE + 1, target], 0);
  assert.equal(routeFirstDirection(around, start, target, RouteKind.road), WalkerDirection.right);
  assert.equal(routeFirstDirection(around, start, target, RouteKind.citizen), WalkerDirection.bottomRight);
});

test("citizen route search passes rubble of class -1 and refuses blocked tiles", () => {
  const start = 20 * MAP_SIDE + 20;
  const target = start + 2;
  const grids = gridsWithOpen([start, target], 0);
  grids.citizenRouting[start + 1] = -1;
  assert.equal(routeFirstDirection(grids, start, target), -1);
  grids.terrain[start + 1] = RUBBLE;
  assert.equal(routeFirstDirection(grids, start, target), WalkerDirection.right);
});

test("wall routing grid marks gatehouses and walls with three wall neighbours as passable", () => {
  const origin = 0;
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  const top = 5 * MAP_SIDE + 5;
  // Orientation top (0): the neighbours are the tile one row down and its two side tiles.
  terrain[top] = WALL;
  terrain[top + MAP_SIDE] = WALL;
  terrain[top + MAP_SIDE + 1] = WALL;
  terrain[top + MAP_SIDE - 1] = WALL;
  terrain[top + 1] = WALL;
  const short = 9 * MAP_SIDE + 9;
  terrain[short] = WALL;
  terrain[short + MAP_SIDE] = WALL;
  const gate = 7 * MAP_SIDE + 7;
  terrain[gate] = GATEHOUSE;
  const state = {
    grids: { terrain, buildingIds: new Uint16Array(terrain.length) },
    mapOrigin: origin, mapWidth: MAP_SIDE, mapHeight: MAP_SIDE, mapOrientation: 0,
  };
  const walls = buildWallRouting(state);
  assert.equal(walls[top], 0);
  assert.equal(walls[gate], 0);
  assert.equal(walls[short], -1);
  assert.equal(state.grids.wallRouting, walls);
});
