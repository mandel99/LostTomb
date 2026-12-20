/**
 * Trade ships of the sea routes: a ship spawns at the river entry, waits for a dock, sails to it, trades its goods
 * at the dock, and leaves by the river exit. WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/TraderLive.c (WalkerTradeShipActionLive, ShipWait, ShipWaiting, ShipToDock,
 * ShipDocked, ShipExit, ShipRequeue, ShipImage), game/walker/WalkerActionIds.h (TradeShipAction), game/commerce/
 * TraderSpawn.c (the sea branch of the spawn, see tradeSpawn.js).
 *
 * Water is not modelled in the city state yet, so the water side is a set of hooks on state.shipHooks:
 * claimDock(state, walker) returns a free dock building id or 0; dockPoint(state, dock) returns the sea tile {x, y}
 * beside a dock or null; waitingPoint(state, walker) returns a sea tile {x, y} to wait at or null; dockSlot(state,
 * dock) returns the dock's registry slot (0 to DOCK_SLOTS-1); canLeaveDock(state, walker) tells whether the ship may
 * cast off (default true); step(state, walker) moves the ship one tick on water and returns its route direction;
 * swept(state, x, y) tells whether a sweep passed. Without step a ship does not move: a leaving ship is removed.
 * Goods are exchanged with the storage yards through state.tradeHooks (trade.js): at a dock the ship sells its
 * carried goods to a yard and buys the next load. This exchange is a simplified stand-in for the dock pusher
 * (WalkerDockPusherActionLive, not ported): the once-per-visit timing (DOCK_TICKS) is not verified.
 */
import { WalkerDirection } from "../walkers.js";
import { setDead, setImage, imageFacing } from "./common.js";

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

/** Motion state of a dying walker (WalkerMotionIds.h dying). */
const DYING = 4;
/** Animation frames of the sail (TraderLive.c ShipFrames 12). */
const SHIP_FRAMES = 12;
/** Ticks before a waiting ship looks for a dock (ShipWait: more than 20) and a waiting-point ship retries (ShipWaiting: 40). */
const WAIT_TICKS = 20;
const WAITING_POINT_TICKS = 40;
/** Dock registry slots a dock holds (TraderLive.c DockSlots). */
const DOCK_SLOTS = 10;
/** Corpse frames before the wreck (TraderLive.c: waitTicks below 33) and wreck frames (23). */
const CORPSE_FRAMES = 33;
const WRECK_FRAMES = 23;
/** Ticks a ship spends at a dock before it can cast off (assumed; see the header). */
const DOCK_TICKS = 10;
/** Ticks a ship waits at the river entry before it spawns the first time (TraderSpawn.c waitTicks 10). */
export const SHIP_SPAWN_WAIT = 10;
/** Ship cargo balance at spawn (TraderSpawn.c shipImportBalance 12). */
export const SHIP_IMPORT_BALANCE = 12;

/**
 * Moves a ship one tick on water and returns its route direction (native ShipMoved and its route end).
 * Without the step hook the ship has no water route and is reported lost.
 * @param {Object} state city state with the optional shipHooks
 * @param {Object} walker ship walker record
 * @returns {void}
 */
function moveShip(state, walker) {
  const step = state.shipHooks?.step;
  walker.direction = step ? step(state, walker) : WalkerDirection.lost;
  walker.heightAdjustedTicks = 0;
}

/**
 * Sends a ship to a destination tile and clears its dock (native ShipExit: the ship sails out of the river exit).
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
 * Claims a dock or a waiting point for a ship (native ShipClaimDock). Returns true when the ship got a target.
 * @param {Object} state city state with buildings and shipHooks
 * @param {Object} walker ship walker record
 * @returns {boolean} true when the ship now sails to a dock
 */
function claimDock(state, walker) {
  const dockId = state.shipHooks?.claimDock ? state.shipHooks.claimDock(state, walker) : 0;
  if (!dockId) return false;
  const point = state.shipHooks.dockPoint ? state.shipHooks.dockPoint(state, dockId) : null;
  walker.entertainmentBuildingId = dockId;
  walker.actionState = TradeShipAction.toDock;
  if (point) {
    walker.destinationX = point.x;
    walker.destinationY = point.y;
  }
  return true;
}

/**
 * Sends a ship to a waiting point when no dock is free (native ShipWaiting, ToWaitingPoint).
 * @param {Object} state city state with shipHooks
 * @param {Object} walker ship walker record
 * @returns {boolean} true when the ship sails to a waiting point
 */
function toWaitingPoint(state, walker) {
  const point = state.shipHooks?.waitingPoint ? state.shipHooks.waitingPoint(state, walker) : null;
  if (!point) return false;
  walker.actionState = TradeShipAction.toWaitingPoint;
  walker.destinationX = point.x;
  walker.destinationY = point.y;
  return true;
}

/**
 * Requeues a ship at its dock slot (native ShipRequeue): the ship waits again while the slot is in the dock, else
 * it leaves.
 * @param {Object} state city state with shipHooks
 * @param {Object} walker ship walker record
 * @param {number} dockId dock building id
 * @returns {boolean} true when the ship leaves
 */
function requeue(state, walker, dockId) {
  const slot = (state.shipHooks?.dockSlot ? state.shipHooks.dockSlot(state, dockId) : 0) + 1;
  walker.carrierStockIndex = slot;
  if (slot < DOCK_SLOTS) {
    walker.actionState = TradeShipAction.waiting;
    walker.waitTicks = 0;
    return false;
  }
  leave(state, walker);
  return true;
}

/**
 * Exchanges goods with the storage yards at a dock (simplified dock pusher): the carried load is sold to a yard, and
 * the next load is bought from one. The trade hooks count the goods and move the money.
 * @param {Object} state city state with tradeHooks
 * @param {Object} walker ship walker record
 * @returns {void}
 */
function exchangeAtDock(state, walker) {
  const hooks = state.tradeHooks;
  if (!hooks) return;
  if (walker.tradeResource > 0) {
    const yard = hooks.yardSearch(state, walker, walker.tradeCityId ?? 0, 0);
    if (yard && hooks.storageCanImport(state, walker, yard)) {
      const sold = hooks.tradeImport(state, walker, yard);
      if (sold) hooks.recordSold(state, walker, sold);
    }
  }
  if (!walker.tradeResource) {
    const yard = hooks.yardSearch(state, walker, walker.tradeCityId ?? 0, 0);
    if (yard && hooks.storageCanExport(state, walker, yard)) {
      const bought = hooks.tradeExport(state, walker, yard);
      if (bought) {
        walker.tradeResource = bought;
        hooks.recordBought(state, walker, bought);
      }
    }
  }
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
      const swept = state.shipHooks?.swept?.(state, walker.x, walker.y) ? 1 : 0;
      setImage(walker, swept ? TRADE_SHIP_IMAGES.sweptCorpse : TRADE_SHIP_IMAGES.corpse,
        Math.floor(walker.waitTicks / 3) + Math.trunc(facing / 8));
    } else {
      setImage(walker, TRADE_SHIP_IMAGES.sunk, Math.min(walker.waitTicks - CORPSE_FRAMES, WRECK_FRAMES - 1));
    }
    return;
  }
  const swept = state.shipHooks?.swept?.(state, walker.x, walker.y) ? 1 : 0;
  if (moving) {
    setImage(walker, swept ? TRADE_SHIP_IMAGES.sweptMove : TRADE_SHIP_IMAGES.move,
      Math.floor(walker.animationFrame / 3) * 8 + facing);
  } else {
    setImage(walker, swept ? TRADE_SHIP_IMAGES.sweptIdle : TRADE_SHIP_IMAGES.idle, facing);
  }
}

/**
 * Updates one trade ship for one tick (native WalkerTradeShipActionLive).
 * @param {Object} state city state with buildings, tradeHooks, shipHooks and the optional riverExit
 * @param {Object} walker ship walker record (entertainmentBuildingId is its dock)
 * @returns {void}
 */
export function updateTradeShip(state, walker) {
  walker.waitTicks ??= 0;
  walker.isBoat = 1;
  walker.isGhost = 0;
  walker.cartImageId = 0;
  walker.animationFrame = (walker.animationFrame + 1) % SHIP_FRAMES;
  let moving = true;
  if (walker.actionState === DYING) {
    walker.waitTicks += 1;
    if (walker.waitTicks > CORPSE_FRAMES + WRECK_FRAMES) setDead(walker);
    shipImage(state, walker, false);
    return;
  }
  switch (walker.actionState) {
    case TradeShipAction.waiting:
      moving = false;
      walker.waitTicks += 1;
      if (walker.waitTicks > WAIT_TICKS) {
        if (!claimDock(state, walker)) {
          if (toWaitingPoint(state, walker)) {
            /* the ship waits at the point until a dock frees up */
          } else {
            leave(state, walker);
          }
        }
        walker.waitTicks = 0;
      }
      walker.animationFrame = 0;
      break;
    case TradeShipAction.toDock:
      moveShip(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        walker.actionState = TradeShipAction.docked;
        walker.waitTicks = 0;
      } else if (walker.direction === WalkerDirection.reroute) {
        walker.actionState = TradeShipAction.waiting;
        walker.waitTicks = 0;
      } else if (walker.direction === WalkerDirection.lost) {
        setDead(walker);
      }
      break;
    case TradeShipAction.toWaitingPoint:
      moveShip(state, walker);
      if (walker.direction === WalkerDirection.arrived) walker.actionState = TradeShipAction.atWaitingPoint;
      else if (walker.direction === WalkerDirection.lost) setDead(walker);
      break;
    case TradeShipAction.atWaitingPoint:
      moving = false;
      walker.waitTicks += 1;
      if (walker.waitTicks > WAITING_POINT_TICKS) {
        claimDock(state, walker);
        walker.waitTicks = 0;
      }
      walker.animationFrame = 0;
      break;
    case TradeShipAction.docked: {
      moving = false;
      const dockId = walker.entertainmentBuildingId;
      if (walker.waitTicks === 0) exchangeAtDock(state, walker);
      walker.waitTicks += 1;
      const canLeave = state.shipHooks?.canLeaveDock ? state.shipHooks.canLeaveDock(state, walker) : true;
      if (walker.waitTicks > DOCK_TICKS && canLeave) {
        if (state.buildings?.[dockId]) state.buildings[dockId].boatWalkerId = 0;
        requeue(state, walker, dockId);
      }
      walker.animationFrame = 0;
      break;
    }
    case TradeShipAction.leaving:
      moveShip(state, walker);
      if (walker.direction === WalkerDirection.arrived || walker.direction === WalkerDirection.lost) setDead(walker);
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
