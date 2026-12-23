/**
 * Player commands of the warships (native UnitWarshipButton, UnitWarshipReturnButton, UnitWarshipReturnToDock and
 * MilitaryOverseerToggleShipKingdomService) and the sea-request routes that gate the kingdom service. The kingdom
 * service flag (walker.kingdomService) is read by legionRequests.js when a sea request is dispatched.
 */
import { WalkerState } from "./cityState.js";
import { WarshipAction, assignDock } from "./warships.js";
import { detachShipRoute } from "./shipRouting.js";
import { waterTileNextTo } from "./ferryLanding.js";
import { detachRouteSlot } from "./walkerRouteSlots.js";
import { RequestItem, isPendingRequest } from "./requests.js";

/** Order buttons of the warship panel: hold, patrol, hunt, repair at the dock (mode 3) and return to dock (mode 4). */
export const WarshipOrder = Object.freeze({ hold: 0, patrol: 1, hunt: 2, repair: 3, dock: 4 });

/** Popups of the kingdom service toggle (MilitaryOverseerPopup codes, as names). */
export const ServicePopup = Object.freeze({ needsShip: "requestNeedsShip", needsLand: "requestNeedsLand", noRequest: "noRequest" });
/** Highest route index the military request scan reads (native loops run over routes 0..49). */
const MILITARY_ROUTE_LIMIT = 50;

/** Hull percent at or below which a ship at the dock or returning is not commanded (native 15 check). */
const REPAIR_MAX_PERCENT = 15;
/** Full hull percent: a ship at full hull cannot be sent to repair (native percentage 100 check). */
const FULL_PERCENT = 100;
/** Percent scale of the hull. */
const PERCENT = 100;
/** Secondary orders of a warship (the shipOrder field: patrol 22, hunt 16). */
const SHIP_ORDER_PATROL = 22;
const SHIP_ORDER_HUNT = 16;

/**
 * Hull percent of a walker (native ScaleValueToPercent). A walker without a maximum has no percent.
 * @param {Object} walker the ship
 * @returns {number} hit points in percent of the maximum, 0 without a maximum
 */
export function hullPercent(walker) {
  const maximum = walker.maximumHitPoints ?? 0;
  return maximum > 0 ? Math.trunc(((walker.hitPoints ?? 0) * PERCENT) / maximum) : 0;
}

/**
 * Whether a ship is returning to its dock or lies at it (native RepairAction for a warship).
 * @param {Object} walker the ship
 * @returns {boolean} true while the ship repairs or is on its way to repair
 */
export function isRepairing(walker) {
  return walker.actionState === WarshipAction.returningToDock || walker.actionState === WarshipAction.docked;
}

/**
 * Whether a ship lies at the dock building it belongs to (native ShipIsDocked).
 * @param {Object} state city state with buildings
 * @param {Object} walker the ship
 * @returns {boolean} true when the building's boat is this ship
 */
export function isDockedAtBuilding(state, walker) {
  return (walker.buildingId ?? 0) !== 0 && state.buildings?.[walker.buildingId]?.boatWalkerId === walker.id;
}

/**
 * Whether a ship is on a request of the kingdom (native RequestId >= 0 check of the warship commands).
 * @param {Object} walker the ship
 * @returns {boolean} true while the ship serves a request
 */
function onRequest(walker) {
  return (walker.requestEventId ?? -1) >= 0;
}

/**
 * Whether an order button of the warship panel can be used (native UnitWarshipButton gating and the greyed buttons of
 * UnitPanelDrawWarship).
 * @param {Object} state city state with buildings
 * @param {Object} walker the ship
 * @param {number} order a WarshipOrder value
 * @returns {boolean} true when the command is allowed
 */
export function warshipOrderEnabled(state, walker, order) {
  if (onRequest(walker)) return false;
  const percent = hullPercent(walker);
  if (isRepairing(walker) && percent <= REPAIR_MAX_PERCENT) return false;
  if (order === WarshipOrder.repair) return !isRepairing(walker) && percent !== FULL_PERCENT;
  if (order === WarshipOrder.dock) return !isDockedAtBuilding(state, walker);
  return order === WarshipOrder.hold || order === WarshipOrder.patrol || order === WarshipOrder.hunt;
}

/**
 * Drops the route of the walker that currentWalkerId names, as the return orders of the ships do (native
 * WalkerDetachSlotLink of the current walker, not of the ordered ship). Between two ticks no walker is current.
 * @param {Object} state city state with walkers and currentWalkerId
 * @returns {void}
 */
export function detachCurrentWalkerRoute(state) {
  const walker = state.walkers?.[state.currentWalkerId ?? 0];
  if (!walker) return;
  detachRouteSlot(state, walker);
  detachShipRoute(walker);
}

/**
 * Sails a ship to the water tile beside its dock building (native UnitWarshipReturnToDock): the ship sails, the route of
 * the current walker is dropped and the ship's destination is the water tile next to the building.
 * @param {Object} state city state with grids, buildings
 * @param {Object} walker the ship, updated in place
 * @returns {boolean} true when the ship sails to the water tile
 */
export function sailBesideDock(state, walker) {
  const building = state.buildings?.[walker.buildingId];
  if (!building) return false;
  const water = waterTileNextTo(state.grids, building.x, building.y, building.size);
  if (!water) return false;
  walker.actionState = WarshipAction.sailing;
  walker.sourceX = walker.x;
  walker.sourceY = walker.y;
  walker.destinationX = water.x;
  walker.destinationY = water.y;
  detachCurrentWalkerRoute(state);
  return true;
}

/**
 * Applies an order button to a warship (native UnitWarshipButton and UnitWarshipReturnButton). Hold, patrol and hunt set
 * the action and the secondary order; repair assigns a dock (UnitAssignDock); the dock button sails beside the building.
 * @param {Object} state city state
 * @param {Object} walker the ship, updated in place
 * @param {number} order a WarshipOrder value
 * @returns {boolean} true when the order was applied
 */
export function setWarshipOrder(state, walker, order) {
  if (walker.state !== WalkerState.Alive || !warshipOrderEnabled(state, walker, order)) return false;
  if (order === WarshipOrder.hold) {
    walker.actionState = WarshipAction.holdingPosition;
    return true;
  }
  if (order === WarshipOrder.patrol) {
    walker.actionState = WarshipAction.patrolling;
    walker.shipOrder = SHIP_ORDER_PATROL;
    return true;
  }
  if (order === WarshipOrder.hunt) {
    walker.actionState = WarshipAction.hunting;
    walker.shipOrder = SHIP_ORDER_HUNT;
    return true;
  }
  if (order === WarshipOrder.repair) {
    assignDock(state, walker, WarshipAction.returningToDock);
    return walker.actionState === WarshipAction.returningToDock;
  }
  return sailBesideDock(state, walker);
}

/**
 * Scans the pending troop requests of the kingdom (native MilitaryRequestsScan): the first request by land and by sea
 * with the counts of each kind. A request whose route is outside 0..49 is skipped; a sea request is one whose route the
 * event hooks report as a sea route.
 * @param {Object} state city state with scenarioEvents and eventHooks
 * @returns {{firstLand: number, firstSea: number, landCount: number, seaCount: number}} the scan, ids -1 when none
 */
export function militaryRequestScan(state) {
  const scan = { firstLand: -1, firstSea: -1, landCount: 0, seaCount: 0 };
  for (const event of state.scenarioEvents ?? []) {
    if (!isPendingRequest(event) || event.itemRuntimeValue !== RequestItem.troops) continue;
    const route = event.routeRuntimeValue;
    if (route < 0 || route >= MILITARY_ROUTE_LIMIT) continue;
    if (state.eventHooks?.isSeaRoute?.(state, route) === true) {
      if (scan.firstSea < 0) scan.firstSea = event.id;
      scan.seaCount += 1;
    } else {
      if (scan.firstLand < 0) scan.firstLand = event.id;
      scan.landCount += 1;
    }
  }
  return scan;
}

/**
 * Whether the requests of the kingdom include a pending troop request by land or by sea (native RequestsPresent).
 * @param {Object} state city state with scenarioEvents and eventHooks
 * @returns {{anyLand: boolean, anySea: boolean}} the request kinds present
 */
export function requestRoutes(state) {
  const scan = militaryRequestScan(state);
  return { anyLand: scan.landCount > 0, anySea: scan.seaCount > 0 };
}

/**
 * Toggles the kingdom service of a warship (native MilitaryOverseerToggleShipKingdomService): with a pending sea request
 * the ship's flag flips; without one the flag is cleared and a popup says why.
 * @param {Object} state city state
 * @param {Object} walker the ship, updated in place
 * @returns {string|null} the popup to show, or null when the flag was set or ended without a popup
 */
export function toggleWarshipKingdomService(state, walker) {
  if (onRequest(walker) || walker.state !== WalkerState.Alive) return null;
  const routes = requestRoutes(state);
  if (routes.anySea) {
    walker.kingdomService = walker.kingdomService ? 0 : 1;
    return null;
  }
  walker.kingdomService = 0;
  return routes.anyLand ? ServicePopup.needsLand : ServicePopup.noRequest;
}
