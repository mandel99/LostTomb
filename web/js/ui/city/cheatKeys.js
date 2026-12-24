/**
 * Keys of the city window for cheats and debugging: Alt+C opens the cheat prompt, Alt+F unlocks the campaign, Alt+1 and
 * Alt+2 take a screenshot. With the debug switch Ctrl+G, H, J and K pick and send a god effect, Ctrl+A allows every
 * building and Ctrl+1 to Ctrl+4 show the walker, city, evolution and building panels.
 *
 * Original owners: game/ui/CityHotkeys.c and game/platform/WindowsCheats.c (WindowsCheatsWindowMessage, DebugKey) and
 * game/platform/WindowsDebugPanels.c (WindowsDebugPanelsKey).
 */
import { cheatSession } from "../../sim/cheatSession.js";
import { debugGodKey } from "../../sim/cheats.js";
import { openCheatWindow } from "../cheatWindow.js";
import { SCREENSHOT_FILES, takeScreenshot } from "../screenCapture.js";
import { unlockAndSave } from "../nativeKeys.js";
import { createDebugPass } from "../../render/debugOverlay.js";

/** Panel of each digit key. */
const PANEL_KEYS = Object.freeze({ Digit1: "walker", Digit2: "city", Digit3: "evolution", Digit4: "building" });

/**
 * Installs the keys for the life of a city and draws the debug view with the debug switch.
 * @param {Object} context game context
 * @param {Object} state city state
 * @param {{signal: AbortSignal, inFront: () => boolean, map: Object, canvas: HTMLCanvasElement, scale: () => number,
 *   pointerTile: () => {x: number, y: number}, redraw: () => void, overlay: () => number, refreshBuildMenu: () => void}} city
 *   the city window: its end, whether it is in front, the renderer and its canvas, the scale of a game pixel, the tile
 *   under the pointer and its callbacks
 * @returns {void}
 */
export function installCityCheatKeys(context, state, city) {
  const { signal } = city;
  context.cityState = state;
  context.redrawCity = city.redraw;
  context.refreshBuildMenu = city.refreshBuildMenu;
  signal.addEventListener("abort", () => {
    if (context.cityState !== state) return;
    context.cityState = null;
    context.redrawCity = null;
    context.refreshBuildMenu = null;
  });

  addEventListener("keydown", (event) => {
    if (event.repeat || event.metaKey || !city.inFront() || event.target?.closest?.("input, textarea")) return;
    const key = event.key.toUpperCase();
    // A key pressed with Alt alone; Alt and Ctrl together type characters on many keyboards.
    if (event.altKey && !event.ctrlKey) {
      const file = SCREENSHOT_FILES[event.code];
      if (file) {
        event.preventDefault();
        takeScreenshot(file, city.scale()).catch((error) => console.error("Screenshot failed", error));
      } else if (key === "C") {
        event.preventDefault();
        void openCheatWindow(context, state, city.pointerTile).then(city.redraw);
      } else if (key === "F") {
        event.preventDefault();
        unlockAndSave(context).catch((error) => console.error("Family not saved", error));
      }
      return;
    }
    if (!cheatSession.debug || !event.ctrlKey || event.altKey) return;
    const panel = PANEL_KEYS[event.code];
    if (panel) {
      cheatSession.panels[panel] = !cheatSession.panels[panel];
    } else if (key === "A") {
      cheatSession.allowAll = !cheatSession.allowAll;
      city.refreshBuildMenu();
    } else if (!debugGodKey(state, key)) return;
    event.preventDefault();
    city.redraw();
  }, { signal });

  if (cheatSession.debug) void installDebugView(context, state, city);
}

/**
 * Draws the debug view over every map frame and follows the pointer for its panels.
 * @param {Object} context game context
 * @param {Object} state city state
 * @param {Object} city the city window, as for installCityCheatKeys
 * @returns {Promise<void>} resolves when the view is installed
 */
async function installDebugView(context, state, city) {
  const pointer = { x: 0, y: 0, moved: false };
  addEventListener("pointermove", (event) => {
    const box = city.canvas.getBoundingClientRect();
    const mapScale = city.scale() * (city.map.zoom ?? 1);
    pointer.x = Math.trunc((event.clientX - box.left) / mapScale);
    pointer.y = Math.trunc((event.clientY - box.top) / mapScale);
    pointer.moved = true;
    if (Object.values(cheatSession.panels).includes(true)) city.redraw();
  }, { signal: city.signal });
  const draw = await createDebugPass(context, state, {
    session: cheatSession, overlay: city.overlay, pointer: () => pointer, bound: city.inFront,
  });
  if (city.signal.aborted) return;
  city.map.debugPass = (ctx, renderer) => {
    draw(ctx, renderer);
    pointer.moved = false;
  };
}
