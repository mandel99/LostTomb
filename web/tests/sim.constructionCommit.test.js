// Tests for the commit cases of js/sim/construction.js: the storage yard bays, the roadblock, the turned footprint, the
// legion limit of the forts, the gold mine warning and the tile metadata of a placed square.
import { test } from "node:test";
import assert from "node:assert/strict";
import { canPlace, footprintCornerOf, placeBuilding } from "../js/sim/construction.js";
import { cityHasTreasury } from "../js/sim/cellHeat.js";
import { buildingTilesTopLeft } from "../js/sim/buildingTiles.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const ROAD = 64;

/**
 * Builds an empty city with its grids.
 * @returns {{grids: Object, state: Object}} the grids and the state that holds them
 */
function makeCity() {
  const grids = {
    images: new Uint32Array(CELLS), buildingIds: new Uint16Array(CELLS), footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS), terrain: new Uint32Array(CELLS), tileDirection: new Uint8Array(CELLS),
  };
  const state = {
    grids, gridStart: 0, currentCity: 0, highestBuildingId: 0, city: { treasury: 5000 }, walkers: [],
    buildings: Array.from({ length: 40 }, (_, id) => ({ id, state: BuildingState.Unused })),
  };
  return { grids, state };
}

test("a storage yard takes nine linked records on three by three tiles", () => {
  const { grids, state } = makeCity();
  const placed = placeBuilding(grids, state, BuildingType.StorageYard, 50, 60, { [BuildingType.StorageYard]: { cost: 0 } });
  assert.equal(placed.ok, true);
  const chain = [];
  for (let id = placed.id; id > 0 && chain.length < 12; id = state.buildings[id].nextPartBuildingId ?? 0) chain.push(id);
  assert.equal(chain.length, 9);
  chain.forEach((id, index) => {
    const b = state.buildings[id];
    assert.equal(b.buildingType, index === 0 ? BuildingType.StorageYard : BuildingType.StorageRoom);
    assert.deepEqual([b.x, b.y], [50 + (index % 3), 60 + Math.trunc(index / 3)]);
    assert.equal(grids.buildingIds[gridIndex(b.x, b.y)], id);
    assert.equal(b.prevPartBuildingId ?? 0, index === 0 ? 0 : chain[index - 1]);
  });
});

test("a storage yard needs all nine tiles free", () => {
  const { grids, state } = makeCity();
  grids.terrain[gridIndex(52, 62)] = 2;
  assert.equal(canPlace(grids, BuildingType.StorageYard, 50, 60, state).ok, false);
});

test("a roadblock stands on a road, keeps the road and refuses a bridge piece", () => {
  const { grids, state } = makeCity();
  const cell = gridIndex(50, 60);
  assert.equal(canPlace(grids, BuildingType.Roadblock, 50, 60, state).ok, false);
  grids.terrain[cell] = ROAD;
  grids.tileDirection[cell] = 1;
  assert.equal(canPlace(grids, BuildingType.Roadblock, 50, 60, state).ok, false);
  grids.tileDirection[cell] = 0;
  assert.equal(placeBuilding(grids, state, BuildingType.Roadblock, 50, 60, {}).ok, true);
  assert.equal(grids.terrain[cell], ROAD + 8);
});

test("the pointer holds the corner of the footprint that faces the view", () => {
  const tile = { x: 50, y: 60 };
  const corners = [0, 1, 2, 3].map((turn) => footprintCornerOf(BuildingType.StorageYard, tile, turn));
  assert.deepEqual(corners, [{ x: 50, y: 60 }, { x: 48, y: 60 }, { x: 48, y: 58 }, { x: 50, y: 58 }]);
  assert.deepEqual(footprintCornerOf(BuildingType.Gatehouse, tile, 2), tile);
  assert.deepEqual(footprintCornerOf(BuildingType.GatehouseUp, tile, 2), tile);
  assert.deepEqual(footprintCornerOf(BuildingType.BrickGatehouse, tile, 2), { x: 49, y: 59 });
});

test("the turn shifts by one minus the table size: a pyramid moves back, a tool of size 0 moves on", () => {
  const tile = { x: 50, y: 60 };
  assert.deepEqual([0, 1, 2, 3].map((turn) => footprintCornerOf(BuildingType.Pyramid, tile, turn)),
    [{ x: 50, y: 60 }, { x: 49, y: 60 }, { x: 49, y: 59 }, { x: 50, y: 59 }]);
  for (const type of [BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb, BuildingType.TempleComplexAltar]) {
    assert.deepEqual(footprintCornerOf(type, tile, 2), { x: 51, y: 61 });
  }
  assert.deepEqual(footprintCornerOf(BuildingType.SmallRoyalTomb, tile, 2), tile);
  assert.deepEqual(footprintCornerOf(BuildingType.ClearLand, tile, 2), tile);
});

test("monuments test the selected tile and the mausoleum the pressed one", () => {
  const { grids, state } = makeCity();
  const at = { x: 60, y: 60 };
  const blocked = { x: 120, y: 120 };
  grids.terrain[gridIndex(blocked.x, blocked.y)] = 2;
  assert.equal(placeBuilding(grids, state, BuildingType.SunTemple, at.x, at.y, null, at, blocked).reason, "terrain");
  assert.equal(placeBuilding(grids, state, BuildingType.Mausoleum, at.x, at.y, null, blocked, at).reason, "terrain");
  assert.equal(placeBuilding(grids, state, BuildingType.Mausoleum, blocked.x, blocked.y, null, at, blocked).reason, "terrain");
});

test("a fort needs its parade ground and stops at six legions", () => {
  const { grids, state } = makeCity();
  assert.equal(canPlace(grids, BuildingType.FortInfantry, 50, 60, state).ok, true);
  state.formations = Array.from({ length: 50 }, (_, id) => ({ state: id > 0 && id < 7 ? 1 : 0, isLegion: 1 }));
  assert.equal(canPlace(grids, BuildingType.FortInfantry, 50, 60, state).ok, false);
  state.formations[1].state = 0;
  assert.equal(canPlace(grids, BuildingType.FortInfantry, 50, 60, state).ok, true);
  grids.terrain[gridIndex(56, 59)] = 2;
  assert.equal(canPlace(grids, BuildingType.FortInfantry, 50, 60, state).ok, false);
});

test("every tile of a placed square leads back to its top-left tile", () => {
  const { grids, state } = makeCity();
  placeBuilding(grids, state, BuildingType.Granary, 50, 60, {});
  const side = state.buildings[1].size;
  assert.equal(buildingTilesTopLeft(grids, gridIndex(50 + side - 1, 60 + side - 1)).origin, gridIndex(50, 60));
});

test("a tax collector or palace in use stores the treasury funds", () => {
  const { state } = makeCity();
  assert.equal(cityHasTreasury(state), false);
  Object.assign(state.buildings[3], { state: BuildingState.InUse, buildingType: BuildingType.VillagePalaceUp });
  assert.equal(cityHasTreasury(state), true);
});
