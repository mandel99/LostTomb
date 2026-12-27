// A collapsed building must not come back on the map, neither with a load nor with a turn of the view.
import test from "node:test";
import assert from "node:assert/strict";
import { rebuildMapImages } from "../js/sim/savedGameImages.js";
import { refreshRotatedBuildingImages } from "../js/sim/rotatedBuildings.js";
import { clearGhostTiles } from "../js/sim/loadRepairs.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

const ROW = 228;
const RUBBLE = 4096;
const BUILDING = 8;
const FLOODPLAIN = 65536;
const context = {
  imageTags: Array.from({ length: 900 }, (_, index) => ({ library: "lib", imageIndex: index * 100 })),
  runtimeImages: [{ name: "lib", first: 0, count: 90000, last: 89999, skip: 0 }],
};
const at = (x, y) => y * ROW + x;

/** City with a small statue, a wheat farm and a house whose tiles name them; the state of the first two is given. */
function cityOf(buildingState) {
  const cells = ROW * ROW;
  const bytes = () => new Uint8Array(cells);
  const grids = { terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), images: new Uint32Array(cells), footprints: bytes(), edges: bytes(), random: bytes(), canalWater: bytes(), meadow: bytes(), elevation: bytes(), orientation: 0 };
  const record = (id, buildingType, x, y, size, state) => ({ id, state, buildingType, x, y, size, gridOffset: at(x, y), nextPartBuildingId: 0, prevPartBuildingId: 0 });
  const buildings = [null, record(1, BuildingType.SmallStatue, 20, 20, 1, buildingState), record(2, BuildingType.WheatFarm, 30, 30, 3, buildingState), record(3, BuildingType.Firehouse, 40, 40, 1, BuildingState.InUse)];
  return { buildings, grids, gridStart: 0, mapOrigin: 0, mapWidth: 100, mapHeight: 100, evolveContext: { imageContext: context }, city: {}, walkers: [] };
}

/** Gives the tiles of a record to it, as a building or its ghost holds them. */
function own(state, id, terrain = BUILDING) {
  const { x, y, size } = state.buildings[id];
  for (let row = 0; row < size; row += 1) for (let column = 0; column < size; column += 1) {
    state.grids.buildingIds[at(x + column, y + row)] = id;
    state.grids.terrain[at(x + column, y + row)] = terrain;
  }
}

test("a load and a turn of the view leave the tiles of a collapsed building alone", () => {
  for (const [buildingState, statue, booth] of [[BuildingState.Rubble, 0, 0], [BuildingState.InUse, 1, 4]]) {
    const state = cityOf(buildingState);
    state.buildings.push({ ...state.buildings[1], id: 4, buildingType: BuildingType.Booth, x: 50, y: 50, gridOffset: at(50, 50) });
    rebuildMapImages(context, state, state.grids, 0);
    assert.equal(state.grids.buildingIds[at(50, 50)], booth);
    refreshRotatedBuildingImages(context, state, state.grids, 2);
    assert.equal(state.grids.buildingIds[at(20, 20)], statue);
  }
});

test("leftover tiles of a lost building become rubble and keep the floodplain, a living building stays", () => {
  for (const buildingState of [BuildingState.Unused, BuildingState.Rubble]) {
    const state = cityOf(buildingState);
    own(state, 1);
    own(state, 2, BUILDING | FLOODPLAIN);
    own(state, 3);
    assert.equal(clearGhostTiles(state), 10);
    assert.equal(state.grids.buildingIds[at(20, 20)], 0);
    assert.equal(state.grids.terrain[at(20, 20)], RUBBLE);
    assert.equal(state.grids.terrain[at(32, 32)], RUBBLE | FLOODPLAIN);
    assert.equal(state.grids.buildingIds[at(40, 40)], 3);
    assert.equal(clearGhostTiles(state), 0);
  }
});
