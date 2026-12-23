/** Tests of the daily walker spawns from buildings (sim/walkerSpawn.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerField, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import {
  SpawnWalkerType,
  createWalkerRecord,
  findRoadAccess,
  laborShare,
  spawnInterval,
  spawnWalkers,
} from "../js/sim/walkerSpawn.js";
import { WalkerDirection } from "../js/sim/walkers.js";

/** Width of the city grid in cells, as the port uses it. */
const GRID_SIZE = 228;
/** Terrain flag of a road tile (ROAD_FLAG in sim/walkers.js). */
const ROAD_FLAG = 64;
/** Row of the test road that runs under the buildings. */
const ROAD_ROW = 10;
/** Walker slots of a test city (slot 0 is unused, as in the native table). */
const WALKER_SLOTS = 6;

/**
 * Builds a city with one road row, the given buildings and a laborer model of ten per building type.
 * @param {Array<Object>} buildings building records, placed at indices 1 and up
 * @param {{roadRow?: number | null}} [options] road row, or null for no road
 * @returns {Object} city state for the spawn tests
 */
function makeCity(buildings, options = {}) {
  const terrain = new Uint8Array(GRID_SIZE * GRID_SIZE);
  const roadRow = options.roadRow === undefined ? ROAD_ROW : options.roadRow;
  if (roadRow !== null) {
    for (let x = 0; x < GRID_SIZE; x += 1) terrain[roadRow * GRID_SIZE + x] = ROAD_FLAG;
  }
  const walkers = Array.from({ length: WALKER_SLOTS }, (_, id) => ({ id, state: WalkerState.Unused, type: 0, buildingId: 0 }));
  return {
    grids: { terrain },
    buildings: [null, ...buildings.map((b, i) => ({ id: i + 1, player: 0, walkerId: 0, walkerSpawnDelay: 0, ...b }))],
    walkers,
    laborConfig: { laborersOf: () => 10 },
  };
}

/**
 * A building in use at (5, 8) with a two-tile footprint, so the road row 10 lies just south of it.
 * @param {number} buildingType building type id
 * @param {number} numWorkers workers in the building
 * @returns {Object} building record
 */
function building(buildingType, numWorkers) {
  return { state: BuildingState.InUse, buildingType, numWorkers, x: 5, y: 8, size: 2, gridOffset: 8 * GRID_SIZE + 5 };
}

test("spawn bands follow the laborer share", () => {
  const ticks = [1, 2, 3, 4, 5];
  assert.equal(spawnInterval(0, ticks), -1);
  assert.equal(spawnInterval(100, ticks), 1);
  assert.equal(spawnInterval(75, ticks), 2);
  assert.equal(spawnInterval(30, ticks), 4);
  assert.equal(spawnInterval(10, ticks), 5);
});

test("the laborer share is workers against the model's laborers", () => {
  const city = makeCity([]);
  assert.equal(laborShare(city, { numWorkers: 5, buildingType: BuildingType.Physician }), 50);
});

test("a service building with an immediate band creates its walker on the road", () => {
  const city = makeCity([building(BuildingType.ArchitectPost, 10)]);
  assert.equal(spawnWalkers(city), 1);
  const walker = city.walkers[1];
  assert.equal(walker.state, WalkerState.Alive);
  assert.equal(walker.type, SpawnWalkerType.architect);
  assert.equal(walker.buildingId, 1);
  /* The two-tile ring table of the native road access lists its first road tile at (x + 1, y + 2). */
  assert.equal(walker.gridOffset, ROAD_ROW * GRID_SIZE + 6);
  assert.equal(city.buildings[1].walkerId, 1);
});

test("an existing walker in the slot stops a second one", () => {
  const city = makeCity([building(BuildingType.ArchitectPost, 10)]);
  spawnWalkers(city);
  assert.equal(spawnWalkers(city), 0);
});

test("a building without a road near it creates no walker", () => {
  const city = makeCity([building(BuildingType.ArchitectPost, 10)], { roadRow: null });
  assert.equal(spawnWalkers(city), 0);
  assert.equal(findRoadAccess(city.grids, city.buildings[1]), null);
});

test("a fast band waits its delay before the walker appears", () => {
  const city = makeCity([building(BuildingType.Physician, 5)]);
  const fastThirdBand = 15;
  for (let day = 0; day < fastThirdBand; day += 1) assert.equal(spawnWalkers(city), 0);
  assert.equal(spawnWalkers(city), 1);
  assert.equal(city.walkers[1].type, SpawnWalkerType.physician);
});

test("a building without laborers never spawns", () => {
  const city = makeCity([building(BuildingType.Firehouse, 0)]);
  assert.equal(spawnWalkers(city), 0);
});

test("no terrain grid means no spawns", () => {
  const city = makeCity([building(BuildingType.Firehouse, 10)]);
  city.grids = {};
  assert.equal(spawnWalkers(city), 0);
});

test("a new walker record holds every field and starts facing the direction given", () => {
  const city = makeCity([]);
  const id = createWalkerRecord(city, { type: SpawnWalkerType.fireman, x: 3, y: 4, direction: WalkerDirection.right, owner: 0, maxRoamLength: 384 });
  const record = city.walkers[id];
  assert.equal(id, 1);
  assert.equal(record.gridOffset, 4 * GRID_SIZE + 3);
  assert.equal(record.direction, WalkerDirection.right);
  assert.equal(record.previousDirection, 0); // the cleared record of WalkerCreate
  assert.equal(record.progressOnTile, 15); // WalkerCreate
  assert.equal(record.cartOffset.length, WalkerField.cartOffset.count);
});

test("a walker id that a ferry queue or an active ferry path still names is not used", () => {
  const city = makeCity([]);
  city.ferryQueues = [{ state: 1, passengers: [1] }];
  city.ferryPaths = [{ active: 1, children: [2, 0, 0, 0] }, { active: 0, children: [3, 0, 0, 0] }];
  const fields = { type: SpawnWalkerType.fireman, x: 3, y: 4, direction: 0, owner: 0, maxRoamLength: 0 };
  assert.equal(createWalkerRecord(city, fields), 3);
});

test("a full walker table creates no walker", () => {
  const city = makeCity([building(BuildingType.ArchitectPost, 10)]);
  for (const walker of city.walkers.slice(1)) walker.state = WalkerState.Alive;
  assert.equal(spawnWalkers(city), 0);
});

test("a temple priest takes the next name of its god and wraps the counter", async () => {
  const { spawnPriest } = await import("../js/sim/walkerSpawn.js");
  const state = makeCity([{ ...building(BuildingType.TempleRa, 10), housesCovered: 100, walkerSpawnDelay: 5 }]);
  state.walkerNames = new Array(41).fill(0);
  state.walkerNames[27] = 15;
  const id = spawnPriest(state, state.buildings[1]);
  assert.ok(id > 0);
  assert.equal(state.walkers[id].nameId, 15);
  assert.equal(state.walkers[id].nameGroup, 267);
  assert.equal(state.walkerNames[27], 0, "the Ra counter wraps at 16");
  assert.equal(state.buildings[1].walkerId, id);
});

test("a temple complex finds its road on the border of its area", async () => {
  const { roadAccessTempleComplex } = await import("../js/sim/military/recruiterSpawn.js");
  const terrain = new Uint8Array(GRID_SIZE * GRID_SIZE);
  // Facing top: the area runs from x - 1 to x + 13 and from y - 3 to y + 5; an inner column only visits its end rows.
  terrain[(20 + 5) * GRID_SIZE + 30 + 4] = ROAD_FLAG;
  terrain[(20 + 2) * GRID_SIZE + 30 + 4] = ROAD_FLAG;
  const state = { grids: { terrain }, buildings: [null] };
  assert.deepEqual(roadAccessTempleComplex(state, 30, 20, 0), { x: 34, y: 25 });
  assert.equal(roadAccessTempleComplex({ grids: { terrain: new Uint8Array(GRID_SIZE * GRID_SIZE) }, buildings: [null] }, 30, 20, 0), null);
});

test("a water supply takes its access from the groundwater around it", async () => {
  const { updateWaterSupplyImage } = await import("../js/sim/waterSupplyImage.js");
  const terrain = new Uint32Array(GRID_SIZE * GRID_SIZE);
  const state = { grids: { terrain }, mapWidth: GRID_SIZE, mapHeight: GRID_SIZE };
  const supply = { state: BuildingState.InUse, x: 5, y: 8, size: 2, numWorkers: 0 };
  updateWaterSupplyImage(state, supply);
  assert.equal(supply.waterAccessState, 0);
  terrain[9 * GRID_SIZE + 6] = 128;
  updateWaterSupplyImage(state, supply);
  assert.equal(supply.waterAccessState, 1);
});
