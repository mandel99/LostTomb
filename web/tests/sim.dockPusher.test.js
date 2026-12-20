// Tests for the dock pusher (js/sim/walkerTypes/dockPushers.js): the import of a docked ship's load into a yard, and
// the export of a yard's load to the ship, with the storage trade hooks stubbed.
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateDockPusher, DockerAction, DOCK_PUSHER_TYPE } from "../js/sim/walkerTypes/dockPushers.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/** Resource carried by the ship in the tests (a storable good). */
const WHEAT = 5;
/** Dock and yard positions in the fixture. */
const DOCK_X = 7;
const DOCK_Y = 7;
const YARD_X = 10;
const YARD_Y = 10;
/** Ticks that pass the pusher's waits in one test (the longest native wait is 80 plus the work ticks). */
const WAIT_LIMIT = 200;

/**
 * Builds a city with one dock, one yard, a docked ship and one pusher at the dock.
 * @param {Object} hooks trade hooks (yardSearch, storage checks and the trades)
 * @param {Object} [shipFields] overrides of the ship record
 * @returns {{state: Object, ship: Object, pusher: Object}} the fixture
 */
function makeDockState(hooks, shipFields = {}) {
  const ship = {
    id: 1, type: 20, state: WalkerState.Alive, actionState: 10, tradeResource: 0, tradeCityId: 1, ...shipFields,
  };
  const pusher = {
    id: 2, type: DOCK_PUSHER_TYPE, state: WalkerState.Alive, actionState: DockerAction.idle, buildingId: 1,
    x: DOCK_X, y: DOCK_Y, gridOffset: gridIndex(DOCK_X, DOCK_Y), direction: 0, animationFrame: 0, waitTicks: 0,
    tradeResource: 0, progressOnTile: 0,
  };
  const state = {
    grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE) },
    buildings: [
      null,
      { id: 1, state: BuildingState.InUse, buildingType: BuildingType.Dock, x: DOCK_X, y: DOCK_Y, size: 2, boatWalkerId: 1 },
      { id: 2, state: BuildingState.InUse, buildingType: BuildingType.StorageRoom, x: YARD_X, y: YARD_Y, size: 3 },
    ],
    walkers: [null, ship, pusher],
    tradeHooks: hooks,
  };
  return { state, ship, pusher };
}

/**
 * Runs the pusher until its action state is the wanted one or the tick limit passes; when the pusher walks, it is
 * placed on its destination (the road walk is not under test here).
 * @param {Object} state city state
 * @param {Object} pusher pusher walker record
 * @param {number} action wanted action state
 * @returns {number} the ticks it took, or -1 when the action was never reached
 */
function runUntil(state, pusher, action) {
  for (let tick = 0; tick < WAIT_LIMIT; tick += 1) {
    if (pusher.actionState === action) return tick;
    if (pusher.actionState === DockerAction.toImportYard || pusher.actionState === DockerAction.toExportYard
      || pusher.actionState === DockerAction.toShip || pusher.actionState === DockerAction.returning) {
      const target = pusher.destinationBuildingId ? state.buildings[pusher.destinationBuildingId] : state.buildings[1];
      pusher.x = pusher.destinationX;
      pusher.y = pusher.destinationY;
      pusher.gridOffset = gridIndex(pusher.x, pusher.y);
      if (!target && pusher.actionState !== DockerAction.toShip) return -1;
    }
    updateDockPusher(state, pusher);
  }
  return pusher.actionState === action ? WAIT_LIMIT : -1;
}

test("a pusher unloads a docked ship's load into the yard and then chooses an export", () => {
  const sold = [];
  const hooks = {
    yardSearch: () => 2,
    storageCanImport: () => 1,
    storageCanExport: () => 0,
    tradeImport: (_s, walker) => { walker.tradeResource = 0; return WHEAT; },
    recordSold: (_s, _w, resource) => sold.push(resource),
  };
  const { state, ship, pusher } = makeDockState(hooks, { tradeResource: WHEAT });
  updateDockPusher(state, pusher);
  assert.equal(pusher.actionState, DockerAction.waitingToUnload);
  assert.equal(pusher.resourceId, WHEAT);
  assert.notEqual(runUntil(state, pusher, DockerAction.unloadingAtYard), -1);
  for (let tick = 0; tick < 12; tick += 1) updateDockPusher(state, pusher);
  assert.deepEqual(sold, [WHEAT]);
  assert.equal(ship.tradeResource, 0, "the ship's load is gone");
});

test("a pusher loads a yard's load onto an empty ship and hands it over at the dock", () => {
  const bought = [];
  const hooks = {
    yardSearch: () => 2,
    storageCanImport: () => 0,
    storageCanExport: () => 1,
    tradeExport: () => WHEAT,
    recordBought: (_s, _w, resource) => bought.push(resource),
  };
  const { state, ship, pusher } = makeDockState(hooks);
  updateDockPusher(state, pusher);
  assert.equal(pusher.actionState, DockerAction.toExportYard);
  assert.notEqual(runUntil(state, pusher, DockerAction.loadingAtYard), -1);
  for (let tick = 0; tick < 12; tick += 1) updateDockPusher(state, pusher);
  assert.equal(pusher.actionState, DockerAction.toShip);
  assert.notEqual(runUntil(state, pusher, DockerAction.waitingToLoad), -1);
  assert.equal(ship.tradeResource, WHEAT);
  assert.equal(ship.loadedAtDock, 1);
  assert.deepEqual(bought, [WHEAT]);
});

test("a pusher with no ship at its dock is removed", () => {
  const { state, pusher } = makeDockState({});
  state.buildings[1].boatWalkerId = 0;
  updateDockPusher(state, pusher);
  assert.equal(pusher.state, WalkerState.Dead);
});
