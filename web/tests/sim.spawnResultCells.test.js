/** Tests of the two native spawn rules of sim/walkerSpawn.js: the spawns of one building follow each other through the
 * shared road result cells (the pavilion sends each entertainer out where the patrol search of the one before ended),
 * and a spawn step that finds the walker table full writes the unused record zero and carries on. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { spawnEntertainers, patrolSetTarget, spawnedRecord, createWalkerRecord } from "../js/sim/walkerSpawn.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { TERRAIN_BUILDING, TERRAIN_ROAD } from "../js/sim/constructionRequirements.js";

/** Cells of the native 228 by 228 grid. */
const GRID_STRIDE = 228;
const GRID_CELLS = GRID_STRIDE * GRID_STRIDE;
/** Walker types of the juggler, the musician and the dancer (WalkerTypeIds.h). */
const JUGGLER = 15;
const MUSICIAN = 16;
const DANCER = 17;
/** Spawn calls that pass the delay of the triple entertainment spawn at full laborers (the band is 6). */
const TRIPLE_PASS_TICKS = 7;
/** Spawn calls that pass the fast delay at full laborers (the band is 3). */
const FAST_PASS_TICKS = 4;
/** Walker slots in the test city. */
const WALKER_SLOTS = 10;
/** Tile of the venue, the row of its road and the row of the road near its first patrol point. */
const VENUE = Object.freeze({ x: 10, y: 10 });
const ROAD_ROW = 9;
const PATROL_ROAD_ROW = 3;

/**
 * Builds a city with one venue at tile (10, 10), a road tile above it and a road tile near the first patrol point of
 * the venue (cycle 0 looks eight tiles north, to row 2, and finds row 3). No road lies near the second patrol point.
 * @param {number} type building type of the venue
 * @returns {Object} city state with buildings, walkers, grids and laborers
 */
function makeCity(type) {
  const terrain = new Array(GRID_CELLS).fill(TERRAIN_BUILDING);
  terrain[ROAD_ROW * GRID_STRIDE + VENUE.x] = TERRAIN_ROAD;
  terrain[PATROL_ROAD_ROW * GRID_STRIDE + VENUE.x] = TERRAIN_ROAD;
  const venue = { id: 1, state: BuildingState.InUse, size: 1, numWorkers: 5, player: 0, walkerId: 0, walkerSpawnDelay: 0,
    walkerRoamDirection: 0, prevPartBuildingId: 0, x: VENUE.x, y: VENUE.y, buildingType: type, housesCovered: 200,
    jugglerShowDays: 1, musicianShowDays: 1, dancerShowDays: 1,
    bazaarPotterySupply: 0, bazaarJewelrySupply: 0, bazaarLinenSupply: 0 };
  return {
    buildings: [null, venue],
    walkers: Array.from({ length: WALKER_SLOTS }, () => ({ state: WalkerState.Unused })),
    grids: { terrain, buildingIds: new Array(GRID_CELLS).fill(0) },
    gridStart: 0, mapOrigin: 0, mapWidth: GRID_STRIDE, mapHeight: GRID_STRIDE,
    laborConfig: { laborersOf: () => 5 },
    buildingModels: {},
    city: {},
  };
}

/**
 * Marks every walker record but record zero as taken, so the next create finds the table full.
 * @param {Object} state city state
 * @returns {void}
 */
function fillWalkerTable(state) {
  for (let id = 1; id < state.walkers.length; id += 1) state.walkers[id] = { id, state: WalkerState.Alive, type: 0, buildingId: 0 };
}

test("a pavilion sends its musician out where the juggler's patrol search ended, and its dancer where the musician's ended", () => {
  const state = makeCity(BuildingType.Pavilion);
  const pavilion = state.buildings[1];
  for (let tick = 0; tick < TRIPLE_PASS_TICKS; tick += 1) spawnEntertainers(state, pavilion, 3);
  const juggler = state.walkers[pavilion.bazaarPotterySupply];
  const musician = state.walkers[pavilion.bazaarJewelrySupply];
  const dancer = state.walkers[pavilion.bazaarLinenSupply];
  assert.deepEqual([juggler.type, musician.type, dancer.type], [JUGGLER, MUSICIAN, DANCER]);
  assert.deepEqual([juggler.x, juggler.y], [VENUE.x, ROAD_ROW], "the juggler starts at the road access");
  assert.deepEqual([juggler.destinationX, juggler.destinationY], [VENUE.x, PATROL_ROAD_ROW]);
  assert.deepEqual([musician.x, musician.y], [VENUE.x, PATROL_ROAD_ROW], "the musician starts at the road the juggler's patrol found");
  assert.equal(musician.roamChoseDestination, 1, "no road lies near the musician's patrol point");
  // The search without a road ends one tile past the corner of its last box: (10 + 8 + 6 + 1, 10 + 6 + 1).
  assert.deepEqual([dancer.x, dancer.y], [25, 17], "the dancer starts where the musician's failed search ended");
});

test("a bandstand sends only its juggler in the pass in which the juggler is due", () => {
  const state = makeCity(BuildingType.Bandstand);
  const bandstand = state.buildings[1];
  for (let tick = 0; tick < FAST_PASS_TICKS; tick += 1) spawnEntertainers(state, bandstand, 2);
  assert.ok(bandstand.bazaarPotterySupply > 0);
  assert.equal(bandstand.bazaarJewelrySupply, 0);
});

test("the patrol target tells the tile its road search leaves behind", () => {
  const state = makeCity(BuildingType.Booth);
  const walker = { buildingId: 1 };
  assert.deepEqual(patrolSetTarget(state, walker), { x: VENUE.x, y: PATROL_ROAD_ROW });
  assert.equal(state.buildings[1].walkerRoamDirection, 2);
  assert.deepEqual(patrolSetTarget(state, walker), { x: 25, y: 17 });
  assert.equal(walker.roamChoseDestination, 1);
  assert.equal(patrolSetTarget(state, { buildingId: 5 }), null);
});

test("a failed patrol search near the map edge ends one tile past the clamped corner", () => {
  const state = makeCity(BuildingType.Booth);
  state.mapWidth = 20;
  state.mapHeight = 20;
  state.buildings[1].walkerRoamDirection = 2;
  // The patrol point is clamped to column 18 of the 20 tile map; the box ends at column 19.
  assert.deepEqual(patrolSetTarget(state, { buildingId: 1 }), { x: 20, y: 17 });
});

test("the patrol cycle starts over after the fourth point", () => {
  const state = makeCity(BuildingType.Booth);
  state.buildings[1].walkerRoamDirection = 6;
  patrolSetTarget(state, { buildingId: 1 });
  assert.equal(state.buildings[1].walkerRoamDirection, 0);
});

test("a spawn step that finds the walker table full writes record zero and still runs its patrol", () => {
  const state = makeCity(BuildingType.Booth);
  const booth = state.buildings[1];
  fillWalkerTable(state);
  for (let tick = 0; tick < FAST_PASS_TICKS; tick += 1) spawnEntertainers(state, booth, 1);
  assert.equal(booth.walkerId, 0, "the slot takes the id the create returned");
  assert.equal(booth.walkerRoamDirection, 2, "the patrol of record zero moved the cycle of the home");
  assert.equal(state.walkers[0].buildingId, booth.id, "the fields went to record zero");
  assert.equal(state.walkers[0].state, WalkerState.Unused, "record zero stays unused");
});

test("the record of a spawn is the created one, record zero for a full table, and a detached blank one without record zero", () => {
  const state = makeCity(BuildingType.Booth);
  const id = createWalkerRecord(state, { type: JUGGLER, x: 1, y: 2, direction: 0, owner: 0, maxRoamLength: 0 });
  assert.equal(spawnedRecord(state, id), state.walkers[id]);
  assert.equal(spawnedRecord(state, 0), state.walkers[0]);
  const bare = { walkers: [] };
  const blank = spawnedRecord(bare, 0);
  blank.actionState = 3;
  assert.equal(bare.walkers.length, 0, "the blank record is not stored");
  assert.equal(blank.waitTicks, 0);
});
