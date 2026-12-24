/**
 * Parts the editor windows share: the window itself, framed buttons with their text, the number keypad (window
 * NumericInput) and the selection list (windows SelectList and SelectListAlt).
 */
import { el, place } from "../../dom.js";
import { nativeWindow } from "../../dialogs.js";
import { border, centred, centredNumber, gameText, hitArea, panel, penLine, text } from "../../advisors/advisorPage.js";
import { locateRuntimeImage } from "../../../core/startup.js";
import { GameFont } from "../../gameFont.js";
import { cityScreenSize } from "../../uiTextures.js";
import { FIXED_MODE_ATTRIBUTE } from "../../displayMode.js";
import { NumericWidth, confirmedValue, createKeypad, typeDigit } from "../../../sim/editor/scenario/numericInput.js";
import { listItemRect, listLayout, pharaohListPart } from "../../../sim/editor/scenario/selectList.js";

export { NumericWidth };

/** Text group of the editor windows and the texts under every window that a right click closes. */
export const EDITOR_TEXTS = 44;
const CONTINUE_TEXTS = 13;
const CONTINUE_RIGHT_CLICK = 3;
const EraText = Object.freeze({ group: 20, before: 0, after: 1 });
/** Screen of the display mode and the corner of the 640 x 480 window area on it. */
export const SCREEN = cityScreenSize;
/** Red of the edited numbers and highlighted texts (RGB565). */
export const RED = 63488;
/** Picture of a square button when it is not pressed; the picture before it is the pressed one. */
export const SquarePicture = Object.freeze({ Previous: 19, Next: 21 });

/**
 * Position in the window area of a point given on the whole screen, as the lists and keypads are.
 * @param {number} x screen x
 * @param {number} y screen y
 * @returns {{x: number, y: number}} the point in the window area
 */
export function screenPoint(x, y) {
  return { x: x - SCREEN.left, y: y - SCREEN.top };
}

/**
 * Keeps a panel inside the visible part of the page, which can be smaller than the original's screen.
 * @param {{x: number, y: number}} at panel corner in the window area
 * @param {number} width panel width in game pixels
 * @param {number} height panel height in game pixels
 * @returns {{x: number, y: number}} the corner
 */
export function visiblePoint({ x, y }, width, height) {
  const scale = Number.parseFloat(globalThis.getComputedStyle?.(document.documentElement).getPropertyValue("--city-px")) || 1;
  const clamp = (value, size, area, page) => {
    const margin = (page / scale - area) / 2;
    return Math.max(-margin, Math.min(value, area + margin - size));
  };
  return { x: clamp(x, width, 640, globalThis.innerWidth ?? SCREEN.width), y: clamp(y, height, 480, globalThis.innerHeight ?? SCREEN.height) };
}

/**
 * Opens an editor window and draws it again after every action.
 * @param {(view: {redraw: () => Promise<void>, close: () => void, act: (action: () => unknown) => () => Promise<void>}) =>
 *   unknown[] | Promise<unknown[]>} build draws the nodes of the window; `act` wraps a button action that ends with a redraw
 * @param {{covers?: boolean, className?: string}} [options] whether the window hides the one it was opened from, and a
 *   further class of the dialog
 * @returns {Promise<void>} resolves when the window closes
 */
export async function editorWindow(build, { covers = false, className = "" } = {}) {
  let drawAgain = null;
  let closeWindow = null;
  let version = 0;
  let nodes = [];
  const view = {
    redraw: async () => {
      version += 1;
      const current = version;
      const next = await build(view);
      if (current !== version) return;
      nodes = next;
      drawAgain?.();
    },
    close: () => closeWindow?.(),
    act: (action) => async () => {
      await action();
      await view.redraw();
    },
  };
  await view.redraw();
  const below = covers ? [...document.querySelectorAll("dialog[open]")].at(-1) : null;
  below?.classList.add("editor-covered");
  try {
    await nativeWindow((redraw, close) => {
      drawAgain = redraw;
      closeWindow = close;
      return nodes;
    }, null, `city-window editor-window ${className}`.trim());
  } finally {
    below?.classList.remove("editor-covered");
  }
}

/**
 * Framed button area: its border and the click area over it.
 * @param {number} x left
 * @param {number} y top
 * @param {number} width width
 * @param {number} height height
 * @param {string} label name for assistive technology
 * @param {() => void} onclick click handler
 * @returns {HTMLElement[]} the nodes; the click area comes last
 */
export function frame(x, y, width, height, label, onclick) {
  const box = border(x, y, width, height);
  return [box, clickArea(x, y, width, height, label, onclick, box)];
}

/**
 * Click area without a drawing of its own.
 * @param {number} x left
 * @param {number} y top
 * @param {number} width width
 * @param {number} height height
 * @param {string} label name for assistive technology
 * @param {() => void} onclick click handler
 * @param {HTMLElement} [box] border that lights up under the pointer
 * @returns {HTMLElement} the area
 */
export function clickArea(x, y, width, height, label, onclick, box = null) {
  const area = hitArea(x, y, width, height, onclick, box);
  area.setAttribute("aria-label", label);
  return area;
}

/**
 * Framed button with a centred text.
 * @param {number} x left
 * @param {number} y top
 * @param {number} width width
 * @param {number} height height
 * @param {string} text button text
 * @param {number} drop text position below the top
 * @param {() => void} onclick click handler
 * @param {string} [font] text font
 * @returns {HTMLElement[]} the nodes
 */
export function textButton(x, y, width, height, text, drop, onclick, font = "Black") {
  const [box, area] = frame(x, y, width, height, text, onclick);
  return [box, centred(x, y + drop, width, text, font), area];
}

/**
 * The line that says how to leave the window.
 * @param {object} context render context
 * @param {number} x left
 * @param {number} y native text y
 * @param {number} width width
 * @returns {HTMLElement} the line
 */
export function continueLine(context, x, y, width) {
  return centred(x, y, width, gameText(context, CONTINUE_TEXTS, CONTINUE_RIGHT_CLICK));
}

/**
 * Year as a run of a text line.
 * @param {object} context render context
 * @param {number} year year, negative before the common era
 * @returns {{year: {value: number, era: string}}} the run
 */
export function yearRun(context, year) {
  return { year: { value: year, era: gameText(context, EraText.group, year < 0 ? EraText.before : EraText.after) } };
}

/**
 * Square button with a picture that changes while it is pressed (InfoSquareButtonsDraw).
 * @param {object} context render context with the runtime images
 * @param {number} image runtime image id
 * @param {number} x left
 * @param {number} y top
 * @param {string} label name for assistive technology
 * @param {() => void} onclick click handler
 * @returns {Promise<HTMLElement>} the button
 */
export async function squareButton(context, image, x, y, label, onclick) {
  const [normal, pressed] = await Promise.all([image, image - 1].map(async (id) => {
    const location = locateRuntimeImage(context.runtimeImages, id);
    return (location && await context.sprites.imageUrl(location.library, location.imageIndex)) || "";
  }));
  const picture = el("img", { alt: "", src: normal });
  const node = el("button", { type: "button", class: "image-button", "aria-label": label, onclick }, picture);
  node.addEventListener("pointerdown", () => { picture.src = pressed || normal; });
  for (const end of ["pointerup", "pointerleave", "pointercancel"]) node.addEventListener(end, () => { picture.src = normal; });
  return place(node, x, y);
}

/** Keypad layout: the panel around it, the black display, the digit boxes and the two buttons. */
const KEYPAD = Object.freeze({ panel: [8, 14], display: [96, 30], digit: 25, step: 30, confirmText: 16, cancelText: 17 });

/**
 * Marks the panel of a window that keeps the display mode: F7, F8 and F9 do nothing over it (WindowProcedureKeys.c).
 * @param {HTMLElement} element panel of the window
 * @returns {HTMLElement} the same panel
 */
function fixedMode(element) {
  element.setAttribute(FIXED_MODE_ATTRIBUTE, "");
  return element;
}

/**
 * Opens the number keypad and stores the typed number (EditorNumericShow).
 * @param {object} context render context
 * @param {{at: {x: number, y: number}, width: number, value: number}} options keypad corner in the window area, stored
 *   width of the number and the number before the edit, whose sign is kept
 * @returns {Promise<number|null>} the new number, or null when it was cancelled
 */
export async function askNumber(context, { at, width, value }) {
  const keypad = createKeypad(width);
  const corner = visiblePoint({ x: at.x - 16, y: at.y - 16 }, KEYPAD.panel[0] * 16, KEYPAD.panel[1] * 16);
  const [x, y] = [corner.x + 16, corner.y + 16];
  let result = null;
  let view = null;
  const press = (digit) => { if (typeDigit(keypad, digit)) void view.redraw(); };
  const confirm = () => {
    result = confirmedValue(keypad, value);
    view.close();
  };
  const controller = new AbortController();
  // The digit, Enter and Escape keys work like the buttons (WindowsCityUiEditorKeypadKey).
  addEventListener("keydown", (event) => {
    if (!view) return;
    if (/^\d$/.test(event.key)) press(Number(event.key));
    else if (event.key === "Enter") confirm();
    else if (event.key === "Escape") view.close();
    else return;
    event.preventDefault();
    event.stopImmediatePropagation();
  }, { signal: controller.signal, capture: true });
  const build = (opened) => {
    view = opened;
    const digitButton = (digit, left, top) => textButton(left, top, KEYPAD.digit, KEYPAD.digit, String(digit), 6, () => press(digit));
    const digits = Array.from({ length: 9 }, (_, i) => digitButton(i + 1, x + 5 + KEYPAD.step * (i % 3), y + 35 + KEYPAD.step * Math.trunc(i / 3)));
    const shown = centredNumber(x - 8, y + 3, KEYPAD.display[0], keypad.value, "Title");
    shown.dataset.colour = String(RED);
    return [
      fixedMode(panel(x - 16, y - 16, ...KEYPAD.panel)), place(el("div", { class: "editor-keypad-display" }), x, y, ...KEYPAD.display),
      keypad.digits > 0 ? shown : null, digits, digitButton(0, x + 5, y + 125),
      textButton(x + 35, y + 125, 55, KEYPAD.digit, gameText(context, EDITOR_TEXTS, KEYPAD.confirmText), 6, confirm),
      textButton(x + 5, y + 155, 85, KEYPAD.digit, gameText(context, EDITOR_TEXTS, KEYPAD.cancelText), 6, () => view.close()),
    ];
  };
  try {
    await editorWindow(build);
  } finally {
    controller.abort();
  }
  return result;
}

/**
 * Edits a number field of an object with the keypad.
 * @param {object} context render context
 * @param {object} target object or list that holds the number, updated in place
 * @param {string|number} field field name or index
 * @param {{x: number, y: number}} at keypad corner in the window area
 * @param {number} [width] stored width
 * @returns {Promise<boolean>} true when a number was stored
 */
export async function editNumber(context, target, field, at, width = NumericWidth.Int32) {
  const value = await askNumber(context, { at, width, value: target[field] });
  if (value === null) return false;
  target[field] = value;
  return true;
}

/**
 * Opens the selection list (EditorSelectListOpen).
 * @param {object} context render context
 * @param {{at: {x: number, y: number}, group: number, count?: number, items?: number[], rows?: number, textBase?: number,
 *   entryOf?: (item: number) => number, footer?: {text: string, value: string}}} options list corner in the window area,
 *   text group, item count or item ids, rows of a column, first text entry, text entry of an item when it differs, and the
 *   button under the list
 * @returns {Promise<number|string|null>} the chosen item id (its place in the list without ids), the footer's value, or null
 */
export async function chooseItem(context, { at, group, count, items = null, rows = 0, textBase = 0, entryOf = (item) => item, footer = null }) {
  const ids = items ?? Array.from({ length: count }, (_, i) => i);
  const layout = listLayout(ids.length, rows);
  const { x, y } = visiblePoint(at, layout.widthBlocks * 16, layout.heightBlocks * 16);
  let chosen = null;
  await editorWindow((view) => {
    const pick = (value) => () => {
      chosen = value;
      view.close();
    };
    const nodes = ids.map((id, index) => {
      const rect = listItemRect(index, layout.rows);
      const name = gameText(context, group, entryOf(id) + textBase);
      return [centred(x + rect.x, y + rect.y, rect.width, name), clickArea(x + rect.x, y + rect.y, rect.width, rect.height, name, pick(id))];
    });
    const last = Math.min(layout.rows, ids.length);
    return [
      fixedMode(panel(x, y, layout.widthBlocks, layout.heightBlocks)), ...nodes,
      footer ? textButton(x - 218 + 208 * layout.columns, y - 25 + 20 * last, 200, 30, footer.text, 8, pick(footer.value)) : null,
    ];
  });
  return chosen;
}

/** The pharaoh list: its text group, rows and the texts of its button. */
const PHARAOH_LIST = Object.freeze({ group: 151, rows: 22, footerTexts: 304 });

/**
 * Opens the pharaoh list, whose button switches between the earlier and the later pharaohs.
 * @param {object} context render context; it remembers the shown part
 * @returns {Promise<number|null>} the pharaoh id, or null
 */
export async function choosePharaoh(context) {
  const editor = context.editor;
  for (;;) {
    const alternate = Boolean(editor.laterPharaohs);
    const { count, textBase } = pharaohListPart(alternate);
    const footer = { text: gameText(context, PHARAOH_LIST.footerTexts, alternate ? 1 : 0), value: "other" };
    const chosen = await chooseItem(context, { at: screenPoint(0, 0), group: PHARAOH_LIST.group, count, textBase, rows: PHARAOH_LIST.rows, footer });
    if (chosen !== "other") return chosen === null ? null : chosen + textBase;
    editor.laterPharaohs = !alternate;
  }
}

/**
 * Width of a text with its end space, for texts drawn one after another.
 * @param {object} context render context
 * @param {string} text the text
 * @param {string} [font] font name
 * @returns {Promise<number>} pixels
 */
export function advanceOf(context, text, font = "Black") {
  return context.fonts.penAdvance(text, GameFont[font]);
}

/**
 * The live scenario of the editor.
 * @param {object} context render context
 * @returns {object} result of createEditorScenario
 */
export function scenarioOf(context) {
  const scenario = context.editor?.scenario;
  if (!scenario) throw new Error("The editor windows need context.editor.scenario (createEditorScenario)");
  return scenario;
}

/**
 * Centred text of the editor text group.
 * @param {object} context render context
 * @param {number} entry text entry
 * @param {number} x left
 * @param {number} y native text y
 * @param {number} width width
 * @param {string} [font] text font
 * @returns {HTMLElement} the text
 */
export function editorCentred(context, entry, x, y, width, font = "Black") {
  return centred(x, y, width, gameText(context, EDITOR_TEXTS, entry), font);
}

/**
 * Number of years with the year they lead to: "+5 2600 BC".
 * @param {object} context render context
 * @param {number} years years after the start
 * @param {number} startYear first year of the scenario
 * @param {number} x left of the number
 * @param {number} yearX left of the year without the width of the number
 * @param {number} y native text y
 * @returns {Promise<HTMLElement[]>} the texts
 */
export async function yearsLine(context, years, startYear, x, yearX, y) {
  const number = `+${years} `;
  const width = await advanceOf(context, number);
  return [text(x, y, number), ...await penLine(context, yearX + width, y, [yearRun(context, startYear + years)], "Black")];
}
