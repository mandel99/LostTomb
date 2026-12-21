/**
 * Kingdom requests and gifts: the request state machine of the scenario events (reminder, overdue, refusal),
 * the dispatch of goods or money to the Pharaoh, the dispatch status list of the political advisor, the gifts the
 * player sends from personal savings and the donation to the treasury.
 * Original owners: game/events/EventActions.c (EventProcessRequest, RequestActive, LocalRequestDispatched,
 * RequestStart, CheckCompliance), game/events/RequestStatus.c (RequestDispatchStatus), game/scenario/RequestDispatch.c
 * (ScenarioRequestDispatch), game/ui/WindowStateActions.c (RequestDonate, RequestApplyGift, RequestSendGift) and
 * game/ui/PoliticalActions.c (PoliticalUpdateGiftCosts).
 *
 * Inputs: state.scenarioEvents (decodeScenarioEvents records), state.year, state.month, state.scenario.startYear,
 * state.city (treasury, personalSavings, carriedIncomeCurrentYear, kingdomRating, ignoredRequestPenalty, giftCount,
 * giftSent, resourcesStored). Optional host hooks: state.eventHooks.chain(state, event, target, outcome) and
 * state.eventHooks.isSeaRoute(state, route); state.onEvent("request", {...}) receives the announcements.
 * Troop requests (item 37 with a route) run their state machine and legion state in legionRequests.js.
 */
import { EventFlag, EventType, isEventDue } from "./events.js";
import { clampRating } from "./ratings.js";
import { refreshFinanceTotals } from "./advisorFinance.js";
import { scaleValueToPercent, PERCENTAGE_SCALE_OK } from "./percentage.js";
import { processTroopsRequest, dispatchTroopsRequest, troopsRequestStatus } from "./legionRequests.js";

/** Request states (RequestState in game/events/EventActions.h). */
export const RequestState = Object.freeze({
  normal: 0, overdue: 1, dispatched: 2, dispatchedLate: 3, ignored: 4, received: 5,
  troopsReturn: 6, troopsReturnTooLate: 7, finished: 8,
});

/** Request items: the treasury (money) and the trade route (troops). */
export const RequestItem = Object.freeze({ treasury: 36, troops: 37 });

/** Month limits and penalties of the request machine (EventActions.c enum). */
export const REQUEST_REMINDER_MONTHS = 6;
export const REQUEST_OVERDUE_MONTHS = 24;
export const REQUEST_IGNORED_PENALTY = 3;
/** Units of a stored good per unit of request amount (goods are stored in hundredths). */
const UNITS_PER_LOAD = 100;
/** Delivery months of a dispatched request are 1..4 (the low two bits of the generator seed plus one). */
const DELIVERY_MASK = 3;
/** Donation steps offered by the donate dialog (RequestDonationAmount). */
export const DONATION_AMOUNTS = Object.freeze([0, 500, 2000, 5000, 1000000]);
/** Kingdom bonus by gift size (rows: gifts already sent this year, columns: small, medium, large). */
const GIFT_BONUS = Object.freeze([[3, 5, 10], [1, 3, 5], [0, 1, 3], [0, 0, 1]]);
/** Largest number of gifts in the bonus table. */
const GIFT_BONUS_ROWS = 4;
/** Cycle length of the gift name variants. */
const GIFT_NAME_VARIANTS = 4;

/**
 * Whether a request is pending (EventRecordIsPendingRequest): an active request that is not yet overdue or sent.
 * @param {Object} event event record
 * @returns {boolean} true for an active request in the normal or overdue state
 */
export function isPendingRequest(event) {
  return event.type === EventType.request && event.isActive !== 0 && (event.state === RequestState.normal || event.state === RequestState.overdue);
}

/**
 * Amount of a request in units of goods, as the stock is compared (EventActions.c CanComply): money is compared
 * in deben, goods in hundredths of a load.
 * @param {Object} state city state with city.treasury and city.resourcesStored
 * @param {Object} event request record
 * @returns {boolean} true when the treasury or the storage holds the requested amount
 */
export function canComply(state, event) {
  const city = state.city;
  if (event.itemRuntimeValue === RequestItem.treasury) return city.treasury >= event.amountRuntimeValue;
  return (city.resourcesStored?.[event.itemRuntimeValue] ?? 0) >= event.amountRuntimeValue * UNITS_PER_LOAD;
}

/**
 * Whether a request starts this month (EventActions.c StartsNow): not chain-only or by favour, and due now.
 * @param {Object} state city state with year, month and scenario.startYear
 * @param {Object} event request record
 * @returns {boolean} true when the request starts now
 */
function startsNow(state, event) {
  return (event.flags & (EventFlag.chainOnly | EventFlag.byFavour)) === 0 && isEventDue(state, event, true);
}

/**
 * Announces a request state change to the UI (state.onEvent("request")).
 * @param {Object} state city state
 * @param {Object} event request record
 * @param {string} kind announcement kind: start, reminder, overdue, comply
 * @returns {void}
 */
function announce(state, event, kind) {
  state.eventPopup = 1;
  state.onEvent?.("request", { event, kind, amount: event.amountRuntimeValue, item: event.itemRuntimeValue });
}

/**
 * Runs the chain of an outcome (EventActions.c Chain): the linked follow-up is handed to the host hook.
 * @param {Object} state city state with optional eventHooks
 * @param {Object} event request record
 * @param {number} target linked event id
 * @param {number} outcome outcome code (0 completed, 1 refused, 2 too late, 3 defeat)
 * @returns {void}
 */
function chain(state, event, target, outcome) {
  state.eventHooks?.chain?.(state, event, target, outcome);
}

/**
 * Advances an active request that is not dispatched (EventActions.c RequestActive): the reminder, the overdue
 * penalty and the refusal after the overdue months, then the compliance notice.
 * @param {Object} state city state
 * @param {Object} event request record
 * @returns {void}
 */
function advanceActive(state, event) {
  const months = --event.monthsLeft;
  if (event.state === RequestState.normal) {
    if (months === REQUEST_REMINDER_MONTHS) {
      announce(state, event, "reminder");
    } else if (months <= 0) {
      event.monthsLeft = REQUEST_OVERDUE_MONTHS;
      event.state = RequestState.overdue;
      state.city.kingdomRating = clampRating(state.city.kingdomRating - REQUEST_IGNORED_PENALTY);
      state.city.ignoredRequestPenalty = REQUEST_IGNORED_PENALTY;
      announce(state, event, "overdue");
    }
  } else if (event.state === RequestState.overdue && months <= 0) {
    chain(state, event, event.onRefusal, 1);
    event.state = RequestState.ignored;
    event.isActive = 0;
  }
  if (event.canComplyShown === 0 && canComply(state, event)) {
    event.canComplyShown = 1;
    announce(state, event, "comply");
  }
}

/**
 * Ends a dispatched request when its delivery months run out (EventActions.c LocalRequestDispatched).
 * @param {Object} state city state
 * @param {Object} event request record
 * @returns {void}
 */
function finishDispatched(state, event) {
  if (--event.monthsLeft > 0) return;
  state.eventPopup = 1;
  if (event.state === RequestState.dispatched) chain(state, event, event.onCompleted, 0);
  else chain(state, event, event.onTooLate, 2);
  event.state = RequestState.finished;
  event.isActive = 0;
  event.flags |= EventFlag.fired;
}

/**
 * Monthly step of one request event (EventActions.c EventProcessRequest, goods and money requests only). A due
 * request starts and is announced; an active one counts down; a dispatched one is delivered.
 * @param {Object} state city state with scenarioEvents, year, month and scenario.startYear
 * @param {Object} event request record
 * @returns {void}
 */
export function processRequest(state, event) {
  if (event.itemRuntimeValue === RequestItem.troops) {
    processTroopsRequest(state, event);
    return;
  }
  if (event.state === RequestState.finished || event.state === RequestState.ignored) return;
  if (event.state === RequestState.dispatched || event.state === RequestState.dispatchedLate) {
    finishDispatched(state, event);
  } else if (event.isActive !== 0) {
    advanceActive(state, event);
  } else if (startsNow(state, event)) {
    event.isActive = 1;
    if (canComply(state, event)) event.canComplyShown = 1;
    event.monthsLeft = event.monthsInitial;
    announce(state, event, "start");
  }
}

/**
 * Dispatch status of one pending request (RequestDispatchStatus): the request id + 1 when it can be dispatched,
 * -1 when the treasury or the storage is short, and the troop codes of legionRequests.js for a troop request.
 * @param {Object} state city state with city treasury and resourcesStored
 * @param {Object} event pending request record
 * @returns {number} the status code
 */
function statusOf(state, event) {
  const city = state.city;
  if (event.itemRuntimeValue === RequestItem.troops) return troopsRequestStatus(state, event);
  if (event.itemRuntimeValue === RequestItem.treasury) {
    return city.treasury <= event.amountRuntimeValue ? -1 : event.id + 1;
  }
  const short = (city.resourcesStored?.[event.itemRuntimeValue] ?? 0) < event.amountRuntimeValue * UNITS_PER_LOAD;
  return short ? -1 : event.id + 1;
}

/**
 * Dispatch list of the political advisor: every pending request with its dispatch status (dispatchStatus rows).
 * @param {Object} state city state with scenarioEvents and city stock
 * @returns {{id: number, status: number}[]} one row per pending request, in table order
 */
export function dispatchRows(state) {
  return (state.scenarioEvents ?? [])
    .filter(isPendingRequest)
    .map((event) => ({ id: event.id, status: statusOf(state, event) }));
}

/**
 * Dispatches a request (ScenarioRequestDispatch): money leaves the treasury into the request expenses, goods leave
 * the storage. The dispatched request is then delivered after its months (1 to 4).
 * @param {Object} state city state with rng, scenarioEvents and city stock
 * @param {number} eventId request event id
 * @returns {boolean} true when the request was dispatched
 */
export function dispatchRequest(state, eventId) {
  const events = state.scenarioEvents ?? [];
  if (eventId < 0 || eventId >= events.length) return false;
  const event = events[eventId];
  if (event.itemRuntimeValue === RequestItem.troops) return dispatchTroopsRequest(state, eventId);
  const city = state.city;
  const amount = event.amountRuntimeValue;
  event.state = event.state !== RequestState.normal ? RequestState.dispatchedLate : RequestState.dispatched;
  event.monthsLeft = ((state.rng.advance().seed1 ?? 0) & DELIVERY_MASK) + 1;
  if (event.itemRuntimeValue === RequestItem.treasury) {
    city.treasury -= amount;
    city.requestExpenses = (city.requestExpenses ?? 0) + amount;
  } else {
    const stock = city.resourcesStored;
    stock[event.itemRuntimeValue] = Math.max(0, (stock[event.itemRuntimeValue] ?? 0) - amount * UNITS_PER_LOAD);
  }
  return true;
}

/**
 * Gift prices from the personal savings (PoliticalUpdateGiftCosts): small, medium and large.
 * @param {number} personalSavings the player's personal savings
 * @returns {number[]} the three gift costs
 */
export function giftCosts(personalSavings) {
  return [Math.trunc(personalSavings / 8) + 20, Math.trunc(personalSavings / 4) + 50, Math.trunc(personalSavings / 2) + 100];
}

/**
 * Sends a gift to the Pharaoh (RequestApplyGift): the cost comes from the personal savings and the kingdom rating
 * rises by the bonus of the gift size and the gifts already sent this year.
 * @param {Object} state city state with city.personalSavings, giftCount and kingdomRating
 * @param {number} choice gift size 0..2 (small, medium, large)
 * @returns {boolean} true when the gift was sent
 */
export function sendGift(state, choice) {
  const city = state.city;
  const cost = giftCosts(city.personalSavings)[choice];
  if (choice < 0 || choice > 2 || cost === undefined || cost > city.personalSavings) return false;
  const sent = city.giftCount ?? 0;
  const row = sent <= 0 ? 0 : sent;
  if (row < GIFT_BONUS_ROWS) {
    city.giftCount = row + 1;
    city.kingdomRating = clampRating(city.kingdomRating + GIFT_BONUS[row][choice]);
  }
  city.giftSent = 0;
  city.personalSavings -= cost;
  return true;
}

/**
 * Donates from the personal savings to the treasury (RequestDonate); the amount is clamped to the savings.
 * @param {Object} state city state with treasury, personalSavings and carriedIncomeCurrentYear
 * @param {number} amount donation in deben
 * @returns {number} the amount given (0 when nothing was given)
 */
export function donate(state, amount) {
  const city = state.city;
  const given = Math.max(0, Math.min(amount, city.personalSavings));
  if (given === 0) return 0;
  city.treasury += given;
  city.carriedIncomeCurrentYear = (city.carriedIncomeCurrentYear ?? 0) + given;
  city.personalSavings -= given;
  refreshFinanceTotals(state);
  return given;
}

/**
 * Index of the gift name variant after a gift of size `choice` (RequestApplyGift name cycle, 0 to 3).
 * @param {number[]} names the three current name variants
 * @param {number} choice gift size 0..2
 * @returns {number[]} the updated name variants
 */
export function advanceGiftNames(names, choice) {
  const next = names.slice(0, 3);
  if (choice >= 0 && choice <= 2) next[choice] = (next[choice] + 1) % GIFT_NAME_VARIANTS;
  return next;
}

/**
 * Losses of a troops request by the share of strength above the required strength (the tail of native
 * ScenarioTroopsRequestDispatched): the thinner the surplus, the more the legion loses.
 * @param {number} surplusPercent strength above the requirement, in percent of the strength
 * @returns {number} the loss percent
 */
function troopsRequestLossPercent(surplusPercent) {
  if (surplusPercent < 10) return 70;
  if (surplusPercent < 25) return 50;
  if (surplusPercent < 50) return 25;
  if (surplusPercent < 75) return 15;
  if (surplusPercent < 100) return 10;
  return surplusPercent > 149 ? 0 : 5;
}

/**
 * Resolves the dispatch of a troops request (native ScenarioTroopsRequestDispatched). A forced resolution
 * (city.forceRequestResolution, set by the Ra-style god effect) is used up and the request is met without losses.
 * Below the required strength the request fails and the legion loses all of it. Otherwise the request is met and the
 * losses follow the surplus. The legion losses are applied by legionRequests.js (resolveTroopsRequest).
 * @param {Object} state city state with city.forceRequestResolution
 * @param {number} required strength the request needs
 * @param {number} strength strength of the legion that dispatches it
 * @returns {{dispatched: number, lossPercent: number|null}} dispatched 1 or 0; lossPercent null when no losses follow
 */
export function troopsRequestDispatched(state, required, strength) {
  const city = state.city;
  if ((city.forceRequestResolution ?? 0) !== 0) {
    city.forceRequestResolution = 0;
    return { dispatched: 1, lossPercent: 0 };
  }
  if (strength < required) return { dispatched: 0, lossPercent: 100 };
  if (strength === 0) return { dispatched: 1, lossPercent: null };
  const scaled = scaleValueToPercent(strength - required, strength);
  if (scaled.status !== PERCENTAGE_SCALE_OK) return { dispatched: 1, lossPercent: null };
  return { dispatched: 1, lossPercent: troopsRequestLossPercent(scaled.value) };
}
