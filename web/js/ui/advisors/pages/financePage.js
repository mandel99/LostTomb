/**
 * Finance advisor page (FinanceAdvisorDrawLive in FinanceAdvisorLive.c): the treasury and tax rate, the
 * tax forecast and coverage, and the table of last-year and current-year income and expenses.
 */
import { BLOCK, panel, innerPanel, penLine, runText, sprite, text, gameText } from "../advisorPage.js";
import { el, place } from "../../dom.js";
import { GameFont } from "../../gameFont.js";
import { runtimeImageUrl } from "../../runtimeImage.js";
import { buildingGroupIndex } from "../../buildingInfo/walkerPhrase.js";
import { holdable } from "../../holdRepeat.js";

/** Text groups of the page and the amount suffix (Db). */
const TEXTS = 60;
const DEBEN = "db";
const AMOUNT_TEXTS = 8;
/** Row of the interest, whose label names the rate behind it, and the group index of a temple complex of Ra. */
const INTEREST_ENTRY = 14;
const RA_GROUP = 1;
/** Bottom edge of the treasury panel drawn again lower (FinanceSeparator): its place, length and inner panel tiles. */
const STRIP = Object.freeze({ x: 64, y: 104, blocks: 34, left: 42, middle: 43, tiles: 5, right: 48 });
/** Image tag of the advisor portraits (the native advisor image base) and the portrait offset. */
const ImageTag = Object.freeze({ Portraits: 397, InnerPanel: 402 });
const PORTRAIT = 10;
/** Font names of the native font indexes (FontNormal, FontHeading, FontHighlight, FontTitle). */
const Font = Object.freeze({ Normal: "Black", Heading: "White", Highlight: "Red", Title: "Title" });
/** Columns of the income table: the labels, the previous-year and the current-year amounts. */
const LABEL_X = 80;
const PREVIOUS_X = 290;
const CURRENT_X = 430;
/** Rules under the table: their y positions and the two column spans (from x to x). */
const RULE_YS = Object.freeze([198, 345]);
const RULE_SPANS = Object.freeze([[280, 350], [420, 490]]);
const INTEREST_RATE_REDUCTION = 5;
/** Tax arrows before the rate (infoTaxArrows at the page origin): runtime images 18 and 16, the first lowers the rate. */
const TAX_ARROWS = Object.freeze([
  { image: 18, x: 180, width: 18, step: -1, label: "Lower the tax rate" },
  { image: 16, x: 204, width: 16, step: 1, label: "Raise the tax rate" },
]);
const TAX_ARROW_TOP = 70;
const TAX_ARROW_HEIGHT = 24;

/**
 * Debt interest rate shown in the interest row: a temple complex of Ra lowers it by five points, never below zero.
 * @param {number} interestRate the scenario's debt interest rate
 * @param {boolean} templeComplexActive true when a temple complex of Ra stands
 * @returns {number} the rate shown
 */
export function shownInterestRate(interestRate, templeComplexActive) {
  const rate = interestRate ?? 0;
  return templeComplexActive ? Math.max(0, rate - INTEREST_RATE_REDUCTION) : rate;
}

/**
 * Sum of the uncollected tax amounts of the two tax bands (the debt figure of the page).
 * @param {object} city the player record
 * @returns {number} the total uncollected tax
 */
export function uncollectedTaxes(city) {
  const [first = 0, second = 0] = city.taxesUncollected ?? [];
  return first + second;
}

/**
 * Income and expense table rows: text entry, the table y, and the previous-year and current-year fields
 * (C field names of the city record).
 */
const ROWS = Object.freeze([
  { entry: 8, y: 140, previous: "taxesPreviousYear", current: "taxesCurrentYear" },
  { entry: 9, y: 155, previous: "tradeIncomePreviousYear", current: "tradeIncomeCurrentYear" },
  { entry: 20, y: 170, previous: "carriedIncomePreviousYear", current: "carriedIncomeCurrentYear" },
  { entry: 24, y: 185, previous: "goldIncomePreviousYear", current: "goldIncomeCurrentYear" },
  { entry: 10, y: 203, previous: "incomePreviousYear", current: "incomeCurrentYear" },
  { entry: 11, y: 227, previous: "tradeExpensePreviousYear", current: "tradeExpenseCurrentYear" },
  { entry: 12, y: 242, previous: "wagesPreviousYear", current: "wagesExpenseCurrentYear" },
  { entry: 13, y: 257, previous: "constructionPreviousYear", current: "constructionCurrentYear" },
  { entry: 14, y: 272, previous: "interestPreviousYear", current: "interestExpenseCurrentYear" },
  { entry: 15, y: 287, previous: "salaryPreviousYear", current: "salaryExpenseCurrentYear" },
  { entry: 16, y: 302, previous: "sundriesPreviousYear", current: "sundriesCurrentYear" },
  { entry: 21, y: 317, previous: "tributeDue", current: "provisionalTribute" },
  { entry: 22, y: 332, previous: "specialExpensesPreviousYear", current: "specialExpensesCurrentYear" },
  { entry: 17, y: 350, previous: "expensesPreviousYear", current: "expensesCurrentYear" },
  { entry: 18, y: 373, previous: "netPreviousYear", current: "netCurrentYear" },
  { entry: 19, y: 396, previous: "treasuryCopy", current: "balanceCurrentYear" },
]);

/**
 * Horizontal strip under the treasury panel (UiDrawHorizontalStrip).
 * @param {object} context game context
 * @returns {Promise<object[]>} the strip pictures
 */
function stripNodes(context) {
  return Promise.all(Array.from({ length: STRIP.blocks }, (_, block) => {
    const tile = block === 0 ? STRIP.left : block === STRIP.blocks - 1 ? STRIP.right : STRIP.middle + ((block - 1) % STRIP.tiles);
    return sprite(context, ImageTag.InnerPanel, tile, STRIP.x + block * BLOCK, STRIP.y);
  }));
}

/**
 * Tax arrow buttons of the page (WindowsCityUiTaxArrows, FinanceTaxAction).
 * @param {object} context game context
 * @param {object} data page data with the finance actions
 * @returns {Promise<HTMLElement[]>} the two arrow buttons
 */
function taxArrows(context, data) {
  return Promise.all(TAX_ARROWS.map(async (arrow) => {
    const picture = el("img", { alt: "", src: await runtimeImageUrl(context, arrow.image) });
    const node = el("button", { type: "button", class: "image-button", "aria-label": arrow.label,
      onclick: () => data.financeActions?.changeTax(arrow.step) }, picture);
    return place(holdable(node), arrow.x, TAX_ARROW_TOP, arrow.width, TAX_ARROW_HEIGHT);
  }));
}

/**
 * Draws the finance page. `data.state.city` is the player record and `data.info` the scenario info.
 * @param {object} context the port context with the texts
 * @param {object} data the page data `{ state, info, parsed, redraw }`
 * @returns {Promise<object[]>} the page nodes
 */
export async function financePage(context, data) {
  const city = data.state?.city ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const interest = shownInterestRate(data.state?.scenario?.debtInterestRate, Boolean(city.templeComplexPlaced) && buildingGroupIndex(data.state?.buildings, city.templeComplexBuildingId) === RA_GROUP);
  const treasury = city.treasury ?? 0;
  const run = (entry) => ({ text: runText(context, TEXTS, entry) });
  const debens = (value) => ({ amount: { value, word: (plural) => runText(context, AMOUNT_TEXTS, plural ? 1 : 0) } });
  const treasuryEntry = treasury < 0 ? 3 : 2;
  const treasuryFont = treasury < 0 ? Font.Highlight : Font.Heading;
  const treasuryPen = await context.fonts.penAdvance(runText(context, TEXTS, treasuryEntry), GameFont[treasuryFont]);
  const nodes = [
    panel(0, 0, 40, 27),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(60, 12, t(0), Font.Title),
    innerPanel(64, 48, 34, 4),
    ...await stripNodes(context),
    text(70, 53, t(treasuryEntry), treasuryFont),
    ...await penLine(context, 72 + treasuryPen, 53, [debens(Math.abs(treasury))], treasuryFont),
    text(70, 76, t(1), Font.Heading),
    ...await penLine(context, 240, 76, [{ percent: city.taxRate ?? 0 }, run(4), debens(city.taxForecast ?? 0)], Font.Heading),
    ...await penLine(context, 70, 98, [{ percent: city.taxCoverage?.[2] ?? 0 }, run(5)], Font.Heading),
    ...await penLine(context, 365, 98, [{ number: uncollectedTaxes(city), suffix: DEBEN }, run(23)], Font.Heading),
    ...await taxArrows(context, data),
    text(270, 125, t(6), Font.Normal),
    text(400, 125, t(7), Font.Normal),
  ];
  for (const row of ROWS) {
    const label = row.entry === INTEREST_ENTRY ? [run(row.entry), { percent: interest }] : [run(row.entry)];
    nodes.push(...await penLine(context, LABEL_X, row.y, label, Font.Normal),
      ...await penLine(context, PREVIOUS_X, row.y, [{ number: city[row.previous] ?? 0 }], Font.Normal),
      ...await penLine(context, CURRENT_X, row.y, [{ number: city[row.current] ?? 0 }], Font.Normal));
  }
  for (const y of RULE_YS) {
    for (const [from, to] of RULE_SPANS) {
      const rule = place(el("div"), from, y, to - from + 1, 1);
      rule.style.background = "black";
      nodes.push(rule);
    }
  }
  return nodes;
}
