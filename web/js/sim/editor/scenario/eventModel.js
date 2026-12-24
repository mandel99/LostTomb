/**
 * Rules of one scenario event in the event window: which fields a type has, its resources and the edits of the window's
 * buttons (native EventQueries.c type tables and EventButtons.c).
 */
import { EventFlag, EventType } from "../../events.js";
import { ResourceId } from "../../buildMenu.js";
import { int16 } from "./numericInput.js";

/** Number of event types, the empty type 0 included. */
export const EVENT_TYPE_COUNT = 30;
/** Kinds of a request (native RequestSubtype); troop requests have two kinds. */
export const RequestKind = Object.freeze({ Generic: 0, Troops: 1, TroopsSecond: 2, Festival: 3, Construction: 4, Famine: 5, CityInTrouble: 6 });
/** Links of an event to the event it causes. */
export const EventLink = Object.freeze({ Completed: 0, Refused: 1, TooLate: 2, Defeat: 3 });
/** Event field of each link. */
export const LINK_FIELDS = Object.freeze(["onCompleted", "onRefusal", "onTooLate", "onDefeat"]);
/** Gods a festival can be for, and the places an invasion can aim at. */
export const FESTIVAL_GODS = 5;
const ATTACK_TARGETS = 5;
/** First invasion route whose phrase is a number. */
const PHRASE_FIRST_ROUTE = 9;

/** Types drawn with a city or invasion point, with a resource and with an amount. */
const CITY_TYPES = new Set([
  EventType.request, EventType.invasion, EventType.earthquake, EventType.revolt, EventType.seaTradeProblem, EventType.landTradeProblem,
  EventType.wageIncrease, EventType.wageDecrease, EventType.demandIncrease, EventType.demandDecrease, EventType.reputationIncrease,
  EventType.reputationDecrease, EventType.cityStatusChange, EventType.message, EventType.giftFromPharaoh,
]);
const POINT_TYPES = new Set([EventType.invasion, EventType.earthquake, EventType.revolt]);
const TRADE_TYPES = Object.freeze([EventType.demandIncrease, EventType.demandDecrease, EventType.priceIncrease, EventType.priceDecrease]);
const RESOURCE_TYPES = new Set([EventType.request, EventType.invasion, ...TRADE_TYPES, EventType.giftFromPharaoh]);
const AMOUNT_TYPES = new Set([
  EventType.request, EventType.invasion, EventType.earthquake, EventType.wageIncrease, EventType.wageDecrease, EventType.priceIncrease,
  EventType.priceDecrease, EventType.reputationIncrease, EventType.reputationDecrease, EventType.giftFromPharaoh, EventType.frogs,
  EventType.bloodRiver, EventType.crimeWave, EventType.mummy,
]);
/** Item limits: the first id past the last one. */
const ITEM_END = new Map([
  [EventType.request, 38], [EventType.invasion, 5], ...TRADE_TYPES.map((type) => [type, 36]), [EventType.giftFromPharaoh, 38],
]);
/** Text groups of the resources and of the invading armies. */
const RESOURCE_TEXTS = 23;
const ARMY_TEXTS = 34;
/** Kinds of an event type: how many and their text group. */
const SUBTYPES = new Map([[EventType.request, [7, 149]], [EventType.cityStatusChange, [5, 35]], [EventType.message, [4, 150]]]);

const FESTIVAL_GOODS = new Set([ResourceId.Beer, ResourceId.Linen, ResourceId.LuxuryGoods, ResourceId.Deben]);
const BUILDING_GOODS = new Set([
  ResourceId.Bricks, ResourceId.Wood, ResourceId.PlainStone, ResourceId.Limestone, ResourceId.Granite, ResourceId.Sandstone, ResourceId.Deben,
]);

/** Whether the type shows its route or point boxes (EventTypeUsesCity). @param {Object} event event @returns {boolean} yes or no */
export const usesCity = (event) => CITY_TYPES.has(event.type);
/** Whether the route boxes name an invasion point (EventTypeIsInvasion). @param {Object} event event @returns {boolean} yes or no */
export const usesPoint = (event) => POINT_TYPES.has(event.type);
/** Whether the type has the three item boxes (EventTypeResourceEnabled). @param {Object} event event @returns {boolean} yes or no */
export const showsItems = (event) => RESOURCE_TYPES.has(event.type);
/** Whether the type has an amount (EventTypeHasAmount). @param {Object} event event @returns {boolean} yes or no */
export const hasAmount = (event) => AMOUNT_TYPES.has(event.type);
/** Whether the event is an invasion (EventIsInvasionKind). @param {Object} event event @returns {boolean} yes or no */
export const isInvasion = (event) => event.type === EventType.invasion;
/** Whether the event counts months (EventHasMonths). @param {Object} event event @returns {boolean} yes or no */
export const hasMonths = (event) => event.type === EventType.request || event.type === EventType.invasion;
/** Whether the player answers the event (EventTypeChains). @param {Object} event event @returns {boolean} yes or no */
export const isAnswered = (event) => event.type === EventType.request || event.type === EventType.giftFromPharaoh;
/** Whether troops can be defeated (EventHasFollowup). @param {Object} event event @returns {boolean} yes or no */
export const hasDefeat = (event) => event.type === EventType.request && (event.subtype === RequestKind.Troops || event.subtype === RequestKind.TroopsSecond);
/** Whether the phrase is the god of a festival (EditorEventHasPhraseList). @param {Object} event event @returns {boolean} yes or no */
export const hasFestivalGod = (event) => event.type === EventType.request && event.subtype === RequestKind.Festival;
/** Number of kinds of the type (EditorEventSubtypeCount). @param {Object} event event @returns {number} the count, 0 without kinds */
export const subtypeCount = (event) => SUBTYPES.get(event.type)?.[0] ?? 0;
/** Text group of the kinds (EventSubtypeGroup). @param {Object} event event @returns {number} the group, -1 without kinds */
export const subtypeGroup = (event) => SUBTYPES.get(event.type)?.[1] ?? -1;
/** Lowest item id (EventTypeResourceMinimum). @param {Object} event event @returns {number} the id */
export const itemMinimum = (event) => (RESOURCE_TYPES.has(event.type) ? 1 : 0);
/** First id past the items (EventTypeResourceMaximum). @param {Object} event event @returns {number} the id */
export const itemEnd = (event) => ITEM_END.get(event.type) ?? 0;

/**
 * Text group of the items (EventTypeResourceGroup).
 * @param {Object} event event
 * @returns {number} the group, -1 without items
 */
export function itemGroup(event) {
  if (!showsItems(event)) return -1;
  return isInvasion(event) ? ARMY_TEXTS : RESOURCE_TEXTS;
}

/**
 * Whether the phrase of an invasion is a number (EditorEventHasPhraseNumber): its highest route is a sea or later one.
 * @param {Object} event event
 * @returns {boolean} true for the number
 */
export function hasPhraseNumber(event) {
  if (!isInvasion(event)) return false;
  if (event.routeValue < 0) return event.routeMax >= PHRASE_FIRST_ROUTE;
  return event.routeMin < 0 && event.routeValue >= PHRASE_FIRST_ROUTE;
}

/**
 * Whether a request of a kind can ask for a resource (EventRequestResourceAllowed).
 * @param {number} kind request kind
 * @param {number} resource resource id
 * @returns {boolean} true when allowed
 */
function requestAllows(kind, resource) {
  const isFood = resource >= ResourceId.Grain && resource < ResourceId.ResourceFoodEnd;
  switch (kind) {
    case RequestKind.Generic: case RequestKind.CityInTrouble:
      return resource !== ResourceId.Troops && resource !== ResourceId.Gold && resource !== ResourceId.UnusedResource;
    case RequestKind.Troops: case RequestKind.TroopsSecond: return resource === ResourceId.Troops;
    case RequestKind.Festival: return isFood || FESTIVAL_GOODS.has(resource);
    case RequestKind.Construction: return BUILDING_GOODS.has(resource);
    case RequestKind.Famine: return isFood;
    default: return false;
  }
}

/**
 * Whether an item fits the event (EventResourceInRange).
 * @param {Object} event event
 * @param {number} item item id
 * @returns {boolean} true when it can be chosen
 */
export function itemAllowed(event, item) {
  if (item < itemMinimum(event) || item >= itemEnd(event)) return false;
  if (event.type === EventType.request) return requestAllows(event.subtype, item);
  if (event.type === EventType.giftFromPharaoh) return item !== ResourceId.Troops && item !== ResourceId.UnusedResource;
  if (TRADE_TYPES.includes(event.type)) return item !== ResourceId.UnusedResource && item !== ResourceId.Gold;
  return true;
}

/**
 * Items the event can have (EventResourceList).
 * @param {Object} event event
 * @returns {number[]} item ids in order
 */
export function allowedItems(event) {
  const items = [];
  for (let item = itemMinimum(event); item < itemEnd(event); item += 1) if (itemAllowed(event, item)) items.push(item);
  return items;
}

/**
 * Types of the type list: earthquakes, revolts and a new pharaoh cannot be chosen, the mummy only after its cheat.
 * @param {boolean} mummyAllowed whether the mummy is offered
 * @returns {number[]} event types
 */
export function selectableTypes(mummyAllowed) {
  const hidden = [0, EventType.earthquake, EventType.revolt, EventType.changePharaoh, ...(mummyAllowed ? [] : [EventType.mummy])];
  return Array.from({ length: EVENT_TYPE_COUNT }, (_, type) => type).filter((type) => !hidden.includes(type));
}

/**
 * Changes the type (EditorEventSetType): the items start over, and only an invasion can come by the kingdom's favour.
 * @param {Object} event event, updated in place
 * @param {number} type new type
 * @returns {void}
 */
export function setEventType(event, type) {
  if (event.type === type) return;
  event.type = type;
  Object.assign(event, { itemValue: 1, itemMin: -1, itemMax: -1 });
  if ((event.flags & EventFlag.byFavour) !== 0 && type !== EventType.invasion) event.flags = 0;
}

/**
 * Moves chosen items into the earlier free places.
 * @param {number[]} items three item ids, negative when free; updated in place
 * @returns {number[]} the same list
 */
function compactItems(items) {
  if (items[0] < 0 && items[1] >= 0) [items[0], items[1]] = [items[1], -1];
  else if (items[0] < 0 && items[2] >= 0) [items[0], items[2]] = [items[2], -1];
  if (items[1] < 0 && items[2] >= 0) [items[1], items[2]] = [items[2], -1];
  return items;
}

/**
 * Stores the three items of an event.
 * @param {Object} event event, updated in place
 * @param {number[]} items item ids
 * @returns {void}
 */
function storeItems(event, items) {
  [event.itemValue, event.itemMin, event.itemMax] = compactItems(items);
}

/**
 * Changes the kind (EditorEventSubtypeChosen): items that the new kind refuses leave, the first one is replaced.
 * @param {Object} event event, updated in place
 * @param {number} subtype new kind
 * @returns {void}
 */
export function setEventSubtype(event, subtype) {
  if (subtype < 0 || subtype >= subtypeCount(event) || event.subtype === subtype) return;
  event.subtype = subtype;
  if (!showsItems(event)) return;
  const first = allowedItems(event)[0] ?? 0;
  storeItems(event, [event.itemValue, event.itemMin, event.itemMax].map((item, i) => (itemAllowed(event, item) ? item : i === 0 ? first : -1)));
}

/**
 * Stores a chosen item (EditorEventItemChosen).
 * @param {Object} event event, updated in place
 * @param {number} place item box 0 to 2
 * @param {number} item chosen item; one below the lowest id frees the box
 * @returns {void}
 */
export function setEventItem(event, place, item) {
  const items = [event.itemValue, event.itemMin, event.itemMax];
  items[place] = itemMinimum(event) > 0 && item < itemMinimum(event) ? -1 : item;
  storeItems(event, items);
}

/**
 * Limits of a value range as its two boxes show them: a fixed value is both, a random one its limits.
 * @param {Object} event event
 * @param {string} name range name: year, amount, invasion or route
 * @returns {{low: number, high: number}} the limits, -1 for none
 */
export function rangeOf(event, name) {
  const [fixed, min, max] = rangeFields(name).map((field) => event[field]);
  if (fixed < 0) return { low: min, high: max };
  return min < 0 ? { low: fixed, high: fixed } : { low: -1, high: -1 };
}

/**
 * Event fields of a range: the fixed value and the limits.
 * @param {string} name range name
 * @returns {string[]} the three field names
 */
function rangeFields(name) {
  return [name === "invasion" ? "invasionFixed" : `${name}Value`, `${name}Min`, `${name}Max`];
}

/**
 * Edits one box of a range (EditRange): the boxes stay in order, and equal or missing limits make a fixed value.
 * @param {Object} event event, updated in place
 * @param {string} name range name: year, amount, invasion or route
 * @param {number} box 0 the low box, 1 the high box
 * @param {number} value new value
 * @returns {void}
 */
export function editRange(event, name, box, value) {
  let { low, high } = rangeOf(event, name);
  let stored = null;
  if (box === 1) {
    if (low > value) low = value;
    if (low < 0 || low === value) stored = [value, -1, -1];
    else stored = value < 0 ? [low, -1, -1] : [-1, low, value];
  } else if (box === 0) {
    if (high < value) high = value;
    if (value < 0 || high === value) stored = [high, -1, -1];
    else stored = high < 0 ? [value, -1, -1] : [-1, value, high];
  }
  if (stored) rangeFields(name).forEach((field, i) => { event[field] = int16(stored[i]); });
}

/**
 * Next trigger of the event (EditorEventTriggerButton): once, every year, only after another event, and for an invasion
 * by the kingdom's favour.
 * @param {Object} event event, updated in place
 * @returns {void}
 */
export function nextTrigger(event) {
  if (event.flags === 0) event.flags = EventFlag.recurring;
  else if ((event.flags & EventFlag.recurring) !== 0) event.flags = EventFlag.chainOnly;
  else if ((event.flags & EventFlag.chainOnly) !== 0) event.flags = isInvasion(event) ? EventFlag.byFavour : 0;
  else event.flags = 0;
}

/**
 * Next aim of an invasion (EditorEventAttackTargetButton).
 * @param {Object} event event, updated in place
 * @returns {void}
 */
export function nextAttackTarget(event) {
  if (!isInvasion(event)) return;
  event.attackTarget += 1;
  if (event.attackTarget >= ATTACK_TARGETS) event.attackTarget = 0;
}

/**
 * Whether the event has a link (HasLink).
 * @param {Object} event event
 * @param {number} link link id (EventLink)
 * @returns {boolean} true when the window shows it
 */
export function hasLink(event, link) {
  if (link === EventLink.Completed) return true;
  return link === EventLink.Defeat ? hasDefeat(event) : isAnswered(event);
}
