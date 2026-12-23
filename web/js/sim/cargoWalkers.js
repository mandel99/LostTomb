/**
 * Goods-moving walkers: the cart pusher (carries a load from a producer to a storage yard and walks home),
 * the warehouseman (carries goods between a storage yard and the road), the market buyer and the market trader.
 * Each update runs one tick of one walker; CARGO_WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/CartPusherLive.c (WalkerCartPusherActionLive, PushCart, ChooseDestination,
 * WaitForDestination, UnloadReady), game/walker/CartImageLive.c (cart image, see walkerImages.js),
 * game/walker/WarehousemanLive.c (WalkerWarehousemanActionLive, Travel, UnloadAt, Leave),
 * game/walker/MarketBuyerLive.c (WalkerMarketBuyerActionLive), game/walker/MarketTraderLive.c
 * (WalkerMarketTraderActionLive).
 *
 * Workshop deliveries go through workshopInput.js for the cart pusher; the loaded warehouseman searches its destination
 * in warehousemanDeliveries.js. The granary warehouseman's idle search and the getter legs follow GranaryIdle,
 * GranaryGettingSourceLive and GranaryTakeFoodLive (warehouseSearch.js). The market buyer's shop and the delivery boys are in bazaar.js. Laborer walkers are in laborerWalkers.js. The cart pusher chooses its destination with the
 * warehouseman's native search (chooseDeliveryDestination).
 *
 * Walker fields that the walker record layout does not hold yet are kept as plain properties: resourceId,
 * carriedAmount, destinationBuildingId, cartImage. They are not saved with the city.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { routeTick, removeHeldRoute, serviceRoamTick, WalkerDirection, DIRECTION_COUNT } from "./walkers.js";
import { buyerShop, marketTraderStock, sendBuyerHome } from "./bazaar.js";
import { createWalkerRecord } from "./walkerSpawn.js";
import { buildingOf, storageDeliver, storageRecordOf, STORAGE_POLICY_GET } from "./storage.js";
import { addWorkshopInput } from "./workshopInput.js";
import { WalkerTypeNumber, cartImageFor, STONE_RESOURCES, walkerImageFacing } from "./walkerImages.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { meleeTick, corpseWaitTick } from "./military/combat.js";
import {
  destinationResult, monumentDestination, industryDestination, foodDestination, storageDestination,
  gettingDestination, requestDestination, unloadIntoBuilding, finishUnload, granaryAddResource, chooseDeliveryDestination,
  releasePendingDelivery, recruiterAddInput,
} from "./warehousemanDeliveries.js";
import {
  findYardSource, rankYardGathering, pickupAmount, withdrawFromYardChain, granaryRemoveResource, ROUTE_FINISHED,
  granaryGettingSource, granaryTakeFood,
} from "./warehouseSearch.js";

/** Width of the city grid in cells; a grid offset is y * this plus x (game/map: 228 cells per row). */
const GRID_WIDTH = 228;
/** Animation frames of a walking figure before it wraps to frame 0. */
const ANIMATION_FRAMES = 12;
/** Roam length of a market buyer, in tiles (MarketBuyerLive.c BuyerRoamLength). */
const BUYER_ROAM_LENGTH = 800;
/** Roam length of a market trader, in tiles (MarketTraderLive.c RoamLength). */
const TRADER_ROAM_LENGTH = 384;
/** Roam steps after which an empty market trader heads back (MarketTraderLive.c EmptyReturnLength). */
const TRADER_EMPTY_RETURN_LENGTH = 96;
/** Ticks a cart pusher waits at the producer before it chooses a destination (WaitForDestination). */
const PRODUCER_WAIT_TICKS = 30;
/** Ticks before a cart pusher unloads at a storage yard (UnloadReady delay). */
const STORAGE_UNLOAD_TICKS = 10;
/** Ticks the cart waits before unloading at a granary, workshop or recruiter (native UnloadReady delay 5). */
const UNLOAD_TICKS = 5;
/** Routing class of a ferry landing tile (native landRouting value 2). */
const FERRY_ROUTING_CLASS = 2;
/** Storage order that sends a kind out of the store (native StorageOrderEmpty). */
const STORAGE_ORDER_EMPTY = 3;
/** Ticks a warehouseman waits at a granary before the food is taken (native LoadAtGranary, waitTicks above 4). */
const GRANARY_LOAD_WAIT_TICKS = 4;
/** Amount a warehouseman asks a granary for (native LoadAtGranary, granaryRemove amount 400). */
const GRANARY_PICKUP_AMOUNT = 400;
/** Ticks a warehouseman waits at a yard or granary before the load is taken (LoadAt waits). */
const LOAD_WAIT_TICKS = 4;
/** Image groups of the empty cart and of the empty stone cart (native ImageGroupResourceCart and ImageGroupBricklayerCorpse). */
const EMPTY_CART_GROUP = 116;
const EMPTY_STONE_CART_GROUP = 145;
/** Walk-image offset of each facing for the cart (the native cartOffsets table: x and y per facing). */
const CART_OFFSETS = Object.freeze([
  [13, -7], [18, -1], [12, 7], [0, 11], [-13, 6], [-18, -1], [-13, -7], [0, -12],
]);
/** Facing offset that turns the cart to the far side for the stone resources. */
const CART_REVERSE_FACINGS = DIRECTION_COUNT / 2;

/** Cart pusher action states (WalkerActionIds.h CartPusherAction). */
export const CartPusherAction = Object.freeze({
  waiting: 8,
  toStorageYard: 9,
  toGranary: 10,
  toWorkshop: 11,
  atStorageYard: 12,
  atGranary: 13,
  atWorkshop: 14,
  returning: 15,
  toRecruiter: 16,
  atRecruiter: 17,
});

/** Warehouseman action states (WalkerActionIds.h WarehousemanAction) used by the ported legs. */
export const WarehousemanAction = Object.freeze({
  idle: 8,
  deliver: 9,
  unloading: 10,
  leave: 11,
  toYardSource: 15,
  loadAtYard: 16,
  returnGoods: 17,
  returnFood: 14,
  toGranarySource: 18,
  loadAtGranary: 19,
  toGetterSource: 12,
  takeFood: 13,
  toYardForGranary: 20,
  loadAtYardForGranary: 21,
});

/** Market buyer action states (WalkerActionIds.h MarketBuyerAction). */
export const MarketBuyerAction = Object.freeze({ toSource: 8, returnHome: 9 });

/** Shared walker motion states (WalkerMotionIds.h). */
export const WalkerMotion = Object.freeze({ dying: 4, fighting: 5, onFerry: 6, waitingForFerry: 7 });

/** Walker action of a service roamer that roams (ServiceRoamerActionRoaming). */
const ROAMING_ACTION = 1;

/**
 * Sets the walker's route destination to a tile.
 * @param {Object} walker walker record (destinationX, destinationY, destinationGridOffset are updated)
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

/** Trade status values of a resource that keep the cart route (native CartPusherLive ChooseDestination tests 2 and 4). */
const KEEP_ROUTE_TRADE_STATUSES = Object.freeze([2, 4]);

/**
 * Clears the walker's route destination (native RemoveRoute).
 * @param {Object} walker walker record
 * @returns {void}
 */
function clearRoute(walker) {
  removeHeldRoute(walker);
  walker.destinationGridOffset = 0;
}

/**
 * Moves a walker one tick along its route. A lost route keeps the walker alive so the caller decides what it does
 * next (the native cart and warehouse actions handle the lost direction themselves).
 * @param {{grids?: Object}} state city state with grids
 * @param {Object} walker walker record with a destination
 * @returns {number} the walker direction after the tick
 */
function moveOnRoute(state, walker) {
  if (!state.grids?.terrain) return walker.direction;
  routeTick(walker, state.grids);
  if (walker.direction === WalkerDirection.lost) walker.state = WalkerState.Alive;
  return walker.direction;
}

/**
 * Advances the animation frame of a walker (wraps after ANIMATION_FRAMES).
 * @param {Object} walker walker record (animationFrame is updated)
 * @returns {void}
 */
function advanceFrame(walker) {
  walker.animationFrame = (walker.animationFrame + 1) % ANIMATION_FRAMES;
}

/**
 * Sets the cart image of a walker from its load (native CartImage) and the cart offset of its facing.
 * @param {Object} state city state with the orientation
 * @param {Object} walker walker record (cartImage and cartOffsetX/Y are updated)
 * @returns {void}
 */
function refreshCart(state, walker) {
  // Native WalkerCartImageLive: an empty cart draws the default cart picture, the stone carts their special one.
  const stone = STONE_RESOURCES.includes(walker.resourceId ?? 0);
  const emptyStone = (walker.resourceId ?? 0) === 0 && STONE_RESOURCES.includes(walker.carrierStockIndex ?? 0);
  const cart = cartImageFor(walker) ?? { group: stone || emptyStone ? EMPTY_STONE_CART_GROUP : EMPTY_CART_GROUP, offset: 0 };
  walker.cartImageId = 1;
  const facing = walker.direction < DIRECTION_COUNT ? walker.direction : walker.previousDirection;
  let turned = walkerImageFacing(facing, state.orientation ?? 0);
  // Native: the cart picture takes the image facing (cartImageId += direction); a stone cart, loaded or empty, takes
  // the offset of the opposite facing.
  walker.cartImage = { group: cart.group, offset: cart.offset + turned };
  if (stone || emptyStone) {
    turned = (turned + CART_REVERSE_FACINGS) % DIRECTION_COUNT;
  }
  [walker.cartOffsetX, walker.cartOffsetY] = CART_OFFSETS[turned];
}

/**
 * Action state a cart pusher takes toward a destination building (native ChooseDestination and DeliveryFinishLive switch).
 * @param {Object} state city state with buildings
 * @param {number} target destination building id
 * @returns {number} the CartPusherAction to start
 */
function actionToward(state, target) {
  switch (buildingOf(state, target)?.buildingType) {
    case BuildingType.Granary: case BuildingType.GranaryUp: return CartPusherAction.toGranary;
    case BuildingType.StorageYard: case BuildingType.StorageRoom: case BuildingType.StorageYardUp:
      return CartPusherAction.toStorageYard;
    case BuildingType.Recruiter: return CartPusherAction.toRecruiter;
    default: return CartPusherAction.toWorkshop;
  }
}

/**
 * Chooses the destination of a cart pusher at its producer (native ChooseDestination, which asks
 * DeliveryChooseDestinationLive): the monument recruiter, a workshop, a storage yard, then a food granary (without and
 * with the stop override). Without a destination the walker keeps waiting, and the wait reason is 2 when a building was
 * skipped for lack of staff. A resource that is not stockpiled and has no trade status 2 or 4 first
 * gives up the route the cart holds (native removeRoute, the release of the route slot).
 * @param {Object} state city state with buildings and storages
 * @param {Object} walker cart pusher record
 * @returns {boolean} true when a destination was chosen
 */
function chooseCartDestination(state, walker) {
  const producer = buildingOf(state, walker.buildingId);
  walker.resourceId = producer?.resourceId ?? 0;
  state.destinationUnderstaffed = 0;
  const resource = walker.resourceId;
  const trade = (state.city?.tradeStatus?.[resource] ?? 0) & 65535;
  if ((state.city?.resourceStockpiled?.[resource] ?? 0) === 0 && !KEEP_ROUTE_TRADE_STATUSES.includes(trade)) removeHeldRoute(walker);
  const target = chooseDeliveryDestination(state, walker, networkOf(state, walker));
  walker.waitTicks = 0;
  if (!target) {
    walker.waitReason = state.destinationUnderstaffed !== 0 ? 2 : 1;
    walker.animationFrame = 0;
    return false;
  }
  const result = destinationResult(state);
  walker.actionState = actionToward(state, target);
  setRoute(walker, result.x, result.y, state.gridStart);
  walker.animationFrame = 0;
  return true;
}

/**
 * Waits at the producer until the producer still holds the walker and a destination exists (WaitForDestination).
 * @param {Object} state city state
 * @param {Object} walker cart pusher record
 * @returns {void}
 */
function waitAtProducer(state, walker) {
  refreshCart(state, walker);
  const producer = buildingOf(state, walker.buildingId);
  if (!producer || producer.state !== BuildingState.InUse || producer.walkerId !== walker.id) {
    walker.state = WalkerState.Dead;
    return;
  }
  if (++walker.waitTicks > PRODUCER_WAIT_TICKS) chooseCartDestination(state, walker);
  else walker.animationFrame = 0;
}

/**
 * Pushes the cart one tick toward its destination and switches the action on arrival (native PushCart).
 * @param {Object} state city state
 * @param {Object} walker cart pusher record
 * @param {number} arrivedAction action state on arrival
 * @param {number} blockedAction action state when the route is lost (0 removes the walker)
 * @param {boolean} checkStorage whether the walker dies when its destination building is no longer in use
 * @returns {void}
 */
function pushCart(state, walker, arrivedAction, blockedAction, checkStorage) {
  refreshCart(state, walker);
  moveOnRoute(state, walker);
  if (walker.direction === WalkerDirection.arrived) {
    walker.actionState = arrivedAction;
  } else if (walker.direction === WalkerDirection.reroute) {
    /* Native RouteEnded: the cart stands still unless its tile is a ferry landing (routing class 2). */
    clearRoute(walker);
    if ((state.grids?.citizenRouting?.[walker.gridOffset] ?? 0) !== FERRY_ROUTING_CLASS) walker.actionState = CartPusherAction.waiting;
    walker.waitTicks = 0;
  } else if (walker.direction === WalkerDirection.lost) {
    if (blockedAction) {
      walker.actionState = blockedAction;
      walker.waitTicks = 0;
    } else {
      walker.state = WalkerState.Dead;
    }
  }
  if (checkStorage) {
    const target = buildingOf(state, walker.entertainmentBuildingId);
    if (!target || target.state !== BuildingState.InUse) walker.state = WalkerState.Dead;
  }
}

/**
 * Counts one tick of unloading and tells whether the unload runs (native UnloadReady).
 * @param {Object} state city state
 * @param {Object} walker cart pusher record (waitTicks is updated)
 * @param {number} delay ticks to wait before the unload
 * @returns {boolean} true when the unload runs this tick
 */
function unloadReady(state, walker, delay) {
  refreshCart(state, walker);
  walker.waitTicks += 1;
  return walker.waitTicks > delay;
}

/**
 * Ends a delivery (native DeliveryFinishLive): the pending delivery of the destination is released; a fully delivered
 * load sends the cart back to its source tile, else the rest of the load looks for the next destination.
 * @param {Object} state city state with buildings
 * @param {Object} walker cart pusher record (carriedAmount is updated)
 * @param {number} delivered amount the destination took
 * @returns {void}
 */
function finishDelivery(state, walker, delivered) {
  releasePendingDelivery(state, walker);
  const load = walker.carriedAmount ?? 0;
  if (delivered === load) {
    walker.actionState = CartPusherAction.returning;
    walker.waitTicks = 0;
    setRoute(walker, walker.sourceX ?? walker.x, walker.sourceY ?? walker.y, state.gridStart);
    walker.carriedAmount = 0;
    return;
  }
  walker.carriedAmount = load - delivered;
  const target = chooseDeliveryDestination(state, walker, networkOf(state, walker));
  if (!target) {
    walker.actionState = CartPusherAction.waiting;
    walker.waitTicks = 0;
    return;
  }
  const result = destinationResult(state);
  walker.actionState = actionToward(state, target);
  walker.waitTicks = 0;
  setRoute(walker, result.x, result.y, state.gridStart);
}

/**
 * Runs one tick of a cart pusher (native WalkerCartPusherActionLive): waits at the producer, pushes the cart to a
 * storage yard, unloads it and walks back. Image and cart offset are refreshed each tick. The walker's route
 * movement uses the walkers.js helpers.
 * @param {Object} state city state with grids, buildings and storages
 * @param {Object} walker cart pusher record
 * @returns {void}
 */
export function updateCartPusher(state, walker) {
  advanceFrame(walker);
  walker.cartImageId = 0;
  switch (walker.actionState) {
    case CartPusherAction.waiting:
      waitAtProducer(state, walker);
      break;
    case CartPusherAction.toStorageYard:
      pushCart(state, walker, CartPusherAction.atStorageYard, 0, true);
      break;
    case CartPusherAction.toGranary:
      pushCart(state, walker, CartPusherAction.atGranary, CartPusherAction.waiting, true);
      break;
    case CartPusherAction.toWorkshop:
      pushCart(state, walker, CartPusherAction.atWorkshop, 0, false);
      break;
    case CartPusherAction.toRecruiter:
      pushCart(state, walker, CartPusherAction.atRecruiter, 0, false);
      break;
    case CartPusherAction.atWorkshop:
      if (unloadReady(state, walker, UNLOAD_TICKS)) {
        const taken = addWorkshopInput(state, walker.entertainmentBuildingId, walker.carriedAmount ?? 0,
          walker.resourceId ?? 0);
        finishDelivery(state, walker, taken);
      }
      walker.animationFrame = 0;
      break;
    case CartPusherAction.atRecruiter:
      if (unloadReady(state, walker, UNLOAD_TICKS)) {
        const taken = recruiterAddInput(state, walker.entertainmentBuildingId, walker.carriedAmount ?? 0,
          walker.resourceId ?? 0);
        finishDelivery(state, walker, taken);
      }
      walker.animationFrame = 0;
      break;
    case CartPusherAction.atGranary:
      if (unloadReady(state, walker, UNLOAD_TICKS)) {
        const added = granaryAddResource(state, walker.entertainmentBuildingId, walker.resourceId ?? 0,
          walker.carriedAmount ?? 0);
        finishDelivery(state, walker, added);
      }
      walker.animationFrame = 0;
      break;
    case CartPusherAction.atStorageYard:
      if (unloadReady(state, walker, STORAGE_UNLOAD_TICKS)) {
        const stored = storageDeliver(state, walker.entertainmentBuildingId, walker.resourceId ?? 0,
          walker.carriedAmount ?? 0);
        finishDelivery(state, walker, stored);
      }
      walker.animationFrame = 0;
      break;
    case CartPusherAction.returning:
      refreshCart(state, walker);
      moveOnRoute(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        walker.actionState = CartPusherAction.waiting;
        walker.state = WalkerState.Dead;
      } else if (walker.direction === WalkerDirection.reroute) {
        clearRoute(walker);
      } else if (walker.direction === WalkerDirection.lost) {
        walker.state = WalkerState.Dead;
      }
      break;
    case WalkerMotion.onFerry:
      walker.cartImageId = 0;
      break;
    case WalkerMotion.dying:
    case WalkerMotion.fighting:
      break;
    default:
      walker.actionState = CartPusherAction.waiting;
      break;
  }
}

/** Ticks an idle warehouseman waits before it looks for a source (native Idle: waitTicks above 2). */
const IDLE_SEARCH_TICKS = 2;

/**
 * Clears the home building's slot that holds a warehouseman (native detachSlot).
 * @param {Object} state city state with buildings
 * @param {Object} walker warehouseman record
 * @returns {void}
 */
function detachWarehouseman(state, walker) {
  const home = buildingOf(state, walker.buildingId);
  if (!home) return;
  if (home.walkerId === walker.id) home.walkerId = 0;
  if (home.walkerId2 === walker.id) home.walkerId2 = 0;
  if (home.shipwrightBoatId === walker.id) home.shipwrightBoatId = 0;
  if (home.thirdStorageWalkerId === walker.id) home.thirdStorageWalkerId = 0;
}

/**
 * Walks a warehouseman one tick and reports arrival. A finished route detaches it from its yard and a lost route
 * kills it (native Travel with RouteEnd).
 * @param {Object} state city state with grids and buildings
 * @param {Object} walker warehouseman record
 * @returns {boolean} true when the walker reached its destination this tick
 */
function travelOrEnd(state, walker) {
  refreshCart(state, walker);
  const direction = moveOnRoute(state, walker);
  if (direction === WalkerDirection.arrived) return true;
  if (direction === ROUTE_FINISHED) detachWarehouseman(state, walker);
  else if (direction === WalkerDirection.lost) walker.state = WalkerState.Dead;
  return false;
}

/**
 * Sends a warehouseman home with its load: the destination is the tile it spawned at, and it leaves its yard slot
 * (native HeadHome).
 * @param {Object} state city state with grids
 * @param {Object} walker warehouseman record (sourceX and sourceY hold its spawn tile)
 * @returns {void}
 */
function headHome(state, walker) {
  setRoute(walker, walker.sourceX ?? walker.x, walker.sourceY ?? walker.y, state.gridStart);
  detachWarehouseman(state, walker);
}

/**
 * Finishes a pick-up (native Loaded): an empty walker goes idle and leaves its yard; a loaded one takes the kind it
 * was sent for and heads home.
 * @param {Object} state city state with buildings and grids
 * @param {Object} walker warehouseman record
 * @param {number} next action state after the load is held
 * @returns {void}
 */
function loaded(state, walker, next) {
  if (!walker.carriedAmount) {
    walker.resourceId = 0;
    walker.actionState = WarehousemanAction.idle;
    detachWarehouseman(state, walker);
    return;
  }
  walker.resourceId = walker.carrierStockIndex ?? 0;
  walker.actionState = next;
  walker.waitTicks = 0;
  headHome(state, walker);
}

/**
 * Picks up the load a warehouseman was sent for from its source yard (native Withdraw), then finishes it with loaded.
 * @param {Object} state city state with buildings and grids
 * @param {Object} walker warehouseman record (carrierStockIndex is the kind, entertainmentBuildingId the yard)
 * @param {number} next action state after the pick-up
 * @returns {void}
 */
function withdrawLoad(state, walker, next) {
  const resource = walker.carrierStockIndex ?? 0;
  const amount = pickupAmount(resource);
  const remaining = withdrawFromYardChain(state, walker.entertainmentBuildingId, resource, amount);
  walker.carriedAmount = amount - remaining;
  loaded(state, walker, next);
}

/**
 * Road network of the tile a walker stands on (native roadNetworks at the walker's grid offset).
 * @param {Object} state city state with grids.roadNetwork
 * @param {Object} walker walker record
 * @returns {number} the network label
 */
function networkOf(state, walker) {
  return state.grids?.roadNetwork?.[walker.gridOffset] ?? 0;
}

/**
 * Sends a warehouseman to a delivery destination (native HeadTo): the building is kept in entertainmentBuildingId and
 * the route ends at the result tile of the search.
 * @param {Object} state city state with the result pair of the destination searches
 * @param {Object} walker warehouseman record
 * @param {number} building destination building id
 * @param {number} action action state to start
 * @returns {void}
 */
function headTo(state, walker, building, action) {
  const result = destinationResult(state);
  walker.entertainmentBuildingId = building;
  walker.actionState = action;
  walker.waitTicks = 0;
  setRoute(walker, result.x, result.y, state.gridStart);
}

/**
 * Route hooks of the unload end (finishUnload): the action states and the route setter of a warehouseman.
 * @param {Object} state city state with gridStart
 * @returns {{leaveAction: number, deliverAction: number, idleAction: number, setRoute: Function}} the hooks
 */
function unloadHooks(state) {
  return {
    leaveAction: WarehousemanAction.leave,
    deliverAction: WarehousemanAction.deliver,
    idleAction: WarehousemanAction.idle,
    setRoute: (walker, x, y) => setRoute(walker, x, y, state.gridStart),
  };
}

/**
 * Looks for the delivery destination of a warehouseman that holds a load (native YardIdle with a load and, for a
 * granary home, GranaryIdle with a load). A yard walker asks the monument recruiter, a workshop, a food granary, a
 * getter granary, a storage yard and a requesting building in that order. A granary walker asks a food granary, a
 * storage yard and a food granary that ignores the stop. Without a destination a yard walker waits idle; a granary
 * walker waits when its home gets or empties the kind, else it carries the load back into its own granary.
 * @param {Object} state city state with buildings, grids and storages
 * @param {Object} walker warehouseman record with a load
 * @returns {void}
 */
function carryLoad(state, walker) {
  const result = destinationResult(state);
  const network = networkOf(state, walker);
  const resource = walker.resourceId ?? 0;
  const homeId = walker.buildingId;
  const home = buildingOf(state, homeId);
  const granaryHome = home?.buildingType === BuildingType.Granary || home?.buildingType === BuildingType.GranaryUp;
  let found;
  if (granaryHome) {
    found = foodDestination(state, walker, 0, resource, network, result);
    if (!found) found = storageDestination(state, 0, walker, resource, network, result);
    if (!found) found = foodDestination(state, walker, 1, resource, network, result);
    if (found) {
      headTo(state, walker, found, WarehousemanAction.deliver);
      return;
    }
    refreshCart(state, walker);
    const policy = storageRecordOf(state, home)?.resourceState?.[resource];
    if (policy === STORAGE_ORDER_EMPTY || policy === STORAGE_POLICY_GET) {
      walker.actionState = WarehousemanAction.idle;
      return;
    }
    walker.entertainmentBuildingId = homeId;
    walker.actionState = WarehousemanAction.deliver;
    walker.waitTicks = 0;
    setRoute(walker, home.x, home.y, state.gridStart);
    return;
  }
  found = monumentDestination(state, resource, network, result);
  if (!found) found = industryDestination(state, walker, resource, network, result);
  if (!found) found = foodDestination(state, walker, 0, resource, network, result);
  if (!found) found = gettingDestination(state, walker, resource, network, result);
  if (!found) found = storageDestination(state, homeId, walker, resource, network, result);
  if (!found) found = requestDestination(state, walker, resource, network, result);
  if (found) {
    headTo(state, walker, found, WarehousemanAction.deliver);
    return;
  }
  refreshCart(state, walker);
  walker.actionState = WarehousemanAction.idle;
}

/**
 * Idle search of an empty warehouseman of a granary (native GranaryIdle without a load): it fetches food that its granary
 * gets from the granary that holds the most (granaryGettingSource), else from the nearest source of the kind it was last
 * sent for (a storage yard or a granary); without a source it waits.
 * @param {Object} state city state with buildings and storages
 * @param {Object} walker warehouseman record with no load
 * @returns {void}
 */
function granaryIdleEmpty(state, walker) {
  const result = destinationResult(state);
  let found = granaryGettingSource(state, walker.buildingId, result);
  if (found) {
    headTo(state, walker, found, WarehousemanAction.toGranarySource);
    return;
  }
  found = findYardSource(state, walker.buildingId, walker.carrierStockIndex ?? 0);
  if (found) {
    headTo(state, walker, found, state.buildings[found].buildingType === BuildingType.StorageYard
      ? WarehousemanAction.toYardForGranary : WarehousemanAction.toGranarySource);
    return;
  }
  walker.actionState = WarehousemanAction.idle;
  refreshCart(state, walker);
}

/**
 * Searches the source of an empty warehouseman in its yard (native YardIdle, branch without goods). The two kinds
 * the yard is emptiest in are ranked; the first is taken unless the yard's third warehouseman has the second. The
 * nearest source yard of that kind is walked to, or the walker dies when there is none. A walker that holds a load
 * is sent to deliver it instead (carryLoad).
 * @param {Object} state city state with buildings and storages
 * @param {Object} walker warehouseman record
 * @returns {boolean} false when the walker was removed
 */
function yardIdle(state, walker) {
  if ((walker.resourceId ?? 0) !== 0) {
    carryLoad(state, walker);
    return true;
  }
  const home = buildingOf(state, walker.buildingId);
  const rank = rankYardGathering(state, walker.buildingId);
  const resource = home?.thirdStorageWalkerId === walker.id && rank.second !== 0 ? rank.second : rank.first;
  const found = findYardSource(state, walker.buildingId, resource);
  if (found === 0) {
    walker.state = WalkerState.Dead;
    return false;
  }
  const source = state.buildings[found];
  walker.carrierStockIndex = resource;
  walker.carriedAmount = 0;
  walker.entertainmentBuildingId = found;
  walker.actionState = source.buildingType === BuildingType.StorageYard
    ? WarehousemanAction.toYardSource : WarehousemanAction.toGranarySource;
  walker.waitTicks = 0;
  setRoute(walker, source.roadAccessX, source.roadAccessY, state.gridStart);
  return true;
}

/**
 * Runs one tick of an idle warehouseman (native Idle). A walker whose yard no longer holds its slot dies. After the
 * wait it searches for a source (yardIdle), for a storage yard or a granary alike.
 * @param {Object} state city state with buildings and grids
 * @param {Object} walker warehouseman record
 * @returns {void}
 */
function warehousemanIdle(state, walker) {
  const home = buildingOf(state, walker.buildingId);
  if (!home) {
    walker.state = WalkerState.Dead;
    return;
  }
  if (home.state !== BuildingState.InUse
    || (home.walkerId !== walker.id && home.walkerId2 !== walker.id
      && home.shipwrightBoatId !== walker.id && home.thirdStorageWalkerId !== walker.id)) {
    walker.state = WalkerState.Dead;
  }
  walker.waitTicks = (walker.waitTicks ?? 0) + 1;
  if (walker.waitTicks > IDLE_SEARCH_TICKS) {
    const granaryHome = home.buildingType === BuildingType.Granary || home.buildingType === BuildingType.GranaryUp;
    if (granaryHome && !walker.resourceId) granaryIdleEmpty(state, walker);
    else if (!yardIdle(state, walker)) return;
  }
  walker.animationFrame = 0;
}

/**
 * Runs one tick of a warehouseman (native WalkerWarehousemanActionLive) for the ported legs: the idle source search
 * of a yard, the walk to the source and the pick-up of its load, a delivery into a storage yard, a return of goods
 * from the road to the home storage, and the walk away afterwards.
 * @param {Object} state city state with grids, buildings and storages
 * @param {Object} walker warehouseman record
 * @returns {void}
 */
export function updateWarehouseman(state, walker) {
  advanceFrame(walker);
  walker.cartImageId = 0;
  switch (walker.actionState) {
    case WarehousemanAction.idle:
      warehousemanIdle(state, walker);
      break;
    case WarehousemanAction.toYardSource:
      if (travelOrEnd(state, walker)) walker.actionState = WarehousemanAction.loadAtYard;
      break;
    case WarehousemanAction.loadAtYard:
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks > LOAD_WAIT_TICKS) {
        walker.carriedAmount = 0;
        withdrawLoad(state, walker, WarehousemanAction.returnGoods);
      }
      walker.animationFrame = 0;
      break;
    case WarehousemanAction.deliver:
      if (travelOrEnd(state, walker)) walker.actionState = WarehousemanAction.unloading;
      break;
    case WarehousemanAction.toGranarySource:
      if (travelOrEnd(state, walker)) {
        walker.actionState = WarehousemanAction.loadAtGranary;
        walker.waitTicks = 0;
      }
      break;
    case WarehousemanAction.loadAtGranary:
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks > GRANARY_LOAD_WAIT_TICKS) {
        const remaining = granaryRemoveResource(state, buildingOf(state, walker.entertainmentBuildingId),
          walker.carrierStockIndex ?? 0, GRANARY_PICKUP_AMOUNT);
        walker.carriedAmount = remaining === GRANARY_PICKUP_AMOUNT ? 0 : remaining === 0 ? GRANARY_PICKUP_AMOUNT : remaining;
        const home = buildingOf(state, walker.buildingId);
        loaded(state, walker, home?.buildingType === BuildingType.Granary ? WarehousemanAction.returnFood
          : WarehousemanAction.returnGoods);
      }
      walker.animationFrame = 0;
      break;
    case WarehousemanAction.toGetterSource:
      if (travelOrEnd(state, walker)) walker.actionState = WarehousemanAction.takeFood;
      break;
    case WarehousemanAction.takeFood:
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks > GRANARY_LOAD_WAIT_TICKS) {
        const taken = granaryTakeFood(state, walker.buildingId, walker.entertainmentBuildingId);
        walker.carriedAmount = taken.amount;
        walker.resourceId = taken.food;
        walker.actionState = WarehousemanAction.returnFood;
        walker.waitTicks = 0;
        headHome(state, walker);
      }
      walker.animationFrame = 0;
      break;
    case WarehousemanAction.toYardForGranary:
      if (travelOrEnd(state, walker)) walker.actionState = WarehousemanAction.loadAtYardForGranary;
      break;
    case WarehousemanAction.loadAtYardForGranary:
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks > GRANARY_LOAD_WAIT_TICKS) withdrawLoad(state, walker, WarehousemanAction.returnFood);
      walker.animationFrame = 0;
      break;
    case WarehousemanAction.unloading:
      refreshCart(state, walker);
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks > LOAD_WAIT_TICKS) {
        refreshCart(state, walker);
        finishUnload(state, walker, unloadIntoBuilding(state, walker), networkOf(state, walker), false, unloadHooks(state));
      }
      walker.animationFrame = 0;
      break;
    case WarehousemanAction.returnGoods:
      if (travelOrEnd(state, walker)) {
        const stored = storageDeliver(state, walker.buildingId, walker.resourceId ?? 0, walker.carriedAmount ?? 0);
        finishUnload(state, walker, stored, networkOf(state, walker), true, unloadHooks(state));
      }
      break;
    case WarehousemanAction.returnFood:
      if (travelOrEnd(state, walker)) {
        const added = granaryAddResource(state, walker.buildingId, walker.resourceId ?? 0, walker.carriedAmount ?? 0);
        finishUnload(state, walker, added, networkOf(state, walker), true, unloadHooks(state));
      }
      break;
    case WarehousemanAction.leave:
      refreshCart(state, walker);
      moveOnRoute(state, walker);
      if (walker.direction === WalkerDirection.arrived || walker.direction === WalkerDirection.lost) {
        walker.state = WalkerState.Dead;
      } else if (walker.direction === WalkerDirection.reroute) {
        clearRoute(walker);
      }
      break;
    case WalkerMotion.dying:
    case WalkerMotion.fighting:
      break;
    default:
      walker.actionState = WarehousemanAction.idle;
      break;
  }
}

/** Terrain usage of a walker that keeps to the roads (TerrainUsageIds.h TerrainUsageRoads). */
const TERRAIN_USAGE_ROADS = 1;
/** Ticks a buyer waits for the ferry before it asks again (MarketBuyerLive.c FerryWaitLimit). */
const FERRY_WAIT_LIMIT = 100;

/**
 * Runs one tick of a market buyer (native WalkerMarketBuyerActionLive): walks to the granary or storage yard it buys
 * from, shops there (bazaar.js buyerShop picks the loads and the next stop), and walks back to its bazaar. A buyer is dead
 * when its bazaar is gone or does not list it in one of its two buyer slots (walkerId2 and shipwrightBoatId). A buyer that
 * waits for the ferry asks state.cargoHooks.queuedForFerry(state, walker) after the wait limit and goes home when no
 * ferry takes it; the dying and fighting actions run the shared corpse wait and melee tick of military/combat.js and the ferry ride clears the image.
 * @param {Object} state city state with buildings, grids and the optional cargoHooks
 * @param {Object} walker market buyer record
 * @returns {void}
 */
export function updateMarketBuyer(state, walker) {
  const bazaarId = walker.buildingId;
  const bazaar = buildingOf(state, bazaarId);
  walker.terrainUsage = TERRAIN_USAGE_ROADS;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = BUYER_ROAM_LENGTH;
  if (!bazaar || bazaar.state !== BuildingState.InUse) walker.state = WalkerState.Dead;
  if (!bazaar || (bazaar.walkerId2 !== walker.id && bazaar.shipwrightBoatId !== walker.id)) walker.state = WalkerState.Dead;
  advanceFrame(walker);
  switch (walker.actionState) {
    case WalkerMotion.dying:
      corpseWaitTick(state, walker);
      break;
    case WalkerMotion.fighting:
      meleeTick(state, walker);
      break;
    case WalkerMotion.onFerry:
      walker.imageId = 0;
      break;
    case WalkerMotion.waitingForFerry:
      walker.animationFrame = 0;
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks > FERRY_WAIT_LIMIT) {
        walker.waitTicks = 0;
        if (!state.cargoHooks?.queuedForFerry?.(state, walker)) walker.actionState = MarketBuyerAction.returnHome;
      }
      break;
    case MarketBuyerAction.toSource: {
      const direction = moveOnRoute(state, walker);
      if (direction === WalkerDirection.arrived) {
        buyerShop(state, walker, bazaarId, walker.entertainmentBuildingId);
      } else if (direction === WalkerDirection.reroute || direction === WalkerDirection.lost) {
        sendBuyerHome(state, walker);
      }
      break;
    }
    case MarketBuyerAction.returnHome: {
      const direction = moveOnRoute(state, walker);
      if (direction === WalkerDirection.arrived || direction === WalkerDirection.lost) {
        walker.state = WalkerState.Dead;
      } else if (direction === WalkerDirection.reroute) {
        state.cargoHooks?.detachSlot?.(state, walker);
      }
      break;
    }
    default:
      sendBuyerHome(state, walker);
      break;
  }
}

/**
 * Runs one tick of a market trader (native WalkerMarketTraderActionLive): roams the roads from its market, handing the
 * market stock to the houses it passes (serviceProvision.js), and heads back once the market holds no food and no goods
 * after the empty-return length. A trader is dead when its market is gone or does not list it in the walker or trader
 * slot.
 * @param {Object} state city state with grids, buildings and foodConfig
 * @param {Object} walker market trader record
 * @returns {void}
 */
export function updateMarketTrader(state, walker) {
  const marketId = walker.buildingId;
  const market = buildingOf(state, marketId);
  walker.terrainUsage = TERRAIN_USAGE_ROADS;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = TRADER_ROAM_LENGTH;
  if (!market || market.state !== BuildingState.InUse) walker.state = WalkerState.Dead;
  if (!market || (market.walkerId !== walker.id && market.traderWalkerId !== walker.id)) walker.state = WalkerState.Dead;
  advanceFrame(walker);
  if (walker.actionState === ROAMING_ACTION && marketTraderStock(state, marketId) <= 0
    && walker.roamLength >= TRADER_EMPTY_RETURN_LENGTH) {
    walker.roamLength = walker.maxRoamLength;
  }
  if (state.grids?.terrain) serviceRoamTick(state, walker);
}

/**
 * Creates a cart pusher at a producer building carrying a load (WalkerCreate with the producer as home). The walker
 * starts waiting at the producer for a destination.
 * @param {Object} state city state with walkers
 * @param {{id: number, x: number, y: number, player?: number}} producer producer building record
 * @param {number} resource resource id carried
 * @param {number} amount load carried
 * @param {{x: number, y: number}} [tile] tile the cart starts on (the road access tile of the producer); default the producer's tile
 * @returns {number} the new walker id, or 0 when the walker table is full
 */
export function spawnCartPusher(state, producer, resource, amount, tile = producer) {
  const walkerId = createWalkerRecord(state, {
    type: WalkerTypeNumber.cartPusher,
    x: tile.x,
    y: tile.y,
    direction: 0,
    owner: producer.player ?? 0,
    maxRoamLength: 0,
  });
  if (walkerId === 0) return 0;
  const walker = state.walkers[walkerId];
  walker.actionState = CartPusherAction.waiting;
  walker.buildingId = producer.id;
  walker.resourceId = resource;
  walker.carriedAmount = amount;
  return walkerId;
}

/**
 * Update function per goods-moving walker type id. The walker tick uses it instead of the generic route or roam
 * step for these types; the image step runs afterwards.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const CARGO_WALKER_UPDATES = Object.freeze({
  [WalkerTypeNumber.cartPusher]: updateCartPusher,
  [WalkerTypeNumber.warehouseman]: updateWarehouseman,
  [WalkerTypeNumber.marketBuyer]: updateMarketBuyer,
  [WalkerTypeNumber.marketTrader]: updateMarketTrader,
});
