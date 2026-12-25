// Tests for the flood world, the farm operations and the farm laborers (floodWorld.js, farmOperations.js, farmLabor.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { installFloodWorld, FloodTileMargins, moveStrandedWalkers } from "../js/sim/floodWorld.js";
import { FloodState } from "../js/sim/flood.js";
import { onFloodplain } from "../js/sim/farmTypes.js";
import { reduceFarmFertility, buildingRegionHasWater, createFarmHooks } from "../js/sim/farmOperations.js";
import { findFarmWork, clearFarmMarks, laborerArriveAtFarm, reachableLandRoad } from "../js/sim/farmLabor.js";
import { bindRouteStatistics } from "../js/sim/routeStatistics.js";
import { updateFarms } from "../js/sim/industrySpawn.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";

const SIDE = 228;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_WATER = 4;

/**
 * Builds a small city state with a farm on floodplain tiles.
 * @param {Object} overrides fields replaced on the state
 * @returns {Object} city state
 */
function makeState(overrides = {}) {
  const cells = SIDE * 30;
  const farm = {
    id: 1, state: BuildingState.InUse, buildingType: BuildingType.GrainFarm, x: 10, y: 10, size: 3,
    farmLaborerId: 0, farmLaborDays: 0, distanceFromEntry: 5, hasRoadAccess: 1, assignedWalkerCount: 0,
    numWorkers: 0, farmProgress: 0, resourceId: 3, roadAccessX: 9, roadAccessY: 10, subtype: 0, storedAmount: 0,
    secondaryResourceModel: 0, secondaryInputStock: 0, waterAccessState: 0,
  };
  const state = {
    tick: 0, day: 0, month: 0, year: 0, gridStart: 0, mapOrigin: 0, highestBuildingId: 1,
    city: { resourcePermissions: new Array(36).fill(0), osirisFloodDestroysFarms: 0 },
    grids: {
      terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), footprints: new Uint8Array(cells),
      meadow: new Uint8Array(cells).fill(50), citizenRouting: new Int8Array(cells).fill(-1),
    },
    buildings: [undefined, farm],
    walkers: [undefined],
    foodConfig: { laborersOf: () => 10 },
    ...overrides,
  };
  for (let row = 0; row < 3; row += 1) for (let column = 0; column < 3; column += 1) state.grids.terrain[(10 + row) * SIDE + 10 + column] = TERRAIN_FLOODPLAIN;
  return state;
}

test("the first flood build creates the world with the saved settings and later builds keep the calendar", () => {
  const settings = { season: 200, duration: 60, quality: 40, nextQuality: 80 };
  const state = makeState({ floodSettings: settings });
  const lists = [{ tiles: [], cursor: null, recedePasses: 0 }];
  const world = installFloodWorld(state, { lists, hasFloodplain: true, progress: 7 });
  assert.equal(state.flood, world);
  assert.equal(world.settings, settings);
  assert.equal(world.hasFloodplain, true);
  assert.equal(world.progress, 7);
  assert.equal(world.currentList, 30);
  world.state = FloodState.Crest;
  const later = [{ tiles: [], cursor: null, recedePasses: 0 }];
  installFloodWorld(state, { lists: later, hasFloodplain: false, progress: 0 });
  assert.equal(state.flood, world);
  assert.equal(world.state, FloodState.Crest);
  assert.equal(world.lists, later);
  assert.equal(world.hasFloodplain, false);
});

test("the area around a changed flood tile is redrawn at once with the native margins, before the next tile changes", () => {
  const state = makeState();
  const next = 11 * SIDE + 12;
  const seen = [];
  // Each redraw notes whether the next tile of the step is under water yet.
  state.floodRefresh = (s, tiles) => {
    seen.push(tiles.map(({ x, y, margins }) => [x, y, margins, (s.grids.terrain[next] & TERRAIN_WATER) !== 0]));
  };
  installFloodWorld(state, { lists: [], hasFloodplain: true, progress: 1 });
  assert.equal(seen.length, 0);
  state.flood.hooks.refreshTile(state, { x: 11, y: 11 });
  state.grids.terrain[next] |= TERRAIN_WATER;
  state.flood.hooks.refreshTile(state, { x: 12, y: 11 });
  state.flood.hooks.refreshTile(state, { x: 12, y: 11 }, "receded");
  state.flood.hooks.refreshTile(state, { x: 12, y: 11 }, "dry");
  state.flood.hooks.refreshTile(state, { x: 12, y: 11 }, "farm");
  assert.deepEqual(seen, [
    [[11, 11, FloodTileMargins.flooded, false]],
    [[12, 11, FloodTileMargins.flooded, true]],
    [[12, 11, FloodTileMargins.receded, true]],
    [[12, 11, FloodTileMargins.dry, true]],
    [[12, 11, FloodTileMargins.farm, true]],
  ]);
  assert.deepEqual(FloodTileMargins, {
    flooded: { floodplain: [1, 1], water: 2, road: 2 },
    // Only a tile the water left asks for the canals around it to take their image with water first.
    receded: { floodplain: [2, 2], water: 2, road: 3, channelSet: 3 },
    dry: { floodplain: [0, 1], water: 1, road: 2 },
    // An emptied farm field runs neither the road nor the canal pass.
    farm: { floodplain: [2, 2], water: 2, road: 0 },
  });
});

test("a farm is on floodplain when a tile of its 3 by 3 area is floodplain or a non-floodplain flood tile", () => {
  const state = makeState();
  assert.equal(onFloodplain(state, 1), true);
  for (let row = 0; row < 3; row += 1) for (let column = 0; column < 3; column += 1) state.grids.terrain[(10 + row) * SIDE + 10 + column] = 0;
  assert.equal(onFloodplain(state, 1), false);
  state.floodLists = [{ tiles: [{ gridOffset: 12 * SIDE + 12, isFloodplain: false }] }];
  assert.equal(onFloodplain(state, 1), true);
});

test("a harvest keeps the share of the fertility of a floodplain farm, at least 1", () => {
  const state = makeState();
  state.grids.meadow[10 * SIDE + 10] = 3;
  reduceFarmFertility(state, 1, 80);
  assert.equal(state.grids.meadow[11 * SIDE + 11], 10);
  assert.equal(state.grids.meadow[10 * SIDE + 10], 1);
  state.grids.terrain[11 * SIDE + 11] |= TERRAIN_WATER;
  assert.equal(buildingRegionHasWater(state, 1), true);
});

test("the farm search skips farms while the flood is imminent, rising or at its crest", () => {
  const state = makeState({ flood: { state: FloodState.Rising } });
  const walker = { id: 2, x: 8, y: 10, state: WalkerState.Alive };
  assert.equal(findFarmWork(state, walker), false);
  assert.equal(walker.state, WalkerState.Alive);
});

test("a laborer is sent to the nearest reachable farm and arriving gives the farm its workers", () => {
  const state = makeState({ flood: { state: FloodState.None }, locustCountdown: 0 });
  state.grids.terrain[10 * SIDE + 9] = 64;
  state.grids.citizenRouting.fill(1);
  state.buildings[3] = { id: 3, state: BuildingState.InUse, buildingType: BuildingType.WorkCamp, farmLaborDays: 0, monumentLaborDays: 0 };
  const walker = { id: 2, x: 8, y: 10, state: WalkerState.Alive, buildingId: 3, entertainmentBuildingId: 0 };
  state.walkers[2] = walker;
  assert.equal(findFarmWork(state, walker), true);
  assert.deepEqual(state.sharedIds, [1], "the farm candidate is listed in the shared id list");
  assert.equal(walker.entertainmentBuildingId, 1);
  assert.equal(walker.actionState, 10);
  assert.equal(state.buildings[1].farmLaborerId, 2);
  laborerArriveAtFarm(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
  const farm = state.buildings[1];
  assert.deepEqual([farm.farmLaborDays, farm.assignedWalkerCount, farm.farmLaborerId, farm.numWorkers], [96, 1, 0, 10]);
  assert.equal(state.buildings[3].farmLaborDays, 32);
});

test("the route test of a farm is a counted search over the land grid of the walkers, on costs 0 to 2", () => {
  const state = makeState({ flood: { state: FloodState.None }, routeSearchCount: 0 });
  bindRouteStatistics(state);
  try {
    const row = 10 * SIDE;
    /* A road from x 5 to x 9, with a tile of cost 3 at x 7. */
    for (let x = 5; x <= 9; x += 1) state.grids.citizenRouting[row + x] = 0;
    assert.equal(reachableLandRoad(state, 5, 10, 9, 10), true);
    state.grids.citizenRouting[row + 7] = 3;
    assert.equal(reachableLandRoad(state, 5, 10, 9, 10), false);
    state.grids.citizenRouting[row + 7] = 2;
    assert.equal(reachableLandRoad(state, 5, 10, 9, 10), true);
    assert.equal(state.routeSearchCount, 3);
  } finally {
    bindRouteStatistics(null);
  }
});

test("a farm without a land route is marked and the marks are cleared at the end of the search", () => {
  const state = makeState({ flood: { state: FloodState.None } });
  state.grids.terrain[10 * SIDE + 9] = 64;
  const walker = { id: 2, x: 8, y: 10, state: WalkerState.Alive };
  assert.equal(reachableLandRoad(state, 8, 10, 9, 10), false);
  assert.equal(findFarmWork(state, walker), false);
  assert.equal(state.buildings[1].farmLaborerId, -1);
  clearFarmMarks(state);
  assert.equal(state.buildings[1].farmLaborerId, 0);
});

test("a floodplain farm delivers its harvest in the imminent flood on a harvest day", () => {
  const state = makeState({ flood: { state: FloodState.Imminent }, osirisDoubleFarmYield: false });
  state.walkers = [undefined, ...Array.from({ length: 5 }, () => ({ state: WalkerState.Unused }))];
  state.farmHooks = createFarmHooks();
  state.farmHooks.placeFarm = () => {};
  /* The walker generation finds the road access live: a road tile (flag 64) beside the farm. */
  state.grids.terrain[10 * SIDE + 9] = 64;
  const farm = state.buildings[1];
  farm.buildingType = BuildingType.LettuceFarm;
  farm.farmProgress = 1000;
  farm.numWorkers = 10;
  const deliveries = updateFarms(state);
  assert.equal(deliveries.length, 1);
  assert.equal(deliveries[0].loads, 50 << 3);
  assert.equal(farm.numWorkers, 0);
  assert.equal(farm.farmProgress, 0);
  assert.equal(state.walkers[farm.walkerId].carriedAmount, 400);
});

test("a ship on a drained tile moves two tiles toward the water", () => {
  const state = makeState();
  const offset = 15 * SIDE + 15;
  state.grids.terrain[offset + 1] = TERRAIN_WATER;
  state.grids.terrain[offset + SIDE + 1] = TERRAIN_WATER;
  state.grids.terrain[offset - SIDE + 1] = TERRAIN_WATER;
  const ship = { id: 1, type: 20, state: WalkerState.Alive, x: 15, y: 15, gridOffset: offset, crossCountryX: 0, crossCountryY: 0 };
  state.walkers[1] = ship;
  moveStrandedWalkers(state, offset);
  assert.equal(ship.x, 17);
  assert.equal(ship.gridOffset, offset + 2);
  assert.equal(ship.crossCountryX, 32);
});
