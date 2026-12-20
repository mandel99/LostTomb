/**
 * Labor advisor page (LaborAdvisorDraw and LaborAdvisorDrawCategories in AdvisorWindows.c): the employment
 * and wage summary, the column headings and the nine labor categories with their needed and assigned
 * workers and priority marks.
 */
import { panel, innerPanel, border, sprite, text, gameText } from "../advisorPage.js";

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
/** Font names of the native advisor font indexes: FontHeading is the White font, FontHighlight the Red font. */
const HEADING_FONT = "White";
const HIGHLIGHT_FONT = "Red";
/** Suffix after the forecast payroll (debenText). */
const DEBEN_SUFFIX = " Db";
/** Closing suffix after the kingdom wage (spaceCloseText). */
const PAREN_SUFFIX = " )";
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
const WAGE_TOP = 359;
const FORECAST_TOP = 390;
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
 * Draws the labor page. `data.state.city` is the player record (labor figures and categories),
 * `data.state.laborSelected` the highlighted category index and `data.wageBonus` the temple wage bonus.
 * @param {object} context render context with the texts and image lookups
 * @param {{state: object, info: object, parsed: object}} data advisor data
 * @returns {Promise<Array>} nodes placed in the advisor area
 */
export async function laborPage(context, data) {
  const city = data.state?.city ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const bonus = data.wageBonus ?? 0;
  const selected = data.state?.laborSelected ?? -1;
  const nodes = [
    panel(0, 0, PANEL_WIDTH, PANEL_HEIGHT),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(60, 12, t(Entry.Title), "Title"),
    text(COLUMN_LEFT, COLUMN_TOP, t(Entry.HeadingEmployed)),
    text(NAME_LEFT, COLUMN_TOP, t(Entry.HeadingNeeded)),
    text(400, COLUMN_TOP, t(Entry.HeadingAssigned)),
    text(500, COLUMN_TOP, t(Entry.HeadingPriority)),
    text(32, SUMMARY_TOP, [city.laborEmployed ?? 0, " ", t(Entry.Employed), "   ", city.laborFreeWorkers ?? 0, " ", t(Entry.FreeWorkers), "   ", city.unemploymentRate ?? 0, "%)"]),
    innerPanel(64, 350, 32, 2),
    text(70, WAGE_TOP, t(Entry.Wages), HEADING_FONT),
    text(230, WAGE_TOP, [city.wageRate ?? 0, " ", t(Entry.Deben), " ", t(Entry.WagesKingdom), " ", (city.wageRateKingdom ?? 0) + bonus, PAREN_SUFFIX], HEADING_FONT),
    text(64, FORECAST_TOP, [t(Entry.WagesForecast), " ", city.wagesForecast ?? 0, DEBEN_SUFFIX]),
    innerPanel(LIST_PANEL_LEFT, LIST_PANEL_TOP, LIST_PANEL_WIDTH, LIST_PANEL_HEIGHT),
  ];
  laborCategories(city).forEach((category, index) => {
    const top = categoryRowTop(index);
    nodes.push(
      border(CATEGORY_LEFT, top, CATEGORY_WIDTH, CATEGORY_HEIGHT, index === selected),
      text(NAME_LEFT, top + 5, t(index + 1), HEADING_FONT),
      text(NEEDED_LEFT, top + 5, category.demand, HEADING_FONT),
      text(ASSIGNED_LEFT, top + 5, category.allocated, assignedFont(category.allocated, category.demand)),
    );
    if (category.priority !== 0) {
      nodes.push(
        sprite(context, ImageTag.Priority, 0, PRIORITY_LEFT, top + 3),
        text(PRIORITY_TEXT_LEFT, top + 5, category.priority, HEADING_FONT),
      );
    }
  });
  return nodes;
}
