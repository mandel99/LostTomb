/**
 * Sea trade with the storage yards: the yard searches of the dock pushers, the import capacity of a yard and the
 * buying and selling of a ship's loads. A docked trade ship unloads its imports into a yard that the player wants them
 * in (importYardSearch, shipBuyIntoYard) and loads exports from a yard that holds them (exportYardSearch,
 * shipSellFromYard). The resource cursors of the player (state.city.tradeImportResource and tradeExportResource) rotate
 * through the resources at every search, so the pushers of a dock take turns over the goods.
 *
 * Original owners: game/commerce/ExportYardSearch.c (ExportYardSearch, ImportYardSearch), game/commerce/
 * YardImportCapacity.c (YardImportCapacity), game/commerce/ShipBuyFromYard.c (ShipBuyIntoYard), game/commerce/
 * ShipSellFromYard.c (ShipSellFromYard), game/ui/WalkerPhraseLive.c (WalkerPhraseTradeCanImport) and game/ui/
 * CityUndoLive.c (CityUndoStorageLimitExceeded).
 *
 * The goods kind of a yard bay is read from subtype, as the native record keeps it. A load is delivered by storageDeliver
 * (CityUndoStorageDeliver) and withdrawn by withdrawFromYardChain (StorageWithdraw); the pile images of the native are
 * not kept. The as-needed and surplus statuses compare with the export keep table (state.exportKeep, written by
 * exportKeep.js from the native TickStepExportKeep).
 */
import { BuildingState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { adjustedLimit, cityObject, citySells, raTradeValues, shipTradeCity } from "./empire.js";
import { TradeMode, countTraded } from "./empireTrade.js";
import { countTraderTrade } from "./traderRecords.js";
import { findRoadAccess } from "./walkerSpawn.js";
import { mapDistanceWithPenalty, withdrawFromYardChain, yardResourceAmount } from "./warehouseSearch.js";
import { storageRecordOf, storageDeliver, storageLimitExceeded } from "./storage.js";
import {
  TRADE_LOAD, chargeTradePurchase, creditTradeSale, tradeCanExport, tradePrice,
} from "./trade.js";
import { buildingIdsOf, typeGroup } from "./recordIndex.js";

/** Storage yards, plain and upgraded (isYard). */
const YARDS = typeGroup((type) => type === BuildingType.StorageYard || type === BuildingType.StorageYardUp);

/** First resource id after the storable ones (native ResourceStorableEnd). */
const STORABLE_END = 36;
/** Resource id of the unused slot (native UnusedResource). */
const UNUSED_RESOURCE = 27;
/** Worst yard score of a search (native best 10000) and the base score of a yard (native 32). */
const WORST_SCORE = 10000;
const BASE_SCORE = 32;
/** Part links followed by a yard search and a capacity count (native eight links). */
const YARD_LINKS = 8;
/** Treasury at or below which the player cannot import (WalkerPhraseTradeCanImport). */
const IMPORT_TREASURY_FLOOR = -5000;
/** Goods a yard part holds at most (native 400) and the part room of a yard (native 3200, eight parts of 400). */
const PART_CAPACITY = 400;
const YARD_ROOM = 3200;
/** Footprint size of the road access search of a yard that has none at its footprint (native 3). */
const YARD_ACCESS_SIZE = 3;
/** Score gains of the import search (native 8 for an empty part, 4 for a part with room of the resource). */
const EMPTY_PART_BONUS = 8;
const ROOM_PART_BONUS = 4;
/** Loads a ship takes from a yard at most (native 4 per visit and 12 held). */
const LOADS_PER_VISIT = 4;
export const SHIP_LOAD_LIMIT = 12;

/**
 * Tells whether a building is a storage yard (native StorageYard and StorageYardUp).
 * @param {{buildingType: number}} building building record
 * @returns {boolean} true for a yard
 */
function isYard(building) {
  return building.buildingType === BuildingType.StorageYard || building.buildingType === BuildingType.StorageYardUp;
}

/**
 * The player's trade status of a resource (native TradeState).
 * @param {Object} state city state
 * @param {number} resource resource id
 * @returns {number} the TradeMode value
 */
function tradeStatusOf(state, resource) {
  return state.city?.tradeStatus?.[resource] ?? TradeMode.none;
}

/**
 * Tells whether the player may import a resource from a trading city (native WalkerPhraseTradeCanImport): the treasury
 * is above the floor, the status is import or import as needed, the city sells the resource, the route quota of the
 * resource is not used up and the stock is below the amount the player wants.
 * @param {Object} state city state with city, empire and the optional exportKeep
 * @param {number} trader empire city id of the trading city (0 for none)
 * @param {number} resource resource id
 * @returns {boolean} true when the resource may be imported now
 */
export function tradeCanImport(state, trader, resource) {
  const city = state.city;
  if (!city || city.treasury <= IMPORT_TREASURY_FLOOR) return false;
  const status = tradeStatusOf(state, resource);
  if (status !== TradeMode.import && status !== TradeMode.importAsNeeded) return false;
  if (resource === UNUSED_RESOURCE || resource < 0 || resource >= STORABLE_END) return false;
  const empire = state.empire;
  const tradingCity = cityObject(empire, trader);
  if (!tradingCity || !citySells(empire, tradingCity, resource)) return false;
  if (empire.limits) {
    const quota = adjustedLimit(tradingCity, empire.limits, resource, raTradeValues(state));
    if ((empire.traded?.[tradingCity.routeId]?.[resource] ?? 0) >= quota) return false;
  }
  const stock = city.resourcesStored?.[resource] ?? 0;
  if (resource < ResourceId.Grain) return false;
  if (status === TradeMode.import) return stock < (city.tradeAmountHundreds?.[resource] ?? 0) * TRADE_LOAD;
  return stock < (state.exportKeep?.[resource] ?? 0);
}

/**
 * Loads of a resource a yard takes (native YardImportCapacity): none when the storage limit is passed, else the room of
 * the yard's parts, then the limits of the player's trade status (the amount wanted for an import, the keep table
 * otherwise).
 * @param {Object} state city state with buildings, storages and city
 * @param {number} yardId yard building id
 * @param {number} resource resource id
 * @param {number} amount goods the caller wants to unload
 * @returns {number} the loads (100 goods each) the yard takes
 */
export function yardImportCapacity(state, yardId, resource, amount) {
  const yard = state.buildings[yardId];
  if (!isYard(yard)) return 0;
  if (storageLimitExceeded(state, yardId, 0, resource) || storageLimitExceeded(state, yardId, amount, resource)) return 0;
  let stored = 0;
  let part = yardId;
  for (let link = 0; link < YARD_LINKS; link += 1) {
    part = state.buildings[part]?.nextPartBuildingId ?? 0;
    const stock = state.buildings[part]?.storedAmount ?? 0;
    if (stock > 0) stored += stock;
  }
  const room = YARD_ROOM - stored;
  let wanted = amount;
  if (room <= wanted) {
    wanted = room;
    if (room < TRADE_LOAD) return 0;
  }
  wanted = Math.trunc(wanted / TRADE_LOAD);
  const city = state.city;
  const traded = city.resourcesStored?.[resource] ?? 0;
  if (tradeStatusOf(state, resource) === TradeMode.import) {
    const quota = (city.tradeAmountHundreds?.[resource] ?? 0) * TRADE_LOAD;
    if (quota <= traded + wanted * TRADE_LOAD) return traded < quota ? Math.trunc((quota - traded) / TRADE_LOAD) : 0;
    return wanted;
  }
  const limit = state.exportKeep?.[resource] ?? 0;
  if (limit <= traded + wanted * TRADE_LOAD) {
    if (limit <= traded) return 0;
    wanted = Math.trunc((limit - traded) / TRADE_LOAD);
  }
  return wanted;
}

/**
 * Resolves the road tile a yard is entered from (the end of the yard searches): a yard with road access at its
 * footprint uses its stored access tile, any other looks for a road around a three tile footprint.
 * @param {Object} state city state with grids
 * @param {Object} yard yard building record
 * @returns {{x: number, y: number}|null} the road tile, or null when the yard has no road
 */
function yardRoad(state, yard) {
  if (yard.hasRoadAccess === 1) return { x: yard.roadAccessX, y: yard.roadAccessY };
  return findRoadAccess(state.grids, { x: yard.x, y: yard.y, size: YARD_ACCESS_SIZE }, state.mapOrigin ?? 0, state);
}

/**
 * Lists the yards a search may use: in use, a yard type with road access, a distance from the entry and the road
 * network of the dock.
 * @param {Object} state city state with buildings
 * @param {number} network road network of the dock
 * @returns {number[]} the yard ids in building order
 */
function searchableYards(state, network) {
  const ids = [];
  for (const id of buildingIdsOf(state, YARDS)) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !isYard(b) || !b.hasRoadAccess) continue;
    if (!((b.distanceFromEntry ?? 0) > 0) || (b.roadNetworkId ?? 0) !== (network ?? 0)) continue;
    ids.push(id);
  }
  return ids;
}

/**
 * Moves a resource cursor of the player to its next value (native AdvanceResource and AdvanceImport).
 * @param {Object} city player record
 * @param {"tradeExportResource"|"tradeImportResource"} field cursor field
 * @param {number} wrapTo value the cursor takes after the last resource
 * @returns {number} the new cursor value
 */
function advanceCursor(city, field, wrapTo) {
  const next = (city[field] ?? 0) + 1;
  city[field] = next >= STORABLE_END ? wrapTo : next;
  return city[field];
}

/**
 * Finds the best scored yard of a candidate list and its road tile (the end of both yard searches).
 * @param {Object} state city state
 * @param {number} bestId best yard id, 0 when none scored
 * @returns {{yard: number, x: number, y: number}|null} the yard and its road tile, or null
 */
function chosenYard(state, bestId) {
  if (!bestId) return null;
  const road = yardRoad(state, state.buildings[bestId]);
  return road ? { yard: bestId, x: road.x, y: road.y } : null;
}

/**
 * Finds the yard that supplies a ship's export (native ExportYardSearch): the export cursor moves to the next resource
 * the ship's city buys, and the yard on the dock's network with a load of it whose parts hold the most of it and that is
 * nearest wins.
 * @param {Object} state city state with buildings, city and empire
 * @param {number} x searcher column (the pusher's tile)
 * @param {number} y searcher row
 * @param {number} trader empire city id of the trading city
 * @param {number} region distance from the entry of the dock (the region of the searcher)
 * @param {number} network road network of the dock
 * @returns {{yard: number, x: number, y: number}|null} the yard and its road tile, or null when no yard supplies a load
 */
export function exportYardSearch(state, x, y, trader, region, network) {
  const city = state.city;
  advanceCursor(city, "tradeExportResource", 1);
  const exportable = new Array(STORABLE_END).fill(false);
  for (let resource = 1; resource < STORABLE_END; resource += 1) {
    exportable[resource] = tradeCanExport(state, { tradeCityId: trader }, resource);
  }
  for (let tries = 1; tries < STORABLE_END && !exportable[city.tradeExportResource]; tries += 1) {
    advanceCursor(city, "tradeExportResource", 1);
  }
  const resource = city.tradeExportResource;
  if (!exportable[resource]) return null;
  let best = WORST_SCORE;
  let bestId = 0;
  for (const id of searchableYards(state, network)) {
    if (yardResourceAmount(state, id, resource) < TRADE_LOAD) continue;
    let score = BASE_SCORE;
    let part = id;
    for (let link = 0; link < YARD_LINKS; link += 1) {
      part = state.buildings[part]?.nextPartBuildingId ?? 0;
      const room = state.buildings[part];
      if (part !== 0 && room && room.subtype === resource && room.storedAmount > 0) score -= 1;
    }
    if (score >= BASE_SCORE) continue;
    score += mapDistanceWithPenalty(state.buildings[id].x, state.buildings[id].y, x, y, region,
      state.buildings[id].distanceFromEntry);
    if (score < best) {
      best = score;
      bestId = id;
    }
  }
  return chosenYard(state, bestId);
}

/**
 * Finds the yard that takes a ship's import (native ImportYardSearch): the import cursor moves to the next resource
 * the player may import from the ship's city; a yard with workers whose storage policy takes the resource and that has
 * room for a load scores by the empty parts and the parts with room of the resource, then by the distance.
 * @param {Object} state city state with buildings, storages, city and empire
 * @param {number} x searcher column (the pusher's tile)
 * @param {number} y searcher row
 * @param {number} trader empire city id of the trading city
 * @param {number} region distance from the entry of the dock
 * @param {number} network road network of the dock
 * @returns {{yard: number, x: number, y: number}|null} the yard and its road tile, or null when no yard takes a load
 */
export function importYardSearch(state, x, y, trader, region, network) {
  const city = state.city;
  advanceCursor(city, "tradeImportResource", ResourceId.Grain);
  const importable = new Array(STORABLE_END).fill(false);
  for (let resource = 1; resource < STORABLE_END; resource += 1) {
    importable[resource] = tradeCanImport(state, trader, resource);
  }
  for (let tries = 1; tries < STORABLE_END && !importable[city.tradeImportResource]; tries += 1) {
    advanceCursor(city, "tradeImportResource", ResourceId.Grain);
  }
  const resource = city.tradeImportResource;
  if (!importable[resource]) return null;
  let best = WORST_SCORE;
  let bestId = 0;
  for (const id of searchableYards(state, network)) {
    const yard = state.buildings[id];
    if (!(yard.numWorkers > 0)) continue;
    const record = storageRecordOf(state, yard);
    const policy = record?.resourceState?.[resource] ?? 0;
    if (policy !== 0 && policy !== 2) continue;
    const limit = policy === 0 ? record?.acceptAmount?.[resource] ?? 0 : record?.getAmount?.[resource] ?? 0;
    if (yardResourceAmount(state, id, resource) >= limit || yardImportCapacity(state, id, resource, PART_CAPACITY) === 0) continue;
    let score = BASE_SCORE;
    let part = id;
    for (let link = 0; link < YARD_LINKS; link += 1) {
      part = state.buildings[part]?.nextPartBuildingId ?? 0;
      const room = state.buildings[part];
      if ((room?.subtype ?? 0) === 0) score -= EMPTY_PART_BONUS;
      if (part !== 0 && room && room.subtype === resource && room.storedAmount < PART_CAPACITY) score -= ROOM_PART_BONUS;
    }
    if (score >= BASE_SCORE) continue;
    score += mapDistanceWithPenalty(yard.x, yard.y, x, y, region, yard.distanceFromEntry);
    if (score < best) {
      best = score;
      bestId = id;
    }
  }
  return chosenYard(state, bestId);
}

/** Loads a land trader holds or has sold at most before it stops buying or selling (native tradeLoadsHeld above 7). */
const TRADER_LOAD_LIMIT = 7;
/** Policy value of a yard bay order that refuses the goods (native StorageOrderRefuse). */
const ORDER_REFUSE = 1;
/** Policy value of a bay order that only gets the goods (native 3). */
const ORDER_GET = 3;
/** Score gains of the land trader search: part holding a resource it buys, empty part and part with room of the wanted one. */
const TRADER_EXPORT_PART_BONUS = 4;
const TRADER_EMPTY_PART_BONUS = 16;
const TRADER_ROOM_PART_BONUS = 8;
/** Number of whole loads below which a yard bay is not full (native 8 sold loads end the import). */
const TRADER_SOLD_LIMIT = 8;

/**
 * Tells whether a yard has a resource a trader may take (native WalkerPhraseStorageCanExport): the yard is a storage yard,
 * the trader holds fewer than eight loads and a bay of the eight links holds a resource the trader may export with a
 * whole load in the yard.
 * @param {Object} state city state
 * @param {Object} walker trader walker (tradeLoadsHeld)
 * @param {number} yardId yard building id
 * @param {number} trader empire city id of the trading city
 * @returns {boolean} true when the yard can supply a load
 */
export function yardCanExportToTrader(state, walker, yardId, trader) {
  if (!isYard(state.buildings[yardId] ?? {}) || (walker.tradeLoadsHeld ?? 0) >= TRADER_SOLD_LIMIT) return false;
  let node = yardId;
  for (let link = 0; link < YARD_LINKS; link += 1) {
    node = state.buildings[node]?.nextPartBuildingId ?? 0;
    if (node <= 0) continue;
    const bay = state.buildings[node];
    if (!(bay.storedAmount > 0)) continue;
    if (tradeCanExport(state, { tradeCityId: trader }, bay.subtype) && yardResourceAmount(state, yardId, bay.subtype) >= TRADE_LOAD) return true;
  }
  return false;
}

/**
 * Tells whether a yard can take goods from a trader (native WalkerPhraseStorageCanImport): the trader has sold fewer than
 * eight loads (carriedAmount), at least one resource passes the yard's order and limits and the player's import rules,
 * the player's caravan import cursor is moved to a resource the yard does not refuse and the player may import, and a
 * bay of the eight links is empty or holds an importable resource below a full bay.
 * @param {Object} state city state with city, storages and buildings
 * @param {Object} walker trader walker (carriedAmount)
 * @param {number} yardId yard building id
 * @param {number} trader empire city id of the trading city
 * @returns {boolean} true when the yard can take a load
 */
export function yardCanImportFromTrader(state, walker, yardId, trader) {
  const yard = state.buildings[yardId];
  if (!isYard(yard ?? {}) || (walker.carriedAmount ?? 0) >= TRADER_SOLD_LIMIT) return false;
  const orders = storageRecordOf(state, yard)?.resourceState ?? [];
  let eligible = 0;
  for (let resource = ResourceId.Grain; resource < STORABLE_END; resource += 1) {
    const policy = orders[resource] ?? 0;
    if (policy !== ORDER_REFUSE && policy !== ORDER_GET && !storageLimitExceeded(state, yardId, 0, resource)
      && !storageLimitExceeded(state, yardId, TRADE_LOAD, resource) && tradeCanImport(state, trader, resource)) eligible += 1;
  }
  if (eligible <= 0) return false;
  const city = state.city;
  const cursor = city.caravanImportResource ?? ResourceId.Grain;
  city.caravanImportResource = cursor;
  if ((orders[city.caravanImportResource] ?? 0) === ORDER_REFUSE || !tradeCanImport(state, trader, city.caravanImportResource)) {
    let tries = 1;
    for (; tries < STORABLE_END; tries += 1) {
      city.caravanImportResource += 1;
      if (city.caravanImportResource >= STORABLE_END) city.caravanImportResource = 1;
      if ((orders[city.caravanImportResource] ?? 0) !== ORDER_REFUSE && tradeCanImport(state, trader, city.caravanImportResource)) break;
    }
    if (tries === STORABLE_END) return false;
  }
  let node = yardId;
  for (let link = 0; link < YARD_LINKS; link += 1) {
    node = state.buildings[node]?.nextPartBuildingId ?? 0;
    if (node <= 0) continue;
    const bay = state.buildings[node];
    const amount = bay.storedAmount ?? 0;
    if (amount < PART_CAPACITY && (amount === 0 || tradeCanImport(state, trader, bay.subtype))) return true;
  }
  return false;
}

/**
 * Finds the yard a land trader visits (native TraderYardSearch): staffed yards with road access that can supply or take
 * goods of the trader score 32 minus 4 per bay holding a resource the trader buys and, for a yard that wants the
 * trader's goods, 16 per empty bay and 8 per bay holding the player's caravan import resource below a full bay, plus the
 * distance; the lowest score wins, and the yard needs a road tile (its stored access, or a search around three tiles).
 * @param {Object} state city state with buildings, storages, city and empire
 * @param {Object} walker trader walker (tradeLoadsHeld, carriedAmount)
 * @param {number} x walker column
 * @param {number} y walker row
 * @param {number} trader empire city id of the trading city
 * @param {number} region region of the searcher (0 or -1 as the trader passes it)
 * @returns {{yard: number, x: number, y: number}|null} the yard and its road tile, or null when no yard fits
 */
export function traderYardSearch(state, walker, x, y, trader, region) {
  const city = state.city;
  const exportable = new Array(STORABLE_END).fill(false);
  const importable = new Array(STORABLE_END).fill(false);
  let importCount = 0;
  for (let resource = 1; resource < STORABLE_END; resource += 1) {
    exportable[resource] = tradeCanExport(state, { tradeCityId: trader }, resource) && (walker.tradeLoadsHeld ?? 0) <= TRADER_LOAD_LIMIT;
    importable[resource] = trader !== 0 && tradeCanImport(state, trader, resource) && (walker.carriedAmount ?? 0) <= TRADER_LOAD_LIMIT;
  }
  for (let resource = 1; resource < STORABLE_END; resource += 1) if (importable[resource]) importCount += 1;
  let best = WORST_SCORE;
  let bestId = 0;
  for (const id of buildingIdsOf(state, YARDS)) {
    const yard = state.buildings[id];
    if (!yard || yard.state !== BuildingState.InUse || !isYard(yard) || !yard.hasRoadAccess) continue;
    if (!((yard.distanceFromEntry ?? 0) > 0) || !yard.numWorkers) continue;
    const orders = storageRecordOf(state, yard)?.resourceState ?? [];
    if (!yardCanImportFromTrader(state, walker, id, trader) && !yardCanExportToTrader(state, walker, id, trader)) continue;
    let wanted = 0;
    for (let resource = 1; resource < STORABLE_END; resource += 1) {
      const policy = orders[resource] ?? 0;
      if (policy !== ORDER_REFUSE && policy !== ORDER_GET && tradeCanImport(state, trader, resource)) wanted += 1;
    }
    let score = BASE_SCORE;
    let part = id;
    for (let link = 0; link < YARD_LINKS; link += 1) {
      part = state.buildings[part]?.nextPartBuildingId ?? 0;
      const bay = state.buildings[part];
      if (part !== 0 && exportable[bay?.subtype ?? 0]) score -= TRADER_EXPORT_PART_BONUS;
      if (importCount !== 0 && wanted !== 0 && !storageRecordOf(state, yard)?.emptyAll) {
        let tries = 1;
        for (;;) {
          const next = (city.caravanImportResource ?? ResourceId.Grain) + 1;
          city.caravanImportResource = next > STORABLE_END - 1 ? 1 : next;
          if ((orders[city.caravanImportResource] ?? 0) !== ORDER_REFUSE) break;
          tries += 1;
          if (tries >= STORABLE_END) break;
        }
        if ((orders[city.caravanImportResource] ?? 0) !== ORDER_REFUSE) {
          const held = bay?.subtype ?? 0;
          if (held === 0) score -= TRADER_EMPTY_PART_BONUS;
          if (part !== 0 && importable[held] && bay.storedAmount < PART_CAPACITY && held === city.caravanImportResource) score -= TRADER_ROOM_PART_BONUS;
        }
      }
    }
    if (score >= BASE_SCORE) continue;
    score += mapDistanceWithPenalty(yard.x, yard.y, x, y, region, yard.distanceFromEntry);
    if (score < best) {
      best = score;
      bestId = id;
    }
  }
  return chosenYard(state, bestId);
}

/**
 * Route quota left of a resource for the ship's city, in goods (native routeLimits adjusted by the RA gods minus
 * routeTraded, times one load).
 * @param {Object} state city state with empire
 * @param {Object} tradingCity empire object of the ship's city
 * @param {number} resource resource id
 * @returns {number} goods left of the quota
 */
function routeQuotaLeft(state, tradingCity, resource) {
  const limit = adjustedLimit(tradingCity, state.empire.limits ?? [], resource, raTradeValues(state));
  return (limit - (state.empire.traded?.[tradingCity.routeId]?.[resource] ?? 0)) * TRADE_LOAD;
}

/**
 * Unloads a ship's import into a yard (native ShipBuyIntoYard): the loads are the yard capacity within the route quota
 * (at most four), reduced by the ship's import balance; each load is delivered, paid at the buy price and counted on the
 * route and on the ship's trader record.
 * @param {Object} state city state with buildings, walkers, city and empire
 * @param {number} yardId destination yard building id
 * @param {number} resource resource id
 * @param {number} cityId empire city id of the ship's city
 * @param {Object} ship trade ship walker (shipImportBalance holds the import balance)
 * @returns {boolean} true when at least one load was unloaded
 */
export function shipBuyIntoYard(state, yardId, resource, cityId, ship) {
  const yard = state.buildings[yardId];
  if (!yard || !isYard(yard)) return false;
  const tradingCity = shipTradeCity(state.empire, cityId);
  if (!tradingCity) return false;
  let limit = routeQuotaLeft(state, tradingCity, resource);
  if (limit >= PART_CAPACITY) limit = PART_CAPACITY;
  else if (limit < 0) limit = 0;
  let loads = yardImportCapacity(state, yardId, resource, limit);
  let balance = ship.shipImportBalance | 0;
  if (balance < 0) loads = balance + LOADS_PER_VISIT;
  if (loads < LOADS_PER_VISIT) {
    balance = balance - loads + LOADS_PER_VISIT;
    ship.shipImportBalance = (balance << 16) >> 16;
  }
  if (loads === 0) return false;
  for (; loads > 0; loads -= 1) {
    storageDeliver(state, yardId, resource, TRADE_LOAD);
    chargeTradePurchase(state, tradePrice(state, resource, false));
    countTraded(state, cityId, resource);
    countTraderTrade(state, ship, resource, false);
  }
  return true;
}

/**
 * Loads a ship with an export from a yard (native ShipSellFromYard): the loads are the yard's stock in whole loads (at
 * most four), cut to what the player keeps above the amount to export; each load is taken from the yard and paid at the
 * sell price. The load that brings the ship to twelve is paid and withdrawn but not counted on the route or the record.
 * @param {Object} state city state with buildings, city and empire
 * @param {number} yardId source yard building id
 * @param {number} resource resource id
 * @param {number} cityId empire city id of the ship's city
 * @param {Object} ship trade ship walker (tradeLoadsHeld counts the loads on board)
 * @returns {boolean} true when at least one load was taken
 */
export function shipSellFromYard(state, yardId, resource, cityId, ship) {
  const yard = state.buildings[yardId];
  if (!yard || yard.buildingType !== BuildingType.StorageYard) return false;
  const stock = yardResourceAmount(state, yardId, resource);
  if ((ship.tradeLoadsHeld ?? 0) >= SHIP_LOAD_LIMIT || stock <= TRADE_LOAD - 1) return false;
  let loads = stock < PART_CAPACITY ? Math.trunc(stock / TRADE_LOAD) : LOADS_PER_VISIT;
  const city = state.city;
  const traded = city.resourcesStored?.[resource] ?? 0;
  if (tradeStatusOf(state, resource) === TradeMode.export) {
    const quota = (city.tradeAmountHundreds?.[resource] ?? 0) * TRADE_LOAD;
    if (traded - loads * TRADE_LOAD < quota) loads = Math.trunc((traded - quota) / TRADE_LOAD);
  } else {
    const keep = state.exportKeep?.[resource] ?? 0;
    if (traded - loads * TRADE_LOAD < keep) loads = Math.trunc((traded - keep) / TRADE_LOAD);
  }
  if (loads === 0) return false;
  for (let index = 0; index < loads; index += 1) {
    ship.tradeLoadsHeld = (ship.tradeLoadsHeld ?? 0) + 1;
    withdrawFromYardChain(state, yardId, resource, TRADE_LOAD);
    creditTradeSale(state, tradePrice(state, resource, true));
    if (ship.tradeLoadsHeld > SHIP_LOAD_LIMIT - 1) return true;
    countTraded(state, cityId, resource);
    countTraderTrade(state, ship, resource, true);
  }
  return true;
}
