/**
 * Luxury goods kinds the open trading cities offer (native EmpireCountLuxuryGoodsKinds, game/commerce/LuxuryGoods.c).
 * The trade advisor and the luxury tooltip read it while luxury goods are imported.
 */
import { hasTradeLimit, raTradeValues } from "./empire.js";
import { luxurySlotOfName } from "./empireCulture.js";

/** Resource code of the luxury goods. */
const LUXURY_GOODS = 19;
/** City records counted: city ids 1 up to, not including, this id. */
const CITY_LIMIT = 61;
/** Number of luxury kinds (counter slots). */
export const LUXURY_KIND_COUNT = 16;
/** Trade status values that count the cities: import and import as needed. */
const COUNTED_STATUS = Object.freeze([1, 3]);

/**
 * Counts the luxury kinds of the cities that sell luxury goods to the player.
 * @param {{city?: {tradeStatus?: number[]}, empire?: {objects?: Array<object>, limits?: number[][]}}} state city state
 * @returns {{counts: number[], total: number}} cities per luxury kind and the number of kinds that have a city
 */
export function countLuxuryKinds(state) {
  const counts = new Array(LUXURY_KIND_COUNT).fill(0);
  const objects = state.empire?.objects ?? [];
  const limits = state.empire?.limits ?? [];
  const status = state.city?.tradeStatus?.[LUXURY_GOODS] ?? 0;
  const ra = raTradeValues(state);
  if (COUNTED_STATUS.includes(status)) {
    for (let id = 1; id < CITY_LIMIT && id < objects.length; id += 1) {
      const city = objects[id];
      if (!city || !city.isOpen) continue;
      if (!city.sold.includes(LUXURY_GOODS) || !hasTradeLimit(city, limits, LUXURY_GOODS, ra)) continue;
      counts[luxurySlotOfName(city.nameId)] += 1;
    }
  }
  return { counts, total: counts.filter((count) => count !== 0).length };
}
