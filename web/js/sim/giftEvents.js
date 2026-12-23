/**
 * Gifts from the Pharaoh (scenario event type giftFromPharaoh): the monthly offer, its reminder and the outcome.
 * Original owner: game/events/GiftEvent.c (GiftEventProcess, RoomPhrase, RoomFor), called from
 * game/platform/WindowsSimulation.c (EventsGift). A deben gift is paid into the treasury and counts as carried income
 * of the year; a goods gift is stored in granaries and yards by giftStorage.js (a host may override it with state.giftStorage).
 * Dialog answers (acceptGift, refuseGift, laterGift) are in this file; chained follow-ups are in eventFollowup.js.
 * The message payload is the list of phrase slots of the message record.
 */
import { ResourceId } from "./buildMenu.js";
import { MessageId, publish } from "./cityMessages.js";
import { EventFlag, EventType, processScenarioEvent } from "./events.js";
import { EventOutcome } from "./eventReasonPhrases.js";
import { giftStorage } from "./giftStorage.js";

/** Gift states of the event record (GiftEvent.h). A notice with the alternative phrase is one state lower. */
export const GiftState = Object.freeze({
  offered: 2, reminded: 4, lastNoticeAlternative: 5, accepted: 6, refused: 7, tooLate: 8, finished: 9,
});

/** Phrase ids of the gift messages (decimal values of the native constants in GiftEvent.c). */
const Phrase = Object.freeze({
  offeredNone: 273, offeredSome: 271, reminderNone: 277, reminderSome: 275, moneyOffer: 267, moneyOfferDeben: 269,
  faction: 265, factionSender: 264, accepted: 281, acceptedGoods: 279, refused: 285, tooLate: 277,
});

/** Units of one stored load (the storage calls take amounts of 100 per load). */
const LOAD_UNITS = 100;
/** Step of a gift amount that is half of the stored room. */
const HALF_DIVISOR = 2;

/** Slots of the message payload that a gift uses (EventMessagePayload, CityMessageRecord.h). */
const Payload = Object.freeze({ phrase: 0, title: 1, amount: 4, item: 5, text: 8, delivered: 10, dialogFlags: 11, length: 15 });

/** Tells a gift from the Pharaoh (0) from one of another sender (1): every phrase of the latter is one lower. */
const senderShift = (event) => (event.senderFaction !== 0 ? 1 : 0);

/**
 * Creates the payload of one gift message: the title of the sender, the announcement text of the event and the common
 * event payload (city, amount, item, months and reason).
 * @param {Object} state city state with the event hooks announcementText and buildPayload
 * @param {Object} event gift event record
 * @returns {number[]} payload slots
 */
function giftPayload(state, event) {
  const payload = new Array(Payload.length).fill(0);
  payload[Payload.title] = event.senderFaction === 0 ? Phrase.faction : Phrase.factionSender;
  payload[Payload.amount] = event.amountRuntimeValue;
  payload[Payload.item] = event.itemRuntimeValue;
  payload[Payload.text] = state.eventHooks?.announcementText?.(state, event) ?? 0;
  state.eventHooks?.buildPayload?.(state, event, payload);
  return payload;
}

/**
 * Room available for a gift: the amount itself for deben, otherwise the storage capacity in loads (RoomFor).
 * @param {Object} state city state with optional giftStorage hooks
 * @param {Object} event gift event record
 * @returns {number} the room in the gift's unit
 */
function roomFor(state, event) {
  if (event.itemRuntimeValue === ResourceId.Deben) return event.amountRuntimeValue;
  const capacity = (state.giftStorage ?? giftStorage).capacity(state, event.itemRuntimeValue);
  return Math.trunc(capacity / LOAD_UNITS);
}

/**
 * Chooses the offer phrase and the alternative flag for the room (RoomPhrase). Too little room for half the gift
 * gives the none phrase with alternative 0; a short room gives the some phrase with alternative 7; enough room gives
 * the money phrase with alternative 5.
 * @param {Object} event gift event record
 * @param {number[]} payload gift payload slots, its first caller phrase and alternative are set
 * @param {number} room room for the gift
 * @param {number} amount gift amount
 * @param {number} none phrase when there is no room
 * @param {number} some phrase when there is some room
 * @returns {void}
 */
function roomPhrase(event, payload, room, amount, none, some) {
  if (room < amount) {
    if (room < Math.trunc(amount / HALF_DIVISOR)) {
      payload[Payload.dialogFlags] = 0;
      payload[Payload.phrase] = none - senderShift(event);
    } else {
      payload[Payload.dialogFlags] = 7;
      payload[Payload.phrase] = some - senderShift(event);
    }
  } else {
    payload[Payload.dialogFlags] = 5;
    const money = event.itemRuntimeValue === ResourceId.Deben ? Phrase.moneyOfferDeben : Phrase.moneyOffer;
    payload[Payload.phrase] = money - senderShift(event);
  }
}

/**
 * Posts a gift message and raises the popup (the MessageGift post of GiftEventProcess).
 * @param {Object} state city state with cityMessages
 * @param {Object} event gift event record
 * @param {number[]} payload gift payload slots
 * @returns {void}
 */
function postGift(state, event, payload) {
  state.eventPopup = 1;
  if (!state.cityMessages) return;
  publish(state, MessageId.Gift, { argument0: event.id, phrases: payload });
}

/**
 * Offer of a gift that is due this month (the first branch of GiftEventProcess with isActive 0). Chain-only and
 * favour-only gifts wait for their parent; a gift not due this month does nothing.
 * @param {Object} state city state with year, month and scenario.startYear
 * @param {Object} event gift event record
 * @returns {void}
 */
function offerDue(state, event) {
  if ((event.flags & (EventFlag.chainOnly | EventFlag.byFavour)) !== 0
      || state.year !== event.yearRuntimeValue + (state.scenario?.startYear ?? 0) || state.month !== event.month) return;
  event.isActive = 1;
  const amount = event.amountRuntimeValue;
  const room = roomFor(state, event);
  if (room < amount && room < Math.trunc(amount / HALF_DIVISOR)) event.monthsLeft = 1;
  const payload = giftPayload(state, event);
  roomPhrase(event, payload, room, amount, Phrase.offeredNone, Phrase.offeredSome);
  postGift(state, event, payload);
  event.state = GiftState.offered - (payload[Payload.dialogFlags] !== 0 ? 1 : 0);
}

/**
 * Monthly countdown of an open offer: at zero the offer is repeated as a notice or refused as too late. States
 * that are neither the offer nor the reminder only count down.
 * @param {Object} state city state
 * @param {Object} event gift event record
 * @returns {void}
 */
function countdown(state, event) {
  event.monthsLeft -= 1;
  if (event.monthsLeft > 0) return;
  const room = roomFor(state, event);
  const payload = giftPayload(state, event);
  if (event.state === GiftState.offered) {
    roomPhrase(event, payload, room, event.amountRuntimeValue, Phrase.offeredNone, Phrase.offeredSome);
    postGift(state, event, payload);
    event.state = GiftState.reminded - (payload[Payload.dialogFlags] !== 0 ? 1 : 0);
  } else if (event.state === GiftState.reminded) {
    roomPhrase(event, payload, room, event.amountRuntimeValue, Phrase.reminderNone, Phrase.reminderSome);
    postGift(state, event, payload);
    event.state = payload[Payload.dialogFlags] !== 0 ? GiftState.lastNoticeAlternative : GiftState.tooLate;
  }
}

/**
 * Schedules the follow-up event of an answered gift when its outcome names a chain-only event (the linkDistinct and
 * scheduleFollowup operations of GiftEventProcess).
 * @param {Object} state city state with the event hooks isChainTarget and chain
 * @param {Object} event gift event record with its answered state
 * @returns {void}
 */
function chainOutcome(state, event) {
  let target = event.onTooLate;
  let outcome = EventOutcome.tooLate;
  if (event.state === GiftState.accepted) {
    target = event.onCompleted;
    outcome = EventOutcome.completed;
  } else if (event.state === GiftState.refused) {
    target = event.onRefusal;
    outcome = EventOutcome.refused;
  }
  if (state.eventHooks?.isChainTarget?.(state, event, target)) state.eventHooks.chain?.(state, event, target, outcome);
}

/**
 * Settles an answered gift: the deben are paid into the treasury and the carried income of the year, or the goods are
 * stored through the host hook; the outcome message is posted and the event ends.
 * @param {Object} state city state with city.treasury and city.carriedIncomeCurrentYear
 * @param {Object} event gift event record
 * @returns {void}
 */
function settle(state, event) {
  state.eventPopup = 1;
  const payload = giftPayload(state, event);
  const faction = senderShift(event);
  if (event.state === GiftState.accepted) {
    payload[Payload.delivered] = event.amountRuntimeValue;
    if (event.itemRuntimeValue === ResourceId.Deben) {
      state.city.treasury = (state.city.treasury ?? 0) + event.amountRuntimeValue;
      state.city.carriedIncomeCurrentYear = (state.city.carriedIncomeCurrentYear ?? 0) + event.amountRuntimeValue;
      payload[Payload.phrase] = Phrase.accepted - faction;
    } else {
      const stored = (state.giftStorage ?? giftStorage).store(state, event.itemRuntimeValue, event.amountRuntimeValue * LOAD_UNITS);
      payload[Payload.phrase] = Phrase.acceptedGoods - faction;
      payload[Payload.delivered] = Math.trunc(stored / LOAD_UNITS);
    }
  } else if (event.state === GiftState.refused) {
    payload[Payload.phrase] = Phrase.refused - faction;
  } else {
    payload[Payload.phrase] = Phrase.tooLate - faction;
  }
  postGift(state, event, payload);
  chainOutcome(state, event);
  event.state = GiftState.finished;
  event.isActive = 0;
  event.flags |= EventFlag.fired;
}

/**
 * Runs one gift event for the month (GiftEventProcess): an offer that is due starts, an open offer counts down, and an
 * answered gift (accepted, refused or too late) is settled. A finished gift does nothing.
 * @param {Object} state city state with year, month, scenario.startYear, city and cityMessages
 * @param {Object} event gift event record
 * @returns {void}
 */
export function processGift(state, event) {
  if (event.state === GiftState.finished) return;
  if (event.state === GiftState.accepted || event.state === GiftState.refused || event.state === GiftState.tooLate) {
    settle(state, event);
    return;
  }
  if (event.isActive === 0) {
    offerDue(state, event);
    return;
  }
  countdown(state, event);
}

/** Dialog answer bits of the gift window (GiftButtons.c: refuse, later, accept). */
export const GiftDialog = Object.freeze({ refuse: 1, later: 2, accept: 4 });

/**
 * Gift states that the dialog answers read and write (GiftButtons.c enum). These are not the record states of
 * GiftState above: the dialog compares its own values, so a later answer on an offered gift (state 2) takes the
 * too-late branch, as the native code does.
 */
const DialogGiftState = Object.freeze({
  offered: 1, offerAgain: 2, offeredAgain: 3, offerLast: 4, accepted: 6, refused: 7, tooLate: 8,
});

/**
 * Finds the active gift event that a shown message is about (GiftForMessage): the first active gift with the same
 * amount and item. Clears the unused phrase of the payload first, as the native ShownGift does.
 * @param {Object} state city state with scenarioEvents
 * @param {number[]} payload phrase slots of the shown message
 * @returns {Object|null} the gift event, or null when none matches
 */
export function shownGift(state, payload) {
  payload[Payload.dialogFlags] = 0;
  for (const [index, event] of (state.scenarioEvents ?? []).entries()) {
    if (event.type === EventType.giftFromPharaoh && event.isActive !== 0
        && payload[Payload.amount] === event.amountRuntimeValue && payload[Payload.item] === event.itemRuntimeValue) {
      event.id = index;
      return event;
    }
  }
  return null;
}

/**
 * The player accepts the shown gift (GiftAccept): the gift is processed as accepted and the city records the item as
 * received. Nothing happens without the accept button in the dialog flags or without a matching gift.
 * @param {Object} state city state with scenarioEvents and city
 * @param {number[]} payload phrase slots of the shown message
 * @param {number} dialogFlags buttons shown in the gift dialog (GiftDialog bits)
 * @returns {boolean} true when the gift was accepted
 */
export function acceptGift(state, payload, dialogFlags) {
  if ((dialogFlags & GiftDialog.accept) === 0) return false;
  const event = shownGift(state, payload);
  if (!event) return false;
  event.state = DialogGiftState.accepted;
  processScenarioEvent(state, event);
  if (state.city) {
    state.city.giftReceived ??= [];
    state.city.giftReceived[event.itemRuntimeValue] = 1;
  }
  return true;
}

/**
 * The player refuses the shown gift (GiftRefuse): the gift is processed as refused.
 * @param {Object} state city state with scenarioEvents
 * @param {number[]} payload phrase slots of the shown message
 * @param {number} dialogFlags buttons shown in the gift dialog (GiftDialog bits)
 * @returns {boolean} true when the gift was refused
 */
export function refuseGift(state, payload, dialogFlags) {
  if ((dialogFlags & GiftDialog.refuse) === 0) return false;
  const event = shownGift(state, payload);
  if (!event) return false;
  event.state = DialogGiftState.refused;
  processScenarioEvent(state, event);
  return true;
}

/**
 * The player asks for more time (GiftLater): an offer is asked again after one month, a second ask is the last
 * notice, and any other state is too late and processed as such.
 * @param {Object} state city state with scenarioEvents
 * @param {number[]} payload phrase slots of the shown message
 * @param {number} dialogFlags buttons shown in the gift dialog (GiftDialog bits)
 * @returns {boolean} true when the answer was recorded
 */
export function laterGift(state, payload, dialogFlags) {
  if ((dialogFlags & GiftDialog.later) === 0) return false;
  const event = shownGift(state, payload);
  if (!event) return false;
  if (event.state === DialogGiftState.offered) {
    event.state = DialogGiftState.offerAgain;
    event.monthsLeft = 1;
  } else if (event.state === DialogGiftState.offeredAgain) {
    event.state = DialogGiftState.offerLast;
    event.monthsLeft = 1;
  } else {
    event.state = DialogGiftState.tooLate;
    processScenarioEvent(state, event);
  }
  return true;
}
