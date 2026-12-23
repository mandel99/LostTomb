// Tests for the walker tick port (js/sim/walkers.js) on synthetic grids: tile steps, roaming, routes, images, removal.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  updateWalkers, moveToNextTile, chooseRoamDirection, roamTick, routeFirstDirection, routeTick, routeTicks, moveAtTypeSpeed,
  selectWalkerImage, speedScheduleStep, waitScheduleStep, WalkerDirection, WalkerType, ROAMING_TYPES, PROGRESS_PER_TILE, PROGRESS_MOVE_TILE,
} from "../js/sim/walkers.js";
import { WalkerState } from "../js/sim/cityState.js";

const SIZE = 228;
/** Road flag of the terrain grid (TerrainFlag.road). */
const ROAD = 64;

/**
 * Builds a terrain grid with the given road tiles.
 * @param {number[][]} roads [x, y] pairs of road tiles
 * @returns {{terrain: Uint32Array}} grids with only the terrain set
 */
function makeGrids(roads) {
  const terrain = new Uint32Array(SIZE * SIZE);
  for (const [x, y] of roads) terrain[y * SIZE + x] = ROAD;
  return { terrain };
}

/**
 * Builds a walker record with the fields the tick uses.
 * @param {number} x column of the tile
 * @param {number} y row of the tile
 * @param {Object} extra field overrides
 * @returns {Object} walker record
 */
function makeWalker(x, y, extra = {}) {
  return {
    type: WalkerType.priest, state: WalkerState.Alive, x, y, previousX: x, previousY: y,
    gridOffset: y * SIZE + x, direction: WalkerDirection.top, previousDirection: WalkerDirection.top,
    progressOnTile: 0, isOnRoad: 0, animationFrame: 0, imageId: 0,
    destinationX: 0, destinationY: 0, destinationGridOffset: 0,
    maxRoamLength: 50, roamLength: 0, roamChoseDestination: 1, roamRandomCounter: 0,
    roamTurnDirection: 0, roamTicksUntilTurn: 100, routeProgress: 0, routeLength: 0,
    ...extra,
  };
}

test("a move to the right steps one column and updates the grid offset and the road flag", () => {
  const grids = makeGrids([[11, 10]]);
  const walker = makeWalker(10, 10, { direction: WalkerDirection.right });
  moveToNextTile(walker, grids);
  assert.equal(walker.x, 11);
  assert.equal(walker.y, 10);
  assert.equal(walker.previousX, 10);
  assert.equal(walker.gridOffset, 10 * SIZE + 11);
  assert.equal(walker.isOnRoad, 1);
});

test("a move to the top-left diagonal updates both coordinates", () => {
  const grids = makeGrids([]);
  const walker = makeWalker(10, 10, { direction: WalkerDirection.topLeft });
  moveToNextTile(walker, grids);
  assert.equal(walker.x, 9);
  assert.equal(walker.y, 9);
  assert.equal(walker.gridOffset, 9 * SIZE + 9);
  assert.equal(walker.isOnRoad, 0);
});

test("a roaming walker moves onto the next road tile after the half-tile progress", () => {
  const grids = makeGrids([[10, 10], [10, 9]]);
  const walker = makeWalker(10, 10, { direction: WalkerDirection.top, previousDirection: WalkerDirection.top });
  for (let tick = 0; tick < PROGRESS_MOVE_TILE; tick += 1) roamTick(walker, grids);
  assert.equal(walker.y, 9);
  assert.equal(walker.progressOnTile, PROGRESS_MOVE_TILE);
});

test("a single road neighbour is chosen at the tile end", () => {
  const grids = makeGrids([[10, 10], [11, 10]]);
  const walker = makeWalker(10, 10, { previousDirection: WalkerDirection.top });
  assert.equal(chooseRoamDirection(walker, grids), WalkerDirection.right);
});

test("a dead end leads back along the only road, and a crossing avoids the road behind the walker", () => {
  const dead = makeGrids([[10, 10], [10, 9]]);
  assert.equal(chooseRoamDirection(makeWalker(10, 10, { previousDirection: WalkerDirection.bottom }), dead),
    WalkerDirection.top);
  const crossing = makeGrids([[10, 10], [10, 9], [11, 10], [9, 10]]);
  const next = chooseRoamDirection(makeWalker(10, 10, { previousDirection: WalkerDirection.top,
    roamRandomCounter: 0 }), crossing);
  assert.equal(next, WalkerDirection.top);
});

test("a roaming walker at the end of a tile with no road ahead uses up its roam and stays alive (native count <= 0)", () => {
  const grids = makeGrids([[10, 10]]);
  const walker = makeWalker(10, 10, { previousDirection: WalkerDirection.top, progressOnTile: PROGRESS_PER_TILE - 1 });
  roamTick(walker, grids);
  assert.equal(walker.state, WalkerState.Alive);
  assert.equal(walker.roamLength, walker.maxRoamLength);
});

test("a patrolling walker without a precomputed destination tile still walks to its patrol target", () => {
  const grids = makeGrids([[10, 10], [10, 9], [10, 8], [10, 7]]);
  const walker = makeWalker(10, 10, { roamChoseDestination: 0, destinationGridOffset: 0, destinationX: 10, destinationY: 7,
    direction: WalkerDirection.top, previousDirection: WalkerDirection.top });
  const start = walker.gridOffset;
  for (let tick = 0; tick < 40; tick += 1) roamTick(walker, grids, { grids, figureSpeeds: { [walker.type]: 6 } });
  assert.notEqual(walker.gridOffset, start);
  assert.equal(walker.state, WalkerState.Alive);
});

test("a roaming walker that starts from a finished route begins to roam", () => {
  const grids = makeGrids([[10, 10], [10, 9]]);
  const walker = makeWalker(10, 10, { roamChoseDestination: 0, direction: WalkerDirection.arrived,
    previousDirection: WalkerDirection.top, roamLength: 9 });
  roamTick(walker, grids);
  assert.equal(walker.roamChoseDestination, 1);
  assert.equal(walker.roamLength, 0);
  assert.equal(walker.direction, WalkerDirection.top);
});

test("the route search finds the first step of a road path and reports unreachable goals", () => {
  const roads = [];
  for (let x = 10; x <= 14; x += 1) roads.push([x, 10]);
  const grids = makeGrids(roads);
  const start = 10 * SIZE + 10;
  assert.equal(routeFirstDirection(grids, start, 10 * SIZE + 14), WalkerDirection.right);
  assert.equal(routeFirstDirection(grids, start, 50 * SIZE + 50), -1);
});

test("a routed walker walks to its destination and is marked arrived", () => {
  const roads = [];
  for (let x = 10; x <= 12; x += 1) roads.push([x, 10]);
  const grids = makeGrids(roads);
  const walker = makeWalker(10, 10, { type: 85, direction: WalkerDirection.arrived,
    destinationGridOffset: 10 * SIZE + 12 });
  for (let tick = 0; tick < 100 && walker.gridOffset !== 10 * SIZE + 12; tick += 1) routeTick(walker, grids);
  assert.equal(walker.gridOffset, 10 * SIZE + 12);
  /* The arrival is recognised at the end of the tile, not when the half tile step reaches it. */
  assert.equal(walker.direction, WalkerDirection.right);
  for (let tick = 0; tick < PROGRESS_PER_TILE && walker.direction !== WalkerDirection.arrived; tick += 1) routeTick(walker, grids);
  assert.equal(walker.direction, WalkerDirection.arrived);
});

test("a routed walker with no route to its destination is lost and left to its action", () => {
  const grids = makeGrids([[10, 10]]);
  const walker = makeWalker(10, 10, { type: 85, destinationGridOffset: 40 * SIZE + 40 });
  for (let tick = 0; tick < 2 * PROGRESS_PER_TILE; tick += 1) routeTick(walker, grids);
  assert.equal(walker.direction, WalkerDirection.lost);
  assert.equal(walker.state, WalkerState.Alive);
});

test("route ticks clear the move mode, also when the schedule takes no step", () => {
  const grids = makeGrids([[10, 10], [11, 10], [12, 10]]);
  const state = { grids, walkerMoveMode: 1 };
  routeTicks(makeWalker(10, 10, { destinationGridOffset: 10 * SIZE + 12 }), grids, 0, undefined, state);
  assert.equal(state.walkerMoveMode, 0);
  const slow = makeWalker(10, 10, { type: 85, destinationGridOffset: 10 * SIZE + 12 });
  const fast = makeWalker(10, 10, { type: 85, destinationGridOffset: 10 * SIZE + 12 });
  for (let tick = 0; tick < 5; tick += 1) {
    moveAtTypeSpeed({ grids }, slow, undefined, 6);
    moveAtTypeSpeed({ grids }, fast, undefined, 12);
  }
  assert.ok(fast.gridOffset > slow.gridOffset || fast.progressOnTile > slow.progressOnTile);
});

test("the image of a walker is its group base plus facing and animation frame", () => {
  const walker = makeWalker(10, 10, { direction: WalkerDirection.right, animationFrame: 5 });
  assert.equal(selectWalkerImage(walker, { base: 1000, frames: 4 }), 1000 + 2 * 4 + 1);
  const arrived = makeWalker(10, 10, { direction: WalkerDirection.arrived, previousDirection: 4, animationFrame: 0 });
  assert.equal(selectWalkerImage(arrived, { base: 1000, frames: 4 }), 1000 + 4 * 4);
});

test("updateWalkers moves roamers, walks routed walkers, skips dead ones and sets images of grouped types", () => {
  const roads = [];
  for (let x = 10; x <= 12; x += 1) roads.push([x, 10]);
  const grids = makeGrids(roads);
  const roamer = makeWalker(10, 10, { type: WalkerType.taxCollector, direction: WalkerDirection.right,
    previousDirection: WalkerDirection.right });
  const routed = makeWalker(10, 10, { type: 85, direction: WalkerDirection.arrived, progressOnTile: PROGRESS_PER_TILE,
    destinationGridOffset: 10 * SIZE + 12 });
  const dead = makeWalker(10, 10, { state: WalkerState.Unused, destinationGridOffset: 10 * SIZE + 12 });
  const state = {
    grids, walkers: [undefined, roamer, routed, dead],
    walkerImageGroups: { [WalkerType.taxCollector]: { base: 500, frames: 2 } },
  };
  for (let tick = 0; tick < PROGRESS_MOVE_TILE + 1; tick += 1) updateWalkers(state);
  assert.equal(roamer.x, 11);
  assert.equal(routed.gridOffset, 10 * SIZE + 11);
  assert.equal(dead.gridOffset, 10 * SIZE + 10);
  assert.equal(roamer.imageId, 500 + WalkerDirection.right * 2 + 1);
  assert.equal(routed.imageId, 0);
});

test("updateWalkers does nothing without the terrain grids", () => {
  const walker = makeWalker(10, 10, { direction: WalkerDirection.right });
  updateWalkers({ walkers: [undefined, walker] });
  assert.equal(walker.x, 10);
});

test("the roaming types are the service walkers of the roam table", () => {
  assert.ok(ROAMING_TYPES.includes(WalkerType.taxCollector));
  assert.ok(!ROAMING_TYPES.includes(85));
});

/**
 * Advance callback that records the steps it was asked for and returns them.
 * @param {Object} walker walker record (unused)
 * @param {number} steps steps requested
 * @returns {number} the steps requested
 */
function echoSteps(walker, steps) {
  return steps;
}

test("speed mode 0, 6 and 12 advance by a fixed count and keep the phase", () => {
  const walker = { speedPhase: 2 };
  assert.equal(speedScheduleStep(walker, 0, echoSteps), 0);
  assert.equal(speedScheduleStep(walker, 6, echoSteps), 1);
  assert.equal(speedScheduleStep(walker, 12, echoSteps), 2);
  assert.equal(walker.speedPhase, 2);
});

test("speed mode 3 steps on every second tick", () => {
  const walker = { speedPhase: 0 };
  assert.equal(speedScheduleStep(walker, 3, echoSteps), 1);
  assert.equal(speedScheduleStep(walker, 3, echoSteps), 0);
  assert.equal(speedScheduleStep(walker, 3, echoSteps), 1);
});

test("speed mode 4 steps while the phase is below its threshold, then resets", () => {
  const walker = { speedPhase: 0 };
  assert.equal(speedScheduleStep(walker, 4, echoSteps), 1);
  assert.equal(walker.speedPhase, 1);
  assert.equal(speedScheduleStep(walker, 4, echoSteps), 1);
  assert.equal(speedScheduleStep(walker, 4, echoSteps), 0);
  assert.equal(walker.speedPhase, 0);
});

test("a wait schedule advances once every interval ticks and resets its counter past 100", () => {
  const walker = { waitTicks: 0 };
  assert.equal(waitScheduleStep(walker, 2, echoSteps), 1);
  assert.equal(waitScheduleStep(walker, 2, echoSteps), 1);
  assert.equal(walker.waitTicks, 2);
  const fast = { waitTicks: 100 };
  assert.equal(waitScheduleStep(fast, 1, echoSteps), 1);
  assert.equal(waitScheduleStep(fast, 1, echoSteps), 1);
  assert.equal(waitScheduleStep({ waitTicks: 99 }, 4, echoSteps), 25);
  const reset = { waitTicks: 101 };
  assert.equal(waitScheduleStep(reset, 2, echoSteps), 51);
  assert.equal(reset.waitTicks, 0);
});
