// Tests for the native trade button cycles (js/sim/empireTrade.js: nextImportMode, nextExportMode, pressImportButton,
// pressExportButton) and the locust swarm sound and dying locust (js/sim/locusts.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  TradeMode, nextExportMode, nextImportMode, pressExportButton, pressImportButton,
} from "../js/sim/empireTrade.js";
import { EmpireCityType, EmpireObjectKind, RESOURCE_COUNT } from "../js/sim/empire.js";
import {
  COUNTDOWN_ARMED, LOCUST_SOUND, LOCUST_TYPE, startLocusts, tickSoundCountdowns, updateLocust, LocustAction,
} from "../js/sim/locusts.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { TERRAIN_ROAD } from "../js/sim/roadNetworks.js";

const SOLD = 5;
const BOUGHT = 7;
const ROUTE = 1;

/**
 * Builds a state with one open trading city on route 1 that sells SOLD and buys BOUGHT.
 * @returns {Object} city state with the empire data
 */
function tradeState() {
  const limits = [];
  limits[ROUTE] = new Array(RESOURCE_COUNT).fill(0);
  limits[ROUTE][SOLD] = 10;
  limits[ROUTE][BOUGHT] = 10;
  return {
    city: { tradeStatus: new Array(RESOURCE_COUNT).fill(0), raTradeBonusMonths: 0, raTradePenaltyMonths: 0, raTradeMinorPenaltyMonths: 0 },
    empire: {
      objects: [
        { index: 0, kind: EmpireObjectKind.Ornament },
        {
          index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.ForeignTrade, isOpen: true, routeId: ROUTE,
          sold: [SOLD], bought: [BOUGHT],
        },
      ],
      routes: [],
      limits,
      traded: [],
    },
  };
}

test("the import button cycles none, import as needed, import, none as in the native switch", () => {
  assert.equal(nextImportMode(TradeMode.none), TradeMode.importAsNeeded);
  assert.equal(nextImportMode(TradeMode.importAsNeeded), TradeMode.import);
  assert.equal(nextImportMode(TradeMode.import), TradeMode.none);
  assert.equal(nextImportMode(TradeMode.export), TradeMode.importAsNeeded);
  assert.equal(nextImportMode(TradeMode.exportSurplus), TradeMode.importAsNeeded);
});

test("the export button cycles none, export surplus, export, none as in the native switch", () => {
  assert.equal(nextExportMode(TradeMode.none), TradeMode.exportSurplus);
  assert.equal(nextExportMode(TradeMode.exportSurplus), TradeMode.export);
  assert.equal(nextExportMode(TradeMode.export), TradeMode.none);
  assert.equal(nextExportMode(TradeMode.import), TradeMode.exportSurplus);
  assert.equal(nextExportMode(TradeMode.importAsNeeded), TradeMode.exportSurplus);
});

test("a button press moves the status only when the empire can trade the resource", () => {
  const state = tradeState();
  assert.equal(pressImportButton(state, SOLD), TradeMode.importAsNeeded);
  assert.equal(pressImportButton(state, SOLD), TradeMode.import);
  assert.equal(pressImportButton(state, BOUGHT), -1);
  assert.equal(pressExportButton(state, BOUGHT), TradeMode.exportSurplus);
  assert.equal(pressExportButton(state, SOLD), -1);
  assert.equal(state.city.tradeStatus[SOLD], TradeMode.import);
});

test("a closed trading city refuses the import press as a potential import only", () => {
  const state = tradeState();
  state.empire.objects[1].isOpen = false;
  assert.equal(pressImportButton(state, SOLD), -1);
  assert.equal(state.city.tradeStatus[SOLD], TradeMode.none);
});

/**
 * Builds a city state with one barley farm and a counting random generator, armed for a swarm in a flood month.
 * @returns {Object} city state
 */
function locustState() {
  const SIDE = 228;
  const terrain = new Uint32Array(SIDE * SIDE);
  for (let x = 0; x < 40; x += 1) terrain[30 * SIDE + x] = TERRAIN_ROAD;
  let seed = 0;
  const farm = {
    state: BuildingState.InUse, buildingType: BuildingType.BarleyFarm, x: 20, y: 30, size: 2, gridOffset: 30 * SIDE + 20,
    farmProgress: 0, numWorkers: 0, farmLaborDays: 0, farmLaborerId: 0, immigrantWalkerId: 0, distanceFromEntry: 0,
  };
  return {
    grids: { terrain }, mapOrigin: 0, mapWidth: SIDE, mapHeight: SIDE, month: 5,
    flood: { seasonMonth: 8 }, locustCountdown: COUNTDOWN_ARMED, currentPlayer: 0,
    buildings: [null, farm], highestBuildingId: 1,
    walkers: Array.from({ length: 300 }, () => ({ state: WalkerState.Unused })),
    rng: { advance: () => { seed += 1; return { random1_15Bit: seed * 7 }; } },
  };
}

test("the swarm start requests the locust track on stream 2 and raises the ambient flag", () => {
  const state = locustState();
  assert.equal(startLocusts(state), true);
  assert.deepEqual(state.locustSound, LOCUST_SOUND);
  assert.equal(state.ambientPlaying, 1);
});

test("the countdown that reaches zero closes the swarm sound", () => {
  const state = locustState();
  startLocusts(state);
  state.locustCountdown = 2;
  tickSoundCountdowns(state);
  assert.notEqual(state.locustSound, null);
  tickSoundCountdowns(state);
  assert.equal(state.locustSound, null);
  assert.equal(state.ambientPlaying, 0);
  tickSoundCountdowns(state);
  assert.equal(state.locustCountdown, 0);
});

test("a dying locust runs the corpse hook instead of dying at once", () => {
  const state = locustState();
  startLocusts(state);
  const calls = [];
  state.walkerHooks = { corpseTick: (s, walker) => calls.push(walker.id) };
  const walker = state.walkers.find((w) => w.type === LOCUST_TYPE && w.state === WalkerState.Alive);
  walker.actionState = 4;
  updateLocust(state, walker);
  assert.deepEqual(calls, [walker.id]);
  assert.equal(walker.state, WalkerState.Alive);
  assert.notEqual(walker.actionState, LocustAction.eat);
});
