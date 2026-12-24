/**
 * Trade settings of the empire editor: the yearly amounts of a city and the resource prices (native
 * EditorCityNormalizePermissions, EditorRouteCyclePermission and the trade price buttons).
 */
import { ResourceId } from "../../buildMenu.js";
import { anyCityBuys, anyCitySells, isCity } from "./resources.js";

/** Trade amounts: none, low, medium and high. */
export const TradeAmount = Object.freeze({ None: 0, Low: 1, Medium: 2, High: 3 });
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
 * Sets the yearly amount of a resource (EditorPermissionSet); only a city in use has amounts.
 * @param {Object} city empire object, updated in place
 * @param {number} resource resource id
 * @param {number} amount trade amount
 * @returns {void}
 */
export function setTradeAmount(city, resource, amount) {
  if (isCity(city)) city.tradeAmounts[resource] = amount;
}

/**
 * Settles the amounts of every city (EditorCityNormalizePermissions): a city without any gets medium ones, and a
 * resource it does not trade gets none.
 * @param {Object[]} objects empire objects, updated in place
 * @returns {void}
 */
export function normalizeTradeAmounts(objects) {
  for (const city of objects) {
    if (!isCity(city)) continue;
    const unset = city.tradeAmounts.every((amount, resource) => resource === 0 || amount === TradeAmount.None);
    for (let resource = 1; resource < city.tradeAmounts.length; resource += 1) {
      if (unset) city.tradeAmounts[resource] = TradeAmount.Medium;
      if (!city.sold.includes(resource) && !city.bought.includes(resource)) city.tradeAmounts[resource] = TradeAmount.None;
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
  const amount = city.tradeAmounts[resource] + 1;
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
