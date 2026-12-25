// Tests of the construction undo (js/sim/undoArming.js backup, js/sim/undoRestore.js restore, native CityUndoPerform).
import { test } from "node:test";
import assert from "node:assert/strict";
import { backupConstruction, captureUndoBuilding, finishConstruction } from "../js/sim/undoArming.js";
import { BuildingState } from "../js/sim/cityState.js";
import { stepLifecycle } from "../js/sim/lifecycle.js";
import { canUndo, performUndo, sidebarUndo } from "../js/sim/undoRestore.js";
import { commitRoad } from "../js/sim/roadPlacement.js";
import { placeWallStrip } from "../js/sim/wallPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TERRAIN_ROAD = 64;
const TERRAIN_WALL = 16384;
const MODELS = { [BuildingType.Road]: { cost: 4 }, [BuildingType.MudWall]: { cost: 2 } };

/**
 * Builds empty grids of the city size.
 * @returns {Object} grids
 */
function emptyGrids() {
  return {
    images: new Uint32Array(CELLS).fill(7), buildingIds: new Int16Array(CELLS), footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS), terrain: new Uint32Array(CELLS), canalWater: new Uint8Array(CELLS),
    tileDirection: new Uint8Array(CELLS), fertility: new Uint8Array(CELLS), random: new Uint8Array(CELLS),
    citizenRouting: new Int8Array(CELLS).fill(4),
  };
}

/**
 * Builds a city state around the grids.
 * @param {Object} grids city grids
 * @returns {Object} city state
 */
function makeState(grids) {
  return { buildings: [], city: { treasury: 1000, constructionCurrentYear: 50 }, grids, onEvent: null };
}

test("a road is undone: the cost comes back and the terrain returns to its saved state", () => {
  const grids = emptyGrids();
  const state = makeState(grids);
  assert.equal(canUndo(state), false);
  backupConstruction(state, BuildingType.Road);
  const result = commitRoad(grids, state, null, { x: 20, y: 20 }, { x: 22, y: 20 }, MODELS);
  assert.equal(result.laid, 3);
  assert.equal(state.city.treasury, 988);
  assert.ok(grids.terrain[gridIndex(21, 20)] & TERRAIN_ROAD);
  assert.equal(canUndo(state), true);
  state.city.constructionCurrentYear = 62;
  assert.equal(performUndo(state), true);
  assert.equal(state.city.treasury, 1000);
  assert.equal(state.city.constructionCurrentYear, 50);
  assert.equal(grids.terrain[gridIndex(21, 20)] & TERRAIN_ROAD, 0);
  assert.equal(canUndo(state), false);
  assert.equal(performUndo(state), false);
});

test("a wall strip is undone with the charge after the credit", () => {
  const grids = emptyGrids();
  const state = makeState(grids);
  backupConstruction(state, BuildingType.MudWall);
  const result = placeWallStrip(grids, state, BuildingType.MudWall, 30, 30, 33, 30, MODELS);
  assert.ok(result.laid > 0);
  assert.ok(grids.terrain[gridIndex(31, 30)] & TERRAIN_WALL);
  assert.equal(state.city.treasury, 1000 - result.charged);
  assert.equal(sidebarUndo(state), true);
  assert.equal(state.city.treasury, 1000);
  assert.equal(grids.terrain[gridIndex(31, 30)] & TERRAIN_WALL, 0);
  assert.equal(state.undoTimer.redraw, 1);
});

test("a tile that holds a building keeps its image, a free tile gets the saved image", () => {
  const grids = emptyGrids();
  const state = makeState(grids);
  backupConstruction(state, BuildingType.Road);
  commitRoad(grids, state, null, { x: 40, y: 40 }, { x: 40, y: 40 }, MODELS);
  const free = gridIndex(40, 40);
  const built = gridIndex(41, 40);
  grids.images[free] = 99;
  grids.images[built] = 55;
  grids.buildingIds[built] = 3;
  performUndo(state);
  assert.equal(grids.images[free], 7);
  assert.equal(grids.images[built], 55);
});

test("a building construction is undone by handing the building to the lifecycle", () => {
  const grids = emptyGrids();
  const state = makeState(grids);
  state.buildings = [{ id: 0, state: 0 }, { id: 1, state: 1, buildingType: BuildingType.Potter, x: 10, y: 10 }];
  backupConstruction(state, BuildingType.Potter);
  captureUndoBuilding(state, 1);
  finishConstruction(state, 30);
  assert.equal(performUndo(state), true);
  assert.equal(state.buildings[1].state, BuildingState.Undo);
  assert.equal(state.city.treasury, 1030);
});

test("a demolition with the clear land tool is undone: the record and its tiles come back", () => {
  const grids = emptyGrids();
  const state = makeState(grids);
  state.buildings = [{ id: 0, state: 0 }, { id: 1, state: 1, buildingType: BuildingType.Potter, size: 2, x: 10, y: 10, gridOffset: gridIndex(10, 10) }];
  for (let row = 0; row < 2; row++) {
    for (let col = 0; col < 2; col++) {
      const index = gridIndex(10 + col, 10 + row);
      grids.buildingIds[index] = 1;
      grids.terrain[index] = 8;
      grids.footprints[index] = 1;
      grids.edges[index] = row * 8 + col;
    }
  }
  backupConstruction(state, BuildingType.ClearLand);
  captureUndoBuilding(state, 1);
  state.buildings[1].state = BuildingState.DeletedByPlayer;
  state.buildingTool = BuildingType.ClearLand;
  state.placementCost = 8;
  state.city.treasury -= 8;
  stepLifecycle(state, { groundImage: () => 0 });
  assert.equal(state.buildings[1].state, BuildingState.Unused);
  assert.equal(canUndo(state), true);
  assert.equal(performUndo(state), true);
  assert.equal(state.buildings[1].state, BuildingState.InUse);
  assert.equal(grids.buildingIds[gridIndex(11, 11)], 1);
  assert.equal(grids.terrain[gridIndex(11, 11)], 8);
  assert.equal(state.city.treasury, 1000);
});

test("an undone demolition of a warship wharf raises the wharf count that its release lowered", () => {
  const grids = emptyGrids();
  const state = makeState(grids);
  state.warshipWharfCount = 3;
  state.buildings = [{ id: 0, state: 0 }, { id: 1, state: 1, buildingType: BuildingType.WarshipWharf, size: 3, x: 10, y: 10, gridOffset: gridIndex(10, 10), boatWalkerId: 9 }];
  for (let row = 0; row < 3; row++) {
    for (let col = 0; col < 3; col++) {
      const index = gridIndex(10 + col, 10 + row);
      grids.buildingIds[index] = 1;
      grids.terrain[index] = 8;
      grids.footprints[index] = 2;
      grids.edges[index] = row * 8 + col;
    }
  }
  backupConstruction(state, BuildingType.ClearLand);
  captureUndoBuilding(state, 1);
  state.buildings[1].state = BuildingState.DeletedByPlayer;
  state.buildingTool = BuildingType.ClearLand;
  assert.equal(state.warshipWharfCount, 3, "a demolished wharf counts until the lifecycle releases it");
  stepLifecycle(state, { groundImage: () => 0 });
  assert.equal(state.warshipWharfCount, 2);
  assert.equal(performUndo(state), true);
  assert.equal(state.warshipWharfCount, 3);
  assert.equal(state.buildings[1].boatWalkerId, 0, "the wharf comes back without its boat");
});

test("an undone demolition gives a merged house its id back on the square of its type, then splits the empty house", () => {
  const grids = emptyGrids();
  const state = makeState(grids);
  Object.assign(state, { gridStart: 0, highestBuildingId: 1, rubbleTypes: new Map() });
  state.buildings = [{ id: 0, state: 0 }, { id: 1, state: 1, buildingType: BuildingType.HouseSturdyHut, size: 2, houseSize: 2,
    houseIsMerged: 1, housePopulation: 8, x: 10, y: 10, gridOffset: gridIndex(10, 10) }];
  const tiles = [[0, 0], [1, 0], [0, 1], [1, 1]].map(([dx, dy]) => gridIndex(10 + dx, 10 + dy));
  tiles.forEach((index, order) => {
    grids.buildingIds[index] = 1;
    grids.terrain[index] = 8;
    grids.footprints[index] = 1;
    grids.edges[index] = (order >> 1) * 8 + (order & 1);
  });
  backupConstruction(state, BuildingType.ClearLand);
  captureUndoBuilding(state, 1);
  state.buildings[1].state = BuildingState.DeletedByPlayer;
  state.buildingTool = BuildingType.ClearLand;
  stepLifecycle(state, { groundImage: () => 0 });
  assert.deepEqual(tiles.map((index) => state.rubbleTypes.get(index)), new Array(4).fill(BuildingType.HouseSturdyHut));
  assert.equal(performUndo(state), true);
  // Native CityUndoRestoreBuilding stamps the side of the type, one tile for a hut, so the split of the emptied house
  // clears that tile alone: the other three keep the kind the demolition left behind.
  assert.deepEqual(tiles.map((index) => state.rubbleTypes.get(index)), [BuildingType.HouseCrudeHut, BuildingType.HouseSturdyHut,
    BuildingType.HouseSturdyHut, BuildingType.HouseSturdyHut]);
  const ids = tiles.map((index) => grids.buildingIds[index]);
  assert.equal(ids[0], 1);
  assert.equal(new Set(ids).size, 4);
  assert.ok(ids.every((id) => state.buildings[id].buildingType === BuildingType.HouseCrudeHut && state.buildings[id].size === 1));
  assert.deepEqual(ids.map((id) => state.buildings[id].state), [BuildingState.InUse, BuildingState.Created, BuildingState.Created,
    BuildingState.Created]);
  assert.equal(state.buildings[1].housePopulation, 0);
});

test("an undone demolition of a temple complex stamps its first part on every square and the city's complex on the rest", () => {
  const grids = emptyGrids();
  const state = makeState(grids);
  Object.assign(state, { gridStart: 0, highestBuildingId: 3, rubbleTypes: new Map() });
  Object.assign(state.city, { templeComplexBuildingId: 1, templeComplexPlaced: 1, templeComplexUpgrades: 2 });
  /** One part of a complex that faces the top: three squares in a row from column 20. */
  const part = (id, prev, next) => ({ id, state: 1, buildingType: BuildingType.TempleComplexOsiris, size: 3, x: 17 + id * 3, y: 20,
    gridOffset: gridIndex(17 + id * 3, 20), orientation: 0, industryOrientation: 0, prevPartBuildingId: prev,
    nextPartBuildingId: next, subtype: id - 1 });
  state.buildings = [{ id: 0, state: 0, prevPartBuildingId: 0, nextPartBuildingId: 0 }, part(1, 0, 2), part(2, 1, 3), part(3, 2, 0)];
  for (let id = 1; id <= 3; id++) {
    for (let row = 0; row < 3; row++) {
      for (let col = 0; col < 3; col++) {
        const index = gridIndex(17 + id * 3 + col, 20 + row);
        grids.buildingIds[index] = id;
        grids.terrain[index] = 8;
        grids.footprints[index] = 2;
        grids.edges[index] = row * 8 + col;
      }
    }
  }
  // Tiles of the decoration block around the parts: the wall rows above and below and the gate side.
  const decoration = [[20, 18], [29, 20], [32, 22], [20, 24]].map(([x, y]) => gridIndex(x, y));
  for (const index of decoration) {
    grids.buildingIds[index] = 1;
    grids.terrain[index] = 8;
  }
  backupConstruction(state, BuildingType.ClearLand);
  // The clear land tool met the middle part first, then walked the chain back and forth.
  for (const id of [2, 1, 3]) {
    captureUndoBuilding(state, id);
    state.buildings[id].state = BuildingState.DeletedByPlayer;
  }
  state.buildingTool = BuildingType.ClearLand;
  stepLifecycle(state, { groundImage: () => 0 });
  assert.equal(state.city.templeComplexBuildingId, 0);
  assert.deepEqual(decoration.map((index) => grids.buildingIds[index]), [0, 0, 0, 0]);
  assert.equal(performUndo(state), true);
  // Native CityUndoTempleComplexCreate keeps the first part's id on all three squares; TempleComplexSetTile gives the
  // decoration the complex the city holds at that moment, here the middle part that was restored just before.
  assert.deepEqual([20, 23, 26].map((x) => grids.buildingIds[gridIndex(x + 2, 22)]), [1, 1, 1]);
  assert.deepEqual(decoration.map((index) => grids.buildingIds[index]), [2, 2, 2, 2]);
  assert.equal(grids.buildingIds[gridIndex(19, 18)], 0, "a tile beside the block is not part of it");
  assert.equal(state.city.templeComplexBuildingId, 3, "the last restored part is the city's complex");
  assert.equal(state.city.templeComplexPlaced, 1);
  assert.deepEqual(state.buildings.slice(1).map((b) => b.state), [BuildingState.InUse, BuildingState.InUse, BuildingState.InUse]);
});
