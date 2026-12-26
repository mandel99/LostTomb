// Tests for the complex temple branch of the pyramid builders (js/sim/pyramidTempleWork.js, segmentMissingTile).
import { test } from "node:test";
import assert from "node:assert/strict";
import { segmentMissingTile, SegmentPieceKind, PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { pyramidTempleWork, claimMissingTemplePiece } from "../js/sim/pyramidTempleWork.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { StonemasonAction } from "../js/sim/pyramidWorkerSelection.js";
import { buildCitizenRouting, buildNoncitizenRouting, buildWallRouting } from "../js/sim/routingGrids.js";

/** Grid side. */
const SIDE = 228;
/** Terrain water flag. */
const WATER = 4;
/** Terrain flag of a rock tile. */
const ROCK = 2;
/** Start column and row of the segment walk. */
const START_X = 40;
const START_Y = 60;

/**
 * Builds grids with a free segment: blocks of two tiles east of the start and water on the two right tiles of the block at x + 6.
 * @returns {{terrain: Uint32Array, buildingIds: Uint16Array, images: Uint32Array, footprints: Uint8Array, edges: Uint8Array}} grids
 */
function makeGrids() {
  const size = SIDE * SIDE;
  const grids = {
    terrain: new Uint32Array(size), buildingIds: new Uint16Array(size), images: new Uint32Array(size),
    footprints: new Uint8Array(size), edges: new Uint8Array(size), random: new Uint8Array(size),
  };
  const end = START_Y * SIDE + START_X + 6;
  grids.terrain[end + 1] = WATER;
  grids.terrain[end + SIDE + 1] = WATER;
  return grids;
}

test("the missing-piece search reports the mortuary temple, the causeway blocks and the valley temple in order", () => {
  const grids = makeGrids();
  const start = START_Y * SIDE + START_X;
  assert.deepEqual(segmentMissingTile(grids, START_X, START_Y), { tile: start, kind: SegmentPieceKind.mortuaryTemple });
  grids.buildingIds[start] = 1;
  assert.deepEqual(segmentMissingTile(grids, START_X, START_Y), { tile: start + 2, kind: SegmentPieceKind.causeway });
  grids.buildingIds[start + 2] = 2;
  grids.buildingIds[start + 4] = 3;
  assert.deepEqual(segmentMissingTile(grids, START_X, START_Y), { tile: start + 6, kind: SegmentPieceKind.valleyTemple });
  grids.buildingIds[start + 6] = 4;
  assert.deepEqual(segmentMissingTile(grids, START_X, START_Y), { tile: 0, kind: 0 });
});

/**
 * Builds a city state with a pyramid root whose complex temple segment starts at the fixture's start tile.
 * @returns {Object} city state
 */
function makeState() {
  const grids = makeGrids();
  const root = {
    id: 1, state: BuildingState.InUse, buildingType: BuildingType.Pyramid, pyramidSizeVariant: 3, pyramidWorkPhase: 1,
    gridOffset: START_Y * SIDE + START_X - (SIDE + 12),
  };
  const buildings = Array.from({ length: 4000 }, (_, id) => ({ id, state: BuildingState.Unused }));
  buildings[1] = root;
  return {
    pyramidStyle: PyramidStyle.bent, grids, buildings, walkers: [null, { id: 1, type: 81, state: 1 }, { id: 2, type: 81, state: 1 }],
    city: {}, allocation: { nextSerial: 1 }, gridStart: 0, highestBuildingId: 1, currentCity: 0,
  };
}

test("a builder claims the missing piece unless another builder of its type holds it", () => {
  const state = makeState();
  const start = START_Y * SIDE + START_X;
  assert.equal(claimMissingTemplePiece(state, state.walkers[1], 1), 1);
  assert.equal(state.walkers[1].destinationGridOffset, start);
  assert.equal(state.walkers[1].entertainmentBuildingId, 1);
  assert.equal(claimMissingTemplePiece(state, state.walkers[2], 1), 0);
});

test("the temple work step places the piece after 200 ticks and ends the walker's step", () => {
  const state = makeState();
  const walker = state.walkers[1];
  claimMissingTemplePiece(state, walker, 1);
  walker.actionState = StonemasonAction.working;
  walker.waitTicks = 0;
  for (let tick = 0; tick < 199; tick += 1) pyramidTempleWork(state, 1, walker, StonemasonAction.goingHome);
  assert.equal(walker.actionState, StonemasonAction.working);
  assert.equal(state.grids.buildingIds[START_Y * SIDE + START_X], 0);
  pyramidTempleWork(state, 1, walker, StonemasonAction.goingHome);
  const placed = state.grids.buildingIds[START_Y * SIDE + START_X];
  assert.ok(placed > 1);
  assert.equal(state.buildings[placed].buildingType, BuildingType.MortuaryTemple);
  assert.equal(state.grids.buildingIds[(START_Y + 1) * SIDE + START_X + 1], placed);
  assert.equal(walker.actionState, StonemasonAction.goingHome);
});

test("a placed temple piece refreshes the routes one piece size around it and leaves the wall grid alone", () => {
  const state = makeState();
  const walker = state.walkers[1];
  claimMissingTemplePiece(state, walker, 1);
  buildCitizenRouting(state);
  buildNoncitizenRouting(state);
  buildWallRouting(state);
  const walls = state.grids.wallRouting;
  const start = START_Y * SIDE + START_X;
  /** The piece is two tiles wide: the square reaches two tiles around its first tile. */
  const rim = (START_Y - 2) * SIDE + START_X - 2;
  const past = (START_Y - 3) * SIDE + START_X - 3;
  const open = state.grids.citizenRouting[start];
  const openNoncitizen = state.grids.noncitizenRouting[start];
  // Rock laid without a routing update shows which tiles the placement refreshed.
  state.grids.terrain[rim] = ROCK;
  state.grids.terrain[past] = ROCK;
  walker.waitTicks = 199;
  pyramidTempleWork(state, 1, walker, StonemasonAction.goingHome);
  assert.ok(state.grids.buildingIds[start] > 1);
  assert.notEqual(state.grids.citizenRouting[start], open);
  assert.notEqual(state.grids.noncitizenRouting[start], openNoncitizen);
  assert.notEqual(state.grids.citizenRouting[rim], open);
  assert.equal(state.grids.citizenRouting[past], open);
  assert.equal(state.grids.noncitizenRouting[past], openNoncitizen);
  assert.equal(state.grids.wallRouting, walls);
});

test("the temple work step ends at once when the piece is no longer the first missing one", () => {
  const state = makeState();
  const walker = state.walkers[1];
  claimMissingTemplePiece(state, walker, 1);
  state.grids.buildingIds[START_Y * SIDE + START_X] = 9;
  walker.actionState = StonemasonAction.working;
  pyramidTempleWork(state, 1, walker, StonemasonAction.goingHome);
  assert.equal(walker.actionState, StonemasonAction.goingHome);
});

test("the valley temple keeps the water under it", () => {
  const state = makeState();
  const start = START_Y * SIDE + START_X;
  state.grids.buildingIds[start] = 9;
  state.grids.buildingIds[start + 2] = 9;
  state.grids.buildingIds[start + 4] = 9;
  const walker = state.walkers[1];
  claimMissingTemplePiece(state, walker, 1);
  assert.equal(walker.destinationGridOffset, start + 6);
  walker.waitTicks = 199;
  pyramidTempleWork(state, 1, walker, StonemasonAction.goingHome);
  const placed = state.grids.buildingIds[start + 7];
  assert.equal(state.buildings[placed].buildingType, BuildingType.ValleyTemple);
  assert.ok((state.grids.terrain[start + 7] & WATER) !== 0);
  assert.equal(state.grids.terrain[start + 6] & WATER, 0);
});

test("the builder leaves even when no building record is free", () => {
  const state = makeState();
  for (const record of state.buildings) if (record.id > 1) record.state = BuildingState.InUse;
  const walker = state.walkers[1];
  claimMissingTemplePiece(state, walker, 1);
  walker.actionState = StonemasonAction.working;
  walker.waitTicks = 199;
  pyramidTempleWork(state, 1, walker, StonemasonAction.goingHome);
  assert.equal(walker.actionState, StonemasonAction.goingHome);
});
