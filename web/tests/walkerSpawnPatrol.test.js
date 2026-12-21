/** Tests of the entertainer and stocked service spawns of sim/walkerSpawn.js: the patrol target of the spawned walkers
 * (native SpawnSlot with patrol), the slot check that keeps one walker per slot, and the walker's source tile. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { spawnEntertainers, spawnStockedEntertainer } from "../js/sim/walkerSpawn.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { TERRAIN_BUILDING, TERRAIN_ROAD } from "../js/sim/constructionRequirements.js";

/** Cells of the native 228 by 228 grid, and the walker action state of an entertainer and a service roamer. */
const GRID_STRIDE = 228;
const GRID_CELLS = GRID_STRIDE * GRID_STRIDE;
const ENTERTAINER_ROAMING = 12;
/** Walker types of the juggler and the senet player (WalkerTypeIds.h). */
const JUGGLER = 15;
const SENET_PLAYER = 18;
/** Patrol state a walker takes from the patrol target (native progressOnTile fifteen). */
const PATROL_PROGRESS = 15;
/** Delay counts that pass the fast band (3) and the slow band (7) at full laborers. */
const FAST_PASS_TICKS = 4;
const SLOW_PASS_TICKS = 8;
/** Walker slots in the test city. */
const WALKER_SLOTS = 10;

/**
 * Builds a city with a booth and a senet house at tile (10, 10), a road next to the booth and a road tile that is
 * the patrol target of the booth's walker (cycle 0 looks eight tiles north, to row 2, and finds row 3).
 * @returns {Object} city state with buildings, walkers, grids, laborers and building models
 */
function makeCity() {
  const terrain = new Array(GRID_CELLS).fill(TERRAIN_BUILDING);
  terrain[9 * GRID_STRIDE + 10] = TERRAIN_ROAD;
  terrain[3 * GRID_STRIDE + 10] = TERRAIN_ROAD;
  const full = { state: BuildingState.InUse, size: 1, numWorkers: 5, player: 0, walkerId: 0, walkerSpawnDelay: 0,
    walkerRoamDirection: 0, prevPartBuildingId: 0, x: 10, y: 10 };
  return {
    buildings: [null, { ...full, id: 1, buildingType: BuildingType.Booth, jugglerShowDays: 1 },
      { ...full, id: 2, buildingType: BuildingType.SenetHouse, storedAmount: 10, secondaryInputStock: 0 }],
    walkers: Array.from({ length: WALKER_SLOTS }, () => ({ state: WalkerState.Unused })),
    grids: { terrain, buildingIds: new Array(GRID_CELLS).fill(0) },
    gridStart: 0, mapOrigin: 0, mapWidth: GRID_STRIDE, mapHeight: GRID_STRIDE,
    laborConfig: { laborersOf: () => 5 },
    buildingModels: { [BuildingType.SenetHouse]: { walkerCost: 2 } },
    city: {},
  };
}

test("a booth's juggler takes the patrol target of its home and sets the roaming action", () => {
  const state = makeCity();
  const booth = state.buildings[1];
  for (let tick = 0; tick < FAST_PASS_TICKS; tick += 1) spawnEntertainers(state, booth, 1);
  const walker = state.walkers[booth.walkerId];
  assert.ok(walker, "a juggler is spawned");
  assert.equal(walker.type, JUGGLER);
  assert.equal(walker.actionState, ENTERTAINER_ROAMING);
  assert.equal(walker.buildingId, booth.id);
  assert.equal(walker.progressOnTile, PATROL_PROGRESS);
  assert.equal(walker.destinationX, 10);
  assert.equal(walker.destinationY, 3);
  assert.equal(booth.walkerRoamDirection, 2);
  assert.equal(walker.sourceX, 10);
  assert.equal(walker.sourceY, 9);
});

test("a booth keeps one juggler while its slot holds a live one", () => {
  const state = makeCity();
  const booth = state.buildings[1];
  for (let tick = 0; tick < FAST_PASS_TICKS; tick += 1) spawnEntertainers(state, booth, 1);
  const first = booth.walkerId;
  for (let tick = 0; tick < FAST_PASS_TICKS * 3; tick += 1) spawnEntertainers(state, booth, 1);
  assert.equal(booth.walkerId, first);
  assert.equal(state.walkers.filter((walker) => walker.state !== WalkerState.Unused).length, 1);
});

test("a senet house pays its walker cost and its senet player takes the patrol target", () => {
  const state = makeCity();
  const senet = state.buildings[2];
  for (let tick = 0; tick < SLOW_PASS_TICKS; tick += 1) spawnStockedEntertainer(state, senet, SENET_PLAYER, false);
  const walker = state.walkers[senet.walkerId];
  assert.ok(walker, "a senet player is spawned");
  assert.equal(walker.type, SENET_PLAYER);
  assert.equal(walker.actionState, ENTERTAINER_ROAMING);
  assert.equal(walker.progressOnTile, PATROL_PROGRESS);
  assert.equal(senet.storedAmount, 8);
});

test("a senet house without stored goods spawns nothing", () => {
  const state = makeCity();
  const senet = state.buildings[2];
  senet.storedAmount = 1;
  for (let tick = 0; tick < SLOW_PASS_TICKS; tick += 1) spawnStockedEntertainer(state, senet, SENET_PLAYER, false);
  assert.equal(senet.walkerId, 0);
  assert.equal(senet.storedAmount, 1);
});

test("a building with few houses covered keeps one labor seeker in its second walker slot", async () => {
  const { spawnFloodplainWalker, LABOR_SEEKER_TYPE } = await import("../js/sim/walkerSpawn.js");
  const walkers = Array.from({ length: 6 }, () => ({ state: 0, type: 0, buildingId: 0 }));
  const state = { walkers, buildings: [], city: { population: 10 } };
  const building = { id: 3, buildingType: 0, walkerId2: 0, player: 0 };
  state.buildings[3] = building;
  spawnFloodplainWalker(state, building, { x: 5, y: 6 });
  assert.ok(building.walkerId2 > 0);
  const walker = state.walkers[building.walkerId2];
  assert.equal(walker.type, LABOR_SEEKER_TYPE);
  assert.equal(walker.buildingId, 3);
  assert.equal(walker.actionState, 1);
  assert.equal(walker.x, 5);
  const before = building.walkerId2;
  spawnFloodplainWalker(state, building, { x: 5, y: 6 });
  assert.equal(building.walkerId2, before);
  walker.buildingId = 9;
  spawnFloodplainWalker(state, building, { x: 5, y: 6 });
  assert.equal(building.walkerId2, 0);
  state.city.population = 0;
  spawnFloodplainWalker(state, building, { x: 5, y: 6 });
  assert.equal(building.walkerId2, 0);
});
