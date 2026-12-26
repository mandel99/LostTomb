/**
 * Trade settings of the empire editor: the yearly amounts of a city and the resource prices (native
 * EditorCityNormalizePermissions, EditorRouteCyclePermission and the trade price buttons).
 */
import { ResourceId } from "../../buildMenu.js";
import { EmpireCityType, EmpireObjectKind } from "../../empire.js";
import { anyCityBuys, anyCitySells, isCity } from "./resources.js";

/** Trade amounts: none, low, medium and high. */
export const TradeAmount = Object.freeze({ None: 0, Low: 1, Medium: 2, High: 3 });
/** First stored value that no longer reads as an amount (the native reads a byte below 41 only). */
const AMOUNT_READ_END = 41;
/** Resources of the amounts window. */
const AMOUNT_ROWS = 16;
/** Popup of a price that nobody trades. */
export const UNTRADED_POPUP = 46;

/** Resources of the price window in its order: without gold and the unused resource. */
export const PRICE_RESOURCES = Object.freeze(Array.from({ length: ResourceId.Marble }, (_, i) => i + 1)
  .filter((resource) => resource !== ResourceId.Gold && resource !== ResourceId.UnusedResource));

/** Default buying and selling price of every resource. */
const DEFAULT_PRICES = Object.freeze([
  [0, 0], [28, 21], [47, 35], [33, 25], [33, 25], [33, 25], [33, 25], [42, 33], [44, 34], [21, 16], [325, 275], [38, 29], [150, 120],
  [140, 105], [48, 37], [185, 140], [54, 42], [210, 160], [120, 92], [310, 150], [225, 170], [0, 0], [31, 23], [200, 165], [38, 29],
  [46, 35], [60, 45], [0, 0], [375, 315], [240, 185], [40, 32], [110, 85], [40, 30], [155, 116], [250, 190], [72, 54],
]);

/**
 * Whether an object holds yearly amounts: a city other than the player's own (the test the native getter and setter
 * share; neither asks whether the object is in use).
 * @param {Object} object empire object
 * @returns {boolean} true for a city of another type than ours
 */
function hasTradeAmounts(object) {
  return object.kind === EmpireObjectKind.City && object.cityType !== EmpireCityType.Ours;
}

/**
 * Reads the yearly amount of a resource (EmpireObjectTradeAmount): the player's own city and any other object read as
 * none, and so does a stored value of 41 or more.
 * @param {Object} city empire object
 * @param {number} resource resource id
 * @returns {number} trade amount
 */
export function tradeAmountOf(city, resource) {
  const amount = city.tradeAmounts[resource];
  return hasTradeAmounts(city) && amount < AMOUNT_READ_END ? amount : TradeAmount.None;
}

/**
 * Sets the yearly amount of a resource (EditorPermissionSet): only a city other than the player's own takes it, and no
 * amount below zero is stored.
 * @param {Object} city empire object, updated in place
 * @param {number} resource resource id
 * @param {number} amount trade amount
 * @returns {void}
 */
export function setTradeAmount(city, resource, amount) {
  if (hasTradeAmounts(city) && amount >= 0) city.tradeAmounts[resource] = amount;
}

/**
 * Settles the amounts of every city (EditorCityNormalizePermissions): a city in use whose amounts all read as none gets
 * medium ones, and a resource it does not trade gets none. The player's own city reads as none and takes no amount, so
 * its stored bytes stay as they are.
 * @param {Object[]} objects empire objects, updated in place
 * @returns {void}
 */
export function normalizeTradeAmounts(objects) {
  for (const city of objects) {
    if (!isCity(city)) continue;
    const count = city.tradeAmounts.length;
    let total = 0;
    for (let resource = 1; resource < count; resource += 1) total += tradeAmountOf(city, resource);
    if (total === 0) for (let resource = 1; resource < count; resource += 1) setTradeAmount(city, resource, TradeAmount.Medium);
    for (let resource = 1; resource < count; resource += 1) {
      if (!city.sold.includes(resource) && !city.bought.includes(resource)) setTradeAmount(city, resource, TradeAmount.None);
    }
  }
}

/**
 * Resources whose amounts the window shows for a city (EditorCityShowResources).
 * @param {Object} city empire object
 * @returns {number[]} at most 16 resource ids
 */
export function tradedResources(city) {
  return city.tradeAmounts.map((_, resource) => resource)
    .filter((resource) => resource > 0 && (city.sold.includes(resource) || city.bought.includes(resource))).slice(0, AMOUNT_ROWS);
}

/**
 * Next amount of a resource (EditorRouteCyclePermission).
 * @param {Object} city empire object, updated in place
 * @param {number} resource resource id
 * @returns {void}
 */
export function nextTradeAmount(city, resource) {
  const amount = tradeAmountOf(city, resource) + 1;
  setTradeAmount(city, resource, amount > TradeAmount.High ? TradeAmount.None : amount);
}

/**
 * Whether any city trades a resource, so that its price can be set.
 * @param {Object} scenario editor scenario
 * @param {number} resource resource id
 * @returns {boolean} true when one sells or buys it
 */
export function isTraded(scenario, resource) {
  return anyCitySells(scenario, resource) || anyCityBuys(scenario, resource);
}

/**
 * Gives the listed resources their default prices (EditorTradePricesReset).
 * @param {number[]} prices price table, buying and selling price of each resource; updated in place
 * @returns {void}
 */
export function resetPrices(prices) {
  // The native list also holds the entry -1: it copies the last default pair to the place before the table, a write that
  // is skipped here.
  for (const resource of [ResourceId.ResourceNone, ...PRICE_RESOURCES]) {
    DEFAULT_PRICES[resource].forEach((price, side) => { prices[resource * 2 + side] = price; });
  }
}
