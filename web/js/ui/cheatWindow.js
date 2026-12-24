/**
 * The cheat prompt of the city (Alt+C): a text field, and a button that switches the cheats off.
 *
 * Original owners: game/ui/CheatWindow.c, game/ui/CheatSubmit.c and game/platform/WindowsCheats.c.
 */
import { el, place } from "./dom.js";
import { openModal } from "./dialogs.js";
import { applyTextInputRules } from "./textInputRules.js";
import { cheatSession } from "../sim/cheatSession.js";
import { submitCheat } from "../sim/cheats.js";
import { postCityWarning } from "../sim/cityWarnings.js";

/** The panel, the field and the button in the 640 x 480 area. */
const PANEL = Object.freeze({ x: 10, y: 160, width: 24 * 16, height: 8 * 16 });
const FIELD = Object.freeze({ x: 42, y: 208, width: 20 * 16, height: 2 * 16, textX: 58, textY: 216 });
const BUTTON = Object.freeze({ x: 50, y: 246, width: 150, height: 30, group: 191, entry: 1, textX: 55, textY: 256 });
/** Longest text and its width in game pixels. */
const TEXT_LENGTH = 256;
const TEXT_WIDTH = 280;
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;
/** Warnings of the cheats being switched on and off. */
const CheatWarning = Object.freeze({ enabled: 217, disabled: 218 });

/**
 * Opens the prompt over the city and runs the typed code once it has closed, so its messages show over the city.
 * @param {Object} context game context with texts and fonts
 * @param {Object} state city state
 * @param {() => {x: number, y: number}} pointer map tile under the pointer
 * @returns {Promise<void>} resolves after the code ran
 */
export async function openCheatWindow(context, state, pointer) {
  const { texts } = context;
  let warning = 0;
  const answered = await openModal((close) => {
    const input = el("input", { type: "text", maxlength: TEXT_LENGTH, autocomplete: "off", class: "typing", "aria-label": texts.get(BUTTON.group, BUTTON.entry) });
    const shown = el("span", { class: "typed-name", "data-font": "White" });
    input.value = cheatSession.text;
    shown.textContent = input.value;
    input.addEventListener("input", () => {
      cheatSession.text = input.value;
      shown.textContent = input.value;
    });
    const rules = applyTextInputRules(input, { maxLength: TEXT_LENGTH, width: TEXT_WIDTH, fonts: context.fonts, windowKeys: false });
    void rules.measure();
    input.addEventListener("keydown", (event) => {
      event.stopPropagation();
      if (event.key !== "Enter") return;
      event.preventDefault();
      if (!cheatSession.enabled) warning = CheatWarning.enabled;
      cheatSession.enabled = true;
      close(true);
    });
    const off = () => {
      if (cheatSession.enabled) warning = CheatWarning.disabled;
      cheatSession.enabled = false;
      close(true);
    };
    /** Gives the field the keys as soon as the drawn window shows it; a hidden field takes no focus. */
    const takeKeys = () => {
      input.focus({ preventScroll: true });
      if (document.activeElement !== input && input.isConnected) requestAnimationFrame(takeKeys);
    };
    requestAnimationFrame(takeKeys);
    // A right click does nothing here.
    const blocker = (event) => {
      event.preventDefault();
      event.stopPropagation();
    };
    return el("div", { style: "display: contents", oncontextmenu: blocker }, [
      place(el("div", { class: "panel" }), PANEL.x, PANEL.y, PANEL.width, PANEL.height),
      place(el("button", { type: "button", onclick: off }), BUTTON.x, BUTTON.y, BUTTON.width, BUTTON.height),
      place(el("span", { style: "pointer-events: none" }, texts.get(BUTTON.group, BUTTON.entry)), BUTTON.textX, BUTTON.textY - TEXT_DROP),
      place(el("div", { class: "inner-panel" }), FIELD.x, FIELD.y, FIELD.width, FIELD.height),
      place(shown, FIELD.textX, FIELD.textY - TEXT_DROP),
      place(input, FIELD.x, FIELD.y, FIELD.width, FIELD.height),
    ]);
  }, false, "cheat-prompt");
  // The original has no way out of the prompt but Enter and the button; closing it with the back gesture runs nothing.
  if (!answered) return;
  if (warning !== 0) postCityWarning(state, warning);
  submitCheat(state, cheatSession.text, pointer());
}
