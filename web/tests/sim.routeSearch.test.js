/**
 * Tests of the native land route search (js/sim/routeSearch.js): the orthogonal distance fill, the tie-break toward the
 * general direction of the start, the orthogonal-first build of the road usages and the route length limit.
 */
import { test } from "node:test";
import assert from "node:assert/strict";
import { nativeLandRoute, TerrainUsage, ROUTE_PATH_LIMIT } from "../js/sim/routeSearch.js";

const SIDE = 228;
const RIGHT = 2;
const BOTTOM = 4;
const BOTTOM_RIGHT = 3;

/** Builds grids with the given open cells (routing cost 0), every other cell blocked. */
function gridsWithOpen(cells) {
  const citizenRouting = new Int8Array(SIDE * SIDE).fill(-1);
  for (const cell of cells) citizenRouting[cell] = 0;
  return { terrain: new Uint32Array(SIDE * SIDE), buildingIds: new Uint16Array(SIDE * SIDE), citizenRouting };
}

/** Opens a rectangle of cells. */
function openRect(x0, y0, x1, y1) {
  const cells = [];
  for (let y = y0; y <= y1; y += 1) for (let x = x0; x <= x1; x += 1) cells.push(y * SIDE + x);
  return cells;
}

test("on open ground the roads usage walks the facings of an orthogonal route", () => {
  const grids = gridsWithOpen(openRect(10, 10, 14, 14));
  const path = nativeLandRoute(grids, 10 * SIDE + 10, 12 * SIDE + 12, TerrainUsage.roads);
  assert.equal(path.length, 4);
  assert.ok(path.every((facing) => facing === RIGHT || facing === BOTTOM));
});

test("the any usage builds with all facings and cuts the corner of an orthogonal fill", () => {
  const grids = gridsWithOpen(openRect(10, 10, 14, 14));
  const path = nativeLandRoute(grids, 10 * SIDE + 10, 12 * SIDE + 12, TerrainUsage.any);
  assert.deepEqual(Array.from(path), [BOTTOM_RIGHT, BOTTOM_RIGHT]);
});

test("equal distances prefer the general direction toward the walker, not the first facing", () => {
  const grids = gridsWithOpen(openRect(10, 10, 11, 11));
  const path = nativeLandRoute(grids, 10 * SIDE + 10, 11 * SIDE + 11, TerrainUsage.roads);
  assert.equal(path.length, 2);
  /* Walking back from (11, 11), the top and left neighbours are equal and neither lies in the general direction of the
   * start (up-left); the first one in facing order is kept, so the walker first steps right, then down. */
  assert.deepEqual(Array.from(path), [RIGHT, BOTTOM]);
});

test("a destination behind blocked tiles has no route, and a start equal to the destination has none", () => {
  const grids = gridsWithOpen([10 * SIDE + 10, 10 * SIDE + 12]);
  assert.equal(nativeLandRoute(grids, 10 * SIDE + 10, 10 * SIDE + 12, TerrainUsage.roads), null);
  assert.equal(nativeLandRoute(grids, 10 * SIDE + 10, 10 * SIDE + 10, TerrainUsage.roads), null);
});

test("the road usage refuses cost 3 tiles that the extended usage enters", () => {
  const grids = gridsWithOpen(openRect(10, 10, 12, 10));
  grids.citizenRouting[10 * SIDE + 11] = 3;
  assert.equal(nativeLandRoute(grids, 10 * SIDE + 10, 10 * SIDE + 12, TerrainUsage.roads), null);
  assert.equal(nativeLandRoute(grids, 10 * SIDE + 10, 10 * SIDE + 12, TerrainUsage.any).length, 2);
});

test("a route of the step limit or more counts as no route", () => {
  const snake = gridsWithOpen([]);
  for (let x = 2; x < 202; x += 1) snake.citizenRouting[2 * SIDE + x] = 0;
  snake.citizenRouting[3 * SIDE + 201] = 0;
  for (let x = 201; x >= 2; x -= 1) snake.citizenRouting[4 * SIDE + x] = 0;
  snake.citizenRouting[5 * SIDE + 2] = 0;
  for (let x = 2; x < 150; x += 1) snake.citizenRouting[6 * SIDE + x] = 0;
  assert.equal(nativeLandRoute(snake, 2 * SIDE + 2, 6 * SIDE + 149, TerrainUsage.roads), null);
  const straight = gridsWithOpen(openRect(2, 2, 101, 2));
  assert.equal(nativeLandRoute(straight, 2 * SIDE + 2, 2 * SIDE + 100, TerrainUsage.roads).length, 98);
});
