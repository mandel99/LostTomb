/**
 * Scenario events: the monthly event pass and the earthquake step.
 * Original owners: game/events/EventMonthTick.c (EventsMonthTick), game/events/EventActions.c (EventProcess and the
 * price, demand, wage, trade, disaster, reputation, message and flood handlers), game/events/EarthquakeStep.c,
 * game/events/FloodChangeEvent.c and game/events/InvasionWarning.c (invasion warnings are posted by the invasion
 * module, so only the type dispatch is here).
 *
 * Inputs: state.scenarioEvents (records from decodeScenarioEvents in assets/saveFile.js), state.year, state.month,
 * state.scenario.startYear, state.city (wageRateKingdom, kingdomRating, healthRating, ignoredRequestPenalty),
 * state.ratingHooks.templeWageBonus, state.flood.settings, state.rng and state.cityMessages.
 * Host hooks (state.eventHooks, optional; a missing hook does nothing): announcementText(state, event),
 * buildPayload(state, event, phrases), chain(state, event, target, action), isChainTarget(state, event, target),
 * changeHealth(state, delta), destroyFirstBuilding(state, kind), locusts(state), frogPlague(state, amount),
 * hailstorm(state), bloodRiver(state, amount), crimeWave(state, amount), mummies(state, amount),
 * processGift(state, event), request(state, event), cityImage(state, city), breakTile(state, x, y),
 * tileFree(state, x, y), trade: { prices, routeLimits, resourceCount, routeOpen(route), cityForRoute(route),
 * statusUpdate(resource), cityCount(sea), setTraderCooldown(sea, months) }.
 */
import { publish } from "./cityMessages.js";
import { floodSettingsOf } from "./floodSettings.js";
import { crtRandom } from "./gods.js";
import { increaseNextFloodQuality, decreaseNextFloodQuality } from "./flood.js";
import { clampRating } from "./ratings.js";
import { applyCityStatus, statusAnnouncement, statusChangeCity } from "./scenarioEffects.js";
import { advanceRandom, rememberRandomShift } from "./random.js";
import { EVENT_RECORD } from "../assets/saveFile.js";

/** Event types (ScenarioEventType in game/events/EventQueries.h). */
export const EventType = Object.freeze({
  request: 1, invasion: 2, earthquake: 3, revolt: 4, changePharaoh: 5, seaTradeProblem: 6, landTradeProblem: 7,
  wageIncrease: 8, wageDecrease: 9, contaminatedWater: 10, goldMineCollapse: 11, clayPitFlood: 12,
  demandIncrease: 13, demandDecrease: 14, priceIncrease: 15, priceDecrease: 16, reputationIncrease: 17,
  reputationDecrease: 18, cityStatusChange: 19, message: 20, floodWorse: 21, floodBetter: 22, giftFromPharaoh: 23,
  locusts: 24, frogs: 25, hailstorm: 26, bloodRiver: 27, crimeWave: 28, mummy: 29,
});

/** Event flags (ScenarioEventFlag). */
export const EventFlag = Object.freeze({ chainOnly: 1, recurring: 2, fired: 4, followUp: 8, byFavour: 16 });

/** Message ids used by the event handlers (game/ui/MessageIds.h). */
export const EventMessage = Object.freeze({
  textTemplate: 131, earthquake: 261, egyptianCitySaved: 262, pharaohArmyMonthsAwayWon: 263,
  landTradeProblem: 264, seaTradeProblem: 265, pharaohRaisesWages: 267, pharaohLowersWages: 268,
  contaminatedWater: 269, goldMineCollapse: 270, floodedClayPit: 271, tradeIncreasesWithCity: 273,
  tradeDecreasesWithCity: 274, priceIncrease: 277, priceDecrease: 278, nilometerNoInundation: 344,
  nilometerPerfect: 349, plagueOfLocusts: 483, plagueOfFrogs: 484, hailstorm: 485, riverOfBlood: 486,
  crimeWave: 491, mummyAttacks: 496,
});

/** Trade and wage limits of the event handlers (EventActions.c enum). */
const TRADE_PROBLEM_MONTHS = 48;
const TRADE_LOW = 15;
const TRADE_MEDIUM = 25;
const TRADE_HIGH = 40;
const WAGES_MAX = 45;
const WAGES_MIN = 5;
const PRICE_FLOOR_BUY = 2;
const FLOOD_BETTER = 100;
const CLIMATE_LAND_PHRASES = 2;
/** Row length of the map grid used for the earthquake tile message argument. */
const MAP_GRID_STRIDE = 228;
const EARTHQUAKE_MIN_LIMIT = 25;
const EARTHQUAKE_LIMIT_PER_AMOUNT = 25;
const EARTHQUAKE_STATE_IDLE = 0;
const EARTHQUAKE_STATE_RUNNING = 1;
const EARTHQUAKE_STATE_DONE = 2;
const PHRASE_LIST_LENGTH = 16;
const PHRASE_NONE = 0;
const PHRASE_FIRST = 1;
const PHRASE_TEXT = 8;

/** Announcement phrase bases (EventActions.c PhraseXxx enum, decimal values of the native hex constants). */
const Phrase = Object.freeze({
  reputationIncrease: 192, reputationDecrease: 196, priceIncrease: 200, priceDecrease: 204,
  demandIncrease: 208, demandDecrease: 212, seaTradeProblem: 220, landTradeProblem: 224,
  landTradeProblemOther: 244, wageIncrease: 228, wageDecrease: 232, contaminatedWater: 236, goldMineCollapse: 240,
});

/** Earthquake crack fronts: [front, dx, dy] for each value of random & 15 (EarthquakeStep.c). */
const EARTHQUAKE_FRONTS = Object.freeze([
  [0, 0, -1], [1, 1, 0], [2, 0, 1], [3, -1, 0],
  [0, 0, -1], [0, -1, 0], [0, 1, 0], [1, 1, 0],
  [1, 0, -1], [1, 0, 1], [2, 0, 1], [2, -1, 0],
  [2, 1, 0], [3, -1, 0], [3, 0, -1], [3, 0, 1],
]);

/**
 * Returns the event at a table index, or null when the index is outside the table.
 * @param {Object[]} events event records
 * @param {number} index table index
 * @returns {Object|null} the record
 */
function eventAt(events, index) {
  return index >= 0 && index < events.length ? events[index] : null;
}

/**
 * Tests whether an event is due this month (EditorEventDue): it must not be chain-only or fired, and its year and
 * month must match the current date.
 * @param {Object} state city state with year, month and scenario.startYear
 * @param {Object} event event record
 * @param {boolean} [ignoreFlags=false] skip the chain-only and fired checks
 * @returns {boolean} true when due
 */
export function isEventDue(state, event, ignoreFlags = false) {
  if (!ignoreFlags && (event.flags & (EventFlag.chainOnly | EventFlag.fired)) !== 0) return false;
  return state.year === event.yearRuntimeValue + (state.scenario?.startYear ?? 0) && state.month === event.month;
}

/**
 * Builds the phrase list of an announcement: the first phrase, the one before it, and the event's text id.
 * @param {Object} state city state with optional eventHooks
 * @param {Object} event event record
 * @param {number} first first phrase id
 * @returns {number[]} sixteen phrase slots
 */
function announcement(state, event, first) {
  const phrases = new Array(PHRASE_LIST_LENGTH).fill(0);
  phrases[PHRASE_FIRST] = first - 1;
  phrases[PHRASE_NONE] = first;
  phrases[PHRASE_TEXT] = state.eventHooks?.announcementText?.(state, event) ?? 0;
  state.eventHooks?.buildPayload?.(state, event, phrases);
  return phrases;
}

/**
 * Shows a popup of an event: sets the event popup flag (Popup in EventActions.c) and posts the message to the city
 * message table when the queue exists.
 * @param {Object} state city state
 * @param {number} type message id
 * @param {{argument0?: number, argument1?: number, phrases?: number[]|null}} [params] message values
 * @returns {void}
 */
function post(state, type, params = {}) {
  state.eventPopup = 1;
  if (state.cityMessages) publish(state, type, params);
}

/**
 * Marks an event as fired (its runtime flag) and returns nothing.
 * @param {Object} event event record
 * @returns {void}
 */
function markFired(event) {
  event.flags |= EventFlag.fired;
}

/**
 * Follows the chain link of a completed event when the host says the target is a chain target (ChainDone).
 * @param {Object} state city state
 * @param {Object} event event record
 * @param {number} action reason phrase of the chain step
 * @returns {void}
 */
function chain(state, event, target, action) {
  const hooks = state.eventHooks;
  if (!hooks?.isChainTarget?.(state, event, target)) return;
  hooks.chain?.(state, event, target, action);
}

/**
 * Returns the trade sub-state supplied by the host, or null.
 * @param {Object} state city state
 * @returns {Object|null} trade state
 */
function tradeOf(state) {
  return state.trade ?? null;
}

/**
 * Applies a demand increase or decrease to a trade route limit (EventProcessDemandIncrease/Decrease).
 * @param {Object} state city state
 * @param {Object} event event record
 * @param {boolean} increase true for an increase
 * @returns {void}
 */
function demandChange(state, event, increase) {
  if (!isEventDue(state, event)) return;
  markFired(event);
  const trade = tradeOf(state);
  if (trade) {
    const index = event.routeRuntimeValue * trade.resourceCount + event.itemRuntimeValue;
    const limit = trade.routeLimits[index];
    if (increase && limit < TRADE_HIGH) {
      trade.routeLimits[index] = limit >= TRADE_MEDIUM ? TRADE_HIGH : (limit < TRADE_LOW ? TRADE_LOW : TRADE_MEDIUM);
      demandMessage(state, event, Phrase.demandIncrease, EventMessage.tradeIncreasesWithCity);
    } else if (!increase && limit > 0) {
      trade.routeLimits[index] = limit > TRADE_MEDIUM ? TRADE_MEDIUM : (limit <= TRADE_LOW ? 0 : TRADE_LOW);
      trade.statusUpdate?.(event.itemRuntimeValue);
      demandMessage(state, event, Phrase.demandDecrease, EventMessage.tradeDecreasesWithCity);
    }
  }
  chain(state, event, event.onCompleted, 0);
}

/**
 * Posts the popup of a demand change when the route is open.
 * @param {Object} state city state
 * @param {Object} event event record
 * @param {number} phrase announcement phrase base
 * @param {number} message message id
 * @returns {void}
 */
function demandMessage(state, event, phrase, message) {
  const trade = tradeOf(state);
  if (!trade?.routeOpen?.(event.routeRuntimeValue)) return;
  const phrases = announcement(state, event, phrase);
  post(state, message, {
    argument0: trade.cityForRoute?.(event.routeRuntimeValue) ?? 0,
    argument1: event.itemRuntimeValue,
    phrases,
  });
}

/**
 * Raises or lowers a trade price pair (EventProcessPriceIncrease and EventProcessPriceDecrease).
 * @param {Object} state city state
 * @param {Object} event event record
 * @param {boolean} increase true for an increase
 * @returns {void}
 */
function priceChange(state, event, increase) {
  if (!isEventDue(state, event)) return;
  markFired(event);
  const trade = tradeOf(state);
  if (!trade) return;
  const row = event.itemRuntimeValue * 2;
  const amount = event.amountRuntimeValue;
  if (increase) {
    trade.prices[row] += amount;
    trade.prices[row + 1] += amount;
  } else {
    if (trade.prices[row + 1] <= 0) return;
    if (trade.prices[row + 1] > amount) {
      trade.prices[row] -= amount;
      trade.prices[row + 1] -= amount;
    } else {
      trade.prices[row] = PRICE_FLOOR_BUY;
      trade.prices[row + 1] = 0;
    }
  }
  const phrases = announcement(state, event, increase ? Phrase.priceIncrease : Phrase.priceDecrease);
  post(state, increase ? EventMessage.priceIncrease : EventMessage.priceDecrease, {
    argument0: amount, argument1: event.itemRuntimeValue, phrases,
  });
  chain(state, event, event.onCompleted, 0);
}

/**
 * Starts a sea or land trader cooldown when the empire has such cities (EventActions.c TradeProblem).
 * @param {Object} state city state
 * @param {Object} event event record
 * @param {boolean} sea true for sea trade
 * @returns {void}
 */
function tradeProblem(state, event, sea) {
  if (!isEventDue(state, event)) return;
  markFired(event);
  const trade = tradeOf(state);
  if (trade?.cityCount?.(sea) > 0) {
    trade.setTraderCooldown?.(sea, TRADE_PROBLEM_MONTHS);
    let phrase = Phrase.seaTradeProblem;
    if (!sea) phrase = ((state.climate ?? 0) & 255) === CLIMATE_LAND_PHRASES ? Phrase.landTradeProblem : Phrase.landTradeProblemOther;
    const phrases = announcement(state, event, phrase);
    post(state, sea ? EventMessage.seaTradeProblem : EventMessage.landTradeProblem, { phrases });
  }
  chain(state, event, event.onCompleted, 0);
}

/**
 * Changes the kingdom wage rate within its limits, counting the temple bonus (EventActions.c WageChange).
 * @param {Object} state city state
 * @param {Object} event event record
 * @param {boolean} increase true for a raise
 * @returns {void}
 */
function wageChange(state, event, increase) {
  if (!isEventDue(state, event)) return;
  markFired(event);
  const bonus = state.ratingHooks?.templeWageBonus ?? 0;
  const wages = state.city.wageRateKingdom + (increase ? event.amountRuntimeValue : -event.amountRuntimeValue);
  if ((increase && bonus + wages <= WAGES_MAX) || (!increase && bonus + wages >= WAGES_MIN)) {
    state.city.wageRateKingdom = wages;
    const phrases = announcement(state, event, increase ? Phrase.wageIncrease : Phrase.wageDecrease);
    post(state, increase ? EventMessage.pharaohRaisesWages : EventMessage.pharaohLowersWages, { phrases });
  }
  chain(state, event, event.onCompleted, 0);
}

/**
 * Contaminated water lowers health by more when health is high (EventProcessContaminatedWater).
 * @param {Object} state city state
 * @param {Object} event event record
 * @returns {void}
 */
function contaminatedWater(state, event) {
  if (!isEventDue(state, event)) return;
  markFired(event);
  const health = state.city.healthRating;
  state.eventHooks?.changeHealth?.(state, health > 80 ? -50 : (health > 60 ? -40 : -25));
  post(state, EventMessage.contaminatedWater, { phrases: announcement(state, event, Phrase.contaminatedWater) });
  chain(state, event, event.onCompleted, 0);
}

/**
 * Destroys the first building of a kind and posts the matching message (gold mine collapse and clay pit flood).
 * @param {Object} state city state
 * @param {Object} event event record
 * @param {string} kind building kind name for the host hook
 * @param {number} message message id
 * @param {boolean} announce whether the gold mine announcement is used
 * @returns {void}
 */
function destroyBuilding(state, event, kind, message, announce) {
  if (!isEventDue(state, event)) return;
  markFired(event);
  const grid = state.eventHooks?.destroyFirstBuilding?.(state, kind) ?? 0;
  if (grid !== 0) {
    const phrases = announce ? announcement(state, event, Phrase.goldMineCollapse) : null;
    post(state, message, { argument1: grid, phrases });
  }
  chain(state, event, event.onCompleted, 0);
}

/**
 * Plague-style events: a host effect plus a popup (EventActions.c Plague).
 * @param {Object} state city state
 * @param {Object} event event record
 * @param {string} hook host hook name
 * @param {boolean} amountHook whether the hook takes the event amount
 * @param {number} message message id
 * @param {boolean} effectAfterMessage run the effect after the popup (hailstorm)
 * @returns {void}
 */
function plague(state, event, hook, amountHook, message, effectAfterMessage) {
  if (!isEventDue(state, event)) return;
  markFired(event);
  const run = () => (amountHook
    ? state.eventHooks?.[hook]?.(state, event.amountRuntimeValue)
    : state.eventHooks?.[hook]?.(state));
  if (!effectAfterMessage) run();
  post(state, message, {});
  if (effectAfterMessage) run();
  chain(state, event, event.onCompleted, 0);
}

/**
 * Reputation change: the kingdom rating moves by the event amount (EventProcessReputationIncrease and Decrease).
 * @param {Object} state city state
 * @param {Object} event event record
 * @param {boolean} increase true for an increase
 * @returns {void}
 */
function reputationChange(state, event, increase) {
  if (!isEventDue(state, event)) return;
  const amount = event.amountRuntimeValue;
  if (increase) {
    const parent = eventAt(state.scenarioEvents ?? [], event.parentId);
    const phrases = announcement(state, event, Phrase.reputationIncrease);
    post(state, EventMessage.textTemplate, { argument0: parent ? parent.id : event.id, phrases });
    state.city.kingdomRating = clampRating(state.city.kingdomRating + amount);
  } else {
    const phrases = announcement(state, event, Phrase.reputationDecrease);
    post(state, EventMessage.textTemplate, { argument0: event.id, phrases });
    state.city.kingdomRating = clampRating(state.city.kingdomRating - amount);
    state.city.ignoredRequestPenalty = amount;
  }
  markFired(event);
  event.isActive = 0;
  chain(state, event, event.onCompleted, 0);
}

/**
 * Scenario message event: a popup with the event's text (EventProcessMessage).
 * @param {Object} state city state
 * @param {Object} event event record
 * @returns {void}
 */
function messageEvent(state, event) {
  if (!isEventDue(state, event)) return;
  markFired(event);
  const phrases = new Array(PHRASE_LIST_LENGTH).fill(-1);
  if (event.subtype < 4) {
    phrases[PHRASE_FIRST] = 146 + 4 * event.subtype;
    phrases[PHRASE_NONE] = 147 + 4 * event.subtype;
    phrases[PHRASE_TEXT] = state.eventHooks?.announcementText?.(state, event) ?? -1;
  }
  state.eventHooks?.buildPayload?.(state, event, phrases);
  let type = EventMessage.textTemplate;
  if (event.subtype === 0) type = EventMessage.egyptianCitySaved;
  else if (event.subtype === 1) type = EventMessage.pharaohArmyMonthsAwayWon;
  post(state, type, { phrases });
  chain(state, event, event.onCompleted, 0);
}

/**
 * Next-flood quality change (FloodManagerOverrideNextFloodQuality): worse reduces, better raises the next flood.
 * @param {Object} state city state with flood.settings and the CRT random state
 * @param {Object} event event record
 * @param {number} amount 0 for a worse flood, FLOOD_BETTER for a better one
 * @returns {void}
 */
function floodChange(state, event, amount) {
  if (state.editorActive === 1 || !isEventDue(state, event)) return;
  markFired(event);
  const settings = floodSettingsOf(state);
  const crtNext = () => crtRandom(state);
  const worse = amount === 0;
  if (settings) {
    if (worse) decreaseNextFloodQuality(settings, crtNext);
    else increaseNextFloodQuality(settings, crtNext);
  }
  const phrases = new Array(PHRASE_LIST_LENGTH).fill(0);
  phrases[PHRASE_FIRST] = worse ? 247 : 251;
  phrases[PHRASE_NONE] = worse ? 248 : 252;
  phrases[PHRASE_TEXT] = state.eventHooks?.announcementText?.(state, event) ?? 0;
  state.eventHooks?.buildPayload?.(state, event, phrases);
  post(state, worse ? EventMessage.nilometerNoInundation : EventMessage.nilometerPerfect, { phrases });
  chain(state, event, event.onCompleted, 0);
}

/**
 * City status change: the city of the route changes type with its announcement and popup (EventProcessCityStatusChange).
 * @param {Object} state city state with state.empire
 * @param {Object} event event record
 * @returns {void}
 */
function cityStatusChange(state, event) {
  if (!isEventDue(state, event)) return;
  markFired(event);
  const city = statusChangeCity(state, event);
  if (city) {
    const { message, none } = statusAnnouncement(event.subtype);
    const phrases = announcement(state, event, none);
    applyCityStatus(state, event, city);
    post(state, message, { phrases });
  }
  chain(state, event, event.onCompleted, 0);
}

/**
 * Cancels a pending invasion event (EventInvasionCalledOff): it is no longer active and counts as fired.
 * @param {Object} event event record
 * @returns {void}
 */
export function invasionCalledOff(event) {
  event.isActive = 0;
  markFired(event);
}

/**
 * Runs the handler of one event for its type (EventProcess). Unknown and no-op types do nothing.
 * @param {Object} state city state with scenarioEvents
 * @param {Object} event event record
 * @returns {void}
 */
export function processScenarioEvent(state, event) {
  switch (event.type) {
    case EventType.request: state.eventHooks?.request?.(state, event); break;
    case EventType.seaTradeProblem: tradeProblem(state, event, true); break;
    case EventType.landTradeProblem: tradeProblem(state, event, false); break;
    case EventType.wageIncrease: wageChange(state, event, true); break;
    case EventType.wageDecrease: wageChange(state, event, false); break;
    case EventType.contaminatedWater: contaminatedWater(state, event); break;
    case EventType.goldMineCollapse:
      destroyBuilding(state, event, "goldMine", EventMessage.goldMineCollapse, true); break;
    case EventType.clayPitFlood:
      destroyBuilding(state, event, "clayPit", EventMessage.floodedClayPit, false); break;
    case EventType.demandIncrease: demandChange(state, event, true); break;
    case EventType.demandDecrease: demandChange(state, event, false); break;
    case EventType.priceIncrease: priceChange(state, event, true); break;
    case EventType.priceDecrease: priceChange(state, event, false); break;
    case EventType.reputationIncrease: reputationChange(state, event, true); break;
    case EventType.reputationDecrease: reputationChange(state, event, false); break;
    case EventType.cityStatusChange: cityStatusChange(state, event); break;
    case EventType.message: messageEvent(state, event); break;
    case EventType.floodWorse: floodChange(state, event, 0); break;
    case EventType.floodBetter: floodChange(state, event, FLOOD_BETTER); break;
    case EventType.giftFromPharaoh: state.eventHooks?.processGift?.(state, event); break;
    case EventType.locusts: plague(state, event, "locusts", false, EventMessage.plagueOfLocusts, false); break;
    case EventType.frogs: plague(state, event, "frogPlague", true, EventMessage.plagueOfFrogs, false); break;
    case EventType.hailstorm: plague(state, event, "hailstorm", false, EventMessage.hailstorm, true); break;
    case EventType.bloodRiver: plague(state, event, "bloodRiver", true, EventMessage.riverOfBlood, false); break;
    case EventType.crimeWave: plague(state, event, "crimeWave", true, EventMessage.crimeWave, false); break;
    case EventType.mummy: plague(state, event, "mummies", true, EventMessage.mummyAttacks, false); break;
    default: break;
  }
}

/** Scenario event slot of the invasion army data (native ScenarioInvasionDataEvent). */
export const SCENARIO_INVASION_DATA_EVENT = 140;
/** Number of event slots of the event table (the native ScenarioEventManager capacity). */
export const EVENT_TABLE_SIZE = 150;
/** Invasion army fields that the native EditorEventResetInvasionData clears (its offsets as field names). */
const INVASION_RESET_FIELDS = Object.freeze([
  "invasionFirstFormationId", "invasionHomeX", "invasionHomeY", "invasionLayout", "invasionDestinationX",
  "invasionDestinationY", "invasionDestinationBuildingId", "invasionIgnoreSoldiers",
]);
/** Scenario value names of an event record, each with a runtime value, a fixed value and a range. */
const SCENARIO_VALUE_NAMES = Object.freeze(["item", "amount", "year", "route", "invasion"]);
/** Crack fronts of an earthquake reset, each with an x and a y entry coordinate (native loop of ScenarioEventReset). */
const CRACK_FRONT_COUNT = 4;
/** Mask of the 7-bit random value and the 15-bit random value (native masks of the event reset). */
const MASK_7_BIT = 127;
const MASK_15_BIT = 32767;
/** Modulus and offset of the monthsMargin draw (native (seed1 & 15 bits) % 5 + 4). */
const MARGIN_MODULUS = 5;
const MARGIN_OFFSET = 4;

/**
 * Wraps a number to a signed 16-bit value (the native int16_t store).
 * @param {number} value any integer
 * @returns {number} the value as int16
 */
function int16(value) {
  return (value << 16) >> 16;
}

/**
 * Draws the runtime value of a scenario value (native ScenarioValueChoose). A fixed value is kept, a range draws one
 * value from the generator, and a fixed, minimum or maximum choice picks by the 15-bit random modulo its divisor.
 * @param {{value: number, fixed: number, min: number, max: number}} value scenario value, updated in place
 * @param {{advance: () => Object, values: Object}} rng city random generator
 * @returns {number} the native result: 0 for a fixed value, 1 for a one-value range, else the draw quotient
 */
export function scenarioValueChoose(value, rng) {
  const { fixed, min, max } = value;
  if (fixed >= 0) {
    if (min < 0) {
      value.value = int16(fixed);
      return 0;
    }
  } else if (min >= 0 && max >= 0 && max === min) {
    value.value = int16(fixed);
    return 1;
  }
  rng.advance();
  const draw = rng.values.random1_15Bit;
  if (fixed < 0) {
    const divisor = max - min;
    if (divisor === 0) throw new RangeError("ScenarioValueChoose: empty range");
    value.value = int16((draw % divisor) + min);
    return Math.trunc(draw / divisor) >>> 0;
  }
  const divisor = min < 0 ? 1 : (max >= 0 ? 3 : 2);
  let result = Math.floor(draw / divisor);
  switch (draw % divisor) {
    case 0: value.value = int16(fixed); break;
    case 1: value.value = int16(min); break;
    default:
      result = max & 65535;
      value.value = int16(result);
      break;
  }
  return result;
}

/**
 * Draws one named scenario value of an event record (its fields are <name>RuntimeValue, <name>Value (fixed), <name>Min
 * and <name>Max; the invasion value uses invasionValue and invasionFixed instead).
 * @param {Object} event event record
 * @param {string} name value name: item, amount, year, route or invasion
 * @param {Object} rng city random generator
 * @returns {number} the native result of scenarioValueChoose
 */
function chooseEventValue(event, name, rng) {
  // The invasion value is saved as invasionValue (runtime), invasionFixed, invasionMin and invasionMax.
  const runtimeName = name === "invasion" ? "invasionValue" : `${name}RuntimeValue`;
  const fixedName = name === "invasion" ? "invasionFixed" : `${name}Value`;
  const value = { value: event[runtimeName], fixed: event[fixedName], min: event[`${name}Min`], max: event[`${name}Max`] };
  const result = scenarioValueChoose(value, rng);
  event[runtimeName] = value.value;
  return result;
}

/**
 * Resets an event for its next occurrence (native ScenarioEventReset): draws its five scenario values, clears its
 * runtime state and draws the margin and coin values. An earthquake event takes the civic entry on all of its crack
 * fronts when the entry is known.
 * @param {Object} event event record, updated in place
 * @param {Object} rng city random generator
 * @param {{x: number, y: number} | null} [entry=null] civic entry of the earthquake cracks
 * @returns {number} the random2_3Bit value after the draw (the native return value)
 */
export function resetScenarioEvent(event, rng, entry = null) {
  event.flags &= ~EventFlag.fired;
  for (const name of SCENARIO_VALUE_NAMES) chooseEventValue(event, name, rng);
  event.invasionWarningsShown = 0;
  event.state = 0;
  event.monthsLeft = int16(event.month + event.yearRuntimeValue);
  event.parentId = -1;
  event.parentPhrase = -1;
  event.isActive = 0;
  event.canComplyShown = 0;
  event.parentCity = 0;
  if (event.type === EventType.earthquake && entry) {
    for (let front = 0; front < CRACK_FRONT_COUNT; front += 1) {
      event.earthquakeLocations[front * 2] = int16(entry.x);
      event.earthquakeLocations[front * 2 + 1] = int16(entry.y);
    }
  }
  rememberRandomShift(rng);
  const { values } = rng;
  values.random1_7Bit = values.seed1 & MASK_7_BIT;
  event.monthsMargin = ((values.seed1 & MASK_15_BIT) % MARGIN_MODULUS) + MARGIN_OFFSET;
  advanceRandom(rng);
  event.coin = values.seed1 & 1;
  return values.random2_3Bit;
}

/**
 * Re-arms the finished events that repeat (native EventsRearmRecurring, the end of the monthly pass). A finished event
 * that is not active is reset when it is recurring: a yearly event also moves its year by the years since the scenario
 * start. A by-favour event counts its month down and is reset when the count reaches zero.
 * @param {Object} state city state with scenarioEvents, rng, year, scenario.startYear and the optional earthquakeEntry
 * @returns {void}
 */
export function rearmRecurringEvents(state) {
  const entry = state.earthquakeEntry ?? null;
  for (const event of state.scenarioEvents ?? []) {
    const flags = event.flags;
    if ((flags & EventFlag.fired) === 0 || event.isActive !== 0) continue;
    if ((flags & EventFlag.recurring) !== 0) {
      event.flags = flags & ~EventFlag.fired;
      resetScenarioEvent(event, state.rng, entry);
      event.yearRuntimeValue = int16(event.yearRuntimeValue + int16(state.year - (state.scenario?.startYear ?? 0)));
    } else if ((flags & EventFlag.byFavour) !== 0) {
      event.month = (event.month - 1) & 255;
      if (event.month === 0) {
        event.flags &= ~EventFlag.fired;
        resetScenarioEvent(event, state.rng, entry);
      }
    }
  }
}

/**
 * Builds an empty scenario event manager (native EventManagerConstruct): the event table of 150 records with their ids,
 * no events counted, the selection at -1 and the scroll at 0. The invasion army slot is cleared and typed as an invasion.
 * The record constructor (the native constructEvent callback) runs on every record before its id is set.
 * @param {((record: Object, index: number) => void) | null} [initialize=null] constructor of each record
 * @returns {{count: number, selectedEvent: number, listScroll: number, earthquakeDue: number, monthFlag: number, events: Object[]}}
 */
export function constructEventTable(initialize = null) {
  const events = Array.from({ length: EVENT_TABLE_SIZE }, (_, index) => {
    const record = {};
    for (const [name, field] of Object.entries(EVENT_RECORD)) record[name] = field.count ? new Array(field.count).fill(0) : 0;
    if (initialize) initialize(record, index);
    record.id = index;
    return record;
  });
  const invasion = events[SCENARIO_INVASION_DATA_EVENT];
  for (const name of INVASION_RESET_FIELDS) invasion[name] = 0;
  invasion.type = EventType.invasion;
  return { count: 0, selectedEvent: -1, listScroll: 0, earthquakeDue: 0, monthFlag: 0, events };
}

/**
 * Monthly event pass (EventsMonthTick): every event that is not chain-only is processed in table order.
 * @param {Object} state city state with scenarioEvents
 * @returns {void}
 */
export function runScenarioEvents(state) {
  const events = state.scenarioEvents ?? [];
  state.invasionSearchFlag = 0;
  for (let i = 0; i < events.length; i += 1) {
    const event = events[i];
    if ((event.flags & EventFlag.chainOnly) === 0) {
      state.currentEventIndex = i;
      processScenarioEvent(state, event);
    }
  }
  state.currentEventIndex = -1;
  rearmRecurringEvents(state);
}

/**
 * Earthquake progression for one event (EarthquakeStep.c). A due earthquake starts and breaks its first tile; a
 * running one moves its crack fronts every delay ticks and stops after its duration.
 * @param {Object} state city state with rng, mapWidth, mapHeight and scenarioEvents
 * @param {Object} event earthquake event record
 * @returns {number} 1 when the event is active, 0 otherwise
 */
export function stepEarthquake(state, event) {
  if (event.type !== EventType.earthquake) return 0;
  const hooks = state.eventHooks ?? {};
  if (event.state === EARTHQUAKE_STATE_IDLE) {
    if (!isEventDue(state, event)) return 0;
    event.isActive = 1;
    event.flags |= EventFlag.fired;
    event.state = EARTHQUAKE_STATE_RUNNING;
    event.earthquakeDuration = 0;
    event.earthquakeTicks = 0;
    hooks.breakTile?.(state, event.earthquakeLocations[0], event.earthquakeLocations[1]);
    state.eventPopup = 1;
    const phrases = new Array(PHRASE_LIST_LENGTH).fill(0);
    phrases[PHRASE_NONE] = 216;
    phrases[PHRASE_FIRST] = 215;
    phrases[PHRASE_TEXT] = hooks.announcementText?.(state, event) ?? 0;
    hooks.buildPayload?.(state, event, phrases);
    const tile = (state.mapOrigin ?? 0) + event.earthquakeLocations[0] + event.earthquakeLocations[1] * MAP_GRID_STRIDE;
    post(state, EventMessage.earthquake, { phrases, argument1: tile });
    return 1;
  }
  if (event.state === EARTHQUAKE_STATE_DONE) return 0;
  event.earthquakeTicks += 1;
  if (event.earthquakeTicks < event.earthquakeDelay) return 1;
  event.earthquakeTicks = 0;
  const limit = Math.max(EARTHQUAKE_MIN_LIMIT, event.amountRuntimeValue * EARTHQUAKE_LIMIT_PER_AMOUNT);
  event.earthquakeDuration += 1;
  if (event.earthquakeDuration >= limit) {
    event.state = EARTHQUAKE_STATE_DONE;
    event.isActive = 0;
  }
  // Native reads the current 7-bit value of the game generator without advancing it.
  const r = state.rng.values.random1_7Bit & 15;
  event.earthquakeStep = r;
  const [front, dx, dy] = EARTHQUAKE_FRONTS[r];
  let x = event.earthquakeLocations[front * 2] + dx;
  let y = event.earthquakeLocations[front * 2 + 1] + dy;
  x = Math.min(Math.max(x, 0), (state.mapWidth ?? 1) - 1);
  y = Math.min(Math.max(y, 0), (state.mapHeight ?? 1) - 1);
  if (hooks.tileFree && hooks.tileFree(state, x, y) !== 0) {
    event.earthquakeLocations[front * 2] = x;
    event.earthquakeLocations[front * 2 + 1] = y;
    hooks.breakTile?.(state, x, y);
  }
  return 1;
}

/**
 * Runs the earthquake events of one tick (native EventsCheckEarthquakes): nothing without an earthquake point in the
 * scenario, and the first earthquake that starts or moves ends the pass.
 * @param {Object} state city state with scenarioEvents and the optional earthquakeEntry
 * @returns {void}
 */
export function runEarthquakeSteps(state) {
  const entry = state.earthquakeEntry;
  if (entry && (entry.x === -1 || entry.y === -1)) return;
  for (const event of state.scenarioEvents ?? []) {
    if (event.type === EventType.earthquake && stepEarthquake(state, event) !== 0) return;
  }
}
