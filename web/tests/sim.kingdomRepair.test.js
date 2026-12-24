// Tests for the kingdom route repair (js/sim/kingdomAccess.js clearFirstBlocker, repairKingdomRoute) and the position
// finder tile of js/sim/buildingAccess.js.
import { test } from "node:test";
import assert from "node:assert/strict";
import { clearFirstBlocker, removeHighestBuilding } from "../js/sim/kingdomAccess.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { positionFinderTile } from "../js/sim/buildingAccess.js";
import { TERRAIN_ROAD } from "../js/sim/roadNetworks.js";
import { DRAW_TILE_FLAG, TERRAIN_KEPT_ON_CLEAR } from "../js/sim/construction.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const TERRAIN_GARDEN = 32;

/**
 * Grids with a road from (5, 5) to (7, 5), a garden tile at (8, 5) and a road from (9, 5) on.
 * @returns {{terrain: Uint32Array, edges: Uint8Array, footprints: Uint8Array}} grids
 */
function gardenGrids() {
  const size = MAP_SIDE * MAP_SIDE;
  const terrain = new Uint32Array(size);
  for (let x = 5; x <= 7; x += 1) terrain[gridIndex(x, 5)] = TERRAIN_ROAD;
  terrain[gridIndex(8, 5)] = TERRAIN_GARDEN | 1;
  for (let x = 9; x <= 10; x += 1) terrain[gridIndex(x, 5)] = TERRAIN_ROAD;
  return { terrain, edges: new Uint8Array(size), footprints: new Uint8Array(size).fill(255) };
}

test("the first garden tile cutting the route from the entry is cleared, keeping only the on-clear terrain", () => {
  const grids = gardenGrids();
  assert.equal(clearFirstBlocker(grids, gridIndex(5, 5)), true);
  const cleared = gardenGrids().terrain[gridIndex(8, 5)] & TERRAIN_KEPT_ON_CLEAR;
  assert.equal(grids.terrain[gridIndex(8, 5)], cleared >>> 0);
  assert.equal((grids.edges[gridIndex(8, 5)] & DRAW_TILE_FLAG) !== 0, true);
  assert.equal(grids.footprints[gridIndex(8, 5)], 240);
});

test("a source with no repairable neighbour clears nothing", () => {
  const grids = gardenGrids();
  assert.equal(clearFirstBlocker(grids, gridIndex(100, 100)), false);
  assert.equal(grids.edges[gridIndex(8, 5)], 0);
});

test("a position finder tile is origin plus row times the map side plus column", () => {
  assert.equal(positionFinderTile(3, 10, 2), 3 + 2 * MAP_SIDE + 10);
});

test("the last resort of the repair takes the newest building up to the highest building id", () => {
  const size = MAP_SIDE * MAP_SIDE;
  const record = (id, serialNumber) => ({
    id, serialNumber, state: BuildingState.InUse, buildingType: BuildingType.Firehouse, size: 1, prevPartBuildingId: 0, nextPartBuildingId: 0, x: id * 10, y: 5, gridOffset: gridIndex(id * 10, 5),
  });
  const buildings = [{ state: BuildingState.Unused }, record(1, 3), record(2, 9), record(3, 12)];
  const grids = {
    terrain: new Uint32Array(size), buildingIds: new Uint16Array(size), edges: new Uint8Array(size), footprints: new Uint8Array(size),
    images: new Uint32Array(size), random: new Uint8Array(size),
  };
  removeHighestBuilding({ buildings, grids, highestBuildingId: 2, city: {}, walkers: [], mapWidth: MAP_SIDE, mapHeight: MAP_SIDE });
  assert.deepEqual(buildings.map((b) => b.state === BuildingState.Rubble), [false, false, true, false]);
});
