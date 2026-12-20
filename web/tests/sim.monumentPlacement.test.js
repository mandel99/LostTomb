// Tests for the monument placement (js/sim/monumentPlacement.js): terrain masks, the lighthouse and sun temple part
// tables, site validity through canPlace and placeBuilding, and the site registration with monuments.js.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  MonumentTerrain, PLACEMENT_BLOCKED_MASK, MONUMENT_BLOCKED_MASK, LIGHTHOUSE_PARTS, SUN_TEMPLE_PARTS, SUN_TEMPLE_STONE,
  monumentFootprint, checkMonumentSite, registerMonumentSite, isMonumentPlacementType,
} from "../js/sim/monumentPlacement.js";
import { canPlace, placeBuilding } from "../js/sim/construction.js";
import { checkPlacement } from "../js/sim/constructionRequirements.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MonumentKind } from "../js/sim/monuments.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;

/** Builds an empty grid object with the arrays placeBuilding writes. */
function emptyGrids() {
  return {
    images: new Array(CELLS).fill(0),
    buildingIds: new Array(CELLS).fill(0),
    footprints: new Array(CELLS).fill(0),
    edges: new Array(CELLS).fill(0),
    terrain: new Array(CELLS).fill(0),
  };
}

/** Builds a grid object whose every tile is rock, the base a lighthouse needs. */
function rockGrids() {
  const grids = emptyGrids();
  for (let y = 0; y < MAP_SIDE; y++) {
    for (let x = 0; x < MAP_SIDE; x++) grids.terrain[gridIndex(x, y)] = MonumentTerrain.rock;
  }
  grids.terrain[gridIndex(12, 16)] = 0; // the lighthouse tower tile of an anchor at (10, 10) must be free
  return grids;
}

/** Builds a city state with a few unused building records and enough treasury. */
function emptyState() {
  const buildings = [{ id: 0, state: BuildingState.Unused }];
  for (let id = 1; id < 20; id++) buildings.push({ id, state: BuildingState.Unused });
  return { buildings, city: { treasury: 1000 }, currentCity: 1, monumentSites: [], onEvent: null };
}

test("terrain masks match the native placement masks", () => {
  assert.equal(PLACEMENT_BLOCKED_MASK, 4278179695);
  assert.equal(MONUMENT_BLOCKED_MASK, 4278179694);
  assert.equal(MONUMENT_BLOCKED_MASK & MonumentTerrain.tree, 0);
  assert.equal(PLACEMENT_BLOCKED_MASK & MonumentTerrain.shrub, 0);
});

test("lighthouse part table keeps the native offsets and sizes", () => {
  assert.deepEqual(LIGHTHOUSE_PARTS.map((p) => [p.dx, p.dy, p.size, p.kind]), [[0, 0, 6, 0], [2, 6, 1, 1]]);
  assert.equal(isMonumentPlacementType(BuildingType.Lighthouse), true);
  assert.equal(isMonumentPlacementType(BuildingType.Pyramid), false);
});

test("footprint lists the square part and the tower tile in order", () => {
  const parts = monumentFootprint(BuildingType.Lighthouse, 10, 20);
  assert.equal(parts.length, 2);
  assert.equal(parts[0].tiles.length, 36);
  assert.deepEqual(parts[0].tiles[0], { x: 10, y: 20 });
  assert.deepEqual(parts[0].tiles[35], { x: 15, y: 25 });
  assert.deepEqual(parts[1].tiles, [{ x: 12, y: 26 }]);
  assert.deepEqual(monumentFootprint(BuildingType.Pyramid, 10, 20), []);
});

test("site is valid on clear land and refused at the map margin", () => {
  const grids = rockGrids();
  assert.deepEqual(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10), { ok: true, reason: null });
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 2, 10).reason, "outside-map");
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 222, 10).reason, "outside-map");
  assert.equal(checkMonumentSite(grids, BuildingType.Pyramid, 10, 10).reason, "unsupported");
});

test("rock is required under the base and the tower tile must be free", () => {
  const grids = rockGrids();
  grids.terrain[gridIndex(11, 11)] = MonumentTerrain.tree;
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10).reason, "terrain");
  grids.terrain[gridIndex(11, 11)] = MonumentTerrain.rock;
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10).ok, true);
  grids.terrain[gridIndex(12, 16)] = MonumentTerrain.rock;
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10).reason, "terrain");
  grids.terrain[gridIndex(12, 16)] = MonumentTerrain.rock | MonumentTerrain.shrub;
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10).reason, "terrain");
});

test("canPlace and checkPlacement use the monument parts", () => {
  const grids = rockGrids();
  assert.equal(canPlace(grids, BuildingType.Lighthouse, 10, 10).ok, true);
  assert.equal(checkPlacement(grids, null, BuildingType.Lighthouse, 10, 10).ok, true);
  grids.terrain[gridIndex(14, 14)] = MonumentTerrain.building;
  assert.equal(canPlace(grids, BuildingType.Lighthouse, 10, 10).reason, "terrain");
  assert.equal(checkPlacement(grids, null, BuildingType.Lighthouse, 10, 10).ok, false);
});

test("placeBuilding writes every monument part and registers the site", () => {
  const grids = rockGrids();
  const state = emptyState();
  const models = { [BuildingType.Lighthouse]: { cost: 50, stoneNeeded: 30 } };
  const result = placeBuilding(grids, state, BuildingType.Lighthouse, 10, 10, models);
  assert.equal(result.ok, true);
  assert.equal(state.city.treasury, 950);
  assert.equal(state.buildings[result.id].size, 6);
  assert.equal(grids.buildingIds[gridIndex(15, 15)], result.id);
  assert.equal(grids.buildingIds[gridIndex(12, 16)], result.id);
  assert.equal(grids.buildingIds[gridIndex(16, 16)], 0);
  assert.equal(grids.edges[gridIndex(10, 15)] !== 0, true);
  assert.equal(state.monumentSites.length, 1);
  assert.equal(state.monumentSites[0].kind, MonumentKind.lighthouse);
  assert.equal(state.monumentSites[0].stoneNeeded, 30);
  assert.equal(state.monumentSites[0].buildingId, result.id);
});

test("placeBuilding refuses a blocked monument without writing", () => {
  const grids = rockGrids();
  const state = emptyState();
  grids.terrain[gridIndex(10, 10)] = MonumentTerrain.tree;
  const result = placeBuilding(grids, state, BuildingType.Lighthouse, 10, 10, null);
  assert.equal(result.ok, false);
  assert.equal(result.reason, "terrain");
  assert.equal(state.city.treasury, 1000);
  assert.equal(grids.buildingIds[gridIndex(12, 12)], 0);
  assert.equal(state.monumentSites.length, 0);
});

test("registerMonumentSite needs a positive stone count", () => {
  const state = { monumentSites: [] };
  assert.equal(registerMonumentSite(state, BuildingType.Lighthouse, 3, null), null);
  assert.equal(registerMonumentSite(state, BuildingType.Lighthouse, 3, { [BuildingType.Lighthouse]: { stoneNeeded: 0 } }), null);
  assert.equal(registerMonumentSite(state, BuildingType.Pyramid, 3, { [BuildingType.Pyramid]: { stoneNeeded: 5 } }), null);
  assert.equal(registerMonumentSite(state, BuildingType.Lighthouse, 3, { [BuildingType.Lighthouse]: { stoneNeeded: 5 } }).stoneNeeded, 5);
  assert.equal(state.monumentSites.length, 1);
});

test("sun temple part table keeps the native 100 parts in order", () => {
  assert.equal(SUN_TEMPLE_PARTS.length, 100);
  assert.deepEqual([SUN_TEMPLE_PARTS[0].dx, SUN_TEMPLE_PARTS[0].dy, SUN_TEMPLE_PARTS[0].size], [-3, -8, 5]);
  assert.deepEqual([SUN_TEMPLE_PARTS[1].dx, SUN_TEMPLE_PARTS[1].dy, SUN_TEMPLE_PARTS[1].size], [0, 0, 2]);
  assert.deepEqual([SUN_TEMPLE_PARTS[99].dx, SUN_TEMPLE_PARTS[99].dy, SUN_TEMPLE_PARTS[99].size], [-1, 9, 3]);
  assert.equal(SUN_TEMPLE_PARTS.reduce((sum, p) => sum + p.size * p.size, 0), 135);
  assert.equal(SUN_TEMPLE_STONE, 220);
  assert.equal(isMonumentPlacementType(BuildingType.SunTemple), true);
});

test("sun temple footprint covers every part and its site rule ignores shrub but not buildings", () => {
  const parts = monumentFootprint(BuildingType.SunTemple, 60, 60);
  assert.equal(parts.length, 100);
  assert.deepEqual(parts[0].tiles[0], { x: 57, y: 52 });
  const grids = emptyGrids();
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 60).ok, true);
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 10).reason, "outside-map");
  grids.terrain[gridIndex(57, 52)] = MonumentTerrain.shrub;
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 60).ok, true);
  grids.terrain[gridIndex(57, 52)] = MonumentTerrain.tree;
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 60).ok, true);
  grids.terrain[gridIndex(57, 52)] = MonumentTerrain.building;
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 60).reason, "terrain");
});

test("placeBuilding registers a sun temple site with the native stone", () => {
  const grids = emptyGrids();
  const state = emptyState();
  const result = placeBuilding(grids, state, BuildingType.SunTemple, 60, 60, null);
  assert.equal(result.ok, true);
  assert.equal(grids.buildingIds[gridIndex(57, 52)], result.id);
  assert.equal(state.monumentSites.length, 1);
  assert.equal(state.monumentSites[0].kind, MonumentKind.sunTemple);
  assert.equal(state.monumentSites[0].stoneNeeded, 220);
});
