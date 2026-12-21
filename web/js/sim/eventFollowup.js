/**
 * Chained follow-up events (EventScheduleFollowup): a parent event copies a template event from the scenario table into
 * a new follow-up record, hands it the parent's trade city and resource when they fit its ranges, and sets its month
 * and year from its delay. Original owners: game/events/EventFollowup.c (EventScheduleFollowup) and
 * game/events/EventQueries.c (ScenarioValueChoiceCount, EventUsesTradeCity, EventTypeUsesResource).
 * Not ported: the reset of the appended record (the native reset hook), the per-type resource allow lists
 * (EventResourceInRange; a resource inside the type's minimum and maximum is taken as allowed), and the immediate
 * processing of a follow-up with no delay, which the monthly event pass performs instead.
 */
import { EventFlag } from "./events.js";

/** Event types that use a trade city (native eventTypeUsesCity), indexed by event type. */
const USES_CITY = Object.freeze([
  0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0, 1, 1,
  0, 0, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0,
]);

/** Event types that are invasions (native eventTypeIsInvasion), indexed by event type. */
const IS_INVASION = Object.freeze([
  0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
]);

/** Event types that use a resource (native eventTypeUsesResource), indexed by event type. */
const USES_RESOURCE = Object.freeze([
  0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
  1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
]);

/** Flag set on a follow-up record (native EventFlagFollowUp). */
const FOLLOW_UP_FLAG = EventFlag.followUp;

/** Months in a year, used to split a delay into years and months. */
const MONTHS_PER_YEAR = 12;

/**
 * Tells whether an event type uses a trade city (native EventUsesTradeCity): a city type that is not an invasion.
 * @param {{type: number}} event event record
 * @returns {boolean} true for a trade-city event
 */
export function eventUsesTradeCity(event) {
  return USES_CITY[event.type] === 1 && IS_INVASION[event.type] !== 1;
}

/**
 * Tells whether an event type uses a resource (native EventTypeUsesResource).
 * @param {{type: number}} event event record
 * @returns {boolean} true when the type carries an item
 */
export function eventUsesResource(event) {
  return USES_RESOURCE[event.type] === 1;
}

/**
 * Counts the choices of a scenario value (native ScenarioValueChoiceCount): a fixed value has one choice, a range has
 * its width, and an unset range has none.
 * @param {number} fixed the fixed value, negative when the value is a range
 * @param {number} min lowest value of the range
 * @param {number} max highest value of the range
 * @returns {number} the number of choices
 */
export function scenarioValueChoiceCount(fixed, min, max) {
  if (fixed >= 0) {
    if (min < 0) return 1;
    return (max >= 0 ? 1 : 0) + 2;
  }
  if (min >= 0 && max >= 0) return max - min + 1;
  return 0;
}

/**
 * Works out the range a follow-up accepts for a value (native FixedRange): the full range when the value is not fixed,
 * the fixed value when it has one choice, and an empty range (-1, -1) otherwise.
 * @param {number} fixed the fixed value of the template, negative when none
 * @param {number} min lowest value of the template range
 * @param {number} max highest value of the template range
 * @returns {{low: number, high: number}} the accepted range
 */
export function fixedRange(fixed, min, max) {
  if (fixed < 0) return { low: min, high: max };
  if (scenarioValueChoiceCount(fixed, min, max) === 1) return { low: fixed, high: fixed };
  return { low: -1, high: -1 };
}

/**
 * Creates the follow-up record of a template: a copy of the template with a new id at the end of the table, the
 * follow-up flag, and the trade city and resource of the parent when they fit the template ranges.
 * @param {Object} state city state with scenarioEvents
 * @param {Object} parent parent event record
 * @param {Object} template template event record
 * @returns {Object} the new event record, appended to state.scenarioEvents
 */
function appendFollowup(state, parent, template) {
  const events = state.scenarioEvents;
  const event = { ...template, id: events.length, flags: FOLLOW_UP_FLAG };
  events.push(event);
  if (eventUsesTradeCity(event) === eventUsesTradeCity(parent)) {
    const route = fixedRange(event.routeValue, event.routeMin, event.routeMax);
    if (route.low <= parent.routeRuntimeValue && parent.routeRuntimeValue <= route.high) {
      event.routeRuntimeValue = parent.routeRuntimeValue;
    }
  }
  if (eventUsesResource(event) && eventUsesResource(parent)) {
    const item = fixedRange(event.itemValue, event.itemMin, event.itemMax);
    if (item.low <= parent.itemRuntimeValue && parent.itemRuntimeValue <= item.high) {
      event.itemRuntimeValue = parent.itemRuntimeValue;
    }
  }
  return event;
}

/**
 * Schedules a follow-up of a parent event from a template (EventScheduleFollowup): the record is appended, takes the
 * parent's phrase, city, amount and item, and is due after its delay in months from the current month. A missing
 * template schedules nothing.
 * @param {Object} state city state with scenarioEvents, month, year and scenario.startYear
 * @param {Object} parent the event that schedules the follow-up
 * @param {number} templateId id of the template event in state.scenarioEvents
 * @param {number} reason reason phrase id of the outcome that leads to the follow-up
 * @returns {Object|null} the follow-up record, or null when the template does not exist
 */
export function scheduleFollowup(state, parent, templateId, reason) {
  const template = state.scenarioEvents?.[templateId];
  if (!template || template.id !== templateId) return null;
  const event = appendFollowup(state, parent, template);
  event.parentPhrase = reason;
  event.parentId = parent.id;
  event.parentCity = eventUsesTradeCity(parent) ? parent.routeRuntimeValue & 255 : 0;
  event.parentAmount = parent.amountRuntimeValue;
  event.parentItem = parent.itemRuntimeValue;
  event.parentPhraseVariant = parent.phraseVariant;
  const delay = event.yearRuntimeValue;
  const month = (state.month + delay) % MONTHS_PER_YEAR;
  let years = Math.trunc(delay / MONTHS_PER_YEAR);
  if (month < state.month) years += 1;
  event.month = month;
  event.yearRuntimeValue = state.year - (state.scenario?.startYear ?? 0) + years;
  return event;
}
