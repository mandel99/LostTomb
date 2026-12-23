/**
 * Kingdom service of the military overseer pages: the legion and warship service toggles, the footer dispatch of the
 * pending requests, the service button states and the warship return to dock.
 *
 * Original owners: game/ui/MilitaryOverseerActions.c (MilitaryOverseerToggleKingdomService,
 * MilitaryOverseerDispatchKingdomRequests, MilitaryOverseerGoToShip, MilitaryOverseerReturnShipToDock,
 * MilitaryOverseerToggleShipKingdomService), game/ui/MilitaryAdvisor.c (DrawFormationRow, DrawShipRow, the recall
 * flags of the foregrounds, NavyAdvisorShipIsDocked) and game/platform/WindowsAdvisors.c (NavyShipReturn).
 */
import { WalkerState } from "../cityState.js";
import { isPendingRequest, dispatchRequest } from "../requests.js";
import { legionIsOnShip } from "../legionRequests.js";
import { militaryRequestScan, requestRoutes, sailBesideDock, ServicePopup } from "../warshipOrders.js";
import { waterTileNextTo } from "../ferryLanding.js";
import { calculateFigures } from "./formationFigures.js";
import { WARSHIP_TYPE, TRANSPORT_SHIP_TYPE } from "../warships.js";

export { ServicePopup };

/** Indexes of the player military counters read by the dispatch (PlayerCount in scenario/PlayerRecord.h). */
const PlayerCount = Object.freeze({ LegionsReadyOnShip: 0, LegionsReadyOnLand: 1, Warships: 3, WarshipsReady: 4 });
/** Rows of the request list the footer dispatch walks (native MilitaryOverseerRequestRows). */
export const KINGDOM_REQUEST_ROWS = 5;
/** Start value of the request id before the first row (native leaves it uninitialised; no request id can equal it). */
const NO_REQUEST = -2147483648;

/** Image offsets of the service button of a row (native DrawFormationRow and DrawShipRow). */
export const ServiceButton = Object.freeze({ on: 3, off: 4, unavailable: 5 });

/**
 * Service button state of a company or warship row (native DrawFormationRow and DrawShipRow). Without a request of its
 * kind the service flag is cleared and the unavailable button is drawn; the native draw writes the flag as well.
 * @param {Object} record formation or walker record, updated in place when no request of its kind exists
 * @param {string} field the service flag: "empireService" for a company, "kingdomService" for a warship
 * @param {boolean} requestOfKind whether the requests include a request of this kind (sea for a ship, land or sea for a company)
 * @returns {number} a ServiceButton offset
 */
export function serviceButtonState(record, field, requestOfKind) {
  if (!requestOfKind) {
    record[field] = 0;
    return ServiceButton.unavailable;
  }
  return record[field] === 0 ? ServiceButton.off : ServiceButton.on;
}

/**
 * Transport ships of the current player (native transportShips count of the player record).
 * @param {Object} state city state with walkers and currentCity
 * @returns {Object[]} the active transport ship records
 */
export function activeTransports(state) {
  const ships = [];
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state === WalkerState.Unused || walker.type !== TRANSPORT_SHIP_TYPE) continue;
    if ((walker.owner ?? 0) !== (state.currentCity ?? 0)) continue;
    ships.push(walker);
  }
  return ships;
}

/**
 * Companies of the player that are not on a request and whose service is on: the footer shows the recall buttons
 * (native recall flag of MilitaryAdvisorDrawForeground).
 * @param {Object[]} companies company records of the page
 * @returns {boolean} true when a company serves the kingdom
 */
export function legionRecallShown(companies) {
  return companies.some((company) => company.requestEventId < 0 && company.empireService !== 0);
}

/**
 * Warships of the current player in walker order (native WalkerNthActivePlayerWarship).
 * @param {Object} state city state with walkers and currentCity
 * @returns {Object[]} the active warship records
 */
export function activeWarships(state) {
  const ships = [];
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state === WalkerState.Unused || walker.type !== WARSHIP_TYPE) continue;
    if ((walker.owner ?? 0) !== (state.currentCity ?? 0)) continue;
    ships.push(walker);
  }
  return ships;
}

/**
 * Warships of the current player on a request are left out of the recall; the others on kingdom service show it
 * (native recall flag of NavyAdvisorDrawForeground).
 * @param {Object[]} ships warship records of the page
 * @returns {boolean} true when a warship serves the kingdom
 */
export function navyRecallShown(ships) {
  return ships.some((ship) => ship.requestEventId < 0 && ship.kingdomService !== 0);
}

/**
 * Recounts the ships of the current player when the advisors open (native WalkerRecountPlayerNavalTypes, a step of
 * AdvisorsInitialize): the transport ships, the warships and the warships whose kingdom service flag is set. The
 * footer dispatch reads the ready warship count kept here.
 * @param {Object} state city state with walkers, currentCity and city
 * @returns {void}
 */
export function recountNavalTypes(state) {
  const city = state.city;
  if (!city?.militaryCounts) return;
  let transports = 0;
  let warships = 0;
  let ready = 0;
  for (let id = 1; id < (state.walkers?.length ?? 0); id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state === WalkerState.Unused || (walker.owner ?? 0) !== (state.currentCity ?? 0)) continue;
    if (walker.type === WARSHIP_TYPE) {
      warships += 1;
      if (walker.kingdomService) ready += 1;
    } else if (walker.type === TRANSPORT_SHIP_TYPE) {
      transports += 1;
    }
  }
  city.militaryCounts[PlayerCount.WarshipsReady] = ready & 255;
  city.militaryCounts[PlayerCount.Warships] = warships & 255;
  city.transportShips = transports & 255;
}

/**
 * Toggles the kingdom service of a company (native MilitaryOverseerToggleKingdomService). A company on a ship serves the
 * sea requests, one on land the land requests; without a request of its kind the service ends and a popup says why.
 * The figures are counted again afterwards.
 * @param {Object} state city state with formations, walkers and scenario events
 * @param {number} formationId formation index of the company
 * @returns {string|null} the popup to show, or null when the service was switched or the company is on a request
 */
export function toggleLegionKingdomService(state, formationId) {
  const formation = state.formations?.[formationId];
  if (!formation || formationId === 0 || formation.requestEventId >= 0) return null;
  const scan = militaryRequestScan(state);
  const onShip = legionIsOnShip(state, formation);
  let popup = null;
  if (onShip ? scan.seaCount > 0 : scan.landCount > 0) {
    formation.empireService = formation.empireService === 0 ? 1 : 0;
  } else {
    popup = ServicePopup.noRequest;
    if (onShip ? scan.landCount > 0 : scan.seaCount > 0) popup = onShip ? ServicePopup.needsLand : ServicePopup.needsShip;
    formation.empireService = 0;
  }
  calculateFigures(state);
  return popup;
}

/**
 * Pending requests of the kingdom in table order (the rows of RequestDispatchStatus).
 * @param {Object} state city state with scenarioEvents
 * @returns {Object[]} the pending request records
 */
function pendingRequests(state) {
  return (state.scenarioEvents ?? []).filter(isPendingRequest);
}

/**
 * Dispatches the kingdom's requests from the footer (native MilitaryOverseerDispatchKingdomRequests). With more than one
 * open request of a kind the kingdom advisor opens to choose; otherwise the first request of each kind that the ready
 * units can serve is dispatched. The request id of a row is kept from the previous row when the row has no request, as
 * the native code keeps it, and the pending list is read again after each dispatch.
 * @param {Object} state city state with formations, walkers, scenario events and military counts
 * @param {boolean} shown whether the footer shows the recall buttons (the dispatch is inactive otherwise)
 * @returns {{chooseRequest: boolean, dispatched: number[]}} whether the chooser opens and the dispatched request ids
 */
export function dispatchKingdomRequests(state, shown) {
  const result = { chooseRequest: false, dispatched: [] };
  if (!shown) return result;
  const scan = militaryRequestScan(state);
  const counts = state.city?.militaryCounts ?? [];
  let firstLand = scan.firstLand;
  let firstSea = scan.firstSea;
  if ((counts[PlayerCount.LegionsReadyOnLand] ?? 0) === 0) firstLand = -1;
  if ((counts[PlayerCount.LegionsReadyOnShip] ?? 0) === 0 && (counts[PlayerCount.WarshipsReady] ?? 0) === 0) firstSea = -1;
  if ((scan.landCount > 1 && firstLand >= 0) || (scan.seaCount > 1 && firstSea >= 0)) {
    result.chooseRequest = true;
    return result;
  }
  let request = NO_REQUEST;
  for (let row = 0; row < KINGDOM_REQUEST_ROWS; row += 1) {
    const pending = pendingRequests(state)[row];
    if (pending) request = pending.id;
    if (request === firstLand || request === firstSea) {
      dispatchRequest(state, request);
      result.dispatched.push(request);
    }
  }
  return result;
}

/**
 * Toggles the kingdom service of a warship (native MilitaryOverseerToggleShipKingdomService). A warship serves only the
 * sea requests; a warship on a request is left alone. The ships are counted again afterwards (recountNaval).
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {string|null} the popup to show, or null
 */
export function toggleShipKingdomService(state, walker) {
  if (!walker || walker.requestEventId >= 0) return null;
  const routes = requestRoutes(state);
  let popup = null;
  if (routes.anySea) {
    walker.kingdomService = walker.kingdomService ? 0 : 1;
  } else {
    popup = routes.anyLand ? ServicePopup.needsLand : ServicePopup.noRequest;
    walker.kingdomService = 0;
  }
  recountNavalTypes(state);
  return popup;
}

/**
 * Sends a warship back to its dock (native MilitaryOverseerReturnShipToDock with NavyShipReturn and
 * UnitWarshipReturnToDock). A warship on a request is left alone.
 * @param {Object} state city state with buildings and grids
 * @param {Object} walker the warship, updated in place
 * @returns {boolean} true when the ship sails back
 */
export function returnShipToDock(state, walker) {
  if (walker.requestEventId >= 0) return false;
  return sailBesideDock(state, walker);
}

/**
 * Whether a warship lies on the water tile beside its home dock (native NavyAdvisorShipIsDocked): its destination is the
 * water tile next to the building. A building without a water tile next to it has no such tile, so the ship counts as
 * not docked (the native test then compares with a tile left over from earlier, which is not reproduced).
 * @param {Object} state city state with buildings and grids
 * @param {Object} walker the warship
 * @returns {boolean} true when the ship is docked beside its building
 */
export function shipIsDockedBeside(state, walker) {
  const building = state.buildings?.[walker.buildingId];
  if (!building) return false;
  const water = waterTileNextTo(state.grids, building.x, building.y, building.size);
  if (!water) return false;
  return walker.destinationX === water.x && walker.destinationY === water.y;
}
