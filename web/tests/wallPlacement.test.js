/** Tests of wall placement (sim/wallPlacement.js), the wall strip, costs and credits, and road images on floodplain. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { areaHasEntryPoint, placeWallStrip, wallPreview, wallStripBounds, isWallType } from "../js/sim/wallPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { roadImage, groupRuntimeId, roadCrossingOffset } from "../js/sim/buildingImages.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { attachSurfaceBounds } from "../js/sim/surfaceBounds.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const FLOODPLAIN = 65536;
const ROAD = 64;
const CANAL = 256;
const WALL = 16384;
const BRICK = 4194304;
const STONE = 8388608;
const TERRAIN_WALL_BIT = 16384;
const TERRAIN_OBSTACLE_TREE = 1;

/** @returns {Object} empty grids of the city size */
function emptyGrids() {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    fertility: new Uint8Array(CELLS),
    random: new Uint8Array(CELLS),
  };
}

/** @returns {Object} a city state with a treasury and no flood lists */
function emptyState(treasury = 1000) {
  return { buildings: [], city: { treasury }, onEvent: null };
}

const MODELS = {
  [BuildingType.MudWall]: { cost: 2 },
  [BuildingType.BrickWall]: { cost: 4 },
  [BuildingType.Wall]: { cost: 3 },
};

test("wallStripBounds keeps orthogonal drags and orders the corners", () => {
  assert.deepEqual(wallStripBounds(10, 10, 14, 10), { x1: 10, y1: 10, x2: 14, y2: 10 });
  assert.deepEqual(wallStripBounds(14, 10, 10, 10), { x1: 10, y1: 10, x2: 14, y2: 10 });
  assert.deepEqual(wallStripBounds(10, 14, 10, 10), { x1: 10, y1: 10, x2: 10, y2: 14 });
  assert.deepEqual(wallStripBounds(10, 10, 10, 10), { x1: 10, y1: 10, x2: 10, y2: 10 });
});

test("wallStripBounds cuts the shorter axis of a diagonal drag to one step", () => {
  assert.deepEqual(wallStripBounds(10, 10, 14, 13), { x1: 10, y1: 10, x2: 14, y2: 11 });
  assert.deepEqual(wallStripBounds(10, 10, 13, 14), { x1: 10, y1: 10, x2: 11, y2: 14 });
});

test("wallStripBounds clamps the corners to the grid", () => {
  assert.deepEqual(wallStripBounds(-5, 5, 300, 5), { x1: 0, y1: 5, x2: MAP_SIDE - 1, y2: 5 });
});

test("isWallType accepts the three wall tools only", () => {
  assert.equal(isWallType(BuildingType.MudWall), true);
  assert.equal(isWallType(BuildingType.BrickWall), true);
  assert.equal(isWallType(BuildingType.Wall), true);
  assert.equal(isWallType(BuildingType.Road), false);
});

test("a stone wall line sets the stone wall bits and charges the tool cost per tile", () => {
  const grids = emptyGrids();
  const state = emptyState();
  const result = placeWallStrip(grids, state, BuildingType.Wall, 10, 20, 14, 20, MODELS);
  assert.equal(result.laid, 5);
  assert.equal(result.charged, 15);
  assert.equal(state.city.treasury, 985);
  for (let x = 10; x <= 14; x++) {
    assert.equal(grids.terrain[gridIndex(x, 20)], WALL + STONE);
  }
  assert.equal(grids.terrain[gridIndex(15, 20)], 0);
});

test("a brick wall over mud walls returns half the mud and upgrade prices", () => {
  const grids = emptyGrids();
  const state = emptyState();
  placeWallStrip(grids, state, BuildingType.MudWall, 10, 20, 12, 20, MODELS);
  assert.equal(state.city.treasury, 994);
  const result = placeWallStrip(grids, state, BuildingType.BrickWall, 10, 20, 12, 20, MODELS);
  assert.equal(result.laid, 3);
  assert.equal(result.cost, 12);
  assert.equal(result.credit, 3);
  assert.equal(result.charged, 9);
  assert.equal(grids.terrain[gridIndex(11, 20)], WALL + BRICK);
});

test("re-laying a wall of the same type changes nothing and costs nothing", () => {
  const grids = emptyGrids();
  const state = emptyState();
  placeWallStrip(grids, state, BuildingType.Wall, 10, 20, 12, 20, MODELS);
  const before = state.city.treasury;
  const result = placeWallStrip(grids, state, BuildingType.Wall, 10, 20, 12, 20, MODELS);
  assert.equal(result.laid, 0);
  assert.equal(state.city.treasury, before);
});

test("a wall skips roads, canals, floodplain and tiles that hold content", () => {
  const grids = emptyGrids();
  const state = emptyState();
  grids.terrain[gridIndex(11, 20)] = ROAD;
  grids.terrain[gridIndex(12, 20)] = CANAL;
  grids.terrain[gridIndex(13, 20)] = FLOODPLAIN;
  const result = placeWallStrip(grids, state, BuildingType.Wall, 10, 20, 14, 20, MODELS);
  assert.equal(result.laid, 2);
  assert.equal(grids.terrain[gridIndex(11, 20)], ROAD);
  assert.equal(grids.terrain[gridIndex(13, 20)], FLOODPLAIN);
});

test("a wall skips a tile of a non-floodplain flood object", () => {
  const grids = emptyGrids();
  const state = emptyState();
  state.flood = { lists: [{ tiles: [{ gridOffset: gridIndex(11, 20), isFloodplain: false }] }] };
  const result = placeWallStrip(grids, state, BuildingType.Wall, 10, 20, 12, 20, MODELS);
  assert.equal(result.laid, 2);
  assert.equal(grids.terrain[gridIndex(11, 20)], 0);
});

test("a wall stops at the treasury credit limit", () => {
  const grids = emptyGrids();
  const state = emptyState(-5000);
  const result = placeWallStrip(grids, state, BuildingType.Wall, 10, 20, 12, 20, MODELS);
  assert.equal(result.laid, 0);
  assert.equal(state.city.treasury, -5000);
});

test("a wall is laid up to the edge of the map diamond", () => {
  const grids = emptyGrids();
  // A map of 100 by 100 tiles, ten rows above its middle.
  const bounds = attachSurfaceBounds(grids, { mapWidth: 100, mapHeight: 100, gridStart: 64 * MAP_SIDE + 64 });
  const row = bounds.rows.find((span) => span.y === bounds.geometry.yCenter - 10);
  const result = placeWallStrip(grids, emptyState(), BuildingType.Wall, row.xStart - 3, row.y, row.xStart + 1, row.y, MODELS);
  assert.equal(result.laid, 2);
  assert.equal(result.finished, true);
  assert.equal(grids.terrain[gridIndex(row.xStart - 1, row.y)], 0);
  assert.equal(grids.terrain[gridIndex(row.xStart, row.y)], WALL + STONE);
});

test("a wall drag that changes nothing still finishes and arms the undo without a charge", () => {
  const grids = emptyGrids();
  const state = emptyState();
  grids.terrain[gridIndex(30, 30)] = TERRAIN_OBSTACLE_TREE;
  const result = placeWallStrip(grids, state, BuildingType.Wall, 30, 30, 30, 30, MODELS);
  assert.deepEqual(result, { finished: true, laid: 0, cost: 0, credit: 0, charged: 0 });
  assert.equal(state.city.treasury, 1000);
});

test("roadCrossingOffset turns the four edge offsets into their crossings", () => {
  assert.equal(roadCrossingOffset(52), 86);
  assert.equal(roadCrossingOffset(48), 84);
  assert.equal(roadCrossingOffset(54), 87);
  assert.equal(roadCrossingOffset(50), 85);
  assert.equal(roadCrossingOffset(7), 7);
});

test("a road on floodplain takes the floodplain road row of its neighbours", () => {
  const context = {
    imageTags: Array.from({ length: 1200 }, (_, i) => ({ library: "L", imageIndex: i })),
    runtimeImages: [{ name: "L", count: 100000, skip: 0, first: 1000 }],
  };
  const grids = emptyGrids();
  grids.terrain[gridIndex(30, 30)] = ROAD + FLOODPLAIN;
  const image = roadImage(context, grids, 30, 30);
  const floodRoadBase = groupRuntimeId(context, 548);
  assert.ok(floodRoadBase !== null);
  // The isolated road takes the wildcard dirt row, offset 12 of the group.
  assert.equal(image, floodRoadBase + 12);
});

test("wallPreview draws the strip the commit walks, not a route", () => {
  const grids = emptyGrids();
  const preview = wallPreview(grids, emptyState(), BuildingType.MudWall, 10, 10, 13, 13, MODELS);
  const strip = wallStripBounds(10, 10, 13, 13);
  assert.equal(preview.cells.length, (strip.x2 - strip.x1 + 1) * (strip.y2 - strip.y1 + 1));
  assert.ok(preview.cells.every((cell) => cell.valid));
  assert.equal(grids.terrain.every((flags) => flags === 0), true, "the preview changes no grid");
  assert.equal(preview.cost, preview.cells.length * MODELS[BuildingType.MudWall].cost);
});

test("wallPreview marks obstacle tiles invalid and charges only the laid tiles", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(11, 10)] = TERRAIN_OBSTACLE_TREE;
  const preview = wallPreview(grids, emptyState(), BuildingType.MudWall, 10, 10, 12, 10, MODELS);
  assert.deepEqual(preview.cells.map((cell) => cell.valid), [true, false, true]);
  assert.equal(preview.cost, 2 * MODELS[BuildingType.MudWall].cost);
});

test("a drag holding a scenario entry point lays nothing, the preview leaves out its tile", () => {
  const grids = emptyGrids();
  const state = { ...emptyState(), scenarioEntries: { primaryX: [12, 0, 0, 0], primaryY: [10, 0, 0, 0], secondaryX: [], secondaryY: [] } };
  const laid = placeWallStrip(grids, state, BuildingType.MudWall, 10, 10, 14, 10, MODELS);
  assert.equal(laid.laid, 0);
  assert.equal(state.city.treasury, 1000);
  assert.equal(grids.terrain.every((flags) => flags === 0), true);
  const preview = wallPreview(grids, state, BuildingType.MudWall, 10, 10, 14, 10, MODELS);
  assert.deepEqual(preview.cells.map((cell) => cell.valid), [true, true, false, true, true]);
  assert.equal(preview.cost, 4 * MODELS[BuildingType.MudWall].cost);
});

test("a walker standing on a strip tile blocks that tile only", () => {
  const grids = emptyGrids();
  const state = { ...emptyState(), walkers: [null, { x: 11, y: 10 }] };
  const laid = placeWallStrip(grids, state, BuildingType.MudWall, 10, 10, 12, 10, MODELS);
  assert.equal(laid.laid, 2);
  assert.equal(grids.terrain[gridIndex(11, 10)] & TERRAIN_WALL_BIT, 0);
  assert.notEqual(grids.terrain[gridIndex(10, 10)] & TERRAIN_WALL_BIT, 0);
});

test("areaHasEntryPoint tests the rectangle corners ordered low to high", () => {
  const entries = { primaryX: [5, 0, 0, 0], primaryY: [7, 0, 0, 0], secondaryX: [], secondaryY: [] };
  assert.equal(areaHasEntryPoint(entries, 9, 9, 3, 3), true);
  assert.equal(areaHasEntryPoint(entries, 6, 6, 9, 9), false);
  assert.equal(areaHasEntryPoint(null, 0, 0, 9, 9), false);
});

test("scenario entry points are map tiles, shifted by the grid start", () => {
  const grids = emptyGrids();
  const entries = { primaryX: [2, 0, 0, 0], primaryY: [3, 0, 0, 0], secondaryX: [], secondaryY: [] };
  const state = { ...emptyState(), gridStart: 5 * 228 + 7, scenarioEntries: entries };
  const laid = placeWallStrip(grids, state, BuildingType.MudWall, 9, 8, 9, 8, MODELS);
  assert.equal(laid.laid, 0);
  const free = placeWallStrip(grids, { ...emptyState(), gridStart: 5 * 228 + 7, scenarioEntries: entries }, BuildingType.MudWall, 10, 10, 10, 10, MODELS);
  assert.equal(free.laid, 1);
});
