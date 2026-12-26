// Tests for the removal of a venue (undoVenueRemove of js/sim/venues.js, the native CityUndoVenueRemove) and for the two
// surface helpers it uses: the rubble tile writer and the plaza pass over a rectangle (js/sim/surfaceLoadPasses.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { attachSurfaceBounds, inSurfaceDiamond } from "../js/sim/surfaceBounds.js";
import { MAP_RUBBLE_GROUP, PLAZA_TILES_GROUP, refreshPavedImages, setRubbleImage } from "../js/sim/surfaceLoadPasses.js";
import { buildVenue, removeVenueOfPart, undoVenueRemove, venueSiteValid, VenueKind } from "../js/sim/venues.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TERRAIN_BUILDING = 8;
const TERRAIN_ROAD = 64;
const TERRAIN_RUBBLE = 4096;
const FOOTPRINT_PLAZA = 128;
const LIBRARY_FIRST = 5000;
const LIBRARY_COUNT = 1000;
/** Images of the rubble group a tile picks from by its random byte. */
const RUBBLE_VARIANTS = 8;
/** Side of a booth, the smallest venue. */
const BOOTH_SIDE = 2;
/** A picture no pass of these tests writes, to tell a tile that was drawn again from one that was left. */
const STALE_IMAGE = 4242;

/** @returns {object} a synthetic context whose group g is runtime id LIBRARY_FIRST + g - 1 */
function syntheticContext() {
  const imageTags = Array.from({ length: LIBRARY_COUNT }, (_, index) => ({ library: "lib", imageIndex: index }));
  const runtimeImages = [{ name: "lib", first: LIBRARY_FIRST, count: LIBRARY_COUNT, last: LIBRARY_FIRST + LIBRARY_COUNT - 1, skip: 0 }];
  return { imageTags, runtimeImages };
}

/**
 * Runtime id of the first image of a group in the synthetic context.
 * @param {number} group native sprite group number
 * @returns {number} runtime image id
 */
function groupFirst(group) {
  return LIBRARY_FIRST + group - 1;
}

/**
 * Builds a city whose roads form a plus at map tile (20, 20), with a booth on the crossing.
 * @returns {{state: Object, id: number, cells: number[]}} the city, the id of the booth and the grid cells of its square
 */
function cityWithBooth() {
  const terrain = new Uint32Array(CELLS);
  for (let i = 5; i < 40; i += 1) {
    terrain[gridIndex(i, 20)] = TERRAIN_ROAD;
    terrain[gridIndex(20, i)] = TERRAIN_ROAD;
  }
  const grids = {
    terrain, images: new Uint32Array(CELLS), buildingIds: new Uint16Array(CELLS), footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS), random: new Uint8Array(CELLS).fill(3), canalWater: new Uint8Array(CELLS),
    heat: new Int16Array(CELLS), tileDirection: new Uint8Array(CELLS), orientation: 0,
  };
  const context = syntheticContext();
  const state = {
    grids, buildings: [{ state: 0 }], mapOrigin: 0, gridStart: 0, mapWidth: 160, mapHeight: 160,
    city: { festivalSquareX: -1, festivalSquareY: -1 }, currentCity: 0, walkers: [null], evolveContext: { imageContext: context },
  };
  let site = null;
  for (let y = 19; y <= 20 && !site; y += 1) {
    for (let x = 19; x <= 20; x += 1) if (venueSiteValid(grids, state, VenueKind.booth, x, y)) { site = { x, y }; break; }
  }
  assert.ok(site, "the crossing takes a booth");
  const id = buildVenue(state, context, VenueKind.booth, site.x, site.y);
  assert.ok(id > 0);
  // The records of this bare state hold no part links; a booth is the first part of its chain.
  for (const record of state.buildings) record.prevPartBuildingId ??= 0;
  const first = state.buildings[id].venueGridOffset;
  const cells = [];
  for (let row = 0; row < BOOTH_SIDE; row += 1) for (let column = 0; column < BOOTH_SIDE; column += 1) cells.push(first + row * MAP_SIDE + column);
  return { state, id, cells };
}

test("a venue a collapse removes leaves rubble on its tiles without a road", () => {
  const { state, id, cells } = cityWithBooth();
  const grids = state.grids;
  for (const cell of cells) {
    grids.heat[cell] = 9;
    grids.tileDirection[cell] = 1;
  }
  assert.equal(removeVenueOfPart(state, id), true);
  const bare = cells.filter((cell) => (grids.terrain[cell] & TERRAIN_ROAD) === 0);
  assert.ok(bare.length > 0, "the square holds a tile without a road");
  for (const cell of bare) {
    assert.equal(grids.terrain[cell] & TERRAIN_RUBBLE, TERRAIN_RUBBLE);
    assert.equal(grids.images[cell], groupFirst(MAP_RUBBLE_GROUP) + (grids.random[cell] & (RUBBLE_VARIANTS - 1)));
  }
  for (const cell of cells) {
    assert.equal(grids.buildingIds[cell], 0);
    assert.equal(grids.terrain[cell] & TERRAIN_BUILDING, 0);
    assert.equal(grids.heat[cell], 0, "the heat of the tile is cleared");
    assert.equal(grids.tileDirection[cell], 0, "the direction of the tile is cleared");
    if ((grids.terrain[cell] & TERRAIN_ROAD) !== 0) assert.equal(grids.terrain[cell] & TERRAIN_RUBBLE, 0);
  }
});

test("a venue removed without a collapse leaves empty ground, not rubble", () => {
  const { state, id, cells } = cityWithBooth();
  const grids = state.grids;
  undoVenueRemove(state, id, VenueKind.booth);
  const rubbleFirst = groupFirst(MAP_RUBBLE_GROUP);
  const bare = cells.filter((cell) => (grids.terrain[cell] & TERRAIN_ROAD) === 0);
  assert.ok(bare.length > 0);
  for (const cell of bare) {
    assert.equal(grids.terrain[cell] & TERRAIN_RUBBLE, 0);
    assert.notEqual(grids.images[cell], 0, "the empty-ground pass gives the tile a picture");
    assert.ok(grids.images[cell] < rubbleFirst || grids.images[cell] >= rubbleFirst + RUBBLE_VARIANTS);
  }
});

test("the roads beside a removed venue are drawn again", () => {
  const { state, id, cells } = cityWithBooth();
  const grids = state.grids;
  const square = new Set(cells);
  const roadCell = cells.find((cell) => (grids.terrain[cell] & TERRAIN_ROAD) !== 0);
  const beside = [roadCell - 1, roadCell + 1, roadCell - MAP_SIDE, roadCell + MAP_SIDE]
    .filter((cell) => !square.has(cell) && (grids.terrain[cell] & TERRAIN_ROAD) !== 0);
  assert.ok(beside.length > 0, "a road leaves the square");
  for (const cell of beside) grids.images[cell] = STALE_IMAGE;
  undoVenueRemove(state, id, VenueKind.booth);
  for (const cell of beside) assert.notEqual(grids.images[cell], STALE_IMAGE);
});

test("the plaza pass over a rectangle leaves the plazas outside it", () => {
  const grids = {
    terrain: new Uint32Array(CELLS), images: new Uint32Array(CELLS), buildingIds: new Uint16Array(CELLS),
    footprints: new Uint8Array(CELLS), edges: new Uint8Array(CELLS), random: new Uint8Array(CELLS), orientation: 0,
  };
  const inside = gridIndex(30, 30);
  const outside = gridIndex(60, 60);
  for (const cell of [inside, outside]) {
    grids.terrain[cell] = TERRAIN_ROAD;
    grids.footprints[cell] = FOOTPRINT_PLAZA;
    grids.images[cell] = STALE_IMAGE;
  }
  refreshPavedImages(grids, syntheticContext(), 0, null, -1, null, { left: 28, top: 28, right: 32, bottom: 32 });
  assert.equal(grids.images[inside], groupFirst(PLAZA_TILES_GROUP), "an even column and row take the first plaza tile");
  assert.equal(grids.images[outside], STALE_IMAGE);
  refreshPavedImages(grids, syntheticContext(), 0);
  assert.equal(grids.images[outside], groupFirst(PLAZA_TILES_GROUP), "the pass over the whole map reaches it");
});

test("the rubble tile writer leaves a tile outside the map diamond alone", () => {
  const side = 40;
  const border = (MAP_SIDE - side) / 2;
  const grids = {
    terrain: new Uint32Array(CELLS), images: new Uint32Array(CELLS), buildingIds: new Uint16Array(CELLS),
    footprints: new Uint8Array(CELLS).fill(255), edges: new Uint8Array(CELLS), random: new Uint8Array(CELLS).fill(13),
    canalWater: new Uint8Array(CELLS).fill(1), orientation: 0,
  };
  attachSurfaceBounds(grids, { mapWidth: side, mapHeight: side, gridStart: border * MAP_SIDE + border });
  const corner = { x: border, y: border };
  const centre = { x: border + side / 2, y: border + side / 2 };
  assert.equal(inSurfaceDiamond(grids, corner.x, corner.y), false);
  assert.equal(inSurfaceDiamond(grids, centre.x, centre.y), true);
  const context = syntheticContext();
  setRubbleImage(grids, context, corner.x, corner.y);
  assert.equal(grids.terrain[gridIndex(corner.x, corner.y)], 0);
  assert.equal(grids.images[gridIndex(corner.x, corner.y)], 0);
  setRubbleImage(grids, context, centre.x, centre.y);
  const cell = gridIndex(centre.x, centre.y);
  assert.equal(grids.terrain[cell], TERRAIN_RUBBLE);
  assert.equal(grids.images[cell], groupFirst(MAP_RUBBLE_GROUP) + (13 & (RUBBLE_VARIANTS - 1)));
  assert.equal(grids.footprints[cell], 240, "the high half of the footprint byte stays");
  assert.equal(grids.canalWater[cell], 0);
  assert.equal(grids.edges[cell] & 64, 64);
});
