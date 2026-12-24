/**
 * Chained follow-up events (EventScheduleFollowup): a parent event copies a template event from the scenario table into
 * a new follow-up record, hands it the parent's trade city and resource when they fit its ranges, sets its month and
 * year from its delay, and processes it at once when the delay is zero and the monthly filter allows it. The chain
 * step of an outcome (EventsChainTarget, EventsChain) schedules the linked chain-only event with the outcome's reason
 * phrase. Original owners: game/events/EventFollowup.c (EventScheduleFollowup), game/events/EventQueries.c
 * (ScenarioValueChoiceCount, EventUsesTradeCity, EventTypeUsesResource, EventResourceInRange, EventLinkDistinctResult),
 * game/runtime/NativeLeafQueries.c (EventDeferredAllows) and game/platform/WindowsSimulation.c (the chain hooks).
 * The appended record draws its values again (ScenarioEventReset), as the native reset hook does.
 */
import { ResourceId } from "./buildMenu.js";
import { WalkerState } from "./cityState.js";
import { EventFlag, EventType, isEventDue, processScenarioEvent, resetScenarioEvent } from "./events.js";
import { processInvasionEvent } from "./military/invasionLaunch.js";
import { reasonPhrase } from "./eventReasonPhrases.js";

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

/** Lowest resource of each event type (native eventTypeResourceMinimum), indexed by event type. */
const RESOURCE_MINIMUM = Object.freeze([
  0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
  1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
]);

/** Highest resource of each event type, exclusive (native eventTypeResourceMaximum), indexed by event type. */
const RESOURCE_MAXIMUM = Object.freeze([
  0, 38, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 36, 36,
  36, 36, 0, 0, 0, 0, 0, 0, 38, 0, 0, 0, 0, 0, 0,
]);

/** Food resources: the first food and the end of the food range, exclusive (native ResourceMinFood, ResourceMaxFood). */
const RESOURCE_MIN_FOOD = 1;
const RESOURCE_MAX_FOOD = 9;

/** Request subtypes (native RequestSubtype). */
const REQUEST_GENERIC = 0;
const REQUEST_TROOPS = 1;
const REQUEST_FESTIVAL = 3;
const REQUEST_CONSTRUCTION = 4;
const REQUEST_FAMINE = 5;
const REQUEST_CITY_IN_TROUBLE = 6;
/** Request subtype that the request resource test treats like the troops request (native case 2). */
const REQUEST_TROOPS_ALIAS = 2;

/** Flag set on a follow-up record (native EventFlagFollowUp). */
const FOLLOW_UP_FLAG = EventFlag.followUp;
/** Events the table holds before a new one is refused. */
const EVENT_LIMIT = 140;
/** Formation slots, the state of a formation in use and the walker type of the enemy transport ship. */
const FORMATION_COUNT = 50;
const FORMATION_IN_USE = 1;
const ENEMY_SHIP_WALKER = 92;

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
 * Tells whether a food resource is in the food range (native ResourceMinFood to ResourceMaxFood, exclusive).
 * @param {number} resource resource id
 * @returns {boolean} true for a food
 */
function isFood(resource) {
  return resource >= RESOURCE_MIN_FOOD && resource < RESOURCE_MAX_FOOD;
}

/**
 * Tells whether a resource is a festival supply (native IsFestivalSupply): a food, beer, linen, luxury goods or deben.
 * @param {number} resource resource id
 * @returns {boolean} true for a festival supply
 */
function isFestivalSupply(resource) {
  if (isFood(resource)) return true;
  return resource === ResourceId.Beer || resource === ResourceId.Linen
    || resource === ResourceId.LuxuryGoods || resource === ResourceId.Deben;
}

/**
 * Tells whether a resource is a building material (native IsBuildingMaterial).
 * @param {number} resource resource id
 * @returns {boolean} true for a building material
 */
function isBuildingMaterial(resource) {
  return resource === ResourceId.Bricks || resource === ResourceId.Wood || resource === ResourceId.PlainStone
    || resource === ResourceId.Limestone || resource === ResourceId.Granite || resource === ResourceId.Sandstone
    || resource === ResourceId.Deben;
}

/**
 * Tells whether a resource may be asked by a request of a subtype (native EventRequestResourceAllowed).
 * @param {{subtype?: number}} event request record
 * @param {number} resource resource id
 * @returns {boolean} true when the subtype asks for the resource
 */
export function requestResourceAllowed(event, resource) {
  switch (event.subtype ?? 0) {
    case REQUEST_GENERIC:
    case REQUEST_CITY_IN_TROUBLE:
      return resource !== ResourceId.Troops && resource !== ResourceId.Gold && resource !== ResourceId.UnusedResource;
    case REQUEST_TROOPS:
    case REQUEST_TROOPS_ALIAS:
      return resource === ResourceId.Troops;
    case REQUEST_FESTIVAL:
      return isFestivalSupply(resource);
    case REQUEST_CONSTRUCTION:
      return isBuildingMaterial(resource);
    case REQUEST_FAMINE:
      return isFood(resource);
    default:
      return false;
  }
}

/**
 * Tells whether a Pharaoh gift may give a resource (native EventGiftResourceAllowed): not troops and not the unused slot.
 * @param {number} resource resource id
 * @returns {boolean} true for a gift resource
 */
export function giftResourceAllowed(resource) {
  return resource !== ResourceId.Troops && resource !== ResourceId.UnusedResource;
}

/**
 * Tells whether an event type may carry a resource (native EventResourceInRange): the resource lies in the type's
 * minimum and maximum, and the type's own allow list accepts it.
 * @param {{type: number, subtype?: number}} event event record
 * @param {number} resource resource id
 * @returns {boolean} true when the event may carry the resource
 */
export function eventResourceInRange(event, resource) {
  if (resource < RESOURCE_MINIMUM[event.type] || resource >= RESOURCE_MAXIMUM[event.type]) return false;
  switch (event.type) {
    case EventType.request:
      return requestResourceAllowed(event, resource);
    case EventType.giftFromPharaoh:
      return giftResourceAllowed(resource);
    case EventType.demandIncrease:
    case EventType.demandDecrease:
    case EventType.priceIncrease:
    case EventType.priceDecrease:
      return resource !== ResourceId.UnusedResource && resource !== ResourceId.Gold;
    default:
      return true;
  }
}

/**
 * Tells whether a scenario event index is still ahead of the monthly scan and not deferred (native EventDeferredAllows):
 * an invasion is allowed while the invasion search flag is set, any other event while it is clear. The scan index and
 * the flag are read from the state (currentEventIndex, invasionSearchFlag) and read as 0 when absent.
 * @param {{scenarioEvents?: Object[], currentEventIndex?: number, invasionSearchFlag?: number}} state city state
 * @param {number} index event index
 * @returns {boolean} true when the event is allowed now
 */
export function eventDeferredAllows(state, index) {
  const first = state.currentEventIndex ?? -1;
  const events = state.scenarioEvents ?? [];
  if (first < 0 || first > index) return false;
  if (index < 0 || index >= events.length) return false;
  const phase = state.invasionSearchFlag ?? 0;
  return events[index].type === EventType.invasion ? phase !== 0 : phase === 0;
}

/**
 * Tells whether an invasion event still has an enemy company or an enemy transport ship on the map (InvasionReferenced).
 * @param {Object} state city state with formations and walkers
 * @param {number} index event index
 * @returns {boolean} true when the event record must stay
 */
function invasionReferenced(state, index) {
  const formations = state.formations ?? [];
  for (let id = 1; id < FORMATION_COUNT && id < formations.length; id += 1) {
    const f = formations[id];
    if (f && f.state === FORMATION_IN_USE && !f.isLegion && !f.herdKind && f.invasionEventId === index) return true;
  }
  return (state.walkers ?? []).some((walker, id) => id > 0 && walker && walker.state !== WalkerState.Unused
    && walker.type === ENEMY_SHIP_WALKER && walker.invasionEventId === index);
}

/**
 * Finds the slot of a new event (EditorEventAppend): the first finished follow-up that is not due this month and has no
 * invaders left, else the end of the table while it has fewer than 140 events.
 * @param {Object} state city state with scenarioEvents
 * @returns {number} the event index, or -1 when the table is full
 */
function followupSlot(state) {
  const events = state.scenarioEvents;
  for (let index = 0; index < events.length; index += 1) {
    const event = events[index];
    if ((event.flags & FOLLOW_UP_FLAG) !== 0 && (event.flags & EventFlag.fired) !== 0 && !event.isActive
      && !isEventDue(state, event, true) && (event.type !== EventType.invasion || !invasionReferenced(state, index))) {
      return index;
    }
  }
  return events.length < EVENT_LIMIT ? events.length : -1;
}

/**
 * Creates the follow-up record of a template: a copy of the template in a free slot with its values drawn again
 * (ScenarioEventReset), the follow-up flag, and the trade city and resource of the parent when they fit the template ranges.
 * @param {Object} state city state with scenarioEvents and rng
 * @param {Object} parent parent event record
 * @param {Object} template template event record
 * @returns {Object|null} the new event record in state.scenarioEvents, or null when the table is full
 */
function appendFollowup(state, parent, template) {
  const events = state.scenarioEvents;
  const slot = followupSlot(state);
  if (slot < 0) return null;
  const event = events[slot] ?? {};
  for (const [name, value] of Object.entries(template)) event[name] = Array.isArray(value) ? value.slice() : value;
  event.id = slot;
  events[slot] = event;
  if (state.rng) resetScenarioEvent(event, state.rng, state.earthquakeEntry ?? null);
  event.flags = FOLLOW_UP_FLAG;
  if (eventUsesTradeCity(event) === eventUsesTradeCity(parent)) {
    const route = fixedRange(event.routeValue, event.routeMin, event.routeMax);
    if (route.low <= parent.routeRuntimeValue && parent.routeRuntimeValue <= route.high) {
      event.routeRuntimeValue = parent.routeRuntimeValue;
    }
  }
  if (eventUsesResource(event) && eventUsesResource(parent) && eventResourceInRange(event, parent.itemRuntimeValue)) {
    const item = fixedRange(event.itemValue, event.itemMin, event.itemMax);
    if (item.low <= parent.itemRuntimeValue && parent.itemRuntimeValue <= item.high) {
      event.itemRuntimeValue = parent.itemRuntimeValue;
    }
  }
  return event;
}

/**
 * Runs a follow-up whose delay is zero and whose monthly filter allows it (the immediate branch of
 * EventScheduleFollowup): an invasion launches, any other event is processed.
 * @param {Object} state city state
 * @param {Object} event the follow-up record
 * @returns {void}
 */
function processFollowup(state, event) {
  if (event.type === EventType.invasion) processInvasionEvent(state, event);
  else processScenarioEvent(state, event);
}

/**
 * Schedules a follow-up of a parent event from a template (EventScheduleFollowup): the record is appended, takes the
 * parent's phrase, city, amount and item, and is due after its delay in months from the current month. A delay of zero
 * is processed at once when the monthly filter allows it. A missing template schedules nothing.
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
  if (!event) return null;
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
  if (delay === 0 && !eventDeferredAllows(state, event.id)) processFollowup(state, event);
  return event;
}

/**
 * Tells whether a linked event is a chain target of an event (EventsChainTarget, EventLinkDistinctResult): the link must
 * name a chain-only event other than the event itself.
 * @param {{scenarioEvents?: Object[]}} state city state
 * @param {{id: number}} event the event that holds the link
 * @param {number} target the linked event index
 * @returns {boolean} true when the link is a chain step
 */
export function isChainTarget(state, event, target) {
  const events = state.scenarioEvents ?? [];
  if (target < 0 || target >= events.length) return false;
  return (events[target].flags & EventFlag.chainOnly) !== 0 && target !== event.id;
}

/**
 * Runs the chain step of an outcome (EventsChain): the linked chain-only event is scheduled as a follow-up of the event,
 * with the outcome's reason phrase.
 * @param {Object} state city state
 * @param {Object} event the event that holds the link
 * @param {number} target the linked event index
 * @param {number} action outcome (EventOutcome)
 * @returns {Object|null} the follow-up record, or null when the template does not exist
 */
export function chainFollowup(state, event, target, action) {
  return scheduleFollowup(state, event, target, reasonPhrase(state, event, action));
}
