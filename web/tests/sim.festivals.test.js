// Tests for the festival planning and celebrants (js/sim/festivals.js) on synthetic city states.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  canPlanFestival, festivalSquareOf, holdFestival, selectFestivalGod, selectFestivalSize, spawnCelebrants,
  festivalBlockPopup, celebrantVariantOf, nextCelebrantName,
} from "../js/sim/festivals.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { Festival } from "../js/sim/gods.js";
import { FESTIVAL_PRIEST_TYPE, FestivalPriestAction, updateFestivalPriest } from "../js/sim/walkerTypes/hunters.js";

/** Grid edge length of the city map (native 228 cells per row). */
const GRID_SIZE = 228;
/** Terrain flag of a road tile (walkers.js ROAD_FLAG). */
const ROAD_FLAG = 64;
/** City fields of a city without a festival square. */
const NO_SQUARE = Object.freeze({ festivalSquareX: -1, festivalSquareY: -1, festivalSquarePlaced: 0 });

/**
 * Builds a city state with a festival square, a treasury and the festival costs.
 * @param {Object} [overrides] city field overrides
 * @returns {Object} city state
 */
function makeState(overrides = {}) {
  const city = {
    treasury: 1000, festivalSize: Festival.none, festivalMonthsLeft: 0, festivalWaitA: 0, festivalWaitB: 0,
    festivalGod: 0, festivalGodChoice: 1, festivalSizeChoice: Festival.common, festivalCosts: [10, 20, 40],
    festivalGrandBeer: 100, festivalGrandUnavailable: 0, resourcesStored: new Array(36).fill(0),
    specialExpensesCurrentYear: 0, festivalSquareX: 20, festivalSquareY: 30, festivalSquarePlaced: 1,
    ...overrides,
  };
  const buildings = [null, {
    id: 1, state: BuildingState.InUse, buildingType: BuildingType.FestivalSquare, x: 20, y: 30, size: 2, player: 0,
    numWorkers: 0, houseSize: 0, housePopulation: 0, walkerId: 0, prevPartBuildingId: 0,
  }];
  return { city, buildings, godConfig: { godStatus: [1, 1, 1, 1, 1] }, walkers: [{ state: WalkerState.Unused }] };
}

test("the festival square is read from the city record, so a square placed while paused counts at once", () => {
  const state = makeState();
  state.buildings[1].state = BuildingState.Created;
  assert.deepEqual(festivalSquareOf(state), { x: 20, y: 30 });
  assert.deepEqual(canPlanFestival(state), { ok: true, reason: "" });
  assert.equal(selectFestivalSize(state, Festival.lavish), true);
  Object.assign(state.city, NO_SQUARE);
  assert.equal(festivalSquareOf(state), null);
});

test("a festival priest goes to the square of the city record", () => {
  const state = { ...makeState(), currentCity: 0 };
  const walker = { state: WalkerState.Alive, type: FESTIVAL_PRIEST_TYPE, actionState: FestivalPriestAction.created, x: 5, y: 5 };
  updateFestivalPriest(state, walker);
  assert.deepEqual([walker.destinationX, walker.destinationY], [22, 32]);
  walker.actionState = FestivalPriestAction.goingToSquare;
  Object.assign(state.city, NO_SQUARE);
  updateFestivalPriest(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

test("planning is blocked by a running festival, debt or a missing square", () => {
  assert.deepEqual(canPlanFestival(makeState()), { ok: true, reason: "" });
  assert.equal(canPlanFestival(makeState({ festivalSize: Festival.lavish })).reason, "busy");
  assert.equal(canPlanFestival(makeState({ treasury: -5000 })).reason, "debt");
  const noSquare = makeState();
  Object.assign(noSquare.city, NO_SQUARE);
  assert.equal(canPlanFestival(noSquare).reason, "square");
});

test("only enabled gods can be chosen for the festival", () => {
  const state = makeState();
  state.godConfig.godStatus[2] = 0;
  assert.equal(selectFestivalGod(state, 2), false);
  assert.equal(selectFestivalGod(state, 3), true);
  assert.equal(state.city.festivalGodChoice, 3);
});

test("the size needs a square, the treasury and beer for the grand festival", () => {
  assert.equal(selectFestivalSize(makeState(), Festival.lavish), true);
  const noSquare = makeState();
  Object.assign(noSquare.city, NO_SQUARE);
  assert.equal(selectFestivalSize(noSquare, Festival.lavish), false);
  assert.equal(selectFestivalSize(makeState({ treasury: -5000 }), Festival.lavish), false);
  assert.equal(selectFestivalSize(makeState({ festivalGrandUnavailable: 1 }), Festival.grand), false);
});

test("holding a common festival pays the small cost and sets two months and the first wait", () => {
  const state = makeState();
  assert.equal(holdFestival(state), true);
  assert.equal(state.city.festivalSize, Festival.common);
  assert.equal(state.city.festivalMonthsLeft, 2);
  assert.equal(state.city.festivalWaitA, 12);
  assert.equal(state.city.treasury, 990);
  assert.equal(state.city.specialExpensesCurrentYear, 10);
});

test("a second festival during the first wait sets the second wait and adds the first wait to the months", () => {
  const state = makeState({ festivalSizeChoice: Festival.grand, festivalWaitA: 5 });
  assert.equal(holdFestival(state), true);
  assert.equal(state.city.festivalWaitB, 12);
  assert.equal(state.city.festivalMonthsLeft, 4);
  assert.equal(state.city.treasury, 960);
});

test("the grand festival takes its beer from the stores", () => {
  const state = makeState({ festivalSizeChoice: Festival.grand, festivalGrandBeer: 100 });
  state.city.resourcesStored[15] = 150;
  state.city.storageSpace = new Array(36).fill(0);
  const yard = (extra) => ({ state: BuildingState.InUse, buildingType: BuildingType.StorageYard, nextPartBuildingId: 0, ...extra });
  state.buildings.push(yard({ id: 2, nextPartBuildingId: 3 }), yard({ id: 3, buildingType: BuildingType.StorageRoom, subtype: 15, storedAmount: 150 }));
  holdFestival(state);
  assert.equal(state.buildings[3].storedAmount, 50);
  assert.equal(state.city.resourcesStored[15], 50);
});

test("celebrants spawn on a staffed building in use that has road access", () => {
  const state = makeState();
  state.buildings.push({
    id: 2, state: BuildingState.InUse, buildingType: 60, x: 10, y: 10, size: 1, player: 0,
    numWorkers: 5, houseSize: 0, housePopulation: 0, walkerId: 0, prevPartBuildingId: 0,
  });
  state.grids = { terrain: new Uint8Array(GRID_SIZE * GRID_SIZE) };
  state.grids.terrain[10 * GRID_SIZE + 11] = ROAD_FLAG;
  state.mapOrigin = 0;
  state.walkers.push({ state: WalkerState.Unused });
  state.activeBuildings = [];
  state.activeBuildings[60] = 1;
  assert.equal(spawnCelebrants(state, 10), 1);
  const walker = state.walkers[1];
  assert.equal(walker.type, FESTIVAL_PRIEST_TYPE);
  assert.equal(walker.actionState, FestivalPriestAction.created);
  assert.equal(walker.buildingId, 2);
  assert.equal(state.buildings[2].walkerId, 1);
});

test("without a free walker record the celebrant values go to walker record 0 and the name counter still advances", () => {
  const state = makeState();
  state.buildings.push({
    id: 2, state: BuildingState.InUse, buildingType: 60, x: 10, y: 10, size: 1, player: 0,
    numWorkers: 5, houseSize: 0, housePopulation: 0, walkerId: 7, prevPartBuildingId: 0,
  });
  state.grids = { terrain: new Uint8Array(GRID_SIZE * GRID_SIZE) };
  state.grids.terrain[10 * GRID_SIZE + 11] = ROAD_FLAG;
  state.mapOrigin = 0;
  state.activeBuildings = [];
  state.activeBuildings[60] = 1;
  // The walker table holds record 0 only, so the native WalkerCreate result is 0 and is used untested.
  assert.equal(spawnCelebrants(state, 10), 0);
  assert.equal(state.buildings[2].walkerId, 0);
  const record = state.walkers[0];
  assert.equal(record.state, WalkerState.Unused);
  assert.equal(record.actionState, FestivalPriestAction.created);
  assert.equal(record.buildingId, 2);
  assert.equal(record.waitTicks, 0);
  assert.equal(record.resourceId, celebrantVariantOf(60));
  assert.equal(record.nameId, 0);
  assert.equal(state.celebrantCounters.reduce((sum, value) => sum + value, 0), 1);
});

test("no celebrant is created without road access", () => {
  const state = makeState();
  state.buildings.push({
    id: 2, state: BuildingState.InUse, buildingType: 60, x: 10, y: 10, size: 1, player: 0,
    numWorkers: 5, houseSize: 0, housePopulation: 0, walkerId: 0, prevPartBuildingId: 0,
  });
  state.grids = { terrain: new Uint8Array(GRID_SIZE * GRID_SIZE) };
  state.mapOrigin = 0;
  assert.equal(spawnCelebrants(state, 10), 0);
});

test("the festival refusal popups follow the native order: no square (88) before debt (96)", () => {
  const state = makeState({ treasury: -6000 });
  assert.equal(festivalBlockPopup(state), 96);
  Object.assign(state.city, NO_SQUARE);
  assert.equal(festivalBlockPopup(state), 88);
  const running = makeState({ festivalSize: Festival.common });
  assert.equal(festivalBlockPopup(running), null);
});

test("celebrant variants and name sequences follow the native building switch", () => {
  assert.equal(celebrantVariantOf(BuildingType.Bandstand), 16);
  assert.equal(celebrantVariantOf(BuildingType.Zoo), 15);
  assert.equal(celebrantVariantOf(BuildingType.Library), 29);
  assert.equal(celebrantVariantOf(BuildingType.TempleRa), 27);
  assert.equal(celebrantVariantOf(BuildingType.Market), 40);
  const counters = new Array(15).fill(0);
  const seq = { slot: 6, group: 265, limit: 1 };
  assert.deepEqual(nextCelebrantName(counters, seq), { nameId: 0, nameGroup: 265 });
  assert.deepEqual(nextCelebrantName(counters, seq), { nameId: 1, nameGroup: 265 });
  assert.equal(counters[6], 0, "the counter wraps to 0 after passing the limit");
});
