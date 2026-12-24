/**
 * Windows in which the simulation runs. Native owner: tickWindowSuppression in game/platform/WindowsMissionRuntime.c, the
 * table of the tick gate (GameTickGatePoll); the names and ids are those of game/ui/WindowIds.h.
 */

/** Ids of the windows the tick table lets run; the table holds the ticks in every other window. */
export const TickWindow = Object.freeze({
  City: 1,
  CitySidebarSlide: 2,
  CityBuildMenu: 6,
  CityOverlayMenu: 8,
  /** Like the city view and the tooltip window, but the gate refuses both without a switch that is always off. */
  CityAlternate: 18,
  /** An id without a name: nothing opens it. */
  Unused: 29,
  LegionCommand: 30,
  TransportCommand: 31,
  WarshipCommand: 32,
  Tooltip: 35,
  EditorEventList: 39,
  /** Drawn as the selection list; nothing opens it. */
  SelectListAlt: 72,
  FortLegionCommand: 73,
  GameOptions: 86,
  /** An id past the last window. */
  PastLast: 87,
});
/** Windows of the city that hold the ticks and that the hailstorm tells apart: the top menu, the message dialog and any other. */
export const HeldWindow = Object.freeze({ CityTopMenu: 3, MessageDialog: 5, Popup: 63 });
/** Entries of the tick table. */
export const TICK_WINDOW_COUNT = 89;
const RUNNING = new Set(Object.values(TickWindow));
/** Windows the gate refuses although their table entry lets them run. */
const REFUSED = new Set([TickWindow.CityAlternate, TickWindow.Tooltip]);

/** Class of the game options window. */
export const GAME_OPTIONS_CLASS = "game-options-window";
/** Class of the event list window of the editor. */
export const EDITOR_EVENT_LIST_CLASS = "editor-event-list";
/** Dialogs whose window lets the city run, by their class. Every other dialog is a window that holds the ticks. */
const DIALOG_WINDOWS = Object.freeze({
  [GAME_OPTIONS_CLASS]: TickWindow.GameOptions, [EDITOR_EVENT_LIST_CLASS]: TickWindow.EditorEventList,
});

/**
 * The native id of the window in front of the city (native currentWindowId). The dialogs that nothing tells apart answer as
 * the popup window.
 * @param {{menuOpen: boolean, legion: {fort: boolean}|null, ship: {transport: boolean}|null}} city open top menu and the
 *   command under way
 * @param {{querySelectorAll: Function, querySelector: (selector: string) => Object|null}} [root] document to look in
 * @returns {number} a TickWindow or HeldWindow value
 */
export function cityWindowId({ menuOpen, legion, ship }, root = document) {
  const front = Array.from(root.querySelectorAll("dialog[open]")).at(-1);
  if (front !== undefined) {
    if (front.classList.contains(GAME_OPTIONS_CLASS)) return TickWindow.GameOptions;
    return front.querySelector?.(".message-dialog") ? HeldWindow.MessageDialog : HeldWindow.Popup;
  }
  if (root.querySelector(".city-build-popup")) return TickWindow.CityBuildMenu;
  if (root.querySelector(".city-overlay-menu")) return TickWindow.CityOverlayMenu;
  if (menuOpen) return HeldWindow.CityTopMenu;
  if (legion) return legion.fort ? TickWindow.FortLegionCommand : TickWindow.LegionCommand;
  if (ship) return ship.transport ? TickWindow.TransportCommand : TickWindow.WarshipCommand;
  return root.querySelector(".city-slide-fill:not([hidden])") ? TickWindow.CitySidebarSlide : TickWindow.City;
}

/**
 * Whether the tick table suppresses the ticks of a window.
 * @param {number} windowId native window id
 * @returns {boolean} true when the simulation stands still in that window
 */
export function tickSuppressed(windowId) {
  return !RUNNING.has(windowId);
}

/**
 * Whether the tick gate lets the simulation run in a window.
 * @param {number} windowId native window id
 * @returns {boolean} true when the ticks run
 */
export function windowTicks(windowId) {
  return !tickSuppressed(windowId) && !REFUSED.has(windowId);
}

/**
 * Whether the open dialog in front holds the city ticks. The build menu, the overlay menu, the sidebar slide and the unit
 * command windows are no dialogs and let the ticks run; the top menu holds them (cityScreen.js asks the chrome for it).
 * @param {{querySelectorAll: (selector: string) => ArrayLike<{classList: {contains: (name: string) => boolean}}>}} [root]
 *   document to look in
 * @returns {boolean} true while the ticks are held
 */
export function windowHoldsTicks(root = document) {
  const front = Array.from(root.querySelectorAll("dialog[open]")).at(-1);
  if (front === undefined) return !windowTicks(TickWindow.City);
  const name = Object.keys(DIALOG_WINDOWS).find((className) => front.classList.contains(className));
  return name === undefined || !windowTicks(DIALOG_WINDOWS[name]);
}
