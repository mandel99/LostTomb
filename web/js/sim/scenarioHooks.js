/**
 * Host hooks of the scenario events and the mission outcome: the trade price table, the event hooks read by
 * events.js (health, requests) and the house count read by victory.js.
 * Original owners: game/events/EventActions.c (price, demand and wage handlers, EventProcessRequest,
 * EventProcessContaminatedWater), game/scenario/MissionOutcomeLive.c (house goal) and the price table of the save
 * (section resourcePrices: one {buy, sell} int32 pair per resource).
 * Requests run their state machine in requests.js (dispatch, gifts and donations are called from the advisor page).
 * Gifts from the Pharaoh run in giftEvents.js; the trade routes (open, city, limits, status) read the empire data
 * (state.empire, empire.js) and the status rules of empireTrade.js.
 * The locust, frog and hailstorm events run the native effects (startLocusts, frogPlague, hailstorm). Not ported yet,
 * and so left undefined (events.js then does nothing):
 * the callbacks of the mummy walker that are native hooks of walkerHooks (corpse, melee, roam start of a raised mummy).
 * The destruction of the first building of a kind, the river of blood, the crime wave and the city status change are
 * in scenarioEffects.js; the mummies run the spawn effect of walkerTypes/mummy.js.
 */
import { houseCountAtLevel, monumentResourcesComplete } from "./missionEnd.js";
import { clearUnavailableTradeStatus } from "./empireTrade.js";
import { EmpireRouteKind, routeCity, routeIsOpen } from "./empire.js";
import { processGift } from "./giftEvents.js";
import { chainFollowup, isChainTarget, scheduleFollowup } from "./eventFollowup.js";
import { processRequest } from "./requests.js";
import { startLocusts } from "./locusts.js";
import { frogPlague, hailstorm } from "./godCurses.js";
import { bloodRiver, crimeWave, destroyFirstBuilding } from "./scenarioEffects.js";
import { spawnMummyEffect } from "./walkerTypes/mummy.js";

/** Number of empire routes (native routes 0 to 49). */
const EMPIRE_ROUTE_COUNT = 50;

/** Health range of the city rating (percent). */
const HEALTH_MIN = 0;
const HEALTH_MAX = 100;
/** Bytes of one int32 value. */
const INT32_BYTES = 4;
/** Resources per trade row: one limit per route and resource (native EmpireResourceCount). */
const EMPIRE_RESOURCE_COUNT = 36;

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
 * Wraps the trade limit rows of the empire (one row per route, EMPIRE_RESOURCE_COUNT resources each) as a flat array
 * indexed route * EMPIRE_RESOURCE_COUNT + resource, as the demand events read it. Missing rows read as 0 and are not
 * written.
 * @param {() => Array<number[]>} rowsOf returns the current limit rows
 * @returns {number[]} an array-like view over the limits
 */
export function routeLimitsOf(rowsOf) {
  return new Proxy([], {
    get(target, key) {
      if (!isIndexKey(key)) return target[key];
      const index = Number(key);
      return rowsOf()[Math.floor(index / EMPIRE_RESOURCE_COUNT)]?.[index % EMPIRE_RESOURCE_COUNT] ?? 0;
    },
    set(target, key, value) {
      if (!isIndexKey(key)) {
        target[key] = value;
        return true;
      }
      const index = Number(key);
      const row = rowsOf()[Math.floor(index / EMPIRE_RESOURCE_COUNT)];
      if (row) row[index % EMPIRE_RESOURCE_COUNT] = value | 0;
      return true;
    },
  });
}

/**
 * Builds the trade sub-state of the scenario events: the price table, the trade limits and the route hooks of the
 * empire (state.empire, read when a hook runs). A route is open when its city is open; a demand change on a closed
 * route changes the limit without a popup. The city counts and trader cooldowns are the fields of the city record
 * (seaTradeCities, landTradeCities, seaTraderCooldown, landTraderCooldown) that the trader spawn keeps.
 * @param {{data: Uint8Array}|undefined} priceSection the resourcePrices section
 * @param {Object} [state] city state that holds the empire data and the city trade statuses
 * @returns {Object} the trade state read by events.js (prices, resourceCount, routeLimits and route hooks)
 */
export function createEventTrade(priceSection, state = null) {
  const prices = priceTableOf(priceSection);
  const objects = () => state?.empire?.objects ?? [];
  return {
    prices,
    resourceCount: EMPIRE_RESOURCE_COUNT,
    routeLimits: routeLimitsOf(() => state?.empire?.limits ?? []),
    routeOpen: (route) => routeIsOpen(objects(), route),
    cityForRoute: (route) => routeCity(objects(), route)?.index ?? 0,
    statusUpdate: (resource) => {
      if (state?.empire && state.city) clearUnavailableTradeStatus(state, resource);
    },
    cityCount: (sea) => (sea ? state?.city?.seaTradeCities : state?.city?.landTradeCities) ?? 0,
    setTraderCooldown: (sea, months) => {
      if (!state?.city) return;
      if (sea) state.city.seaTraderCooldown = months;
      else state.city.landTraderCooldown = months;
    },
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
    /** Whether the route of a request is a sea route (the route kind test of RequestDispatchStatus, routes 0 to 49). */
    isSeaRoute(st, route) {
      return route >= 0 && route < EMPIRE_ROUTE_COUNT && st.empire?.routes?.[route]?.kind === EmpireRouteKind.Sea;
    },
    /** The monthly request check (requests.js): start, reminder, overdue penalty, refusal, and the announcements. */
    request(st, event) {
      processRequest(st, event);
    },
    /** Locust plague event (CheatLocusts, CityLocustsStart). */
    locusts(st) {
      startLocusts(st);
    },
    /** First gold mine or clay pit in use turns to rubble (EventsDestroyFirst, CityDestroyFirstOfType). */
    destroyFirstBuilding(st, kind) {
      return destroyFirstBuilding(st, kind);
    },
    /** River of blood (CheatHealthSweep, CityHealthSweep). */
    bloodRiver(st, rate) {
      bloodRiver(st, rate);
    },
    /** Crime wave (CheatCriminals, CriminalsSpawnWorst). */
    crimeWave(st, count) {
      crimeWave(st, count);
    },
    /** Mummy attack event (CheatSpawnEffect, EffectSpawnLive): one mummy at a random temple or tomb. */
    mummies(st, amount) {
      spawnMummyEffect(st, amount);
    },
    /** Frog plague event (CheatFrogs, FrogPlague of the god effects). */
    frogPlague(st, strength) {
      frogPlague(st, strength);
    },
    /** Hailstorm event (CheatHailstorm, Hailstorm of the god effects). */
    hailstorm(st) {
      hailstorm(st);
    },
    /** The Pharaoh's gift offer and its outcome (giftEvents.js). */
    processGift(st, event) {
      processGift(st, event);
    },
    /** Chained follow-up of an outcome (eventFollowup.js, EventScheduleFollowup). The second id is the parent id the caller passes; the template is the fourth argument, and the reason is optional. */
    scheduleFollowup(st, parent, parentId, templateId, reason = 0) {
      return scheduleFollowup(st, parent, templateId, reason);
    },
    /** Chain target test of events.js (EventsChainTarget): a chain-only event other than the event itself. */
    isChainTarget(st, event, target) {
      return isChainTarget(st, event, target);
    },
    /** Chain step of events.js (EventsChain): the linked event is scheduled with the outcome's reason phrase. */
    chain(st, event, target, action) {
      chainFollowup(st, event, target, action);
    },
  };
}

/**
 * Counts the houses of at least a level for the house goal of a mission (LevelMapGetHouseCountForLevel, in missionEnd.js).
 * @param {Object} state city state with buildings
 * @param {number} level minimum house level
 * @returns {number} the number of houses with people at or above the level
 */
export function countHousesAtLevel(state, level) {
  return houseCountAtLevel(state, level);
}
/**
 * Builds the victory hooks of victory.js for a city state.
 * @returns {{countHousesAtLevel: Function, resourcesComplete: Function}} the hook table (state.victoryHooks)
 */
export function createVictoryHooks() {
  return { countHousesAtLevel, resourcesComplete: monumentResourcesComplete };
}
