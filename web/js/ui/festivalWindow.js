/**
 * Festival window (native game/ui/FestivalWindow.c drawing, WindowStateActions.c choices): the five god portraits
 * with the chosen god's title, the small, large and grand festival rows with their costs, and OK (hold) and Cancel.
 * The choices and the hold are the sim actions of js/sim/festivals.js; the window only draws and forwards clicks.
 *
 * Coordinates are the original's, in the 640 x 480 area. Right-click and the phone back gesture cancel.
 */
import { el, hold, place } from "./dom.js";
import { nativeWindow } from "./dialogs.js";
import { imageButton, tagImageUrl } from "./uiTextures.js";
import { openMessageType } from "./messages/messageDialog.js";
import { border, centred, gameText, penLine, runText, sprite, text } from "./advisors/advisorPage.js";
import { greyArea } from "./advisors/helpPanels.js";
import { GameFont } from "./gameFont.js";
import {
  canPlanFestival, festivalBlockPopup, FESTIVAL_DEBT_LIMIT, holdFestival, selectFestivalGod, selectFestivalSize,
} from "../sim/festivals.js";
import { familyPopup } from "./popups.js";
import { Festival, GOD_COUNT } from "../sim/gods.js";

/** Text group of the festival window: god titles (entry 25 + god), size labels (30 + size) and the row names. */
const FESTIVAL_GROUP = 58;
const TITLE_ENTRY = 25;
const SIZE_LABEL_ENTRY = 30;
/** Amount words of the costs (text group 8: singular entry 0, plural entry 1) and the beer word (group 23, entry 15). */
const AMOUNT_TEXTS = 8;
const COST_ENTRY = 0;
const BEER_TEXTS = 23;
const BEER_ENTRY = 15;
/** The beer count of the grand row starts 10 pixels right of the row text (native panel x 120 against 110). */
const BEER_SHIFT = 10;
/** Image group of the god portraits (the festival graph) with the offset of the plain and of the chosen picture. */
const GOD_IMAGE_GROUP = 21;
const GOD_PLAIN_FIRST = 16;
const GOD_CHOSEN_FIRST = 21;
/** The window opened over the advisors lies this much nearer to the corner than the one over the building window. */
const ADVISOR_SHIFT = -30;
/** Beer of the grand row in the window over the building window: amount words from entry 10, the beer picture behind them. */
const BEER_AMOUNT_ENTRY = 10;
const RESOURCE_IMAGE_GROUP = 713;
const BEER_IMAGE_DROP = 3;
/** Window panel and the god row, for the window over the building window. */
const PANEL = Object.freeze({ x: 78, y: 78, width: 34 * 16, height: 20 * 16 });
const GOD_Y = 126;
const GOD_STEP = 100;
const GOD_X = 100;
const GOD_BORDER_WIDTH = 90;
const GOD_BORDER_HEIGHT = 100;
/** Grey area of a disabled god (inside its portrait box). */
const GOD_GREY = Object.freeze({ dx: 5, dy: 5, width: 72, height: 82 });
const TITLE_Y = 90;
const SIZE_LABEL = Object.freeze({ x: 210, y: 352 });
/** Size rows: x, width, height of each row; the name and the cost follow each other on the row. */
const ROW_X = 132;
const ROW_WIDTH = 430;
const ROW_HEIGHT = 26;
const ROW_TEXT_X = 140;
const ROW_TEXT_DROP = 8;
/** Grey area over the rows: x, width and height, and the first row's top (rows are 30 pixels apart). */
const ROW_GREY = Object.freeze({ x: 134, width: 426, height: 22, top: 248, step: 30 });
const SIZE_ROWS = Object.freeze([
  { size: Festival.common, entry: 31, y: 246 },
  { size: Festival.lavish, entry: 32, y: 276 },
  { size: Festival.grand, entry: 33, y: 306 },
]);
/** Help message of the window. */
const FESTIVAL_HELP_MESSAGE = 29;
/** Image buttons: place, size, picture, tooltip focus id and the label for assistive technology. */
const BUTTONS = Object.freeze({
  help: { x: 88, y: 346, width: 27, height: 27, tag: 403, offset: 0, tip: 10, label: "Help" },
  back: { x: 588, y: 349, width: 24, height: 24, tag: 403, offset: 4, tip: 11, label: "Close" },
  hold: { x: 430, y: 347, width: 34, height: 34, tag: 365, offset: 0, tip: 12, label: "Hold the festival" },
  cancel: { x: 388, y: 347, width: 34, height: 34, tag: 365, offset: 4, tip: 13, label: "Cancel" },
});
/** Click area of a god portrait. */
const GOD_BUTTON = Object.freeze({ width: 80, height: 90 });
/** Grey area over a size row; the click goes through to the row.
 * @param {number} row row from the top
 * @returns {HTMLElement} the grey area
 */
function rowGrey(row) {
  const node = greyArea(ROW_GREY.x, ROW_GREY.top + row * ROW_GREY.step, ROW_GREY.width, ROW_GREY.height);
  node.style.pointerEvents = "none";
  return node;
}

/**
 * Draws the portrait of a god at its column.
 * @param {object} context game context with the image tags
 * @param {number} god god id
 * @param {number} image offset of the picture in the image group
 * @returns {Promise<HTMLElement>} the portrait
 */
async function godPortrait(context, god, image) {
  const url = await tagImageUrl(context, GOD_IMAGE_GROUP, image);
  return place(el("img", { alt: "", class: "advisor-sprite", src: url ?? "" }), GOD_X + god * GOD_STEP, GOD_Y);
}

/**
 * Moves a placed node (the nodes inside a button are placed relative to it).
 * @param {HTMLElement} node placed node
 * @param {number} shift pixels right and down
 */
function shiftNode(node, shift) {
  for (const key of ["--x", "--y"]) node.style.setProperty(key, Number(node.style.getPropertyValue(key)) + shift);
}

/** Border around the chosen god's portrait. */
function chosenBorder(god) {
  return border(GOD_X + god * GOD_STEP - 4, GOD_Y - 4, GOD_BORDER_WIDTH, GOD_BORDER_HEIGHT, true);
}

/**
 * Name, cost and, for the grand festival, its beer of one size row (AdvisorFestivalCostsLive): the cost follows the
 * name at the pen, the beer count follows the grand cost.
 * @param {object} context game context with the texts and the fonts
 * @param {object} city the player record
 * @param {{size: number, entry: number, y: number}} row the size row
 * @param {boolean} overBuilding whether the window lies over the building window
 * @returns {Promise<HTMLElement[]>} the row's text nodes
 */
async function sizeRowText(context, city, row, overBuilding) {
  const cost = city.festivalCosts[row.size - 1];
  const name = runText(context, FESTIVAL_GROUP, row.entry);
  const word = (plural) => runText(context, AMOUNT_TEXTS, COST_ENTRY + (plural ? 1 : 0));
  const y = row.y + ROW_TEXT_DROP;
  const nodes = await penLine(context, ROW_TEXT_X, y, [{ text: name }, { amount: { value: cost, word } }], "Black");
  if (row.size !== Festival.grand) return nodes;
  // The amount restarts the native text width, and the grand row adds its name width once more: the beer count starts
  // 10 pixels right of the row text plus the name and the amount widths, the beer word after the count.
  const tag = GameFont.Black;
  const digits = String(Math.abs(cost));
  const amountWidth = await context.fonts.penAdvance(`${cost < 0 ? "-" : " "}${digits}`, tag)
    + await context.fonts.penAdvance(word(cost !== 1 && cost !== -1), tag);
  const nameWidth = await context.fonts.penAdvance(name, tag);
  const beerX = ROW_TEXT_X + BEER_SHIFT + nameWidth + amountWidth;
  if (overBuilding) {
    const beer = city.festivalGrandBeer ?? 0;
    const beerWord = (plural) => runText(context, AMOUNT_TEXTS, BEER_AMOUNT_ENTRY + (plural ? 1 : 0));
    nodes.push(...await penLine(context, beerX, y, [{ amount: { value: beer, word: beerWord } }], "Black"));
    const beerWidth = await context.fonts.penAdvance(`${beer < 0 ? "-" : " "}${Math.abs(beer)}`, tag)
      + await context.fonts.penAdvance(beerWord(beer !== 1 && beer !== -1), tag);
    nodes.push(await sprite(context, RESOURCE_IMAGE_GROUP, BEER_ENTRY, beerX + beerWidth, row.y + BEER_IMAGE_DROP));
    return nodes;
  }
  nodes.push(...await penLine(context, beerX, y,
    [{ number: city.festivalGrandBeer ?? 0 }, { text: gameText(context, BEER_TEXTS, BEER_ENTRY) }], "Black"));
  return nodes;
}

/**
 * Opens the festival window over the city. While a festival cannot be planned the native popup explains why (no
 * festival square, or debt) and the window stays shut; a running festival shows nothing.
 * @param {object} context game context with texts and the image tags
 * @param {object} state city state of the simulation
 * @param {Function} [onChanged] called after a festival was held, to redraw the advisor
 * @param {boolean} [overBuilding] true when the window opens from the building window of a festival square
 * @returns {Promise<void>} resolves when the window closes
 */
export async function openFestivalWindow(context, state, onChanged, overBuilding = false) {
  if (!canPlanFestival(state).ok) {
    const popup = festivalBlockPopup(state);
    if (popup !== null) await familyPopup(context, popup, { buttons: 0 });
    return;
  }
  const { texts } = context;
  const city = state.city;
  const plain = [];
  const chosen = [];
  for (let god = 0; god < GOD_COUNT; god += 1) {
    plain.push(await godPortrait(context, god, GOD_PLAIN_FIRST + god));
    chosen.push(await godPortrait(context, god, GOD_CHOSEN_FIRST + god));
  }
  const rowTexts = [];
  for (const row of SIZE_ROWS) rowTexts.push(await sizeRowText(context, city, row, overBuilding));
  const buttons = [];
  for (const [name, { tag, offset, tip, label }] of Object.entries(BUTTONS)) {
    const node = await imageButton(context, { tag, offset }, label, () => {});
    node.dataset.tipImage = String(tip);
    buttons.push([name, node]);
  }
  await nativeWindow((redraw, close) => {
    const debt = city.treasury <= FESTIVAL_DEBT_LIMIT;
    const godStatus = state.godConfig?.godStatus ?? [];
    const nodes = [place(el("div", { class: "panel" }), PANEL.x, PANEL.y, PANEL.width, PANEL.height)];
    // A disabled god that is chosen moves the choice on to the next god (AdvisorFestivalDialogLive).
    for (let god = 0; god < GOD_COUNT; god += 1) {
      if (!godStatus[god] && city.festivalGodChoice === god) city.festivalGodChoice = god + 1;
    }
    const choice = city.festivalGodChoice;
    if (choice >= 0 && choice < GOD_COUNT) {
      nodes.push(centred(PANEL.x, TITLE_Y, PANEL.width, [texts.get(FESTIVAL_GROUP, TITLE_ENTRY + choice)], "Title"));
    }
    nodes.push(text(SIZE_LABEL.x, SIZE_LABEL.y, [texts.get(FESTIVAL_GROUP, SIZE_LABEL_ENTRY + city.festivalSizeChoice)], "Black"));
    SIZE_ROWS.forEach((row, i) => {
      const refused = debt || (row.size === Festival.grand && Boolean(city.festivalGrandUnavailable));
      const frame = border(ROW_X, row.y, ROW_WIDTH, ROW_HEIGHT);
      // Each size row is a button holding its border, name, cost and the grand festival's beer.
      const node = hold(place(el("button", {
        type: "button", class: "plain", disabled: refused,
        onclick: () => {
          if (selectFestivalSize(state, row.size)) redraw();
        },
      }), ROW_X, row.y, ROW_WIDTH, ROW_HEIGHT),
      frame, ...rowTexts[i]);
      node.addEventListener("pointerenter", () => frame.classList.add("focused"));
      node.addEventListener("pointerleave", () => frame.classList.remove("focused"));
      nodes.push(node);
    });
    if (debt) {
      for (let i = 0; i < SIZE_ROWS.length; i += 1) {
        nodes.push(rowGrey(i));
      }
    } else {
      SIZE_ROWS.forEach((row, i) => {
        // Only the window over the building window greys the sizes the treasury cannot pay for.
        const poor = overBuilding && city.treasury < city.festivalCosts[row.size - 1];
        if (poor || (row.size === Festival.grand && city.festivalGrandUnavailable)) {
          nodes.push(rowGrey(i));
        }
      });
    }
    // Each god is a button holding its portrait and, when chosen, the border around it; a disabled god is greyed.
    for (let god = 0; god < GOD_COUNT; god += 1) {
      const enabled = Boolean(godStatus[god]);
      const isChosen = enabled && god === city.festivalGodChoice;
      nodes.push(hold(place(el("button", {
        type: "button", class: "plain", "data-tip-focus": god + 1,
        onclick: () => {
          if (selectFestivalGod(state, god)) redraw();
        },
      }), GOD_X + god * GOD_STEP, GOD_Y, GOD_BUTTON.width, GOD_BUTTON.height),
      isChosen ? chosen[god] : plain[god],
      isChosen ? chosenBorder(god) : null,
      enabled ? null : greyArea(GOD_X + god * GOD_STEP + GOD_GREY.dx, GOD_Y + GOD_GREY.dy, GOD_GREY.width, GOD_GREY.height)));
    }
    const actions = {
      help: () => void openMessageType(context, state, FESTIVAL_HELP_MESSAGE),
      back: () => close(),
      cancel: () => close(),
      hold: () => {
        if (!holdFestival(state)) return;
        close();
        onChanged?.();
      },
    };
    for (const [name, node] of buttons) {
      node.onclick = actions[name];
      const { x, y, width, height } = BUTTONS[name];
      nodes.push(place(node, x, y, width, height));
    }
    if (!overBuilding) for (const node of nodes) shiftNode(node, ADVISOR_SHIFT);
    return nodes;
  }, () => {}, "festival-window");
}
