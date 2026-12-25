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
