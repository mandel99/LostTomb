/**
 * Display modes (F7, F8 and F9 and the display options window) and the window that confirms a larger mode.
 *
 * Original owners: game/ui/WindowProcedureKeys.c (the keys), game/ui/SettingsActions.c (SettingsPostDisplayMode),
 * game/ui/DisplayConfirmation.c, game/platform/WindowsDisplayMode.c and WindowsStartupHostDrawDisplayConfirmation.
 *
 * The original changes the resolution of the screen. The page keeps the browser window and scales the mode's
 * screen (640 x 480, 800 x 600 or 1024 x 768) to it, so a mode sets the size of the city interface and how much map is seen.
 *
 * A touch device starts in the mode of its own screen (touchDisplayMode): a phone takes the smallest screen, on which the
 * top bar and the sidebar fill the whole height.
 */
import { el, place } from "./dom.js";
import { openModal } from "./dialogs.js";
import { setCityScreenSize } from "./uiTextures.js";
import { isTouchDevice } from "../platform/phoneMode.js";
import { clearCityWarnings } from "../sim/cityWarnings.js";
import { saveSettings } from "../core/settings.js";

/** Display modes (DisplayModeIds.h) and their screens. */
export const DisplayMode = Object.freeze({ small: 1, medium: 2, large: 3 });
const SCREENS = Object.freeze({ 1: [640, 480], 2: [800, 600], 3: [1024, 768] });
/** Attribute of a window that keeps the display mode. */
export const FIXED_MODE_ATTRIBUTE = "data-fixed-display-mode";
/** Time without an answer after which the small mode returns. */
const CONFIRMATION_TIMEOUT_MS = 10000;
/** Confirmation window: its panel, the wrapped question and the OK button in the 640 x 480 area. */
const PANEL = Object.freeze({ x: 80, y: 64, width: 480, height: 160 });
const QUESTION = Object.freeze({ group: 146, entry: 0, x: 112, y: 94, width: 416 });
const OK_BUTTON = Object.freeze({ group: 18, entry: 3, x: 240, y: 176, width: 160, height: 32, textY: 187 });
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;

/**
 * Display mode of the settings; settings without one use the large screen the interface is laid out for.
 * @param {{displayMode?: number}|null|undefined} settings game settings
 * @returns {number} a DisplayMode value
 */
export function displayModeOf(settings) {
  return SCREENS[settings?.displayMode] ? settings.displayMode : DisplayMode.large;
}

/**
 * Lays the city interface out for the display mode of the settings.
 * @param {{displayMode?: number}|null|undefined} settings game settings
 * @returns {void}
 */
export function applyDisplayMode(settings) {
  setCityScreenSize(...SCREENS[displayModeOf(settings)]);
}

/**
 * Display mode a touch device starts in: the largest mode whose screen fits the screen of the device, held in landscape,
 * without shrinking. Where none fits, as on a phone, it is the smallest mode: its sidebar is as high as its screen, so the
 * top bar and the sidebar fill the height of the device.
 * @param {{width: number, height: number}} deviceScreen screen of the device in CSS pixels, in either orientation
 * @returns {number} a DisplayMode value
 */
export function touchDisplayMode(deviceScreen) {
  const long = Math.max(deviceScreen.width, deviceScreen.height);
  const short = Math.min(deviceScreen.width, deviceScreen.height);
  for (const mode of [DisplayMode.large, DisplayMode.medium]) {
    const [width, height] = SCREENS[mode];
    if (long >= width && short >= height) return mode;
  }
  return DisplayMode.small;
}

/**
 * Lays the city interface out at the start of the game. A touch device takes the mode of its own screen in place of the
 * stored one, which was chosen for the screen of a computer; the display options still change it afterwards.
 * @param {{displayMode?: number, displayModeStart?: number}|null|undefined} settings game settings, updated in place
 * @returns {void}
 */
export function applyStartDisplayMode(settings) {
  if (settings && globalThis.screen && isTouchDevice()) {
    settings.displayMode = touchDisplayMode(globalThis.screen);
    settings.displayModeStart = settings.displayMode;
  }
  applyDisplayMode(settings);
}

/**
 * Whether a mode has to be confirmed (native DisplayConfirmationOpen): only a mode above the confirmed one.
 * @param {number} mode new display mode
 * @param {number} confirmed last confirmed display mode
 * @returns {boolean} true when the confirmation opens
 */
export function needsConfirmation(mode, confirmed) {
  return mode > confirmed && mode > DisplayMode.small;
}

/**
 * Switches the display mode and asks to keep a larger one; without an answer the small mode returns.
 * @param {Object} context game context with the settings, texts and game folder
 * @param {number} mode a DisplayMode value
 * @returns {Promise<void>} resolves when the mode is settled
 */
export async function switchDisplayMode(context, mode) {
  const { settings } = context;
  if (!settings) return;
  const confirmed = SCREENS[settings.displayModeStart] ? settings.displayModeStart : displayModeOf(settings);
  settings.displayMode = mode;
  settings.displayModeStart = confirmed;
  applyDisplayMode(settings);
  // The warnings of the city are cleared with the old screen.
  if (context.cityState) clearCityWarnings(context.cityState);
  if (needsConfirmation(mode, confirmed)) {
    if (await confirmMode(context)) settings.displayModeStart = mode;
    else {
      settings.displayMode = DisplayMode.small;
      applyDisplayMode(settings);
    }
  }
  if (context.gameFolder) await saveSettings(context.gameFolder, settings).catch((error) => console.error("Settings not saved", error));
}

/**
 * The confirmation window: a question and an OK button over a black screen. No other input closes it.
 * @param {Object} context game context with the texts
 * @returns {Promise<boolean>} true for OK, false when the time ran out
 */
function confirmMode(context) {
  const { texts } = context;
  return openModal((close) => {
    const timer = setTimeout(() => close(false), CONFIRMATION_TIMEOUT_MS);
    const accept = () => {
      clearTimeout(timer);
      close(true);
    };
    const blocker = (event) => {
      event.preventDefault();
      event.stopPropagation();
    };
    return el("div", { style: "display: contents", oncontextmenu: blocker }, [
      place(el("div", { class: "panel" }), PANEL.x, PANEL.y, PANEL.width, PANEL.height),
      place(el("p", { class: "wrapped", "data-wrap": QUESTION.width }, texts.get(QUESTION.group, QUESTION.entry)), QUESTION.x, QUESTION.y - TEXT_DROP, QUESTION.width),
      place(el("button", { type: "button", onpointerdown: accept, onclick: accept }), OK_BUTTON.x, OK_BUTTON.y, OK_BUTTON.width, OK_BUTTON.height),
      place(el("span", { class: "centred", style: "pointer-events: none" }, texts.get(OK_BUTTON.group, OK_BUTTON.entry)), OK_BUTTON.x, OK_BUTTON.textY - TEXT_DROP, OK_BUTTON.width),
    ]);
  }, false, "display-confirm");
}
