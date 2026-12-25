/** Tests of the drag construction (sim/constructionDrag.js) and the drag preview drawing on synthetic grids. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  areaAnchors, beginRouteFill, committedAnchors, dragPreview, layRoute, plannedRoute, rectangleTiles,
} from "../js/sim/constructionDrag.js";
import { commitRoad } from "../js/sim/roadPlacement.js";
import { paintClearLand } from "../js/sim/construction.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { costLabelColour, drawGhost, drawGhostCost, loadCostFont } from "../js/render/constructionGhost.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { bindRouteStatistics } from "../js/sim/routeStatistics.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TREE = 1;
const ROCK = 2;
const MODELS = {
  [BuildingType.HouseCrudeHut]: { cost: 5 },
  [BuildingType.Road]: { cost: 2 },
  [BuildingType.ClearLand]: { cost: 3 },
};

/** @returns {Object} empty grids of the city size */
function emptyGrids() {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    citizenRouting: new Int8Array(CELLS).fill(4),
  };
}

/** @returns {Object} a city state with free building records and a treasury */
function emptyState(treasury = 1000) {
  const buildings = Array.from({ length: 10 }, (_, id) => ({ id, state: 0, player: 0, size: 0 }));
  return { buildings, city: { treasury }, currentCity: 0, onEvent: null };
}

test("plannedRoute walks around a tree column from the pointer back to the pressed tile", () => {
  const grids = emptyGrids();
  for (let y = 3; y <= 6; y++) grids.terrain[gridIndex(6, y)] = TREE;
  const route = plannedRoute(grids, emptyState(), BuildingType.Road, 3, 4, 9, 4);
  assert.ok(route);
  assert.deepEqual(route[0], { x: 9, y: 4 });
  assert.deepEqual(route[route.length - 1], { x: 3, y: 4 });
  for (const tile of route) assert.ok(!(tile.x === 6 && tile.y >= 3 && tile.y <= 6));
  for (let i = 1; i < route.length; i++) {
    assert.equal(Math.abs(route[i].x - route[i - 1].x) + Math.abs(route[i].y - route[i - 1].y), 1);
  }
});

test("plannedRoute lays the straight row when the way is open and null when the goal is walled off", () => {
  const grids = emptyGrids();
  const open = plannedRoute(grids, emptyState(), BuildingType.Road, 3, 5, 6, 5);
  assert.deepEqual(open.map((tile) => tile.x).sort((a, b) => a - b), [3, 4, 5, 6]);
  for (let y = 0; y < MAP_SIDE; y++) grids.terrain[gridIndex(9, y)] = TREE;
  assert.equal(plannedRoute(grids, emptyState(), BuildingType.Road, 3, 5, 9, 5), null);
});

test("the fills of the press and of a laid route are counted route searches, the plan of the ghost and a refused start are not", () => {
  const grids = emptyGrids();
  const state = emptyState();
  const counters = { routeSearchCount: 0 };
  bindRouteStatistics(counters);
  try {
    assert.ok(plannedRoute(grids, state, BuildingType.Road, 3, 5, 6, 5));
    assert.equal(counters.routeSearchCount, 0, "the plan of the ghost is a fill the native does not make");
    beginRouteFill(grids, state, BuildingType.Road, 3, 5);
    assert.equal(counters.routeSearchCount, 1, "the press fills the road distances");
    beginRouteFill(grids, state, BuildingType.IrrigationDitch, 3, 5);
    assert.equal(counters.routeSearchCount, 2, "the press fills the ditch distances");
    beginRouteFill(grids, state, BuildingType.HouseCrudeHut, 3, 5);
    assert.equal(counters.routeSearchCount, 2, "other tools fill nothing at the press");
    assert.equal(layRoute(grids, state, BuildingType.Road, 3, 5, 6, 5).ok, true);
    assert.equal(counters.routeSearchCount, 3, "the preview and the commit fill again");
    grids.terrain[gridIndex(3, 5)] = TREE;
    grids.citizenRouting[gridIndex(3, 5)] = -1;
    beginRouteFill(grids, state, BuildingType.Road, 3, 5);
    assert.equal(layRoute(grids, state, BuildingType.Road, 3, 5, 6, 5).ok, false);
    assert.equal(counters.routeSearchCount, 3);
  } finally {
    bindRouteStatistics(null);
  }
});

test("areaAnchors steps by the footprint and covers the dragged rectangle", () => {
  const anchors = areaAnchors(BuildingType.HouseCrudeHut, 10, 10, 12, 11);
  assert.equal(anchors.length, 6);
  assert.deepEqual(anchors[5], { x: 12, y: 11 });
  assert.equal(rectangleTiles(10, 10, 12, 11).length, 6);
});

test("dragPreview of a road marks each route tile and charges the valid ones", () => {
  const grids = emptyGrids();
  const preview = dragPreview(grids, emptyState(), BuildingType.Road, 20, 20, 23, 20, MODELS);
  assert.equal(preview.routed, true);
  assert.equal(preview.cells.length, 4);
  assert.ok(preview.cells.every((cell) => cell.valid));
  assert.equal(preview.cost, 8);
  assert.equal(committedAnchors(preview).length, 4);
});

test("dragPreview of a road through a tree stays routed around it and marks no blocked route red", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(21, 20)] = TREE;
  const preview = dragPreview(grids, emptyState(), BuildingType.Road, 20, 20, 22, 20, MODELS);
  assert.equal(preview.routed, true);
  assert.ok(!preview.cells.some((cell) => cell.x === 21 && cell.y === 20));
});

test("dragPreview of clear land colours rock red and the painted preview counts only the cleared tiles", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(31, 30)] = ROCK;
  grids.terrain[gridIndex(30, 30)] = TREE;
  const preview = dragPreview(grids, emptyState(), BuildingType.ClearLand, 30, 30, 31, 30, MODELS);
  const byTile = new Map(preview.cells.map((cell) => [`${cell.x},${cell.y}`, cell.valid]));
  assert.equal(byTile.get("30,30"), true);
  assert.equal(byTile.get("31,30"), false);
  // The cost of clear land is the placed count of the painted preview (native ConstructionDemolish in preview).
  assert.equal(preview.cost, 0);
  grids.random = new Uint8Array(CELLS);
  assert.equal(paintClearLand(grids, emptyState(), { x: 30, y: 30 }, { x: 31, y: 30 }), 1);
  assert.equal(grids.terrain[gridIndex(30, 30)] & TREE, 0);
  assert.equal(grids.terrain[gridIndex(31, 30)], ROCK);
});

test("dragPreview of houses lists one anchor per tile of the area with the house cost", () => {
  const grids = emptyGrids();
  const preview = dragPreview(grids, emptyState(), BuildingType.HouseCrudeHut, 40, 40, 41, 41, MODELS);
  assert.equal(preview.anchors.length, 4);
  assert.equal(preview.cost, preview.anchors.filter((anchor) => anchor.valid).length * 5);
});

test("commitRoad lays the route of the drag and charges the laid tiles", () => {
  const grids = emptyGrids();
  const state = emptyState(100);
  const result = commitRoad(grids, state, null, { x: 50, y: 50 }, { x: 51, y: 51 }, MODELS);
  assert.deepEqual([result.laid, result.cost], [3, 6]);
  assert.equal(state.city.treasury, 94);
  assert.ok(grids.terrain[gridIndex(51, 51)] !== 0);
  assert.ok(grids.terrain[gridIndex(50, 50)] !== 0);
});

test("drawGhost colours each cell by its validity", () => {
  const calls = [];
  const ctx = recordingContext(calls);
  const renderer = { tileCentre: (x, y) => ({ sx: x * 10, sy: y * 10 }) };
  drawGhost(ctx, renderer, { tiles: [], valid: true, cells: [{ x: 1, y: 1, valid: true }, { x: 2, y: 1, valid: false }] });
  assert.equal(calls.filter(([name]) => name === "fill").length, 2);
});

test("costLabelColour is gold when the treasury pays and red when it cannot", () => {
  assert.equal(costLabelColour(5, 10), 64193);
  assert.equal(costLabelColour(10, 10), 64193);
  assert.equal(costLabelColour(11, 10), 63488);
});

test("drawGhostCost draws nothing without an anchor or a loaded font and keeps the cost", () => {
  const calls = [];
  const renderer = { tileCentre: (x, y) => ({ sx: x * 10, sy: y * 10 }) };
  const ghost = { cells: [{ x: 1, y: 1, valid: true }], cost: 9 };
  drawGhostCost(recordingContext(calls), renderer, ghost, { anchor: { x: 1, y: 1 }, treasury: 100 });
  assert.equal(calls.length, 0);
  assert.equal(ghost.cost, 9);
});

test("drawGhostCost writes the cost once, at the cursor tile, after the font loads", async () => {
  globalThis.ImageData ??= class { constructor(data, width, height) { this.data = data; this.width = width; this.height = height; } };
  globalThis.OffscreenCanvas ??= class {
    constructor(width, height) { this.width = width; this.height = height; }
    getContext() { return { putImageData() {} }; }
  };
  const glyph = () => ({ width: 2, height: 3, data: new Uint8ClampedArray(2 * 3 * 4).fill(255) });
  const context = {
    imageTags: Object.assign([], { 633: { library: 0, imageIndex: 0 } }),
    sprites: {
      library: async () => ({ images: [{ type: 1 }] }),
      decode: async () => glyph(),
    },
  };
  await loadCostFont(context);
  const calls = [];
  const renderer = { tileCentre: (x, y) => ({ sx: x * 10, sy: y * 10 }) };
  const ghost = { cells: [{ x: 1, y: 1, valid: true }], cost: 9 };
  drawGhostCost(recordingContext(calls), renderer, ghost, { anchor: { x: 2, y: 3 }, treasury: 5 });
  const drawn = calls.filter(([name]) => name === "drawImage");
  // The prefix advances a space of 4 pixels, then the digit is drawn at the cursor tile's text origin: shadow then text.
  assert.deepEqual(drawn.map(([, , x, y]) => [x, y]), [[53, 13], [52, 12]]);
  // The preview keeps its cost, so a repaint draws it again.
  assert.equal(ghost.cost, 9);
  calls.length = 0;
  drawGhostCost(recordingContext(calls), renderer, ghost, { anchor: { x: 2, y: 3 }, treasury: 5 });
  assert.equal(calls.filter(([name]) => name === "drawImage").length, 2);
});

/** Canvas stand-in that records the drawing calls it receives. */
function recordingContext(calls) {
  return new Proxy({}, {
    get: (target, name) => {
      if (name === "fill" || name === "drawImage") return (...args) => calls.push([name, ...args]);
      return target[name] ?? (() => {});
    },
  });
}

test("a laid road draws the groundwater ground around it again", () => {
  const grids = { ...emptyGrids(), random: new Uint8Array(MAP_SIDE * MAP_SIDE), fertility: new Uint8Array(MAP_SIDE * MAP_SIDE) };
  const groundwater = 128;
  const beside = gridIndex(53, 50);
  const far = gridIndex(90, 50);
  for (const index of [beside, far]) { grids.terrain[index] = groundwater; grids.images[index] = 1; }
  const imageTags = Array.from({ length: 1000 }, (_, imageIndex) => ({ library: "lib", imageIndex }));
  const runtimeImages = [{ name: "lib", first: 5000, count: 1000, last: 5999, skip: 0 }];
  commitRoad(grids, emptyState(100), { imageTags, runtimeImages }, { x: 50, y: 50 }, { x: 50, y: 50 }, MODELS);
  assert.ok(grids.images[beside] >= 5000, "the ground beside the road takes a new picture");
  assert.equal(grids.images[far], 1, "ground out of reach keeps its picture");
});
