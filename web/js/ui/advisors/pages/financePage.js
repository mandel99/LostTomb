/**
 * Finance advisor page (FinanceAdvisorDrawLive in FinanceAdvisorLive.c): the treasury and tax rate, the
 * tax forecast and coverage, and the table of last-year and current-year income and expenses.
 */
import { panel, innerPanel, border, sprite, text, gameText } from "../advisorPage.js";

/** Text groups of the page and the amount suffix (Db). */
const TEXTS = 60;
const DEBEN = "Db";
/** Image tag of the advisor portraits (the native advisor image base) and the portrait offset. */
const ImageTag = Object.freeze({ Portraits: 397 });
const PORTRAIT = 10;
/** Font names of the native font indexes (FontNormal, FontHeading, FontHighlight, FontTitle). */
const Font = Object.freeze({ Normal: "Black", Heading: "Heading", Highlight: "Red", Title: "Title" });
/** Columns of the income table: the labels, the previous-year and the current-year amounts. */
const LABEL_X = 80;
const PREVIOUS_X = 290;
const CURRENT_X = 430;
/** Rules under the table: their y positions and the two column spans (from x to x). */
const RULE_YS = Object.freeze([198, 345]);
const RULE_SPANS = Object.freeze([[280, 350], [420, 490]]);
const TAX_RATE_REDUCTION = 5;

/**
 * Tax rate shown on the page: the temple complex lowers it by five points, never below zero.
 * @param {number} taxRate the player's tax rate
 * @param {boolean} templeComplexActive true when a temple complex of the player stands
 * @returns {number} the effective tax rate
 */
export function effectiveTaxRate(taxRate, templeComplexActive) {
  const rate = taxRate ?? 0;
  return templeComplexActive ? Math.max(0, rate - TAX_RATE_REDUCTION) : rate;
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
 * Money text: the amount in deben with its suffix.
 * @param {number} value the amount
 * @returns {string} the amount followed by the suffix
 */
export function debenText(value) {
  return `${value ?? 0} ${DEBEN}`;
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
 * Draws the finance page. `data.state.city` is the player record and `data.info` the scenario info.
 * `data.templeComplexActive` tells whether the player's temple complex stands (it lowers the tax rate).
 * @param {object} context the port context with the texts
 * @param {object} data the page data `{ state, info, parsed, redraw }`
 * @returns {Promise<object[]>} the page nodes
 */
export async function financePage(context, data) {
  const city = data.state?.city ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const tax = effectiveTaxRate(city.taxRate, data.templeComplexActive === true);
  const treasury = city.treasury ?? 0;
  const nodes = [
    panel(0, 0, 40, 27),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(60, 12, t(0), Font.Title),
    innerPanel(64, 48, 34, 4),
    text(70, 53, [treasury < 0 ? t(3) : t(2), " ", debenText(Math.abs(treasury))], treasury < 0 ? Font.Highlight : Font.Heading),
    text(70, 76, t(1), Font.Heading),
    text(240, 76, [city.taxRate ?? 0, "%", " ", t(4), " ", debenText(city.taxForecast ?? 0)], Font.Heading),
    text(70, 98, [city.taxCoverage?.[2] ?? 0, "%", " ", t(5)], Font.Heading),
    text(365, 98, [uncollectedTaxes(city), " db", " ", t(23)], Font.Heading),
    text(270, 125, t(6), Font.Normal),
    text(400, 125, t(7), Font.Normal),
  ];
  for (const row of ROWS) {
    nodes.push(text(LABEL_X, row.y, t(row.entry), Font.Normal));
    if (row.entry === 14) nodes.push(text(LABEL_X + 150, row.y, [tax, "%"], Font.Normal));
    nodes.push(text(PREVIOUS_X, row.y, String(city[row.previous] ?? 0), Font.Normal));
    nodes.push(text(CURRENT_X, row.y, String(city[row.current] ?? 0), Font.Normal));
  }
  for (const y of RULE_YS) {
    for (const [from, to] of RULE_SPANS) nodes.push(border(from, y, to - from, 1));
  }
  return nodes;
}
