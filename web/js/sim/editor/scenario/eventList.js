/**
 * Event list of the editor: create, delete, select and scroll events, and the summary line of a row (native EventList.c
 * and EventSummary.c). The table is `{count, selectedEvent, listScroll, events}` with every record slot in `events`.
 */
import { EVENT_RECORD } from "../../../assets/saveFile.js";
import { EventFlag, EventType } from "../../events.js";
import { hasAmount, hasDefeat, isAnswered, itemGroup, itemMinimum, rangeOf, showsItems } from "./eventModel.js";

/** Events the editor may create; the last slots are for events copied while playing. */
export const EVENT_LIMIT = 120;
/** Rows of the list. */
export const EVENT_ROWS = 12;
/** Longest summary line. */
const SUMMARY_LENGTH = 40;
/** Formation slots that are searched, their state in use, and the enemy ship walker. */
const FORMATION_END = 50;
const FORMATION_IN_USE = 1;
const ENEMY_SHIP = 92;
/** Text group of the short month names. */
const MONTH_TEXTS = 25;

/** Fields of the reset event (EditorEventReset) that are not zero, and those that become zero. */
const RESET_VALUES = Object.freeze({
  id: -1, type: 0, month: 0, onCompleted: -1, onRefusal: -1, onTooLate: -1, onDefeat: -1, flags: EventFlag.recurring,
  yearValue: -1, yearMin: 1, yearMax: 2, amountValue: -1, amountMin: 5, amountMax: 10, invasionFixed: -1, invasionMin: 0, invasionMax: 49,
  itemValue: 1, itemMin: -1, itemMax: -1, routeValue: -1, routeMin: 1, routeMax: 8, monthsInitial: 2, monthsLeft: 0, state: 0,
  isActive: 0, canComplyShown: 0, parentId: -1, phraseVariant: 0, attackTarget: 0, invasionFirstFormationId: 0, invasionHomeX: 0,
  invasionHomeY: 0, invasionLayout: 0, invasionDestinationX: 0, invasionDestinationY: 0, invasionDestinationBuildingId: 0,
  invasionIgnoreSoldiers: 0,
});

/** Fields a new event gets after the reset (EditorEventCreate). */
const CREATE_VALUES = Object.freeze({
  type: EventType.request, subtype: 0, flags: 0, itemValue: 1, itemMin: -1, itemMax: -1, yearValue: 1, yearMin: -1, yearMax: -1,
  routeValue: 1, routeMin: -1, routeMax: -1, amountValue: 8, amountMin: -1, amountMax: -1, monthsInitial: 12, onCompleted: -1,
  onRefusal: -1, onTooLate: -1, onDefeat: -1,
});

/**
 * A constructed event record (EditorEventInitialize).
 * @returns {Object} the record with every named field
 */
export function constructEvent() {
  const event = {};
  for (const [name, field] of Object.entries(EVENT_RECORD)) event[name] = field.count ? new Array(field.count).fill(0) : 0;
  Object.assign(event, { itemRuntimeValue: -1, amountRuntimeValue: -1, yearRuntimeValue: -1, routeRuntimeValue: -1, invasionValue: -1 });
  return Object.assign(event, RESET_VALUES);
}

/**
 * Whether an army or a ship of an invasion event is still on the map.
 * @param {Object} scenario editor scenario
 * @param {number} index event index
 * @returns {boolean} true when one refers to the event
 */
function invasionReferenced(scenario, index) {
  const army = scenario.formations.some((formation, id) => id > 0 && id < FORMATION_END && formation && formation.state === FORMATION_IN_USE
    && !formation.isLegion && !formation.herdKind && formation.invasionEventId === index);
  return army || scenario.walkers.some((walker, id) => id > 0 && walker && walker.state !== 0 && walker.type === ENEMY_SHIP
    && walker.invasionEventId === index);
}

/**
 * Whether an event happens this month (EditorEventDue without its flags).
 * @param {Object} scenario editor scenario
 * @param {Object} event event
 * @returns {boolean} true when it is due
 */
function isDueNow(scenario, event) {
  return scenario.currentYear === event.yearRuntimeValue + scenario.metadata.startYear && scenario.currentMonth === event.month;
}

/**
 * Finds or adds an event slot (EditorEventAppend with the editor's limit): a finished copied event is used again.
 * @param {Object} scenario editor scenario
 * @returns {Object|null} the event, or null when the list is full
 */
export function appendEvent(scenario) {
  const table = scenario.events;
  if (table.count >= EVENT_LIMIT) return null;
  for (let index = 0; index < table.count; index += 1) {
    const event = table.events[index];
    if ((event.flags & EventFlag.followUp) !== 0 && (event.flags & EventFlag.fired) !== 0 && event.isActive === 0
      && !isDueNow(scenario, event) && (event.type !== EventType.invasion || !invasionReferenced(scenario, index))) return event;
  }
  const event = table.events[table.count];
  table.count += 1;
  Object.assign(event, RESET_VALUES, { id: table.count - 1 });
  return event;
}

/**
 * Creates a new event, a request (EditorEventCreate).
 * @param {Object} scenario editor scenario
 * @returns {Object|null} the event, or null when the list is full
 */
export function createEvent(scenario) {
  const event = appendEvent(scenario);
  if (!event) return null;
  return Object.assign(event, RESET_VALUES, { id: event.id }, CREATE_VALUES);
}

/**
 * Deletes an event (EditorEventErase): the later ones move up and the links follow them.
 * @param {Object} table event table, updated in place
 * @param {number} index event index
 * @returns {boolean} false for an index outside the list
 */
export function eraseEvent(table, index) {
  if (index < 0 || index >= table.count) return false;
  // The last record keeps its values below the new end of the list, as the native move leaves them.
  const [removed] = table.events.splice(index, 1);
  const last = index === table.count - 1 ? removed : structuredClone(table.events[table.count - 2]);
  table.events.splice(table.count - 1, 0, last);
  table.count -= 1;
  for (let i = 0; i < table.count; i += 1) {
    const event = table.events[i];
    if (i >= index) event.id = i;
    for (const link of ["onCompleted", "onRefusal", "onTooLate", "onDefeat"]) if (event[link] > index) event[link] -= 1;
  }
  if (table.listScroll >= table.count) table.listScroll = Math.max(0, table.listScroll - 1);
  if (table.selectedEvent >= table.count) table.selectedEvent = -1;
  return true;
}

/**
 * Selects the event of a visible row (EditorEventSelectVisible).
 * @param {Object} table event table, updated in place
 * @param {number} row row of the list
 * @returns {boolean} true when the row holds an event, whose window opens
 */
export function selectRow(table, row) {
  const index = row + table.listScroll;
  table.selectedEvent = index >= 0 && index < table.count ? index : -1;
  return table.selectedEvent >= 0;
}

/**
 * Scrolls the list by one event (EditorEventListScroll).
 * @param {Object} table event table, updated in place
 * @param {boolean} down whether it scrolls down
 * @returns {void}
 */
export function scrollEvents(table, down) {
  if (down && table.listScroll < table.count - 1) table.listScroll += 1;
  else if (!down && table.listScroll > 0) table.listScroll -= 1;
}

/**
 * Index of an event that causes another one.
 * @param {Object} table event table
 * @param {number} id id of the caused event
 * @returns {number} the index, or -1
 */
function parentIndex(table, id) {
  return table.events.slice(0, table.count).findIndex((event) => event.onCompleted === id
    || (isAnswered(event) && (event.onRefusal === id || event.onTooLate === id)) || (hasDefeat(event) && event.onDefeat === id));
}

/**
 * Summary line of an event (EventSummaryText): when it happens, its amount and its items.
 * @param {Object} table event table
 * @param {Object} event event
 * @param {(group: number, entry: number) => string} text game text
 * @returns {string} the line, at most 40 characters
 */
export function eventSummary(table, event, text) {
  let head = `${text(MONTH_TEXTS, event.month)} `;
  if ((event.flags & EventFlag.chainOnly) !== 0) {
    const parent = parentIndex(table, event.id);
    head = parent >= 0 ? `*${parent} ` : "*** ";
  } else if ((event.flags & EventFlag.byFavour) !== 0) head = "** ";
  const year = rangeOf(event, "year");
  head += `+${year.low}${year.low < year.high ? `-${year.high}` : ""}`;
  if (hasAmount(event)) {
    const amount = rangeOf(event, "amount");
    head += ` ${amount.low}${amount.low < amount.high ? `-${amount.high}` : ""}`;
  }
  if (showsItems(event)) {
    const items = [event.itemValue, event.itemMin, event.itemMax].filter((item) => item > 0);
    head += ` ${items.map((item) => (item < itemMinimum(event) ? "" : text(itemGroup(event), item))).join("/")}`;
  }
  return head.slice(0, SUMMARY_LENGTH);
}
