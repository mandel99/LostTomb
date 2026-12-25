// Tests for the laborer levelling states (js/sim/pyramidLevelling.js, pyramidTileStage.js, walkerRouteSlots.js): the claim-aware
// corner search, the retarget, the cross-country walk, the level wait and the route slots.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { findLevelTile, PREP_DONE } from "../js/sim/pyramidPrep.js";
import { effectiveTileStage, levelWaitTicks, LEVEL_WAIT_TICKS } from "../js/sim/pyramidTileStage.js";
import {
  advanceCrossCountry, findFreeLevelTile, levelWait, retargetLaborer,
} from "../js/sim/pyramidLevelling.js";
import { detachRouteSlot, routeToDestination, slotMoveTick } from "../js/sim/walkerRouteSlots.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { LaborerAction, LABORER_TYPE } from "../js/sim/laborerWalkers.js";

/** Row length of the city grid. */
const GRID_ROW = 228;
/** Parts of a size-0 pyramid (native pyramidPartCounts[0]). */
const PART_COUNT = 16;
/** A stage past the last levelling stage, so a part drops out of the corner search. */
const DONE_STAGE = 11;
/** Terrain flag of a road tile. */
const ROAD = 64;
/** Pixels of one tile. */
const TILE_PIXELS = 15;

/**
 * City state with a size-0 pyramid at tile (10, 10): the root is in its first levelling stage and every other part is past
 * levelling.
 * @returns {Object} state with buildings, walkers and grids
 */
function levellingCity() {
  const buildings = [{ state: BuildingState.Unused }];
  const buildingIds = new Int16Array(GRID_ROW * GRID_ROW);
  for (let subtype = 0; subtype < PART_COUNT; subtype += 1) {
    const x = 10 + (subtype % 4) * 2;
    const y = 10 + Math.floor(subtype / 4) * 2;
    buildings.push({
      state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype, pyramidSizeVariant: 0, x, y,
      gridOffset: y * GRID_ROW + x, pyramidWorkPhase: subtype === 0 ? 2 : DONE_STAGE, pyramidPrepMask: subtype === 0 ? 0 : PREP_DONE,
      pyramidWorkerId: 0, monumentRemainingBlocks: 0,
    });
    for (const [dx, dy] of [[0, 0], [1, 0], [0, 1], [1, 1]]) buildingIds[(y + dy) * GRID_ROW + x + dx] = buildings.length - 1;
  }
  return {
    buildings, walkers: [null], gridStart: 0, pyramidStyle: PyramidStyle.pyramid,
    grids: { terrain: new Uint32Array(GRID_ROW * GRID_ROW), buildingIds },
  };
}

/**
 * Adds a laborer on a tile.
 * @param {Object} state city state
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {Object} the laborer record
 */
function addLaborer(state, x, y) {
  const walker = {
    id: state.walkers.length, type: LABORER_TYPE, state: WalkerState.Alive, x, y, gridOffset: y * GRID_ROW + x,
    crossCountryX: x * TILE_PIXELS, crossCountryY: y * TILE_PIXELS, direction: WalkerDirection.arrived, previousDirection: 0,
    progressOnTile: TILE_PIXELS, actionState: LaborerAction.haulingToPyramid, slotLinkId: 0, routeProgress: 0, routeLength: 0,
    waitTicks: 0, entertainmentBuildingId: 1, destinationX: x, destinationY: y,
  };
  state.walkers.push(walker);
  return walker;
}

test("the corner search skips a part whose claim is active and reports none when only claimed parts are left", () => {
  const state = levellingCity();
  assert.equal(findLevelTile(state.buildings, 1, PyramidStyle.pyramid)?.partId, 1);
  state.buildings[1].pyramidWorkerId = 5;
  assert.equal(findLevelTile(state.buildings, 1, PyramidStyle.pyramid, () => true), null);
  assert.equal(findLevelTile(state.buildings, 1, PyramidStyle.pyramid, () => false)?.partId, 1);
});

test("a laborer is retargeted to the nearest corner, claims its part, crosses to it and levels it after the wait", () => {
  const state = levellingCity();
  const laborer = addLaborer(state, 14, 14);
  assert.equal(retargetLaborer(state, laborer), true);
  assert.deepEqual([laborer.destinationX, laborer.destinationY], [10, 10]);
  assert.equal(laborer.entertainmentBuildingId, 1);
  assert.equal(state.buildings[1].pyramidWorkerId, laborer.id);
  assert.equal(findFreeLevelTile(state, 1), null, "the claimed part is no longer offered");
  let steps = 0;
  while (advanceCrossCountry(state, laborer) !== 1) steps += 1;
  assert.ok(steps > 0 && steps <= 4 * TILE_PIXELS * 2);
  assert.deepEqual([laborer.x, laborer.y], [10, 10]);
  assert.equal(laborer.gridOffset, 10 * GRID_ROW + 10);
  assert.equal(levelWait(state, laborer), false, "a corner of stage one needs no wait");
  assert.equal(state.buildings[1].pyramidPrepMask & 1, 1, "the corner is levelled");
  assert.equal(state.buildings[1].pyramidWorkerId, 0, "the claim is given up");
});

test("a laborer waits fifty ticks on a corner of a wait stage and a tile outside a pyramid needs no wait", () => {
  const state = levellingCity();
  state.buildings[1].pyramidPrepMask = 1;
  const cell = 10 * GRID_ROW + 10;
  assert.equal(effectiveTileStage(state, cell), 2);
  assert.equal(levelWaitTicks(state, cell), LEVEL_WAIT_TICKS);
  assert.equal(effectiveTileStage(state, 5 * GRID_ROW + 5), -1);
  const laborer = addLaborer(state, 10, 10);
  laborer.destinationX = 11;
  laborer.destinationY = 10;
  for (let tick = 1; tick < LEVEL_WAIT_TICKS; tick += 1) assert.equal(levelWait(state, laborer), true);
  assert.equal(levelWait(state, laborer), false);
  assert.equal(state.buildings[1].pyramidPrepMask & 2, 2, "the corner of the destination is levelled");
});

test("a route slot holds the route length, counts the steps and is given up on arrival", () => {
  const state = levellingCity();
  for (let x = 20; x <= 30; x += 1) state.grids.terrain[100 * GRID_ROW + x] = ROAD;
  const laborer = addLaborer(state, 20, 100);
  laborer.direction = 0;
  laborer.destinationX = 30;
  laborer.destinationY = 100;
  laborer.destinationGridOffset = 100 * GRID_ROW + 30;
  routeToDestination(state, laborer);
  assert.ok(laborer.slotLinkId > 0);
  assert.equal(laborer.routeLength, 10);
  assert.equal(state.routeOwners[laborer.slotLinkId], laborer.id);
  detachRouteSlot(state, laborer);
  assert.equal(laborer.slotLinkId, 0);
  for (let tick = 0; tick < 400 && laborer.direction !== WalkerDirection.arrived; tick += 1) {
    slotMoveTick(state, laborer);
    if (tick === 40) assert.ok(laborer.slotLinkId > 0 && laborer.routeProgress > 0 && laborer.routeProgress < 10);
  }
  assert.equal(laborer.direction, WalkerDirection.arrived);
  assert.equal(laborer.slotLinkId, 0, "the slot is free again");
});

test("a walker on a route slot counts a visit on every tile it ends, a type without a visit channel in the top bits", () => {
  // Native WalkerRouteTicksLive runs the prepare step (WalkerDispatchServiceLive) at each tile end for every walker type;
  // a laborer has no visit channel, so its visits land where the channel shift wraps to.
  const ONE_VISIT_WITHOUT_CHANNEL = 2 ** 29;
  const state = levellingCity();
  state.grids.serviceVisits = new Uint32Array(GRID_ROW * GRID_ROW);
  for (let x = 20; x <= 30; x += 1) state.grids.terrain[100 * GRID_ROW + x] = ROAD;
  const laborer = addLaborer(state, 20, 100);
  laborer.direction = 0;
  laborer.destinationX = 30;
  laborer.destinationY = 100;
  laborer.destinationGridOffset = 100 * GRID_ROW + 30;
  for (let tick = 0; tick < 400 && laborer.direction !== WalkerDirection.arrived; tick += 1) slotMoveTick(state, laborer);
  assert.equal(laborer.direction, WalkerDirection.arrived);
  for (let x = 20; x <= 30; x += 1) {
    assert.equal(state.grids.serviceVisits[100 * GRID_ROW + x], ONE_VISIT_WITHOUT_CHANNEL, `one visit on column ${x}`);
  }
  assert.equal(state.grids.serviceVisits[101 * GRID_ROW + 25], 0);
});
