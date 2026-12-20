// Tests for the ferry crossings (js/sim/ferry.js): the shore pattern of a landing, the crossing scan, the water
// distance field and path, and the ferry boat update with stub hooks.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  shorePattern, scanCrossing, waterDistances, waterPath, createFerryBoatUpdate, FerryAction,
  NO_SHORE_PATTERN, FERRY_CAPACITY,
} from "../js/sim/ferry.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { WalkerState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { TERRAIN_WATER, TERRAIN_TREE } from "../js/sim/constructionRequirements.js";

/**
 * Builds an empty terrain grid with the given tiles flagged.
 * @param {Array<[number, number, number]>} tiles [x, y, flags] entries
 * @returns {{terrain: Uint32Array}} grids with the terrain flags
 */
function makeGrids(tiles) {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  for (const [x, y, flags] of tiles) terrain[gridIndex(x, y)] = flags;
  return { terrain };
}

test("shore pattern matches the water column beside a landing", () => {
  const grids = makeGrids([[5, 10, TERRAIN_WATER], [5, 11, TERRAIN_WATER]]);
  assert.equal(shorePattern(grids, WalkerDirection.top, 5, 10), 3);
});

test("shore pattern is refused on dry land", () => {
  assert.equal(shorePattern(makeGrids([]), WalkerDirection.top, 5, 10), NO_SHORE_PATTERN);
});

test("scan crosses a channel to the far shore", () => {
  const tiles = [[5, 11, TERRAIN_WATER]];
  for (let x = 5; x <= 10; x += 1) tiles.push([x, 10, TERRAIN_WATER]);
  const result = scanCrossing(makeGrids(tiles), WalkerDirection.top, 4, 10);
  assert.deepEqual(result.endpoint, { x: 10, y: 10 });
  assert.equal(result.direction, WalkerDirection.right);
});

test("scan stops at a tree in the water", () => {
  const tiles = [[5, 11, TERRAIN_WATER], [5, 10, TERRAIN_WATER], [6, 10, TERRAIN_WATER], [7, 10, TERRAIN_TREE | TERRAIN_WATER]];
  const result = scanCrossing(makeGrids(tiles), WalkerDirection.top, 4, 10);
  assert.equal(result.endpoint, null);
});

test("distance field and path lead along a straight channel", () => {
  const tiles = [];
  for (let x = 5; x <= 10; x += 1) tiles.push([x, 10, TERRAIN_WATER]);
  const { distances, reached } = waterDistances(makeGrids(tiles), { x: 5, y: 10 }, { x: 10, y: 10 });
  assert.equal(reached, true);
  assert.equal(distances[gridIndex(10, 10)], 6);
  const path = waterPath(distances, 10, 10);
  assert.deepEqual(path, [2, 2, 2, 2, 2]);
});

test("a blocked start tile reaches nothing", () => {
  const grids = makeGrids([[5, 10, TERRAIN_WATER]]);
  const { reached } = waterDistances(grids, { x: 5, y: 10 }, { x: 6, y: 10 }, (x, y) => x === 5 && y === 10);
  assert.equal(reached, false);
});

/**
 * Builds stub hooks for the boat update, with two landings and the recorded calls.
 * @param {{queue: number}} options queue size of the home landing
 * @returns {{hooks: Object, boarded: Array<number[]>}} hooks and the list of boarding calls
 */
function makeBoatHooks({ queue }) {
  const buildings = new Map([
    [1, { state: 0, numWorkers: 1, buildingType: 1, x: 3, y: 4, size: 1, ferryQueueId: 1, walkerId: 0, linkedFerryBuildingId: 2 }],
    [2, { state: 0, numWorkers: 1, buildingType: 1, x: 9, y: 4, size: 1, ferryQueueId: 2, walkerId: 0, linkedFerryBuildingId: 1 }],
  ]);
  const boarded = [];
  const hooks = {
    building: (id) => buildings.get(id) ?? null,
    walker: () => null,
    queueSize: (queueId) => (queueId === 1 ? queue : 0),
    boardPassengers: (walkerId, buildingId, count) => boarded.push([walkerId, buildingId, count]),
    passengerCount: () => 0,
    unload: () => {},
    waitSchedule: () => {},
    waterTileNextTo: () => ({ x: 6, y: 7 }),
    laborPercent: () => 50,
    endPath: () => {},
  };
  return { hooks, boarded };
}

/**
 * Builds a ferry boat walker record at the home landing.
 * @param {number} actionState the boat's starting action
 * @returns {Object} walker record
 */
function makeBoat(actionState) {
  return {
    id: 5, state: WalkerState.Alive, buildingId: 1, actionState, waitTicks: 0, direction: WalkerDirection.top,
    animationFrame: 0, ferryPathId: 0, x: 3, y: 5, destinationX: 0, destinationY: 0, sourceX: 0, sourceY: 0,
    criminalTargetId: 0, isBoat: 0,
  };
}

test("boat waits at a half-empty landing", () => {
  const { hooks, boarded } = makeBoatHooks({ queue: 2 });
  const boat = makeBoat(FerryAction.loading);
  createFerryBoatUpdate(hooks)({}, boat);
  assert.equal(boat.actionState, FerryAction.loading);
  assert.equal(boat.waitTicks, 1);
  assert.deepEqual(boarded, []);
});

test("boat loads a full queue and sails for the far landing", () => {
  const { hooks, boarded } = makeBoatHooks({ queue: FERRY_CAPACITY });
  const boat = makeBoat(FerryAction.loading);
  createFerryBoatUpdate(hooks)({}, boat);
  assert.deepEqual(boarded, [[5, 1, FERRY_CAPACITY]]);
  assert.equal(boat.actionState, FerryAction.toFarDock);
  assert.equal(boat.criminalTargetId, 2);
  assert.equal(boat.destinationX, 6);
  assert.equal(boat.destinationY, 7);
  assert.equal(boat.isBoat, 1);
});

test("boat with no passengers heads back to its home dock when idle", () => {
  const { hooks } = makeBoatHooks({ queue: 0 });
  const boat = makeBoat(FerryAction.idle);
  createFerryBoatUpdate(hooks)({}, boat);
  assert.equal(boat.actionState, FerryAction.toHomeDock);
});

test("a boat whose landing is gone dies", () => {
  const { hooks } = makeBoatHooks({ queue: 0 });
  const boat = makeBoat(FerryAction.idle);
  boat.buildingId = 99;
  createFerryBoatUpdate(hooks)({}, boat);
  assert.equal(boat.state, WalkerState.Dead);
});
