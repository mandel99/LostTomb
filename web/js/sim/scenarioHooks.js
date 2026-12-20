/**
 * Host hooks of the scenario events and the mission outcome: the trade price table, the event hooks read by
 * events.js (health, requests) and the house count read by victory.js.
 * Original owners: game/events/EventActions.c (price, demand and wage handlers, EventProcessRequest,
 * EventProcessContaminatedWater), game/scenario/MissionOutcomeLive.c (house goal) and the price table of the save
 * (section resourcePrices: one {buy, sell} int32 pair per resource).
 * Requests run their state machine in requests.js (dispatch, gifts and donations are called from the advisor page).
 * Not ported yet: the Pharaoh's gift events (GiftEvent.c), chained follow-up events, city status changes, the
 * building destruction and plague hooks, the trade route limits and the god
 * effects of game/religion/GodCurses.c and GodEffects.c. Those hooks are left undefined, so events.js does nothing.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { processRequest } from "./requests.js";

/** Health range of the city rating (percent). */
const HEALTH_MIN = 0;
const HEALTH_MAX = 100;
/** Bytes of one int32 value. */
const INT32_BYTES = 4;

/**
 * Tests whether a property key is an array index.
 * @param {string|symbol} key property key
 * @returns {boolean} true for a decimal index
 */
function isIndexKey(key) {
  return typeof key === "string" && /^\d+$/.test(key);
}

/**
 * Wraps the resourcePrices section as a flat int32 array (index = resource * 2 + buy or sell). Reads and writes go
 * straight to the section bytes, so the price changes of the events are kept in the saved game.
 * @param {{data: Uint8Array}|undefined} section the resourcePrices section
 * @returns {number[]} an array-like view over the section, empty when the section is missing
 */
export function priceTableOf(section) {
  if (!section || section.data.byteLength < INT32_BYTES) return [];
  const { data } = section;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const length = Math.floor(data.byteLength / INT32_BYTES);
  return new Proxy(new Array(length).fill(0), {
    get(target, key) {
      if (isIndexKey(key)) return Number(key) < length ? view.getInt32(Number(key) * INT32_BYTES, true) : undefined;
      return target[key];
    },
    set(target, key, value) {
      if (isIndexKey(key)) {
        if (Number(key) < length) view.setInt32(Number(key) * INT32_BYTES, value | 0, true);
        return true;
      }
      target[key] = value;
      return true;
    },
  });
}

/**
 * Builds the trade sub-state of the scenario events: the price table and the route hooks. Routes are not ported,
 * so no route is open and no trader is counted; the price events still change the saved prices.
 * @param {{data: Uint8Array}|undefined} priceSection the resourcePrices section
 * @returns {Object} the trade state read by events.js (prices, resourceCount, routeLimits and route hooks)
 */
export function createEventTrade(priceSection) {
  const prices = priceTableOf(priceSection);
  return {
    prices,
    resourceCount: Math.floor(prices.length / 2),
    routeLimits: [],
    routeOpen: () => false,
    cityForRoute: () => 0,
    statusUpdate: () => {},
    cityCount: () => 0,
    setTraderCooldown: () => {},
  };
}

/**
 * Builds the event hooks of events.js for a city state. Each monthly request runs processRequest (requests.js), which
 * announces it through state.onEvent("request") at its start, reminder, overdue and compliance steps.
 * @returns {Object} the hook table (state.eventHooks); callers pass it the city state through the hook arguments
 */
export function createEventHooks() {
  return {
    /** Contaminated water and similar events change the city health rating within its range. */
    changeHealth(st, delta) {
      const city = st.city;
      city.healthRating = Math.min(HEALTH_MAX, Math.max(HEALTH_MIN, (city.healthRating ?? 0) + delta));
    },
    /** The monthly request check (requests.js): start, reminder, overdue penalty, refusal, and the announcements. */
    request(st, event) {
      processRequest(st, event);
    },
  };
}

/**
 * Counts the houses of at least a level for the house goal of a mission (MissionOutcomeLive). A house level is the
 * subtype of the house building (type minus the first house type, as in houseEvolve.js).
 * @param {Object} state city state with buildings
 * @param {number} level minimum house level
 * @returns {number} the number of houses in use at or above the level
 */
export function countHousesAtLevel(state, level) {
  let count = 0;
  for (const b of state.buildings) {
    if (!b || b.state !== BuildingState.InUse) continue;
    if (b.buildingType < BuildingType.HouseCrudeHut || b.buildingType > BuildingType.HousePalatialEstate) continue;
    if ((b.subtype ?? 0) >= level) count += 1;
  }
  return count;
}

/**
 * Builds the victory hooks of victory.js for a city state.
 * @returns {{countHousesAtLevel: Function}} the hook table (state.victoryHooks)
 */
export function createVictoryHooks() {
  return { countHousesAtLevel };
}
