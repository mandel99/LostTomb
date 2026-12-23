/**
 * Festival window (native game/ui/FestivalWindow.c drawing, WindowStateActions.c choices): the five god portraits
 * with the chosen god's title, the small, large and grand festival rows with their costs, and OK (hold) and Cancel.
 * The choices and the hold are the sim actions of js/sim/festivals.js; the window only draws and forwards clicks.
 *
 * Coordinates are the original's, in the 640 x 480 area. Right-click and the phone back gesture cancel.
 */
import { el, hold, place } from "./dom.js";
import { nativeWindow } from "./dialogs.js";
import { tagImageUrl } from "./uiTextures.js";
import { border, text, centred } from "./advisors/advisorPage.js";
import {
  canPlanFestival, festivalBlockPopup, FESTIVAL_DEBT_LIMIT, holdFestival, selectFestivalGod, selectFestivalSize,
} from "../sim/festivals.js";
import { familyPopup } from "./popups.js";
import { Festival, GOD_COUNT } from "../sim/gods.js";

/** Text group of the festival window: god titles (entry 25 + god), size labels (30 + size) and the row names. */
const FESTIVAL_GROUP = 58;
const TITLE_ENTRY = 25;
const SIZE_LABEL_ENTRY = 30;
/** Button labels (CommonText OK and Cancel, text group 18). */
const CANCEL_LABEL = [18, 2];
const OK_LABEL = [18, 3];
/** Image group of the god portraits (the temple page's god pictures) and the first god's offset. */
const GOD_IMAGE_GROUP = 21;
const GOD_IMAGE_FIRST = 21;
/** Image focus ids of the buttons the hover tooltips read (the confirm and cancel image buttons of the native window). */
const TipImage = Object.freeze({ Ok: 12, Cancel: 13 });
/** Window panel and the god row. */
const PANEL = Object.freeze({ x: 78, y: 78, width: 34 * 16, height: 20 * 16 });
const GOD_Y = 126;
const GOD_STEP = 100;
const GOD_X = 100;
const GOD_BORDER_WIDTH = 90;
const GOD_BORDER_HEIGHT = 82;
const TITLE_Y = 90;
const SIZE_LABEL = Object.freeze({ x: 210, y: 352 });
/** Size rows: x, width, height of each row and the amount column. */
const ROW_X = 132;
const ROW_WIDTH = 430;
const ROW_HEIGHT = 26;
const ROW_TEXT_X = 140;
const ROW_COST_X = 420;
const ROW_TEXT_DROP = 8;
const SIZE_ROWS = Object.freeze([
  { size: Festival.common, entry: 31, y: 246 },
  { size: Festival.lavish, entry: 32, y: 276 },
  { size: Festival.grand, entry: 33, y: 306 },
]);
/** Buttons: Cancel and OK at the bottom. */
const BUTTON = Object.freeze({ width: 70, height: 24, y: 350, cancelX: 420, okX: 500 });

/**
 * Draws the portrait of a god at its column.
 * @param {object} context game context with the image tags
 * @param {number} god god id
 * @returns {Promise<HTMLElement>} the portrait
 */
async function godPortrait(context, god) {
  const url = await tagImageUrl(context, GOD_IMAGE_GROUP, GOD_IMAGE_FIRST + god);
  return place(el("img", { alt: "", class: "advisor-sprite", src: url ?? "" }), GOD_X + god * GOD_STEP, GOD_Y);
}

/** Border around the chosen god's portrait. */
function chosenBorder(god) {
  return border(GOD_X + god * GOD_STEP - 4, GOD_Y - 4, GOD_BORDER_WIDTH, GOD_BORDER_HEIGHT, true);
}

/**
 * Opens the festival window over the city. While a festival cannot be planned the native popup explains why (no
 * festival square, or debt) and the window stays shut; a running festival shows nothing.
 * @param {object} context game context with texts and the image tags
 * @param {object} state city state of the simulation
 * @param {Function} [onChanged] called after a festival was held, to redraw the advisor
 * @returns {Promise<void>} resolves when the window closes
 */
export async function openFestivalWindow(context, state, onChanged) {
  if (!canPlanFestival(state).ok) {
    const popup = festivalBlockPopup(state);
    if (popup !== null) await familyPopup(context, popup);
    return;
  }
  const { texts } = context;
  const city = state.city;
  const portraits = [];
  for (let god = 0; god < GOD_COUNT; god += 1) {
    portraits.push(await godPortrait(context, god));
  }
  await nativeWindow((redraw, close) => {
    const debt = city.treasury <= FESTIVAL_DEBT_LIMIT;
    const nodes = [place(el("div", { class: "panel" }), PANEL.x, PANEL.y, PANEL.width, PANEL.height)];
    const choice = city.festivalGodChoice;
    if (choice >= 0 && choice < GOD_COUNT) {
      nodes.push(centred(PANEL.x, TITLE_Y, PANEL.width, [texts.get(FESTIVAL_GROUP, TITLE_ENTRY + choice)], "Title"));
    }
    nodes.push(text(SIZE_LABEL.x, SIZE_LABEL.y, [texts.get(FESTIVAL_GROUP, SIZE_LABEL_ENTRY + city.festivalSizeChoice)], "Black"));
    for (const row of SIZE_ROWS) {
      const cost = city.festivalCosts[row.size - 1];
      const unaffordable = debt || city.treasury < cost || (row.size === Festival.grand && city.festivalGrandUnavailable);
      // Each size row is a button holding its border, name and cost.
      nodes.push(hold(place(el("button", {
        type: "button", class: "plain", disabled: unaffordable,
        onclick: () => {
          if (selectFestivalSize(state, row.size)) redraw();
        },
      }), ROW_X, row.y, ROW_WIDTH, ROW_HEIGHT),
      border(ROW_X, row.y, ROW_WIDTH, ROW_HEIGHT, row.size === city.festivalSizeChoice),
      text(ROW_TEXT_X, row.y + ROW_TEXT_DROP, [texts.get(FESTIVAL_GROUP, row.entry)], "Black"),
      text(ROW_COST_X, row.y + ROW_TEXT_DROP, [cost], "Black")));
    }
    // Each god is a button holding its portrait and, when chosen, the border around it.
    for (let god = 0; god < GOD_COUNT; god += 1) {
      nodes.push(hold(place(el("button", {
        type: "button", class: "plain", "data-tip-focus": god + 1,
        onclick: () => {
          if (selectFestivalGod(state, god)) redraw();
        },
      }), GOD_X + god * GOD_STEP, GOD_Y, 80, 80), portraits[god], god === city.festivalGodChoice ? chosenBorder(god) : null));
    }
    nodes.push(place(el("button", {
      type: "button", class: "plain-text", "data-tip-image": TipImage.Cancel, onclick: () => close(),
    }, texts.get(...CANCEL_LABEL)), BUTTON.cancelX, BUTTON.y, BUTTON.width, BUTTON.height));
    nodes.push(place(el("button", {
      type: "button", class: "plain-text", disabled: debt, "data-tip-image": TipImage.Ok,
      onclick: () => {
        if (holdFestival(state)) {
          close();
          onChanged?.();
        }
      },
    }, texts.get(...OK_LABEL)), BUTTON.okX, BUTTON.y, BUTTON.width, BUTTON.height));
    return nodes;
  }, () => {}, "festival-window");
}
