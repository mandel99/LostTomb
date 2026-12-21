/**
 * Trade with the storage yards: the trade hooks that the trader walkers (walkerTypes/traders.js) call, the trade
 * counters per resource and the yearly reset. A caravan or trade ship takes one load of a yard's largest stock
 * (tradeExport) and leaves its goods (tradeImport, the resource in walker.tradeResource).
 * Original owners: game/walker/TraderLive.c (CaravanTrade, NativeTrade, CountTraded), game/commerce/TraderSpawn.c,
 * game/commerce/StorageQueries.c and game/commerce/EmpireQueries.c (EmpireCityResetYearlyTradeAmounts).
 * The load size is the native LoadAmount (TRADE_LOAD, 100 goods); a load is taken or left only when the whole load
 * fits (WarehouseTrade.c). The resource a trader takes follows StorageTradeExport: the last stocked room of the yard whose
 * resource the trader may export (tradeCanExport, native WalkerPhraseTradeCanExport). Not ported: the export keep table
 * of the exportSurplus and import as needed statuses (TickStepExportKeep, read as 0 until it is: its monument amounts
 * of the scenario goal metadata and the trade recommendation table do not reach the city state) and the native yard
 * search of the land traders (TraderYardSearch; findTradeYard stays the nearest yard). The trade ships use the native
 * yard searches and loads of tradeYards.js. Each counted trade also adds one to the route's traded table (empireTrade.js countTraded, the
 * native CountTraded). The land caravans start in tradeSpawn.js (TraderSpawnUpdate, land branch). Money follows the
 * native per-load rule: a load taken by a trader credits the sell price to the treasury and the year's trade income
 * (StorageTradeExport), a load left by a trader charges the buy price to the treasury and the trade expense
 * (StorageTradeImport, FinancePayForImport). The trade ships and their docks are in walkerTypes/tradeShips.js, their
 * pushers in walkerTypes/dockPushers.js and the yard trade of the ships in tradeYards.js.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { RESOURCE_COUNT, adjustedLimit, raTradeValues } from "./empire.js";
import { TradeMode } from "./empireTrade.js";
import { countTraded } from "./empireTrade.js";
import { countTraderTrade } from "./traderRecords.js";
import { setTreasury } from "./finance.js";
import { adjustByPercentage } from "./percentage.js";
import { spawnTradeCaravans } from "./tradeSpawn.js";
import {
  GOLD_RESOURCE, storageDeliver, storageWithdraw, storageAccepts, storageyardResourceAmount, storageResourceLimit,
  storageRootOf,
} from "./storage.js";

/** Goods moved by one trade: the native LoadAmount (WarehouseTrade.c). */
export const TRADE_LOAD = 100;
/** Percentage of a sale price while the RA exports bonus lasts (WarehouseTrade.c ExportBonusPercent, ShipSellFromYard). */
const EXPORT_BONUS_PERCENT = 150;

/**
 * Price of a resource in the trade table (state.trade.prices: buy at resource * 2, sell at resource * 2 + 1).
 * @param {{trade?: {prices?: number[]}}} state city state with the scenario trade table
 * @param {number} resource resource id
 * @param {boolean} sell true for the sell price (the city's income), false for the buy price (the city's cost)
 * @returns {number} the price, or 0 when the table or resource is missing
 */
export function tradePrice(state, resource, sell) {
  const prices = state.trade?.prices;
  if (!prices || resource <= 0) return 0;
  return prices[resource * 2 + (sell ? 1 : 0)] ?? 0;
}

/**
 * Income of a sale to a trader (StorageTradeExport, ShipSellFromYard): the treasury and the year's trade income
 * rise by the price, raised by the RA exports bonus while its months last.
 * @param {{city: Object}} state city state
 * @param {number} price sell price of one load
 * @returns {void}
 */
export function creditTradeSale(state, price) {
  const city = state.city;
  if (!city) return;
  const bonus = (city.raExportsBonusMonths ?? 0) >= 1;
  const amount = (bonus ? adjustByPercentage(price, EXPORT_BONUS_PERCENT) : price) | 0;
  setTreasury(state, city.treasury + amount);
  city.tradeIncomeCurrentYear = ((city.tradeIncomeCurrentYear ?? 0) + amount) >>> 0;
}

/**
 * Cost of a purchase from a trader (FinancePayForImport): the treasury and the year's trade expense take the price.
 * @param {{city: Object}} state city state
 * @param {number} price buy price of one load
 * @returns {void}
 */
export function chargeTradePurchase(state, price) {
  const city = state.city;
  if (!city) return;
  setTreasury(state, city.treasury - price);
  city.tradeExpenseCurrentYear = ((city.tradeExpenseCurrentYear ?? 0) + price) >>> 0;
}

/**
 * Creates the trade counters of a city: goods bought and sold per resource, and the last year's totals.
 * @returns {{bought: number[], sold: number[], lastYearBought: number, lastYearSold: number}} the counters
 */
export function createTradeStats() {
  return {
    bought: new Array(RESOURCE_COUNT).fill(0),
    sold: new Array(RESOURCE_COUNT).fill(0),
    lastYearBought: 0,
    lastYearSold: 0,
  };
}

/**
 * Returns the trade counters of the state, creating them on first use.
 * @param {Object} state city state
 * @returns {ReturnType<typeof createTradeStats>} the counters
 */
export function ensureTradeStats(state) {
  state.tradeStats ??= createTradeStats();
  return state.tradeStats;
}

/** First resource id the yards no longer store (native ResourceStorableEnd) and the unused resource id (UnusedResource). */
const STORABLE_END = 36;
const UNUSED_RESOURCE = 27;
/** Goods in one percent step of the trade amount setting (native tradeAmountHundreds * 100). */
const HUNDRED = 100;
/** Links of a yard that the native export walk follows (native YardRooms). */
const YARD_ROOMS = 8;

/**
 * Tells whether a trader may export a resource from the city (native WalkerPhraseTradeCanExport): the trade status is
 * export or export surplus, the resource is a storable one, the route quota of the trader is not used up, the stock is
 * above the kept amount and the trading city buys the resource. Without an empire city for the trader the route quota and
 * the buy list cannot be read, and only the status and stock rules apply.
 * @param {Object} state city state with city.tradeStatus, city.resourcesStored and the empire data
 * @param {{tradeCityId?: number}} walker the trader walker
 * @param {number} resource resource id
 * @returns {boolean} true when the resource may be exported
 */
export function tradeCanExport(state, walker, resource) {
  const city = state.city;
  const status = city?.tradeStatus?.[resource] ?? TradeMode.none;
  if (status !== TradeMode.export && status !== TradeMode.exportSurplus) return false;
  if (resource === UNUSED_RESOURCE || resource <= 0 || resource >= STORABLE_END) return false;
  const empire = state.empire;
  const tradingCity = walker?.tradeCityId ? empire?.objects?.[walker.tradeCityId] : null;
  if (tradingCity && empire.limits) {
    const quota = adjustedLimit(tradingCity, empire.limits, resource, raTradeValues(state));
    if ((empire.traded?.[tradingCity.routeId]?.[resource] ?? 0) >= quota) return false;
  }
  const stock = city.resourcesStored?.[resource] ?? 0;
  if (status === TradeMode.export) {
    if (stock <= (city.tradeAmountHundreds?.[resource] ?? 0) * HUNDRED) return false;
  } else if (stock <= (state.exportKeep?.[resource] ?? 0)) {
    return false;
  }
  return !tradingCity || !tradingCity.bought || tradingCity.bought.includes(resource);
}

/**
 * Finds the resource with the largest stock in a yard that the city may still export (not gold).
 * @param {Object} state city state
 * @param {number} yardId any part of the storage
 * @returns {number} the resource id, or 0 when the yard holds nothing to export
 */
export function largestYardStock(state, yardId) {
  const root = storageRootOf(state, yardId);
  let best = 0;
  let bestAmount = 0;
  for (let resource = 1; resource < RESOURCE_COUNT; resource += 1) {
    if (resource === GOLD_RESOURCE) continue;
    const amount = storageyardResourceAmount(state, root, resource);
    if (amount > bestAmount) {
      best = resource;
      bestAmount = amount;
    }
  }
  return best;
}

/**
 * Finds the resource a trader takes from a yard (native StorageTradeExport): the walk over the rooms keeps the last room
 * that holds goods the trader may export; when the yard holds less than a whole load of that room's resource the walk
 * ends at once with nothing.
 * @param {Object} state city state
 * @param {number} yardId any part of the storage
 * @param {{tradeCityId?: number}} [walker] the trader (its trading city limits the resources)
 * @returns {number} the resource id, or 0 when no whole load can be taken
 */
export function exportableResource(state, yardId, walker = {}) {
  const root = storageRootOf(state, yardId);
  let resource = 0;
  let node = root;
  for (let index = 0; index < YARD_ROOMS; index += 1) {
    node = state.buildings[node]?.nextPartBuildingId ?? 0;
    if (node <= 0) continue;
    const room = state.buildings[node];
    if (!(room?.storedAmount > 0) || !tradeCanExport(state, walker, room.subtype)) continue;
    if (storageyardResourceAmount(state, root, room.subtype) < TRADE_LOAD) return 0;
    resource = room.subtype;
  }
  return resource;
}

/**
 * Tells whether a yard takes a whole load of a resource: it accepts the resource and has room for TRADE_LOAD goods
 * (WarehouseTrade.c CityUndoStorageDeliver must return the full LoadAmount).
 * @param {Object} state city state
 * @param {number} yardId any part of the storage
 * @param {number} resource resource id
 * @returns {boolean} true when the whole load fits
 */
export function loadFits(state, yardId, resource) {
  const root = storageRootOf(state, yardId);
  return storageAccepts(state, root, resource)
    && storageResourceLimit(state, root, resource) - storageyardResourceAmount(state, root, resource) >= TRADE_LOAD;
}

/**
 * Finds the nearest storage room in use with road access that holds goods or accepts the walker's goods.
 * @param {Object} state city state
 * @param {{x: number, y: number, tradeResource?: number}} walker walker record (position and carried resource)
 * @param {number} [exclude=0] building id to skip (0 skips none)
 * @returns {number} the building id of the yard, or 0 when none
 */
export function findTradeYard(state, walker, exclude = 0) {
  let best = 0;
  let bestDistance = Infinity;
  for (let id = 1; state.buildings && id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!building || id === exclude || building.state !== BuildingState.InUse) continue;
    if (building.buildingType !== BuildingType.StorageRoom || !building.hasRoadAccess) continue;
    const usable = exportableResource(state, id, walker) !== 0
      || (walker.tradeResource > 0 && loadFits(state, id, walker.tradeResource));
    if (!usable) continue;
    const distance = Math.abs(building.x - walker.x) + Math.abs(building.y - walker.y);
    if (distance < bestDistance) {
      best = id;
      bestDistance = distance;
    }
  }
  return best;
}

/**
 * Trade hooks for the trader walkers (the hook names of walkerTypes/traders.js). Each hook takes the state first.
 * yardSearch returns a yard id or 0; storageCanExport and storageCanImport return 1 or 0; tradeExport and
 * tradeImport return a resource id or 0; recordBought and recordSold count one trade.
 */
export const TRADE_HOOKS = Object.freeze({
  /**
   * Yard search for a trader (yardSearch hook).
   * @param {Object} state city state
   * @param {Object} walker trader walker
   * @param {number} _cityId trade city id (unused; the route tables are not ported)
   * @param {number} exclude building id to skip
   * @returns {number} the yard id or 0
   */
  yardSearch(state, walker, _cityId, exclude) {
    return findTradeYard(state, walker, exclude > 0 ? exclude : 0);
  },
  /**
   * Tells whether the yard has a resource to export (storageCanExport hook).
   * @param {Object} state city state
   * @param {Object} walker trader walker
   * @param {number} yardId yard id
   * @returns {number} 1 when goods can be bought, else 0
   */
  storageCanExport(state, walker, yardId) {
    return exportableResource(state, yardId, walker) !== 0 ? 1 : 0;
  },
  /**
   * Tells whether the yard accepts the goods the trader carries (storageCanImport hook).
   * @param {Object} state city state
   * @param {{tradeResource?: number}} walker trader walker
   * @param {number} yardId yard id
   * @returns {number} 1 when goods can be sold, else 0
   */
  storageCanImport(state, walker, yardId) {
    return walker.tradeResource > 0 && loadFits(state, yardId, walker.tradeResource) ? 1 : 0;
  },
  /**
   * Takes one load from the yard (tradeExport hook).
   * @param {Object} state city state
   * @param {Object} walker trader walker
   * @param {number} yardId yard id
   * @returns {number} the resource taken, or 0
   */
  tradeExport(state, walker, yardId) {
    const resource = exportableResource(state, yardId, walker);
    if (!resource) return 0;
    const root = storageRootOf(state, yardId);
    storageWithdraw(state, root, resource, TRADE_LOAD);
    creditTradeSale(state, tradePrice(state, resource, true));
    return resource;
  },
  /**
   * Leaves one load of the carried resource in the yard (tradeImport hook).
   * @param {Object} state city state
   * @param {{tradeResource?: number}} walker trader walker
   * @param {number} yardId yard id
   * @returns {number} the resource left, or 0
   */
  tradeImport(state, walker, yardId) {
    const resource = walker.tradeResource ?? 0;
    if (!resource || !loadFits(state, yardId, resource)) return 0;
    if (storageDeliver(state, yardId, resource, TRADE_LOAD) < TRADE_LOAD) return 0;
    walker.tradeResource = 0;
    chargeTradePurchase(state, tradePrice(state, resource, false));
    return resource;
  },
  /**
   * Counts one good bought (recordBought hook) and the route's traded count.
   * @param {Object} state city state
   * @param {{tradeCityId?: number}} walker trader walker
   * @param {number} resource resource id
   * @returns {void}
   */
  recordBought(state, walker, resource) {
    if (resource > 0 && resource < RESOURCE_COUNT) ensureTradeStats(state).bought[resource] += 1;
    countTraderTrade(state, walker, resource, true);
    if (walker.tradeCityId) countTraded(state, walker.tradeCityId, resource);
  },
  /**
   * Counts one good sold (recordSold hook) and the route's traded count.
   * @param {Object} state city state
   * @param {{tradeCityId?: number}} walker trader walker
   * @param {number} resource resource id
   * @returns {void}
   */
  recordSold(state, walker, resource) {
    if (resource > 0 && resource < RESOURCE_COUNT) ensureTradeStats(state).sold[resource] += 1;
    countTraderTrade(state, walker, resource, false);
    if (walker.tradeCityId) countTraded(state, walker.tradeCityId, resource);
  },
});

/**
 * Caravan donkey follow hook (walkerHooks.follow): the donkey walks to its leader's tile.
 * @param {Object} state city state with buildings
 * @param {{destinationX: number, destinationY: number}} walker donkey walker
 * @param {number} leaderId walker id of the leader
 * @returns {void}
 */
export function followLeader(state, walker, leaderId) {
  const leader = state.walkers?.[leaderId];
  if (!leader) return;
  walker.destinationX = leader.x;
  walker.destinationY = leader.y;
}

/**
 * Trade tick (TickStepTraders): installs the trade hooks and the donkey follow hook on the state when absent, then
 * runs the land caravan spawn (tradeSpawn.js). Sea trade is not ported (see the header).
 * @param {Object} state city state
 * @returns {void}
 */
export function stepTraders(state) {
  state.tradeHooks ??= TRADE_HOOKS;
  ensureTradeStats(state);
  state.walkerHooks ??= {};
  state.walkerHooks.follow ??= followLeader;
  spawnTradeCaravans(state);
}

/**
 * Yearly trade reset (YearlyTrade): moves the year's counts to lastYear and clears them.
 * @param {Object} state city state
 * @returns {{bought: number, sold: number}} the totals of the year that ended
 */
export function yearlyTrade(state) {
  const stats = ensureTradeStats(state);
  const bought = stats.bought.reduce((sum, n) => sum + n, 0);
  const sold = stats.sold.reduce((sum, n) => sum + n, 0);
  stats.lastYearBought = bought;
  stats.lastYearSold = sold;
  stats.bought.fill(0);
  stats.sold.fill(0);
  return { bought, sold };
}
