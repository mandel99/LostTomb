// Test for the road pass of the surface refresh (MapRefreshRoads): a scenario file keeps editor road images.
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { refreshRoadImages, refreshSurfaceImages } from "../js/sim/rotationImages.js";
import { isBuildableTile, roadImage } from "../js/sim/buildingImages.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { updateDesirabilityGrid } from "../js/sim/desirability.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const LIBRARY_FIRST = 5000;
const LIBRARY_COUNT = 1000;
const TERRAIN_ROAD = 64;
const TERRAIN_GATEHOUSE = 32768;
const STALE_EDITOR_IMAGE = 4999;

/** @returns {Object} context whose group g (1-based tag) is runtime id LIBRARY_FIRST + g - 1 */
function syntheticContext() {
  const imageTags = Array.from({ length: LIBRARY_COUNT }, (_, index) => ({ library: "lib", imageIndex: index }));
  const runtimeImages = [{ name: "lib", first: LIBRARY_FIRST, count: LIBRARY_COUNT, last: LIBRARY_FIRST + LIBRARY_COUNT - 1, skip: 0 }];
  return { imageTags, runtimeImages };
}

/** @returns {Object} an empty map grid object with a short east-west road and stale road images */
function gridsWithRoad() {
  const grids = {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    random: new Uint8Array(CELLS),
    buildings: [],
    orientation: 0,
  };
  for (let x = 40; x < 46; x++) {
    grids.terrain[gridIndex(x, 40)] = TERRAIN_ROAD;
    grids.images[gridIndex(x, 40)] = STALE_EDITOR_IMAGE;
  }
  return grids;
}

test("the road pass replaces stale road images with the neighbour-based road image", () => {
  const context = syntheticContext();
  const grids = gridsWithRoad();
  refreshRoadImages(context, grids, 0);
  for (let x = 40; x < 46; x++) {
    const index = gridIndex(x, 40);
    assert.notEqual(grids.images[index], STALE_EDITOR_IMAGE);
    assert.equal(grids.images[index], roadImage(context, grids, x, 40, { orientation: 0 }));
  }
});

test("the surface refresh of a loaded map runs the road pass", () => {
  const grids = gridsWithRoad();
  refreshSurfaceImages(syntheticContext(), {}, grids, 0);
  assert.notEqual(grids.images[gridIndex(42, 40)], STALE_EDITOR_IMAGE);
});

test("a road on a flood object that is no floodplain takes the floodplain road picture", () => {
  const context = syntheticContext();
  const grids = gridsWithRoad();
  const index = gridIndex(42, 40);
  const plain = roadImage(context, grids, 42, 40, { orientation: 0 });
  const onObject = roadImage(context, grids, 42, 40, { orientation: 0, floodObjects: new Set([index]) });
  assert.notEqual(onObject, plain);
  grids.terrain[index] |= 65536;
  assert.equal(roadImage(context, grids, 42, 40, { orientation: 0 }), onObject);
});

test("the road pass leaves bridges over water alone", () => {
  const grids = gridsWithRoad();
  const index = gridIndex(43, 40);
  grids.terrain[index] |= 4;
  refreshRoadImages(syntheticContext(), grids, 0);
  assert.equal(grids.images[index], STALE_EDITOR_IMAGE);
});

test("the live desirability step writes the map grid that paves the roads", () => {
  const context = syntheticContext();
  const grids = gridsWithRoad();
  grids.desirability = new Int8Array(CELLS);
  const statue = 5;
  const buildings = [null, { state: 1, buildingType: statue, x: 42, y: 41, size: 1 }];
  const state = { grids, buildings, highestBuildingId: 1, desirabilityModels: { [statue]: { value: 10, step: 1, stepSize: -2, range: 3 } } };
  const near = gridIndex(42, 40);
  const dirt = roadImage(context, grids, 42, 40, { orientation: 0 });
  assert.equal(isBuildableTile(context, grids, near), false);
  updateDesirabilityGrid(state);
  assert.equal(state.desirabilityGrid, grids.desirability);
  assert.ok(grids.desirability[near] > 4);
  assert.equal(isBuildableTile(context, grids, near), true);
  refreshRoadImages(context, grids, 0, state);
  assert.notEqual(grids.images[near], dirt);
});

test("the road pass keeps a plaza", () => {
  const grids = gridsWithRoad();
  const index = gridIndex(41, 40);
  grids.footprints[index] = 128;
  refreshRoadImages(syntheticContext(), grids, 0);
  assert.equal(grids.images[index], STALE_EDITOR_IMAGE);
});

test("a gatehouse whose passage points at a road tile continues the road", () => {
  const context = syntheticContext();
  const grids = gridsWithRoad();
  const gate = gridIndex(46, 40);
  grids.terrain[gate] = TERRAIN_GATEHOUSE;
  grids.buildingIds[gate] = 1;
  const image = (type, subtype) => roadImage(context, grids, 45, 40, { buildings: [undefined, { buildingType: type, subtype }] });
  const end = roadImage(context, grids, 45, 40);
  const through = roadImage(context, grids, 44, 40);
  assert.notEqual(end, through);
  assert.equal(image(BuildingType.MudGatehouseUp, 2), through);
  assert.equal(image(BuildingType.MudGatehouseUp, 1), end, "a passage across the road does not join it");
  assert.equal(image(BuildingType.MudTower, 2), end, "only gatehouses join a road");
});
