/**
 * Dock pushers: the dock workers that carry the goods of a trade ship between the dock and the storage yards. A dock
 * keeps up to three pushers by its workers (spawnDockPushers). An idle pusher asks the docked ship for work: first an
 * import (a yard that takes a load of the goods the player imports, importDestination), else an export (a yard that holds
 * a load the ship's city buys, exportDestination). The import is unloaded at the yard (shipBuyIntoYard) and the export
 * is loaded there (shipSellFromYard) and walked to the ship; the pusher then returns to the dock. The pushers of a dock
 * take turns at the dock tile through the dock's farmProgress slot while they wait. WALKER_UPDATES maps the walker type
 * id to its update; the yard trade is in tradeYards.js.
 *
 * Original owners: game/walker/TraderLive.c (WalkerDockPusherActionLive, PusherUnloadAtYard, PusherLoadAtYard,
 * PusherWaitUnload, PusherWaitLoad, PusherTargetCheck, PusherReturn), game/walker/FishingTradeLive.c
 * (FishingTradeSelectDestination, the import destination), game/walker/FishingLive.c (FishingSelectDestination, the
 * export destination), game/building/WalkerGenerationLive.c (DockSlots) and game/walker/WalkerActionIds.h (DockerAction).
 *
 * The pusher is drawn only with its cart (native CartImageLive, the Docker branch); the fighting, dying and ferry
 * states run the shared melee, corpse wait and ferry queue steps. A pusher that reaches the yard after its ship
 * has gone still trades, as in the original: with the empty walker record 0 as the ship and empire city 0 as its city.
 */
import { WalkerState, BuildingState } from "../cityState.js";
import { BuildingType } from "../buildMenu.js";
import { createWalkerRecord, roadAccessChecked, laborShare, spawnedRecord } from "../walkerSpawn.js";
import { WalkerDirection, isRoadTile } from "../walkers.js";
import { mapTileGridIndex } from "../../render/cityGeometry.js";
import { routeStep, setDead } from "./common.js";
import { TradeShipAction, TRADE_SHIP_TYPE } from "./tradeShips.js";
import { traderRecordOf } from "../traderRecords.js";
import { cartSpriteGroup, STONE_RESOURCES, MIGRANT_CORPSE_OFFSETS, CART_OFFSETS, walkerImageFacing } from "../walkerImages.js";
import { corpseWaitTick, meleeTick } from "../military/combat.js";
import { TerrainUsage } from "../routeSearch.js";
import {
  SHIP_LOAD_LIMIT, exportYardSearch, importYardSearch, shipBuyIntoYard, shipSellFromYard,
} from "../tradeYards.js";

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

/** Shared walker motion states (WalkerMotionIds.h dying, fighting, on a ferry and waiting for a ferry). */
const DYING = 4;
const FIGHTING = 5;
const ON_FERRY = 6;
const WAITING_FOR_FERRY = 7;
/** Corpse image group of the dock worker (TraderLive.c DockCorpseGroup). */
const DOCK_PUSHER_CORPSE_GROUP = 166;
/** Ticks between two ferry queue checks of a waiting pusher. */
const FERRY_WAIT_TICKS = 100;
/** Image groups of the empty cart and of the empty stone cart (CartImageLive default and special images). */
const EMPTY_CART_GROUP = 116;
const EMPTY_STONE_CART_GROUP = 145;
/** Cart offset of each image facing (native warehouseCartOffsets: x and y). */

/** Image group of the dock worker (TraderLive.c DockGroup 165, ported in walkerImages.js). */
export const DOCK_PUSHER_IMAGE_GROUP = 165;
/** Animation frames of the pusher (TraderLive.c: the frame wraps at 12). */
const PUSHER_FRAMES = 12;
/** Ticks the pusher waits at the dock before it unloads (80) and loads (20, with the 80 tick slot wait of the load). */
const UNLOAD_WAIT_TICKS = 80;
const LOAD_WAIT_TICKS = 20;
const LOAD_SLOT_TICKS = 80;
/** Ticks the pusher works at a yard before the trade (native: more than 10). */
const YARD_WORK_TICKS = 10;
/** Ticks the dock stays busy while a pusher waits at it (native dockBusyTicks 120). */
const DOCK_BUSY_TICKS = 120;
/** Pusher slots of a dock (native dockWalkerIds). */
const DOCK_SLOTS = 3;
/** Laborer share at which a dock keeps one, two and three pushers (WalkerGenerationLive.c DockSlots). */
const SHARE_TWO_PUSHERS = 50;
const SHARE_THREE_PUSHERS = 75;
/** Houses covered limit of the dock's road access check (native HasRoadAccess limit 50). */
const ROAD_ACCESS_LIMIT = 50;
/** Facing of a new pusher (native Spawn direction 4). */
const SPAWN_DIRECTION = 4;
/** Imports a ship's trader record may count before the ship takes no more (native secondTraderId 12). */
const SHIP_IMPORT_RECORD_LIMIT = 12;
/** Goods balance a ship loses at each import destination (native 4). */
const IMPORT_BALANCE_STEP = 4;
/** Problem flag of a building no house is served by (WalkerGenerationLive.c Warning). */
const PROBLEM_NO_COVERAGE = 2;

/**
 * Tells whether a pusher keeps its home building (the type test of native WalkerDockPusherActionLive): a dock of
 * either kind, or a fishing wharf, which the native test also lets through.
 * @param {{buildingType: number}} building building record
 * @returns {boolean} true for a building a pusher stays with
 */
function isPusherHome(building) {
  return building.buildingType === BuildingType.Dock || building.buildingType === BuildingType.FishingWharf
    || building.buildingType === BuildingType.DockUp;
}

/**
 * Tells whether a building is a storage yard (native StorageYard and StorageYardUp).
 * @param {{buildingType: number}} building building record
 * @returns {boolean} true for a yard
 */
function isYardType(building) {
  return building.buildingType === BuildingType.StorageYard || building.buildingType === BuildingType.StorageYardUp;
}

/**
 * Sets the route of a pusher to a tile.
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
 * Chooses the yard for the docked ship's import (native FishingTradeSelectDestination): the ship must be docked with
 * import balance left and fewer than twelve sales on its trader record; the yard comes from the import yard search at the
 * pusher's tile. The pusher then waits to unload with the player's import resource.
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @param {Object} dock dock building record
 * @returns {boolean} true when the pusher has an import destination
 */
function importDestination(state, walker, dock) {
  const ship = dock.boatWalkerId ? state.walkers[dock.boatWalkerId] : null;
  if (!ship || ship.actionState !== TradeShipAction.docked || (ship.shipImportBalance | 0) <= 0) return false;
  if ((traderRecordOf(state, ship)?.soldCount ?? 0) >= SHIP_IMPORT_RECORD_LIMIT) return false;
  const found = importYardSearch(state, walker.x, walker.y, ship.tradeCityId ?? 0, dock.distanceFromEntry ?? 0,
    dock.roadNetworkId ?? 0);
  if (!found) return false;
  walker.entertainmentBuildingId = found.yard;
  walker.waitTicks = 0;
  ship.shipImportBalance = (((ship.shipImportBalance | 0) - IMPORT_BALANCE_STEP) << 16) >> 16;
  walker.actionState = DockerAction.waitingToUnload;
  setRoute(walker, found.x, found.y, state.gridStart);
  walker.resourceId = state.city.tradeImportResource;
  return true;
}

/**
 * Chooses the yard for the docked ship's export (native FishingSelectDestination): the ship must be docked with fewer
 * than twelve loads held; the yard comes from the export yard search at the pusher's tile. The pusher walks to the yard
 * with the player's export resource.
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @param {Object} dock dock building record
 * @returns {boolean} true when the pusher has an export destination
 */
function exportDestination(state, walker, dock) {
  const ship = dock.boatWalkerId ? state.walkers[dock.boatWalkerId] : null;
  if (!ship || ship.actionState !== TradeShipAction.docked || (ship.tradeLoadsHeld ?? 0) >= SHIP_LOAD_LIMIT) return false;
  const found = exportYardSearch(state, walker.x, walker.y, ship.tradeCityId ?? 0, dock.distanceFromEntry ?? 0,
    dock.roadNetworkId ?? 0);
  if (!found) return false;
  walker.entertainmentBuildingId = found.yard;
  walker.actionState = DockerAction.toExportYard;
  walker.waitTicks = 0;
  setRoute(walker, found.x, found.y, state.gridStart);
  walker.resourceId = state.city.tradeExportResource;
  return true;
}

/**
 * Sends the pusher back to where it was created (native PusherReturn).
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @returns {void}
 */
function returnToSource(state, walker) {
  walker.actionState = DockerAction.returning;
  walker.waitTicks = 0;
  setRoute(walker, walker.sourceX, walker.sourceY, state.gridStart);
}

/**
 * Sets the cart picture of a pusher (native WalkerCartImageLive, Docker branch): a pusher on its way to an export yard or
 * loading there (also while it waits for a ferry in those states) pushes the empty cart; any other pusher pushes the
 * first picture of its resource's cart.
 * @param {Object} walker pusher walker record (cartImage and cartImageId are set)
 * @returns {void}
 */
function setCartImage(walker) {
  const resource = walker.resourceId ?? 0;
  const state = walker.actionState;
  const before = walker.actionStateBeforeWait;
  const empty = state === DockerAction.loadingAtYard || state === DockerAction.toExportYard
    || (state === WAITING_FOR_FERRY && (before === DockerAction.loadingAtYard || before === DockerAction.toExportYard));
  if (empty) {
    const stone = STONE_RESOURCES.includes(resource)
      || (resource === 0 && STONE_RESOURCES.includes(walker.carrierStockIndex ?? 0));
    walker.cartImage = { group: stone ? EMPTY_STONE_CART_GROUP : EMPTY_CART_GROUP, offset: 0 };
  } else {
    walker.cartImage = { group: cartSpriteGroup(resource), offset: 0 };
  }
  walker.cartImageId = 1;
}

/**
 * Walks the pusher one tick and handles the route end (native PusherMoved and the route end of each walking state): an
 * arrival sets the arrival action, a lost route kills the pusher.
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @param {number} arrivedAction action state on arrival
 * @returns {void}
 */
function walkTo(state, walker, arrivedAction) {
  setCartImage(walker);
  const direction = routeStep(state, walker);
  if (direction === WalkerDirection.arrived) walker.actionState = arrivedAction;
  else if (direction === WalkerDirection.reroute) state.cargoHooks?.detachSlot?.(state, walker);
  else if (direction === WalkerDirection.lost) setDead(walker);
}

/**
 * Kills the pusher when its yard is no longer in use (native PusherTargetCheck).
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @returns {void}
 */
function checkTarget(state, walker) {
  const target = state.buildings[walker.entertainmentBuildingId];
  if (!target || target.state !== BuildingState.InUse) setDead(walker);
}

/**
 * Waits at the dock to unload (native PusherWaitUnload): the pusher takes the dock's turn slot (farmProgress) when it is
 * free, works 80 ticks with the dock busy and then walks to the import yard. A pusher that does not hold the slot frees
 * it when no other pusher of the dock is waiting on it.
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @param {Object} dock dock building record
 * @returns {void}
 */
function waitUnload(state, walker, dock) {
  walker.cartImageId = 0;
  walker.animationFrame = 0;
  if ((dock.farmProgress | 0) <= 0) {
    dock.farmProgress = walker.id;
    walker.waitTicks = 0;
  }
  if (dock.farmProgress === walker.id) {
    walker.waitTicks += 1;
    dock.dockBusyTicks = DOCK_BUSY_TICKS;
    if (walker.waitTicks < UNLOAD_WAIT_TICKS) return;
    walker.actionState = DockerAction.toImportYard;
    walker.waitTicks = 0;
    setCartImage(walker);
    dock.farmProgress = 0;
    return;
  }
  let found = 0;
  for (let slot = 0; slot < DOCK_SLOTS; slot += 1) {
    const otherId = dock.dockWalkerIds?.[slot] ?? 0;
    const other = otherId ? state.walkers[otherId] : null;
    if (!other) continue;
    if (other.state === WalkerState.Alive
      && (other.actionState === DockerAction.waitingToUnload || other.actionState === DockerAction.waitingToLoad)
      && dock.farmProgress === other.id) found = 1;
  }
  if (found !== 1) dock.farmProgress = 0;
}

/**
 * Waits at the dock after bringing an export (native PusherWaitLoad): the pusher takes the dock's turn slot, works with
 * the dock busy and goes idle after 80 ticks while it holds the slot; the wait also ends after 20 ticks of its own count.
 * @param {Object} walker pusher walker record
 * @param {Object} dock dock building record
 * @returns {void}
 */
function waitLoad(walker, dock) {
  setCartImage(walker);
  if ((dock.farmProgress | 0) <= 0) {
    dock.farmProgress = walker.id;
    walker.waitTicks = 0;
  }
  if (dock.farmProgress === walker.id) {
    dock.dockBusyTicks = DOCK_BUSY_TICKS;
    walker.waitTicks += 1;
    if (walker.waitTicks >= LOAD_SLOT_TICKS) {
      walker.actionState = DockerAction.idle;
      walker.waitTicks = 0;
      walker.imageId = 0;
      walker.cartImageId = 0;
      dock.farmProgress = 0;
    }
  }
  walker.waitTicks += 1;
  if (walker.waitTicks >= LOAD_WAIT_TICKS) {
    walker.actionState = DockerAction.idle;
    walker.waitTicks = 0;
  }
  walker.animationFrame = 0;
}

/**
 * Empire city of the ship at a dock (native PusherShipCity).
 * @param {Object} dock dock building record
 * @param {Object} ship ship walker record, record 0 without a ship
 * @returns {number} the city id, 0 without a ship
 */
function shipCityOf(dock, ship) {
  return dock.boatWalkerId ? ship.tradeCityId ?? 0 : 0;
}

/**
 * Unloads the import at the yard after the work ticks (native PusherUnloadAtYard): a yard that takes the load sends the
 * pusher back at once and the pusher looks for an export; any other yard just sends it back.
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @param {Object} dock dock building record
 * @returns {void}
 */
function unloadAtYard(state, walker, dock) {
  setCartImage(walker);
  walker.waitTicks += 1;
  if (walker.waitTicks > YARD_WORK_TICKS) {
    const ship = state.walkers[dock.boatWalkerId ?? 0];
    const yard = state.buildings[walker.entertainmentBuildingId];
    if (ship && yard && isYardType(yard)
      && shipBuyIntoYard(state, walker.entertainmentBuildingId, walker.resourceId, shipCityOf(dock, ship), ship)) {
      returnToSource(state, walker);
      walker.resourceId = 0;
      exportDestination(state, walker, dock);
    } else {
      returnToSource(state, walker);
    }
    walker.waitTicks = 0;
  }
  walker.animationFrame = 0;
}

/**
 * Loads the export at the yard after the work ticks (native PusherLoadAtYard): a yard that gives a load sends the pusher
 * to the ship; otherwise the pusher looks for another export yard and returns when it finds none.
 * @param {Object} state city state
 * @param {Object} walker pusher walker record
 * @param {Object} dock dock building record
 * @returns {void}
 */
function loadAtYard(state, walker, dock) {
  setCartImage(walker);
  const ship = state.walkers[dock.boatWalkerId ?? 0];
  walker.waitTicks += 1;
  if (walker.waitTicks > YARD_WORK_TICKS) {
    returnToSource(state, walker);
    walker.waitTicks = 0;
    if (ship && shipSellFromYard(state, walker.entertainmentBuildingId, walker.resourceId, shipCityOf(dock, ship), ship)) {
      walker.actionState = DockerAction.toShip;
    } else {
      exportDestination(state, walker, dock);
    }
  }
  walker.animationFrame = 0;
}

/**
 * Updates one dock pusher for one tick (native WalkerDockPusherActionLive).
 * @param {Object} state city state with buildings, walkers, grids, city and empire
 * @param {Object} walker pusher walker record (buildingId is its dock)
 * @returns {void}
 */
export function updateDockPusher(state, walker) {
  walker.animationFrame = (walker.animationFrame ?? 0) + 1;
  if (walker.animationFrame >= PUSHER_FRAMES) walker.animationFrame = 0;
  walker.waitTicks ??= 0;
  walker.isGhost = 0;
  walker.cartImageId = 0;
  const dock = state.buildings?.[walker.buildingId];
  // The native marks the pusher dead and still runs the tick.
  if (!dock || dock.state !== BuildingState.InUse || !isPusherHome(dock)) setDead(walker);
  if (!dock) return;
  if (dock.dockBusyTicks) dock.dockBusyTicks -= 1;
  if (dock.boatWalkerId) {
    const ship = state.walkers[dock.boatWalkerId];
    if (!ship || ship.state !== WalkerState.Alive || ship.type !== TRADE_SHIP_TYPE
      || ship.actionState === TradeShipAction.leaving) dock.boatWalkerId = 0;
  }
  walker.terrainUsage = TerrainUsage.roads;
  switch (walker.actionState) {
    case FIGHTING:
      (state.walkerHooks?.melee ?? meleeTick)(state, walker);
      break;
    case DYING:
      (state.walkerHooks?.corpseTick ?? corpseWaitTick)(state, walker);
      break;
    case DockerAction.idle:
      walker.resourceId = 0;
      if (!importDestination(state, walker, dock)) exportDestination(state, walker, dock);
      walker.animationFrame = 0;
      if (!isRoadTile(state.grids, walker.gridOffset)) setDead(walker);
      break;
    case DockerAction.waitingToUnload:
      waitUnload(state, walker, dock);
      break;
    case DockerAction.waitingToLoad:
      waitLoad(walker, dock);
      break;
    case DockerAction.toImportYard:
      walkTo(state, walker, DockerAction.unloadingAtYard);
      checkTarget(state, walker);
      break;
    case DockerAction.toExportYard:
      walkTo(state, walker, DockerAction.loadingAtYard);
      checkTarget(state, walker);
      break;
    case DockerAction.toShip:
      walkTo(state, walker, DockerAction.waitingToLoad);
      if (walker.actionState === DockerAction.waitingToLoad) walker.waitTicks = 0;
      checkTarget(state, walker);
      break;
    case DockerAction.unloadingAtYard:
      unloadAtYard(state, walker, dock);
      break;
    case DockerAction.loadingAtYard:
      loadAtYard(state, walker, dock);
      break;
    case DockerAction.returning:
      walkTo(state, walker, DockerAction.idle);
      break;
    case WAITING_FOR_FERRY:
      walker.animationFrame = 0;
      setCartImage(walker);
      walker.waitTicks += 1;
      if (walker.waitTicks > FERRY_WAIT_TICKS) {
        walker.waitTicks = 0;
        if (!state.cargoHooks?.queuedForFerry?.(state, walker)) walker.actionState = DockerAction.idle;
      }
      break;
    case ON_FERRY:
      walker.cartImageId = 0;
      break;
    default:
      walker.actionState = DockerAction.idle;
      break;
  }
  setPusherImage(state, walker);
}

/**
 * Sets the pusher's picture after the tick (the image tail of WalkerDockPusherActionLive): a dying pusher shows its
 * corpse, any other one its walk frame; the pusher is drawn only with
 * its cart, whose picture takes the facing and whose stone load sits on the far side.
 * @param {Object} state city state with the orientation
 * @param {Object} walker pusher walker record
 * @returns {void}
 */
function setPusherImage(state, walker) {
  const direction = walker.direction ?? 0;
  const facing = direction < 8 ? direction : (walker.previousDirection ?? 0);
  const dir = walkerImageFacing(facing, state.orientation ?? 0);
  if (walker.actionState === DYING) {
    walker.imageGroup = DOCK_PUSHER_CORPSE_GROUP;
    walker.imageOffset = MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2) & 63];
    walker.cartImageId = 0;
  } else if (walker.actionState !== ON_FERRY) {
    walker.imageGroup = DOCK_PUSHER_IMAGE_GROUP;
    walker.imageOffset = walker.animationFrame * 8 + dir;
  }
  if (!walker.cartImageId) {
    walker.imageId = 0;
    return;
  }
  walker.imageId = 1;
  walker.cartImage = { group: walker.cartImage.group, offset: walker.cartImage.offset + dir };
  let index = dir;
  if (STONE_RESOURCES.includes(walker.resourceId ?? 0)) index = (index + 4) % 8;
  [walker.cartOffsetX, walker.cartOffsetY] = CART_OFFSETS[index];
}

/**
 * Keeps the pushers of a dock (native DockSlots): the dock needs road access; its laborer share sets how many pushers it
 * keeps (none below one percent, one below 50, two below 75, else three). Slots of pushers that are gone or serve another
 * building are cleared; a surplus pusher (the last slot) is removed and a missing one is created idle on the road tile.
 * @param {Object} state city state with buildings, walkers, grids and laborConfig
 * @param {Object} dock dock building record (dockWalkerIds holds the three slots)
 * @returns {void}
 */
export function spawnDockPushers(state, dock) {
  if ((dock.housesCovered ?? 0) <= 0) dock.problemFlag = PROBLEM_NO_COVERAGE;
  const road = roadAccessChecked(state, dock, ROAD_ACCESS_LIMIT);
  if (!road) return;
  dock.dockWalkerIds ??= new Array(DOCK_SLOTS).fill(0);
  const share = laborShare(state, dock);
  const want = share <= 0 ? 0 : share < SHARE_TWO_PUSHERS ? 1 : share < SHARE_THREE_PUSHERS ? 2 : DOCK_SLOTS;
  let count = 0;
  for (let slot = 0; slot < DOCK_SLOTS; slot += 1) {
    const id = dock.dockWalkerIds[slot];
    if (!id) continue;
    const pusher = state.walkers[id];
    if (pusher && pusher.type === DOCK_PUSHER_TYPE && pusher.buildingId === dock.id) count += 1;
    else dock.dockWalkerIds[slot] = 0;
  }
  if (count > want) {
    for (let slot = DOCK_SLOTS - 1; slot >= 0; slot -= 1) {
      if (!dock.dockWalkerIds[slot]) continue;
      state.walkers[dock.dockWalkerIds[slot]].state = WalkerState.Dead;
      break;
    }
    return;
  }
  if (count === want) return;
  const walkerId = createWalkerRecord(state, {
    type: DOCK_PUSHER_TYPE, x: road.x, y: road.y, direction: SPAWN_DIRECTION, owner: dock.player ?? 0, maxRoamLength: 0,
  });
  const pusher = spawnedRecord(state, walkerId);
  pusher.actionState = DockerAction.idle;
  pusher.buildingId = dock.id;
  for (let slot = 0; slot < DOCK_SLOTS; slot += 1) {
    if (!dock.dockWalkerIds[slot]) {
      dock.dockWalkerIds[slot] = walkerId;
      break;
    }
  }
}

/**
 * Update function per dock pusher type id. The walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const DOCK_PUSHER_UPDATES = Object.freeze({
  [DOCK_PUSHER_TYPE]: updateDockPusher,
});
