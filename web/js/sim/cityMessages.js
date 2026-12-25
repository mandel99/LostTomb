/**
 * City message queue, publication and policy (CityMessageQueue.c, CityMessagePublish.c, CityMessagePolicy.c,
 * CityMessageText.c and MessageTokens.c). Messages are kept in a fixed table of records; a message that
 * pops up opens the message dialog at once, otherwise it waits in a small queue of sequence numbers that
 * the city screen drains one at a time. The policy decides from the message options whether a message pops
 * up or is replaced by a city warning instead.
 */
import { requestEffectSound } from "./effectSoundRequests.js";
import { postCityWarning } from "./cityWarnings.js";

/** Number of message records in the table (CityMessageRecordCapacity). */
export const MESSAGE_CAPACITY = 1000;
/** Number of pending sequence slots of the popup queue. */
export const QUEUE_SLOTS = 20;
/** Ticks the queue waits after showing a message before the next one (native delay of five). */
export const QUEUE_DELAY_TICKS = 5;
/** Records that the queue scan reads; the native end is exclusive of the last record. */
export const QUEUE_SCAN_LIMIT = 999;
/** Number of phrase slots a message record carries. */
export const PHRASE_COUNT = 15;
/** Phrase value meaning that the slot has no text id. */
export const PHRASE_MISSING = -1;
/** Message type of an unused record. */
export const NO_MESSAGE = 0;
/** Sound effect requested when a message is published (native sound id nine). */
export const MESSAGE_SOUND = 9;
/** First message id whose text is shifted by 99 (ids below this) or by 199 (ids from it). */
const TEXT_ID_SPLIT = 51;
/** Text id shift of the lower message ids. */
const TEXT_ID_SHIFT_LOW = 99;
/** Text id shift of the higher message ids. */
const TEXT_ID_SHIFT_HIGH = 199;
/** Number of population milestone messages starting at MessageId.FirstPopulationMilestone. */
const POPULATION_MILESTONE_COUNT = 10;
/** Menu option bits of the message options (the saved message settings). */
export const MessageOption = Object.freeze({
  Nilometer: 2, Festival: 32, PopulationMilestone: 4, Compliance: 8, KingdomStanding: 16,
  MinorGod: 64, TradeChange: 256, PriceChange: 128, WageChange: 512, Disease: 1024, Malaria: 2048,
  Employees: 4096,
});

/** Message ids (MessageIds.h) that the policy and the categories name. */
export const MessageId = Object.freeze({
  NoWorkingDock: 316, BlockedShip: 114,
  FirstPopulationMilestone: 100, PopulationMilestone: 101, Request: 130, TextTemplate: 131, Gift: 132, CityUnemployment: 135,
  MonumentComplete: 146, EmployeesNeeded: 136, CommonFestival: 137, GrandFestival: 139, PharaohRaisesWages: 267,
  PharaohLowersWages: 268, TradeIncreasesWithCity: 273, TradeDecreasesWithCity: 274,
  PriceIncrease: 277, PriceDecrease: 278, Illness: 301, Disease: 302, Pestilence: 303,
  CompliancePossibleDebens: 309, CompliancePossibleStorageYards: 314, SmallBlessingFromOsiris: 321,
  SmallBlessingFromBast: 325, DiseaseStrikes: 326, Malaria: 328, MinorBlessingFromRaTrade: 331,
  NilometerPredictionMediocre: 342, NilometerPredictionPoor: 343, NilometerPredictionNoInundation: 344,
  NilometerPredictionPoorOsiris: 345, NilometerPredictionMediocreOsiris: 346,
  NilometerPredictionGood: 347, NilometerPredictionExcellent: 348, NilometerPredictionPerfect: 349,
  ForeignArmyMonthsAway: 113, ForeignArmyYearAway: 118, ForeignArmyYearsAway: 119,
  BarbariansAttack: 122, LegionAttacks: 123, PharaohArmyMonthsAway: 124, PharaohArmyYearAway: 125,
  PharaohArmyYearsAway: 126, EgyptianArmyMonthsAway: 127, EgyptianArmyYearAway: 128,
  EgyptianArmyYearsAway: 129,
});

/** Message layout subtypes (MessageSubtype in MessageIds.h). */
export const MessageSubtype = Object.freeze({
  General: 0, Disaster: 1, Request: 2, Emigration: 3, Tutorial: 4, DemandChange: 5, PriceChange: 6, Invasion: 7,
});

/** City warning ids posted by the policy (WarningIds.h). */
export const WarningId = Object.freeze({
  FloodPerfect: 219, FloodExcellent: 220, FloodGood: 221, FloodMediocre: 222, FloodPoor: 223,
  FloodFail: 224, PriceIncrease: 225, PriceDecrease: 226, WagesLoweredInKingdom: 227,
  WagesRaisedInKingdom: 228, TradeDecreasesWithCity: 229, TradeIncreasesWithCity: 230,
  KingdomStandingClimbs: 231, PopulationMilestoneReached: 232, MinorGodBlessingReceived: 233,
  FestivalStarting: 234, ComplianceNowPossible: 235, DiseaseStrikes: 246, MalariaStrikes: 247,
  EmployeesNeeded: 271,
});

/** Parameter value that marks a text-template message as a kingdom standing message. */
const KINGDOM_STANDING_PARAMETER = 192;

/**
 * Text id of a message record (CityMessageTextId): the message id moved into the text file's numbering.
 * @param {number} messageId message id
 * @returns {number} text id
 */
export function messageTextId(messageId) {
  return messageId + (messageId < TEXT_ID_SPLIT ? TEXT_ID_SHIFT_LOW : TEXT_ID_SHIFT_HIGH);
}

/**
 * Category of a message for the message list filter (CityMessageSetCategory).
 * @param {number} message message id
 * @returns {number} category 0 to 8
 */
export function messageCategory(message) {
  if (ARMY_MESSAGES.has(message)) return 5;
  if (message === MessageId.Request || message === MessageId.CompliancePossibleDebens
    || message === MessageId.CompliancePossibleStorageYards) return 4;
  if (message === MessageId.Gift) return 8;
  if (message === MessageId.CityUnemployment || message === MessageId.EmployeesNeeded) return 1;
  if (message === MessageId.Illness || message === MessageId.Disease || message === MessageId.Pestilence) return 6;
  return 0;
}

/** Messages of an army on its way, which fall in the military category (category 5). */
const ARMY_MESSAGES = new Set([
  MessageId.ForeignArmyMonthsAway, MessageId.ForeignArmyYearAway, MessageId.ForeignArmyYearsAway,
  MessageId.BarbariansAttack, MessageId.LegionAttacks, MessageId.PharaohArmyMonthsAway,
  MessageId.PharaohArmyYearAway, MessageId.PharaohArmyYearsAway, MessageId.EgyptianArmyMonthsAway,
  MessageId.EgyptianArmyYearAway, MessageId.EgyptianArmyYearsAway,
]);

/**
 * A blank message record: unused type, phrases marked missing.
 * @returns {{parameter1: number, parameter2: number, year: number, type: number, sequence: number, isRead: boolean, month: number, phrases: number[]}} record
 */
export function createMessageRecord() {
  return {
    parameter1: 0, parameter2: 0, year: 0, type: NO_MESSAGE, sequence: 0, isRead: false, month: 0,
    phrases: new Array(PHRASE_COUNT).fill(PHRASE_MISSING),
  };
}

/**
 * Creates the message table and the queue state (CityMessageInitializeScenario, without the timers).
 * @param {{subtypeOf?: (message: number) => number, videoExists?: (message: number) => boolean}} [hooks] layout lookups
 * @returns {Object} the message queue state, kept as state.cityMessages
 */
export function createMessageQueue(hooks = {}) {
  return {
    records: Array.from({ length: MESSAGE_CAPACITY }, createMessageRecord),
    queue: new Array(QUEUE_SLOTS).fill(0),
    delay: 0,
    nextSequence: 0,
    messagesUsed: 0,
    /**
     * Trouble spots of the city (native problemCount, the cell CityMessagePost names specialMessagePresent): 1 once a
     * disaster or invasion message is filed, the number of trouble spots after a search (cityProblem.js locateProblem).
     * The go-to-problem button of the sidebar is lit while it is above 0; it is not saved.
     */
    problemCount: 0,
    /** Largest scroll position of the message list and its current scroll (CityMessagesSort scroll limit and scroll index). */
    scrollLimit: 0,
    listScroll: 0,
    newestIndex: 0,
    shownIndex: 0,
    currentMessage: -1,
    category: 0,
    year: 0,
    month: 0,
    first: 0,
    second: 0,
    showVideo: false,
    popup: false,
    postedOnce: true,
    /** Set by a message filed without a popup (native messageButtonAlert, the animation byte of the messages button). */
    buttonAlert: false,
    subtypeOf: hooks.subtypeOf ?? (() => MessageSubtype.General),
    videoExists: hooks.videoExists ?? (() => false),
    /** Called with { message, templated, index } when a message dialog should open. */
    onDialog: null,
    /** Called for every filed message: the host leaves an open legion or ship command window (CityMessagePost). */
    leaveCommandWindow: null,
  };
}

/** Stored size of one CityMessageRecord (game/ui/CityMessageRecord.h). */
export const MESSAGE_RECORD_SIZE = 48;
/** Stored field layout of one CityMessageRecord, with the phrase ids after the flags. */
export const MessageRecordField = Object.freeze({
  parameter1: { offset: 0, type: "u32" },
  parameter2: { offset: 4, type: "u32" },
  year: { offset: 8, type: "i16" },
  type: { offset: 10, type: "i16" },
  sequence: { offset: 12, type: "i16" },
  isRead: { offset: 14, type: "u8" },
  month: { offset: 15, type: "u8" },
});
/** Stored position of the first phrase id; each phrase is an i16. */
export const MESSAGE_PHRASES_AT = 16;
export const PHRASE_BYTES = 2;

/**
 * Reads one stored value of a message record.
 * @param {DataView} view view over the message chunk
 * @param {number} at byte position of the record
 * @param {{offset: number, type: string}} field field layout entry
 * @returns {number} the value
 */
function readMessageValue(view, at, field) {
  const position = at + field.offset;
  if (field.type === "u8") return view.getUint8(position);
  if (field.type === "i16") return view.getInt16(position, true);
  if (field.type === "u32") return view.getUint32(position, true);
  return view.getInt32(position, true);
}

/**
 * Decodes one stored message record into the queue's record shape.
 * @param {DataView} view view over the message chunk
 * @param {number} at byte position of the record
 * @returns {Object} the message record (see createMessageRecord)
 */
function decodeMessageRecord(view, at) {
  const record = createMessageRecord();
  for (const [name, field] of Object.entries(MessageRecordField)) record[name] = readMessageValue(view, at, field);
  record.isRead = record.isRead !== 0;
  for (let slot = 0; slot < PHRASE_COUNT; slot++) {
    record.phrases[slot] = view.getInt16(at + MESSAGE_PHRASES_AT + slot * PHRASE_BYTES, true);
  }
  return record;
}

/**
 * Reads a single u32 from a saved section, or the fallback when the section is missing.
 * @param {{data: Uint8Array} | undefined} section saved section
 * @param {number} fallback value when the section is missing or short
 * @returns {number} the value
 */
function savedU32(section, fallback = 0) {
  const data = section?.data;
  if (!data || data.byteLength < 4) return fallback;
  return new DataView(data.buffer, data.byteOffset, data.byteLength).getUint32(0, true);
}

/**
 * Creates the message queue from a saved game: the message records, the next sequence number, the used
 * count and the newest index (the message chunks of the native save). Popup slots and timers are not saved,
 * so they start empty.
 * @param {{sections: Object<string, {data: Uint8Array}>}} parsed parsed saved game
 * @param {{subtypeOf?: (message: number) => number, videoExists?: (message: number) => boolean}} [hooks] layout lookups
 * @returns {Object} the message queue state, kept as state.cityMessages
 */
export function loadMessageQueue(parsed, hooks = {}) {
  const queue = createMessageQueue(hooks);
  const data = parsed.sections.messages?.data;
  if (data) {
    const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
    const count = Math.min(MESSAGE_CAPACITY, Math.floor(data.byteLength / MESSAGE_RECORD_SIZE));
    for (let index = 0; index < count; index++) {
      queue.records[index] = decodeMessageRecord(view, index * MESSAGE_RECORD_SIZE);
    }
  }
  queue.nextSequence = savedU32(parsed.sections.nextMessageSequence, 0);
  queue.messagesUsed = savedU32(parsed.sections.messageCount, 0);
  queue.newestIndex = savedU32(parsed.sections.newestMessage, 0);
  return queue;
}

/** Messages the list shows at once (CityMessagesSort scroll window). */
const LIST_ROWS = 10;

/**
 * Sorts the message table (CityMessagesSort, DayStepSortMessages, MissionSceneSortMessages): used records come first, newest
 * sequence first; the native bubble passes only swap on a strict order, so the result is the stable sort of this order. The
 * used count and the scroll limit are recomputed (the list scroll resets when everything fits), and the shown message is
 * found again by its sequence number.
 * @param {Object} queue message queue state (createMessageQueue)
 * @returns {void}
 */
export function sortMessages(queue) {
  const records = queue.records;
  const key = queue.shownIndex >= 0 ? records[queue.shownIndex].sequence : -1;
  const sorted = records.map((record, index) => ({ record, index })).sort((a, b) => {
    const usedA = a.record.type !== NO_MESSAGE;
    const usedB = b.record.type !== NO_MESSAGE;
    if (usedA !== usedB) return usedA ? -1 : 1;
    return usedA ? b.record.sequence - a.record.sequence : 0;
  });
  for (let index = 0; index < sorted.length; index++) records[index] = sorted[index].record;
  const count = records.filter((record) => record.type !== NO_MESSAGE).length;
  queue.messagesUsed = count;
  queue.scrollLimit = 0;
  if (count > LIST_ROWS) queue.scrollLimit = count - LIST_ROWS;
  else queue.listScroll = 0;
  if (key < 0) return;
  const found = records.findIndex((record) => record.sequence === key);
  if (found >= 0) queue.shownIndex = found;
}

/**
 * Index of the first unused record, or -1 when the table is full (CityMessageNewId).
 * @param {Array<{type: number}>} records message table
 * @returns {number} index or -1
 */
export function findFreeRecord(records) {
  for (let index = 0; index < records.length; index++) {
    if (records[index].type === NO_MESSAGE) return index;
  }
  return -1;
}

/**
 * The popup decision of a message (CityMessageShouldPopup). The warning replaces the popup when the
 * option that silences the message is set; `dispatchCompliance` asks the caller to send the goods of a
 * request that became possible.
 * @param {number} options message option bits (the messageFilter setting, state.hostSettings.messageFilter)
 * @param {number} message message id
 * @param {number[] | null} parameters phrase values of the message, or null
 * @returns {{popup: boolean, warning: number | null, dispatchCompliance: boolean}} decision
 */
export function shouldPopup(options, message, parameters) {
  if (message === MessageId.Gift) return SHOWN;
  if (message === MessageId.NilometerPredictionPerfect) return silencedBy(options, MessageOption.Nilometer, WarningId.FloodPerfect);
  if (message === MessageId.NilometerPredictionExcellent) return silencedBy(options, MessageOption.Nilometer, WarningId.FloodExcellent);
  if (message === MessageId.NilometerPredictionGood) return silencedBy(options, MessageOption.Nilometer, WarningId.FloodGood);
  // Native: the plain mediocre and poor predictions always post their warning; only the Osiris forms are optional.
  if (message === MessageId.NilometerPredictionMediocre) return warnedOnly(WarningId.FloodMediocre);
  if (message === MessageId.NilometerPredictionMediocreOsiris) return silencedBy(options, MessageOption.Nilometer, WarningId.FloodMediocre);
  if (message === MessageId.NilometerPredictionPoor) return warnedOnly(WarningId.FloodPoor);
  if (message === MessageId.NilometerPredictionPoorOsiris) return silencedBy(options, MessageOption.Nilometer, WarningId.FloodPoor);
  return shouldPopupOther(options, message, parameters, SHOWN);
}

/** The default decision: the message pops up and posts no warning. */
const SHOWN = Object.freeze({ popup: true, warning: null, dispatchCompliance: false });

/**
 * Decision of a message that is replaced by a warning when its option bit is set.
 * @param {number} options message option bits
 * @param {number} bit option bit that silences the message
 * @param {number} warning warning posted when silenced
 * @returns {{popup: boolean, warning: number | null, dispatchCompliance: boolean}} decision
 */
function silencedBy(options, bit, warning) {
  return (options & bit) !== 0 ? warnedOnly(warning) : SHOWN;
}

/**
 * Decision that posts a warning and suppresses the popup.
 * @param {number} warning warning id
 * @returns {{popup: boolean, warning: number, dispatchCompliance: boolean}} decision
 */
function warnedOnly(warning) {
  return { popup: false, warning, dispatchCompliance: false };
}

/**
 * Policy of the remaining message ids (the tail of CityMessageShouldPopup).
 * @param {number} options message option bits
 * @param {number} message message id
 * @param {number[] | null} parameters phrase values of the message, or null
 * @param {{popup: boolean, warning: number | null, dispatchCompliance: boolean}} shown the default decision
 * @returns {{popup: boolean, warning: number | null, dispatchCompliance: boolean}} decision
 */
function shouldPopupOther(options, message, parameters, shown) {
  const silenced = (bit, warning) => ((options & bit) !== 0 ? warnedOnly(warning) : null);
  if (message === MessageId.NilometerPredictionNoInundation) return silenced(MessageOption.Nilometer, WarningId.FloodFail) ?? shown;
  if (message === MessageId.PriceIncrease) return silenced(MessageOption.PriceChange, WarningId.PriceIncrease) ?? shown;
  if (message === MessageId.PriceDecrease) return silenced(MessageOption.PriceChange, WarningId.PriceDecrease) ?? shown;
  if (message === MessageId.PharaohLowersWages) return silenced(MessageOption.WageChange, WarningId.WagesLoweredInKingdom) ?? shown;
  if (message === MessageId.PharaohRaisesWages) return silenced(MessageOption.WageChange, WarningId.WagesRaisedInKingdom) ?? shown;
  if (message === MessageId.TradeDecreasesWithCity) return silenced(MessageOption.TradeChange, WarningId.TradeDecreasesWithCity) ?? shown;
  if (message === MessageId.TradeIncreasesWithCity) return silenced(MessageOption.TradeChange, WarningId.TradeIncreasesWithCity) ?? shown;
  if (message === MessageId.TextTemplate) {
    if (!parameters || parameters[0] !== KINGDOM_STANDING_PARAMETER) return shown;
    return silenced(MessageOption.KingdomStanding, WarningId.KingdomStandingClimbs) ?? shown;
  }
  const milestone = message - MessageId.FirstPopulationMilestone;
  if (milestone >= 0 && milestone < POPULATION_MILESTONE_COUNT) {
    return silenced(MessageOption.PopulationMilestone, WarningId.PopulationMilestoneReached) ?? shown;
  }
  const blessing = (message >= MessageId.SmallBlessingFromOsiris && message <= MessageId.SmallBlessingFromBast)
    || message === MessageId.MinorBlessingFromRaTrade;
  if (blessing) return silenced(MessageOption.MinorGod, WarningId.MinorGodBlessingReceived) ?? shown;
  if (message >= MessageId.CommonFestival && message <= MessageId.GrandFestival) {
    return silenced(MessageOption.Festival, WarningId.FestivalStarting) ?? shown;
  }
  if (message === MessageId.CompliancePossibleDebens) {
    return { popup: false, warning: WarningId.ComplianceNowPossible, dispatchCompliance: true };
  }
  if (message === MessageId.CompliancePossibleStorageYards) {
    if ((options & MessageOption.Compliance) === 0) return shown;
    return { popup: false, warning: WarningId.ComplianceNowPossible, dispatchCompliance: true };
  }
  if (message === MessageId.DiseaseStrikes) return silenced(MessageOption.Disease, WarningId.DiseaseStrikes) ?? shown;
  if (message === MessageId.Malaria) return silenced(MessageOption.Malaria, WarningId.MalariaStrikes) ?? shown;
  if (message === MessageId.EmployeesNeeded) return silenced(MessageOption.Employees, WarningId.EmployeesNeeded) ?? shown;
  return shown;
}

/**
 * Tells whether the city window is the open window. A message dialog that is open or about to open is another window (openMessage
 * sets `dialogPending`), so a message posted meanwhile waits in the queue; the host reports its other windows through `cityWindowOpen`.
 * @param {{dialogPending?: boolean, cityWindowOpen?: () => boolean}} queue message queue state
 * @returns {boolean} true for the city window
 */
function isCityWindow(queue) {
  return !queue.dialogPending && (queue.cityWindowOpen?.() ?? true);
}

/**
 * Files a message (CityMessagePost). It is recorded in the table; if it pops up while the city window is
 * open it shows at once, if it pops up otherwise it waits in the queue, and if it does not pop up the
 * alert button is marked. Warnings and compliance dispatch from the policy are reported on the state. The dispatch sends
 * state.currentRequest (0 at the start), which only a goods notice sets: a debens notice sends the last one, as natively.
 * @param {Object} state city state; its cityMessages table receives the message
 * @param {number} messageType message id
 * @param {{argument0?: number, argument1?: number, phrases?: number[] | null, forcePopup?: boolean, cityWindow?: boolean, options?: number, year?: number, month?: number}} [params] message values
 * @returns {number} record index, or -1 when the table is full
 */
export function publish(state, messageType, params = {}) {
  const queue = state.cityMessages;
  const parameters = params.phrases ?? null;
  const decision = shouldPopup(params.options ?? state.messageOptions ?? state.hostSettings?.messageFilter ?? 0, messageType, parameters);
  queue.popup = params.forcePopup ? true : decision.popup;
  // Native CityMessagePost: a message filed in a legion or ship command window returns to the city window first.
  queue.leaveCommandWindow?.();
  const cityWindow = params.cityWindow !== false && isCityWindow(queue);
  if (decision.warning !== null) postCityWarning(state, decision.warning);
  if (decision.dispatchCompliance) state.onComplianceDispatch?.(state.currentRequest ?? 0);
  let index = findFreeRecord(queue.records);
  if (index === -1) return -1;
  requestEffectSound(state, MESSAGE_SOUND);
  if (!queue.popup) queue.buttonAlert = true;
  const event = queue.records[index];
  event.type = messageType;
  event.isRead = false;
  event.year = params.year ?? state.year ?? 0;
  event.month = params.month ?? state.month ?? 0;
  event.parameter1 = params.argument0 ?? 0;
  event.parameter2 = params.argument1 ?? 0;
  event.sequence = queue.nextSequence;
  queue.messagesUsed += 1;
  queue.newestIndex = index;
  queue.nextSequence += 1;
  let templated = false;
  if (parameters === null) {
    event.phrases[0] = PHRASE_MISSING;
    event.phrases[1] = PHRASE_MISSING;
    event.phrases[2] = PHRASE_MISSING;
  } else {
    for (let slot = 0; slot < PHRASE_COUNT; slot++) event.phrases[slot] = parameters[slot] ?? PHRASE_MISSING;
    templated = parameters[0] >= 0;
  }
  if (cityWindow) {
    queue.category = messageCategory(messageType);
    index = queue.newestIndex;
  }
  const subtype = queue.subtypeOf(messageType);
  if (subtype === MessageSubtype.Disaster || subtype === MessageSubtype.Invasion) {
    queue.problemCount = 1;
    state.specialMessageFlag = true;
  }
  if (queue.popup) {
    if (cityWindow) {
      showMessage(queue, index, messageType, templated);
    } else {
      const slot = queue.queue.indexOf(0);
      if (slot !== -1) queue.queue[slot] = queue.records[index].sequence;
    }
  }
  queue.postedOnce = true;
  queue.popup = false;
  return index;
}

/**
 * Makes a message the shown one: marks it read, sets the date and the delay, and opens its dialog.
 * @param {Object} queue message queue state
 * @param {number} index record index
 * @param {number} message message id
 * @param {boolean} templated whether the body is a phrase id (the text is formatted by the caller)
 * @returns {void}
 */
function showMessage(queue, index, message, templated) {
  const event = queue.records[index];
  queue.shownIndex = index;
  queue.delay = QUEUE_DELAY_TICKS;
  event.isRead = true;
  queue.year = event.year;
  queue.month = event.month;
  queue.first = event.parameter1;
  queue.second = event.parameter2;
  queue.currentMessage = message;
  queue.showVideo = queue.videoExists(message);
  // Only messages shown by the queue pass here (native popup flag 1): those with a picture get the picture window.
  queue.onDialog?.({ message, templated, index, popup: true });
}

/**
 * Advances the popup queue one step (CityMessageQueueProcess): waits out the delay, then shows the next
 * queued message of the city window. Does nothing while another window is open.
 * @param {Object} state city state
 * @param {{cityWindow?: boolean}} [options] whether the city window is the open window (default true)
 * @returns {void}
 */
export function processQueue(state, { cityWindow = true } = {}) {
  const queue = state.cityMessages;
  if (!cityWindow || !isCityWindow(queue)) return;
  if (queue.delay > 0) {
    queue.delay -= 1;
    return;
  }
  const slot = queue.queue.findIndex((sequence) => sequence !== 0);
  if (slot === -1) return;
  const sequence = queue.queue[slot];
  queue.queue[slot] = 0;
  if (sequence <= 0) return;
  let index = -1;
  for (let scan = 0; scan < QUEUE_SCAN_LIMIT; scan++) {
    if (queue.records[scan].type === NO_MESSAGE) return;
    if (queue.records[scan].sequence === sequence) {
      index = scan;
      break;
    }
  }
  if (index === -1) return;
  const event = queue.records[index];
  queue.category = messageCategory(event.type);
  showMessage(queue, index, event.type, event.phrases[0] >= 0);
}

/**
 * Splits a text template into literal text and `[name]` tokens and replaces each token with its value
 * (TokenExpand). A token takes the first entry whose name starts with it, without regard to case. Returns null when a
 * token is unknown or unterminated, as the native expansion fails.
 * @param {string} template text with `[name]` tokens
 * @param {Map<string, string | (() => string)>} tokens token name to replacement text, or to a function that makes it
 * @returns {string | null} expanded text, or null on failure
 */
export function formatMessageText(template, tokens) {
  let out = "";
  let position = 0;
  for (;;) {
    const open = template.indexOf("[", position);
    if (open === -1) return out + template.slice(position);
    const close = template.indexOf("]", open + 1);
    if (close === -1) return null;
    const name = template.slice(open + 1, close).toLowerCase();
    const entry = [...tokens].find(([key]) => key.toLowerCase().startsWith(name));
    if (!entry) return null;
    out += template.slice(position, open) + (typeof entry[1] === "function" ? entry[1]() : entry[1]);
    position = close + 1;
  }
}

/** Resource ids whose requested amount is not counted in loads (MessageTokens.c RequestAmountIsInLoads). */
const UNIT_RESOURCES = new Set([10, 24, 25, 26, 28, 30, 35, 36]);
/** Number of units in a load (LoadUnits). */
const LOAD_UNITS = 100;
/** Number of gods in the god table; a god id past it names Osiris. */
const GOD_COUNT = 5;
/** Index of Ra in the god variants of a message. */
const GOD_RA = 1;
/** Index of Osiris in the god table (the default god). */
const GOD_OSIRIS = 0;
/** Bits in one byte of a phrase value, and the mask of one byte. */
const BITS_PER_BYTE = 8;
const BYTE_MASK = 255;

/**
 * The message tokens of a record in the order of the native token table (WindowsEventText.c, MessageTokens.c), each as a
 * function that makes its text. `lookup` supplies the names the record only refers to by id:
 * `{playerRank, enemyType, rankName(rank), playerName(), cityName(cityIndex), pharaohName(), foreignArmyName(type),
 *   godName(god), resourceName(resource), formatPhrase(phrase, alternate)}`.
 * @param {{phrases: number[]}} record message record
 * @param {Object} lookup text lookups and scenario values
 * @param {boolean} [alternate] true for the reason fields (the reason phrase of a request or disaster)
 * @returns {Map<string, () => string>} token values
 */
export function messageTokens(record, lookup, alternate = false) {
  const phrase = (slot) => record.phrases[slot];
  const shownItem = phrase(alternate ? 13 : 5);
  const amountField = phrase(alternate ? 12 : 4);
  const amountOf = (value, resource) => String(value * (UNIT_RESOURCES.has(resource) ? 1 : LOAD_UNITS));
  const god = (phrase(14) >> ((alternate ? GOD_RA : 0) * BITS_PER_BYTE)) & BYTE_MASK;
  return new Map([
    ["greeting", () => lookup.rankName(lookup.playerRank)],
    ["player_name", () => lookup.playerName()],
    ["city_name", () => lookup.cityName(phrase(alternate ? 9 : 3))],
    ["amount", () => amountOf(amountField, shownItem)],
    ["item", () => lookup.resourceName(shownItem)],
    ["time_allotted", () => String(phrase(6))],
    ["travel_time", () => String(phrase(6))],
    ["time_until_attack", () => String(phrase(7))],
    ["reason_phrase", () => lookup.formatPhrase(phrase(8), true)],
    ["pharaoh_name", () => lookup.pharaohName()],
    ["amount_granted", () => amountOf(phrase(10), phrase(5))],
    ["a_foreign_army", () => lookup.foreignArmyName(lookup.enemyType)],
    ["god", () => lookup.godName(god >= GOD_COUNT ? GOD_OSIRIS : god)],
  ]);
}
