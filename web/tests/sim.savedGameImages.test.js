// Tests for the building images of a map load (js/sim/savedGameImages.js), translated from ConstructionLoad.c.
import { test } from "node:test";
import assert from "node:assert/strict";
import { rebuildMapImages, finishLoadedImages, ruinImage } from "../js/sim/savedGameImages.js";
import { refreshRotatedBuildingImages } from "../js/sim/rotatedBuildings.js";
import { buildCitizenRouting } from "../js/sim/routingGrids.js";
import { loadedBayImage } from "../js/sim/storage.js";
import { placeFarmGround } from "../js/sim/farmOperations.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Context whose native group g starts at runtime image (g - 1) * 100. */
const context = {
  imageTags: Array.from({ length: 900 }, (_, index) => ({ library: "lib", imageIndex: index * 100 })),
  runtimeImages: [{ name: "lib", first: 0, count: 90000, last: 89999, skip: 0 }],
};
const base = (group) => (group - 1) * 100;

test("a ruin takes the picture of a small house or one of four by its tile", () => {
  assert.equal(ruinImage(context, { houseSize: 1, subtype: 1 }, 3), base(532));
  assert.equal(ruinImage(context, { houseSize: 1, subtype: 2 }, 6), base(533) + 18);
  assert.equal(ruinImage(context, { houseSize: 0, subtype: 0 }, 1), base(533) + 9);
});

test("a bay keeps the pile of its resource even when it is empty", () => {
  assert.equal(loadedBayImage(context, { subtype: 0, storedAmount: 0 }), base(352));
  assert.equal(loadedBayImage(context, { subtype: 1, storedAmount: 0 }), base(353));
  assert.equal(loadedBayImage(context, { subtype: 3, storedAmount: 400 }), base(353) + 8 + 3);
  assert.equal(loadedBayImage(context, { subtype: 32, storedAmount: 200 }), base(714) + 4 + 1);
});

test("a cattle ranch places its square and a load publishes yards, forts and obelisks", () => {
  const cells = 228 * 228;
  const grids = {
    terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), footprints: new Uint8Array(cells), images: new Uint32Array(cells),
    edges: new Uint8Array(cells), random: new Uint8Array(cells), canalWater: new Uint8Array(cells), meadow: new Uint8Array(cells), elevation: new Uint8Array(cells), orientation: 0,
  };
  const record = (id, buildingType, x, y, size, more = {}) => ({ id, state: 1, buildingType, x, y, size, gridOffset: y * 228 + x, nextPartBuildingId: 0, prevPartBuildingId: 0, ...more });
  const buildings = [null, record(1, BuildingType.CattleRanch, 20, 20, 3), record(2, BuildingType.StorageYard, 30, 30, 1, { nextPartBuildingId: 3 }),
    record(3, BuildingType.StorageRoom, 31, 30, 1, { prevPartBuildingId: 2, subtype: 1, storedAmount: 300 }),
    record(4, BuildingType.FortArchers, 40, 40, 3, { nextPartBuildingId: 5 }), record(5, BuildingType.FortGround, 43, 39, 4, { prevPartBuildingId: 4 }),
    record(6, BuildingType.SmallObelisk, 50, 50, 3, { subtype: 1, pyramidWorkPhase: 66 })];
  for (const building of buildings.slice(1)) {
    for (let row = 0; row < building.size; row += 1) for (let column = 0; column < building.size; column += 1) {
      grids.buildingIds[(building.y + row) * 228 + building.x + column] = building.id;
      grids.terrain[(building.y + row) * 228 + building.x + column] = 8;
    }
  }
  const state = { buildings, grids, gridStart: 0, mapOrigin: 0, mapWidth: 100, mapHeight: 100, evolveContext: { imageContext: context }, city: {}, walkers: [] };
  placeFarmGround(state, 1);
  assert.equal(grids.images[22 * 228 + 22], base(374));
  rebuildMapImages(context, state, grids, 0);
  assert.equal(grids.images[21 * 228 + 21], base(374));
  assert.equal(grids.images[30 * 228 + 30], base(351));
  assert.equal(grids.images[30 * 228 + 31], base(353) + 2);
  assert.equal(grids.images[42 * 228 + 42], base(335));
  assert.equal(grids.images[39 * 228 + 46], base(335) + 1);
  assert.equal(grids.images[52 * 228 + 52], base(565));
});

test("the booth of a pavilion takes its tile back from the plaza that the first part laid over it", () => {
  const cells = 228 * 228;
  const grids = {
    terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), footprints: new Uint8Array(cells), images: new Uint32Array(cells),
    edges: new Uint8Array(cells), random: new Uint8Array(cells), canalWater: new Uint8Array(cells), meadow: new Uint8Array(cells), elevation: new Uint8Array(cells), orientation: 0,
  };
  const at = (x, y) => y * 228 + x;
  const record = (id, buildingType, x, y, size, more) => ({ id, state: 1, buildingType, x, y, size, gridOffset: at(x, y), nextPartBuildingId: 0, prevPartBuildingId: 0, ...more });
  const buildings = [null,
    record(1, BuildingType.Pavilion, 20, 20, 2, { nextPartBuildingId: 2, venueHasPlaza: 1, venueGridOffset: at(20, 20) }),
    record(2, BuildingType.Booth, 23, 23, 1, { prevPartBuildingId: 1 })];
  for (let y = 20; y < 24; y += 1) for (let x = 20; x < 24; x += 1) grids.buildingIds[at(x, y)] = 1;
  grids.buildingIds[at(23, 23)] = 2;
  const state = { buildings, grids, gridStart: 0, mapOrigin: 0, mapWidth: 100, mapHeight: 100, evolveContext: { imageContext: context }, city: {}, walkers: [] };
  rebuildMapImages(context, state, grids, 0);
  assert.equal(grids.images[at(23, 23)], base(383));
  assert.equal(grids.buildingIds[at(23, 23)], 2);
  assert.equal(grids.images[at(21, 21)], base(317));
  assert.equal(grids.images[at(22, 23)], base(328), "a plaza tile beside the road is garden");
});

/** A city with one festival square: a cross of road tiles through its five by five tiles. @returns {Object} state and helpers */
function festivalCity(venueHasPlaza) {
  const cells = 228 * 228;
  const ROAD = 64;
  const BUILDING = 8;
  const SQUARE = 5;
  const grids = {
    terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), footprints: new Uint8Array(cells), images: new Uint32Array(cells),
    edges: new Uint8Array(cells), random: new Uint8Array(cells), canalWater: new Uint8Array(cells), meadow: new Uint8Array(cells), elevation: new Uint8Array(cells), orientation: 0,
  };
  const at = (x, y) => y * 228 + x;
  const square = { id: 1, state: 1, buildingType: BuildingType.FestivalSquare, x: 20, y: 20, size: SQUARE, gridOffset: at(20, 20),
    nextPartBuildingId: 0, prevPartBuildingId: 0, venueHasPlaza, venueGridOffset: at(20, 20) };
  const tiles = [];
  for (let row = 0; row < SQUARE; row += 1) for (let column = 0; column < SQUARE; column += 1) {
    const index = at(20 + column, 20 + row);
    grids.buildingIds[index] = 1;
    grids.terrain[index] = BUILDING | (row === 2 || column === 2 ? ROAD : 0);
    tiles.push(index);
  }
  const state = { buildings: [null, square], grids, gridStart: 0, mapOrigin: 0, mapWidth: 100, mapHeight: 100, evolveContext: { imageContext: context }, city: {}, walkers: [] };
  return { state, grids, tiles, at };
}

test("a load opens the whole festival square to the citizens: the rotated buildings follow the routing grids", () => {
  const OPEN = 0;
  const SQUARE_COST = 4;
  const { state, grids, tiles, at } = festivalCity(1);
  rebuildMapImages(context, state, grids, 0);
  buildCitizenRouting(state);
  assert.equal(grids.citizenRouting[at(20, 20)], SQUARE_COST, "the routing pass alone gives a square tile off the road its own cost");
  assert.equal(grids.citizenRouting[at(22, 20)], OPEN);
  finishLoadedImages(context, state, grids, 0);
  for (const index of tiles) assert.equal(grids.citizenRouting[index], OPEN);
  buildCitizenRouting(state);
  assert.equal(grids.citizenRouting[at(20, 20)], SQUARE_COST, "a whole rebuild of the grid closes the tiles off the road again");
});

test("the rotated pass leaves a festival square without the plaza flag alone, while the load lays it", () => {
  const SQUARE_COST = 4;
  const { state, grids, at } = festivalCity(0);
  rebuildMapImages(context, state, grids, 0);
  assert.notEqual(grids.images[at(20, 20)], 0, "the load publishes the square whatever its plaza flag");
  buildCitizenRouting(state);
  grids.images[at(20, 20)] = 0;
  refreshRotatedBuildingImages(context, state, grids, 0);
  assert.equal(grids.images[at(20, 20)], 0);
  assert.equal(grids.citizenRouting[at(20, 20)], SQUARE_COST);
});

test("a file of an older version gets its deep water computed again before the surface is drawn", () => {
  const WATER = 4;
  const DEEP_WATER = 2 ** 26;
  for (const revalidateWater of [false, true]) {
    const { state, grids, at } = festivalCity(0);
    grids.terrain[at(60, 60)] = WATER | DEEP_WATER;
    rebuildMapImages(context, state, grids, 0, { revalidateWater });
    assert.equal((grids.terrain[at(60, 60)] & DEEP_WATER) !== 0, !revalidateWater, "a lone water tile is not deep");
    assert.ok(state.floodLists, "the flood lists are built after it");
  }
});
