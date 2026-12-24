/** Tests of the construction site requirements (sim/constructionRequirements.js) and their use in canPlace. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { checkPlacement, SiteWarning, TERRAIN_FLOODPLAIN, TERRAIN_MEADOW, TERRAIN_ROCK, TERRAIN_WALL, TERRAIN_ROAD, TERRAIN_GROUNDWATER, TERRAIN_WATER, TERRAIN_ORE_ROCK, MAX_ACTIVE_DOCKS } from "../js/sim/constructionRequirements.js";
import { canPlace, PlacementReason } from "../js/sim/construction.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const ANCHOR_X = 60;
const ANCHOR_Y = 60;
const ADJACENT = 1;

/** @returns {Object} empty construction grids of the city size */
function emptyGrids() {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
  };
}

/**
 * Adds terrain bits to one tile.
 * @param {Object} grids construction grids
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {number} bits terrain bits to set
 * @returns {void}
 */
function setTerrain(grids, x, y, bits) {
  grids.terrain[gridIndex(x, y)] |= bits;
}

/**
 * City state holding the given number of docks in use.
 * @param {number} docks number of dock records in use
 * @returns {Object} state with buildings
 */
function stateWithDocks(docks) {
  const buildings = [{ id: 0, state: BuildingState.Unused }];
  for (let id = 1; id <= docks; id++) {
    buildings.push({ id, state: BuildingState.InUse, buildingType: BuildingType.Dock });
  }
  const totalBuildings = [];
  totalBuildings[BuildingType.Dock] = docks;
  return { buildings, totalBuildings, city: { treasury: 0 } };
}

test("farms need meadow or floodplain beside them", () => {
  const grids = emptyGrids();
  assert.deepEqual(checkPlacement(grids, null, BuildingType.GrainFarm, ANCHOR_X, ANCHOR_Y),
    { ok: false, warning: SiteWarning.farmsOnMeadow });
  setTerrain(grids, ANCHOR_X + ADJACENT, ANCHOR_Y, TERRAIN_MEADOW);
  assert.deepEqual(checkPlacement(grids, null, BuildingType.GrainFarm, ANCHOR_X, ANCHOR_Y), { ok: true, warning: null });
  const floodGrids = emptyGrids();
  setTerrain(floodGrids, ANCHOR_X, ANCHOR_Y - ADJACENT, TERRAIN_FLOODPLAIN);
  assert.equal(checkPlacement(floodGrids, null, BuildingType.FigFarm, ANCHOR_X, ANCHOR_Y).ok, true);
});

test("cattle ranches have no meadow requirement", () => {
  assert.equal(checkPlacement(emptyGrids(), null, BuildingType.CattleRanch, ANCHOR_X, ANCHOR_Y).ok, true);
});

test("a stone quarry needs rock near it and a gold mine needs ore rock", () => {
  const grids = emptyGrids();
  assert.equal(checkPlacement(grids, null, BuildingType.StoneQuarry, ANCHOR_X, ANCHOR_Y).warning, SiteWarning.rockyAreas);
  setTerrain(grids, ANCHOR_X + ADJACENT, ANCHOR_Y + ADJACENT, TERRAIN_ROCK);
  assert.equal(checkPlacement(grids, null, BuildingType.StoneQuarry, ANCHOR_X, ANCHOR_Y).ok, true);
  assert.equal(checkPlacement(grids, null, BuildingType.GoldMine, ANCHOR_X, ANCHOR_Y).ok, false);
  setTerrain(grids, ANCHOR_X + ADJACENT, ANCHOR_Y + ADJACENT, TERRAIN_ORE_ROCK);
  assert.equal(checkPlacement(grids, null, BuildingType.GoldMine, ANCHOR_X, ANCHOR_Y).ok, true);
});

test("a clay pit needs water or floodplain within reach", () => {
  const grids = emptyGrids();
  assert.equal(checkPlacement(grids, null, BuildingType.ClayPit, ANCHOR_X, ANCHOR_Y).warning, SiteWarning.clayPitsCloseWater);
  setTerrain(grids, ANCHOR_X + ADJACENT, ANCHOR_Y, TERRAIN_WATER);
  assert.equal(checkPlacement(grids, null, BuildingType.ClayPit, ANCHOR_X, ANCHOR_Y).ok, true);
});

test("towers need a thick wall, every tile of the 2x2 area", () => {
  const grids = emptyGrids();
  for (const [dx, dy] of [[0, 0], [1, 0], [0, 1]]) setTerrain(grids, ANCHOR_X + dx, ANCHOR_Y + dy, TERRAIN_WALL);
  assert.equal(checkPlacement(grids, null, BuildingType.Tower, ANCHOR_X, ANCHOR_Y).warning, SiteWarning.towersOnThickWalls);
  setTerrain(grids, ANCHOR_X + ADJACENT, ANCHOR_Y + ADJACENT, TERRAIN_WALL);
  assert.equal(checkPlacement(grids, null, BuildingType.Tower, ANCHOR_X, ANCHOR_Y).ok, true);
});

test("a roadblock must stand on a road", () => {
  const grids = emptyGrids();
  assert.equal(checkPlacement(grids, null, BuildingType.Roadblock, ANCHOR_X, ANCHOR_Y).warning, SiteWarning.roadblocksOnRoads);
  setTerrain(grids, ANCHOR_X, ANCHOR_Y, TERRAIN_ROAD);
  assert.equal(checkPlacement(grids, null, BuildingType.Roadblock, ANCHOR_X, ANCHOR_Y).ok, true);
});

test("a well needs groundwater under its footprint", () => {
  const grids = emptyGrids();
  assert.equal(checkPlacement(grids, null, BuildingType.Well, ANCHOR_X, ANCHOR_Y).warning, SiteWarning.needsGroundwater);
  setTerrain(grids, ANCHOR_X, ANCHOR_Y, TERRAIN_GROUNDWATER);
  assert.equal(checkPlacement(grids, null, BuildingType.Well, ANCHOR_X, ANCHOR_Y).ok, true);
});

test("a dock needs open water next to it and respects the active dock limit", () => {
  const grids = emptyGrids();
  assert.equal(checkPlacement(grids, null, BuildingType.Dock, ANCHOR_X, ANCHOR_Y).warning, SiteWarning.inlandLakeNoAccessSea);
  setTerrain(grids, ANCHOR_X + ADJACENT, ANCHOR_Y, TERRAIN_WATER);
  assert.equal(checkPlacement(grids, null, BuildingType.Dock, ANCHOR_X, ANCHOR_Y).ok, true);
  assert.equal(checkPlacement(grids, stateWithDocks(MAX_ACTIVE_DOCKS), BuildingType.Dock, ANCHOR_X, ANCHOR_Y).warning,
    SiteWarning.maxDocks);
  assert.equal(checkPlacement(grids, stateWithDocks(MAX_ACTIVE_DOCKS - 1), BuildingType.Dock, ANCHOR_X, ANCHOR_Y).ok, true);
});

test("a type without requirements passes", () => {
  assert.deepEqual(checkPlacement(emptyGrids(), null, BuildingType.HouseCrudeHut, ANCHOR_X, ANCHOR_Y), { ok: true, warning: null });
});

test("canPlace reports a requirement refusal with its warning and passes once the site qualifies", () => {
  const grids = emptyGrids();
  const refused = canPlace(grids, BuildingType.GrainFarm, ANCHOR_X, ANCHOR_Y);
  assert.equal(refused.ok, false);
  assert.equal(refused.reason, PlacementReason.requirement);
  assert.equal(refused.warning, SiteWarning.farmsOnMeadow);
  setTerrain(grids, ANCHOR_X + ADJACENT, ANCHOR_Y, TERRAIN_MEADOW);
  assert.deepEqual(canPlace(grids, BuildingType.GrainFarm, ANCHOR_X, ANCHOR_Y), { ok: true, reason: null, warning: null });
});

test("the dock limit reads the count of the last count step, not the live records", () => {
  const grids = emptyGrids();
  setTerrain(grids, ANCHOR_X, ANCHOR_Y, TERRAIN_WATER);
  const state = stateWithDocks(MAX_ACTIVE_DOCKS);
  state.totalBuildings[BuildingType.Dock] = MAX_ACTIVE_DOCKS - 1;
  assert.notEqual(checkPlacement(grids, state, BuildingType.Dock, ANCHOR_X, ANCHOR_Y).warning, SiteWarning.maxDocks);
  state.totalBuildings[BuildingType.Dock] = MAX_ACTIVE_DOCKS;
  state.buildings.length = 1;
  assert.equal(checkPlacement(grids, state, BuildingType.Dock, ANCHOR_X, ANCHOR_Y).warning, SiteWarning.maxDocks);
});
