/**
 * Keys that the original answers in every window: F5 centres the game window, F7 to F9 pick the display mode, and with the
 * debug switch Ctrl+A unlocks the campaign and the numpad 2 key steps the debug grid.
 *
 * Original owners: game/ui/WindowProcedureKeys.c and game/platform/WindowsCheats.c (DebugKey).
 */
import { cheatSession, debugRequested } from "../sim/cheatSession.js";
import { unlockCampaign } from "../sim/campaign.js";
import { saveProfile } from "../core/profiles.js";
import { DisplayMode, FIXED_MODE_ATTRIBUTE, switchDisplayMode } from "./displayMode.js";
import { DEBUG_GRID_LAST } from "../render/debugOverlay.js";

/** Display mode of each key. */
const MODE_KEYS = Object.freeze({ F7: DisplayMode.small, F8: DisplayMode.medium, F9: DisplayMode.large });
/** Windows that keep the display mode (the lists and the number input): they carry this attribute. */
const FIXED_MODE_WINDOW = `dialog[open] [${FIXED_MODE_ATTRIBUTE}]`;
/** The empire window of the editor has no small screen. */
const NO_SMALL_MODE_WINDOW = "empire-editor";

/**
 * Whether the window in front keeps the display mode from a key (the current window test of WindowProcedureKeys.c).
 * @param {number} mode display mode of the key
 * @returns {boolean} true when the key does nothing
 */
function modeKeyBlocked(mode) {
  if (document.querySelector(FIXED_MODE_WINDOW)) return true;
  const front = [...document.querySelectorAll("dialog[open]")].at(-1);
  return mode === DisplayMode.small && Boolean(front?.classList.contains(NO_SMALL_MODE_WINDOW));
}

/**
 * Marks every mission of the campaign as played and saves the family (native CampaignUnlockAll with the profile write).
 * @param {Object} context game context with the campaign, the profile, the player name and the game folder
 * @returns {Promise<void>} resolves when the profile is written
 */
export async function unlockAndSave(context) {
  if (!context.campaign) return;
  unlockCampaign(context.campaign, context.profile);
  if (context.profile && context.playerName) await saveProfile(context.gameFolder, context.playerName, context.profile);
}

/**
 * Centres the window on the desktop (F5 outside full screen, native CenterWindow). A browser only moves windows that a
 * script opened; an ordinary tab keeps the key for its reload.
 * @returns {boolean} true when the window was moved
 */
function centreWindow() {
  if (document.fullscreenElement || !window.opener) return false;
  window.moveTo(Math.trunc((screen.width - outerWidth) / 2), Math.trunc((screen.height - outerHeight) / 2));
  return true;
}

/**
 * Installs the keys on the page and reads the debug switch of the page address.
 * @param {Object} context game context shared by the screens
 * @returns {void}
 */
export function installNativeKeys(context) {
  cheatSession.debug = debugRequested(location.search);
  addEventListener("keydown", (event) => {
    if (event.key === "F5") {
      if (centreWindow()) event.preventDefault();
      return;
    }
    const mode = MODE_KEYS[event.key];
    if (mode !== undefined && !event.altKey) {
      event.preventDefault();
      // The settings come with the game folder; the open confirmation takes the key as another change.
      if (!event.repeat && context.settings && !modeKeyBlocked(mode)) void switchDisplayMode(context, mode);
      return;
    }
    if (!cheatSession.debug) return;
    if (event.code === "Numpad2") {
      cheatSession.debugGrid = cheatSession.debugGrid - 1 < 0 ? DEBUG_GRID_LAST : cheatSession.debugGrid - 1;
      context.redrawCity?.();
      return;
    }
    if (event.key.toUpperCase() !== "A" || event.altKey || event.target?.closest?.("input, textarea")) return;
    context.refreshBuildMenu?.();
    if (!event.ctrlKey || !context.playerName) return;
    event.preventDefault();
    void unlockAndSave(context);
  });
}
