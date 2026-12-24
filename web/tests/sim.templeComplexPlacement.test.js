// Tests for the temple complex placement (js/sim/templeComplexPlacement.js, construction.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { placeBuilding } from "../js/sim/construction.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import {
  TempleSite, templeComplexCanPlace, templeComplexPreview, templeComplexRotation, templeComplexSiteTiles, templeUpgradeWarning,
} from "../js/sim/templeComplexPlacement.js";
import { templeComplexAreaClear } from "../js/sim/templeComplexClear.js";

const CELLS = MAP_SIDE * MAP_SIDE;
/** Terrain bit of a tree tile. */
const TERRAIN_TREE = 1;

/** Builds empty grids for placeBuilding. */
function emptyGrids() {
  return {
    images: new Array(CELLS).fill(0), buildingIds: new Array(CELLS).fill(0), footprints: new Array(CELLS).fill(0),
    edges: new Array(CELLS).fill(0), terrain: new Array(CELLS).fill(0), orientation: 0,
  };
}

/** Builds a city state with free records. */
function emptyState() {
  const buildings = [{ id: 0, state: BuildingState.Unused, prevPartBuildingId: 0 }];
  for (let id = 1; id < 50; id++) buildings.push({ id, state: BuildingState.Unused, prevPartBuildingId: 0 });
  return {
    buildings, city: { treasury: 5000, templeComplexPlaced: 0 }, currentCity: 1, onEvent: null, gridStart: 0,
    cityOrientation: 0, buildRotation: 0,
  };
}

test("the rotation toggles between the two allowed for the view", () => {
  assert.equal(templeComplexRotation(0, 0, true), 3);
  assert.equal(templeComplexRotation(0, 3, true), 0);
  assert.equal(templeComplexRotation(0, 1, false), 0);
  assert.equal(templeComplexRotation(2, 0, true), 1);
  assert.equal(templeComplexRotation(2, 1, true), 0);
  assert.equal(templeComplexRotation(4, 0, false), 2);
  assert.equal(templeComplexRotation(6, 1, false), 3);
});

test("the site is 13 by 7 tiles around the cursor", () => {
  const tiles = templeComplexSiteTiles(0, 0, 20, 20);
  assert.equal(tiles.length, 91);
  assert.deepEqual(tiles[0], { x: 20, y: 18 });
  assert.deepEqual(tiles[90], { x: 32, y: 24 });
  const turned = templeComplexSiteTiles(0, 3, 20, 20);
  assert.deepEqual(turned[0], { x: 18, y: 20 });
  assert.deepEqual(turned[90], { x: 24, y: 32 });
});

test("a tree or a walker blocks the site", () => {
  const state = emptyState();
  const grids = emptyGrids();
  assert.equal(templeComplexCanPlace(state, grids, 20, 20), TempleSite.Fits);
  grids.terrain[gridIndex(32, 24)] = TERRAIN_TREE;
  assert.equal(templeComplexCanPlace(state, grids, 20, 20), TempleSite.Blocked);
  assert.equal(templeComplexPreview(state, grids, 20, 20).fits, false);
  grids.terrain[gridIndex(32, 24)] = 0;
  grids.walkerIds = new Array(CELLS).fill(0);
  grids.walkerIds[gridIndex(20, 18)] = 7;
  assert.equal(templeComplexCanPlace(state, grids, 20, 20), TempleSite.Blocked);
});

test("placing a complex writes three linked parts and one complex per city", () => {
  const state = emptyState();
  const grids = emptyGrids();
  const models = { [BuildingType.TempleComplexBast]: { cost: 1000 } };
  const result = placeBuilding(grids, state, BuildingType.TempleComplexBast, 20, 20, models);
  assert.equal(result.ok, true);
  const root = state.buildings[result.id];
  const middle = state.buildings[root.nextPartBuildingId];
  const end = state.buildings[middle.nextPartBuildingId];
  assert.equal(middle.prevPartBuildingId, root.id);
  assert.equal(end.prevPartBuildingId, middle.id);
  assert.equal(end.nextPartBuildingId, 0);
  assert.deepEqual([root.x, middle.x, end.x], [20, 23, 26]);
  assert.deepEqual([root.subtype, middle.subtype, end.subtype], [0, 1, 2]);
  assert.equal(root.industryOrientation, 0);
  assert.equal(state.city.templeComplexPlaced, 1);
  assert.equal(state.city.templeComplexUpgrades, 2);
  assert.equal(state.city.templeComplexBuildingId, root.id);
  assert.equal(state.city.templeGodBonus, 10);
  assert.equal(state.city.treasury, 4000);
  assert.equal(grids.buildingIds[gridIndex(20, 20)], root.id);
  assert.equal(grids.buildingIds[gridIndex(28, 22)], end.id);
  const second = placeBuilding(grids, state, BuildingType.TempleComplexRa, 60, 60, models);
  assert.equal(second.ok, false);
});

test("an altar needs a complex under the cursor and only once", () => {
  const state = emptyState();
  const grids = emptyGrids();
  assert.equal(templeUpgradeWarning(state, grids, BuildingType.TempleComplexAltar, gridIndex(21, 21)), 73);
  const result = placeBuilding(grids, state, BuildingType.TempleComplexOsiris, 20, 20, {});
  assert.equal(templeUpgradeWarning(state, grids, BuildingType.TempleComplexAltar, gridIndex(60, 60)), 75);
  assert.equal(templeUpgradeWarning(state, grids, BuildingType.TempleComplexAltar, gridIndex(24, 21)), 0);
  const altar = placeBuilding(grids, state, BuildingType.TempleComplexAltar, 24, 21, {});
  assert.equal(altar.ok, true);
  assert.equal(state.buildings[result.id].templeUpgrade, 1);
  assert.equal(templeUpgradeWarning(state, grids, BuildingType.TempleComplexAltar, gridIndex(24, 21)), 74);
  assert.equal(templeUpgradeWarning(state, grids, BuildingType.TempleComplexOracle, gridIndex(24, 21)), 0);
});

test("the unique buildings and the tax collector follow the commit checks", () => {
  const state = emptyState();
  const grids = emptyGrids();
  assert.equal(placeBuilding(grids, state, BuildingType.TaxCollector, 30, 30, {}).ok, false);
  state.city.militaryAcademyPlaced = 1;
  assert.equal(placeBuilding(grids, state, BuildingType.MilitaryAcademy, 40, 40, {}).ok, false);
  state.city.palacePlaced = 1;
  assert.equal(placeBuilding(grids, state, BuildingType.TaxCollector, 30, 30, {}).ok, true);
});

test("clearing a complex frees its decoration tiles but not its part tiles", () => {
  const state = emptyState();
  const grids = emptyGrids();
  grids.random = new Array(CELLS).fill(0);
  state.grids = grids;
  const result = placeBuilding(grids, state, BuildingType.TempleComplexOsiris, 20, 20, {});
  assert.equal(grids.buildingIds[gridIndex(20, 18)], result.id);
  templeComplexAreaClear(state, result.id);
  assert.equal(grids.buildingIds[gridIndex(20, 18)], 0);
  assert.equal(grids.terrain[gridIndex(20, 18)] & 8, 0);
  assert.equal(state.rubbleTypes.get(gridIndex(20, 18)), BuildingType.TempleComplexOsiris);
  assert.equal(grids.buildingIds[gridIndex(21, 21)], result.id);
});

test("the later parts of a demolished complex meet their zeroed root at the corner of a large map", () => {
  const state = emptyState();
  const grids = emptyGrids();
  grids.random = new Array(CELLS).fill(0);
  state.grids = grids;
  const result = placeBuilding(grids, state, BuildingType.TempleComplexOsiris, 20, 20, {});
  Object.assign(state.buildings[result.id], { x: 0, y: 0, orientation: 0, buildingType: 0 });
  state.gridStart = 229; // first tile of a map 226 tiles wide
  assert.doesNotThrow(() => templeComplexAreaClear(state, result.id));
  assert.equal(grids.buildingIds[gridIndex(20, 18)], result.id);
});
