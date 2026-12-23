/**
 * Trade ships of the sea routes: a ship spawns at the river entry, waits for a dock, sails to it, trades its goods
 * at the dock, and leaves by the river exit. WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/TraderLive.c (WalkerTradeShipActionLive, ShipWait, ShipWaiting, ShipToDock,
 * ShipDocked, ShipExit, ShipRequeue, ShipImage), game/walker/WalkerActionIds.h (TradeShipAction), game/commerce/
 * TraderSpawn.c (the sea branch of the spawn, see tradeSpawn.js).
 *
 * The dock a ship claims, the tile where it waits and the dock's list slot come from dockClaim.js; the ship sails at its
 * type speed on the water route of its walker (the move callback of the native ship is the walker speed schedule).
 * The tests of the docked ship are TradeShipAssignmentInvalid and TradeShipCanLeaveDock (shipRouting.js).
 * Goods are exchanged by the pushers of the dock (walkerTypes/dockPushers.js), which the dock spawns by its workers
 * (WalkerGenerationLive DockSlots, dock.dockWalkerIds) and which work on the ship while it is docked (its
 * shipImportBalance, tradeLoadsHeld and trader record).
 */
import { sweepHasPassed, sweepOfState } from "../mapSweep.js";
import { BuildingState } from "../cityState.js";
import { MessageId, publish } from "../cityMessages.js";
import { claimDockPosition, dockRegistryIndex, findDockWaitingPosition, DOCK_SLOTS } from "../dockClaim.js";
import { waterTileNextTo } from "../ferryLanding.js";
import { ensureTileChain } from "../tileChain.js";
import { corpseWaitTick, meleeTick } from "../military/combat.js";
import { tradeShipAssignmentInvalid, tradeShipCanLeaveDock } from "../shipRouting.js";
import { WalkerDirection, removeHeldRoute } from "../walkers.js";
import { setDead, setImage, imageFacing, moveWalker } from "./common.js";

/** Walker type id of the trade ship (game/walker/WalkerTypeIds.h TradeShip). */
export const TRADE_SHIP_TYPE = 20;

/** Trade ship action states (game/walker/WalkerActionIds.h TradeShipAction). */
export const TradeShipAction = Object.freeze({
  waiting: 8,
  toDock: 9,
  docked: 10,
  toWaitingPoint: 11,
  atWaitingPoint: 12,
  leaving: 13,
});

/** Image groups of the ship (TraderLive.c: ShipMoveGroup 162, ShipCorpseGroup 163, ShipIdleGroup 164 and so on). */
export const TRADE_SHIP_IMAGES = Object.freeze({
  move: 162,
  corpse: 163,
  idle: 164,
  sweptMove: 708,
  sweptCorpse: 709,
  sweptIdle: 710,
  sunk: 588,
});

/** Motion states of a dying and a fighting walker (WalkerMotionIds.h). */
const DYING = 4;
const FIGHTING = 5;
/** Animation frames of the sail (TraderLive.c ShipFrames 12). */
const SHIP_FRAMES = 12;
/** Ticks before a waiting ship looks for a dock (ShipWait: more than 20) and a waiting-point ship retries (ShipWaiting: 40). */
const WAIT_TICKS = 20;
const WAITING_POINT_TICKS = 40;
/** Corpse frames before the wreck (TraderLive.c: waitTicks below 33) and wreck frames (23). */
const CORPSE_FRAMES = 33;
const WRECK_FRAMES = 23;
/** Ticks a ship waits at the river entry before it spawns the first time (TraderSpawn.c waitTicks 10). */
export const SHIP_SPAWN_WAIT = 10;
/** Ship cargo balance at spawn (TraderSpawn.c shipImportBalance 12). */
export const SHIP_IMPORT_BALANCE = 12;

/**
 * Moves a ship one tick at its type speed on its water route (native ShipMoved).
 * @param {Object} state city state with grids and figureSpeeds
 * @param {Object} walker ship walker record
 * @returns {void}
 */
function moveShip(state, walker) {
  moveWalker(state, walker, 1);
  walker.heightAdjustedTicks = 0;
}

/**
 * Ends a route that did not arrive (native ShipRouteEnd): a refused step drops the route, a lost ship is removed.
 * @param {Object} walker ship walker record
 * @returns {void}
 */
function routeEnd(walker) {
  if (walker.direction === WalkerDirection.reroute) removeHeldRoute(walker);
  else if (walker.direction === WalkerDirection.lost) setDead(walker);
}

/**
 * Sends a ship out of the river exit (native ShipExit).
 * @param {Object} state city state with the river exit (city.riverExitX, city.riverExitY)
 * @param {Object} walker ship walker record
 * @returns {void}
 */
function leave(state, walker) {
  walker.actionState = TradeShipAction.leaving;
  walker.waitTicks = 0;
  walker.destinationX = state.city?.riverExitX ?? walker.x;
  walker.destinationY = state.city?.riverExitY ?? walker.y;
}

/**
 * Claims a dock for a ship and sends it to the water tile beside the dock (native ShipClaimDock).
 * @param {Object} state city state with buildings and grids
 * @param {Object} walker ship walker record
 * @returns {boolean} true when the ship now sails to a dock
 */
function claimDock(state, walker) {
  const claim = claimDockPosition(state, walker);
  if (!claim) return false;
  const dock = state.buildings[claim.dock];
  // Without a water tile beside the dock the result cells keep the tile of the claim.
  const point = waterTileNextTo(state.grids, dock.x, dock.y, dock.size) ?? claim;
  walker.entertainmentBuildingId = claim.dock;
  walker.actionState = TradeShipAction.toDock;
  walker.destinationX = point.x;
  walker.destinationY = point.y;
  return true;
}

/**
 * Sends a ship to a tile where it waits for a dock (native waitingPosition branch of ShipWait and ShipWaiting).
 * @param {Object} state city state
 * @param {Object} walker ship walker record
 * @returns {boolean} true when the ship sails to a waiting tile
 */
function toWaitingPoint(state, walker) {
  const point = findDockWaitingPosition(state, walker);
  if (!point) return false;
  walker.actionState = TradeShipAction.toWaitingPoint;
  walker.destinationX = point.x;
  walker.destinationY = point.y;
  return true;
}

/**
 * Queues a ship for the docks after its dock in the list (native ShipRequeue); past the last slot the ship leaves.
 * @param {Object} state city state
 * @param {Object} walker ship walker record
 * @param {number} dockId dock building id
 * @returns {boolean} true when the ship leaves
 */
function requeue(state, walker, dockId) {
  walker.carrierStockIndex = (dockRegistryIndex(state, dockId) + 1) & 255;
  if (walker.carrierStockIndex < DOCK_SLOTS) {
    walker.actionState = TradeShipAction.waiting;
    walker.waitTicks = 0;
    return false;
  }
  leave(state, walker);
  return true;
}

/**
 * Sails a ship to its dock (native ShipToDock). A ship that finds no way is removed, and the blocked ship message is
 * posted once until a ship docks again. A ship whose dock is gone queues for the next one.
 * @param {Object} state city state with buildings, cityMessages and blockedShipMessages
 * @param {Object} walker ship walker record
 * @returns {void}
 */
function sailToDock(state, walker) {
  moveShip(state, walker);
  if (walker.direction === WalkerDirection.arrived) walker.actionState = TradeShipAction.docked;
  else if (walker.direction === WalkerDirection.reroute) removeHeldRoute(walker);
  else if (walker.direction === WalkerDirection.lost) {
    setDead(walker);
    if ((state.blockedShipMessages ?? 0) === 0) {
      state.eventPopup = 1;
      if (state.cityMessages) publish(state, MessageId.BlockedShip);
      state.blockedShipMessages = 1;
    }
  }
  const dockId = walker.entertainmentBuildingId;
  if (state.buildings[dockId]?.state !== BuildingState.InUse) requeue(state, walker, dockId);
}

/**
 * Runs the docked state of a ship (native ShipDocked): a ship whose dock is no longer valid queues again or leaves; a
 * ship that may cast off clears the dock's work counters and queues again; the ship then faces away from the shore as the
 * dock's orientation says (0 right, 1 bottom, 2 left, else top).
 * @param {Object} state city state with buildings
 * @param {Object} walker ship walker record
 * @returns {void}
 */
function dockedShip(state, walker) {
  const dockId = walker.entertainmentBuildingId;
  const dock = state.buildings?.[dockId];
  if (tradeShipAssignmentInvalid(state, walker)) {
    walker.dockWaitTicks = 0;
    if (requeue(state, walker, dockId) && dock) dock.boatWalkerId = 0;
  } else if (tradeShipCanLeaveDock(state, walker)) {
    dock.farmProgress = 0;
    dock.dockBusyTicks = 0;
    walker.dockWaitTicks = 0;
    if (requeue(state, walker, dockId)) dock.boatWalkerId = 0;
  }
  const orientation = dock?.industryOrientation ?? 3;
  walker.direction = orientation === 0 ? WalkerDirection.right : orientation === 1 ? WalkerDirection.bottom
    : orientation === 2 ? WalkerDirection.left : WalkerDirection.top;
  state.blockedShipMessages = 0;
  walker.animationFrame = 0;
}

/**
 * Whether the river of blood has passed a ship (native FerrySwept of the host: MapSweepHasPassed on the ship's column).
 * The swept hook of state.shipHooks replaces the test.
 * @param {Object} state city state with the sweep counters
 * @param {Object} walker the ship
 * @returns {boolean} true when the sweep has passed the ship
 */
export function shipSwept(state, walker) {
  if (state.shipHooks?.swept) return !!state.shipHooks.swept(state, walker.x, walker.y);
  return sweepHasPassed(sweepOfState(state), walker.x);
}

/**
 * Sets the ship's image: the sail, the idle hull or the sinking frames, with the swept groups when a sweep passed
 * (native ShipImage; the facing is the walker's direction after the city orientation).
 * @param {Object} state city state with the optional orientation and shipHooks
 * @param {Object} walker ship walker record
 * @param {boolean} moving true while the ship sails
 * @returns {void}
 */
function shipImage(state, walker, moving) {
  const facing = imageFacing(walker, state);
  if (walker.actionState === DYING) {
    if (walker.waitTicks < CORPSE_FRAMES) {
      const swept = shipSwept(state, walker) ? 1 : 0;
      setImage(walker, swept ? TRADE_SHIP_IMAGES.sweptCorpse : TRADE_SHIP_IMAGES.corpse,
        Math.floor(walker.waitTicks / 3) + Math.trunc(facing / 8));
    } else {
      setImage(walker, TRADE_SHIP_IMAGES.sunk, Math.min(walker.waitTicks - CORPSE_FRAMES, WRECK_FRAMES - 1));
    }
    return;
  }
  const swept = shipSwept(state, walker) ? 1 : 0;
  if (moving) {
    setImage(walker, swept ? TRADE_SHIP_IMAGES.sweptMove : TRADE_SHIP_IMAGES.move,
      Math.floor(walker.animationFrame / 3) * 8 + facing);
  } else {
    setImage(walker, swept ? TRADE_SHIP_IMAGES.sweptIdle : TRADE_SHIP_IMAGES.idle, facing);
  }
}

/**
 * Updates one trade ship for one tick (native WalkerTradeShipActionLive).
 * @param {Object} state city state with buildings, grids and the river exit
 * @param {Object} walker ship walker record (entertainmentBuildingId is its dock)
 * @returns {void}
 */
export function updateTradeShip(state, walker) {
  walker.waitTicks ??= 0;
  const berth = walker.entertainmentBuildingId ? state.buildings?.[walker.entertainmentBuildingId] : null;
  if (berth && berth.boatWalkerId === walker.id) {
    const point = waterTileNextTo(state.grids, berth.x, berth.y, berth.size);
    berth.boatWalkerId = point && point.x === walker.destinationX && point.y === walker.destinationY ? walker.id : 0;
  }
  walker.isGhost = 0;
  walker.isBoat = 1;
  walker.animationFrame += 1;
  if (walker.animationFrame >= SHIP_FRAMES) walker.animationFrame = 0;
  walker.cartImageId = 0;
  let moving = true;
  switch (walker.actionState) {
    case FIGHTING:
      meleeTick(state, walker);
      break;
    case DYING:
      corpseWaitTick(state, walker);
      break;
    case TradeShipAction.waiting:
      moving = false;
      walker.waitTicks += 1;
      if (walker.waitTicks > WAIT_TICKS) {
        if (!claimDock(state, walker) && !toWaitingPoint(state, walker)) leave(state, walker);
        walker.waitTicks = 0;
      }
      walker.animationFrame = 0;
      break;
    case TradeShipAction.toWaitingPoint:
      moveShip(state, walker);
      if (walker.direction === WalkerDirection.arrived) walker.actionState = TradeShipAction.atWaitingPoint;
      else routeEnd(walker);
      break;
    case TradeShipAction.atWaitingPoint:
      moving = false;
      walker.waitTicks += 1;
      if (walker.waitTicks > WAITING_POINT_TICKS) {
        // Only a ship that does not head the walkers of its tile looks for another waiting tile.
        if (!claimDock(state, walker) && (ensureTileChain(state)?.gridHeads[walker.gridOffset] ?? 0) !== walker.id) {
          toWaitingPoint(state, walker);
        }
        walker.waitTicks = 0;
      }
      walker.animationFrame = 0;
      break;
    case TradeShipAction.toDock:
      sailToDock(state, walker);
      break;
    case TradeShipAction.docked:
      moving = false;
      dockedShip(state, walker);
      break;
    case TradeShipAction.leaving:
      moveShip(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        walker.actionState = TradeShipAction.waiting;
        setDead(walker);
      } else routeEnd(walker);
      break;
    default:
      walker.actionState = TradeShipAction.waiting;
      moving = false;
      break;
  }
  shipImage(state, walker, moving);
}

/**
 * Update function per trade ship type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [TRADE_SHIP_TYPE]: updateTradeShip,
});
