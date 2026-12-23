/**
 * Orders of the unit panels and command windows: the transport ship buttons (native TransportShipButton and
 * TransportShipReturnButton of game/ui/WindowStateActions.c), the warship buttons with the window they leave
 * (UnitWarshipButton and UnitWarshipReturnButton of game/ui/UnitCommandUi.c) and the letter keys of the legion,
 * transport and warship windows (TransportKey, WarshipKey, InfoLegionKey and LegionCommandKey of
 * game/ui/WindowProcedureKeys.c).
 */
import { WalkerState } from "../cityState.js";
import { TransportShipAction, assignDock } from "../warships.js";
import { WarshipOrder, detachCurrentWalkerRoute, hullPercent, isDockedAtBuilding, setWarshipOrder, warshipOrderEnabled } from "../warshipOrders.js";
import { waterTileNextTo } from "../ferryLanding.js";
import { FormationLayout } from "./formationIds.js";
import { SOLDIER_TYPES } from "./soldiers.js";
import {
  LegionOrderButton, LegionSidebarUpdate, commandsLocked, legionOrderButton, legionOrderToggle, legionReturnButton,
} from "./legionOrders.js";
import { LegionCommandMode } from "./legionTarget.js";
import { UnitWindow } from "./shipCommands.js";

/** Order buttons of the transport panel: hold, evade, embark or land, repair at the shipyard and return to the wharf. */
export const TransportOrder = Object.freeze({ hold: 0, evade: 1, carry: 2, repair: 3, dock: 4 });
/** A ship in or on the way to repair takes no order up to this hull percentage. */
const REPAIR_MAX_PERCENT = 15;
const FULL_PERCENT = 100;
/** Ticks and secondary order an evading transport starts with. */
const EVADE_WAIT_TICKS = 75;
const EVADE_SHIP_ORDER = 16;
/** Letter keys of the ship windows and the order each gives. */
const TRANSPORT_KEYS = Object.freeze({
  H: TransportOrder.hold, E: TransportOrder.evade, K: TransportOrder.carry, R: TransportOrder.repair, W: TransportOrder.dock,
});
const WARSHIP_KEYS = Object.freeze({
  H: WarshipOrder.hold, N: WarshipOrder.patrol, A: WarshipOrder.hunt, R: WarshipOrder.repair, W: WarshipOrder.dock,
});

/**
 * Whether a transport sails to a shipyard or lies at one (native RepairAction for a transport).
 * @param {Object} ship transport walker
 * @returns {boolean} true while it repairs or is on its way to repair
 */
export function isTransportRepairing(ship) {
  return ship.actionState === TransportShipAction.sailingToDock || ship.actionState === TransportShipAction.docked;
}

/**
 * Gives an order button to a transport. An order that takes effect leaves its window: the evade and return buttons the
 * city, the others the transport command window, active for the hold, embark and land orders.
 * @param {Object} state city state with walkers, buildings and grids
 * @param {number} id walker id of the ship
 * @param {number} order TransportOrder value
 * @returns {{window: number|null, id: number, active: boolean}|null} the window to show (null window for the city), or
 *   null when the order was refused
 */
export function giveTransportOrder(state, id, order) {
  const ship = state.walkers[id];
  if (!ship || id <= 0) return null;
  // The return button has no lock test, unlike the four others.
  if (order !== TransportOrder.dock && commandsLocked(state)) return null;
  const percent = hullPercent(ship);
  if (isTransportRepairing(ship) && percent <= REPAIR_MAX_PERCENT) return null;
  if (order === TransportOrder.repair && (isTransportRepairing(ship) || percent === FULL_PERCENT)) return null;
  const command = (active) => ({ window: UnitWindow.transport, id, active });
  switch (order) {
    case TransportOrder.hold:
      ship.actionState = TransportShipAction.holdingPosition;
      return command(true);
    case TransportOrder.evade:
      ship.actionState = TransportShipAction.evading;
      ship.waitTicks = EVADE_WAIT_TICKS;
      ship.shipOrder = EVADE_SHIP_ORDER;
      return { window: null, id, active: false };
    case TransportOrder.carry:
      ship.actionState = ship.hasLegionAboard ? TransportShipAction.sailingToLanding : TransportShipAction.sailingToLegion;
      return command(true);
    case TransportOrder.repair:
      assignDock(state, ship, TransportShipAction.sailingToDock);
      return command(false);
    case TransportOrder.dock: {
      if (isDockedAtBuilding(state, ship)) return null;
      const building = state.buildings[ship.buildingId];
      ship.actionState = TransportShipAction.moving;
      ship.sourceX = ship.x;
      ship.sourceY = ship.y;
      const water = building ? waterTileNextTo(state.grids, building.x, building.y, building.size) : null;
      if (water) {
        ship.destinationX = water.x;
        ship.destinationY = water.y;
      }
      detachCurrentWalkerRoute(state);
      return { window: null, id, active: false };
    }
    default:
      return null;
  }
}

/**
 * Gives an order button to a warship. An order that takes effect leaves its window: the hunt and return buttons the
 * city, the others the warship command window, active for the hold and patrol orders.
 * @param {Object} state city state with walkers, buildings and grids
 * @param {number} id walker id of the ship
 * @param {number} order WarshipOrder value
 * @returns {{window: number|null, id: number, active: boolean}|null} the window to show (null window for the city), or
 *   null when the order was refused
 */
export function giveWarshipOrder(state, id, order) {
  const ship = state.walkers[id];
  if (!ship || id <= 0 || ship.state !== WalkerState.Alive || commandsLocked(state) || !warshipOrderEnabled(state, ship, order)) return null;
  setWarshipOrder(state, ship, order);
  const active = order === WarshipOrder.hold || order === WarshipOrder.patrol;
  const city = order === WarshipOrder.hunt || order === WarshipOrder.dock;
  return { window: city ? null : UnitWindow.warship, id, active };
}

/**
 * Order of a ship window key.
 * @param {number} window UnitWindow.transport or UnitWindow.warship
 * @param {string} key pressed key
 * @returns {number|undefined} the order, or undefined when the key gives none
 */
export function shipOrderOfKey(window, key) {
  return (window === UnitWindow.transport ? TRANSPORT_KEYS : WARSHIP_KEYS)[key.toUpperCase()];
}

/**
 * Gives a ship the order of a letter key (native TransportKey and WarshipKey).
 * @param {Object} state city state
 * @param {number} window UnitWindow.transport or UnitWindow.warship
 * @param {number} id walker id of the ship
 * @param {string} key pressed key
 * @returns {{window: number|null, id: number, active: boolean}|null} the window to show, or null when nothing changed
 */
export function shipKey(state, window, id, key) {
  const order = shipOrderOfKey(window, key);
  if (order === undefined) return null;
  return window === UnitWindow.transport ? giveTransportOrder(state, id, order) : giveWarshipOrder(state, id, order);
}

/**
 * Window an order button of a legion leaves (the window the native order writes): the mop-up shows the city, the column
 * the fort command window, a loose line of a moving company keeps the panel and any other order shows the command window.
 * @param {number|null} code LegionSidebarUpdate value of the order, null when it was refused
 * @param {number} formationId formation index of the legion
 * @returns {{city: boolean, legion: {formationId: number, mode: number}|null}|null} the window, or null to keep the panel
 */
export function windowOfLegionOrder(code, formationId) {
  if (code === null || code === LegionSidebarUpdate.moving) return null;
  if (code === LegionSidebarUpdate.mopUp) return { city: true, legion: null };
  const mode = code === LegionSidebarUpdate.column ? LegionCommandMode.fort : LegionCommandMode.target;
  return { city: false, legion: { formationId, mode } };
}

/**
 * Letter key of the legion panel (native InfoLegionKey): T, L, N and M press the order buttons, C the column of
 * charioteers that do not move, R turns the line and F sends the legion to its fort.
 * @param {Object} state city state with formations
 * @param {number} formationId formation index of the legion
 * @param {string} key pressed key
 * @returns {{changed: boolean, next: ReturnType<typeof windowOfLegionOrder>}} whether the panel is drawn again, and the
 *   window to show instead of it
 */
export function legionPanelKey(state, formationId, key) {
  const legion = state.formations[formationId];
  const press = (button) => {
    const code = legionOrderButton(state, formationId, button);
    return { changed: code !== null, next: windowOfLegionOrder(code, formationId) };
  };
  const chariots = legion?.walkerType === SOLDIER_TYPES.charioteer;
  const none = { changed: false, next: null };
  if (!legion) return none;
  switch (key.toUpperCase()) {
    case "T": return press(LegionOrderButton.tightLine);
    case "L": return chariots ? none : press(LegionOrderButton.looseLine);
    case "N": return press(LegionOrderButton.charge);
    case "M": {
      const result = press(LegionOrderButton.mopUp);
      // A legion that mops up already leaves the panel even when the order is refused.
      return legion.layout === FormationLayout.MopUp ? { changed: true, next: { city: true, legion: null } } : result;
    }
    case "C": return chariots && legion.moveOrderActive === 0 ? press(LegionOrderButton.looseLine) : none;
    case "R": return { changed: legionOrderToggle(state, formationId), next: null };
    case "F": {
      const sent = legionReturnButton(state, formationId);
      return { changed: sent, next: sent ? { city: true, legion: null } : null };
    }
    default: return none;
  }
}

/**
 * Letter key of the legion command windows (native LegionCommandKey, after the fort variant returned to the legion
 * window): T, L, N and M write the layout at once, also while the game is paused; R turns the line and repeats the order, F
 * sends the legion to its fort and C gives charioteers that do not move the fort window.
 * @param {Object} state city state with formations
 * @param {number} formationId formation index of the legion
 * @param {string} key pressed key
 * @returns {{formationId: number, mode: number}|null} the command window to show, or null for the city
 */
export function legionCommandKey(state, formationId, key) {
  const command = { formationId, mode: LegionCommandMode.target };
  const legion = state.formations[formationId];
  if (!legion) return command;
  const chariots = legion.walkerType === SOLDIER_TYPES.charioteer;
  const turned = legion.layoutToggled !== 0;
  switch (key.toUpperCase()) {
    case "T":
      legion.layout = turned ? FormationLayout.TightLineTurned : FormationLayout.TightLine;
      return command;
    case "L":
      if (!chariots) legion.layout = turned ? FormationLayout.LooseLineTurned : FormationLayout.LooseLine;
      return command;
    case "N":
      legion.layout = FormationLayout.Charge;
      return command;
    case "M":
      legion.previousLayout = legion.layout;
      legion.layout = FormationLayout.MopUp;
      return command;
    case "R":
      legionOrderToggle(state, formationId, { repeatOrder: true });
      return command;
    case "F":
      return legionReturnButton(state, formationId) ? null : command;
    case "C":
      return chariots && legion.moveOrderActive === 0 ? { formationId, mode: LegionCommandMode.fort } : command;
    default:
      return command;
  }
}
