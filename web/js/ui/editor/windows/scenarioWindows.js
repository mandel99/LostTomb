/**
 * Windows of the scenario settings: the map dialog of the editor, the start settings, the starting year, the flood and
 * the gods (native ScenarioSettingsDraw, ScenarioGeneralPanelLive, UiEditorSignedValuePanel, UiEditorThreeValuesPanel
 * and EditorGodsWindowDraw with their buttons).
 */
import { el, place } from "../../dom.js";
import { border, centred, centredNumber, gameText, innerPanel, panel, penLine, sprite, text } from "../../advisors/advisorPage.js";
import { acceptedText } from "../../textInputRules.js";
import {
  EDITOR_TEXTS, NumericWidth, SquarePicture, chooseItem, choosePharaoh, continueLine, editNumber, editorCentred, editorWindow, frame,
  scenarioOf, screenPoint, squareButton, textButton, yearRun, yearsLine,
} from "./shared.js";
import {
  FLOOD_ROWS, briefPicture, flipEra, floodText, nextClimate, nextFloodValue, nextGodStatus, stepBriefImage, toggleOpenPlay, toggleTempleComplex,
} from "../../../sim/editor/scenario/settings.js";

/** Text groups besides the editor's own. */
const YES_NO = 18;
const ERA_TEXTS = 20;
const RANKS = 32;
const ENEMIES = 37;
const PHARAOHS = 151;
const NUMERALS = 152;
const GODS = 157;
const GOD_STATUS = 187;
/** Entries of the numbers lists. */
const RANK_COUNT = 11;
const ENEMY_COUNT = 12;
const NUMERAL_COUNT = 31;
const NUMERAL_ROWS = 16;

/** Longest title and the text field over it. */
const TITLE_LENGTH = 24;
const TITLE = Object.freeze({ x: 112, y: 50, width: 280 });

/** Buttons of the map dialog that open a window: their text and window. */
const DIALOG_BUTTONS = Object.freeze([
  { y: 76, text: 88, opens: "WindowEditorSettings" }, { y: 156, text: 95, opens: "WindowEditorEventList" },
  { y: 236, text: 164, opens: "WindowEditorGods" }, { y: 276, text: 44, opens: "WindowEditorAllowedBuildings" },
  { y: 316, text: 45, opens: "WindowEditorWinCriteria" }, { y: 356, text: 178, opens: "WindowEditorFlood" },
]);

/** Frames a drawn window waits for its nodes to come on the page. */
const FOCUS_FRAMES = 60;

/**
 * Gives the title the keys once it is on the page: the native window has its text field active from the start
 * (TextInputActivate). A touch screen waits for a tap, which opens its keyboard.
 * @param {HTMLInputElement} input the title input
 * @param {number} [frames] frames left to wait
 * @returns {void}
 */
function focusTitle(input, frames = FOCUS_FRAMES) {
  if (!globalThis.matchMedia?.("(hover: hover)").matches) return;
  const top = [...document.querySelectorAll("dialog[open]")].at(-1);
  if (top?.contains(input)) input.focus({ preventScroll: true });
  // A window that is still being drawn is hidden and does not take the focus yet.
  if (document.activeElement !== input && frames > 0) requestAnimationFrame(() => focusTitle(input, frames - 1));
}

/**
 * Title of the map with a text input over it, so that phones open their keyboard.
 * @param {object} context render context
 * @param {object} metadata scenario fields
 * @returns {HTMLElement[]} the shown title and the input
 */
function titleField(context, metadata) {
  const shown = centred(TITLE.x, TITLE.y, TITLE.width, metadata.title, "White");
  const input = el("input", {
    type: "text", class: "editor-title-input", maxlength: TITLE_LENGTH, autocomplete: "off", "aria-label": gameText(context, EDITOR_TEXTS, 88),
  });
  input.value = metadata.title;
  input.addEventListener("input", () => {
    const accepted = acceptedText(input.value, TITLE_LENGTH, false);
    if (accepted !== input.value) input.value = accepted;
    metadata.title = accepted;
    shown.textContent = accepted;
  });
  focusTitle(input);
  return [shown, place(input, TITLE.x, TITLE.y - 6, TITLE.width, 24)];
}

/**
 * Map dialog of the editor: title, climate, enemy, briefing picture, free play and the buttons of the other windows.
 * @param {object} context render context
 * @param {(id: string) => Promise<void>} open opens another editor window
 * @returns {Promise<void>} resolves when it closes
 */
export function openScenarioDialog(context, open) {
  const { metadata } = scenarioOf(context);
  const name = (entry) => gameText(context, EDITOR_TEXTS, entry);
  return editorWindow(async ({ act }) => {
    const wide = (y, label, action) => textButton(212, y, 250, 30, label, 9, act(action));
    const picture = briefPicture(metadata.briefImage);
    return [
      panel(0, 28, 30, 25), innerPanel(109, 40, 18, 2), titleField(context, metadata),
      DIALOG_BUTTONS.map(({ y, text: entry, opens }) => wide(y, name(entry), () => open(opens))),
      text(32, 125, name(76)),
      wide(116, name(77 + metadata.climate), async () => {
        nextClimate(metadata);
        await context.editor.onClimateChanged?.();
      }),
      wide(196, gameText(context, ENEMIES, metadata.enemyKind), async () => {
        const kind = await chooseItem(context, { at: screenPoint(20, 40), group: ENEMIES, count: ENEMY_COUNT });
        if (kind !== null) metadata.enemyKind = kind;
      }),
      frame(17, 196, 175, 30, name(metadata.openPlay === 1 ? 227 : 41), act(() => toggleOpenPlay(metadata))),
      editorCentred(context, metadata.openPlay === 1 ? 227 : 41, 19, 205, 173),
      border(18, 238, 184, 144), await sprite(context, picture.tag, picture.offset, 20, 240),
      await squareButton(context, SquarePicture.Previous, 20, 384, "Previous picture", act(() => stepBriefImage(metadata, -1))),
      await squareButton(context, SquarePicture.Next, 44, 384, "Next picture", act(() => stepBriefImage(metadata, 1))),
    ];
  });
}

/**
 * Start settings: rank, starting year, funds, bailout, rating milestones, interest and the pharaoh.
 * @param {object} context render context
 * @param {(id: string) => Promise<void>} open opens another editor window
 * @returns {Promise<void>} resolves when it closes
 */
export function openSettings(context, open) {
  const { metadata } = scenarioOf(context);
  const name = (entry) => gameText(context, EDITOR_TEXTS, entry);
  const number = (field) => () => editNumber(context, metadata, field, { x: 140, y: 56 });
  return editorWindow(async ({ act }) => {
    const row = (y, entry, action, value) => [text(32, y, name(entry)), frame(262, y, 200, 30, name(entry), act(action)), value];
    const shown = (y, value) => centredNumber(262, y + 8, 200, value);
    const milestones = await Promise.all([0, 1, 2].map(async (i) => {
      const y = 212 + 40 * i;
      const edit = () => editNumber(context, metadata.ratingMilestoneYears, i, screenPoint(300, 100));
      return row(y, 91 + i, edit, await yearsLine(context, metadata.ratingMilestoneYears[i], metadata.startYear, 277, 287, y + 8));
    }));
    return [
      panel(0, 0, 30, 34), text(32, 12, name(88), "Title"), continueLine(context, 12, 507, 480),
      row(52, 108, async () => {
        const rank = await chooseItem(context, { at: screenPoint(20, 40), group: RANKS, count: RANK_COUNT });
        if (rank !== null) metadata.initialRank = rank;
      }, centred(262, 60, 200, gameText(context, RANKS, metadata.initialRank))),
      row(92, 89, () => open("WindowEditorStartYear"), await penLine(context, 314, 96, [yearRun(context, metadata.startYear)], "Title")),
      row(132, 39, number("initialFunds"), shown(132, metadata.initialFunds)),
      row(172, 68, number("bailoutAmount"), shown(172, metadata.bailoutAmount)),
      milestones,
      row(332, 177, number("debtInterestRate"), shown(332, metadata.debtInterestRate)),
      row(372, 202, async () => {
        const pharaoh = await choosePharaoh(context);
        if (pharaoh !== null) metadata.currentPharaoh = pharaoh;
      }, centred(262, 380, 200, gameText(context, PHARAOHS, metadata.currentPharaoh))),
      row(412, 203, async () => {
        const numeral = await chooseItem(context, { at: screenPoint(0, 0), group: NUMERALS, count: NUMERAL_COUNT, rows: NUMERAL_ROWS });
        if (numeral !== null) metadata.playerTitle = numeral;
      }, centred(262, 420, 200, gameText(context, NUMERALS, metadata.playerTitle))),
    ];
  }, { covers: true });
}

/**
 * Starting year: its era and its number.
 * @param {object} context render context
 * @returns {Promise<void>} resolves when it closes
 */
export function openStartYear(context) {
  const { metadata } = scenarioOf(context);
  return editorWindow(({ act }) => {
    const era = gameText(context, ERA_TEXTS, metadata.startYear >= 0 ? 1 : 0);
    const edit = () => editNumber(context, metadata, "startYear", screenPoint(240, 180), NumericWidth.Int16);
    // The native click areas are 32 pixels right of the boxes; here they are the boxes.
    return [
      panel(128, 44, 20, 10), editorCentred(context, 13, 138, 56, 320, "Title"), continueLine(context, 128, 178, 320),
      text(168, 104, era, "Title"), frame(158, 100, 100, 30, era, act(() => flipEra(metadata))),
      centredNumber(278, 104, 120, Math.abs(metadata.startYear), "Title"),
      frame(278, 100, 120, 30, gameText(context, EDITOR_TEXTS, 13), act(edit)),
    ];
  }, { covers: true });
}

/**
 * Flood: when it comes, how long it lasts and how good it is.
 * @param {object} context render context
 * @returns {Promise<void>} resolves when it closes
 */
export function openFlood(context) {
  const { flood } = scenarioOf(context);
  return editorWindow(({ act }) => [
    panel(0, 80, 30, 18), editorCentred(context, 178, 0, 100, 480, "Title"), continueLine(context, 0, 312, 480),
    FLOOD_ROWS.map(({ label }, row) => {
      const y = 155 + 55 * row;
      return [
        text(60, y + 8, gameText(context, EDITOR_TEXTS, label), "Green"),
        textButton(220, y, 200, 30, gameText(context, EDITOR_TEXTS, floodText(flood, row)), 8, act(() => nextFloodValue(flood, row))),
      ];
    }),
  ], { covers: true });
}

/**
 * Gods: whether they are known, and which one has a temple complex.
 * @param {object} context render context
 * @returns {Promise<void>} resolves when it closes
 */
export function openGods(context) {
  const { metadata } = scenarioOf(context);
  return editorWindow(({ act }) => [
    panel(0, 0, 21, 14), text(10, 10, gameText(context, EDITOR_TEXTS, 164), "Title"), continueLine(context, 0, 200, 336),
    [[20, 174], [132, 175], [197, 176]].map(([x, entry]) => text(x, 46, gameText(context, EDITOR_TEXTS, entry))),
    [...metadata.godStatus].map((status, god) => {
      const y = 70 + 24 * god;
      const complex = metadata.templeComplexes[god];
      return [
        text(20, y, gameText(context, GODS, god), "White"),
        textButton(100, y, 100, 20, gameText(context, GOD_STATUS, status), 4, act(() => nextGodStatus(metadata, god))),
        textButton(205, y, 95, 20, gameText(context, YES_NO, complex), 4, act(() => toggleTempleComplex(metadata, god))),
      ];
    }),
  ], { covers: true });
}
