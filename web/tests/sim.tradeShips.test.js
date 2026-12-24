// Tests for the sea trade: the trade ship spawn at the river entry (js/sim/tradeSpawn.js) and the ship walker
// (js/sim/walkerTypes/tradeShips.js) with its water hooks, dock exchange and images.
import { test } from "node:test";
import assert from "node:assert/strict";
import { spawnTradeCaravans, tradeWeight } from "../js/sim/tradeSpawn.js";
import { updateTradeShip, TRADE_SHIP_TYPE, TradeShipAction, TRADE_SHIP_IMAGES } from "../js/sim/walkerTypes/tradeShips.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { DOCK_PUSHER_TYPE } from "../js/sim/walkerTypes/dockPushers.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { EmpireCityType, EmpireObjectKind, EmpireRouteKind, RESOURCE_COUNT } from "../js/sim/empire.js";

/** Resource the sea city sells (a storable good). */
const WHEAT = 5;
/** Route id of the sea route in the fixture. */
const SEA_ROUTE = 2;
/** Walker table size of the fixture. */
const SLOTS = 12;
/** Ship lifetime bound used by the tests. */
const TICKS = 100;

/**
 * Builds a state with one open sea-trading city, a dock in use and a river entry.
 * @param {{docks?: number, entry?: boolean}} [options] number of docks and whether the river entry is set
 * @returns {Object} city state with the empire data
 */
function makeSeaState({ docks = 1, entry = true } = {}) {
  const limits = [];
  limits[SEA_ROUTE] = new Array(RESOURCE_COUNT).fill(0);
  limits[SEA_ROUTE][WHEAT] = 30;
  const routes = [];
  routes[SEA_ROUTE] = { kind: EmpireRouteKind.Sea };
  const buildings = [null];
  for (let i = 0; i < docks; i += 1) buildings.push({ state: BuildingState.InUse, buildingType: BuildingType.Dock });
  const totalBuildings = [];
  totalBuildings[BuildingType.Dock] = docks;
  return {
    totalBuildings,
    city: {
      kingdomEntryX: 3, kingdomEntryY: 4, landTraderCooldown: 0, seaTraderCooldown: 0, raNoTradeMonths: 0,
      riverEntryX: entry ? 2 : -1, riverEntryY: entry ? 2 : -1, riverExitX: 0, riverExitY: 0,
    },
    buildings,
    walkers: Array.from({ length: SLOTS }, (_, id) => ({ id, state: WalkerState.Unused })),
    empire: {
      objects: [
        { index: 0, kind: EmpireObjectKind.Ornament },
        {
          index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.ForeignTrade, isOpen: true,
          routeId: SEA_ROUTE, sold: [WHEAT], bought: [WHEAT], traderEntryDelay: 0,
        },
      ],
      routes,
      limits,
      traded: [],
    },
  };
}

/**
 * Creates a ship walker record for the direct update tests.
 * @param {Object} [fields] fields to override
 * @returns {Object} ship walker record
 */
function makeShip(fields = {}) {
  return {
    id: 1, type: TRADE_SHIP_TYPE, state: WalkerState.Alive, actionState: TradeShipAction.waiting, waitTicks: 0,
    animationFrame: 0, direction: 0, previousDirection: 0, x: 2, y: 2, destinationX: 2, destinationY: 2,
    entertainmentBuildingId: 0, tradeResource: 0, tradeCityId: 1, ...fields,
  };
}

test("a sea city with a dock and a river entry sends a ship that waits at the entry", () => {
  const state = makeSeaState();
  const ship = spawnTradeCaravans(state);
  assert.ok(ship > 0);
  const record = state.walkers[ship];
  assert.equal(record.type, TRADE_SHIP_TYPE);
  assert.equal(record.x, 2);
  assert.equal(record.y, 2);
  assert.equal(record.actionState, TradeShipAction.waiting);
  assert.equal(record.waitTicks, 10);
  assert.equal(record.shipImportBalance, 12);
  assert.equal(record.tradeCityId, 1);
  assert.equal(state.empire.objects[1].traderEntryDelay, 30);
});

test("a sea city without a dock or a river entry sends no ship", () => {
  assert.equal(spawnTradeCaravans(makeSeaState({ docks: 0 })), 0);
  assert.equal(spawnTradeCaravans(makeSeaState({ entry: false })), 0);
});

test("the sea weight follows the same fee table as the land weight", () => {
  const state = makeSeaState();
  const weight = tradeWeight(state.empire.objects[1], state.empire, { bonus: 0, penalty: 0, minorPenalty: 0 });
  assert.equal(weight, 3);
});

test("a ship without a dock waits, then leaves for the river exit", () => {
  const state = { city: { riverExitX: 7, riverExitY: 9 }, buildings: [null], walkers: [] };
  const ship = makeShip();
  for (let tick = 0; tick < TICKS && ship.actionState !== TradeShipAction.leaving; tick += 1) updateTradeShip(state, ship);
  assert.equal(ship.actionState, TradeShipAction.leaving);
  assert.deepEqual([ship.destinationX, ship.destinationY], [7, 9]);
});

test("a docked ship keeps its dock and spawns no pusher (the dock spawns them by its workers)", () => {
  const state = {
    grids: { terrain: [] },
    city: { riverExitX: 0, riverExitY: 0 },
    buildings: [null, { id: 1, state: BuildingState.InUse, buildingType: BuildingType.Dock, x: 7, y: 7, size: 2, boatWalkerId: 1 }],
    walkers: Array.from({ length: 4 }, (_, id) => ({ id, state: WalkerState.Unused })),
  };
  const ship = makeShip({ id: 1, state: WalkerState.Alive, actionState: TradeShipAction.docked, entertainmentBuildingId: 1, waitTicks: 0 });
  state.walkers[1] = ship;
  updateTradeShip(state, ship);
  assert.ok(state.walkers.every((walker) => walker.type !== DOCK_PUSHER_TYPE), "the ship creates no pusher");
});

test("a sailing ship draws the moving sail group and an idle ship the idle group", () => {
  const state = { city: {}, buildings: [null], walkers: [] };
  const sailing = makeShip({ actionState: TradeShipAction.toDock });
  const idle = makeShip({ actionState: TradeShipAction.waiting, waitTicks: 0 });
  updateTradeShip(state, sailing);
  updateTradeShip(state, idle);
  assert.equal(sailing.imageGroup, TRADE_SHIP_IMAGES.move);
  assert.equal(idle.imageGroup, TRADE_SHIP_IMAGES.idle);
});
