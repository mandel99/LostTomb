// Tests for the dock pushers (js/sim/walkerTypes/dockPushers.js) and the yard trade of the docked ships
// (js/sim/tradeYards.js): the dock's pusher slots, the import and export destinations, the unloading and loading at a
// yard with the ship's counters, the turn slot at the dock and the yard search cursors.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  updateDockPusher, spawnDockPushers, DockerAction, DOCK_PUSHER_TYPE,
} from "../js/sim/walkerTypes/dockPushers.js";
import { TradeShipAction, TRADE_SHIP_TYPE } from "../js/sim/walkerTypes/tradeShips.js";
import { exportYardSearch, importYardSearch, yardImportCapacity } from "../js/sim/tradeYards.js";
import { createTraderRecord, traderRecordOf } from "../js/sim/traderRecords.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { EmpireCityType, EmpireObjectKind, RESOURCE_COUNT } from "../js/sim/empire.js";
import { TradeMode } from "../js/sim/empireTrade.js";
import { yardResourceAmount } from "../js/sim/warehouseSearch.js";

/** Width of the city grid in cells and the terrain flag of a road tile. */
const GRID_SIZE = 228;
const ROAD_FLAG = 64;
/** Row of the road that runs under the dock and the yard. */
const ROAD_ROW = 10;
/** Resource traded in the fixture (a storable good) and the route id of its trading city. */
const WHEAT = 5;
const ROUTE = 2;
/** Prices of the resource: buy (the city pays) and sell (the city is paid). */
const BUY_PRICE = 50;
const SELL_PRICE = 80;
/** Building ids of the fixture. */
const DOCK = 1;
const YARD = 2;
const FIRST_ROOM = 3;
const ROOMS = 8;
/** Walker ids of the fixture. */
const SHIP = 1;
const PUSHER = 2;
/** Ticks that pass the pusher's waits in one test (the longest native wait is 80 plus the work ticks). */
const WAIT_LIMIT = 300;
/** Road position of the dock and of the yard. */
const DOCK_ROAD_X = 5;
const YARD_ROAD_X = 20;

/**
 * Builds a city with a dock, a yard of eight rooms, a docked ship and one pusher at the dock, with a sea city that sells
 * and buys the resource.
 * @param {{status?: number, room?: {resourceId: number, storedAmount: number}}} [options] trade status of the resource and
 *   the stock of the yard's first room
 * @returns {{state: Object, ship: Object, pusher: Object}} the fixture
 */
function makeDockState({ status = TradeMode.import, room = { resourceId: 0, storedAmount: 0 } } = {}) {
  const terrain = new Uint8Array(GRID_SIZE * GRID_SIZE);
  for (let x = 0; x < GRID_SIZE; x += 1) terrain[ROAD_ROW * GRID_SIZE + x] = ROAD_FLAG;
  const buildings = [
    null,
    {
      id: DOCK, state: BuildingState.InUse, buildingType: BuildingType.Dock, x: DOCK_ROAD_X, y: 8, size: 2,
      numWorkers: 10, boatWalkerId: SHIP, distanceFromEntry: 5, roadNetworkId: 1, dockWalkerIds: [PUSHER, 0, 0],
      dockBusyTicks: 0, farmProgress: 0, player: 0, housesCovered: 100,
    },
    {
      id: YARD, state: BuildingState.InUse, buildingType: BuildingType.StorageYard, x: YARD_ROAD_X, y: 8, size: 3,
      hasRoadAccess: 1, roadAccessX: YARD_ROAD_X, roadAccessY: ROAD_ROW, distanceFromEntry: 5, roadNetworkId: 1,
      numWorkers: 5, storageId: 1, nextPartBuildingId: FIRST_ROOM, ruinTimer: 0,
    },
  ];
  for (let k = 0; k < ROOMS; k += 1) {
    buildings.push({
      id: FIRST_ROOM + k, state: BuildingState.InUse, buildingType: BuildingType.StorageRoom,
      prevPartBuildingId: k === 0 ? YARD : FIRST_ROOM + k - 1, nextPartBuildingId: k + 1 < ROOMS ? FIRST_ROOM + k + 1 : 0,
      subtype: k === 0 ? room.resourceId : 0, storedAmount: k === 0 ? room.storedAmount : 0,
    });
  }
  const ship = {
    id: SHIP, type: TRADE_SHIP_TYPE, state: WalkerState.Alive, actionState: TradeShipAction.docked, tradeCityId: 1,
    shipImportBalance: 12, tradeLoadsHeld: 0,
  };
  const pusher = {
    id: PUSHER, type: DOCK_PUSHER_TYPE, state: WalkerState.Alive, actionState: DockerAction.idle, buildingId: DOCK,
    x: DOCK_ROAD_X, y: ROAD_ROW, sourceX: DOCK_ROAD_X, sourceY: ROAD_ROW, gridOffset: ROAD_ROW * GRID_SIZE + DOCK_ROAD_X,
    direction: 0, animationFrame: 0, waitTicks: 0, progressOnTile: 0,
  };
  const tradeStatus = new Array(RESOURCE_COUNT).fill(0);
  tradeStatus[WHEAT] = status;
  const limits = [];
  limits[ROUTE] = new Array(RESOURCE_COUNT).fill(0);
  limits[ROUTE][WHEAT] = 30;
  const prices = new Array(RESOURCE_COUNT * 2).fill(0);
  prices[WHEAT * 2] = BUY_PRICE;
  prices[WHEAT * 2 + 1] = SELL_PRICE;
  const state = {
    grids: { terrain },
    gridStart: 0,
    buildings,
    walkers: [null, ship, pusher],
    laborConfig: { laborersOf: () => 10 },
    storages: [null, {
      resourceState: new Array(RESOURCE_COUNT).fill(0),
      acceptAmount: new Array(RESOURCE_COUNT).fill(3200),
      getAmount: new Array(RESOURCE_COUNT).fill(3200),
    }],
    city: {
      treasury: 10000, tradeStatus, tradeAmountHundreds: new Array(RESOURCE_COUNT).fill(0),
      resourcesStored: new Array(RESOURCE_COUNT).fill(0), tradeImportResource: 0, tradeExportResource: 0,
      raExportsBonusMonths: 0, tradeIncomeCurrentYear: 0, tradeExpenseCurrentYear: 0,
    },
    empire: {
      objects: [
        { index: 0, kind: EmpireObjectKind.Ornament },
        {
          index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.ForeignTrade, isOpen: true, routeId: ROUTE,
          sold: [WHEAT], bought: [WHEAT],
        },
      ],
      limits,
      traded: [],
    },
    trade: { prices },
  };
  createTraderRecord(state, ship);
  return { state, ship, pusher };
}

/**
 * Runs the pusher until its action state is the wanted one or the tick limit passes; when the pusher walks it is placed
 * on its destination (the road walk is not under test here).
 * @param {Object} state city state
 * @param {Object} pusher pusher walker record
 * @param {number} action wanted action state
 * @returns {number} the ticks it took, or -1 when the action was never reached
 */
function runUntil(state, pusher, action) {
  for (let tick = 0; tick < WAIT_LIMIT; tick += 1) {
    if (pusher.actionState === action) return tick;
    if ([DockerAction.toImportYard, DockerAction.toExportYard, DockerAction.toShip, DockerAction.returning]
      .includes(pusher.actionState)) {
      pusher.x = pusher.destinationX;
      pusher.y = pusher.destinationY;
      pusher.gridOffset = pusher.y * GRID_SIZE + pusher.x;
    }
    updateDockPusher(state, pusher);
  }
  return pusher.actionState === action ? WAIT_LIMIT : -1;
}

test("an idle pusher takes the import destination of a docked ship and unloads four loads into the yard", () => {
  const { state, ship, pusher } = makeDockState({ status: TradeMode.import });
  state.city.tradeAmountHundreds[WHEAT] = 10;
  updateDockPusher(state, pusher);
  assert.equal(pusher.actionState, DockerAction.waitingToUnload);
  assert.equal(pusher.entertainmentBuildingId, YARD);
  assert.equal(pusher.resourceId, WHEAT);
  assert.equal(ship.shipImportBalance, 8, "the ship's import balance drops by four");
  assert.equal(pusher.destinationX, YARD_ROAD_X);
  assert.equal(pusher.destinationY, ROAD_ROW);
  assert.notEqual(runUntil(state, pusher, DockerAction.unloadingAtYard), -1);
  assert.equal(state.buildings[DOCK].farmProgress, 0, "the turn slot is free after the wait");
  for (let tick = 0; tick < 12; tick += 1) updateDockPusher(state, pusher);
  assert.equal(yardResourceAmount(state, YARD, WHEAT), 400);
  assert.equal(state.city.treasury, 10000 - 4 * BUY_PRICE);
  assert.equal(state.city.tradeExpenseCurrentYear, 4 * BUY_PRICE);
  assert.equal(state.empire.traded[ROUTE][WHEAT], 4);
  assert.equal(traderRecordOf(state, ship).soldCount, 4);
  assert.equal(pusher.resourceId, 0);
  assert.equal(pusher.actionState, DockerAction.returning);
});

test("an idle pusher takes an export, loads four loads at the yard and carries them to the ship", () => {
  const { state, ship, pusher } = makeDockState({
    status: TradeMode.export, room: { resourceId: WHEAT, storedAmount: 400 },
  });
  state.city.resourcesStored[WHEAT] = 400;
  updateDockPusher(state, pusher);
  assert.equal(pusher.actionState, DockerAction.toExportYard);
  assert.equal(pusher.entertainmentBuildingId, YARD);
  assert.equal(pusher.resourceId, WHEAT);
  assert.notEqual(runUntil(state, pusher, DockerAction.loadingAtYard), -1);
  for (let tick = 0; tick < 12; tick += 1) updateDockPusher(state, pusher);
  assert.equal(pusher.actionState, DockerAction.toShip);
  assert.equal(ship.tradeLoadsHeld, 4);
  assert.equal(yardResourceAmount(state, YARD, WHEAT), 0);
  assert.equal(state.city.treasury, 10000 + 4 * SELL_PRICE);
  assert.equal(state.empire.traded[ROUTE][WHEAT], 4);
  assert.equal(traderRecordOf(state, ship).boughtCount, 4);
  assert.notEqual(runUntil(state, pusher, DockerAction.waitingToLoad), -1);
  assert.notEqual(runUntil(state, pusher, DockerAction.idle), -1);
});

test("the twelfth load of a ship is paid and taken but not counted on the route", () => {
  const { state, ship, pusher } = makeDockState({
    status: TradeMode.export, room: { resourceId: WHEAT, storedAmount: 400 },
  });
  state.city.resourcesStored[WHEAT] = 400;
  ship.tradeLoadsHeld = 9;
  updateDockPusher(state, pusher);
  runUntil(state, pusher, DockerAction.loadingAtYard);
  for (let tick = 0; tick < 12; tick += 1) updateDockPusher(state, pusher);
  assert.equal(ship.tradeLoadsHeld, 12);
  assert.equal(state.empire.traded[ROUTE][WHEAT], 2, "the third load of the visit is not counted");
  assert.equal(state.city.treasury, 10000 + 3 * SELL_PRICE);
});

test("a pusher gets no work when the ship has no import balance and the yard has no export", () => {
  const { state, ship, pusher } = makeDockState({ status: TradeMode.import });
  state.city.tradeAmountHundreds[WHEAT] = 10;
  ship.shipImportBalance = 0;
  updateDockPusher(state, pusher);
  assert.equal(pusher.actionState, DockerAction.idle);
  assert.equal(state.walkers[PUSHER].state, WalkerState.Alive, "an idle pusher without a task stays");
});

test("a ship with twelve sales on its record takes no more import", () => {
  const { state, ship, pusher } = makeDockState({ status: TradeMode.import });
  state.city.tradeAmountHundreds[WHEAT] = 10;
  traderRecordOf(state, ship).soldCount = 12;
  updateDockPusher(state, pusher);
  assert.equal(pusher.actionState, DockerAction.idle);
});

test("the pushers of a dock take turns at the dock tile through farmProgress", () => {
  const { state, pusher } = makeDockState({ status: TradeMode.import });
  state.city.tradeAmountHundreds[WHEAT] = 10;
  const second = {
    ...pusher, id: 3, actionState: DockerAction.waitingToUnload, waitTicks: 0, entertainmentBuildingId: YARD,
  };
  state.walkers[3] = second;
  state.buildings[DOCK].dockWalkerIds = [PUSHER, 3, 0];
  pusher.actionState = DockerAction.waitingToUnload;
  pusher.entertainmentBuildingId = YARD;
  updateDockPusher(state, pusher);
  assert.equal(state.buildings[DOCK].farmProgress, PUSHER);
  assert.equal(state.buildings[DOCK].dockBusyTicks, 120);
  updateDockPusher(state, second);
  assert.equal(state.buildings[DOCK].farmProgress, PUSHER, "the second pusher waits for the slot");
  assert.equal(second.actionState, DockerAction.waitingToUnload);
  for (let tick = 0; tick < 100 && pusher.actionState === DockerAction.waitingToUnload; tick += 1) {
    updateDockPusher(state, pusher);
  }
  assert.equal(pusher.actionState, DockerAction.toImportYard);
  assert.equal(state.buildings[DOCK].farmProgress, 0);
});

test("a waiting pusher frees the slot of a holder that is gone and takes it on its next tick", () => {
  const { state, pusher } = makeDockState();
  pusher.actionState = DockerAction.waitingToUnload;
  state.buildings[DOCK].farmProgress = 3;
  updateDockPusher(state, pusher);
  assert.equal(state.buildings[DOCK].farmProgress, 0, "a holder that no pusher of the dock matches loses the slot");
  updateDockPusher(state, pusher);
  assert.equal(state.buildings[DOCK].farmProgress, PUSHER);
});

test("the import yard search turns the resource cursor and finds the yard with road tile", () => {
  const { state } = makeDockState({ status: TradeMode.import });
  state.city.tradeAmountHundreds[WHEAT] = 10;
  const found = importYardSearch(state, DOCK_ROAD_X, ROAD_ROW, 1, 5, 1);
  assert.deepEqual(found, { yard: YARD, x: YARD_ROAD_X, y: ROAD_ROW });
  assert.equal(state.city.tradeImportResource, WHEAT);
  state.buildings[YARD].roadNetworkId = 2;
  assert.equal(importYardSearch(state, DOCK_ROAD_X, ROAD_ROW, 1, 5, 1), null, "another road network is not served");
});

test("the export yard search needs a whole load in a yard on the network", () => {
  const { state } = makeDockState({ status: TradeMode.export, room: { resourceId: WHEAT, storedAmount: 99 } });
  assert.equal(exportYardSearch(state, DOCK_ROAD_X, ROAD_ROW, 1, 5, 1), null);
  state.buildings[FIRST_ROOM].storedAmount = 100;
  state.city.resourcesStored[WHEAT] = 100;
  const found = exportYardSearch(state, DOCK_ROAD_X, ROAD_ROW, 1, 5, 1);
  assert.equal(found.yard, YARD);
  assert.equal(state.city.tradeExportResource, WHEAT);
});

test("the yard import capacity follows the wanted amount and the room of the yard", () => {
  const { state } = makeDockState({ status: TradeMode.import });
  state.city.tradeAmountHundreds[WHEAT] = 10;
  assert.equal(yardImportCapacity(state, YARD, WHEAT, 400), 4);
  state.city.resourcesStored[WHEAT] = 800;
  assert.equal(yardImportCapacity(state, YARD, WHEAT, 400), 2, "only the part below the wanted amount");
  state.city.resourcesStored[WHEAT] = 1000;
  assert.equal(yardImportCapacity(state, YARD, WHEAT, 400), 0);
});

test("a dock keeps pushers by its laborer share and clears a surplus from the last slot", () => {
  const { state } = makeDockState();
  state.walkers = [null, state.walkers[1], { id: 2, state: WalkerState.Unused }, { id: 3, state: WalkerState.Unused },
    { id: 4, state: WalkerState.Unused }, { id: 5, state: WalkerState.Unused }];
  const dock = state.buildings[DOCK];
  dock.dockWalkerIds = [0, 0, 0];
  dock.numWorkers = 4;
  spawnDockPushers(state, dock);
  assert.equal(state.walkers[2].type, DOCK_PUSHER_TYPE);
  assert.equal(state.walkers[2].actionState, DockerAction.idle);
  assert.equal(state.walkers[2].buildingId, DOCK);
  assert.equal(state.walkers[2].y, ROAD_ROW, "created on the road tile");
  assert.deepEqual(dock.dockWalkerIds, [2, 0, 0]);
  spawnDockPushers(state, dock);
  assert.deepEqual(dock.dockWalkerIds, [2, 0, 0], "one pusher is the wanted count below 50 percent");
  dock.numWorkers = 10;
  spawnDockPushers(state, dock);
  spawnDockPushers(state, dock);
  assert.deepEqual(dock.dockWalkerIds, [2, 3, 4]);
  dock.numWorkers = 0;
  spawnDockPushers(state, dock);
  assert.equal(state.walkers[4].state, WalkerState.Dead, "the last slot's pusher is removed first");
});

test("a pusher of another building leaves the slot of a dock", () => {
  const { state } = makeDockState();
  const dock = state.buildings[DOCK];
  state.walkers[PUSHER].buildingId = 99;
  dock.dockWalkerIds = [PUSHER, 0, 0];
  dock.numWorkers = 0;
  spawnDockPushers(state, dock);
  assert.deepEqual(dock.dockWalkerIds, [0, 0, 0]);
});

test("a pusher with no dock in use is removed, and one without a ship stays idle", () => {
  const { state, pusher } = makeDockState();
  state.buildings[DOCK].boatWalkerId = 0;
  updateDockPusher(state, pusher);
  assert.equal(pusher.state, WalkerState.Alive);
  state.buildings[DOCK].state = BuildingState.Unused;
  updateDockPusher(state, pusher);
  assert.equal(pusher.state, WalkerState.Dead);
});

test("the dock forgets a ship that leaves", () => {
  const { state, ship, pusher } = makeDockState();
  ship.actionState = TradeShipAction.leaving;
  updateDockPusher(state, pusher);
  assert.equal(state.buildings[DOCK].boatWalkerId, 0);
});

test("a pusher that arrives after its ship has gone still unloads, with walker record 0 as the ship", () => {
  const { state, pusher } = makeDockState({ status: TradeMode.import });
  state.city.tradeAmountHundreds[WHEAT] = 10;
  const none = { id: 0, shipImportBalance: 0, tradeLoadsHeld: 0 };
  state.walkers[0] = none;
  state.empire.cities = [{ routeId: ROUTE }];
  state.buildings[DOCK].boatWalkerId = 0;
  Object.assign(pusher, { actionState: DockerAction.unloadingAtYard, entertainmentBuildingId: YARD, resourceId: WHEAT, waitTicks: 10 });
  updateDockPusher(state, pusher);
  assert.equal(yardResourceAmount(state, YARD, WHEAT), 400);
  assert.equal(state.empire.traded[ROUTE][WHEAT], 4);
  assert.equal(pusher.actionState, DockerAction.returning);
});
