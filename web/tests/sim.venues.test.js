/** Tests of the venues (sim/venues.js), the wall and channel region refresh (sim/imageRefresh.js) and the sentry repair. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  buildVenue, venueSiteValid, selectSlot, freeSpots, fillRoadGrid, isCrossing, venueOrientationImages, undoVenueRemove,
  VenueKind, venueExtent,
} from "../js/sim/venues.js";
import { refreshWallRegion } from "../js/sim/imageRefresh.js";
import { repairSentries, SentryAction } from "../js/sim/military/towerSentry.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { TERRAIN_WALL } from "../js/sim/constructionRequirements.js";

const CELLS = 228 * 228;
const ROAD = 64;

/**
 * Builds a city whose roads form a plus at map tile (20, 20).
 * @returns {Object} city state with grids
 */
function makeCity() {
  const terrain = new Uint32Array(CELLS);
  for (let i = 5; i < 40; i += 1) {
    terrain[20 * 228 + i] = ROAD;
    terrain[i * 228 + 20] = ROAD;
  }
  const grids = {
    terrain, images: new Uint32Array(CELLS).fill(5), buildingIds: new Uint16Array(CELLS), footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS), random: new Uint8Array(CELLS), orientation: 0,
  };
  return { grids, buildings: [{ state: 0 }], mapOrigin: 0, gridStart: 0, mapWidth: 160, mapHeight: 160, city: { festivalSquareX: -1, festivalSquareY: -1 }, currentCity: 0, walkers: [null] };
}

test("the venue extents and the stage images follow the native tables", () => {
  assert.deepEqual([2, 3, 4, 5], [VenueKind.booth, VenueKind.bandstand, VenueKind.pavilion, VenueKind.festivalSquare].map(venueExtent));
  assert.deepEqual(venueOrientationImages(0, 100, 0), { main: 101, next: 100 });
  assert.deepEqual(venueOrientationImages(2, 100, 1), { main: 100, next: 101 });
  assert.equal(venueOrientationImages(1, 100, 0), null);
});

test("free spots and the slot choice follow the occupancy grid", () => {
  const occupancy = new Array(25).fill(0);
  assert.equal(freeSpots(occupancy, 3, 1, 1).length, 9);
  const slot = selectSlot(occupancy, 10, 10, VenueKind.bandstand, VenueKind.bandstand);
  assert.deepEqual([slot.x, slot.y, slot.rotated], [10, 10, 0]);
  assert.equal(occupancy[0], 1);
  assert.equal(occupancy[1], 1);
});

test("a road crossing of a plus accepts a booth site and the plaza tiles take the building", () => {
  const state = makeCity();
  let site = null;
  for (let y = 19; y <= 20 && !site; y += 1) {
    for (let x = 19; x <= 20; x += 1) if (venueSiteValid(state.grids, state, VenueKind.booth, x, y)) { site = { x, y }; break; }
  }
  assert.ok(site, "a booth site exists on the crossing");
  assert.ok(isCrossing(state.grids.terrain, 0, 20, 20, site.x, site.y, 2));
  const occupancy = new Array(25).fill(0);
  fillRoadGrid(occupancy, state.grids.terrain, 0, site.x, site.y, VenueKind.booth);
  assert.ok(occupancy.some((v) => v === 1));
  const id = buildVenue(state, null, VenueKind.booth, site.x, site.y);
  assert.ok(id > 0);
  const record = state.buildings[id];
  assert.equal(record.venueHasPlaza, 1);
  assert.equal(record.venueGridOffset, site.y * 228 + site.x);
  for (let row = 0; row < 2; row += 1) for (let column = 0; column < 2; column += 1) {
    const cell = (site.y + row) * 228 + site.x + column;
    if (state.grids.buildingIds[cell] === 0) continue;
    assert.equal(state.grids.edges[cell] & 64, 64);
  }
});

test("removing a venue clears its square and keeps the road", () => {
  const state = makeCity();
  const id = buildVenue(state, null, VenueKind.booth, 19, 19) || buildVenue(state, null, VenueKind.booth, 20, 20);
  assert.ok(id > 0);
  const record = state.buildings[id];
  undoVenueRemove(state, id, VenueKind.booth);
  for (let row = 0; row < 2; row += 1) for (let column = 0; column < 2; column += 1) {
    const cell = record.venueGridOffset + row * 228 + column;
    assert.equal(state.grids.buildingIds[cell], 0);
    assert.equal(state.grids.terrain[cell] & 8, 0);
  }
  assert.equal(state.rubbleTypes.get(record.venueGridOffset), VenueKind.booth);
});

test("the wall region refresh re-images the wall tiles of the region only", () => {
  const state = makeCity();
  for (let x = 30; x <= 40; x += 1) state.grids.terrain[50 * 228 + x] = TERRAIN_WALL;
  state.grids.images.fill(7);
  refreshWallRegion(state, 33, 50, 3);
  assert.equal(state.grids.edges[50 * 228 + 33] & 64, 64);
  assert.equal(state.grids.edges[50 * 228 + 39] & 64, 0);
});

test("the sentry repair puts a sentry without a free tile back on its tower", () => {
  const state = makeCity();
  state.grids.wallRouting = new Int8Array(CELLS).fill(-1);
  state.buildings[1] = { id: 1, state: BuildingState.InUse, x: 30, y: 30 };
  state.walkers[1] = { id: 1, type: 42, state: WalkerState.Alive, buildingId: 1, x: 40, y: 40, gridOffset: 40 * 228 + 40, actionState: SentryAction.walking };
  repairSentries(state);
  assert.equal(state.walkers[1].x, 30);
  assert.equal(state.walkers[1].actionState, SentryAction.patrolling);
  assert.equal(state.walkers[1].gridOffset, 30 * 228 + 30);
});

test("a tower with a sentry and workers gets a ballista that sits on the corner of the view and dies without workers", async () => {
  const { spawnTowerBallista, updateTowerBallista } = await import("../js/sim/military/towerSentry.js");
  const { createWalkerRecord } = await import("../js/sim/walkerSpawn.js");
  const state = makeCity();
  state.orientation = 2;
  state.walkers = Array.from({ length: 10 }, (_, id) => ({ id, state: WalkerState.Unused }));
  state.grids.tileChain = null;
  state.buildings[1] = { id: 1, state: BuildingState.InUse, x: 30, y: 30, numWorkers: 2, walkerId: 5, walkerId4: 0, player: 0 };
  spawnTowerBallista(state, state.buildings[1]);
  const id = state.buildings[1].walkerId4;
  assert.ok(id > 0);
  assert.equal(state.walkers[id].type, 62);
  assert.equal(state.walkers[id].actionState, 8);
  updateTowerBallista(state, state.walkers[id]);
  assert.deepEqual([state.walkers[id].x, state.walkers[id].y], [31, 30]);
  assert.equal(state.walkers[id].state, WalkerState.Alive);
  state.buildings[1].numWorkers = 0;
  updateTowerBallista(state, state.walkers[id]);
  assert.equal(state.walkers[id].state, WalkerState.Dead);
  assert.equal(typeof createWalkerRecord, "function");
});

test("the venue school hints follow the live counts", async () => {
  const { postVenueSchoolWarnings } = await import("../js/sim/venues.js");
  const { cityWarningSlots } = await import("../js/sim/cityWarnings.js");
  const state = makeCity();
  state.totalBuildings = new Array(240).fill(0);
  state.totalBuildings[36] = 1;
  postVenueSchoolWarnings(state, VenueKind.pavilion);
  const ids = cityWarningSlots(state).map((slot) => slot.warningId).filter((id) => id !== 0).sort();
  assert.deepEqual(ids, [209, 210]);
});
