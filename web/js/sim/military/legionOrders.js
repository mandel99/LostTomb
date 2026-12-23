/**
 * Layout orders of a player legion (native LegionOrderButtonBorrowed, game/military/LegionOrders.c, bound by
 * UnitLegionOrderButton in game/ui/UnitCommandUi.c): the five order buttons of the legion window pick the tight line,
 * the loose line (the column for charioteers), the charge or the mop-up layout. A charging chariot company first stops
 * its chariots, and the order toggle flips between the straight and the turned layout.
 *
 * The native fields are shared with other records: the order mode is monthsLowMorale, the disabled flag is
 * monthsVeryLowMorale, the sub kind is enemyType, the alternate-order flag is layoutToggled, the task is targetFormationId
 * and the availability is requestEventId (a legion with a pending request ignores orders). The walker fields are the
 * walker's alternativeLocationIndex (native state byte), animationFrame, x, y, actionState, marchTilesMoved, marchLastX
 * and marchLastY.
 */
import { FormationLayout } from "./formationIds.js";
import { SOLDIER_TYPES, SoldierAction } from "./soldiers.js";
import { applyFormationMorale } from "./combat.js";
import { legionToStandard } from "../legionRoute.js";

/** Order button parameters of the legion window (the native buttonParameter). */
export const LegionOrderButton = Object.freeze({ tightLine: 0, looseLine: 1, charge: 2, mopUp: 3 });
/** Native walker action while dying (WalkerActionDying) and the action a halted chariot takes (SoldierActionDeployed). */
const WALKER_ACTION_DYING = 4;
/** Morale a charioteer company gains when its charge is stopped by an order. */
const CHARGE_STOP_MORALE = 10;
/** Native task value that clears a legion's task (all bits set). */
const NO_TASK = -1;
/** Sidebar refresh codes the order button leaves for the host (native sidebarUpdateCode values). */
export const LegionSidebarUpdate = Object.freeze({ mopUp: 1, column: 73, moving: 9, other: 30 });

/**
 * Stops the chariots of a charging company before an order takes effect (the first part of LegionOrderButtonBorrowed and
 * LegionReturnButtonNative): every living chariot halts on its tile and takes the deployed action; with the low-morale mode set
 * the company's morale rises first. Does nothing unless the first chariot charges and the order is not the loose-line one.
 * @param {Object} state city state with formations, walkers and currentWalkerId
 * @param {number} formationId formation index
 * @param {number} button order button parameter
 * @returns {void}
 */
export function stopChargingChariots(state, formationId, button) {
  const formation = state.formations[formationId];
  const first = state.walkers[formation.memberIds[0]];
  if (formation.walkerType !== SOLDIER_TYPES.charioteer || first?.actionState !== SoldierAction.charging || button === LegionOrderButton.looseLine) return;
  const selected = state.currentWalkerId ?? 0;
  for (const id of formation.memberIds) {
    if (id === 0) break;
    const walker = state.walkers[id];
    if (walker.actionState === WALKER_ACTION_DYING || formation.monthsVeryLowMorale !== 0 || formation.monthsLowMorale > 1) continue;
    if (formation.monthsLowMorale === 1 && formationId !== 0) applyFormationMorale(formation, CHARGE_STOP_MORALE);
    walker.alternativeLocationIndex = 0;
    walker.marchTilesMoved = 0;
    walker.marchLastX = walker.x;
    walker.marchLastY = walker.y;
    walker.actionState = SoldierAction.deployed;
    if (state.walkers[selected]) state.walkers[selected].animationFrame = 0;
  }
}

/**
 * Whether the legion commands are locked (native commandLocked, the gamePaused cell of the city keys): a paused game
 * takes no orders. state.commandLocked, when set, stands in for it.
 * @param {{commandLocked?: number, gamePaused?: boolean}} state city state
 * @returns {boolean} true while the game is paused
 */
export function commandsLocked(state) {
  return (state.commandLocked ?? (state.gamePaused ? 1 : 0)) !== 0;
}

/**
 * Runs one order button of a legion (native LegionOrderButtonBorrowed). Does nothing for a legion with a pending request or
 * while commands are locked.
 * @param {{formations: Object[], walkers: Object[], currentWalkerId?: number, commandLocked?: number}} state city state
 * @param {number} formationId formation index of the legion
 * @param {number} button order button parameter (LegionOrderButton)
 * @returns {number|null} the sidebar update code the order leaves for the host, or null when nothing changed
 */
export function legionOrderButton(state, formationId, button) {
  const formation = state.formations[formationId];
  if (!formation || formation.requestEventId >= 0 || commandsLocked(state)) return null;
  const mode = button;
  if (mode === LegionOrderButton.mopUp && formation.layout !== FormationLayout.MopUp) {
    formation.previousLayout = formation.layout;
  }
  stopChargingChariots(state, formationId, button);
  const turned = formation.layoutToggled !== 0;
  if (mode === LegionOrderButton.tightLine) {
    formation.layout = turned ? FormationLayout.TightLineTurned : FormationLayout.TightLine;
  } else if (mode === LegionOrderButton.looseLine) {
    if (formation.walkerType === SOLDIER_TYPES.charioteer) {
      if (formation.moveOrderActive === 0) {
        if (formation.layout !== FormationLayout.Column) formation.resumeLayout = formation.layout;
        formation.layout = FormationLayout.Column;
      }
    } else {
      formation.layout = turned ? FormationLayout.LooseLineTurned : FormationLayout.LooseLine;
    }
  } else if (mode === LegionOrderButton.charge) {
    formation.layout = FormationLayout.Charge;
  } else if (mode === LegionOrderButton.mopUp) {
    formation.layout = FormationLayout.MopUp;
  }
  state.activeFormationId = formationId;
  formation.targetFormationId = NO_TASK;
  if (formation.layout === FormationLayout.MopUp) return LegionSidebarUpdate.mopUp;
  if (formation.layout === FormationLayout.Column) return LegionSidebarUpdate.column;
  if (formation.moveOrderActive !== 0 && button === LegionOrderButton.looseLine) return LegionSidebarUpdate.moving;
  return LegionSidebarUpdate.other;
}

/**
 * The to-standard button of the legion window (native LegionReturnButtonNative): a charging chariot company is first stopped
 * like an order does, then the legion goes back to its standard. Does nothing for a legion with a pending request, one that is
 * already at its fort, or while commands are locked.
 * @param {Object} state city state with formations, walkers and grids
 * @param {number} formationId formation index of the legion
 * @returns {boolean} true when the order was given
 */
export function legionReturnButton(state, formationId) {
  const formation = state.formations[formationId];
  if (!formation || formation.requestEventId >= 0 || formation.isAtFort === 1 || commandsLocked(state)) return false;
  stopChargingChariots(state, formationId, LegionOrderButton.tightLine);
  legionToStandard(state, formationId);
  return true;
}

/**
 * Order button that stands for the current layout of a legion (the layout switches of UnitLegionExit and RightClick):
 * the lines and the charge have one, any other layout keeps the button pressed last.
 * @param {number} layout formation layout
 * @param {number|null} lastButton order button pressed last, or null when none was
 * @returns {number|null} the order button, or null when there is none to repeat
 */
export function orderButtonOfLayout(layout, lastButton = null) {
  if (layout === FormationLayout.TightLine || layout === FormationLayout.TightLineTurned) return LegionOrderButton.tightLine;
  if (layout === FormationLayout.LooseLine || layout === FormationLayout.LooseLineTurned) return LegionOrderButton.looseLine;
  if (layout === FormationLayout.Charge) return LegionOrderButton.charge;
  return lastButton;
}

/**
 * Turns the line of a legion by a quarter (LegionOrderToggle): only the turned flag changes; the layout follows with the
 * next order, or at once from the command window (repeatOrder).
 * @param {Object} state city state with formations
 * @param {number} formationId legion record index
 * @param {{repeatOrder?: boolean, lastButton?: number|null}} [options] repeat the order of the current layout at once
 * @returns {boolean} whether the flag changed (a paused game or a missing legion changes nothing)
 */
export function legionOrderToggle(state, formationId, { repeatOrder = false, lastButton = null } = {}) {
  const formation = state.formations[formationId];
  if (!formation || commandsLocked(state)) return false;
  formation.layoutToggled = formation.layoutToggled === 0 ? 1 : 0;
  if (repeatOrder) repeatLegionOrder(state, formationId, lastButton);
  return true;
}

/**
 * Gives a legion the order of its current layout again, so a turned line takes effect (UnitLegionExit).
 * @param {Object} state city state with formations
 * @param {number} formationId legion record index
 * @param {number|null} [lastButton] order button pressed last, used by the layouts without a button of their own
 */
export function repeatLegionOrder(state, formationId, lastButton = null) {
  const formation = state.formations[formationId];
  if (!formation) return;
  const button = orderButtonOfLayout(formation.layout, lastButton);
  if (button !== null) legionOrderButton(state, formationId, button);
}
