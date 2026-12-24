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
 * and the amount of the request event as the required strength (state.scenarioEvents[id].amountRuntimeValue).
 *
 * The soldiers' walk to the kingdom exit, their absence and their return are run by soldiers.js (the kingdom actions
 * of SoldierAction). A sea request sends the legions aboard a transport and the player warships on kingdom service
 * (kingdomService on the walker record, set by warshipOrders.js). A legion is aboard a ship when one of its first sixteen
 * members is in the on-ship action (FormationLegionIsOnShip). The strength of a request counts the dispatched legions
 * and the warships on it (a warship counts its hit points divided by 10); the losses sink the transport of a beaten
 * legion and take the hit points of the warships. The slot links of the native walker lists are released through
 * state.soldierHooks.detachSlot, and the announcements are posted to the city message table (requests.js).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { SOLDIER_TYPES, SoldierAction } from "./military/soldiers.js";
import { WalkerAction } from "./military/combat.js";
import {
  RequestState, RequestItem, RequestSubtype, REQUEST_PHRASE_BLOCK, RequestPhraseSlot, troopsRequestDispatched,
  requestPhrases, postRequestMessage, startsNow, requestTravelMonths,
} from "./requests.js";
import { EmpireRouteKind, routeFindForCity } from "./empire.js";
import { TRANSPORT_SHIP_TYPE, WARSHIP_TYPE, WarshipAction, TransportShipAction } from "./warships.js";
import { waterFarthestOnLine } from "./shipWaterLine.js";
import { waterTileNextTo } from "./ferryLanding.js";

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
/** Routes of the empire route table. */
const ROUTE_LIMIT = 50;
/** Months of a calendar year (native calendar arithmetic of EventMonthsRemaining). */
const MONTHS_PER_YEAR = 12;
/** Travel months used when the route gives none (DefaultTravelMonths). */
const DEFAULT_TRAVEL_MONTHS = 12;
/** Months of travel left at the due date below which the legions still make it back (ReturnEarlyMonths). */
const RETURN_EARLY_MONTHS = 2;
/** Troop request codes of the dispatch status (RequestStatus.c). */
export const TroopsStatus = Object.freeze({
  noLegionsOnLand: -4, noneReadyOnLand: -3, ready: -2, noWarships: -6, noneReadyAtSea: -5,
});
/** Members the on-ship test looks at (native FormationLegionIsOnShip scans the sixteen roster slots). */
const ROSTER_SLOTS = 16;
/** Walker state of a ship that is sinking (the native literal 4 written when a ship is lost to a request). */
const SHIP_SUNK_STATE = 4;
/** Hit points of a warship per strength point (native WarshipStrength divides by 10). */
const WARSHIP_HIT_POINTS_PER_STRENGTH = 10;
/** Loss percentage of a defeat (native 100). */
const DEFEAT_PERCENT = 100;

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
 * Tells whether a legion is aboard a ship: the first member that is not an empty slot decides, scanning up to sixteen
 * roster slots until an empty slot (native FormationLegionIsOnShip).
 * @param {Object} state city state with walkers
 * @param {Object} formation legion record
 * @returns {boolean} true when a member is in the on-ship action before the first empty slot
 */
export function legionIsOnShip(state, formation) {
  for (let i = 0; i < ROSTER_SLOTS; i += 1) {
    const id = formation.memberIds[i] ?? 0;
    if (id === 0) return false;
    if (state.walkers[id]?.actionState === SoldierAction.onShip) return true;
  }
  return false;
}

/**
 * Tells whether a walker is a warship of the current player on a request.
 * @param {Object} state city state with currentCity
 * @param {Object} walker walker record
 * @param {number} eventId request event id
 * @returns {boolean} true for a live warship of the player that serves the request
 */
function isRequestWarship(state, walker, eventId) {
  return !!walker && walker.state !== WalkerState.Unused && walker.type === WARSHIP_TYPE &&
    (walker.owner ?? 0) === (state.currentCity ?? 0) && walker.requestEventId === eventId;
}

/**
 * Strength a request gets from its legions and its warships (FormationRequestStrength). Each company counts its base
 * strength plus its strength, times its members, in percent; each warship on the request adds its hit points / 10.
 * @param {Object} state city state with formations and walkers
 * @param {number} eventId request event id
 * @returns {{total: number, legion: number, warship: number}} the strengths; all 0 for a negative id
 */
export function requestStrengths(state, eventId) {
  if (eventId < 0) return { total: 0, legion: 0, warship: 0 };
  let legion = 0;
  for (let id = 1; id < FORMATION_LIMIT && id < (state.formations?.length ?? 0); id += 1) {
    const formation = state.formations[id];
    if (!isServingLegion(formation) || formation.requestEventId !== eventId) continue;
    const base = formation.walkerType === SOLDIER_TYPES.charioteer ? CHARIOTEER_BASE_STRENGTH : LEGION_BASE_STRENGTH;
    legion += Math.trunc(((base + formation.strength) * formation.memberCount) / PERCENT);
  }
  let warship = 0;
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (isRequestWarship(state, walker, eventId)) warship += Math.trunc(walker.hitPoints / WARSHIP_HIT_POINTS_PER_STRENGTH);
  }
  return { total: legion + warship, legion, warship };
}

/**
 * Total strength of a request (the return value of FormationRequestStrength).
 * @param {Object} state city state with formations and walkers
 * @param {number} eventId request event id
 * @returns {number} the summed legion and warship strength; 0 for a negative id
 */
export function requestStrength(state, eventId) {
  return requestStrengths(state, eventId).total;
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
 * Applies the casualties of a battle to the legions and warships dispatched to a request (FormationRequestLosses). A
 * company whose casualties reach all its living soldiers is beaten: its transport sinks when it is aboard, it stays at
 * the fort and is no longer dispatched. The casualties are taken from the first living soldiers in member order. The
 * warship strength (times 10) is reduced by the percentage and taken from the warships in id order: a warship that
 * outlasts the rest keeps the remainder (never in a defeat), the others sink.
 * @param {Object} state city state with formations and walkers
 * @param {number} percentage share of each company that dies, in percent (100 for a defeat)
 * @param {number} eventId request event id
 * @returns {void}
 */
export function applyRequestLosses(state, percentage, eventId) {
  let warshipStrength = requestStrengths(state, eventId).warship;
  for (let id = 1; id < FORMATION_LIMIT && id < (state.formations?.length ?? 0); id += 1) {
    const formation = state.formations[id];
    if (formation.state !== BuildingState.InUse || formation.isLegion === 0 || formation.requestEventId !== eventId) continue;
    const living = livingMembers(state, formation);
    let casualties = adjustByPercentage(living.length, percentage);
    if (living.length <= casualties) {
      if (legionIsOnShip(state, formation)) {
        const ship = transportOfLegion(state, id);
        if (ship) {
          ship.hitPoints = 0;
          ship.state = SHIP_SUNK_STATE;
          ship.requestEventId = -1;
        }
      }
      formation.isAtFort = 1;
      formation.requestEventId = -1;
    }
    for (const soldier of living) {
      if (casualties <= 0) break;
      soldier.state = WalkerState.Dead;
      casualties -= 1;
    }
  }
  warshipStrength = adjustByPercentage(warshipStrength * WARSHIP_HIT_POINTS_PER_STRENGTH, percentage);
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (!isRequestWarship(state, walker, eventId)) continue;
    const strength = walker.hitPoints;
    if (warshipStrength <= strength && percentage !== DEFEAT_PERCENT) {
      walker.hitPoints -= warshipStrength;
      return;
    }
    walker.hitPoints = 0;
    walker.state = SHIP_SUNK_STATE;
    warshipStrength -= strength;
    walker.requestEventId = -1;
  }
}

/**
 * Strength a troop request needs (native ScenarioTroopsRequestDispatched): the amount of the request event (the 16-bit
 * word at the amount runtime value of the event record), 1 for an id outside the event table.
 * @param {Object} state city state with scenarioEvents
 * @param {number} eventId request event id
 * @returns {number} the required strength
 */
function requiredStrengthOf(state, eventId) {
  const events = state.scenarioEvents ?? [];
  return eventId >= 0 && eventId < events.length ? (events[eventId].amountRuntimeValue << 16 >> 16) : 1;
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
 * branch): each ship of the current player that is not on a request yet takes it and leaves.
 * @param {Object} state city state with walkers
 * @param {number} eventId request event id
 * @returns {void}
 */
function sendWarshipsToRequest(state, eventId) {
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state === WalkerState.Unused || walker.type !== WARSHIP_TYPE || !walker.kingdomService) continue;
    if ((walker.owner ?? 0) !== (state.currentCity ?? 0) || (walker.requestEventId ?? -1) >= 0) continue;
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
    const onShip = legionIsOnShip(state, formation);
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
 * Recalls the legions and warships of a request (FormationRecallRequestLive). A legion on land marches back; a legion
 * aboard a ship sends its transport back to the farthest water tile on the line to the legion's position, to land
 * there again. Each warship of the player on the request sails back to the water beside its dock.
 * @param {Object} state city state with formations, walkers, buildings and grids
 * @param {number} eventId request event id
 * @returns {void}
 */
export function recallLegions(state, eventId) {
  for (let id = 1; id < FORMATION_LIMIT && id < (state.formations?.length ?? 0); id += 1) {
    const formation = state.formations[id];
    if (formation.state !== BuildingState.InUse || formation.isLegion === 0 || formation.requestEventId !== eventId) continue;
    formation.requestEventId = -1;
    if (!legionIsOnShip(state, formation)) {
      for (const soldier of livingMembers(state, formation)) soldier.actionState = KingdomAction.returningFromKingdom;
      continue;
    }
    const ship = transportOfLegion(state, id);
    if (!ship) continue;
    ship.sourceX = ship.x;
    ship.sourceY = ship.y;
    const far = waterFarthestOnLine(state, ship.x, ship.y, formation.x, formation.y);
    ship.destinationX = far.x;
    ship.destinationY = far.y;
    ship.shipLandingX = formation.x;
    ship.shipLandingY = formation.y;
    ship.actionState = TransportShipAction.relanding;
  }
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (!isRequestWarship(state, walker, eventId)) continue;
    walker.sourceX = walker.x;
    walker.sourceY = walker.y;
    const dock = state.buildings[walker.buildingId];
    const water = dock ? waterTileNextTo(state.grids, dock.x, dock.y, dock.size) : null;
    if (water) {
      walker.destinationX = water.x;
      walker.destinationY = water.y;
    }
    walker.requestEventId = -1;
    walker.actionState = WarshipAction.returning;
  }
}

/**
 * Travel months of a request by its trade route (native RequestTravelMonths, see requests.js), or 0 when no route is set.
 * @param {Object} state city state with empire.routes
 * @param {Object} event request record with routeRuntimeValue
 * @returns {number} travel months of the route
 */
export function troopTravelMonths(state, event) {
  return requestTravelMonths(state, event);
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
  // A route outside the route table sends nobody (native FormationLegionsDispatchToRequest).
  const route = event.routeRuntimeValue;
  if (route >= 0 && route < ROUTE_LIMIT) {
    dispatchLegionsToRequest(state, eventId, state.eventHooks?.isSeaRoute?.(state, route) === true);
  }
  return true;
}

/**
 * Counts what the troop request status reads from the player record (the military counters): the player warships and
 * the ready ones (WalkerRecountPlayerNavalTypes: a warship is ready with its kingdom service flag set) and the legions
 * on ships and on land, all and ready (FormationCounts: a legion counts as ready with empire service and members).
 * @param {Object} state city state with formations and walkers
 * @returns {{warships: number, warshipsReady: number, legionsOnShip: number, legionsOnLand: number,
 *   readyOnShip: number, readyOnLand: number}} the counters
 */
export function militaryCounters(state) {
  const counts = { warships: 0, warshipsReady: 0, legionsOnShip: 0, legionsOnLand: 0, readyOnShip: 0, readyOnLand: 0 };
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state === WalkerState.Unused || (walker.owner ?? 0) !== (state.currentCity ?? 0)) continue;
    if (walker.type !== WARSHIP_TYPE) continue;
    counts.warships += 1;
    if (walker.kingdomService) counts.warshipsReady += 1;
  }
  for (let id = 1; id < FORMATION_LIMIT && id < (state.formations?.length ?? 0); id += 1) {
    const formation = state.formations[id];
    if (formation.state !== BuildingState.InUse || formation.herdKind || formation.isLegion === 0) continue;
    const onShip = legionIsOnShip(state, formation);
    counts[onShip ? "legionsOnShip" : "legionsOnLand"] += 1;
    if (formation.empireService !== 0 && formation.memberCount !== 0) counts[onShip ? "readyOnShip" : "readyOnLand"] += 1;
  }
  return counts;
}

/**
 * Dispatch status of a troop request (RequestStatus.c, troop branch). A land route needs a legion on land and a ready
 * one; a sea route needs a warship or a legion on a ship, and a ready one of either.
 * @param {Object} state city state with formations
 * @param {Object} event troop request record
 * @returns {number} a TroopsStatus code
 */
export function troopsRequestStatus(state, event) {
  const counts = militaryCounters(state);
  if (state.eventHooks?.isSeaRoute?.(state, event.routeRuntimeValue) === true) {
    if (counts.warships === 0 && counts.legionsOnShip === 0) return TroopsStatus.noWarships;
    if (counts.warshipsReady === 0 && counts.readyOnShip === 0) return TroopsStatus.noneReadyAtSea;
    return TroopsStatus.ready;
  }
  if (counts.legionsOnLand === 0) return TroopsStatus.noLegionsOnLand;
  if (counts.readyOnLand === 0) return TroopsStatus.noneReadyOnLand;
  return TroopsStatus.ready;
}

/** Messages of the troop requests (game/ui/MessageIds.h). */
export const TroopsMessage = Object.freeze({
  cityUnderSiege: 266, militaryRequest: 272, companyReturns: 287, heroesReturn: 288, request: 130,
});
/** Months a troop request is announced before it is due, beyond the margin (RequestMonthsUntilDue + 6). */
const DUE_NOTICE_MONTHS = 6;

/**
 * Months until a troop request should be met (native RequestMonthsUntilDue): the months remaining less the margin and
 * the travel months (12 without a route) plus six, at least 1.
 * @param {Object} state city state
 * @param {Object} event troop request record
 * @returns {number} the months, at least 1
 */
export function troopMonthsUntilDue(state, event) {
  let travel = troopTravelMonths(state, event);
  if (travel < 1) travel = DEFAULT_TRAVEL_MONTHS;
  const months = eventMonthsRemaining(state, event) - (event.monthsMargin ?? 0) - travel + DUE_NOTICE_MONTHS;
  return months < 1 ? 1 : months;
}

/**
 * Announces or reminds a troop request that is not yet answered (EventActions.c TroopsWaiting): a due request starts
 * with its message; an active one reminds the player when the months ahead of the travel reach the margin or the coin.
 * @param {Object} state city state
 * @param {Object} event troop request record
 * @param {number[]} phrases phrase slots of the request
 * @param {number} type message id of the request
 * @param {number} months months remaining
 * @returns {void}
 */
function troopsWaiting(state, event, phrases, type, months) {
  const block = event.subtype !== RequestSubtype.troops ? REQUEST_PHRASE_BLOCK : 0;
  const pharaoh = event.senderFaction !== 0;
  phrases[RequestPhraseSlot.months] = (troopMonthsUntilDue(state, event) << 16) >> 16;
  if (event.isActive === 0) {
    if (!startsNow(state, event)) return;
    event.isActive = 1;
    event.monthsLeft = event.monthsInitial;
    state.eventPopup = 1;
    phrases[RequestPhraseSlot.none] = block + (pharaoh ? 2 : 3);
    postRequestMessage(state, type, event.id, 0, phrases);
    return;
  }
  let travel = troopTravelMonths(state, event);
  if (travel <= 0) travel = DEFAULT_TRAVEL_MONTHS;
  const ahead = months - travel;
  if (ahead === event.monthsMargin) phrases[RequestPhraseSlot.none] = block + (pharaoh ? 4 : 5);
  else if (ahead === event.coin) phrases[RequestPhraseSlot.none] = block + (pharaoh ? 6 : 7);
  else return;
  postRequestMessage(state, TroopsMessage.request, event.id, 0, phrases);
}

/**
 * Counts down a returning troop request and brings the legions home (EventActions.c TroopsReturning): the heroes or
 * the company return message at the land exit, then the recall.
 * @param {Object} state city state
 * @param {Object} event troop request record
 * @returns {void}
 */
function troopsReturning(state, event) {
  event.monthsLeft = ((event.monthsLeft - 1) << 16) >> 16;
  if (event.monthsLeft >= 1) return;
  const type = event.state === RequestState.troopsReturn ? TroopsMessage.heroesReturn : TroopsMessage.companyReturns;
  state.eventPopup = 1;
  postRequestMessage(state, type, 0, state.city?.landExitGridOffset ?? 0, null);
  recallLegions(state, event.id);
  event.state = RequestState.finished;
  event.isActive = 0;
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
  } else if (resolveTroopsRequest(state, event.id, requiredStrengthOf(state, event.id))) {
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
  const cityAsks = event.subtype === RequestSubtype.troops;
  const phrases = new Array(16).fill(0);
  phrases[RequestPhraseSlot.first] = event.senderFaction !== 0
    ? (cityAsks ? 0 : REQUEST_PHRASE_BLOCK) : (cityAsks ? 1 : REQUEST_PHRASE_BLOCK + 1);
  requestPhrases(state, event, phrases);
  const type = cityAsks ? TroopsMessage.cityUnderSiege : TroopsMessage.militaryRequest;
  const months = eventMonthsRemaining(state, event);
  if (months === 0) {
    troopsMonthsUp(state, event);
    return;
  }
  if (event.state === RequestState.normal) troopsWaiting(state, event, phrases, type, months);
  else if (event.state === RequestState.received) {
    event.monthsLeft = ((event.monthsLeft - 1) << 16) >> 16;
    if (event.monthsLeft < 1) event.monthsLeft = 1;
  } else if (event.state === RequestState.troopsReturn || event.state === RequestState.troopsReturnTooLate) {
    troopsReturning(state, event);
  }
}

/**
 * Empire map marker of a troop request whose army is on the road (native RequestTroopProgress and the request loop of
 * EmpireMapDrawLive). The army walks out while the request is received (percent from the months left) and back while
 * it returns; the marker sits on the route path at that share, with the land or the ship picture of the route kind.
 * A route that starts at our city (the oursFirst flag of EmpireRouteFindForCity, asked with the route id as the city slot,
 * as the original does) turns the progress around.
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
  let progress = Math.min(PERCENT, Math.max(0, percent));
  if (routeFindForCity(state.empire, event.routeRuntimeValue).oursFirst) progress = PERCENT - progress;
  const point = path[Math.min(path.length - 1, Math.trunc((path.length * progress) / PERCENT))];
  return { x: point.x, y: point.y, land: route.kind === EmpireRouteKind.Land };
}
