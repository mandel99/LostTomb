/**
 * City warning strip of the web port (native CityWarningPost, game/runtime/CityWarning.c). A post takes the first free
 * of five warning slots and records which text of the game text groups it shows; the text itself is resolved by the
 * screen that draws the strip. Original owner: game/runtime/CityWarning.c, with the message ids of
 * game/ui/WarningIds.h.
 *
 * The state lives on state.cityWarnings (five slots, created on first use) and state.warningRedraw (native redraw
 * flag). The native gates (enabled, construction enabled, editor active) are read from state.warningGate; a state
 * without it uses DEFAULT_WARNING_GATE, the native gate values of a new game. The text width and box of the native
 * record are drawing concerns and are not stored.
 */

/** Number of warning slots of the city strip (native loop over five records). */
export const CITY_WARNING_SLOTS = 5;
/** Warning message that shows the orientation text (native CityWarningPost message 1). */
export const WARNING_ORIENTATION = 1;
/** Warning message that is suppressed while the editor is active (native CityWarningPost message 2). */
export const WARNING_EDITOR_SUPPRESSED = 2;
/** Warning message of a full building record table (native WarningDataLimitReachedSeeReadme, WarningIds.h). */
export const WARNING_DATA_LIMIT = 65;
/** Text group of the orientation warning (native TextSelect group 17). */
export const TEXT_GROUP_ORIENTATION = 17;
/** Text group of the numbered warnings (native TextSelect group 19, line message minus 2). */
export const TEXT_GROUP_WARNINGS = 19;
/** Gate values of a state without warningGate: warnings enabled, construction enabled, editor inactive. */
export const DEFAULT_WARNING_GATE = Object.freeze({ enabled: 1, constructionEnabled: 1, editorActive: 0 });

/**
 * Returns the warning slots of the state, creating the five empty records on first use.
 * @param {Object} state city state
 * @returns {Array<{inUse: number, warningId: number, slotState: number, textGroup: number, textIndex: number}>}
 *   the slots of the strip
 */
export function cityWarningSlots(state) {
  if (!state.cityWarnings) {
    state.cityWarnings = Array.from({ length: CITY_WARNING_SLOTS }, () => ({
      inUse: 0, warningId: 0, slotState: 0, textGroup: 0, textIndex: 0,
    }));
  }
  return state.cityWarnings;
}

/**
 * Posts a city warning (native CityWarningPost). Nothing is posted when the warnings are disabled, when the message
 * is WARNING_EDITOR_SUPPRESSED while the editor is active, or when construction warnings are disabled. Otherwise the
 * first free slot takes the message, its text is recorded (orientation group for WARNING_ORIENTATION, else the
 * numbered group at the message minus 2) and the redraw flag is raised. A full strip drops the message.
 * @param {Object} state city state
 * @param {number} message warning message id (WarningIds.h)
 * @param {number} orientation current orientation, the text index of the orientation warning
 * @returns {boolean} true when the warning was posted
 */
export function postCityWarning(state, message, orientation = 0) {
  const gate = state.warningGate ?? DEFAULT_WARNING_GATE;
  if (!gate.enabled || (message === WARNING_EDITOR_SUPPRESSED && gate.editorActive === 1) || !gate.constructionEnabled) {
    return false;
  }
  const slots = cityWarningSlots(state);
  const slot = slots.find((record) => record.inUse === 0);
  if (!slot) return false;
  slot.slotState = 0;
  slot.inUse = 1;
  if (message === WARNING_ORIENTATION) {
    slot.textGroup = TEXT_GROUP_ORIENTATION;
    slot.textIndex = orientation;
  } else {
    slot.textGroup = TEXT_GROUP_WARNINGS;
    slot.textIndex = message - 2;
  }
  state.warningRedraw = 1;
  slot.warningId = message;
  return true;
}
