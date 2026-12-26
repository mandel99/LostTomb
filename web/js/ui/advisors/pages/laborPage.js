/**
 * Labor advisor page (LaborAdvisorDraw and LaborAdvisorDrawCategories in AdvisorWindows.c): the employment
 * and wage summary, the column headings and the nine labor categories with their needed and assigned
 * workers and priority marks.
 */
import { el, hold, place } from "../../dom.js";
import { panel, innerPanel, border, sprite, text, centred, gameText, runText, penLine } from "../advisorPage.js";
import { locateRuntimeImage } from "../../../core/startup.js";
import { holdable } from "../../holdRepeat.js";

/** Text group of the page. */
const TEXTS = 50;
/** Image tags: the advisor portraits and the labor priority marks. */
const ImageTag = Object.freeze({ Portraits: 397, Priority: 363 });
/** Offset of the labor advisor's portrait in its image group. */
const PORTRAIT = 0;
/** Text entries (TEXTS group) of the summary and headings. */
const Entry = Object.freeze({
  Title: 0, Employed: 12, FreeWorkers: 13, Wages: 14, Deben: 15, WagesKingdom: 18, WagesForecast: 19,
  HeadingEmployed: 21, HeadingNeeded: 22, HeadingAssigned: 23, HeadingPriority: 24,
});
/** Font names of the native advisor font indexes: FontNormal is the Black font, FontHeading the White font, FontHighlight the Red font. */
const NORMAL_FONT = "Black";
const HEADING_FONT = "White";
const HIGHLIGHT_FONT = "Red";
/** Runtime images of the wage arrows (up and down; the picture before each one is the pressed state). */
const ArrowImage = Object.freeze({ Up: 16, Down: 18 });
/** Wage arrows (SquareButtonRecord rows): the down arrow at the left, the up arrow at the right. */
const WAGE_ARROWS = Object.freeze([
  { image: ArrowImage.Down, x: 158, width: 18, step: -1, label: "Lower wages" },
  { image: ArrowImage.Up, x: 182, width: 16, step: 1, label: "Raise wages" },
]);
const WAGE_ARROW_TOP = 354;
const WAGE_ARROW_HEIGHT = 24;
/** Priority popup (LaborPriorityPopupDraw): the panel, the nine rank squares, the clear bar and the hint. */
const POPUP_LEFT = 160;
const POPUP_TOP = 176;
const POPUP_WIDTH = 320;
const POPUP_HEIGHT = 144;
const POPUP_TITLE_TOP = 185;
const RANK_COUNT = 9;
const RANK_LEFT = 178;
const RANK_STEP = 32;
const RANK_TOP = 221;
const RANK_SIZE = 27;
const RANK_LABEL_TOP = 224;
const CLEAR_LEFT = 180;
const CLEAR_TOP = 256;
const CLEAR_WIDTH = 280;
const CLEAR_HEIGHT = 25;
const CLEAR_TEXT_TOP = 263;
const HINT_TOP = 296;
/** Generic button focus of the popup: the clear bar is 1, the enabled ranks follow from 2 (LaborPriorityPopupDrawFocus). */
const CLEAR_FOCUS = 1;
const RANK_FOCUS_FIRST = 2;
/** Text entries of the priority popup (TEXTS group) and of the hint (group 13). */
const PopupEntry = Object.freeze({ Title: 25, Clear: 26, FirstRank: 27 });
const HINT_GROUP = 13;
const HINT_ENTRY = 3;
/** Opacity of the cover over unavailable ranks in the popup. */
const COVER_STYLE = "background:rgba(0,0,0,0.5)";
const CLICK_STYLE = "background:none;border:0;padding:0;cursor:pointer";
/** Suffix after the forecast payroll (debenText). */
const DEBEN_SUFFIX = " Db";
/** Closing suffix after the kingdom wage (spaceCloseText). */
const PAREN_SUFFIX = " )";
/** Closing suffix after the unemployment rate (percentCloseText). */
const PERCENT_CLOSE_SUFFIX = "%)";
/** Number of labor categories and the vertical step between their rows. */
const CATEGORY_COUNT = 9;
const CATEGORY_STEP = 25;
/** Page geometry in pixels (window origin at 0, 0). */
const PANEL_WIDTH = 40;
const PANEL_HEIGHT = 26;
const CATEGORY_LEFT = 40;
const CATEGORY_WIDTH = 560;
const CATEGORY_HEIGHT = 22;
const CATEGORY_BOX_TOP = 77;
const CATEGORY_TEXT_TOP = 82;
const PRIORITY_LEFT = 70;
const PRIORITY_TEXT_LEFT = 90;
const NAME_LEFT = 170;
const NEEDED_LEFT = 410;
const ASSIGNED_LEFT = 510;
const LIST_PANEL_LEFT = 32;
const LIST_PANEL_TOP = 70;
const LIST_PANEL_WIDTH = 36;
const LIST_PANEL_HEIGHT = 15;
const SUMMARY_TOP = 320;
/** Left edges of the summary line: the employed workers and their label, then the runs after them (the carried text width is added to each). */
const SUMMARY_LEFT = 32;
const SUMMARY_REST_LEFT = 50;
const WAGE_TOP = 359;
const WAGE_LABEL_LEFT = 70;
const WAGE_LEFT = 230;
const FORECAST_TOP = 390;
const FORECAST_LEFT = 64;
const COLUMN_LEFT = 60;
const COLUMN_TOP = 56;

/**
 * Top of the category row `index` in window pixels, the rows stepping down from the first category box.
 * @param {number} index category index from 0
 * @returns {number} top of the row's box
 */
export function categoryRowTop(index) {
  return CATEGORY_BOX_TOP + index * CATEGORY_STEP;
}

/**
 * Font of the assigned-workers figure: highlighted while the assigned count differs from the demand
 * (the native chooses FontHighlight in that case).
 * @param {number} assigned workers assigned to the category
 * @param {number} demand workers the category needs
 * @returns {string} game font name for the figure
 */
export function assignedFont(assigned, demand) {
  return assigned !== demand ? HIGHLIGHT_FONT : HEADING_FONT;
}

/**
 * Category records of the player, padded to CATEGORY_COUNT with empty records so every row is drawn.
 * @param {object} city player record (`laborCategories` entries carry demand, allocated and priority)
 * @returns {Array<{demand:number, allocated:number, priority:number}>} one record per category row
 */
export function laborCategories(city) {
  const list = city.laborCategories ?? [];
  return Array.from({ length: CATEGORY_COUNT }, (_, index) => ({
    demand: list[index]?.demand ?? 0,
    allocated: list[index]?.allocated ?? 0,
    priority: list[index]?.priority ?? 0,
  }));
}

/**
 * Picture of a runtime image (the wage arrows) by its runtime id, or "" when it is not loaded.
 * @param {object} context render context with the runtime image table and sprites
 * @param {number} id runtime image id
 * @returns {Promise<string>} image URL
 */
async function runtimePicture(context, id) {
  const location = locateRuntimeImage(context.runtimeImages, id);
  return location ? ((await context.sprites.imageUrl(location.library, location.imageIndex)) ?? "") : "";
}

/**
 * Transparent click target over a box of the page (the native generic button rectangles).
 * @param {number} x left edge in window pixels
 * @param {number} y top edge in window pixels
 * @param {number} width width in pixels
 * @param {number} height height in pixels
 * @param {string} label accessible name
 * @param {Function} onclick handler run on click
 * @param {number} [focus] generic button focus the hover tooltip rules read (data-tip-focus), 0 for none
 * @returns {HTMLElement} the button placed on the box; hold() puts the box's drawing inside it
 */
function clickTarget(x, y, width, height, label, onclick, focus = 0) {
  const node = el("button", { type: "button", "aria-label": label, onclick });
  if (focus) node.dataset.tipFocus = String(focus);
  node.style.cssText = CLICK_STYLE;
  return place(node, x, y, width, height);
}

/**
 * Wage arrow buttons (SquareButtonRecord rows of the labor page). The primary parameter 1 lowers the wage and 0 raises it.
 * @param {object} context render context
 * @param {object} data page data with the labor actions
 * @returns {Promise<HTMLElement[]>} the two arrow buttons
 */
async function wageArrows(context, data) {
  return Promise.all(WAGE_ARROWS.map(async (arrow) => {
    const picture = el("img", { alt: "", src: await runtimePicture(context, arrow.image) });
    const node = el("button", { type: "button", class: "image-button", "aria-label": arrow.label,
      onclick: () => data.laborActions?.changeWage(arrow.step) }, picture);
    return place(holdable(node), arrow.x, WAGE_ARROW_TOP, arrow.width, WAGE_ARROW_HEIGHT);
  }));
}

/**
 * Priority popup over the labor page (LaborPriorityPopupDraw): the title, the nine rank squares (the ranks above
 * the popup limit are covered), the clear bar and the hint. Right click closes it.
 * @param {object} context render context with the texts
 * @param {object} data page data with `laborPopup` and the labor actions
 * @returns {Promise<HTMLElement[]>} the popup nodes
 */
async function priorityPopup(context, data) {
  const t = (entry) => gameText(context, TEXTS, entry);
  const { limit } = data.laborPopup;
  const frame = panel(POPUP_LEFT, POPUP_TOP, POPUP_WIDTH / 16, POPUP_HEIGHT / 16);
  // The popup is its own native window for the hover tooltips (WindowLaborPriority).
  frame.dataset.tipPopup = "laborPriority";
  const nodes = [frame, centred(POPUP_LEFT, POPUP_TITLE_TOP, POPUP_WIDTH, t(PopupEntry.Title), "Title")];
  for (let rank = 0; rank < RANK_COUNT; rank += 1) {
    const x = RANK_LEFT + rank * RANK_STEP;
    const enabled = rank < limit;
    const square = [border(x, RANK_TOP, RANK_SIZE, RANK_SIZE), centred(x, RANK_LABEL_TOP, RANK_SIZE, t(PopupEntry.FirstRank + rank), "Title")];
    // An allowed rank is a button holding its square and number; the ranks above the limit are covered.
    if (enabled) nodes.push(hold(clickTarget(x, RANK_TOP, RANK_SIZE, RANK_SIZE, `Priority ${rank + 1}`,
      () => data.laborActions?.setPriority(rank + 1), RANK_FOCUS_FIRST + rank), ...square));
    else nodes.push(...square, place(el("div", { style: COVER_STYLE }), x + 1, RANK_TOP + 1, RANK_SIZE - 2, RANK_SIZE - 2));
  }
  nodes.push(hold(clickTarget(CLEAR_LEFT, CLEAR_TOP, CLEAR_WIDTH, CLEAR_HEIGHT, "Clear priority",
    () => data.laborActions?.setPriority(0), CLEAR_FOCUS),
  border(CLEAR_LEFT, CLEAR_TOP, CLEAR_WIDTH, CLEAR_HEIGHT),
  centred(CLEAR_LEFT, CLEAR_TEXT_TOP, CLEAR_WIDTH, t(PopupEntry.Clear), "Black")));
  nodes.push(centred(POPUP_LEFT, HINT_TOP, POPUP_WIDTH, gameText(context, HINT_GROUP, HINT_ENTRY), "Black"));
  return nodes;
}

/**
 * Draws the labor page. `data.state.city` is the player record (labor figures and categories),
 * `data.state.laborSelected` the highlighted category index and `data.wageBonus` the temple wage bonus.
 * A click on a sector row opens the priority popup (`data.laborPopup`); the wage arrows call `data.laborActions`.
 * @param {object} context render context with the texts and image lookups
 * @param {{state: object, info: object, parsed: object}} data advisor data
 * @returns {Promise<Array>} nodes placed in the advisor area
 */
export async function laborPage(context, data) {
  const city = data.state?.city ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  /** Stored text of an entry with the spaces at its ends, which the pen of the runs after it counts. */
  const run = (entry) => runText(context, TEXTS, entry);
  const bonus = data.wageBonus ?? 0;
  const selected = data.state?.laborSelected ?? -1;
  const popup = data.laborPopup ?? null;
  const summary = await penLine(context, SUMMARY_LEFT, SUMMARY_TOP, [
    { number: city.laborEmployed ?? 0 }, { text: run(Entry.Employed) }, { shift: SUMMARY_REST_LEFT - SUMMARY_LEFT },
    { number: city.laborFreeWorkers ?? 0 }, { text: run(Entry.FreeWorkers) },
    { number: city.unemploymentRate ?? 0, suffix: PERCENT_CLOSE_SUFFIX },
  ], NORMAL_FONT);
  const wage = await penLine(context, WAGE_LEFT, WAGE_TOP, [
    { number: city.wageRate ?? 0 }, { text: run(Entry.Deben) }, { text: run(Entry.WagesKingdom) },
    { number: (city.wageRateKingdom ?? 0) + bonus, suffix: PAREN_SUFFIX },
  ], HEADING_FONT);
  const forecast = await penLine(context, FORECAST_LEFT, FORECAST_TOP, [
    { text: run(Entry.WagesForecast) }, { number: city.wagesForecast ?? 0, suffix: DEBEN_SUFFIX },
  ], NORMAL_FONT);
  const nodes = [
    panel(0, 0, PANEL_WIDTH, PANEL_HEIGHT),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(60, 12, t(Entry.Title), "Title"),
    text(COLUMN_LEFT, COLUMN_TOP, t(Entry.HeadingEmployed)),
    text(NAME_LEFT, COLUMN_TOP, t(Entry.HeadingNeeded)),
    text(400, COLUMN_TOP, t(Entry.HeadingAssigned)),
    text(500, COLUMN_TOP, t(Entry.HeadingPriority)),
    ...summary,
    innerPanel(64, 350, 32, 2),
    text(WAGE_LABEL_LEFT, WAGE_TOP, t(Entry.Wages), HEADING_FONT),
    ...wage,
    ...forecast,
    innerPanel(LIST_PANEL_LEFT, LIST_PANEL_TOP, LIST_PANEL_WIDTH, LIST_PANEL_HEIGHT),
  ];
  for (const [index, category] of laborCategories(city).entries()) {
    const top = categoryRowTop(index);
    const row = [
      border(CATEGORY_LEFT, top, CATEGORY_WIDTH, CATEGORY_HEIGHT, index === selected),
      text(NAME_LEFT, top + 5, t(index + 1), HEADING_FONT),
      ...await penLine(context, NEEDED_LEFT, top + 5, [{ number: category.demand }], HEADING_FONT),
      ...await penLine(context, ASSIGNED_LEFT, top + 5, [{ number: category.allocated }], assignedFont(category.allocated, category.demand)),
    ];
    if (category.priority !== 0) {
      row.push(
        await sprite(context, ImageTag.Priority, 0, PRIORITY_LEFT, top + 3),
        ...await penLine(context, PRIORITY_TEXT_LEFT, top + 5, [{ number: category.priority }], HEADING_FONT),
      );
    }
    // The sector row is one button holding its border, texts and priority mark; under the popup it is only drawn.
    if (popup) nodes.push(...row);
    else nodes.push(hold(clickTarget(CATEGORY_LEFT, top, CATEGORY_WIDTH, CATEGORY_HEIGHT, `Sector ${index + 1}`,
      () => data.laborActions?.openPriority(index)), ...row));
  }
  if (popup) nodes.push(...(await priorityPopup(context, data)));
  else nodes.push(...(await wageArrows(context, data)));
  return nodes;
}
