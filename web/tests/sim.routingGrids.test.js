// Tests for the native citizen routing grid (js/sim/routingGrids.js): the cost of open, road, blocked and building tiles.
import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { buildCitizenRouting, citizenCostAt, ensureRoutingGrids } from "../js/sim/routingGrids.js";
import { dragPreview } from "../js/sim/constructionDrag.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** Terrain flags of the fixtures (native TerrainFlags.h). */
const ROAD = 64;
const WATER = 4;
const FLOODPLAIN = 65536;
const TREE = 1;
const RUBBLE = 4096;
const ACCESS_RAMP = 1024;
const ROCK = 2;

/**
 * Builds a fixture city state whose terrain is all clear land except the given tiles.
 * @param {Object<number, number>} flags terrain flags by grid index
 * @returns {Object} city state with grids
 */
function fixture(flags) {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  for (const [index, value] of Object.entries(flags)) terrain[Number(index)] = value >>> 0;
  return {
    grids: { terrain, buildingIds: new Int16Array(terrain.length) },
    buildings: [],
    mapOrigin: 0,
    mapWidth: MAP_SIDE,
    mapHeight: MAP_SIDE,
  };
}

test("a road tile costs 0 and a clear tile costs 4", () => {
  const state = fixture({ 10: ROAD });
  assert.equal(citizenCostAt(state, 10), 0);
  assert.equal(citizenCostAt(state, 11), 4);
});

test("ramps and rubble cost 2, trees cost 4", () => {
  const state = fixture({ 1: ACCESS_RAMP, 2: RUBBLE, 3: TREE });
  assert.equal(citizenCostAt(state, 1), 2);
  assert.equal(citizenCostAt(state, 2), 2);
  assert.equal(citizenCostAt(state, 3), 4);
});

test("water on floodplain is blocked; rock is blocked", () => {
  const state = fixture({ 5: WATER | FLOODPLAIN, 6: ROCK });
  assert.equal(citizenCostAt(state, 5), -1);
  assert.equal(citizenCostAt(state, 6), -1);
});

test("the built grid holds 0 on road tiles and 4 on clear tiles", () => {
  const state = fixture({ 7: ROAD });
  const grid = buildCitizenRouting(state);
  assert.equal(grid.length, MAP_SIDE * MAP_SIDE);
  assert.equal(grid[7], 0);
  assert.equal(grid[8], 4);
  assert.equal(state.grids.citizenRouting, grid);
});

test("a non-floodplain flood tile takes its cost from its floodplain edge image", () => {
  const EDGE_BASE = 1000;
  const state = fixture({ 20: TREE, 21: TREE, 22: TREE });
  state.grids.images = new Uint32Array(MAP_SIDE * MAP_SIDE);
  state.grids.images[20] = EDGE_BASE + 3;
  state.grids.images[21] = EDGE_BASE + 52;
  state.grids.images[22] = EDGE_BASE + 49;
  state.grids.imageBases = { floodplainEdge: EDGE_BASE };
  state.flood = { lists: [{ tiles: [20, 21, 22].map((gridOffset) => ({ gridOffset, isFloodplain: 0 })) }] };
  assert.equal(citizenCostAt(state, 20), 4, "an edge image below 48 is open ground");
  assert.equal(citizenCostAt(state, 21), -5, "a crossing piece (native 251)");
  assert.equal(citizenCostAt(state, 22), -1, "any other edge image blocks");
});

test("a building tile without a record is cleared and keeps its citizen cost", () => {
  const BUILDING = 8;
  const state = fixture({ 30: BUILDING });
  state.grids.images = new Uint32Array(MAP_SIDE * MAP_SIDE);
  state.grids.edges = new Uint8Array(MAP_SIDE * MAP_SIDE);
  state.grids.footprints = new Uint8Array(MAP_SIDE * MAP_SIDE).fill(255);
  const grid = buildCitizenRouting(state);
  assert.equal(grid[30], -1, "the cell keeps the blocked start value");
  assert.equal(state.grids.terrain[30] & BUILDING, 0);
  assert.equal(state.grids.edges[30], 64);
  assert.equal(state.grids.footprints[30], 240);
  assert.equal(state.buildingsWithoutIdCleared, 1);
});

test("a road drag is routed before the first tick once the load built the routing grids", () => {
  const state = fixture({});
  state.grids.images = new Uint32Array(MAP_SIDE * MAP_SIDE);
  state.grids.edges = new Uint8Array(MAP_SIDE * MAP_SIDE);
  state.grids.footprints = new Uint8Array(MAP_SIDE * MAP_SIDE);
  const models = { [BuildingType.Road]: { cost: 4 } };
  assert.equal(ensureRoutingGrids(state), true);
  const preview = dragPreview(state.grids, state, BuildingType.Road, 114, 100, 114, 104, models);
  assert.equal(preview.routed, true);
  assert.equal(preview.cost, 20, "five tiles");
});

test("the city screen builds the routing grids after the map images of the load (SavedGameInitialize order)", () => {
  const source = readFileSync(new URL("../js/ui/screens/cityScreen.js", import.meta.url), "utf8");
  const images = source.indexOf("rebuildMapImages(context, state, this.map");
  const routes = source.indexOf("ensureRoutingGrids(state);");
  assert.ok(images > 0 && routes > images);
  assert.ok(source.indexOf("state.grids = this.map") < routes);
});

test("the city screen marks the gardens and lays the rotated buildings after the routes, the networks and the access", () => {
  const source = readFileSync(new URL("../js/ui/screens/cityScreen.js", import.meta.url), "utf8");
  const access = source.indexOf("updateKingdomAccess(state);", source.indexOf("ensureRoutingGrids(state);"));
  const finish = source.indexOf("finishLoadedImages(context, state, this.map");
  const slots = source.indexOf("rebuildMonumentSlots(state);", finish);
  assert.ok(access > 0 && finish > access && slots > finish);
});

test("a water lift costs -6 along the even axis of the view and -4 along the odd one", () => {
  const state = fixture({ 30: 8 });
  state.grids.buildingIds[30] = 1;
  state.buildings = [null, { state: 1, buildingType: BuildingType.WaterLift, orientation: 0 }];
  state.mapOrientation = 0;
  assert.equal(citizenCostAt(state, 30), -6);
  state.buildings[1].orientation = 1;
  assert.equal(citizenCostAt(state, 30), -4);
  state.mapOrientation = 2;
  assert.equal(citizenCostAt(state, 30), -6);
});
