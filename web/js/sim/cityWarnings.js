/**
 * City warning strip of the web port (native CityWarningPost, game/runtime/CityWarning.c). A post takes the first free
 * of five warning slots and records which text of the game text groups it shows; the text itself is resolved by the
 * screen that draws the strip. Original owner: game/runtime/CityWarning.c, with the message ids of
 * game/ui/WarningIds.h.
 *
 * The state lives on state.cityWarnings (five slots, created on first use) and state.warningRedraw (native redraw
 * flag). The native gates are three cells (CityWarningContext in game/platform/WindowsCityMessages.c): the warnings
 * setting (host settings.warnings, 1 by default in game/runtime/SettingsLoad.c), the current window id byte (a warning
 * posts only when it is not the front menu id 0; the city window id is 1) and the editor flag. They are read from
 * state.warningGate; without it the gate is built from state.hostSettings.warnings, state.currentWindowId and
 * state.editorActive, with the native defaults (settings 1, city window, editor off). The text width and box of the
 * native record are drawing concerns of ui/city/warningStrip.js; the record keeps the time it was posted
 * (state.hostClock.milliseconds, 0 without a clock).
 */

/** Number of warning slots of the city strip (native loop over five records). */
export const CITY_WARNING_SLOTS = 5;
/** Warning message that shows the orientation text (native CityWarningPost message 1). */
export const WARNING_ORIENTATION = 1;
/** Warning message of an advisor the scenario does not allow (native WarningNotAvailableInAssignment, WarningIds.h). */
export const WARNING_NOT_AVAILABLE = 13;
/** Warning message that is suppressed while the editor is active (native CityWarningPost message 2). */
export const WARNING_EDITOR_SUPPRESSED = 2;
/** Warning message of a full building record table (native WarningDataLimitReachedSeeReadme, WarningIds.h). */
export const WARNING_DATA_LIMIT = 65;
/** Text group of the orientation warning (native TextSelect group 17). */
export const TEXT_GROUP_ORIENTATION = 17;
/** Text group of the numbered warnings (native TextSelect group 19, line message minus 2). */
export const TEXT_GROUP_WARNINGS = 19;
/** Window id of the city view (game/ui/WindowIds.h WindowCity); the front menu id is 0 and blocks warnings. */
export const WINDOW_CITY = 1;
/** Default of the warnings setting (game/runtime/SettingsLoad.c: warnings = 1). */
export const DEFAULT_WARNINGS_SETTING = 1;

/**
 * Builds the three gate cells of CityWarningPost for a state.
 * @param {Object} state city state; warningGate overrides everything
 * @returns {{enabled: number, constructionEnabled: number, editorActive: number}} the gate values
 */
export function warningGateOf(state) {
  if (state.warningGate) return state.warningGate;
  return {
    enabled: state.hostSettings?.warnings ?? DEFAULT_WARNINGS_SETTING,
    constructionEnabled: (state.currentWindowId ?? WINDOW_CITY) !== 0 ? 1 : 0,
    editorActive: state.editorActive ?? 0,
  };
}

/**
 * Returns the warning slots of the state, creating the five empty records on first use.
 * @param {Object} state city state
 * @returns {Array<{inUse: number, warningId: number, slotState: number, textGroup: number, textIndex: number, time: number}>}
 *   the slots of the strip
 */
export function cityWarningSlots(state) {
  if (!state.cityWarnings) {
    state.cityWarnings = Array.from({ length: CITY_WARNING_SLOTS }, () => ({
      inUse: 0, warningId: 0, slotState: 0, textGroup: 0, textIndex: 0, time: 0,
    }));
  }
  return state.cityWarnings;
}

/**
 * Frees all warning slots (native CityWarningClearAll).
 * @param {Object} state city state
 * @returns {void}
 */
export function clearCityWarnings(state) {
  for (const slot of state.cityWarnings ?? []) {
    slot.inUse = 0;
    slot.slotState = 0;
  }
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
  const gate = warningGateOf(state);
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
  slot.time = state.hostClock?.milliseconds?.() ?? 0;
  return true;
}
