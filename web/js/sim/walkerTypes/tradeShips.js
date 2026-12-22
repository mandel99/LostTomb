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
 * swept(state, x, y) replaces the river of blood test (shipSwept). Without step a ship does not move: a leaving ship is removed.
 * Goods are exchanged by the pushers of the dock (walkerTypes/dockPushers.js), which the dock spawns by its workers
 * (WalkerGenerationLive DockSlots, dock.dockWalkerIds) and which work on the ship while it is docked (its
 * shipImportBalance, tradeLoadsHeld and trader record). The ship's sailing follows the boat speed cadence (boatSpeed.js,
 * WalkerUpdateBoatSpeed). The departure follows ShipDocked, TradeShipAssignmentInvalid and TradeShipCanLeaveDock
 * (shipRouting.js hooks). Not ported: the blocked-ship message counter of ShipToDock.
 */
import { sweepHasPassed, sweepOfState } from "../mapSweep.js";
import { WalkerDirection, PROGRESS_PER_TILE } from "../walkers.js";
import { setDead, setImage, imageFacing } from "./common.js";
import { boatSpeedTick } from "../boatSpeed.js";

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
/** Ticks a ship waits at the river entry before it spawns the first time (TraderSpawn.c waitTicks 10). */
export const SHIP_SPAWN_WAIT = 10;
/** Ship cargo balance at spawn (TraderSpawn.c shipImportBalance 12). */
export const SHIP_IMPORT_BALANCE = 12;

/**
 * Moves a ship one tick on water (native ShipMoved and its route end). The boat speed cadence gives the speed units of
 * this tick (boatSpeed.js); the ship steps to the next water tile when its progress along the tile reaches
 * PROGRESS_PER_TILE. A tick without a move call keeps the facing. Without a type model the ship steps every tick.
 * Without the step hook the ship has no water route and is reported lost.
 * @param {Object} state city state with the optional shipHooks and walkerTypes
 * @param {Object} walker ship walker record
 * @returns {void}
 */
function moveShip(state, walker) {
  const model = state.walkerTypes?.[walker.type];
  const speed = model ? boatSpeedTick(walker, model, true) : PROGRESS_PER_TILE;
  if (speed <= 0) return;
  walker.progressOnTile = (walker.progressOnTile ?? 0) + speed;
  if (walker.progressOnTile < PROGRESS_PER_TILE) return;
  walker.progressOnTile -= PROGRESS_PER_TILE;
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
 * Runs the docked state of a ship (native ShipDocked): a ship whose dock is no longer valid queues again or leaves; a
 * ship that may cast off clears the dock's work counters and queues again; the ship then faces away from the shore as the
 * dock's orientation says (0 right, 1 bottom, 2 left, else top).
 * @param {Object} state city state with buildings and shipHooks
 * @param {Object} walker ship walker record
 * @returns {void}
 */
function dockedShip(state, walker) {
  const dockId = walker.entertainmentBuildingId;
  const dock = state.buildings?.[dockId];
  const hooks = state.shipHooks ?? {};
  if (hooks.assignmentInvalid ? hooks.assignmentInvalid(state, walker) : false) {
    walker.carrierStockIndex = (hooks.dockSlot ? hooks.dockSlot(state, dockId) : 0) + 1;
    walker.dockWaitTicks = 0;
    if (walker.carrierStockIndex < DOCK_SLOTS) {
      walker.actionState = TradeShipAction.waiting;
      walker.waitTicks = 0;
    } else {
      leave(state, walker);
      if (dock) dock.boatWalkerId = 0;
    }
  } else if (hooks.canLeaveDock ? hooks.canLeaveDock(state, walker) : true) {
    if (dock) {
      dock.farmProgress = 0;
      dock.dockBusyTicks = 0;
    }
    walker.dockWaitTicks = 0;
    if (requeue(state, walker, dockId) && dock) dock.boatWalkerId = 0;
  }
  const orientation = dock?.industryOrientation ?? 3;
  walker.direction = orientation === 0 ? WalkerDirection.right : orientation === 1 ? WalkerDirection.bottom
    : orientation === 2 ? WalkerDirection.left : WalkerDirection.top;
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
 * @param {Object} state city state with buildings, tradeHooks, shipHooks and the optional riverExit
 * @param {Object} walker ship walker record (entertainmentBuildingId is its dock)
 * @returns {void}
 */
export function updateTradeShip(state, walker) {
  walker.waitTicks ??= 0;
  const berth = walker.entertainmentBuildingId ? state.buildings?.[walker.entertainmentBuildingId] : null;
  if (berth && berth.boatWalkerId === walker.id) {
    const point = state.shipHooks?.dockPoint ? state.shipHooks.dockPoint(state, walker.entertainmentBuildingId) : null;
    berth.boatWalkerId = point && point.x === walker.destinationX && point.y === walker.destinationY ? walker.id : 0;
  }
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
    case TradeShipAction.docked:
      moving = false;
      dockedShip(state, walker);
      break;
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
