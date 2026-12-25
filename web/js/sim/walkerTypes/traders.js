/**
 * Trade caravans, native traders and caravan donkeys. A caravan leader waits at the border, goes to a storage yard,
 * trades goods and leaves; a native trader does the same with a cart; a donkey follows its caravan leader.
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/TraderLive.c (WalkerTradeCaravanActionLive, CaravanWait, CaravanToYard, CaravanTrade,
 * WalkerNativeTraderActionLive, NativeSearch, NativeTrade, CaravanGroup 597, CaravanCorpseGroup 598, NativeGroup 82,
 * NativeCorpseGroup 83, NativeCartGroup 53), game/walker/CaravanDonkeyLive.c (WalkerCaravanDonkeyActionLive),
 * game/walker/WalkerActionIds.h (TradeCaravanAction, NativeTraderAction).
 *
 * The trade ship is tradeShips.js, the dock pusher and the docker are dockPushers.js, and the route counters of
 * TraderLive.c (CountTraded) are in empireTrade.js.
 * The trade system is state.tradeHooks: yardSearch(state, walker, resourceCity, region) returns the storage yard it
 * found with the road tile the search left (the native result cells), or null; storageCanExport, storageCanImport,
 * tradeExport and tradeImport(state, walker, yardId, city) return a resource id (0 for none), and recordBought and
 * recordSold count the goods. Without the hooks a caravan leaves the city and a native trader leaves when it finds no yard.
 * The cart of the native trader uses the cart offsets of walkerImages.js (CART_OFFSETS).
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { WalkerDirection, followChainStep, removeHeldRoute } from "../walkers.js";
import { buildingOf } from "../storage.js";
import { setDead, setImage, routeStep, imageFacing, advanceAnimation } from "./common.js";
import { CORPSE_FRAMES } from "./herdAnimals.js";
import { TerrainUsage } from "../routeSearch.js";
import { CART_OFFSETS, CART_IMAGE_PENDING } from "../walkerImages.js";
import { donkeyLeader } from "../warships.js";
import { meleeTick, corpseWaitTick } from "../military/combat.js";

/** Walker type ids of the caravan leader, the native trader and the caravan donkey (game/walker/WalkerTypeIds.h). */
export const TraderType = Object.freeze({ tradeCaravan: 19, caravanDonkey: 21, nativeTrader: 58 });

/** Trade caravan action states (game/walker/WalkerActionIds.h TradeCaravanAction). */
export const TradeCaravanAction = Object.freeze({ waiting: 8, toYard: 9, trading: 10, leaving: 11 });
/** Native trader action states (game/walker/WalkerActionIds.h NativeTraderAction). */
export const NativeTraderAction = Object.freeze({ toYard: 8, returning: 9, searching: 10, trading: 11 });

/** Motion states (WalkerMotionIds.h dying 4, fighting 5, on ferry 6, waiting for ferry 7). */
const DYING = 4;
const FIGHTING = 5;
const ON_FERRY = 6;
const WAITING_FOR_FERRY = 7;

/** Image groups (TraderLive.c and CaravanDonkeyLive.c). */
export const TRADER_IMAGES = Object.freeze({
  caravan: 597,
  caravanCorpse: 598,
  native: 82,
  nativeCorpse: 83,
  nativeCart: 53,
  donkeyWalk: 91,
  donkeyCorpse: 92,
});

/** Frames of the walk (12) and ticks of the waits: the caravan waits 20 ticks at the border (CaravanWait). */
const WALK_FRAMES = 12;
const BORDER_WAIT_TICKS = 20;
/** Ticks at a yard before the next trade (CaravanTrade and NativeTrade wait 10 ticks). */
const TRADE_WAIT_TICKS = 10;
/** Ticks a caravan waits for a ferry before it checks the queue again (100). */
const FERRY_WAIT_TICKS = 100;
/** Failed routes a caravan retries before it dies (CaravanToYard retryCount limit). */
const RETRY_LIMIT = 100;
/** Goods a native trader takes on each trade (NativeTrade adds three loads). */
const NATIVE_LOADS = 3;
/** Trade hook defaults. */
const NO_TRADE = 0;

/**
 * Trade hook of the state, with defaults that let the caravans leave when the trade system is absent.
 * @param {Object} state city state
 * @returns {Object} the trade hooks (may be empty)
 */
function tradeHooks(state) {
  return state.tradeHooks ?? {};
}

/**
 * Runs the yard search of a trader (the yardSearch hook, native TraderYardSearch).
 * @param {Object} state city state
 * @param {Object} walker trader walker
 * @param {number} cityId trade city id the search uses (0 for a native trader)
 * @param {number} region region argument of the search (0 or -1)
 * @returns {{yard: number, x: number, y: number}|null} the yard and the road tile the search left, or null
 */
function searchYard(state, walker, cityId, region) {
  const found = tradeHooks(state).yardSearch?.(state, walker, cityId, region) ?? null;
  return found && found.yard ? found : null;
}

/**
 * Sends a walker to a storage yard it has found (native GoToFoundYard): the destination is the road tile the yard
 * search left in the result cells, which is the stored access tile of a yard with a road at its footprint and the
 * road found around it for a yard that only has a road nearby.
 * @param {Object} walker walker record
 * @param {number} yardId yard building id
 * @param {number} action action state to enter
 * @param {{x: number, y: number}} tile road tile the search left
 * @returns {void}
 */
function goToFoundYard(walker, yardId, action, tile) {
  walker.entertainmentBuildingId = yardId;
  walker.actionState = action;
  walker.waitTicks = 0;
  walker.destinationX = tile.x;
  walker.destinationY = tile.y;
}

/**
 * Sends a caravan out of the kingdom by its exit tile (native LeaveCity: the player's kingdomExitX and kingdomExitY).
 * @param {Object} state city state with city.kingdomExitX and city.kingdomExitY
 * @param {Object} walker walker record
 * @returns {void}
 */
function leaveCity(state, walker) {
  walker.destinationX = state.city?.kingdomExitX ?? 0;
  walker.destinationY = state.city?.kingdomExitY ?? 0;
  walker.actionState = TradeCaravanAction.leaving;
  walker.waitTicks = 0;
}

/**
 * Finds a yard for a caravan and either goes there or leaves the city (native CaravanWait, after 20 ticks). This
 * first step heads for the stored access tile of the yard, not for the tile the search left.
 * @param {Object} state city state
 * @param {Object} walker caravan walker record
 * @returns {void}
 */
function caravanWait(state, walker) {
  walker.waitTicks += 1;
  if (walker.waitTicks > BORDER_WAIT_TICKS) {
    const yardId = searchYard(state, walker, walker.tradeCityId, 0)?.yard ?? 0;
    const yard = buildingOf(state, yardId);
    if (yard) {
      goToFoundYard(walker, yardId, TradeCaravanAction.toYard, { x: yard.roadAccessX ?? yard.x, y: yard.roadAccessY ?? yard.y });
    } else {
      leaveCity(state, walker);
    }
  } else {
    walker.isGhost = 1;
  }
  walker.animationFrame = 0;
}

/**
 * Walks a caravan to its yard; a route that fails too often ends the caravan, a yard that closes sends it back to wait
 * (native CaravanToYard).
 * @param {Object} state city state
 * @param {Object} walker caravan walker record
 * @returns {void}
 */
function caravanToYard(state, walker) {
  routeStep(state, walker);
  if (walker.direction === WalkerDirection.arrived) {
    walker.actionState = TradeCaravanAction.trading;
  } else if (walker.direction === WalkerDirection.reroute) {
    removeHeldRoute(walker);
  } else if (walker.direction === WalkerDirection.lost) {
    walker.retryCount = (walker.retryCount ?? 0) + 1;
    if (walker.retryCount >= RETRY_LIMIT) {
      setDead(walker);
      walker.isGhost = 1;
    }
  } else {
    walker.retryCount = 0;
  }
  const yard = buildingOf(state, walker.entertainmentBuildingId);
  if (!yard || yard.state !== BuildingState.InUse || (yard.numWorkers ?? 0) === 0) {
    removeHeldRoute(walker);
    walker.actionState = TradeCaravanAction.waiting;
    walker.waitTicks = BORDER_WAIT_TICKS;
  }
}

/**
 * Trades at a yard: one export and one import per round, then a new yard or the way out (native CaravanTrade).
 * @param {Object} state city state
 * @param {Object} walker caravan walker record
 * @returns {void}
 */
function caravanTrade(state, walker) {
  const hooks = tradeHooks(state);
  walker.waitTicks += 1;
  if (walker.waitTicks > TRADE_WAIT_TICKS) {
    walker.waitTicks = 0;
    let failed = 0;
    const yard = walker.entertainmentBuildingId;
    let resource = NO_TRADE;
    if (hooks.storageCanExport && hooks.storageCanExport(state, walker, yard, walker.tradeCityId) !== 0) {
      resource = hooks.tradeExport ? hooks.tradeExport(state, walker, yard, walker.tradeCityId) : NO_TRADE;
    }
    if (resource !== NO_TRADE) {
      hooks.recordBought?.(state, walker, resource);
      walker.tradeLoadsHeld = (walker.tradeLoadsHeld ?? 0) + 1;
    } else {
      failed = 1;
    }
    resource = NO_TRADE;
    if (hooks.storageCanImport && hooks.storageCanImport(state, walker, yard, walker.tradeCityId) !== 0) {
      resource = hooks.tradeImport ? hooks.tradeImport(state, walker, yard, walker.tradeCityId) : NO_TRADE;
    }
    if (resource !== NO_TRADE) {
      hooks.recordSold?.(state, walker, resource);
      walker.carriedAmount = (walker.carriedAmount ?? 0) + 1;
    } else {
      failed += 1;
    }
    if (failed === 2) {
      const next = searchYard(state, walker, walker.tradeCityId, -1);
      if (next) goToFoundYard(walker, next.yard, TradeCaravanAction.toYard, next);
      else leaveCity(state, walker);
    }
  }
  walker.animationFrame = 0;
}

/**
 * Image direction of a walker: its facing relative to the city orientation (native ImageDirection).
 * @param {Object} state city state with orientation
 * @param {Object} walker walker record
 * @returns {number} facing 0 to 7
 */
function imageDir(state, walker) {
  return imageFacing(walker, state);
}

/**
 * Updates one trade caravan leader for one tick (native WalkerTradeCaravanActionLive).
 * @param {Object} state city state with buildings, grids, orientation and optional tradeHooks and walkerHooks
 * @param {Object} walker caravan walker record
 * @returns {void}
 */
export function updateTradeCaravan(state, walker) {
  walker.isGhost = 0;
  walker.terrainUsage = TerrainUsage.preferRoads;
  advanceAnimation(walker, WALK_FRAMES);
  walker.cartImageId = 0;
  switch (walker.actionState) {
    case FIGHTING:
      meleeTick(state, walker);
      break;
    case DYING:
      corpseWaitTick(state, walker);
      break;
    case TradeCaravanAction.waiting:
      caravanWait(state, walker);
      break;
    case TradeCaravanAction.toYard:
      caravanToYard(state, walker);
      break;
    case TradeCaravanAction.trading:
      caravanTrade(state, walker);
      break;
    case TradeCaravanAction.leaving:
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        walker.actionState = TradeCaravanAction.waiting;
        setDead(walker);
      } else if (walker.direction === WalkerDirection.reroute) {
        removeHeldRoute(walker);
      } else if (walker.direction === WalkerDirection.lost) {
        setDead(walker);
      }
      break;
    case WAITING_FOR_FERRY:
      walker.animationFrame = 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > FERRY_WAIT_TICKS) {
        walker.waitTicks = 0;
        const queued = state.walkerHooks?.queuedForFerry ? state.walkerHooks.queuedForFerry(state, walker) : false;
        if (!queued) walker.actionState = TradeCaravanAction.waiting;
      }
      break;
    case ON_FERRY:
      // The native clears the picture here and sets the walking picture again below; a passenger is off its tile list.
      break;
    default:
      walker.actionState = TradeCaravanAction.waiting;
      break;
  }
  const dir = imageDir(state, walker);
  if (walker.actionState === DYING) {
    setImage(walker, TRADER_IMAGES.caravanCorpse, CORPSE_FRAMES[Math.min(Math.floor(walker.waitTicks / 2), CORPSE_FRAMES.length - 1)]);
    return;
  }
  setImage(walker, TRADER_IMAGES.caravan, walker.animationFrame * 8 + dir);
}

/**
 * Searches a yard for a native trader (native NativeSearch): after 10 ticks it goes to a yard or dies.
 * @param {Object} state city state
 * @param {Object} walker native trader walker record
 * @returns {void}
 */
function nativeSearch(state, walker) {
  walker.isGhost = 1;
  walker.waitTicks += 1;
  if (walker.waitTicks > TRADE_WAIT_TICKS) {
    walker.waitTicks = 0;
    const found = searchYard(state, walker, 0, -1);
    if (found) goToFoundYard(walker, found.yard, NativeTraderAction.toYard, found);
    else setDead(walker);
  }
  walker.animationFrame = 0;
}

/**
 * Trades for a native trader at a yard: it takes three loads per export, then looks for another yard or goes home
 * (native NativeTrade).
 * @param {Object} state city state
 * @param {Object} walker native trader walker record
 * @returns {void}
 */
function nativeTrade(state, walker) {
  const hooks = tradeHooks(state);
  walker.waitTicks += 1;
  if (walker.waitTicks > TRADE_WAIT_TICKS) {
    walker.waitTicks = 0;
    const yard = walker.entertainmentBuildingId;
    if (hooks.storageCanExport && hooks.storageCanExport(state, walker, yard, 0) !== 0) {
      const resource = hooks.tradeExport ? hooks.tradeExport(state, walker, yard, 0) : NO_TRADE;
      hooks.recordBought?.(state, walker, resource);
      walker.tradeLoadsHeld = (walker.tradeLoadsHeld ?? 0) + NATIVE_LOADS;
    } else {
      const next = searchYard(state, walker, 0, -1);
      if (next) goToFoundYard(walker, next.yard, NativeTraderAction.toYard, next);
      else {
        walker.actionState = NativeTraderAction.returning;
        walker.waitTicks = 0;
        walker.destinationX = walker.sourceX;
        walker.destinationY = walker.sourceY;
      }
    }
  }
  walker.animationFrame = 0;
}

/**
 * Updates one native trader for one tick (native WalkerNativeTraderActionLive) and sets its cart.
 * @param {Object} state city state with buildings, grids, orientation and optional tradeHooks
 * @param {Object} walker native trader walker record
 * @returns {void}
 */
export function updateNativeTrader(state, walker) {
  walker.isGhost = 0;
  walker.terrainUsage = TerrainUsage.any;
  advanceAnimation(walker, WALK_FRAMES);
  walker.cartImageId = 0;
  switch (walker.actionState) {
    case FIGHTING:
      meleeTick(state, walker);
      break;
    case DYING:
      corpseWaitTick(state, walker);
      break;
    case NativeTraderAction.searching:
      nativeSearch(state, walker);
      break;
    case NativeTraderAction.toYard: {
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) walker.actionState = NativeTraderAction.trading;
      else if (walker.direction === WalkerDirection.reroute) removeHeldRoute(walker);
      else if (walker.direction === WalkerDirection.lost) {
        setDead(walker);
        walker.isGhost = 1;
      }
      const yard = buildingOf(state, walker.entertainmentBuildingId);
      if (!yard || yard.state !== BuildingState.InUse) setDead(walker);
      break;
    }
    case NativeTraderAction.trading:
      nativeTrade(state, walker);
      break;
    case NativeTraderAction.returning:
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) setDead(walker);
      else if (walker.direction === WalkerDirection.reroute) removeHeldRoute(walker);
      else if (walker.direction === WalkerDirection.lost) setDead(walker);
      break;
    default:
      walker.actionState = NativeTraderAction.searching;
      break;
  }
  const dir = imageDir(state, walker);
  if (walker.actionState === DYING) {
    setImage(walker, TRADER_IMAGES.nativeCorpse, CORPSE_FRAMES[Math.min(Math.floor(walker.waitTicks / 2), CORPSE_FRAMES.length - 1)]);
  } else {
    setImage(walker, TRADER_IMAGES.native, walker.animationFrame * 8 + dir);
  }
  walker.cartImageId = CART_IMAGE_PENDING;
  walker.cartImage = { group: TRADER_IMAGES.nativeCart, offset: ((walker.resourceId ?? 0) + 1) * 8 + dir };
  walker.cartOffsetX = CART_OFFSETS[dir][0];
  walker.cartOffsetY = CART_OFFSETS[dir][1];
}

/**
 * Updates one caravan donkey for one tick (native WalkerCaravanDonkeyActionLive): it follows its leader and dies with it.
 * @param {Object} state city state with walkers, orientation and optional tradeHooks and walkerHooks
 * @param {Object} walker donkey walker record (leadingWalkerId is the leader)
 * @returns {void}
 */
export function updateCaravanDonkey(state, walker) {
  walker.isGhost = 0;
  walker.terrainUsage = TerrainUsage.preferRoads;
  advanceAnimation(walker, WALK_FRAMES);
  walker.cartImageId = 0;
  const leaderId = walker.leadingWalkerId ?? 0;
  const leader = leaderId > 0 ? state.walkers[leaderId] : null;
  const caravanAction = state.walkers[donkeyLeader(state, walker.id)]?.actionState ?? 0;
  if (!leader || leader.actionState === DYING || leader.state !== WalkerState.Alive
    || (leader.type !== TraderType.tradeCaravan && leader.type !== TraderType.caravanDonkey)) {
    setDead(walker);
  } else {
    if (caravanAction !== ON_FERRY && caravanAction !== WAITING_FOR_FERRY) followChainStep(state, walker, leader);
  }
  if (leader && leader.isGhost) walker.isGhost = 1;
  const dir = imageDir(state, walker);
  if (caravanAction === ON_FERRY) {
    setImage(walker, 0, 0);
    return;
  }
  if (caravanAction === WAITING_FOR_FERRY) walker.animationFrame = 0;
  if (walker.state === WalkerState.Dead) {
    setImage(walker, TRADER_IMAGES.donkeyCorpse, CORPSE_FRAMES[Math.min(Math.floor(walker.waitTicks / 2), CORPSE_FRAMES.length - 1)]);
  } else {
    setImage(walker, TRADER_IMAGES.donkeyWalk, walker.animationFrame * 8 + dir);
  }
  walker.isGhost = 0;
}

/**
 * Update function per trader type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [TraderType.tradeCaravan]: updateTradeCaravan,
  [TraderType.nativeTrader]: updateNativeTrader,
  [TraderType.caravanDonkey]: updateCaravanDonkey,
});
