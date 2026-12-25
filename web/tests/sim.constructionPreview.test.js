// Tests of the construction preview painted into the map (js/sim/constructionPreview.js, native ConstructionPreview).
import { test } from "node:test";
import assert from "node:assert/strict";
import { commitCanal } from "../js/sim/canalPlacement.js";
import { canalImageBases } from "../js/sim/canalRouting.js";
import { BuildingState } from "../js/sim/cityState.js";
import { clearLandArea } from "../js/sim/construction.js";
import { commitRoad } from "../js/sim/roadPlacement.js";
import { markPreview, openPreview, paintPreview, previewCost, restorePreview, singleSite } from "../js/sim/constructionPreview.js";
import { buildCitizenRouting } from "../js/sim/routingGrids.js";
import { refreshSurfaceImages } from "../js/sim/rotationImages.js";
import { commitSurfacePaint } from "../js/sim/surfacePaint.js";
import { constructionBegin } from "../js/sim/undoArming.js";
import { placeWallStrip } from "../js/sim/wallPlacement.js";
import { BuildingType, BuildMenuRow } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TREE = 1;
const BUILDING = 8;
const ROAD = 64;
const GROUNDWATER = 128;
const BUILDABLE = 8192;
const WALL = 16384;
const FLOODPLAIN = 65536;
const MARK = 16;
const GRID_NAMES = ["images", "terrain", "footprints", "edges", "canalWater", "tileDirection", "buildingIds"];
const MODELS = Object.fromEntries([BuildingType.Road, BuildingType.IrrigationDitch, BuildingType.MudWall, BuildingType.Plaza,
  BuildingType.Gardens, BuildingType.ClearLand].map((type) => [type, { cost: 5 }]));
/** Image context with one hundred pictures per group. */
const CONTEXT = {
  imageTags: Array.from({ length: 900 }, (_, i) => ({ library: "test", imageIndex: i * 100 })),
  runtimeImages: [{ name: "test", first: 1, count: 90000, last: 90000, skip: 0 }],
};

/** @returns {{grids: Object, state: Object}} a funded city on open groundwater */
function openCity() {
  const grids = {
    images: new Uint32Array(CELLS), buildingIds: new Int16Array(CELLS), footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS), terrain: new Uint32Array(CELLS).fill(GROUNDWATER), random: new Uint8Array(CELLS),
    canalWater: new Uint8Array(CELLS), tileDirection: new Uint8Array(CELLS), fertility: new Uint8Array(CELLS),
    citizenRouting: new Int8Array(CELLS), desirability: new Int8Array(CELLS), orientation: 0,
  };
  grids.imageBases = canalImageBases(CONTEXT);
  const buildings = Array.from({ length: 10 }, (_, id) => ({ id, state: 0, buildingType: 0 }));
  const state = { grids, buildings, walkers: [], city: { treasury: 1000 }, currentCity: 0, gridStart: 0, onEvent: null, evolveContext: { imageContext: CONTEXT } };
  return { grids, state };
}

/** Copies every grid the preview may change. */
const snapshot = (grids) => Object.fromEntries(GRID_NAMES.map((name) => [name, grids[name].slice()]));

/** Lists the first tiles whose values differ between two grids, as column, row and both values. */
function differences(left, right) {
  const found = [];
  for (let i = 0; i < CELLS && found.length < 8; i++) if (left[i] !== right[i]) found.push([i % MAP_SIDE, Math.floor(i / MAP_SIDE), left[i], right[i]]);
  return found;
}

/** Lays the present state of the test city: roads, a garden row and trees, then the images and the routing. */
function furnish({ grids, state }) {
  for (let x = 30; x < 40; x++) grids.terrain[gridIndex(x, 34)] |= ROAD | BUILDABLE;
  grids.desirability.fill(1, gridIndex(0, 34), gridIndex(0, 35));
  grids.terrain[gridIndex(33, 38)] |= TREE;
  grids.terrain[gridIndex(34, 38)] |= WALL;
  refreshSurfaceImages(CONTEXT, state, grids, 0, { keepFlags: true });
  buildCitizenRouting(state);
}

/** Commit of each painted tool, as the city screen runs it. */
const COMMITS = {
  [BuildingType.Road]: (grids, state, from, to) => commitRoad(grids, state, CONTEXT, from, to, MODELS),
  [BuildingType.IrrigationDitch]: (grids, state, from, to) => commitCanal(grids, state, CONTEXT, from, to, MODELS),
  [BuildingType.MudWall]: (grids, state, from, to) => placeWallStrip(grids, state, BuildingType.MudWall, from.x, from.y, to.x, to.y, MODELS),
  [BuildingType.Plaza]: (grids, state, from, to) => commitSurfacePaint(grids, state, CONTEXT, BuildingType.Plaza, from, to, MODELS),
  [BuildingType.Gardens]: (grids, state, from, to) => commitSurfacePaint(grids, state, CONTEXT, BuildingType.Gardens, from, to, MODELS),
  [BuildingType.ClearLand]: (grids, state, from, to) => clearLandArea(grids, state, from.x, from.y, to.x, to.y, { models: MODELS, roadContext: CONTEXT }),
};
const DRAGS = {
  Road: [{ x: 32, y: 30 }, { x: 36, y: 36 }], IrrigationDitch: [{ x: 32, y: 26 }, { x: 37, y: 29 }],
  MudWall: [{ x: 30, y: 40 }, { x: 37, y: 41 }], Plaza: [{ x: 31, y: 33 }, { x: 38, y: 35 }],
  Gardens: [{ x: 31, y: 36 }, { x: 38, y: 39 }], ClearLand: [{ x: 32, y: 33 }, { x: 35, y: 38 }],
};

for (const [name, [from, to]] of Object.entries(DRAGS)) {
  test(`the ${name} drag shows the tiles of the commit and leaves no trace`, () => {
    const type = BuildingType[name];
    const city = openCity();
    furnish(city);
    const { grids, state } = city;
    const before = snapshot(grids);
    assert.ok(constructionBegin(state, type));
    const session = openPreview(state.undoTimer.saved);
    paintPreview(session, state, grids, type, from, to, { models: MODELS, context: CONTEXT });
    const painted = snapshot(grids);
    assert.notEqual(differences(painted.images, before.images).length, 0);
    restorePreview(session, grids);
    for (const name of GRID_NAMES) assert.deepEqual(differences(grids[name], before[name]), [], name);
    assert.equal(state.city.treasury, 1000);
    COMMITS[type](grids, state, from, to);
    refreshSurfaceImages(CONTEXT, state, grids, 0, { keepFlags: true });
    assert.deepEqual(differences(painted.terrain, grids.terrain), [], "terrain");
    assert.deepEqual(differences(painted.images, grids.images), [], "images");
  });
}

test("clear land marks a building and its parts red only while the preview is shown", () => {
  const { grids, state } = openCity();
  Object.assign(state.buildings[1], { state: BuildingState.InUse, buildingType: BuildingType.Fort, nextPartBuildingId: 2 });
  Object.assign(state.buildings[2], { state: BuildingState.InUse, buildingType: BuildingType.FortGround, prevPartBuildingId: 1 });
  for (const [x, id] of [[50, 1], [51, 2]]) {
    grids.terrain[gridIndex(x, 50)] |= BUILDING;
    grids.buildingIds[gridIndex(x, 50)] = id;
  }
  constructionBegin(state, BuildingType.ClearLand);
  const session = openPreview(state.undoTimer.saved);
  paintPreview(session, state, grids, BuildingType.ClearLand, { x: 50, y: 50 }, { x: 50, y: 50 }, { models: MODELS, context: CONTEXT });
  assert.deepEqual([1, 2].map((id) => [state.buildings[id].state, state.buildings[id].demolitionMarked]),
    [[BuildingState.DeletedByPlayer, true], [BuildingState.DeletedByPlayer, true]]);
  assert.equal(grids.terrain[gridIndex(50, 50)] & BUILDING, BUILDING);
  // The fort counts once; its ground is captured with it and released with it (native MapUndoReleaseReservations).
  assert.equal(session.count, 1);
  assert.equal(session.marked, true);
  assert.equal(state.undoTimer.count, 2);
  restorePreview(session, grids);
  assert.deepEqual([1, 2].map((id) => [state.buildings[id].state, Boolean(state.buildings[id].demolitionMarked)]),
    [[BuildingState.InUse, false], [BuildingState.InUse, false]]);
  assert.equal(state.undoTimer.count, 0);
  assert.equal(session.marked, false);
});

test("a clear land preview releases the storage of a yard it passes over, as the exe does", () => {
  const { grids, state } = openCity();
  Object.assign(state.buildings[1], { state: BuildingState.Created, buildingType: BuildingType.StorageYard, storageId: 3 });
  state.storages = Array.from({ length: 5 }, () => ({ inUse: 1 }));
  grids.terrain[gridIndex(50, 50)] |= BUILDING;
  grids.buildingIds[gridIndex(50, 50)] = 1;
  constructionBegin(state, BuildingType.ClearLand);
  const session = openPreview(state.undoTimer.saved);
  paintPreview(session, state, grids, BuildingType.ClearLand, { x: 50, y: 50 }, { x: 50, y: 50 }, { models: MODELS, context: CONTEXT });
  restorePreview(session, grids);
  assert.equal(state.storages[3].inUse, 0);
  // The release puts a marked record in use, whatever its state was.
  assert.equal(state.buildings[1].state, BuildingState.InUse);
});

test("a single building marks its footprint from the corner that faces the view", () => {
  const { grids, state } = openCity();
  const session = openPreview(null);
  assert.equal(markPreview(session, state, grids, BuildingType.Bazaar, { x: 60, y: 60 }, 0), true);
  assert.equal(grids.footprints[gridIndex(61, 61)] & MARK, MARK);
  assert.equal(grids.footprints[gridIndex(59, 60)] & MARK, 0);
  assert.equal(markPreview(session, state, grids, BuildingType.Bazaar, { x: 60, y: 60 }, 2), true);
  assert.equal(grids.footprints[gridIndex(59, 59)] & MARK, MARK);
  assert.equal(grids.footprints[gridIndex(61, 61)] & MARK, 0);
  restorePreview(session, grids);
  assert.ok(grids.footprints.every((value) => value === 0));
});

test("a blocked, walked or flooded site keeps the ghost", () => {
  const { grids, state } = openCity();
  const tile = { x: 60, y: 60 };
  const accepts = (type) => singleSite(state, grids, type, tile, 0).accepted;
  assert.equal(accepts(BuildingType.Firehouse), true);
  assert.equal(accepts(BuildingType.Roadblock), false);
  grids.terrain[gridIndex(60, 60)] |= ROAD;
  assert.equal(accepts(BuildingType.Firehouse), false);
  assert.equal(accepts(BuildingType.Roadblock), true);
  grids.terrain[gridIndex(60, 60)] = FLOODPLAIN;
  assert.equal(accepts(BuildingType.Firehouse), false);
  grids.terrain[gridIndex(60, 60)] = 0;
  state.walkers = [null, { state: 1, x: 60, y: 60 }];
  assert.equal(accepts(BuildingType.Firehouse), false);
});

test("tools with their own ghost and placed unique buildings mark nothing", () => {
  const { grids, state } = openCity();
  const tile = { x: 60, y: 60 };
  for (const type of [BuildingType.Well, BuildingType.Tower, BuildingType.Pyramid, BuildingType.GrainFarm, BuildingType.ClayPit,
    BuildingType.TempleComplexAltar, BuildMenuRow.WaterLiftTool]) assert.deepEqual(singleSite(state, grids, type, tile, 0), { accepted: false, marks: [] });
  assert.equal(singleSite(state, grids, BuildingType.FamilyMansion, tile, 0).accepted, true);
  state.city.mansionPlaced = 1;
  assert.equal(singleSite(state, grids, BuildingType.FamilyMansion, tile, 0).accepted, false);
});

test("a city at its credit limit previews nothing", () => {
  const { grids, state } = openCity();
  state.city.treasury = -5000;
  constructionBegin(state, BuildingType.Gardens);
  const session = openPreview(state.undoTimer.saved);
  paintPreview(session, state, grids, BuildingType.Gardens, { x: 40, y: 40 }, { x: 42, y: 42 }, { models: MODELS, context: CONTEXT });
  assert.ok(grids.terrain.every((flags) => flags === GROUNDWATER));
  assert.equal(previewCost(state, 45), 0);
});
