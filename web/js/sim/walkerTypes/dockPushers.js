/**
 * Dock pushers: the dock worker that carries the goods of a trade ship between the dock and the storage yards. A
 * pusher is spawned when a trade ship docks; it unloads the ship's import into a yard, or loads an export from a yard
 * and brings it to the ship, then returns to the dock. The yard trade is the storage trade of the trade hooks
 * (state.tradeHooks, see trade.js): tradeImport and tradeExport move one load, recordSold and recordBought count it.
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/TraderLive.c (WalkerDockPusherActionLive, PusherUnloadAtYard, PusherLoadAtYard,
 * PusherWaitUnload, PusherWaitLoad, PusherTargetCheck), game/platform/WindowsSimulation.c (DockImportDestination,
 * DockExportDestination, DockBuyIntoYard, DockSellFromYard), game/walker/WalkerActionIds.h (DockerAction).
 * Not ported (the web keeps one pusher per dock and one trade resource per ship, which differs from the native): the
 * farmProgress slot that orders up to three pushers (dock.dockWalkerIds, spawned by WalkerGenerationLive DockSlots by the
 * dock's workers), the destination choice of FishingTradeSelectDestination and FishingSelectDestination (a docked ship
 * with loads held, tradeLoadsHeld below 12 for an export; the yard from the native import and export yard searches, with
 * the player's import and export resource cursors), PusherWaitUnload and PusherWaitLoad, and the yard trade of
 * ShipBuyIntoYard and ShipSellFromYard with the ship's load counters.
 * The walk timings (10, 20, 80 and 120 ticks) are the native values.
 */
import { WalkerState, BuildingState } from "../cityState.js";
import { BuildingType } from "../buildMenu.js";
import { createWalkerRecord } from "../walkerSpawn.js";
import { WalkerDirection } from "../walkers.js";
import { mapTileGridIndex } from "../../render/cityGeometry.js";
import { routeStep, setDead } from "./common.js";
import { TradeShipAction } from "./tradeShips.js";

/** Walker type id of the dock pusher (game/walker/WalkerTypeIds.h Docker). */
export const DOCK_PUSHER_TYPE = 38;

/** Dock pusher action states (game/walker/WalkerActionIds.h DockerAction). */
export const DockerAction = Object.freeze({
  idle: 8,
  waitingToUnload: 9,
  waitingToLoad: 10,
  toImportYard: 11,
  toExportYard: 12,
  toShip: 13,
  returning: 14,
  unloadingAtYard: 15,
  loadingAtYard: 16,
});

/** Image group of the dock worker (TraderLive.c DockGroup 165, ported in walkerImages.js). */
export const DOCK_PUSHER_IMAGE_GROUP = 165;
/** Animation frames of the pusher (TraderLive.c: the frame wraps at 12). */
const PUSHER_FRAMES = 12;
/** Ticks the pusher waits at the dock before it unloads or loads (WaitingToUnload 80, WaitingToLoad 20). */
const UNLOAD_WAIT_TICKS = 80;
const LOAD_WAIT_TICKS = 20;
/** Ticks the pusher works at a yard before the trade (native 10). */
const YARD_WORK_TICKS = 10;
/** Ticks the dock stays busy while a pusher waits at it (native dockBusyTicks 120). */
const DOCK_BUSY_TICKS = 120;

/**
 * Tells whether a building is a dock (native Dock, DockUpgraded and DockRiver are not all in the building table; the
 * ported dock types are Dock and DockUp).
 * @param {{buildingType: number}} building building record
 * @returns {boolean} true for a dock
 */
function isDock(building) {
  return building.buildingType === BuildingType.Dock || building.buildingType === BuildingType.DockUp;
}

/**
 * Sends a pusher to a tile and sets its route (native PusherReturn and the destination setters).
 * @param {Object} state city state with the grids for routing
 * @param {Object} walker pusher walker record
 * @param {number} x destination column
 * @param {number} y destination row
 * @param {number} gridStart grid index of map tile (0, 0) (state.gridStart)
 * @returns {void}
 */
function setRoute(walker, x, y, gridStart) {
  walker.destinationX = x;
  walker.destinationY = y;
  walker.destinationGridOffset = mapTileGridIndex(x, y, gridStart);
}

/**
 * Walks the pusher one tick along the road and returns the direction (native PusherMoved).
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @returns {number} the walker direction after the step
 */
function moveWalker(state, walker) {
  return routeStep(state, walker);
}

/**
 * Chooses a yard for the ship's import (native DockImportDestination): the carried goods of the docked ship are
 * unloaded into the nearest yard that takes a load of them.
 * @param {Object} state city state with tradeHooks
 * @param {Object} walker pusher walker record
 * @param {Object} ship docked ship walker record
 * @returns {boolean} true when the pusher has a yard to unload into
 */
function chooseImport(state, walker, ship) {
  const hooks = state.tradeHooks;
  if (!hooks || !ship || !ship.tradeResource || ship.loadedAtDock) return false;
  const carrier = { x: walker.x, y: walker.y, tradeResource: ship.tradeResource };
  const yard = hooks.yardSearch(state, carrier, ship.tradeCityId ?? 0, 0);
  if (!yard || !hooks.storageCanImport(state, carrier, yard)) return false;
  walker.resourceId = ship.tradeResource;
  walker.tradeCityId = ship.tradeCityId ?? 0;
  walker.destinationBuildingId = yard;
  setRoute(walker, state.buildings[yard].x, state.buildings[yard].y, state.gridStart);
  walker.actionState = DockerAction.waitingToUnload;
  walker.waitTicks = 0;
  return true;
}

/**
 * Chooses a yard for the ship's export (native DockExportDestination): the pusher loads the nearest yard's largest
 * stock that holds a whole load.
 * @param {Object} state city state with tradeHooks
 * @param {Object} walker pusher walker record
 * @param {Object} ship docked ship walker record
 * @returns {boolean} true when the pusher has a yard to load from
 */
function chooseExport(state, walker, ship) {
  const hooks = state.tradeHooks;
  if (!hooks || !ship) return false;
  const carrier = { x: walker.x, y: walker.y, tradeResource: 0 };
  const yard = hooks.yardSearch(state, carrier, ship.tradeCityId ?? 0, 0);
  if (!yard || !hooks.storageCanExport(state, carrier, yard)) return false;
  walker.tradeCityId = ship.tradeCityId ?? 0;
  walker.destinationBuildingId = yard;
  setRoute(walker, state.buildings[yard].x, state.buildings[yard].y, state.gridStart);
  walker.actionState = DockerAction.toExportYard;
  return true;
}

/**
 * Returns the pusher to the dock tile (native PusherReturn).
 * @param {Object} walker pusher walker record
 * @param {Object} dock dock building record
 * @returns {void}
 */
function returnToDock(state, walker, dock) {
  walker.actionState = DockerAction.returning;
  walker.waitTicks = 0;
  setRoute(walker, dock.x, dock.y, state.gridStart);
}

/**
 * Handles the pusher's walk to a target: arrival switches to the given action, a lost route kills the pusher, and a
 * destination that is no longer in use kills it too (native PusherTargetCheck).
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @param {number} arrivedAction action state on arrival
 * @param {boolean} checkTarget whether the destination building must be in use
 * @returns {void}
 */
function walkTo(state, walker, arrivedAction, checkTarget) {
  const direction = moveWalker(state, walker);
  if (direction === WalkerDirection.arrived) {
    walker.actionState = arrivedAction;
    walker.waitTicks = 0;
  } else if (direction === WalkerDirection.lost) {
    setDead(walker);
    return;
  }
  const target = state.buildings[walker.destinationBuildingId];
  if (checkTarget && (!target || target.state !== BuildingState.InUse)) setDead(walker);
}

/**
 * Updates one dock pusher for one tick (native WalkerDockPusherActionLive).
 * @param {Object} state city state with buildings, walkers, grids and tradeHooks
 * @param {Object} walker pusher walker record (buildingId is its dock)
 * @returns {void}
 */
export function updateDockPusher(state, walker) {
  walker.animationFrame = ((walker.animationFrame ?? 0) + 1) % PUSHER_FRAMES;
  walker.waitTicks ??= 0;
  walker.isGhost = 0;
  walker.cartImageId = 0;
  const dock = state.buildings?.[walker.buildingId];
  if (!dock || dock.state !== BuildingState.InUse || !isDock(dock)) {
    setDead(walker);
    return;
  }
  if (dock.dockBusyTicks) dock.dockBusyTicks -= 1;
  const ship = dock.boatWalkerId ? state.walkers[dock.boatWalkerId] : null;
  if (dock.boatWalkerId && (!ship || ship.state !== WalkerState.Alive || ship.actionState === TradeShipAction.leaving)) {
    dock.boatWalkerId = 0;
  }
  switch (walker.actionState) {
    case DockerAction.idle:
      walker.resourceId = 0;
      if (!dock.boatWalkerId) {
        setDead(walker);
        break;
      }
      if (!chooseImport(state, walker, ship)) chooseExport(state, walker, ship);
      break;
    case DockerAction.waitingToUnload:
      dock.dockBusyTicks = DOCK_BUSY_TICKS;
      if (++walker.waitTicks >= UNLOAD_WAIT_TICKS) {
        walker.actionState = DockerAction.toImportYard;
        walker.waitTicks = 0;
      }
      break;
    case DockerAction.waitingToLoad:
      dock.dockBusyTicks = DOCK_BUSY_TICKS;
      if (++walker.waitTicks >= LOAD_WAIT_TICKS) {
        walker.actionState = DockerAction.idle;
        walker.waitTicks = 0;
      }
      break;
    case DockerAction.toImportYard:
      walkTo(state, walker, DockerAction.unloadingAtYard, true);
      break;
    case DockerAction.toExportYard:
      walkTo(state, walker, DockerAction.loadingAtYard, true);
      break;
    case DockerAction.toShip:
      walkTo(state, walker, DockerAction.waitingToLoad, false);
      if (walker.actionState === DockerAction.waitingToLoad && ship) {
        ship.tradeResource = walker.tradeResource;
        ship.loadedAtDock = 1;
        walker.tradeResource = 0;
      }
      break;
    case DockerAction.returning:
      walkTo(state, walker, DockerAction.idle, false);
      break;
    case DockerAction.unloadingAtYard:
      unloadAtYard(state, walker, dock, ship);
      break;
    case DockerAction.loadingAtYard:
      loadAtYard(state, walker, dock, ship);
      break;
    default:
      walker.actionState = DockerAction.idle;
      break;
  }
}

/**
 * Unloads the carried ship import into the yard after the work ticks (native PusherUnloadAtYard): the yard buys the
 * load, the ship's import is cleared and the pusher then chooses an export; a refused load sends it back.
 * @param {Object} state city state with tradeHooks
 * @param {Object} walker pusher walker record
 * @param {Object} dock dock building record
 * @param {Object|null} ship docked ship walker record
 * @returns {void}
 */
function unloadAtYard(state, walker, dock, ship) {
  if (++walker.waitTicks <= YARD_WORK_TICKS) return;
  const hooks = state.tradeHooks;
  walker.tradeResource = walker.resourceId;
  const sold = hooks && walker.destinationBuildingId ? hooks.tradeImport(state, walker, walker.destinationBuildingId) : 0;
  walker.waitTicks = 0;
  if (sold && ship) {
    ship.tradeResource = 0;
    hooks.recordSold(state, walker, sold);
    walker.resourceId = 0;
    returnToDock(state, walker, dock);
    if (!chooseExport(state, walker, ship)) returnToDock(state, walker, dock);
    return;
  }
  walker.tradeResource = 0;
  returnToDock(state, walker, dock);
}

/**
 * Loads a load from the yard after the work ticks (native PusherLoadAtYard): the yard gives one load to the pusher,
 * which carries it to the ship; a yard with no whole load sends the pusher to another export.
 * @param {Object} state city state with tradeHooks
 * @param {Object} walker pusher walker record
 * @param {Object} dock dock building record
 * @param {Object|null} ship docked ship walker record
 * @returns {void}
 */
function loadAtYard(state, walker, dock, ship) {
  if (++walker.waitTicks <= YARD_WORK_TICKS) return;
  const hooks = state.tradeHooks;
  walker.waitTicks = 0;
  const bought = hooks && walker.destinationBuildingId ? hooks.tradeExport(state, walker, walker.destinationBuildingId) : 0;
  if (bought && ship) {
    walker.tradeResource = bought;
    walker.actionState = DockerAction.toShip;
    setRoute(walker, dock.x, dock.y, state.gridStart);
    hooks.recordBought(state, walker, bought);
    return;
  }
  returnToDock(state, walker, dock);
}

/**
 * Spawns a dock pusher at a dock (native dock worker spawn). The pusher starts idle at the dock.
 * @param {Object} state city state with walkers and buildings
 * @param {number} dockId dock building id
 * @returns {number} the new walker id, or 0 when the walker table is full or the dock is unknown
 */
export function spawnDockPusher(state, dockId) {
  const dock = state.buildings?.[dockId];
  if (!dock) return 0;
  const walkerId = createWalkerRecord(state, {
    type: DOCK_PUSHER_TYPE,
    x: dock.x,
    y: dock.y,
    direction: 0,
    owner: dock.player ?? 0,
    maxRoamLength: 0,
  });
  if (walkerId === 0) return 0;
  const walker = state.walkers[walkerId];
  walker.actionState = DockerAction.idle;
  walker.buildingId = dockId;
  dock.dockPusherId = walkerId;
  return walkerId;
}

/**
 * Returns the live pusher of a dock, spawning one when none is working there.
 * @param {Object} state city state
 * @param {number} dockId dock building id
 * @returns {number} the walker id of the dock pusher, or 0 when none could be spawned
 */
export function ensureDockPusher(state, dockId) {
  const dock = state.buildings?.[dockId];
  if (!dock) return 0;
  const current = state.walkers?.[dock.dockPusherId];
  if (current && current.state === WalkerState.Alive && current.buildingId === dockId) return dock.dockPusherId;
  return spawnDockPusher(state, dockId);
}

/**
 * Update function per dock pusher type id. The walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const DOCK_PUSHER_UPDATES = Object.freeze({
  [DOCK_PUSHER_TYPE]: updateDockPusher,
});
