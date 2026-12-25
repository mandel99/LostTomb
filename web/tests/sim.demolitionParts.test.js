// Tests of the clear land questions, bridges and confirmed demolitions (demolitionParts.js, construction.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { demolitionQuestion, DemolitionPopup, bridgeCountOccupants } from "../js/sim/demolitionParts.js";
import { clearLandArea, paintClearLand } from "../js/sim/construction.js";
import { releaseUndoReservations } from "../js/sim/undoArming.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/**
 * Empty grids and a city with one building record of the given type on a 2x2 square at (40, 40).
 * @param {number} type BuildingType of the record
 * @returns {{grids: Object, state: Object}} the grids and the state
 */
function cityWithBuilding(type) {
  const cells = MAP_SIDE * MAP_SIDE;
  const grids = {
    terrain: new Uint32Array(cells), images: new Uint32Array(cells), buildingIds: new Uint16Array(cells),
    footprints: new Uint8Array(cells), edges: new Uint8Array(cells), walkerIds: new Uint16Array(cells),
    tileDirection: new Uint8Array(cells), random: new Uint8Array(cells),
  };
  const buildings = Array.from({ length: 8 }, (_, id) => ({ id, state: BuildingState.Unused }));
  buildings[1] = { id: 1, state: BuildingState.InUse, buildingType: type, x: 40, y: 40, size: 2 };
  for (const [x, y] of [[40, 40], [41, 40], [40, 41], [41, 41]]) {
    grids.buildingIds[gridIndex(x, y)] = 1;
    grids.terrain[gridIndex(x, y)] = 8;
  }
  const state = { grids, buildings, city: { treasury: 1000 }, gridStart: 0, mapOrigin: 0, walkers: [] };
  return { grids, state };
}

test("an obelisk asks the monument question and is demolished only on yes", () => {
  const { grids, state } = cityWithBuilding(BuildingType.SmallObelisk);
  assert.equal(demolitionQuestion(grids, state, 39, 39, 42, 42), DemolitionPopup.monument);
  // The preview marks a monument without its question; the demolition releases the mark first.
  assert.equal(paintClearLand(grids, state, { x: 39, y: 39 }, { x: 42, y: 42 }), 1);
  assert.equal(state.buildings[1].state, BuildingState.DeletedByPlayer);
  clearLandArea(grids, state, 39, 39, 42, 42, { charge: false, answers: { sensitive: -1 } });
  assert.equal(state.buildings[1].state, BuildingState.InUse);
  clearLandArea(grids, state, 39, 39, 42, 42, { charge: false, answers: { sensitive: 1 } });
  assert.equal(state.buildings[1].state, BuildingState.DeletedByPlayer);
  assert.equal(state.city.treasury, 1000);
});

test("a fort asks the fort question and a bridge with a walker on it stays", () => {
  const { grids, state } = cityWithBuilding(BuildingType.Fort);
  assert.equal(demolitionQuestion(grids, state, 40, 40, 40, 40), DemolitionPopup.fort);
  for (const x of [60, 61, 62]) {
    grids.terrain[gridIndex(x, 50)] = 4 | 64;
    grids.tileDirection[gridIndex(x, 50)] = 1;
  }
  assert.equal(demolitionQuestion(grids, state, 60, 50, 60, 50), DemolitionPopup.bridge);
  grids.walkerIds[gridIndex(62, 50)] = 3;
  assert.equal(bridgeCountOccupants(grids, gridIndex(61, 50)), 1);
  clearLandArea(grids, state, 61, 50, 61, 50, { charge: false, answers: { line: 1 } });
  assert.equal(grids.tileDirection[gridIndex(60, 50)], 1);
  grids.walkerIds[gridIndex(62, 50)] = 0;
  clearLandArea(grids, state, 61, 50, 61, 50, { charge: false, answers: { line: 1 } });
  for (const x of [60, 61, 62]) {
    assert.equal(grids.tileDirection[gridIndex(x, 50)], 0);
    assert.equal(grids.terrain[gridIndex(x, 50)] & 64, 0);
  }
});

test("the preview of a pyramid counts and marks its entry tile, and the release puts both back in use", () => {
  const { grids, state } = cityWithBuilding(BuildingType.Pyramid);
  Object.assign(state, { pyramidStyle: 4, mapWidth: 180, mapHeight: 180 });
  const root = 60 * MAP_SIDE + 60;
  Object.assign(state.buildings[1], { subtype: 0, pyramidSizeVariant: 0, gridOffset: root });
  state.buildings[2] = { id: 2, state: BuildingState.InUse, buildingType: BuildingType.PyramidEntryTile };
  grids.buildingIds[root + 1368] = 2;
  assert.equal(paintClearLand(grids, state, { x: 40, y: 40 }, { x: 41, y: 41 }), 2);
  assert.deepEqual([1, 2].map((id) => state.buildings[id].state), [BuildingState.DeletedByPlayer, BuildingState.DeletedByPlayer]);
  releaseUndoReservations(state);
  assert.deepEqual([1, 2].map((id) => state.buildings[id].state), [BuildingState.InUse, BuildingState.InUse]);
});
