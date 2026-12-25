// Tests for the water routing of the sea ships (js/sim/shipRouting.js): the water route search, the step along it,
// the ship hooks that claim a dock and sail back to the river exit, and the river entry read from the scenario.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  findWaterRoute, stepShipOnWater, detachShipRoute, attachShipServices, TERRAIN_WATER,
} from "../js/sim/shipRouting.js";
import { claimDockPosition, dockRegistryIndex, findDockWaitingPosition } from "../js/sim/dockClaim.js";
import { ensureTileChain } from "../js/sim/tileChain.js";
import { updateTradeShip, TRADE_SHIP_TYPE, TradeShipAction } from "../js/sim/walkerTypes/tradeShips.js";
import { WalkerState, BuildingState, createCityState } from "../js/sim/cityState.js";
import { parseSaveGame } from "../js/assets/saveFile.js";
import { savedGridsOf, serializeLiveSaveGame } from "../js/sim/saveGameWriter.js";
import { cleanRouteSlots } from "../js/sim/loadRepairs.js";
import { gameFile } from "./gameFiles.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { TRADE_HOOKS } from "../js/sim/trade.js";

/** Row of the water channel in the fixture. */
const CHANNEL_Y = 5;
/** Columns and rows of the sea in the fixture. Native routing blocks a water tile with a land neighbour, so the water
 * is five rows deep (rows 3 to 7) and starts at column 2: the river entry at column 3 and the rows 4 to 6 are open. */
const CHANNEL_FIRST_X = 3;
const CHANNEL_LAST_X = 12;
const SEA_FIRST_X = 2;
const SEA_TOP_Y = 3;
const SEA_BOTTOM_Y = 7;

/**
 * Builds a terrain grid with a straight water channel along one row.
 * @returns {{terrain: Uint32Array}} grids with the channel flagged as water
 */
function makeChannelGrids() {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  for (let y = SEA_TOP_Y; y <= SEA_BOTTOM_Y; y += 1) {
    for (let x = SEA_FIRST_X; x <= CHANNEL_LAST_X; x += 1) terrain[gridIndex(x, y)] = TERRAIN_WATER;
  }
  return { terrain };
}

/**
 * Builds a city state with the channel, a river entry at the west end, a river exit next to it and one dock on water
 * (native docks keep the water flag, so their neighbour tiles are open water).
 * @returns {Object} city state with grids, buildings and walkers
 */
function makeHarbour() {
  const figureSpeeds = [];
  figureSpeeds[TRADE_SHIP_TYPE] = 12;
  const state = {
    grids: makeChannelGrids(), figureSpeeds,
    city: {
      riverEntryX: CHANNEL_FIRST_X, riverEntryY: CHANNEL_Y, riverExitX: CHANNEL_FIRST_X + 1, riverExitY: CHANNEL_Y,
      dockBuildingIds: [1, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    },
    buildings: [null, {
      id: 1, state: BuildingState.InUse, buildingType: BuildingType.Dock, x: 6, y: 5, size: 2, boatWalkerId: 0,
      numWorkers: 0, industryOrientation: 0,
    }],
    walkers: [null],
  };
  ensureTileChain(state);
  return state;
}

/**
 * Builds a ship walker record at the river entry, waiting to look for a dock.
 * @param {Object} fields overrides of the record
 * @returns {Object} ship walker record
 */
function makeShip(fields = {}) {
  return {
    id: 1, type: TRADE_SHIP_TYPE, state: WalkerState.Alive, actionState: TradeShipAction.waiting, waitTicks: 21,
    animationFrame: 0, direction: 0, previousDirection: 0, x: CHANNEL_FIRST_X, y: CHANNEL_Y,
    destinationX: CHANNEL_FIRST_X, destinationY: CHANNEL_Y, entertainmentBuildingId: 0, tradeResource: 0,
    tradeCityId: 1, gridOffset: gridIndex(CHANNEL_FIRST_X, CHANNEL_Y), progressOnTile: 15, speedPhase: 0, ...fields,
  };
}

test("the water route runs along the channel and fails across land", () => {
  const grids = makeChannelGrids();
  const route = findWaterRoute(grids, CHANNEL_FIRST_X, CHANNEL_Y, 8, CHANNEL_Y);
  assert.equal(route.length, 5);
  assert.equal(route[route.length - 1], gridIndex(8, CHANNEL_Y));
  assert.equal(findWaterRoute(grids, CHANNEL_FIRST_X, CHANNEL_Y, 8, 0), null);
});

test("a ship steps one tile per call facing east and arrives at its destination", () => {
  const state = makeHarbour();
  const ship = makeShip({ destinationX: 5, destinationY: CHANNEL_Y });
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.right);
  assert.equal(ship.x, 4);
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.right);
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.arrived);
  assert.equal(ship.x, 5);
});

test("a ship with no water route to its destination is lost", () => {
  const state = makeHarbour();
  const ship = makeShip({ destinationX: 4, destinationY: 0 });
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.lost);
});

test("the dock claim takes a free dock from the ship's slot on, and the last slot even when it is held", () => {
  const state = makeHarbour();
  const ship = makeShip();
  assert.deepEqual(claimDockPosition(state, ship), { dock: 1, x: 7, y: 4 });
  assert.equal(state.buildings[1].boatWalkerId, ship.id);
  assert.equal(dockRegistryIndex(state, 1), 0);
  assert.equal(dockRegistryIndex(state, 2), -1);
  assert.equal(claimDockPosition(state, makeShip({ carrierStockIndex: 1 })), null);
  assert.equal(claimDockPosition(state, makeShip({ id: 2 })), null, "a held dock is not taken");
  state.city.dockBuildingIds[9] = 1;
  assert.equal(claimDockPosition(state, makeShip({ id: 2 })).dock, 1, "the last slot is taken from its boat");
});

test("a ship waits two tiles before a dock, or three when a walker stands there", () => {
  const state = makeHarbour();
  const ship = makeShip();
  state.buildings[1].industryOrientation = 3;
  assert.deepEqual(findDockWaitingPosition(state, ship), { x: 4, y: 6 });
  state.grids.walkerIds[gridIndex(4, 6)] = 5;
  assert.deepEqual(findDockWaitingPosition(state, ship), { x: 3, y: 6 });
  state.grids.walkerIds[gridIndex(3, 6)] = 5;
  assert.equal(findDockWaitingPosition(state, ship), null);
});

test("a ship that finds the dock held waits at the dock and claims it when it is free", () => {
  const state = makeHarbour();
  state.buildings[1].boatWalkerId = 7;
  state.buildings[1].industryOrientation = 3;
  const ship = makeShip();
  state.walkers.push(ship);
  updateTradeShip(state, ship);
  assert.equal(ship.actionState, TradeShipAction.toWaitingPoint);
  for (let tick = 0; tick < 400 && ship.actionState !== TradeShipAction.atWaitingPoint; tick += 1) updateTradeShip(state, ship);
  assert.equal(ship.actionState, TradeShipAction.atWaitingPoint);
  state.buildings[1].boatWalkerId = 0;
  for (let tick = 0; tick < 41; tick += 1) updateTradeShip(state, ship);
  assert.equal(ship.actionState, TradeShipAction.toDock);
  assert.equal(state.buildings[1].boatWalkerId, ship.id);
});

test("a ship without a way to its dock is lost and the message is posted once", () => {
  const state = makeHarbour();
  const ship = makeShip({ actionState: TradeShipAction.toDock, entertainmentBuildingId: 1, destinationX: 30, destinationY: 30 });
  state.walkers.push(ship);
  for (let tick = 0; tick < 40 && ship.state !== WalkerState.Dead; tick += 1) updateTradeShip(state, ship);
  assert.equal(ship.state, WalkerState.Dead);
  assert.equal(state.eventPopup, 1);
  assert.equal(state.blockedShipMessages, 1);
});

test("a ship sails from the river entry to the dock and back to the river exit", () => {
  const sold = [];
  const state = makeHarbour();
  state.tradeHooks = {
    ...TRADE_HOOKS,
    yardSearch: () => null,
    recordSold: (_s, _w, resource) => sold.push(resource),
  };
  const ship = makeShip();
  state.walkers.push(ship);
  let reachedDock = false;
  let leftDock = false;
  for (let tick = 0; tick < 2000 && ship.state !== WalkerState.Dead; tick += 1) {
    updateTradeShip(state, ship);
    if (ship.actionState === TradeShipAction.docked) reachedDock = true;
    if (reachedDock && ship.actionState === TradeShipAction.leaving) leftDock = true;
  }
  assert.ok(reachedDock, "the ship reached the dock");
  assert.ok(leftDock, "the ship cast off from the dock");
  assert.equal(ship.state, WalkerState.Dead, "the ship reached the river exit and left the map");
  assert.equal(state.buildings[1].boatWalkerId, 0, "the dock was freed");
});

test("attachShipServices keeps hooks that are already set", () => {
  const custom = { yardSearch: () => null };
  const state = attachShipServices({ tradeHooks: custom });
  assert.equal(state.tradeHooks, custom);
  assert.equal(typeof state.shipHooks.landFarthestOnLine, "function");
});

test("a land tile in the sea blocks the coast beside it, so no route crosses it", () => {
  const grids = makeChannelGrids();
  grids.terrain[gridIndex(5, CHANNEL_Y)] = 0;
  assert.equal(findWaterRoute(grids, 4, CHANNEL_Y, 6, CHANNEL_Y), null);
});

test("a route still reaches a destination through deferred water on the outer ring of the map", () => {
  const grids = makeChannelGrids();
  grids.width = 13;
  grids.height = 9;
  const route = findWaterRoute(grids, CHANNEL_FIRST_X, CHANNEL_Y, 9, CHANNEL_Y);
  assert.ok(route, "the route is found");
  assert.equal(route[route.length - 1], gridIndex(9, CHANNEL_Y));
});

test("a water route to the start tile itself is empty", () => {
  assert.deepEqual(findWaterRoute(makeChannelGrids(), CHANNEL_FIRST_X, CHANNEL_Y, CHANNEL_FIRST_X, CHANNEL_Y), []);
});

test("a bridge-direction tile of the closed kind blocks the water route like land", () => {
  const grids = makeChannelGrids();
  grids.tileDirection = new Uint8Array(MAP_SIDE * MAP_SIDE);
  for (let y = 4; y <= 6; y += 1) grids.tileDirection[gridIndex(7, y)] = 5;
  assert.equal(findWaterRoute(grids, 4, CHANNEL_Y, 9, CHANNEL_Y), null);
});

test("a directional route of a warship reaches the destination", () => {
  const grids = makeChannelGrids();
  const route = findWaterRoute(grids, 4, CHANNEL_Y, 9, CHANNEL_Y, { directionalBias: 2 });
  assert.ok(route);
  assert.equal(route[route.length - 1], gridIndex(9, CHANNEL_Y));
});

test("the eight-neighbour fill of a river boat reaches the destination and a blocked source gives no field", () => {
  const grids = makeChannelGrids();
  const route = findWaterRoute(grids, 4, CHANNEL_Y, 9, CHANNEL_Y, { eightFrom: { x: 4, y: CHANNEL_Y }, mode: 1 });
  assert.ok(route, "the route is found");
  assert.equal(route[route.length - 1], gridIndex(9, CHANNEL_Y));
  grids.terrain[gridIndex(4, CHANNEL_Y - 1)] = 0;
  assert.equal(findWaterRoute(grids, 4, CHANNEL_Y, 9, CHANNEL_Y, { eightFrom: { x: 4, y: CHANNEL_Y } }), null, "a source with a land neighbour is blocked");
});

test("a ship follows the route it holds to its end when its destination changes, then routes again", () => {
  const state = makeHarbour();
  const ship = makeShip({ destinationX: CHANNEL_FIRST_X + 2 });
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.right);
  ship.destinationX = CHANNEL_FIRST_X;
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.right);
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.arrived);
  assert.equal(ship.x, CHANNEL_FIRST_X + 2);
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.left);
});

test("a ship turns away from a tile that is no open water any more", () => {
  const state = makeHarbour();
  const ship = makeShip({ destinationX: CHANNEL_FIRST_X + 4 });
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.right);
  state.grids.terrain[gridIndex(CHANNEL_FIRST_X + 2, CHANNEL_Y)] = 0;
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.reroute);
  assert.equal(ship.x, CHANNEL_FIRST_X + 1);
});

test("a trade ship keeps its route when its destination changes on the way", () => {
  const state = makeHarbour();
  const ship = makeShip({ actionState: TradeShipAction.toWaitingPoint, destinationX: CHANNEL_FIRST_X + 3 });
  state.walkers.push(ship);
  let guard = 0;
  while (ship.x === CHANNEL_FIRST_X && guard++ < 200) updateTradeShip(state, ship);
  ship.destinationX = CHANNEL_FIRST_X;
  while (ship.actionState === TradeShipAction.toWaitingPoint && guard++ < 500) updateTradeShip(state, ship);
  assert.equal(ship.x, CHANNEL_FIRST_X + 3);
  assert.equal(ship.actionState, TradeShipAction.atWaitingPoint);
});

test("a ship holds its route in a route slot and frees it when the route is dropped or used up", () => {
  const state = makeHarbour();
  const ship = makeShip({ destinationX: CHANNEL_FIRST_X + 2 });
  state.walkers.push(ship);
  stepShipOnWater(state, ship);
  assert.deepEqual([ship.slotLinkId, ship.routeProgress, ship.routeLength, state.routeOwners[1]], [1, 1, 2, 1]);
  assert.deepEqual(Array.from(state.routeBytes.slice(500, 502)), [2, 2]);
  detachShipRoute(ship);
  assert.deepEqual([ship.slotLinkId, state.routeOwners[1]], [0, 0]);
  stepShipOnWater(state, ship);
  assert.equal(stepShipOnWater(state, ship), WalkerDirection.arrived);
  assert.deepEqual([ship.slotLinkId, state.routeOwners[1]], [0, 0]);
});

test("a saved ship goes on along its stored route after loading instead of routing again", { skip: !gameFile("Bubastis.sav") }, () => {
  const parsed = parseSaveGame(gameFile("Bubastis.sav"));
  const state = createCityState(parsed);
  state.grids = savedGridsOf(parsed);
  const id = state.walkers.findIndex((walker, at) => at > 0 && walker.state === 0);
  const ship = Object.assign(state.walkers[id], {
    id, state: WalkerState.Alive, type: TRADE_SHIP_TYPE, isBoat: 1, slotLinkId: 7, routeProgress: 1, routeLength: 3, destinationX: 1, destinationY: 1,
  });
  state.routeOwners[7] = id;
  state.routeBytes.set([4, 2, 3], 7 * 500);
  const again = createCityState(parseSaveGame(serializeLiveSaveGame({ parsed, state, grids: state.grids })));
  cleanRouteSlots(again);
  again.grids = { terrain: makeChannelGrids().terrain };
  const loaded = again.walkers[id];
  Object.assign(loaded, { x: 5, y: CHANNEL_Y - 1 });
  assert.equal(loaded.slotLinkId, ship.slotLinkId);
  assert.equal(stepShipOnWater(again, loaded), 2);
  assert.equal(stepShipOnWater(again, loaded), 3);
  assert.equal(stepShipOnWater(again, loaded), WalkerDirection.arrived);
  assert.deepEqual([loaded.x, loaded.y, loaded.slotLinkId, again.routeOwners[7]], [7, CHANNEL_Y, 0, 0]);
});
