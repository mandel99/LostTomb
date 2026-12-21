/**
 * Bazaar (market) stock: the twelve market slots of a bazaar record (eight foods, then beer, pottery, linen and
 * luxury goods), the four luxury demand timers, the stock queries of the bazaar walkers and the supply a market
 * trader hands to the houses around it. Leaf module (no walker imports) so service provision can use it.
 * Original owners: game/commerce/MarketSelection.c (MarketSlot), game/building/TypeQueries.c (BazaarUpdateSupply,
 * BuildingMarketMaxFoodStock, BuildingMarketMaxGoodsStock), game/population/HouseEconomy.c (HouseMarketSupply,
 * MarketSupplyGood), game/building/BuildingRecord.h (resourceStock, bazaarSupply).
 *
 * The slot values live in the bazaar record's resourceStock array (a bazaar slot s is resourceStock[s]); the four
 * luxury timers are the bazaarSupply array in the order pottery, jewelry (luxury goods), linen, beer. The house goods
 * are kept in both the named house fields (houseBeer ...) and the house inventory slots that alias them in the native
 * record.
 */
import { ResourceId } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";

/** Number of market slots of a bazaar record (resourceStock slots 0 to 11). */
export const MARKET_SLOT_COUNT = 12;
/** First and one-past-last market slot of the luxury goods (beer, pottery, linen, luxury goods). */
export const MARKET_GOODS_FIRST = 8;
export const MARKET_GOODS_END = 12;
/** Largest value of a bazaar stock before it stops taking more (MarketStorageSearch.c StockFull). */
export const MARKET_STOCK_FULL = 20000;
/** Value a luxury demand timer is set to (BazaarUpdateSupply, MarketSupplyGood). */
export const SUPPLY_TIMER_START = 10;
/** Highest house level index; a house reads the model of the next level (BazaarUpdateSupply, HouseMarketSupply). */
const HOUSE_LEVEL_LAST_BASE = 19;
/** House size above which the goods quantities count four times (BazaarUpdateSupply, MarketSupplyGood). */
const HOUSE_LARGE_SIZE = 1;
/** Highest market slot that holds a food (HouseMarketSupply: slot <= 7). */
const FOOD_SLOT_LAST = 7;
/** Foods whose house share is not halved (grain slot 0 and fish slot 6, HouseMarketSupply). */
const FOOD_SLOT_GRAIN = 0;
const FOOD_SLOT_FISH = 6;
/** Wrap of a signed 16-bit word. */
const WORD_RANGE = 65536;

/** Market slot of each resource the bazaar sells (MarketSelection.c MarketSlot); other resources have none. */
const SLOT_BY_RESOURCE = Object.freeze(new Map([
  [ResourceId.Grain, 0], [ResourceId.Meat, 1], [ResourceId.Lettuce, 2], [ResourceId.Chickpeas, 3],
  [ResourceId.Pomegranates, 4], [ResourceId.Figs, 5], [ResourceId.Fish, 6], [ResourceId.GameMeat, 7],
  [ResourceId.Beer, 8], [ResourceId.Pottery, 9], [ResourceId.Linen, 10], [ResourceId.LuxuryGoods, 11],
]));

/**
 * The four luxury goods of a bazaar in the order of its demand timers (bazaarSupply index): the market slot and the
 * resource (BazaarSources.c luxuryIndex and luxuryResource).
 * @type {ReadonlyArray<Readonly<{slot: number, resource: number}>>}
 */
export const BAZAAR_LUXURY = Object.freeze([
  Object.freeze({ slot: 9, resource: ResourceId.Pottery }),
  Object.freeze({ slot: 11, resource: ResourceId.LuxuryGoods }),
  Object.freeze({ slot: 10, resource: ResourceId.Linen }),
  Object.freeze({ slot: 8, resource: ResourceId.Beer }),
]);

/** House record fields of the four luxury goods, by market slot (beer 8, pottery 9, linen 10, jewelry 11). */
const HOUSE_GOOD_FIELD = Object.freeze(new Map([
  [8, "houseBeer"], [9, "housePottery"], [10, "houseLinen"], [11, "houseJewelry"],
]));

/**
 * Wraps an integer to a signed 16-bit word, as the native WORD stores do.
 * @param {number} value any integer
 * @returns {number} the value in -32768..32767
 */
export function toWord(value) {
  const wrapped = ((value % WORD_RANGE) + WORD_RANGE) % WORD_RANGE;
  return wrapped > 32767 ? wrapped - WORD_RANGE : wrapped;
}

/**
 * Market slot of a resource (MarketSlot / FoodIndex).
 * @param {number} resource resource id
 * @returns {number} the slot 0 to 11, or -1 when the bazaar does not sell the resource
 */
export function marketSlotOf(resource) {
  return SLOT_BY_RESOURCE.get(resource) ?? -1;
}

/**
 * Gives a bazaar record its stock arrays when it has none (a new record starts with zero stock and zero timers).
 * @param {Object} bazaar bazaar building record
 * @returns {Object} the same record
 */
export function ensureBazaarRecord(bazaar) {
  if (!Array.isArray(bazaar.resourceStock)) bazaar.resourceStock = new Array(36).fill(0);
  if (!Array.isArray(bazaar.bazaarSupply)) bazaar.bazaarSupply = [0, 0, 0, 0];
  bazaar.bazaarFetchSlot ??= 0;
  return bazaar;
}

/**
 * Clears the stock fields of a bazaar record (a new bazaar starts with empty slots and timers).
 * @param {Object} bazaar bazaar building record
 * @returns {Object} the same record
 */
export function resetBazaarRecord(bazaar) {
  bazaar.resourceStock = new Array(36).fill(0);
  bazaar.bazaarSupply = [0, 0, 0, 0];
  bazaar.bazaarFetchSlot = 0;
  return bazaar;
}

/**
 * Stock of a market slot of a bazaar (StockWord: slot -1 reads the word before the stock).
 * @param {Object} bazaar bazaar building record
 * @param {number} slot market slot, -1 for none
 * @returns {number} the stored amount
 */
export function bazaarStock(bazaar, slot) {
  if (slot < 0) return bazaar.stockSlotNone ?? 0;
  return bazaar.resourceStock?.[slot] ?? 0;
}

/**
 * Whether a building is a bazaar.
 * @param {{buildingType?: number}|undefined} building building record
 * @param {{Bazaar: number, BazaarUp: number}} types bazaar building type ids
 * @returns {boolean} true for a bazaar
 */
function isBazaarType(building, types) {
  return building?.buildingType === types.Bazaar || building?.buildingType === types.BazaarUp;
}

/**
 * Largest food stock of a bazaar over the scenario's food list (BuildingMarketMaxFoodStock); 0 for a non-bazaar.
 * @param {{buildings: Object[], foodConfig?: {foodResources?: number[]}}} state city state
 * @param {number} id building id
 * @param {{Bazaar: number, BazaarUp: number}} types bazaar building type ids
 * @returns {number} the largest food stock
 */
export function bazaarMaxFoodStock(state, id, types) {
  const bazaar = state.buildings[id];
  if (id < 1 || !isBazaarType(bazaar, types)) return 0;
  let result = 0;
  for (const resource of state.foodConfig?.foodResources ?? []) {
    if (!resource) continue;
    const value = bazaarStock(bazaar, marketSlotOf(resource));
    if (value > result) result = value;
  }
  return result;
}

/**
 * Largest luxury goods stock of a bazaar over its four goods slots (BuildingMarketMaxGoodsStock); 0 for a
 * non-bazaar.
 * @param {{buildings: Object[]}} state city state
 * @param {number} id building id
 * @param {{Bazaar: number, BazaarUp: number}} types bazaar building type ids
 * @returns {number} the largest goods stock
 */
export function bazaarMaxGoodsStock(state, id, types) {
  const bazaar = state.buildings[id];
  if (id < 1 || !isBazaarType(bazaar, types)) return 0;
  let result = 0;
  for (let slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; slot += 1) {
    const value = bazaarStock(bazaar, slot);
    if (value > result) result = value;
  }
  return result;
}

/**
 * Quantity of one good that a house level wants, scaled by the footprint (BazaarUpdateSupply, MarketSupplyGood).
 * @param {number} quantity house model quantity
 * @param {number} size house footprint size
 * @returns {number} the quantity, times four for a large house
 */
function scaledGoodQuantity(quantity, size) {
  return size > HOUSE_LARGE_SIZE ? quantity * 4 : quantity;
}

/**
 * Raises the luxury demand timers of a bazaar to ten for every good a house within the radius wants (native
 * BazaarUpdateSupply): the timers keep the market trader and the buyers asking for goods that the houses need.
 * @param {{buildings: Object[], houseModels?: Object[]}} state city state
 * @param {number} bazaarId bazaar building id
 * @param {number} radius Chebyshev radius in tiles
 * @returns {void}
 */
export function updateBazaarSupply(state, bazaarId, radius) {
  const bazaar = ensureBazaarRecord(state.buildings[bazaarId]);
  const models = state.houseModels ?? [];
  const goods = [["pottery", 0], ["jewelry", 1], ["linen", 2], ["beer", 3]];
  for (let id = 1; id < state.buildings.length; id += 1) {
    const house = state.buildings[id];
    if (!house || house.state !== BuildingState.InUse || !house.houseSize || !house.housePopulation) continue;
    const dx = Math.abs(house.x - bazaar.x);
    const dy = Math.abs(house.y - bazaar.y);
    if (Math.max(dx, dy) > radius) continue;
    let level = house.subtype;
    if (level < HOUSE_LEVEL_LAST_BASE) level += 1;
    const model = models[level] ?? {};
    for (const [name, index] of goods) {
      if (scaledGoodQuantity(model[name] ?? 0, house.size) !== 0) bazaar.bazaarSupply[index] = SUPPLY_TIMER_START;
    }
  }
}

/**
 * Hands one good of a bazaar to a house (native MarketSupplyGood): a house that wants the good sets the demand timer
 * to ten and takes up to twice its daily quantity from the bazaar slot.
 * @param {Object} house house record
 * @param {Object} bazaar bazaar record
 * @param {number} quantity house model quantity of the good
 * @param {number} slot market slot of the good (8 to 11)
 * @param {number} timerIndex index of the demand timer in bazaarSupply
 * @returns {void}
 */
function supplyGood(house, bazaar, quantity, slot, timerIndex) {
  const wanted = scaledGoodQuantity(quantity, house.size);
  if (!wanted) return;
  bazaar.bazaarSupply[timerIndex] = SUPPLY_TIMER_START;
  const available = bazaar.resourceStock[slot];
  if (available <= 0) return;
  const field = HOUSE_GOOD_FIELD.get(slot);
  const have = house[field] ?? 0;
  const demand = wanted * 2 - have;
  if (demand <= 0) return;
  const taken = demand > available ? available : demand;
  const value = toWord(have + taken);
  house[field] = value;
  if (house.houseInventory) house.houseInventory[slot] = value;
  bazaar.resourceStock[slot] = demand > available ? 0 : toWord(available - demand);
}

/**
 * Supplies one house from a bazaar (native HouseMarketSupply): the foods of the scenario list the house wants are
 * topped up in list order (each food visited uses up one of the house's wanted food types, one more than the model
 * lists up to three), then the four luxury goods.
 * @param {{buildings: Object[], houseModels?: Object[], foodConfig?: {foodResources?: number[]}}} state city state
 * @param {number} houseId house building id
 * @param {number} marketId bazaar building id
 * @returns {number} 1 when the house was visited, 0 otherwise
 */
export function houseMarketSupply(state, houseId, marketId) {
  if (houseId <= 0) return 0;
  const house = state.buildings[houseId];
  if (!house?.houseSize) return 0;
  const population = house.housePopulation;
  if (population <= 0) return 0;
  if (!state.buildings[marketId]) return 0;
  const bazaar = ensureBazaarRecord(state.buildings[marketId]);
  let level = house.subtype;
  if (level < HOUSE_LEVEL_LAST_BASE) level += 1;
  const model = state.houseModels?.[level] ?? {};
  let wanted = model.foodTypes ?? 0;
  if (wanted > 0 && wanted < 4) wanted += 1;
  house.houseInventory ??= new Array(12).fill(0);
  for (const resource of state.foodConfig?.foodResources ?? []) {
    if (!resource) continue;
    const slot = marketSlotOf(resource);
    if (slot < 0 || slot > FOOD_SLOT_LAST) continue;
    const available = bazaar.resourceStock[slot];
    if (available <= 0 || !wanted) continue;
    const have = house.houseInventory[slot];
    let demand = population * 6 - have;
    if (demand > population * 2) demand = population * 2;
    if (demand <= 0) continue;
    if (slot !== FOOD_SLOT_GRAIN && slot !== FOOD_SLOT_FISH) demand >>= 1;
    if (available >= demand) {
      house.houseInventory[slot] = toWord(have + demand);
      bazaar.resourceStock[slot] = toWord(available - demand);
    } else {
      house.houseInventory[slot] = toWord(have + available);
      bazaar.resourceStock[slot] = 0;
    }
    wanted -= 1;
  }
  supplyGood(house, bazaar, model.beer ?? 0, 8, 3);
  supplyGood(house, bazaar, model.pottery ?? 0, 9, 0);
  supplyGood(house, bazaar, model.linen ?? 0, 10, 2);
  supplyGood(house, bazaar, model.jewelry ?? 0, 11, 1);
  return 1;
}
