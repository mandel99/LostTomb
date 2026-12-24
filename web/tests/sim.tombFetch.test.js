// Tests for the seeded monument tile tests (js/sim/monumentPlacement.js: Abu Simbel special part, Caesareum generic
// test) and the royal tomb goods fetch of a laborer from a storage yard (js/sim/laborerWalkers.js, royalTombProgress.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { addNativeYard } from "./storageFixture.js";
import { storageyardResourceAmount } from "../js/sim/storage.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import {
  ABU_SIMBEL_SPECIAL_KIND, MonumentTerrain, abuSimbelTileIsFree, monumentDefinition,
} from "../js/sim/monumentPlacement.js";
import { LaborerAction, findLaborerWork, findTombFetchWork, tombLaborerHooks, updateLaborer } from "../js/sim/laborerWalkers.js";
import { deliverTombGoods, findTombGoodsSource, TOMB_LOAD_AMOUNT } from "../js/sim/royalTombProgress.js";

const ROCK_BITS = MonumentTerrain.rock | MonumentTerrain.monumentRock;
const HOME = 3;
const TOMB = 10;
const YARD = 20;

/**
 * Builds a city state with one laborer home, one small royal tomb main part and one storage yard root holding Lamps.
 * @param {number} lamps stored Lamps in the yard
 * @returns {Object} state with buildings by id, the walker list and the grid start
 */
function tombCity(lamps) {
  const buildings = Array.from({ length: 30 }, () => ({ state: BuildingState.Unused }));
  buildings[HOME] = { state: BuildingState.InUse, buildingType: 0, x: 4, y: 4, roadAccessX: 4, roadAccessY: 4 };
  buildings[TOMB] = {
    state: BuildingState.InUse, buildingType: BuildingType.SmallRoyalTomb, subtype: 0, x: 12, y: 9,
    roadAccessX: 12, roadAccessY: 10, royalTombStock: 0,
  };
  const state = {
    buildings, walkers: [], gridStart: 0, laborConfig: { laborersOf: () => 1 },
    storages: [null, { buildingId: YARD, inUse: 1, resourceState: [], acceptAmount: new Array(36).fill(3200), getAmount: new Array(36).fill(3200) }],
  };
  addNativeYard(state, YARD, { x: 6, y: 6, roadAccessX: 6, roadAccessY: 7 }, lamps > 0 ? [{ resource: ResourceId.Lamps, amount: lamps }] : []);
  return state;
}

/**
 * Builds a laborer walker standing at its home.
 * @returns {Object} walker record
 */
function laborer() {
  return {
    type: 85, state: WalkerState.Alive, buildingId: HOME, x: 4, y: 4, actionState: LaborerAction.idle,
    targetBuildingId: 0, entertainmentBuildingId: 0, carriedAmount: 0, resourceId: 0, waitTicks: 0,
    roamLength: 0, destinationX: 0, destinationY: 0, destinationGridOffset: 0,
  };
}

test("Abu Simbel special part (kind 9) needs a free tile, other parts need monument rock", () => {
  assert.equal(abuSimbelTileIsFree(0, ABU_SIMBEL_SPECIAL_KIND), true);
  assert.equal(abuSimbelTileIsFree(MonumentTerrain.rock, ABU_SIMBEL_SPECIAL_KIND), false);
  assert.equal(abuSimbelTileIsFree(ROCK_BITS, 3), true);
  assert.equal(abuSimbelTileIsFree(0, 3), false);
  assert.equal(abuSimbelTileIsFree(ROCK_BITS | MonumentTerrain.tree, 3), false);
});

test("Caesareum parts use the generic placement test, so a tree blocks them", () => {
  const def = monumentDefinition(BuildingType.Caesareum);
  assert.equal(def.tileTest(0, 0), true);
  assert.equal(def.tileTest(MonumentTerrain.tree, 0), false);
  assert.equal(monumentDefinition(BuildingType.AbuSimbel).tileTest(0, ABU_SIMBEL_SPECIAL_KIND), true);
});

test("a tomb laborer is sent to the yard holding Lamps and the tomb is marked busy", () => {
  const state = tombCity(400);
  const walker = laborer();
  assert.equal(findTombGoodsSource(state, TOMB, ResourceId.Lamps), YARD);
  assert.equal(findTombFetchWork(state, walker), true);
  assert.equal(walker.actionState, LaborerAction.goingToStorage);
  assert.equal(walker.entertainmentBuildingId, YARD);
  assert.equal(walker.targetBuildingId, TOMB);
  assert.equal(walker.destinationX, 6);
  assert.equal(walker.destinationY, 7);
  assert.deepEqual(state.tombFetchBusy.includes(1), true);
});

test("no tomb fetch when the yard is empty or its tomb kind already has a fetch on its way", () => {
  const empty = tombCity(0);
  assert.equal(findTombFetchWork(empty, laborer()), false);
  const busy = tombCity(400);
  busy.tombFetchBusy = [1, 1, 1, 1];
  assert.equal(findTombFetchWork(busy, laborer()), false);
});

test("a full load is withdrawn at the yard and hauled to the tomb", () => {
  const state = tombCity(400);
  const walker = laborer();
  findTombFetchWork(state, walker);
  walker.state = WalkerState.Alive;
  walker.actionState = LaborerAction.atStorage;
  updateLaborer(state, walker);
  assert.equal(storageyardResourceAmount(state, YARD, ResourceId.Lamps), 400 - TOMB_LOAD_AMOUNT);
  assert.equal(walker.actionState, LaborerAction.haulingToTomb);
  assert.equal(walker.carriedAmount, TOMB_LOAD_AMOUNT);
  assert.equal(walker.destinationX, 12);
  assert.equal(walker.destinationY, 10);
});

test("a short load goes back to the yard and the laborer gives up", () => {
  const state = tombCity(100);
  const walker = laborer();
  walker.carrierStockIndex = ResourceId.Lamps;
  walker.entertainmentBuildingId = YARD;
  walker.targetBuildingId = TOMB;
  walker.actionState = LaborerAction.atStorage;
  tombLaborerHooks.atStorage(state, walker);
  assert.equal(storageyardResourceAmount(state, YARD, ResourceId.Lamps), 100);
  assert.equal(walker.actionState, LaborerAction.idle);
  assert.equal(walker.carriedAmount, 0);
});

test("delivering tomb goods adds the load and clears the pending fetch", () => {
  const state = tombCity(0);
  state.buildings[TOMB].royalTombFetchPending = 1;
  deliverTombGoods(state.buildings, TOMB);
  assert.equal(state.buildings[TOMB].royalTombStock, TOMB_LOAD_AMOUNT);
  assert.equal(state.buildings[TOMB].royalTombFetchPending, 0);
});

test("findLaborerWork tries the tomb fetch first", () => {
  const state = tombCity(400);
  const walker = laborer();
  assert.equal(findLaborerWork(state, walker), true);
  assert.equal(walker.actionState, LaborerAction.goingToStorage);
});

test("a laborer that reaches the tomb delivers and dies without going to rest", () => {
  const state = tombCity(0);
  const walker = { ...laborer(), id: 1, x: 12, y: 10, destinationX: 12, destinationY: 10, waitTicks: 7,
    direction: WalkerDirection.arrived,
    actionState: LaborerAction.haulingToTomb, entertainmentBuildingId: TOMB, targetBuildingId: TOMB };
  state.walkers[1] = walker;
  updateLaborer(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(walker.actionState, LaborerAction.haulingToTomb);
  assert.equal(walker.waitTicks, 7);
  assert.equal(state.buildings[TOMB].royalTombStock, TOMB_LOAD_AMOUNT);
});
