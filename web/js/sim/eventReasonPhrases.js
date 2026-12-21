/**
 * Reason phrases of the scenario event outcomes: the group and column rows of the auto reason phrases table, the
 * message texts of completed, refused, too-late and defeat outcomes, the announcement text of a linked event, and
 * the text variant choice. Original owners: game/events/EventQueries.c (EventReasonGroup*, EventReasonColumn,
 * EventMessageText*, EventAnnouncementText, EventReasonTextVariant, EventReasonPhrase). The table of 54 groups by 36
 * columns is state.reasonTable, loaded from "auto reason phrases.txt" by the startup host.
 */
import { EventType } from "./events.js";

/** Outcome actions of an event (native EventOutcome). */
export const EventOutcome = Object.freeze({ completed: 0, refused: 1, tooLate: 2, defeat: 3 });

/** Rows (groups) and columns (linked event columns) of the reason table (native EventReasonPhraseRows, Columns). */
const REASON_ROWS = 54;
const REASON_COLUMNS = 36;
/** Number of request subtypes, invader kinds, city status subtypes and message subtypes. */
const REQUEST_SUBTYPES = 7;
const INVADERS = 4;
const CITY_STATUS_SUBTYPES = 5;
const MESSAGE_SUBTYPES = 4;
/** Number of event types (native EventTypeCount). */
const EVENT_TYPE_COUNT = 30;
/** Gift phrases: the sender's faction shifts the text by one (native sender test). */
const GIFT_SENDER_SHIFT = 1;

/** Link field of each outcome (native onCompleted, onRefusal, onTooLate, onDefeat). */
const OUTCOME_LINK = Object.freeze({
  [EventOutcome.completed]: "onCompleted",
  [EventOutcome.refused]: "onRefusal",
  [EventOutcome.tooLate]: "onTooLate",
  [EventOutcome.defeat]: "onDefeat",
});

/**
 * Values of one outcome table, by event shape: request subtype, invader, city status subtype, message subtype and
 * event type (-1 when absent).
 * @typedef {{request: number[], invasion: number[], byType: number[], cityStatus: number[], message: number[]}} ReasonValues
 */

/** Group values of the completed outcome (EventReasonGroupCompleted). */
const GROUP_COMPLETED = Object.freeze({
  request: [8, 0, 4, 11, 14, 17, 20],
  invasion: [32, 33, 34, 50],
  byType: [
    -1, -1, -1, 43, -1, -1, 44, 45, 41, 42, 46, 47, 47, 37, 38, 39, 40, 35, 36, -1, -1,
    48, 49, 53, -1, -1, -1, -1, -1, -1,
  ],
  cityStatus: [23, 24, 25, 26, 27],
  message: [28, 29, 30, 31],
});

/** Group request values of the refused outcome (EventReasonGroupRefused). */
const GROUP_REFUSED_REQUEST = Object.freeze([10, 3, 7, 13, 16, 19, 22]);
/** Group request values of the too-late outcome (EventReasonGroupTooLate). */
const GROUP_TOO_LATE_REQUEST = Object.freeze([9, 2, 6, 12, 15, 18, 21]);
/** Reason group of a gift that is refused and too late. */
const GROUP_REFUSED_GIFT = 51;
const GROUP_TOO_LATE_GIFT = 52;

/** Column values of the linked event (EventReasonColumn). */
const COLUMN_VALUES = Object.freeze({
  request: [2, 0, 1, 3, 4, 5, 6],
  invasion: [16, 17, 18, 34],
  byType: [
    -1, -1, -1, 27, -1, -1, 28, 29, 25, 26, 30, 31, 31, 21, 22, 23, 24, 19, 20, -1, -1,
    32, 33, 35, -1, -1, -1, -1, -1, -1,
  ],
  cityStatus: [7, 8, 9, 10, 11],
  message: [12, 13, 14, 15],
});

/** Message text values of the completed outcome (EventMessageTextCompleted); requests use their own tables. */
const TEXT_COMPLETED_REQUEST_OWN = Object.freeze([47, 9, 27, 65, 83, 101, 119]);
const TEXT_COMPLETED_REQUEST_SENT = Object.freeze([46, 8, 26, 64, 82, 100, 118]);
const TEXT_COMPLETED_GIFT = 287;
const TEXT_COMPLETED = Object.freeze({
  request: [0, 0, 0, 0, 0, 0, 0],
  invasion: [189, 179, 169, 262],
  byType: [
    -1, -1, -1, 217, -1, -1, 221, 225, 229, 233, 237, 241, -1, 209, 213, 201, 205, 193, 197, -1, -1,
    249, 253, -1, -1, -1, -1, -1, -1, -1,
  ],
  cityStatus: [128, 132, 136, 140, 144],
  message: [148, 152, 156, 160],
});

/** Message text values of the refused outcome (EventMessageTextRefused). */
const TEXT_REFUSED_REQUEST_OWN = Object.freeze([51, 13, 31, 69, 87, 105, 123]);
const TEXT_REFUSED_REQUEST_SENT = Object.freeze([50, 12, 30, 68, 86, 104, 122]);
const TEXT_REFUSED_GIFT = 291;

/** Message text values of the too-late outcome (EventMessageTextTooLate). */
const TEXT_TOO_LATE_REQUEST_OWN = Object.freeze([49, 11, 29, 67, 85, 103, 121]);
const TEXT_TOO_LATE_REQUEST_SENT = Object.freeze([48, 10, 28, 66, 84, 102, 120]);
const TEXT_TOO_LATE_GIFT = 289;

/** Message text values of the defeat outcome (EventMessageTextDefeat): own and sent text by subtype. */
const TEXT_DEFEAT_BY_SUBTYPE = Object.freeze({
  1: [15, 14],
  2: [33, 32],
});

/** Announcement text by request subtype (EventAnnouncementText). */
const ANNOUNCE_REQUEST = Object.freeze([53, 17, 35, 71, 89, 107, 125]);
const ANNOUNCE_INVASION = Object.freeze([190, 180, 170, 263]);
/** Announcement text of the event types with one text (EventAnnouncementText). */
const ANNOUNCE_BY_TYPE = Object.freeze({
  [EventType.earthquake]: 218,
  [EventType.seaTradeProblem]: 222,
  [EventType.landTradeProblem]: 226,
  [EventType.wageIncrease]: 230,
  [EventType.wageDecrease]: 234,
  [EventType.contaminatedWater]: 238,
  [EventType.goldMineCollapse]: 242,
  [EventType.demandIncrease]: 210,
  [EventType.demandDecrease]: 214,
  [EventType.priceIncrease]: 202,
  [EventType.priceDecrease]: 206,
  [EventType.reputationIncrease]: 194,
  [EventType.reputationDecrease]: 198,
  [EventType.floodWorse]: 250,
  [EventType.floodBetter]: 254,
});
const ANNOUNCE_GIFT = 293;
const ANNOUNCE_CITY_STATUS_FIRST = 129;
const ANNOUNCE_CITY_STATUS_STEP = 4;
const ANNOUNCE_MESSAGE_FIRST = 149;
const ANNOUNCE_MESSAGE_STEP = 4;

/** Base texts that take a variant (native baseTexts table of EventReasonTextVariant, ascending). */
const VARIANT_BASE_TEXTS = Object.freeze([
  8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
  46, 47, 48, 49, 50, 51, 52, 53, 64, 65, 66, 67, 68, 69, 70, 71,
  82, 83, 84, 85, 86, 87, 88, 89, 100, 101, 102, 103, 104, 105, 106, 107,
  118, 119, 120, 121, 122, 123, 124, 125, 128, 129, 132, 133, 136, 137,
  140, 141, 144, 145, 148, 149, 152, 153, 156, 157, 160, 161,
  169, 170, 179, 180, 189, 190, 193, 194, 197, 198, 201, 202, 205, 206,
  209, 210, 213, 214, 217, 218, 221, 222, 225, 226, 229, 230, 233, 234,
  237, 238, 241, 242, 245, 246, 249, 250, 253, 254, 262, 263,
  286, 287, 288, 289, 290, 291, 292, 293,
]);
/** First text id of the variant texts (native 298 base; variant 1 and 2 follow each base text). */
const VARIANT_TEXT_FIRST = 298;

/**
 * Reads a value table for an event shape (native EventReasonValue): request subtype, invader, city status subtype,
 * message subtype, or the event type; -1 when the shape has no entry.
 * @param {{type: number, subtype?: number, itemRuntimeValue?: number}} event event record
 * @param {ReasonValues} values the table of the outcome
 * @returns {number} the value, or -1
 */
function valueOf(event, values) {
  const subtype = event.subtype ?? 0;
  switch (event.type) {
    case EventType.request: return subtype < REQUEST_SUBTYPES ? values.request[subtype] : -1;
    case EventType.invasion: return invaderValue(event, values.invasion);
    case EventType.cityStatusChange: return subtype < CITY_STATUS_SUBTYPES ? values.cityStatus[subtype] : -1;
    case EventType.message: return subtype < MESSAGE_SUBTYPES ? values.message[subtype] : -1;
    default: return event.type < EVENT_TYPE_COUNT ? values.byType[event.type] : -1;
  }
}

/**
 * Reads the invader table entry of an invasion (native InvaderValue): the item runtime value, read as unsigned, from 1
 * to 4 picks the entry.
 * @param {{itemRuntimeValue?: number}} event invasion record
 * @param {number[]} table invader entries
 * @returns {number} the entry, or -1
 */
function invaderValue(event, table) {
  const invader = (event.itemRuntimeValue ?? 0) & 65535;
  return invader >= 1 && invader <= INVADERS ? table[invader - 1] : -1;
}

/**
 * Picks the request message of a sender-faction event (native RequestMessageText).
 * @param {{subtype?: number, senderFaction?: number}} event request record
 * @param {number[]} own text by subtype for the player's own requests
 * @param {number[]} sent text by subtype for requests sent by a faction
 * @returns {number} the text id, or -1
 */
function requestMessage(event, own, sent) {
  return requestValue(event, event.senderFaction ? sent : own);
}

/**
 * Reads a request subtype entry, -1 when the subtype is out of range.
 * @param {{subtype?: number}} event request record
 * @param {number[]} table entries by subtype
 * @returns {number} the entry, or -1
 */
function requestValue(event, table) {
  const subtype = event.subtype ?? 0;
  return subtype < REQUEST_SUBTYPES ? table[subtype] : -1;
}

/**
 * Group of a completed outcome (EventReasonGroupCompleted).
 * @param {Object} event event record
 * @returns {number} the group row, or -1
 */
function groupCompleted(event) {
  return valueOf(event, GROUP_COMPLETED);
}

/**
 * Group of a refused outcome (EventReasonGroupRefused).
 * @param {Object} event event record
 * @returns {number} the group row, or -1
 */
function groupRefused(event) {
  if (event.type === EventType.request) return requestValue(event, GROUP_REFUSED_REQUEST);
  return event.type === EventType.giftFromPharaoh ? GROUP_REFUSED_GIFT : -1;
}

/**
 * Group of a too-late outcome (EventReasonGroupTooLate).
 * @param {Object} event event record
 * @returns {number} the group row, or -1
 */
function groupTooLate(event) {
  if (event.type === EventType.request) return requestValue(event, GROUP_TOO_LATE_REQUEST);
  return event.type === EventType.giftFromPharaoh ? GROUP_TOO_LATE_GIFT : -1;
}

/**
 * Group of a defeat outcome (EventReasonGroupDefeat): request subtypes 1 and 2 only.
 * @param {{type: number, subtype?: number}} event event record
 * @returns {number} the group row, or -1
 */
function groupDefeat(event) {
  if (event.type !== EventType.request) return -1;
  if (event.subtype === 1) return 1;
  if (event.subtype === 2) return 5;
  return -1;
}

/**
 * Reason group row of an event for an outcome (native EventReasonGroup); -1 for an unknown outcome.
 * @param {Object} event event record
 * @param {number} action outcome (EventOutcome)
 * @returns {number} the group row, or -1
 */
export function reasonGroup(event, action) {
  switch (action) {
    case EventOutcome.completed: return groupCompleted(event);
    case EventOutcome.refused: return groupRefused(event);
    case EventOutcome.tooLate: return groupTooLate(event);
    case EventOutcome.defeat: return groupDefeat(event);
    default: return -1;
  }
}

/**
 * Reason column of a linked event (native EventReasonColumn).
 * @param {Object} event the linked event record
 * @returns {number} the column, or -1
 */
export function reasonColumn(event) {
  return valueOf(event, COLUMN_VALUES);
}

/**
 * Message text of the completed outcome (EventMessageTextCompleted).
 * @param {Object} event event record
 * @returns {number} the text id, or -1
 */
function messageCompleted(event) {
  if (event.type === EventType.request) return requestMessage(event, TEXT_COMPLETED_REQUEST_OWN, TEXT_COMPLETED_REQUEST_SENT);
  if (event.type === EventType.giftFromPharaoh) return TEXT_COMPLETED_GIFT - (event.senderFaction ? GIFT_SENDER_SHIFT : 0);
  return valueOf(event, TEXT_COMPLETED);
}

/**
 * Message text of the refused outcome (EventMessageTextRefused).
 * @param {Object} event event record
 * @returns {number} the text id, or -1
 */
function messageRefused(event) {
  if (event.type === EventType.request) return requestMessage(event, TEXT_REFUSED_REQUEST_OWN, TEXT_REFUSED_REQUEST_SENT);
  if (event.type === EventType.giftFromPharaoh) return TEXT_REFUSED_GIFT - (event.senderFaction ? GIFT_SENDER_SHIFT : 0);
  return -1;
}

/**
 * Message text of the too-late outcome (EventMessageTextTooLate).
 * @param {Object} event event record
 * @returns {number} the text id, or -1
 */
function messageTooLate(event) {
  if (event.type === EventType.request) return requestMessage(event, TEXT_TOO_LATE_REQUEST_OWN, TEXT_TOO_LATE_REQUEST_SENT);
  if (event.type === EventType.giftFromPharaoh) return TEXT_TOO_LATE_GIFT - (event.senderFaction ? GIFT_SENDER_SHIFT : 0);
  return -1;
}

/**
 * Message text of the defeat outcome (EventMessageTextDefeat).
 * @param {{type: number, subtype?: number, senderFaction?: number}} event event record
 * @returns {number} the text id, or -1
 */
function messageDefeat(event) {
  if (event.type !== EventType.request) return -1;
  const pair = TEXT_DEFEAT_BY_SUBTYPE[event.subtype];
  if (!pair) return -1;
  return event.senderFaction ? pair[1] : pair[0];
}

/**
 * Message text of an event for an outcome (the text part of EventReasonPhrase).
 * @param {Object} event event record
 * @param {number} action outcome (EventOutcome)
 * @returns {number} the text id, or -1
 */
function messageText(event, action) {
  switch (action) {
    case EventOutcome.completed: return messageCompleted(event);
    case EventOutcome.refused: return messageRefused(event);
    case EventOutcome.tooLate: return messageTooLate(event);
    default: return messageDefeat(event);
  }
}

/**
 * Announcement text of an event (native EventAnnouncementText), used for the text of a linked event.
 * @param {{type: number, subtype?: number, senderFaction?: number, itemRuntimeValue?: number}} event event record
 * @returns {number} the text id, or -1
 */
export function announcementText(event) {
  const subtype = event.subtype ?? 0;
  const sender = event.senderFaction ? GIFT_SENDER_SHIFT : 0;
  switch (event.type) {
    case EventType.request:
      return subtype < REQUEST_SUBTYPES ? ANNOUNCE_REQUEST[subtype] - sender : -1;
    case EventType.invasion:
      return invaderValue(event, ANNOUNCE_INVASION);
    case EventType.cityStatusChange:
      return subtype < CITY_STATUS_SUBTYPES ? ANNOUNCE_CITY_STATUS_FIRST + ANNOUNCE_CITY_STATUS_STEP * subtype : -1;
    case EventType.message:
      return subtype < MESSAGE_SUBTYPES ? ANNOUNCE_MESSAGE_FIRST + ANNOUNCE_MESSAGE_STEP * subtype : -1;
    case EventType.giftFromPharaoh:
      return ANNOUNCE_GIFT - sender;
    default:
      return ANNOUNCE_BY_TYPE[event.type] ?? -1;
  }
}

/**
 * Chooses the text of a base text by its variant (native EventReasonTextVariant): variant 0 keeps the base text, and
 * variants 1 and 2 take the paired text after the base texts. A base text outside the list, or a reason ending in a
 * variant past 2, gives -1.
 * @param {number} baseText base text id
 * @param {number} reason reason byte whose value modulo 3 is the variant
 * @returns {number} the text id, or -1
 */
export function reasonTextVariant(baseText, reason) {
  const variant = reason % 3;
  if (variant < 0) return -1;
  let first = 0;
  let end = VARIANT_BASE_TEXTS.length;
  while (first < end) {
    const middle = first + Math.floor((end - first) / 2);
    if (baseText < VARIANT_BASE_TEXTS[middle]) end = middle;
    else if (baseText > VARIANT_BASE_TEXTS[middle]) first = middle + 1;
    else return variant === 0 ? baseText : VARIANT_TEXT_FIRST + 2 * middle + variant - 1;
  }
  return -1;
}

/**
 * Looks up an event by its table index (native ScenarioEventById): an index outside the table gives null.
 * @param {Object[]} events the scenario event table
 * @param {number} id event index
 * @returns {Object|null} the record, or null
 */
function eventById(events, id) {
  return id >= 0 && id < events.length ? events[id] : null;
}

/**
 * Phrase of an event outcome (native EventReasonPhrase). The reason byte of the outcome is a variant; a variant of 6 or
 * more takes its phrase from the reason table by the event's group and the linked event's column. A variant from 3 to
 * 5 uses the linked event's announcement text, and the others the outcome's message text.
 * @param {{scenarioEvents: Object[], reasonTable?: number[][]}} state city state with the scenario events and the
 *   reason table
 * @param {Object} event event record that holds the outcome
 * @param {number} action outcome (EventOutcome)
 * @returns {number} the text id, or -1
 */
export function reasonPhrase(state, event, action) {
  const link = OUTCOME_LINK[action];
  if (link === undefined) return -1;
  let variant = event.reason?.[action] ?? 0;
  const next = eventById(state.scenarioEvents ?? [], event[link]);
  if (variant >= 6) {
    if (!next) return -1;
    const group = reasonGroup(event, action);
    const column = reasonColumn(next);
    if (group < 0 || group >= REASON_ROWS || column < 0 || column >= REASON_COLUMNS) {
      variant = 0;
    } else {
      variant = state.reasonTable?.[group]?.[column] ?? 0;
    }
  }
  if (variant >= 3 && variant <= 5 && next) return reasonTextVariant(announcementText(next), variant);
  if (variant >= 6) return -1;
  return reasonTextVariant(messageText(event, action), variant);
}
