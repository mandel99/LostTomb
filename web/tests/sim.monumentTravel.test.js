import test from "node:test";
import assert from "node:assert/strict";
import {
  advanceMonumentTravel, beginMonumentTravel, MonumentWalkMode, snapMonumentWalkerToTarget, unitTargetDirection,
} from "../js/sim/monumentTravel.js";
import { ensureTileChain } from "../js/sim/tileChain.js";
import { MASTABA_PART_SHAPES, PYRAMID_PART_SHAPES } from "../js/sim/pyramidShapeData.js";

/** Builds a city state with a few part records and a building id grid. */
function cityWith(buildings, orientation = 0) {
  return { buildings, orientation, pyramidStyle: 4, gridStart: 0, grids: { buildingIds: new Int16Array(60000) }, walkers: [] };
}

/** Builds a walker record at a tile with zeroed travel fields. */
function walkerAt(x, y) {
  return {
    id: 1, x, y, gridOffset: 0, direction: 0, destinationX: 0, destinationY: 0, destinationGridOffset: 0,
    monumentFromBuilding: 0, monumentToBuilding: 0, monumentFromPosition: 0, monumentToPosition: 0,
    monumentTravelProgress: 0, monumentTravelLength: 0, monumentWalkMode: 0, waitTicks: 5,
  };
}

test("shape tables keep their native sizes", () => {
  assert.equal(PYRAMID_PART_SHAPES.length, 720);
  assert.equal(MASTABA_PART_SHAPES.length, 108);
  assert.deepEqual(PYRAMID_PART_SHAPES.slice(0, 8), [0, 3, 1, 2, 0, 7, 7, 3]);
});

test("target direction picks straight facings by slope and diagonals otherwise", () => {
  assert.equal(unitTargetDirection(0, 0, 0, -5), 0);
  assert.equal(unitTargetDirection(0, 0, 0, 5), 4);
  assert.equal(unitTargetDirection(0, 0, 5, 0), 2);
  assert.equal(unitTargetDirection(0, 0, -5, 0), 6);
  assert.equal(unitTargetDirection(0, 0, 5, 5), 3);
  assert.equal(unitTargetDirection(0, 0, 5, -5), 1);
  assert.equal(unitTargetDirection(0, 0, -5, 5), 5);
  assert.equal(unitTargetDirection(0, 0, -5, -5), 7);
  assert.equal(unitTargetDirection(0, 0, 1, 10), 4);
  assert.equal(unitTargetDirection(0, 0, 10, 1), 2);
});

test("begin travel swaps the legs, restarts the progress and sets the length and walk mode", () => {
  const part = { x: 10, y: 10, gridOffset: 2530, pyramidSizeVariant: 0, subtype: 0 };
  const walker = walkerAt(7, 6);
  walker.monumentToBuilding = 0;
  walker.monumentToPosition = 4;
  const state = cityWith([{ x: 0, y: 0, subtype: 0 }, null, null, null, null, part]);
  beginMonumentTravel(state, walker, 5, 9, true);
  assert.equal(walker.monumentToBuilding, 5);
  assert.equal(walker.monumentFromPosition, 4);
  assert.equal(walker.monumentToPosition, 9);
  assert.equal(walker.monumentTravelLength, 75);
  assert.equal(walker.monumentTravelProgress, 0);
  assert.equal(walker.destinationGridOffset, 2530);
  assert.equal(walker.direction, 3);
  assert.equal(walker.monumentWalkMode, MonumentWalkMode.legFirst);
  state.orientation = 4;
  beginMonumentTravel(state, walker, 5, 9, true);
  assert.equal(walker.monumentWalkMode, MonumentWalkMode.legSecond);
  walker.monumentWalkMode = 0;
  beginMonumentTravel(state, walker, 5, 9, false);
  assert.equal(walker.monumentWalkMode, 0);
});

test("advance travel without a source stands at the destination and reports completion at the length", () => {
  const part = { x: 6, y: 2, gridOffset: 0, pyramidSizeVariant: 0, subtype: 0 };
  const state = cityWith([{ x: 0, y: 0, subtype: 0 }, null, null, null, null, part]);
  const walker = walkerAt(0, 0);
  walker.monumentToBuilding = 5;
  walker.monumentTravelLength = 75;
  assert.equal(advanceMonumentTravel(state, walker, 1), false);
  assert.equal(walker.x, 6);
  assert.equal(walker.y, 2);
  assert.equal(walker.gridOffset, 6 + 2 * 228);
  assert.equal(advanceMonumentTravel(state, walker, 100), true);
  assert.equal(walker.monumentTravelProgress, 75);
  walker.monumentTravelLength = 0;
  assert.equal(advanceMonumentTravel(state, walker, 1), true);
});

test("advance travel between parts follows the line then probes the neighbors of the part under it", () => {
  const source = { x: 2, y: 2, gridOffset: 460 - 2, pyramidSizeVariant: 0, subtype: 0 };
  const destination = { x: 6, y: 2, gridOffset: 1000, pyramidSizeVariant: 0, subtype: 1 };
  const state = cityWith([{ x: 0, y: 0, subtype: 0 }, null, source, destination]);
  state.grids.buildingIds[460] = 3;
  state.grids.buildingIds[1002] = 2;
  const walker = walkerAt(2, 2);
  walker.monumentFromBuilding = 2;
  walker.monumentToBuilding = 3;
  walker.monumentTravelLength = 60;
  walker.monumentWalkMode = MonumentWalkMode.betweenParts;
  const hooks = [];
  const complete = advanceMonumentTravel(state, walker, 30, {
    detach: () => hooks.push("detach"), attach: () => hooks.push("attach"),
  });
  assert.equal(complete, false);
  assert.equal(walker.monumentTravelProgress, 30);
  assert.equal(walker.direction, 2);
  assert.equal(walker.x, 2);
  assert.equal(walker.y, 2);
  assert.equal(walker.gridOffset, 2 + 2 * 228);
  assert.deepEqual(hooks, []);
});

test("snap to target uses the current walker destination and the part position", () => {
  const part = { x: 6, y: 2, pyramidWorkColumn: 3, pyramidWorkRow: 2, subtype: 0 };
  const state = cityWith([{ x: 0, y: 0, subtype: 0 }, null, null, null, null, part]);
  const walker = walkerAt(1, 1);
  walker.monumentToBuilding = 5;
  const current = { destinationX: 9, destinationY: 8, destinationGridOffset: 1833 };
  snapMonumentWalkerToTarget(state, walker, current);
  assert.deepEqual([walker.x, walker.y, walker.gridOffset], [9, 8, 1833]);
  assert.equal(walker.monumentToPosition, 15);
  assert.equal(walker.waitTicks, 0);
});

test("a snapped walker leaves the tile chain of its old tile and joins the new one (WalkerDetachFromTile, WalkerAttachToTile)", () => {
  const part = { x: 6, y: 2, pyramidWorkColumn: 0, pyramidWorkRow: 0, subtype: 0 };
  const state = cityWith([{ x: 0, y: 0, subtype: 0 }, null, null, null, null, part]);
  state.grids.terrain = new Uint32Array(228 * 228);
  const walker = walkerAt(1, 1);
  walker.gridOffset = 229;
  walker.state = 1;
  walker.monumentToBuilding = 5;
  state.walkers = [null, walker];
  const chain = ensureTileChain(state);
  assert.equal(chain.gridHeads[229], 1);
  snapMonumentWalkerToTarget(state, walker, { destinationX: 9, destinationY: 8, destinationGridOffset: 1833 });
  assert.equal(chain.gridHeads[229], 0);
  assert.equal(chain.gridHeads[1833], 1);
});
