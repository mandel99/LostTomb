/**
 * Bazaar (market) goods search, buyer spawn and shopping, and the carriers that follow a buyer. A bazaar sends up to two
 * buyers (the food buyer and the goods buyer) to the granaries and storage yards that hold what its stock lacks; a
 * buyer loads goods at each stop, its carriers (delivery boys) walk behind it and add their load to the bazaar stock
 * when the buyer is home. The market trader that hands the stock to the houses is spawned here and walks in
 * cargoWalkers.js; the house supply is in bazaarStock.js.
 * Original owners: game/building/WalkerGenerationLive.c (Market, MarketBuyer), game/commerce/MarketStorageSearch.c
 * (MarketFindStorageDestination), game/commerce/MarketSelection.c (MarketFoodItems, MarketFoodDestination,
 * MarketGoodsItems, MarketGoodsDestination), game/commerce/BazaarSources.c (BazaarFindSources),
 * game/commerce/BuyerNextStop.c, BuyerDispatch.c, BuyerDestination.c, BuyerLoad.c, game/commerce/StorageQueries.c
 * (BuyerFoodLoadsGranary, BuyerGoodsLoadsStorageyard, BuyerFoodLoadsStorageyard), game/core/IntegerClamp.c
 * (HundredsMaxIndex), game/map/EntertainerDistances.c, game/map/RouteTargetsAndPaths.c (MapRouteFindRoad) and
 * game/walker/ChainCallbacks.c (WalkerCarrierTick).
 *
 * Not ported and noted where it matters: the walk image variants other than the table image.
 * The kingdomSuppliesGrain flag is read from state.kingdomSuppliesGrain (scenario metadata, set by hostConfig.js).
 */
import { gridTileOfMap } from "../render/cityGeometry.js";
import { BuildingState, WalkerState } from "./cityState.js";
import { countRouteSearch } from "./routeStatistics.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { TradeMode } from "./empireTrade.js";
import { storageRecordOf } from "./storage.js";
import { granaryRemoveResource, withdrawFromYardChain, yardResourceAmount } from "./warehouseSearch.js";
import { followLink } from "./fire.js";
import { groupRuntimeId } from "./buildingImages.js";
import { MIGRANT_CORPSE_OFFSETS } from "./walkerImages.js";
import { placeSurfaceSquare } from "./surfaceImages.js";
import { ensureRoutingGrids } from "./routingGrids.js";
import { generalDirection, moveToNextTile, registerWalkerUpdate, WalkerDirection } from "./walkers.js";
import {
  createWalkerRecord, findRoadAccess, laborShare, patrolSetTarget, roadAccessChecked, spawnInterval,
} from "./walkerSpawn.js";
import {
  BAZAAR_LUXURY, MARKET_GOODS_END, MARKET_GOODS_FIRST, MARKET_STOCK_FULL, bazaarMaxFoodStock, bazaarMaxGoodsStock,
  bazaarStock, ensureBazaarRecord, toWord, updateBazaarSupply,
} from "./bazaarStock.js";

/** Walker types of the bazaar figures (walker/WalkerTypeIds.h BazaarTrader, BazaarBuyer, DeliveryBoy, Citizen). */
export const BazaarWalkerType = Object.freeze({ trader: 26, buyer: 39, deliveryBoy: 66, citizen: 5 });
/** Building types of a bazaar. */
const BAZAAR_TYPES = Object.freeze({ Bazaar: BuildingType.Bazaar, BazaarUp: BuildingType.BazaarUp });
/** Buyer action states (WalkerActionIds.h MarketBuyerAction). */
const ACTION_TO_SOURCE = 8;
const ACTION_RETURN_HOME = 9;
/** Walker action state of a roaming service walker (ServiceRoamerActionRoaming). */
const ACTION_ROAMING = 1;
/** Shared walker action states (WalkerMotionIds.h). */
const ACTION_DYING = 4;
const ACTION_WAITING_FOR_FERRY = 7;
const ACTION_ON_FERRY = 6;
/** Walker terrain usage "roads" (TerrainUsageIds.h TerrainUsageRoads). */
const TERRAIN_USAGE_ROADS = 1;
/** Range of an unsigned byte counter (the native spawn delay wraps at this value). */
const BYTE_RANGE = 256;
/** Grid row stride. */
const GRID_WIDTH = 228;
/** Number of per-slot lists of a search: the market slots and the entries after them (MarketStorageSearch.c Slots). */
const SLOT_LISTS = 27;
/** Chebyshev distance below which a source is near enough (MarketStorageSearch.c Range). */
const SOURCE_RANGE = 40;
/** Spawn delay table by laborer share band (WalkerGenerationLive.c Market ticks). */
const MARKET_TICKS = Object.freeze([2, 3, 4, 5, 10]);
/** Day interval of the buyer search (WalkerGenerationLive.c MarketBuyer: day mod 8 against the bazaar serial mod 8). */
const BUYER_DAY_PERIOD = 8;
/** Roads of a bazaar and its buyer sources: the footprint size of the wide road search (BuyerDestination.c). */
const WIDE_ROAD_SIZE = 3;
/** Radius and timer value of the supply the trader's presence asks for (WalkerGenerationLive.c marketSupply 10). */
const SUPPLY_RADIUS = 10;
/** Desirability above which a bazaar uses its fancy image and sends a second trader (MarketUpdateImage). */
const FANCY_DESIRABILITY = 30;
/** Most delivery boys one stop loads: food and goods (BuyerLoad.c Spawn cap). */
const FOOD_CARRIER_CAP = 8;
const GOODS_CARRIER_CAP = 4;
/** Stock each category keeps in the bazaar: grain 800, other foods 600, goods 400 (BuyerNextStop.c, StorageQueries.c). */
const GRAIN_LIMIT = 800;
const FOOD_LIMIT = 600;
const GOODS_LIMIT = 400;
/** Amount of one carrier load (BuyerLoad.c: loads times 100). */
const LOAD_AMOUNT = 100;
/** Most stops a buyer makes (BuyerNextStop.c: fewer than three stops recorded). */
const BUYER_STOP_LIMIT = 3;
/** Food and goods stock limits of the market selection (MarketSelection.c MarketFoodLow, MarketFoodVeryLow, MarketGoodsLow). */
const FOOD_LOW = 600;
const FOOD_VERY_LOW = 50;
const GOODS_LOW = 100;
/** Items a buyer asks for. */
const MARKET_ITEMS = 4;
/** Resource of each buyer category 0 to 11 (BuyerLoad.c resources). */
const CATEGORY_RESOURCE = Object.freeze([
  ResourceId.Grain, ResourceId.Meat, ResourceId.Lettuce, ResourceId.Chickpeas, ResourceId.Pomegranates, ResourceId.Figs,
  ResourceId.Fish, ResourceId.GameMeat, ResourceId.Beer, ResourceId.Pottery, ResourceId.Linen, ResourceId.LuxuryGoods,
]);
/** Walker chain depth searched for a carrier's buyer (RecordQueries.c DeliveryBoyFindBuyer). */
const CHAIN_DEPTH = 8;

/** Breadth-first scratch of the route searches (one distance per grid tile and the queue). */
let distanceScratch = new Int32Array(0);
let queueScratch = new Int32Array(0);

/**
 * Fills the route distance of every tile reachable from a tile over the citizen routing grid (native
 * MapRoutingEntertainerDistances) and optionally stops at the first listed target in queue order (native
 * MapRouteFindRoad). Neighbours are read in the order up, right, down, left; a tile is open when its routing cost is 0
 * to 2.
 * @param {{grids: Object}} state city state with grids.citizenRouting
 * @param {number} source grid index of the start tile (its distance is 1)
 * @param {ArrayLike<number>|null} targets grid indexes to find, or null to fill the whole reach
 * @returns {number} with targets: the 1-based index of the found target (highest index when listed twice), 0 when none
 *   is reached; without targets: 0
 */
function routeSearch(state, source, targets) {
  const routing = state.grids?.citizenRouting;
  if (!routing) return 0;
  countRouteSearch();
  if (distanceScratch.length !== routing.length) {
    distanceScratch = new Int32Array(routing.length);
    queueScratch = new Int32Array(routing.length);
  }
  const distance = distanceScratch;
  const queue = queueScratch;
  distance.fill(0);
  distance[source] = 1;
  queue[0] = source;
  let head = 0;
  let tail = 1;
  const steps = [-GRID_WIDTH, 1, GRID_WIDTH, -1];
  while (head !== tail) {
    const tile = queue[head];
    if (targets) {
      for (let i = targets.length - 1; i >= 0; i -= 1) if (targets[i] === tile) return i + 1;
    }
    for (const step of steps) {
      const next = tile + step;
      if (next < 0 || next >= distance.length || distance[next] !== 0) continue;
      const cost = routing[next];
      if (cost < 0 || cost > 2) continue;
      distance[next] = distance[tile] + 1;
      queue[tail] = next;
      tail += 1;
    }
    head += 1;
  }
  return 0;
}

/**
 * Route distance of every tile from a tile (native MapRoutingEntertainerDistances): distance 1 at the start tile, +1 per
 * step over tiles of routing cost 0 to 2; unreached tiles stay 0.
 * @param {{grids: Object, mapOrigin?: number}} state city state with grids.citizenRouting
 * @param {number} x start column
 * @param {number} y start row
 * @returns {Int32Array | null} the distance per grid tile (valid until the next route search), null without routing
 */
export function entertainerDistances(state, x, y) {
  if (!state.grids?.citizenRouting) return null;
  routeSearch(state, (state.mapOrigin ?? 0) + x + y * GRID_WIDTH, null);
  return distanceScratch;
}

/**
 * Whether a walker of a building slot is still a live walker of the type, or a citizen (native BuyerActive).
 * @param {Object} state city state with walkers
 * @param {number} id walker id
 * @param {number} type walker type id
 * @returns {boolean} true when the slot walker is alive
 */
function buyerActive(state, id, type) {
  const walker = state.walkers[id];
  return Boolean(walker) && walker.state === WalkerState.Alive
    && (walker.type === type || walker.type === BazaarWalkerType.citizen);
}

/**
 * Whether a building is a granary.
 * @param {{buildingType?: number}|undefined} building building record
 * @returns {boolean} true for a granary or an upgraded granary
 */
function isGranary(building) {
  return building?.buildingType === BuildingType.Granary || building?.buildingType === BuildingType.GranaryUp;
}

/**
 * Whether a building is a storage yard.
 * @param {{buildingType?: number}|undefined} building building record
 * @returns {boolean} true for a yard or an upgraded yard
 */
function isYard(building) {
  return building?.buildingType === BuildingType.StorageYard || building?.buildingType === BuildingType.StorageYardUp;
}

/**
 * Stock word of a building's stock array: the granary keeps its stock in granaryResourceStored, a bazaar in
 * resourceStock (the same native words).
 * @param {Object} building granary or bazaar record
 * @param {number} index word index
 * @returns {number} the stock word
 */
function stockWord(building, index) {
  const words = isGranary(building) ? building.granaryResourceStored : building.resourceStock;
  return words?.[index] ?? 0;
}

/**
 * Whether a resource is stopped for the player (native resourceStockpiled).
 * @param {{city?: {resourceStockpiled?: number[]}}} state city state
 * @param {number} resource resource id
 * @returns {boolean} true when the city keeps the resource
 */
function stockpiled(state, resource) {
  return (state.city?.resourceStockpiled?.[resource] ?? 0) !== 0;
}

/**
 * Chebyshev closeness of a source to a building (MarketStorageSearch.c Nearby).
 * @param {{x: number, y: number}} source source record
 * @param {{x: number, y: number}} target comparison record
 * @returns {boolean} true when the distance is below the source range
 */
function nearby(source, target) {
  return Math.max(Math.abs(target.x - source.x), Math.abs(target.y - source.y)) < SOURCE_RANGE;
}

/**
 * Appends a source to a slot list with the grid tile of its road access (MarketStorageSearch.c Append).
 * @param {{sources: number[][], tiles: number[][]}} lists the per-slot lists
 * @param {number} slot list index
 * @param {number} id source building id
 * @param {{roadAccessX: number, roadAccessY: number}} source source record
 * @param {number} origin grid index of map tile (0, 0)
 * @returns {void}
 */
function appendSource(lists, slot, id, source, origin) {
  lists.sources[slot].push(id);
  lists.tiles[slot].push(origin + source.roadAccessX + source.roadAccessY * GRID_WIDTH);
}

/**
 * Makes the empty per-slot source lists.
 * @returns {{sources: number[][], tiles: number[][]}} 27 empty lists each
 */
function emptyLists() {
  return {
    sources: Array.from({ length: SLOT_LISTS }, () => []),
    tiles: Array.from({ length: SLOT_LISTS }, () => []),
  };
}

/**
 * Whether the scenario has the kingdom supply the grain (native kingdomSuppliesGrain); the granaries are then not used.
 * @param {{kingdomSuppliesGrain?: number}} state city state
 * @returns {boolean} true when the granaries are skipped
 */
function kingdomSuppliesGrain(state) {
  return (state.kingdomSuppliesGrain ?? 0) !== 0;
}

/**
 * Index of the largest hundreds in four values (HundredsMaxIndex): the first index with the largest positive
 * value divided by 100, or -1 when none is positive.
 * @param {number[]} values four values
 * @returns {number} the index, or -1
 */
export function hundredsMaxIndex(values) {
  let best = -1;
  let maximum = 0;
  for (let i = 0; i < values.length; i += 1) {
    const current = Math.trunc(values[i] / 100);
    if (maximum < current) {
      best = i;
      maximum = current;
    }
  }
  return best;
}

/**
 * Foods a bazaar buyer asks for (MarketFoodItems): first the foods the bazaar has none of and a source exists for, then
 * the foods below the low stock, up to four.
 * @param {{buildings: Object[], foodConfig?: {foodResources?: number[]}}} state city state
 * @param {number} bazaarId bazaar id
 * @param {ArrayLike<number>} counts source counts per slot
 * @returns {number[]} four slots, -1 for none
 */
export function marketFoodItems(state, bazaarId, counts) {
  const items = [-1, -1, -1, -1];
  const bazaar = state.buildings[bazaarId];
  const foods = (state.foodConfig?.foodResources ?? []).filter((resource) => resource !== 0);
  let n = 0;
  const slotOf = (resource) => resource - ResourceId.Grain;
  for (const resource of foods) {
    const slot = slotOf(resource);
    if (bazaarStock(bazaar, slot) === 0 && counts[slot] !== 0) {
      items[n] = slot;
      n += 1;
      if (n >= MARKET_ITEMS) return items;
    }
  }
  for (const resource of foods) {
    const slot = slotOf(resource);
    if (counts[slot] !== 0 && bazaarStock(bazaar, slot) < FOOD_LOW && !items.includes(slot)) {
      items[n] = slot;
      n += 1;
      if (n >= MARKET_ITEMS) return items;
    }
  }
  return items;
}

/**
 * Source building of the food a bazaar buyer visits first (MarketFoodDestination): a food with no stock wins and is
 * not marked; else the food with the lowest stock below 50, else the last food below the low stock, is marked as the
 * fetch slot.
 * @param {{buildings: Object[], foodConfig?: {foodResources?: number[]}}} state city state
 * @param {number} bazaarId bazaar id
 * @param {ArrayLike<number>} counts source counts per slot
 * @param {ArrayLike<number>} nearest nearest source per slot
 * @returns {number} the source building id, or 0
 */
export function marketFoodDestination(state, bazaarId, counts, nearest) {
  const bazaar = state.buildings[bazaarId];
  const foods = (state.foodConfig?.foodResources ?? []).filter((resource) => resource !== 0);
  const slots = foods.map((resource) => resource - ResourceId.Grain);
  for (const slot of slots) {
    if (bazaarStock(bazaar, slot) === 0 && counts[slot] !== 0) return nearest[slot];
  }
  let lowest = FOOD_VERY_LOW;
  let chosen = -1;
  for (const slot of slots) {
    if (counts[slot] !== 0 && bazaarStock(bazaar, slot) < lowest) {
      lowest = bazaarStock(bazaar, slot);
      chosen = slot;
    }
  }
  if (chosen === -1) {
    for (const slot of slots) {
      if (counts[slot] !== 0 && bazaarStock(bazaar, slot) < FOOD_LOW) chosen = slot;
    }
  }
  for (const slot of slots) {
    if (chosen === slot) {
      bazaar.bazaarFetchSlot = slot;
      return nearest[slot];
    }
  }
  return 0;
}

/**
 * Goods a bazaar buyer asks for (MarketGoodsItems): the goods slots with no stock and a source, then those below the
 * low stock, up to four.
 * @param {{buildings: Object[]}} state city state
 * @param {number} bazaarId bazaar id
 * @param {ArrayLike<number>} counts source counts per slot
 * @returns {number[]} four slots, -1 for none
 */
export function marketGoodsItems(state, bazaarId, counts) {
  const items = [-1, -1, -1, -1];
  const bazaar = state.buildings[bazaarId];
  let n = 0;
  for (let slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; slot += 1) {
    if (bazaarStock(bazaar, slot) === 0 && counts[slot] !== 0) {
      items[n] = slot;
      n += 1;
    }
  }
  if (n >= MARKET_ITEMS) return items;
  for (let slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; slot += 1) {
    if (counts[slot] !== 0 && bazaarStock(bazaar, slot) < GOODS_LOW && !items.includes(slot)) {
      items[n] = slot;
      n += 1;
      if (n >= MARKET_ITEMS) return items;
    }
  }
  return items;
}

/**
 * Source building of the goods a bazaar buyer visits first (MarketGoodsDestination): a goods slot with no stock wins,
 * else the slot with the lowest stock below 100; the chosen slot is marked as the fetch slot.
 * @param {{buildings: Object[]}} state city state
 * @param {number} bazaarId bazaar id
 * @param {ArrayLike<number>} counts source counts per slot
 * @param {ArrayLike<number>} nearest nearest source per slot
 * @returns {number} the source building id, or 0
 */
export function marketGoodsDestination(state, bazaarId, counts, nearest) {
  const bazaar = state.buildings[bazaarId];
  for (let slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; slot += 1) {
    if (bazaarStock(bazaar, slot) === 0 && counts[slot] !== 0) {
      bazaar.bazaarFetchSlot = slot;
      return nearest[slot];
    }
  }
  let lowest = GOODS_LOW;
  let chosen = 0;
  for (let slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; slot += 1) {
    if (counts[slot] !== 0 && bazaarStock(bazaar, slot) < lowest) {
      lowest = bazaarStock(bazaar, slot);
      chosen = slot;
    }
  }
  if (chosen === 0) return 0;
  bazaar.bazaarFetchSlot = chosen;
  return nearest[chosen];
}

/**
 * Collects, for every market slot, the granaries and storage yards near a bazaar that hold the good and are allowed to
 * give it (the source loop of MarketFindStorageDestination), and the ones near a building for the buyer's next stop
 * (BazaarFindSources); both read the same storage records and differ in the checks the arguments select.
 * @param {Object} state city state with buildings, storages and city
 * @param {Object} anchor building the sources are measured from
 * @param {Object} storageOwner building whose storage record gives the refuse orders
 * @param {{granaryRule: (source: Object, r: number) => boolean, yardRule: (id: number, r: number) => boolean,
 *   luxuryRule: (id: number, r: number, slot: number) => boolean, granaryRoad: (source: Object) => boolean,
 *   yardRoad: (source: Object) => boolean}} rules the checks that differ between the two native searches
 * @param {{sources: number[][], tiles: number[][]}} lists the lists to fill
 * @returns {void}
 */
function collectSources(state, anchor, storageOwner, rules, lists) {
  const origin = state.mapOrigin ?? 0;
  const storages = state.storages ?? [];
  for (let k = 1; k < storages.length; k += 1) {
    const record = storages[k];
    const id = record?.buildingId;
    if (!record || !record.inUse || !id) continue;
    const source = state.buildings[id];
    if (!source || source.state !== BuildingState.InUse) continue;
    if (isGranary(source)) {
      if (kingdomSuppliesGrain(state) || !rules.granaryRoad(source, anchor)) continue;
      for (let r = 1; r <= 8; r += 1) {
        if (rules.granaryRule(source, r, storageOwner)) appendSource(lists, r - 1, id, source, origin);
      }
    } else if (isYard(source)) {
      if (!rules.yardRoad(source, anchor)) continue;
      for (let r = 1; r <= 8; r += 1) {
        if (rules.yardRule(id, r, storageOwner)) appendSource(lists, r - 1, id, source, origin);
      }
      for (const { slot, resource } of BAZAAR_LUXURY) {
        if (rules.luxuryRule(id, resource, slot, storageOwner)) appendSource(lists, slot, id, source, origin);
      }
    }
  }
}

/**
 * Refuse order of a storage record for a resource (StorageOrderRefuse is 1).
 * @param {Object} state city state with storages
 * @param {Object} owner building whose storage record is read
 * @param {number} resource resource id
 * @returns {number} the order state
 */
function orderOf(state, owner, resource) {
  return storageRecordOf(state, owner)?.resourceState?.[resource] ?? 0;
}

/**
 * Finds the source building a new bazaar buyer visits first (native MarketFindStorageDestination): the granaries and
 * storage yards within range on the bazaar's road network that hold a good the bazaar wants are listed per market
 * slot, the demand timers of the luxury goods count down (a spent timer drops the goods), the nearest source by road
 * distance is chosen per slot, and the food or goods selection picks the first stop and the items.
 * @param {Object} state city state with buildings, storages, city, grids and foodConfig
 * @param {number} bazaarId bazaar building id
 * @param {boolean} goods false for the food buyer, true for the goods buyer
 * @param {{ready: boolean}} routes whether the road distances from the bazaar are already computed this pass
 * @returns {{destination: number, items: number[]}} the first source (0 for none) and the four slots to buy
 */
export function findMarketDestination(state, bazaarId, goods, routes) {
  const bazaar = ensureBazaarRecord(state.buildings[bazaarId]);
  const lists = emptyLists();
  const nearestOf = new Array(SLOT_LISTS).fill(0);
  const counts = new Array(SLOT_LISTS).fill(0);
  const rules = {
    granaryRoad: (source) => (source.hasRoadAccess ?? 0) !== 0 && (source.distanceFromEntry ?? 0) > 0
      && source.roadNetworkId === bazaar.roadNetworkId && nearby(source, bazaar),
    granaryRule: (source, r, owner) => !stockpiled(state, r) && (source.granaryResourceStored?.[r] ?? 0) !== 0
      && orderOf(state, owner, r) !== 1 && bazaarStock(bazaar, r - 1) < MARKET_STOCK_FULL,
    yardRoad: (source) => (source.hasRoadAccess ?? 0) !== 0 && (source.distanceFromEntry ?? 0) > 0
      && nearby(source, bazaar),
    yardRule: (id, r, owner) => {
      if (stockpiled(state, r) || yardResourceAmount(state, id, r) <= 0 || orderOf(state, owner, r) === 1
        || bazaarStock(bazaar, r - 1) >= MARKET_STOCK_FULL) return false;
      const status = state.city?.tradeStatus?.[r] ?? 0;
      return status === TradeMode.import || status === TradeMode.importAsNeeded;
    },
    luxuryRule: (id, resource, slot, owner) => !stockpiled(state, resource) && yardResourceAmount(state, id, resource) > 0
      && orderOf(state, owner, resource) !== 1 && bazaarStock(bazaar, slot) < MARKET_STOCK_FULL,
  };
  collectSources(state, bazaar, bazaar, rules, lists);
  for (let slot = 0; slot < SLOT_LISTS; slot += 1) counts[slot] = lists.sources[slot].length;
  for (let g = 0; g < BAZAAR_LUXURY.length; g += 1) {
    const demand = bazaar.bazaarSupply[g];
    if (demand > 0) bazaar.bazaarSupply[g] = toWord(demand - 1);
    else counts[BAZAAR_LUXURY[g].slot] = 0;
  }
  if (!routes.ready && counts.some((count) => count !== 0)) {
    const origin = state.mapOrigin ?? 0;
    ensureRoutingGrids(state);
    routeSearch(state, origin + bazaar.roadAccessX + bazaar.roadAccessY * GRID_WIDTH, null);
    routes.ready = true;
  }
  for (let slot = 0; slot < SLOT_LISTS; slot += 1) {
    if (counts[slot] === 0) continue;
    let nearest = 0;
    let best = 9999;
    for (let i = 0; i < counts[slot]; i += 1) {
      const d = distanceScratch[lists.tiles[slot][i]];
      if (d > 0 && d < best) {
        best = d;
        nearest = i + 1;
      }
    }
    if (nearest !== 0) nearestOf[slot] = followLink(state.buildings, lists.sources[slot][nearest - 1]);
    else counts[slot] = 0;
  }
  if (!goods) {
    const items = marketFoodItems(state, bazaarId, counts);
    return { destination: marketFoodDestination(state, bazaarId, counts, nearestOf), items };
  }
  const items = marketGoodsItems(state, bazaarId, counts);
  return { destination: marketGoodsDestination(state, bazaarId, counts, nearestOf), items };
}

/**
 * Sets a walker's route destination to a map tile.
 * @param {Object} state city state with mapOrigin
 * @param {Object} walker walker record
 * @param {number} x map column
 * @param {number} y map row
 * @returns {void}
 */
function setDestination(state, walker, x, y) {
  walker.destinationX = x;
  walker.destinationY = y;
  walker.destinationGridOffset = (state.mapOrigin ?? 0) + y * GRID_WIDTH + x;
}

/**
 * Road tile a building is entered from: the road of its footprint, else the wide road search (native
 * MapHasRoadAccess for the size and for size 3).
 * @param {Object} state city state with grids
 * @param {{x: number, y: number, size: number}} building building record
 * @returns {{x: number, y: number}|null} the road tile, or null when none
 */
function entryRoad(state, building) {
  return findRoadAccess(state.grids, building, state.mapOrigin ?? 0, state)
    ?? findRoadAccess(state.grids, { x: building.x, y: building.y, size: WIDE_ROAD_SIZE }, state.mapOrigin ?? 0, state);
}

/**
 * Starts the bazaar buyer of one slot when the slot is free and it is the bazaar's search day (native MarketBuyer): the
 * buyer is created at the bazaar's road tile, heads for the first source, and carries the four slots it asks for. When
 * the source has no road it goes home at once.
 * @param {Object} state city state with buildings, walkers, storages, city, grids and day
 * @param {Object} bazaar bazaar record
 * @param {"walkerId2"|"shipwrightBoatId"} slotName building field of the buyer slot
 * @param {boolean} goods false for the food buyer
 * @param {number} serial the bazaar's number among the bazaars of this pass (1 for the first)
 * @param {{ready: boolean}} routes shared road distance flag of the two buyers
 * @param {{x: number, y: number}|null} lastRoad road tile of the latest road search, updated here
 * @returns {{x: number, y: number}|null} the road tile of the latest road search
 */
function spawnMarketBuyer(state, bazaar, slotName, goods, serial, routes, lastRoad) {
  if (bazaar[slotName]) {
    if (!buyerActive(state, bazaar[slotName], BazaarWalkerType.buyer)) bazaar[slotName] = 0;
    return lastRoad;
  }
  if ((state.day ?? 0) % BUYER_DAY_PERIOD !== serial % BUYER_DAY_PERIOD) return lastRoad;
  let road = lastRoad;
  const own = findRoadAccess(state.grids, bazaar, state.mapOrigin ?? 0, state);
  if (own) road = own;
  const { destination, items } = findMarketDestination(state, bazaar.id, goods, routes);
  if (destination <= 0 || !road) return road;
  const id = createWalkerRecord(state, { type: BazaarWalkerType.buyer, x: road.x, y: road.y, direction: 0,
    owner: bazaar.player ?? 0, maxRoamLength: 0 });
  if (id === 0) return road;
  bazaar[slotName] = id;
  const buyer = state.walkers[id];
  buyer.actionState = ACTION_TO_SOURCE;
  buyer.buildingId = bazaar.id;
  buyer.entertainmentBuildingId = destination;
  for (let i = 0; i < MARKET_ITEMS; i += 1) {
    buyer.carriedGoods[i] = items[i];
    buyer.buyerSources[i] = 0;
    buyer.buyerAmounts[i] = 0;
  }
  const target = state.buildings[destination];
  const targetRoad = findRoadAccess(state.grids, target, state.mapOrigin ?? 0, state);
  const wideRoad = targetRoad ? null : findRoadAccess(state.grids, { x: target.x, y: target.y, size: WIDE_ROAD_SIZE },
    state.mapOrigin ?? 0, state);
  if (targetRoad || wideRoad) {
    const found = targetRoad ?? wideRoad;
    setDestination(state, buyer, found.x, found.y);
    road = found;
  } else {
    buyer.actionState = ACTION_RETURN_HOME;
    setDestination(state, buyer, buyer.x, buyer.y);
  }
  return road;
}

/**
 * Spawns a market trader at a road tile with the roaming action and a patrol target (native Spawn and Home with
 * patrol). The walker slot is not set here.
 * @param {Object} state city state
 * @param {Object} bazaar bazaar record
 * @param {{x: number, y: number}} road road tile
 * @returns {number} the new walker id, or 0
 */
function createTrader(state, bazaar, road) {
  const id = createWalkerRecord(state, { type: BazaarWalkerType.trader, x: road.x, y: road.y, direction: 0,
    owner: bazaar.player ?? 0, maxRoamLength: 0 });
  if (id === 0) return 0;
  const trader = state.walkers[id];
  trader.actionState = ACTION_ROAMING;
  trader.buildingId = bazaar.id;
  patrolSetTarget(state, trader);
  return id;
}

/** Carrier sprite image group (ImageGroupCarrierSprite) and the offset of its first corpse image (8 directions x 12 frames). */
const CARRIER_SPRITE_GROUP = 48;
const CARRIER_CORPSE_BASE = 96;
const CARRIER_CORPSE_OFFSETS = MIGRANT_CORPSE_OFFSETS;

/** Image groups of the plain and the fancy bazaar (ImageGroups.h ImageGroupBazaar, ImageGroupBazaarFancy). */
const BAZAAR_IMAGE_GROUP = 291;
const BAZAAR_FANCY_IMAGE_GROUP = 314;
/** Terrain flag of a building tile (TerrainFlagBuilding). */
const TERRAIN_FLAG_BUILDING = 8;

/**
 * Places the surface image of a bazaar (native MarketUpdateImage): the fancy image above the desirability limit, else
 * the plain one, over the whole footprint. Without a loaded image context only the result is computed.
 * @param {Object} state city state with grids, desirabilityGrid and evolveContext.imageContext
 * @param {Object} bazaar bazaar building record (id, x, y, size, gridOffset, state)
 * @returns {boolean} true for the fancy image (native result 1)
 */
export function updateMarketImage(state, bazaar) {
  if (bazaar.state !== BuildingState.InUse) return false;
  const fancy = (state.desirabilityGrid?.[bazaar.gridOffset] ?? 0) > FANCY_DESIRABILITY;
  const context = state.evolveContext?.imageContext;
  const image = context ? groupRuntimeId(context, fancy ? BAZAAR_FANCY_IMAGE_GROUP : BAZAAR_IMAGE_GROUP) : null;
  if (image !== null && state.grids?.terrain) {
    const tile = gridTileOfMap(bazaar.x, bazaar.y, state.mapOrigin ?? 0);
    placeSurfaceSquare(state.grids, tile.x, tile.y, bazaar.size, bazaar.size, image, TERRAIN_FLAG_BUILDING,
      state.grids.orientation ?? 0, bazaar.id, { context, lists: state.flood?.lists });
  }
  return fancy;
}

/**
 * Daily bazaar pass (native WalkerGenerationLive Market): the market trader is kept up while the bazaar holds stock (a
 * bazaar without a trader or without stock asks the houses around for goods through the demand timers), then both
 * buyers are started, and a fancy bazaar keeps a second trader.
 * @param {Object} state city state with buildings, walkers, grids, laborConfig, desirabilityGrid and day
 * @param {Object} bazaar bazaar building record
 * @param {number} serial the bazaar's number among the bazaars of this pass, from 1
 * @returns {void}
 */
export function spawnMarket(state, bazaar, serial) {
  ensureBazaarRecord(bazaar);
  const second = updateMarketImage(state, bazaar);
  if ((bazaar.housesCovered ?? 0) <= 0) bazaar.problemFlag = 2;
  const road = roadAccessChecked(state, bazaar, 50);
  if (!road) return;
  const delay = spawnInterval(laborShare(state, bazaar), MARKET_TICKS);
  if (delay < 0) return;
  let stock = 0;
  for (const resource of state.foodConfig?.foodResources ?? []) {
    if (resource) stock += bazaarStock(bazaar, resource - ResourceId.Grain);
  }
  for (let slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; slot += 1) stock += bazaarStock(bazaar, slot);
  if (!slotHoldsTrader(state, bazaar) && stock) {
    bazaar.walkerSpawnDelay = ((bazaar.walkerSpawnDelay ?? 0) + 1) % BYTE_RANGE;
    if (bazaar.walkerSpawnDelay <= delay) return;
    bazaar.walkerSpawnDelay = 0;
    bazaar.walkerId = createTrader(state, bazaar, road);
  } else {
    updateBazaarSupply(state, bazaar.id, SUPPLY_RADIUS);
  }
  const routes = { ready: false };
  let lastRoad = road;
  lastRoad = spawnMarketBuyer(state, bazaar, "walkerId2", false, serial, routes, lastRoad);
  lastRoad = spawnMarketBuyer(state, bazaar, "shipwrightBoatId", true, serial, routes, lastRoad);
  if (!second) return;
  if (!bazaar.traderWalkerId && stock) {
    if (lastRoad) bazaar.traderWalkerId = createTrader(state, bazaar, lastRoad);
  } else if (!buyerActive(state, bazaar.traderWalkerId, BazaarWalkerType.trader)) {
    bazaar.traderWalkerId = 0;
  }
}

/**
 * Whether the trader slot of a bazaar still holds a live trader of the bazaar (native ValidSlot for the trader); a stale
 * slot is cleared.
 * @param {Object} state city state with walkers
 * @param {Object} bazaar bazaar record
 * @returns {boolean} true when the slot is valid
 */
function slotHoldsTrader(state, bazaar) {
  if (bazaar.walkerId <= 0) return false;
  const walker = state.walkers[bazaar.walkerId];
  if (walker && walker.state !== WalkerState.Unused && (walker.type === BazaarWalkerType.trader || !walker.type)
    && walker.buildingId === bazaar.id) return true;
  bazaar.walkerId = 0;
  return false;
}

/**
 * Lists, for a buyer's next stop, the nearest source of every market slot around the building the buyer stands at
 * (native BazaarFindSources: the same search as the first stop, measured from the current source, with the
 * source's own stock and storage orders, and with the luxury timers of the buyer's bazaar counting down). A slot
 * whose luxury timer ran out has no source.
 * @param {Object} state city state with buildings, walkers, storages, city and grids
 * @param {number} walkerId the buyer's walker id
 * @param {number} buildingId the building the buyer stands at
 * @returns {number[]} nearest source building per slot (27 entries, 0 for none)
 */
export function findBuyerSources(state, walkerId, buildingId) {
  const target = state.buildings[buildingId];
  const lists = emptyLists();
  const selected = new Array(SLOT_LISTS).fill(0);
  const rules = {
    granaryRoad: (source) => (source.hasRoadAccess ?? 0) !== 0 && (source.distanceFromEntry ?? 0) > 0
      && source.roadNetworkId === target.roadNetworkId && nearby(source, target),
    granaryRule: (source, r) => (source.granaryResourceStored?.[r] ?? 0) !== 0 && orderOf(state, target, r) !== 1
      && stockWord(target, r - 1) < MARKET_STOCK_FULL,
    yardRoad: (source) => (source.hasRoadAccess ?? 0) !== 0 && (source.distanceFromEntry ?? 0) > 0
      && nearby(source, target),
    yardRule: (id, r) => {
      if (stockpiled(state, r) || yardResourceAmount(state, id, r) <= 0) return false;
      if (orderOf(state, target, r) === 1 || stockWord(target, r - 1) >= MARKET_STOCK_FULL) return false;
      const status = state.city?.tradeStatus?.[r] ?? 0;
      return status === TradeMode.import || status === TradeMode.importAsNeeded;
    },
    luxuryRule: (id, resource, slot) => !stockpiled(state, resource) && yardResourceAmount(state, id, resource) > 0
      && orderOf(state, target, resource) !== 1 && stockWord(target, slot) < MARKET_STOCK_FULL,
  };
  collectSources(state, target, target, rules, lists);
  ensureRoutingGrids(state);
  for (let slot = 0; slot < SLOT_LISTS; slot += 1) {
    if (lists.sources[slot].length === 0) continue;
    const pick = routeSearch(state, (state.mapOrigin ?? 0) + target.roadAccessX + target.roadAccessY * GRID_WIDTH,
      lists.tiles[slot]);
    if (pick !== 0) selected[slot] = followLink(state.buildings, lists.sources[slot][pick - 1]);
  }
  const home = ensureBazaarRecord(state.buildings[state.walkers[walkerId].buildingId]);
  BAZAAR_LUXURY.forEach(({ slot }, i) => {
    const left = home.bazaarSupply[i];
    if (left > 0) home.bazaarSupply[i] = toWord(left - 1);
    else selected[slot] = 0;
  });
  return selected;
}

/**
 * Sends a buyer to its next source (native BuyerSetDestination): the buyer walks to the road of the source, or goes
 * home when the source has no road.
 * @param {Object} state city state with grids
 * @param {Object} walker buyer record
 * @param {number} building source building id
 * @returns {void}
 */
function setBuyerDestination(state, walker, building) {
  const source = state.buildings[building];
  walker.actionState = ACTION_TO_SOURCE;
  walker.entertainmentBuildingId = building;
  walker.direction = WalkerDirection.top;
  const road = entryRoad(state, source);
  if (road) {
    setDestination(state, walker, road.x, road.y);
  } else {
    walker.actionState = ACTION_RETURN_HOME;
    setDestination(state, walker, walker.sourceX, walker.sourceY);
  }
}

/**
 * Ends a buyer's shopping (native BuyerFinishShopping): a buyer with goods walks home with its carriers, an empty one
 * disappears.
 * @param {Object} state city state with cargoHooks
 * @param {Object} walker buyer record
 * @returns {void}
 */
function finishShopping(state, walker) {
  if (walker.buyerAmounts.some((amount) => amount !== 0)) sendBuyerHome(state, walker);
  else walker.state = WalkerState.Dead;
}

/**
 * Sends a buyer back to where it started (native BuyerReturnHome and the MarketBuyerLive GoHome): the action becomes
 * the return, the destination its source tile, and its ferry slot is released through state.cargoHooks.detachSlot.
 * @param {Object} state city state with cargoHooks and mapOrigin
 * @param {Object} walker buyer record
 * @returns {void}
 */
export function sendBuyerHome(state, walker) {
  walker.actionState = ACTION_RETURN_HOME;
  setDestination(state, walker, walker.sourceX, walker.sourceY);
  state.cargoHooks?.detachSlot?.(state, walker);
}

/**
 * Number of loads a granary or yard gives a buyer for a category (native BuyerFoodLoadsGranary,
 * BuyerFoodLoadsStorageyard, BuyerGoodsLoadsStorageyard): the need is the category limit less the bazaar stock and the
 * amount already loaded; the loads are the full hundreds the source holds (at most the maximum) and at most the need
 * in hundreds plus one.
 * @param {number} need amount the bazaar still needs
 * @param {number} stock amount the source holds
 * @param {number} maximum most loads of one stop
 * @returns {number} the number of loads, 0 for none
 */
function loadCount(need, stock, maximum) {
  if (need < 1) return 0;
  const capacity = Math.trunc(need / LOAD_AMOUNT) + 1;
  let loads;
  if (stock >= maximum * LOAD_AMOUNT) loads = maximum;
  else if (stock >= LOAD_AMOUNT) loads = Math.trunc(stock / LOAD_AMOUNT);
  else loads = stock > 0 ? 1 : 0;
  if (capacity < loads) loads = capacity;
  return loads > 0 ? loads : 0;
}

/**
 * Takes a stop's goods out of the source and starts the carriers (native BuyerLoad.c Spawn): a granary food load comes
 * out through the granary removal, any other load out of the yard parts; at least one delivery boy is created, at most
 * eight for food and four for goods, each following the one before it.
 * @param {Object} state city state with buildings, walkers, city
 * @param {Object} buyer buyer record
 * @param {number} category buyer category 0 to 11
 * @param {number} loads loads to take
 * @param {number} sourceId source building id
 * @param {boolean} food whether the stop loads food
 * @returns {void}
 */
function spawnCarriers(state, buyer, category, loads, sourceId, food) {
  const resource = CATEGORY_RESOURCE[category];
  const amount = loads * LOAD_AMOUNT;
  const source = state.buildings[sourceId];
  if (food && isGranary(source)) granaryRemoveResource(state, source, resource, amount);
  else withdrawFromYardChain(state, sourceId, resource, amount);
  const cap = food ? FOOD_CARRIER_CAP : GOODS_CARRIER_CAP;
  const count = loads > cap ? cap : loads < 1 ? 1 : loads;
  let predecessor = buyer.id;
  for (let i = 0; i < count; i += 1) {
    const id = createWalkerRecord(state, { type: BazaarWalkerType.deliveryBoy, x: buyer.x, y: buyer.y,
      direction: WalkerDirection.top, owner: buyer.owner ?? 0, maxRoamLength: 0 });
    if (id === 0) return;
    const carrier = state.walkers[id];
    carrier.leadingWalkerId = predecessor;
    carrier.carrierStockIndex = category;
    carrier.buildingId = buyer.buildingId;
    predecessor = id;
  }
}

/**
 * One loading step of a buyer slot (native BuyerLoadFood and BuyerLoadGoods): nothing happens for a stopped resource or
 * when the source gives no load; else the load is taken, the carriers start and the amount is booked on the slot.
 * @param {Object} state city state
 * @param {Object} buyer buyer record
 * @param {number} bazaarId bazaar id
 * @param {number} sourceId source building id
 * @param {number} slot buyer slot 0 to 3
 * @param {boolean} food whether the category is a food (category 0 to 7)
 * @returns {void}
 */
function loadSlot(state, buyer, bazaarId, sourceId, slot, food) {
  const category = buyer.carriedGoods[slot];
  const committed = buyer.buyerAmounts[slot];
  const resource = CATEGORY_RESOURCE[category];
  if (stockpiled(state, resource)) return;
  const bazaar = state.buildings[bazaarId];
  const source = state.buildings[sourceId];
  const limit = category === 0 ? GRAIN_LIMIT : FOOD_LIMIT;
  const need = (food ? limit : GOODS_LIMIT) - bazaarStock(bazaar, category) - committed;
  const stock = food && isGranary(source) ? (source.granaryResourceStored?.[resource] ?? 0)
    : yardResourceAmount(state, sourceId, resource);
  const loads = loadCount(need, stock, food ? FOOD_CARRIER_CAP : GOODS_CARRIER_CAP);
  if (loads <= 0) return;
  spawnCarriers(state, buyer, category, loads, sourceId, food);
  buyer.buyerAmounts[slot] = buyer.buyerAmounts[slot] + loads * LOAD_AMOUNT;
}

/**
 * The buyer's shop at a source (native BuyerDispatchAndChooseNext): every wanted category is loaded, the source is
 * recorded, and the next stop is chosen from what the bazaar still needs: the category with the most missing hundreds
 * that has a source near this one, or home when no category has one or three stops are recorded.
 * @param {Object} state city state with buildings, walkers, storages, city, grids and cargoHooks
 * @param {Object} buyer buyer record
 * @param {number} bazaarId bazaar id
 * @param {number} sourceId building id the buyer stands at
 * @returns {void}
 */
export function buyerShop(state, buyer, bazaarId, sourceId) {
  let food = false;
  for (let i = 0; i < MARKET_ITEMS; i += 1) {
    const category = buyer.carriedGoods[i];
    if (category >= 0 && category <= 7) {
      loadSlot(state, buyer, bazaarId, sourceId, i, true);
      food = true;
    } else if (category >= 8 && category <= 11) {
      loadSlot(state, buyer, bazaarId, sourceId, i, false);
    }
  }
  buyer.buyerSources[buyer.buyerSourceCount] = sourceId;
  buyer.buyerSourceCount = (buyer.buyerSourceCount + 1) & 255;
  chooseNextStop(state, buyer, bazaarId, sourceId, food);
}

/**
 * Chooses the next stop of a buyer (native BuyerChooseNextFood and BuyerChooseNextGoods).
 * @param {Object} state city state
 * @param {Object} buyer buyer record
 * @param {number} bazaarId bazaar id
 * @param {number} sourceId building id the buyer stands at
 * @param {boolean} food true for the food limits (grain 800, other foods 600), false for the goods limit 400
 * @returns {void}
 */
function chooseNextStop(state, buyer, bazaarId, sourceId, food) {
  if (buyer.buyerSourceCount < BUYER_STOP_LIMIT) {
    const bazaar = state.buildings[bazaarId];
    const need = [0, 0, 0, 0];
    for (let i = 0; i < MARKET_ITEMS; i += 1) {
      const category = buyer.carriedGoods[i];
      if (category === -1) continue;
      const limit = food ? (category === 0 ? GRAIN_LIMIT : FOOD_LIMIT) : GOODS_LIMIT;
      need[i] = limit - bazaarStock(bazaar, category) - buyer.buyerAmounts[i];
    }
    let index = hundredsMaxIndex(need);
    const sources = findBuyerSources(state, buyer.id, sourceId);
    while (index !== -1) {
      const building = sources[buyer.carriedGoods[index]];
      if (building > 0) {
        setBuyerDestination(state, buyer, building);
        return;
      }
      need[index] = 0;
      index = hundredsMaxIndex(need);
    }
  }
  finishShopping(state, buyer);
}

/**
 * Finds the buyer a delivery boy follows (native DeliveryBoyFindBuyer): the first walker of the buyer type up the chain.
 * @param {Object[]} walkers walker records
 * @param {number} id delivery boy id
 * @returns {number} the buyer id, or 0
 */
export function deliveryBoyFindBuyer(walkers, id) {
  let current = walkers[id].leadingWalkerId;
  for (let depth = 0; depth < CHAIN_DEPTH; depth += 1) {
    if (walkers[current]?.type === BazaarWalkerType.buyer) return current;
    current = walkers[current]?.leadingWalkerId ?? 0;
  }
  return 0;
}

/**
 * Moves a carrier one step behind its predecessor (native WalkerFollowChainSteps with one step): the walker advances its
 * tile progress, and at the tile end it turns toward the tile the predecessor just left.
 * @param {{grids: Object}} state city state with grids
 * @param {Object} walker carrier record
 * @param {Object} leader the predecessor
 * @returns {void}
 */
function followChainStep(state, walker, leader) {
  if (walker.x === walker.sourceX && walker.y === walker.sourceY) walker.isGhost = 1;
  walker.progressOnTile += 1;
  if (walker.progressOnTile >= 15) {
    walker.progressOnTile = 15;
    const direction = generalDirection(walker.x, walker.y, leader.previousX, leader.previousY);
    walker.direction = direction;
    if (direction >= 8) return;
    walker.previousDirection = direction;
    walker.progressOnTile = 0;
  }
  if (walker.progressOnTile === 8) moveToNextTile(walker, state.grids);
}

/**
 * One tick of a delivery boy (native WalkerCarrierTick): it dies without a predecessor or when the predecessor is dying,
 * adds its load of 100 to the bazaar stock when the predecessor is gone, follows the predecessor otherwise (not while
 * the buyer waits for or rides a ferry), and shows the walk frame.
 * @param {Object} state city state with walkers, buildings and grids
 * @param {Object} carrier delivery boy record
 * @returns {void}
 */
export function carrierTick(state, carrier) {
  const walkers = state.walkers;
  const previous = carrier.leadingWalkerId;
  const home = carrier.buildingId;
  const root = deliveryBoyFindBuyer(walkers, carrier.id);
  carrier.isGhost = 0;
  carrier.terrainUsage = TERRAIN_USAGE_ROADS;
  carrier.animationFrame = (carrier.animationFrame + 1) % 12;
  carrier.cartImageId = 0;
  const leader = walkers[previous];
  const buyer = walkers[root];
  if (previous <= 0 || !leader || leader.actionState === ACTION_DYING) {
    carrier.state = WalkerState.Dead;
  } else if (leader.state !== WalkerState.Alive) {
    carrier.state = WalkerState.Dead;
    const bazaar = state.buildings[home];
    if (bazaar) {
      ensureBazaarRecord(bazaar);
      bazaar.resourceStock[carrier.carrierStockIndex] = toWord(bazaar.resourceStock[carrier.carrierStockIndex] + LOAD_AMOUNT);
    }
  } else if (leader.type !== BazaarWalkerType.buyer && leader.type !== BazaarWalkerType.deliveryBoy) {
    carrier.state = WalkerState.Dead;
  } else if (buyer?.actionState !== ACTION_WAITING_FOR_FERRY && buyer?.actionState !== ACTION_ON_FERRY) {
    followChainStep(state, carrier, leader);
  }
  if (buyer?.actionState === ACTION_WAITING_FOR_FERRY) carrier.animationFrame = 0;
  if (buyer?.actionState === ACTION_ON_FERRY) carrier.isGhost = 1;
  if (leader?.isGhost) carrier.isGhost = 1;
  // A dying carrier draws the corpse frames after the 96 walk images of the carrier sprite group (native corpseFrames).
  if (carrier.actionState === ACTION_DYING) {
    const frame = CARRIER_CORPSE_OFFSETS[Math.trunc(carrier.waitTicks / 2)];
    if (frame !== undefined) {
      carrier.imageGroup = CARRIER_SPRITE_GROUP;
      carrier.imageOffset = CARRIER_CORPSE_BASE + frame;
    }
  } else {
    carrier.imageGroup = 0;
  }
}

registerWalkerUpdate(BazaarWalkerType.deliveryBoy, carrierTick);

/**
 * Food and goods stock the market trader checks for its early return (native MarketFoodStock, MarketGoodsStock).
 * @param {Object} state city state with buildings and foodConfig
 * @param {number} id bazaar building id
 * @returns {number} the largest food stock plus the largest goods stock
 */
export function marketTraderStock(state, id) {
  return bazaarMaxFoodStock(state, id, BAZAAR_TYPES) + bazaarMaxGoodsStock(state, id, BAZAAR_TYPES);
}
