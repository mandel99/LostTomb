/**
 * Luxury goods that a house needs or gets from the trade (native InfoHouseTradeGoods, BuildingInfoContentLive.c, and
 * HouseTradeGoods in BuildingInfoPanels.c). The counters are one per luxury name slot (16 slots): a slot counts the
 * trading cities of that culture that sell luxury goods and have a trade limit. An import lists the cities that are
 * not already imported, an export lists the cities of the cultures the empire produces goods for.
 * Original owners: game/ui/BuildingInfoContentLive.c (InfoHouseTradeGoods), game/commerce/TradeIds.h (TradeStatus).
 */
import { EmpireObjectKind, hasTradeLimit, isTradingCity, raTradeValues } from "./empire.js";
import { ResourceId } from "./buildMenu.js";
import { TradeMode } from "./empireTrade.js";
import { canProducePotentially, supplyFromState } from "./resourceSupply.js";
import { luxurySlotOfName } from "./empireCulture.js";

/** Luxury name slots (the counters) and the last city id scanned (native cities 1 to 60). */
const SLOT_COUNT = 16;
const LAST_CITY_ID = 60;
/** Service count slot of the jewelers, the native luxury industry count (servicesTotal[19], SceneCounts.c ServiceSlot). */
const JEWELER_SERVICE_SLOT = 19;

/**
 * Whether a city is a trading city that sells luxury goods and has a trade limit for them (the native test of
 * InfoHouseTradeGoods).
 * @param {object} city empire object
 * @param {{empire?: object, city?: object}} state city state
 * @returns {boolean} true when the city counts
 */
function sellsLuxuryWithLimit(city, state) {
  if (city?.kind !== EmpireObjectKind.City || !isTradingCity(city.cityType)) return false;
  if (!(city.sold ?? []).includes(ResourceId.LuxuryGoods)) return false;
  return hasTradeLimit(city, state.empire?.limits ?? [], ResourceId.LuxuryGoods, raTradeValues(state));
}

/**
 * Luxury needed or available for a house (InfoHouseTradeGoods): the counters per luxury slot and their number of
 * non-zero slots. Without imports, the first slot counts when the empire can produce gems later; with imports, the
 * first slot counts when the city has no luxury industry, and the import status clears the slots of the cities it
 * already imports.
 * @param {{city: {tradeStatus?: number[]}, serviceTotals?: number[], empire?: object}} state city state
 * @param {boolean} imports true for the imports list, false for the exports list
 * @returns {{counts: number[], count: number}} the 16 counters and the number of non-zero slots
 */
export function houseTradeGoods(state, imports) {
  const counts = new Array(SLOT_COUNT).fill(0);
  const objects = state.empire?.objects ?? [];
  const last = Math.min(LAST_CITY_ID, objects.length - 1);
  if (!imports) {
    if (canProducePotentially(supplyFromState(state), ResourceId.Gems)) counts[0] = 1;
  } else if ((state.serviceTotals?.[JEWELER_SERVICE_SLOT] ?? 0) < 1) {
    counts[0] = 1;
  }
  for (let id = 1; id <= last; id++) {
    if (!sellsLuxuryWithLimit(objects[id], state)) continue;
    const slot = luxurySlotOfName(objects[id].nameId);
    if (slot >= 0 && slot < SLOT_COUNT) counts[slot] += 1;
  }
  const status = state.city?.tradeStatus?.[ResourceId.LuxuryGoods] ?? 0;
  if (imports && (status === TradeMode.import || status === TradeMode.importAsNeeded)) {
    for (let id = 1; id <= last; id++) {
      if (!sellsLuxuryWithLimit(objects[id], state)) continue;
      const slot = luxurySlotOfName(objects[id].nameId);
      if (slot >= 0 && slot < SLOT_COUNT) counts[slot] = 0;
    }
  }
  const count = counts.filter((value) => value !== 0).length;
  return { counts, count };
}
