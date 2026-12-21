/**
 * Legion state of the kingdom troop requests: the dispatch of land legions to a distant battle, the strength of the
 * legions at the request, the casualties of the battle, the recall of the legions and the troop request state machine
 * (the request item 37 of requests.js).
 *
 * Original owners: game/military/LegionRequests.c (FormationRequestStrength, FormationRequestLosses,
 * ScenarioTroopsRequestDispatched), game/military/RequestDispatch.c (FormationLegionsDispatchToRequest),
 * game/military/RequestRecallLive.c (FormationRecallRequestLive), game/scenario/RequestDispatch.c (the troop branch of
 * ScenarioRequestDispatch), game/events/EventActions.c (EventProcessTroopsRequest, TroopsWaiting, TroopsMonthsUp,
 * TroopsReturning) and game/events/RequestStatus.c (the troop codes of RequestDispatchStatus).
 *
 * Inputs: state.formations (decoded legion records, index 0 unused), state.walkers (soldier records), state.city
 * (kingdomExitX, kingdomExitY), state.empire.routes (step, pathLength), state.scenarioEvents, state.eventHooks.isSeaRoute
 * and state.troopRequests[id].requiredStrength (the scenario troop definitions; 1 when absent).
 *
 * The soldiers' walk to the kingdom exit, their absence and their return are run by soldiers.js (the kingdom actions
 * of SoldierAction). A sea request sends the legions aboard a transport and the player warships on kingdom service
 * (kingdomService on the walker record, which no port control sets yet). Not ported: the recall of a sea request, the
 * slot links of the native walker lists (state.soldierHooks.detachSlot is called when supplied), and the message popups
 * of the request (state.onEvent receives "troops" announcements).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { SOLDIER_TYPES, SoldierAction } from "./military/soldiers.js";
import { WalkerAction } from "./military/combat.js";
import { RequestState, RequestItem, troopsRequestDispatched } from "./requests.js";
import { isEventDue } from "./events.js";
import { EmpireRouteKind } from "./empire.js";
import { TRANSPORT_SHIP_TYPE, WARSHIP_TYPE, WarshipAction, TransportShipAction } from "./warships.js";

/** Kingdom soldier actions of the walker motion ids (WalkerMotionIds.h). */
export const KingdomAction = Object.freeze({
  leavingForKingdom: SoldierAction.leavingForKingdom,
  returningFromKingdom: SoldierAction.returningFromKingdom,
});
/** Highest formation index of the legion table (native loops run over ids 1..49). */
const FORMATION_LIMIT = 50;
/** Strength of a legion per soldier; charioteer companies count double (native base 100 and 200). */
const LEGION_BASE_STRENGTH = 100;
const CHARIOTEER_BASE_STRENGTH = 200;
/** Percent scale of strengths and casualties. */
const PERCENT = 100;
/** Native divisor of a travel distance in months (EmpireRouteTravelMonths). */
const ROUTE_UNITS_PER_MONTH = 400;
/** Months of a calendar year (native calendar arithmetic of EventMonthsRemaining). */
const MONTHS_PER_YEAR = 12;
/** Travel months used when the route gives none (DefaultTravelMonths). */
const DEFAULT_TRAVEL_MONTHS = 12;
/** Months of travel left at the due date below which the legions still make it back (ReturnEarlyMonths). */
const RETURN_EARLY_MONTHS = 2;
/** Troop request codes of the dispatch status (RequestDispatchStatus). */
export const TroopsStatus = Object.freeze({ noLegionsOnLand: -4, noneReadyOnLand: -3, ready: -2 });

/**
 * Whether a formation record is a legion that serves the empire and may be sent to a request (the filter of
 * FormationRequestStrength and FormationLegionsDispatchToRequest).
 * @param {Object} formation decoded formation record
 * @returns {boolean} true for an in-use legion with members on the empire service
 */
function isServingLegion(formation) {
  return formation.state === BuildingState.InUse && formation.isLegion !== 0 && formation.empireService !== 0 &&
    formation.memberCount !== 0;
}

/**
 * Lists the members of a formation that are alive and not dying.
 * @param {Object} state city state with walkers
 * @param {Object} formation decoded formation record
 * @returns {Object[]} the living soldier records in member order
 */
function livingMembers(state, formation) {
  const soldiers = [];
  for (let i = 0; i < formation.memberCount && i < formation.memberIds.length; i += 1) {
    const id = formation.memberIds[i];
    const soldier = id > 0 ? state.walkers[id] : undefined;
    if (soldier && soldier.state === WalkerState.Alive && soldier.actionState !== WalkerAction.dying) soldiers.push(soldier);
  }
  return soldiers;
}

/**
 * Strength a request gets from the legions that are dispatched to it (FormationRequestStrength, legion part).
 * Each company counts its base strength plus its strength, times its members, in percent.
 * @param {Object} state city state with formations
 * @param {number} eventId request event id
 * @returns {number} the summed legion strength; 0 for a negative id
 */
export function requestStrength(state, eventId) {
  if (eventId < 0) return 0;
  let total = 0;
  for (let id = 1; id < FORMATION_LIMIT && id < (state.formations?.length ?? 0); id += 1) {
    const formation = state.formations[id];
    if (!isServingLegion(formation) || formation.requestEventId !== eventId) continue;
    const base = formation.walkerType === SOLDIER_TYPES.charioteer ? CHARIOTEER_BASE_STRENGTH : LEGION_BASE_STRENGTH;
    total += Math.trunc(((base + formation.strength) * formation.memberCount) / PERCENT);
  }
  return total;
}

/**
 * Casualties of a percentage of a value (native AdjustByPercentage, truncated toward zero).
 * @param {number} value the count to reduce
 * @param {number} percentage the share in percent
 * @returns {number} the adjusted count
 */
function adjustByPercentage(value, percentage) {
  return Math.trunc((value * percentage) / PERCENT);
}

/**
 * Applies the casualties of a battle to the legions dispatched to a request (FormationRequestLosses, legion part).
 * A company whose casualties reach all its living soldiers is beaten: it stays at the fort and is no longer
 * dispatched. The casualties are taken from the first living soldiers in member order.
 * @param {Object} state city state with formations and walkers
 * @param {number} percentage share of each company that dies, in percent (100 for a defeat)
 * @param {number} eventId request event id
 * @returns {void}
 */
export function applyRequestLosses(state, percentage, eventId) {
  for (let id = 1; id < FORMATION_LIMIT && id < (state.formations?.length ?? 0); id += 1) {
    const formation = state.formations[id];
    if (formation.state !== BuildingState.InUse || formation.isLegion === 0 || formation.requestEventId !== eventId) continue;
    const living = livingMembers(state, formation);
    let casualties = adjustByPercentage(living.length, percentage);
    if (living.length <= casualties) {
      formation.isAtFort = 1;
      formation.requestEventId = -1;
    }
    for (const soldier of living) {
      if (casualties <= 0) break;
      soldier.state = WalkerState.Dead;
      casualties -= 1;
    }
  }
}

/**
 * Resolves the battle of a troop request (ScenarioTroopsRequestDispatched): the legion strength is compared with the
 * required strength, the request is met or failed and the losses follow (troopsRequestDispatched in requests.js).
 * @param {Object} state city state with formations, walkers and city.forceRequestResolution
 * @param {number} eventId request event id
 * @param {number} required strength the request needs
 * @returns {number} 1 when the request was met, 0 when it failed
 */
export function resolveTroopsRequest(state, eventId, required) {
  const result = troopsRequestDispatched(state, required, requestStrength(state, eventId));
  if (result.lossPercent !== null) applyRequestLosses(state, result.lossPercent, eventId);
  return result.dispatched;
}

/**
 * Finds the transport ship that carries a legion (native WalkerFindLegionTransportShip).
 * @param {Object} state city state with walkers
 * @param {number} formationId legion formation id
 * @returns {Object|null} the transport ship walker, or null when no ship carries the legion
 */
function transportOfLegion(state, formationId) {
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (walker && walker.state !== WalkerState.Unused && walker.type === TRANSPORT_SHIP_TYPE &&
        walker.shipFormationId === formationId) return walker;
  }
  return null;
}

/**
 * Sends the player warships on kingdom service to a sea request (native FormationLegionsDispatchToRequest, naval
 * branch): each ship that is not on a request yet takes it and leaves.
 * @param {Object} state city state with walkers
 * @param {number} eventId request event id
 * @returns {void}
 */
function sendWarshipsToRequest(state, eventId) {
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state === WalkerState.Unused || walker.type !== WARSHIP_TYPE || !walker.kingdomService) continue;
    if ((walker.requestEventId ?? -1) >= 0) continue;
    walker.requestEventId = eventId;
    walker.actionState = WarshipAction.leaving;
  }
}

/**
 * Sends the ready legions to a request (native FormationLegionsDispatchToRequest). A land request takes the serving
 * legions on land: each leaves the fort and its living soldiers march to the kingdom exit, leaving their slots. A sea
 * request takes the legions aboard a transport: the transport leaves, and the player warships on kingdom service leave.
 * @param {Object} state city state with formations, walkers and city kingdom exit
 * @param {number} eventId request event id
 * @param {boolean} naval true for a sea route (legions aboard a transport and warships), false for a land route
 * @returns {number} the number of legions sent
 */
export function dispatchLegionsToRequest(state, eventId, naval = false) {
  if (eventId < 0) return 0;
  let sent = 0;
  for (let id = 1; id < FORMATION_LIMIT && id < (state.formations?.length ?? 0); id += 1) {
    const formation = state.formations[id];
    if (!isServingLegion(formation) || formation.requestEventId >= 0) continue;
    const onShip = (formation.shipWalkerId ?? 0) !== 0;
    if (naval !== onShip) continue;
    formation.requestEventId = eventId;
    formation.isAtFort = 0;
    if (onShip) {
      const ship = transportOfLegion(state, id);
      if (ship) ship.actionState = TransportShipAction.leaving;
    } else {
      formation.orderX = state.city?.kingdomExitX ?? formation.orderX;
      formation.orderY = state.city?.kingdomExitY ?? formation.orderY;
      for (const soldier of livingMembers(state, formation)) {
        soldier.actionState = KingdomAction.leavingForKingdom;
        state.soldierHooks?.detachSlot?.(state, soldier);
      }
    }
    sent += 1;
  }
  if (naval) sendWarshipsToRequest(state, eventId);
  return sent;
}

/**
 * Recalls the legions of a request (FormationRecallRequestLive, land branch): they no longer belong to the request
 * and their living soldiers march back.
 * @param {Object} state city state with formations and walkers
 * @param {number} eventId request event id
 * @returns {void}
 */
export function recallLegions(state, eventId) {
  for (let id = 1; id < FORMATION_LIMIT && id < (state.formations?.length ?? 0); id += 1) {
    const formation = state.formations[id];
    if (formation.state !== BuildingState.InUse || formation.isLegion === 0 || formation.requestEventId !== eventId) continue;
    formation.requestEventId = -1;
    for (const soldier of livingMembers(state, formation)) soldier.actionState = KingdomAction.returningFromKingdom;
  }
}

/**
 * Travel months of a request by its trade route (EmpireRouteTravelMonths, at least 1), or 0 when no route is set.
 * @param {Object} state city state with empire.routes
 * @param {Object} event request record with routeRuntimeValue
 * @returns {number} travel months of the route
 */
export function troopTravelMonths(state, event) {
  const route = state.empire?.routes?.[event.routeRuntimeValue];
  if (!route) return 0;
  const length = route.pathLength ?? route.path?.length ?? 0;
  const months = Math.trunc((length * (route.step ?? 0)) / ROUTE_UNITS_PER_MONTH);
  return months < 1 ? 1 : months;
}

/**
 * Dispatches a troop request (ScenarioRequestDispatch, item 37): the request is received, the legions take it and the
 * travel months of the route count the return.
 * @param {Object} state city state with scenarioEvents and formations
 * @param {number} eventId request event id
 * @returns {boolean} true when the request was dispatched
 */
export function dispatchTroopsRequest(state, eventId) {
  const event = state.scenarioEvents?.[eventId];
  if (!event || event.itemRuntimeValue !== RequestItem.troops) return false;
  event.state = RequestState.received;
  const travel = troopTravelMonths(state, event);
  event.monthsLeft = travel > 0 ? travel : DEFAULT_TRAVEL_MONTHS;
  dispatchLegionsToRequest(state, eventId, state.eventHooks?.isSeaRoute?.(state, event.routeRuntimeValue) === true);
  return true;
}

/**
 * Dispatch status of a troop request (RequestDispatchStatus, troop branch): no land legions, no ready land legion, or
 * ready. Sea requests report ready without a legion check (the naval branch is not ported).
 * @param {Object} state city state with formations
 * @param {Object} event troop request record
 * @returns {number} a TroopsStatus code
 */
export function troopsRequestStatus(state, event) {
  if (state.eventHooks?.isSeaRoute?.(state, event.routeRuntimeValue) === true) return TroopsStatus.ready;
  const serving = (state.formations ?? []).filter((f, id) => id > 0 && isServingLegion(f));
  if (serving.length === 0) return TroopsStatus.noLegionsOnLand;
  if (!serving.some((f) => f.requestEventId < 0)) return TroopsStatus.noneReadyOnLand;
  return TroopsStatus.ready;
}

/**
 * Announces a troop request event to the UI (state.onEvent("troops")).
 * @param {Object} state city state
 * @param {Object} event troop request record
 * @param {string} kind announcement kind
 * @returns {void}
 */
function announceTroops(state, event, kind) {
  state.eventPopup = 1;
  state.onEvent?.("troops", { event, kind });
}

/**
 * Runs the request outcome when the due months run out (TroopsMonthsUp): a refusal, a late return, the battle and its
 * success, or a defeat.
 * @param {Object} state city state
 * @param {Object} event troop request record
 * @returns {void}
 */
function troopsMonthsUp(state, event) {
  state.eventPopup = 1;
  if (event.state === RequestState.normal) {
    state.eventHooks?.chain?.(state, event, event.onRefusal, 1);
    event.state = RequestState.finished;
    event.isActive = 0;
    return;
  }
  if (event.state !== RequestState.received) {
    event.state = RequestState.finished;
    event.isActive = 0;
    return;
  }
  const travel = troopTravelMonths(state, event);
  let left;
  if (event.monthsLeft > RETURN_EARLY_MONTHS) {
    state.eventHooks?.chain?.(state, event, event.onTooLate, 2);
    event.state = RequestState.troopsReturnTooLate;
    left = travel - event.monthsLeft;
  } else if (resolveTroopsRequest(state, event.id, state.troopRequests?.[event.id]?.requiredStrength ?? 1)) {
    state.eventHooks?.chain?.(state, event, event.onCompleted, 0);
    event.state = RequestState.troopsReturn;
    left = travel;
  } else {
    state.eventHooks?.chain?.(state, event, event.onDefeat, 3);
    event.state = RequestState.finished;
    event.isActive = 0;
    return;
  }
  event.monthsLeft = left < 1 ? 1 : left;
}

/**
 * Months left until a scenario event is due, from the calendar (native EventMonthsRemaining): the initial months
 * plus the months between the current month and the event's month and year.
 * @param {Object} state city state with year, month and scenario.startYear
 * @param {Object} event scenario event record with monthsInitial, yearRuntimeValue and month
 * @returns {number} the months remaining; 0 or less once the due month has passed its count
 */
export function eventMonthsRemaining(state, event) {
  const startYear = state.scenario?.startYear ?? 0;
  const yearsAhead = (event.yearRuntimeValue + startYear - state.year) * MONTHS_PER_YEAR;
  return event.monthsInitial + yearsAhead + event.month - state.month;
}

/**
 * Monthly step of a troop request (EventProcessTroopsRequest): a due request starts, counts down to its outcome, and
 * a returning request counts down to the recall of its legions (TroopsReturning).
 * The due months come from the calendar on every step (eventMonthsRemaining), so they follow the current month.
 * @param {Object} state city state with scenarioEvents, year, month and scenario.startYear
 * @param {Object} event troop request record
 * @returns {void}
 */
export function processTroopsRequest(state, event) {
  if (event.state === RequestState.finished) return;
  if (event.state === RequestState.troopsReturn || event.state === RequestState.troopsReturnTooLate) {
    if (--event.monthsLeft >= 1) return;
    announceTroops(state, event, "return");
    recallLegions(state, event.id);
    event.state = RequestState.finished;
    event.isActive = 0;
    return;
  }
  if (event.state === RequestState.normal && event.isActive === 0) {
    if (!isEventDue(state, event, true)) return;
    event.isActive = 1;
    event.monthsLeft = event.monthsInitial;
    announceTroops(state, event, "start");
    return;
  }
  if (event.isActive === 1 && eventMonthsRemaining(state, event) <= 0) {
    troopsMonthsUp(state, event);
    return;
  }
  if (event.state === RequestState.received && --event.monthsLeft < 1) event.monthsLeft = 1;
}

/**
 * Empire map marker of a troop request whose army is on the road (native RequestTroopProgress and the request loop of
 * EmpireMapDrawLive). The army walks out while the request is received (percent from the months left) and back while
 * it returns; the marker sits on the route path at that share, with the land or the ship picture of the route kind.
 * The route order of the native city lookup (oursFirst) is not modelled, so the progress is never reversed here.
 * @param {Object} state city state with empire.routes
 * @param {Object} event troop request record
 * @returns {{x: number, y: number, land: boolean} | null} the path tile of the marker and whether it is a land army,
 *   or null when the request has no army on the road
 */
export function troopMarkerPlacement(state, event) {
  if (event.itemRuntimeValue !== RequestItem.troops || event.isActive === 0) return null;
  const route = state.empire?.routes?.[event.routeRuntimeValue];
  const path = route?.path ?? [];
  if (path.length < 1) return null;
  const months = Math.max(1, troopTravelMonths(state, event));
  let percent;
  if (event.state === RequestState.received) {
    percent = PERCENT - Math.trunc((event.monthsLeft * PERCENT) / months);
  } else if (event.state === RequestState.troopsReturn || event.state === RequestState.troopsReturnTooLate) {
    percent = Math.trunc((event.monthsLeft * PERCENT) / months);
  } else {
    return null;
  }
  const progress = Math.min(PERCENT, Math.max(0, percent));
  const point = path[Math.min(path.length - 1, Math.trunc((path.length * progress) / PERCENT))];
  return { x: point.x, y: point.y, land: route.kind === EmpireRouteKind.Land };
}
