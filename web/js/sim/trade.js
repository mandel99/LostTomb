/**
 * Trade with the storage yards: the trade hooks that the trader walkers (walkerTypes/traders.js) call, the trade
 * counters per resource and the yearly reset. A caravan or trade ship takes one load of a yard's largest stock
 * (tradeExport) and leaves its goods (tradeImport, the resource of the player's caravan import cursor).
 * Original owners: game/walker/TraderLive.c (CaravanTrade, NativeTrade, CountTraded), game/commerce/TraderSpawn.c,
 * game/commerce/StorageQueries.c and game/commerce/EmpireQueries.c (EmpireCityResetYearlyTradeAmounts).
 * The load size is the native LoadAmount (TRADE_LOAD, 100 goods); a load is taken or left only when the whole load
 * fits (WarehouseTrade.c). The resource a trader takes follows StorageTradeExport: the last stocked room of the yard whose
 * resource the trader may export (tradeCanExport, native WalkerPhraseTradeCanExport). The export keep table of the
 * exportSurplus and import as needed statuses is state.exportKeep (exportKeep.js, TickStepExportKeep). The native yard
 * search of the land traders is traderYardSearch (tradeYards.js, TraderYardSearch). The trade ships use the native
 * yard searches and loads of tradeYards.js. Each counted trade also adds one to the route's traded table (empireTrade.js countTraded, the
 * native CountTraded). The land caravans start in tradeSpawn.js (TraderSpawnUpdate, land branch). Money follows the
 * native per-load rule: a load taken by a trader credits the sell price to the treasury and the year's trade income
 * (StorageTradeExport), a load left by a trader charges the buy price to the treasury and the trade expense
 * (StorageTradeImport, FinancePayForImport). The trade ships and their docks are in walkerTypes/tradeShips.js, their
 * pushers in walkerTypes/dockPushers.js and the yard trade of the ships in tradeYards.js.
 */
import { RESOURCE_COUNT, adjustedLimit, cityBuys, cityObject, empireCityList, raTradeValues } from "./empire.js";
import { TradeMode } from "./empireTrade.js";
import { countTraded } from "./empireTrade.js";
import { countTraderTrade } from "./traderRecords.js";
import { setTreasury } from "./finance.js";
import { adjustByPercentage } from "./percentage.js";
import { spawnTradeCaravans } from "./tradeSpawn.js";
import { tradeCanImport, traderYardSearch, yardCanExportToTrader, yardCanImportFromTrader } from "./tradeYards.js";
import {
  GOLD_RESOURCE, storageDeliver, storageWithdraw, storageyardResourceAmount,
  storageRootOf, isStorageYard,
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
/** First value of the caravan import cursors (Grain, set by the new game setup). */
const FIRST_CARAVAN_RESOURCE = 1;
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
  if (resource === UNUSED_RESOURCE || resource < 0 || resource >= STORABLE_END) return false;
  const empire = state.empire;
  const tradingCity = cityObject(empire, walker?.tradeCityId ?? 0);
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
  return !tradingCity || cityBuys(empire, tradingCity, resource);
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
 * Moves a caravan import cursor to the next storable resource, from the last one back to the first (native
 * NextCaravanResource).
 * @param {Object} city city record
 * @param {"caravanImportResource"|"caravanBackupImportResource"} field cursor field
 * @returns {number} the resource the cursor named before the move
 */
function nextCaravanResource(city, field) {
  const value = city[field];
  city[field] = value + 1 >= STORABLE_END ? 1 : value + 1;
  return value;
}

/**
 * Trade hooks for the trader walkers (the hook names of walkerTypes/traders.js). Each hook takes the state first.
 * yardSearch returns the yard with its road tile, or null; storageCanExport and storageCanImport return 1 or 0; tradeExport and
 * tradeImport return a resource id or 0; recordBought and recordSold count one trade.
 */
export const TRADE_HOOKS = Object.freeze({
  /**
   * Yard search for a trader (yardSearch hook).
   * @param {Object} state city state
   * @param {Object} walker trader walker
   * @param {number} cityId trade city id (empire city id)
   * @param {number} region region argument of the trader (0 or -1, native TraderYardSearch region)
   * @returns {{yard: number, x: number, y: number}|null} the yard and the road tile the search left, or null
   */
  yardSearch(state, walker, cityId, region) {
    return traderYardSearch(state, walker, walker.x, walker.y, cityId, region);
  },
  /**
   * Tells whether the yard has a resource to export (storageCanExport hook).
   * @param {Object} state city state
   * @param {Object} walker trader walker
   * @param {number} yardId yard id
   * @param {number} [trader] trading city id (the trader's own when omitted)
   * @returns {number} 1 when goods can be bought, else 0
   */
  storageCanExport(state, walker, yardId, trader = walker.tradeCityId ?? 0) {
    return yardCanExportToTrader(state, walker, yardId, trader) ? 1 : 0;
  },
  /**
   * Tells whether the yard takes an import of the trader (storageCanImport hook).
   * @param {Object} state city state
   * @param {Object} walker trader walker
   * @param {number} yardId yard id
   * @param {number} [trader] trading city id (the trader's own when omitted)
   * @returns {number} 1 when goods can be sold, else 0
   */
  storageCanImport(state, walker, yardId, trader = walker.tradeCityId ?? 0) {
    return yardCanImportFromTrader(state, walker, yardId, trader) ? 1 : 0;
  },
  /**
   * Takes one load from the yard (tradeExport hook, native StorageTradeExport).
   * @param {Object} state city state
   * @param {Object} walker trader walker
   * @param {number} yardId yard id
   * @param {number} [trader] trading city id (the trader's own when omitted; a native trader passes 0)
   * @returns {number} the resource taken, or 0
   */
  tradeExport(state, walker, yardId, trader = walker.tradeCityId ?? 0) {
    if (!isStorageYard(state.buildings[yardId])) return 0;
    const resource = exportableResource(state, yardId, { tradeCityId: trader });
    if (!resource) return 0;
    const root = storageRootOf(state, yardId);
    storageWithdraw(state, root, resource, TRADE_LOAD);
    creditTradeSale(state, tradePrice(state, resource, true));
    return resource;
  },
  /**
   * Leaves one load in the yard (tradeImport hook, native StorageTradeImport): the caravan import cursor moves to the
   * first resource the player may import from the trader and that load is delivered and paid. When the yard does not take
   * it, the backup cursor looks for another importable resource, while the main cursor still names the delivered one.
   * @param {Object} state city state
   * @param {{tradeCityId?: number}} walker trader walker
   * @param {number} yardId yard id
   * @param {number} [trader] trading city id (the trader's own when omitted)
   * @returns {number} the resource left, or 0
   */
  tradeImport(state, walker, yardId, trader = walker.tradeCityId ?? 0) {
    const city = state.city;
    if (!isStorageYard(state.buildings[yardId])) return 0;
    city.caravanImportResource ??= FIRST_CARAVAN_RESOURCE;
    city.caravanBackupImportResource ??= FIRST_CARAVAN_RESOURCE;
    const deliverNext = () => {
      const resource = nextCaravanResource(city, "caravanImportResource");
      if (storageDeliver(state, yardId, resource, TRADE_LOAD) !== TRADE_LOAD) return 0;
      chargeTradePurchase(state, tradePrice(state, resource, false));
      return resource;
    };
    for (let attempt = 1; attempt < STORABLE_END; attempt += 1) {
      if (!tradeCanImport(state, trader, city.caravanImportResource)) {
        nextCaravanResource(city, "caravanImportResource");
        continue;
      }
      const first = deliverNext();
      if (first) return first;
      for (let backup = 1; backup < STORABLE_END; backup += 1) {
        nextCaravanResource(city, "caravanBackupImportResource");
        if (!tradeCanImport(state, trader, city.caravanBackupImportResource)) continue;
        const resource = deliverNext();
        if (resource) return resource;
      }
      return 0;
    }
    return 0;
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
 * Trade tick (TickStepTraders): installs the trade hooks on the state when absent, then runs the land caravan and sea ship spawn (tradeSpawn.js).
 * @param {Object} state city state
 * @returns {void}
 */
export function stepTraders(state) {
  state.tradeHooks ??= TRADE_HOOKS;
  ensureTradeStats(state);
  spawnTradeCaravans(state);
}

/**
 * Clears the traded amounts of the routes of the open cities for the new year (native EmpireCityResetYearlyTradeAmounts), so the
 * yearly trade limits start again.
 * @param {{empire?: Object}} state city state with the empire data
 * @returns {void}
 */
export function resetRouteTrade(state) {
  const traded = state.empire?.traded;
  if (!traded) return;
  for (const { city } of empireCityList(state.empire)) {
    if (city.isOpen) traded[city.routeId]?.fill(0, 1, RESOURCE_COUNT);
  }
}

/**
 * Yearly trade reset (YearlyTrade): moves the year's counts to lastYear and clears them, with the traded amounts of the
 * open routes.
 * @param {Object} state city state
 * @returns {{bought: number, sold: number}} the totals of the year that ended
 */
export function yearlyTrade(state) {
  resetRouteTrade(state);
  const stats = ensureTradeStats(state);
  const bought = stats.bought.reduce((sum, n) => sum + n, 0);
  const sold = stats.sold.reduce((sum, n) => sum + n, 0);
  stats.lastYearBought = bought;
  stats.lastYearSold = sold;
  stats.bought.fill(0);
  stats.sold.fill(0);
  return { bought, sold };
}
