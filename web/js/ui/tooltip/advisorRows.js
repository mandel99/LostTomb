/**
 * Hover focus of the advisor pages: the generic button rows and square arrows the original tests the pointer
 * against (LaborBindInputs in game/platform/WindowsAdvisors.c, the tables at the native page buttons). Coordinates
 * are game pixels in the 640 x 480 area; a row is [left, top, right, bottom] and holds the pointer from left and top
 * up to, not including, right and bottom (GenericButtonsGetFocus).
 */

/** Advisor ids (AdvisorIds.h). */
const Advisor = Object.freeze({ Labor: 1, Military: 2, Navy: 3, Political: 4, Ratings: 5, Trade: 6, Population: 7, Religion: 11 });

/** Builds `count` rows stepping down by `step` from a first row. */
const stack = (left, top, right, bottom, step, count) =>
  Array.from({ length: count }, (_, index) => [left, top + step * index, right, bottom + step * index]);

/** Company or ship rows of the military pages: go to, return, kingdom service for each of six, then the page and empire buttons. */
const fleetRows = () => [
  ...Array.from({ length: 6 }, (_, row) => [0, 1, 2].map((column) => [440 + 60 * column, 83 + 44 * row, 470 + 60 * column, 113 + 44 * row])).flat(),
  [532, 347, 612, 395],
  [545, 35, 620, 70],
];

/** The generic rows of each advisor page, in the native order (the focus is the 1-based index of the first row that holds the pointer). */
export const ADVISOR_ROWS = Object.freeze({
  [Advisor.Labor]: stack(40, 77, 600, 99, 25, 9),
  [Advisor.Military]: fleetRows(),
  [Advisor.Navy]: fleetRows(),
  [Advisor.Political]: [
    [320, 353, 570, 373], [70, 393, 570, 413], [320, 332, 570, 352], ...stack(38, 96, 598, 136, 42, 5),
  ],
  [Advisor.Ratings]: Array.from({ length: 4 }, (_, index) => [80 + 120 * index, 286, 200 + 120 * index, 352]),
  [Advisor.Population]: [[503, 61, 607, 116], [503, 161, 607, 216]],
  [Advisor.Religion]: stack(40, 67, 568, 106, 40, 5),
});

/** Square arrow buttons of the pages that have them: [left, top, size] (SquareButtonsGetFocus). */
export const ADVISOR_ARROWS = Object.freeze({
  [Advisor.Labor]: [[158, 354, 24], [182, 354, 24]],
  /** The tax arrows of the finance advisor. */
  12: [[180, 70, 24], [204, 70, 24]],
});

/** First id of the arrow focus (the native tax and wage arrows number their buttons from 10). */
const FIRST_ARROW_ID = 10;

/** Trade list: rows listed at most, row step and the first row's top (ResourceListDrawLive, resourceRows). */
const TRADE_LIST_ROWS = 15;
const TRADE_ROW_STEP = 22;
const TRADE_ROW_TOP = 56;
const TRADE_ROW_HEIGHT = 20;
/** The luxury marker row spans these pixels to the right of the list; it sits at the row of the luxury goods. */
const TRADE_MARKER_LEFT = 506;
const TRADE_MARKER_RIGHT = 606;

/**
 * Generic rows of the trade advisor: the price filter button, the back button, the luxury marker row and one row for
 * each listed resource. The marker row has no height until the list draws a luxury goods row with several kinds
 * (the native marker cells hold its top and bottom; the draw clears them first).
 * @param {number} listed number of resources in the list (rows hit-tested: up to 15)
 * @param {number | null} luxuryRow zero-based visible row of the luxury goods with several kinds, or null
 * @returns {number[][]} rows as [left, top, right, bottom]
 */
export function tradeAdvisorRows(listed, luxuryRow) {
  const marker = luxuryRow === null
    ? [TRADE_MARKER_LEFT, 0, TRADE_MARKER_RIGHT, 0]
    : [TRADE_MARKER_LEFT, luxuryRow * TRADE_ROW_STEP + TRADE_ROW_TOP, TRADE_MARKER_RIGHT, luxuryRow * TRADE_ROW_STEP + TRADE_ROW_TOP + TRADE_ROW_HEIGHT];
  const rows = [[400, 398, 600, 421], [150, 398, 350, 421], marker, ...stack(26, TRADE_ROW_TOP, 506, TRADE_ROW_TOP + TRADE_ROW_HEIGHT, TRADE_ROW_STEP, TRADE_LIST_ROWS)];
  return rows.slice(0, Math.min(listed, TRADE_LIST_ROWS) + 3);
}

/**
 * Finds the generic focus of a point.
 * @param {number} advisor advisor id of the open page
 * @param {number} x pointer x in the 640 x 480 area
 * @param {number} y pointer y in the 640 x 480 area
 * @param {{trade?: {listed: number, luxuryRow: number | null}}} [page] state of the open page (the trade list)
 * @returns {number} 1-based index of the first row that holds the point, or 0
 */
export function advisorFocus(advisor, x, y, page = {}) {
  const rows = advisor === Advisor.Trade && page.trade ? tradeAdvisorRows(page.trade.listed, page.trade.luxuryRow) : (ADVISOR_ROWS[advisor] ?? []);
  const index = rows.findIndex(([left, top, right, bottom]) => left <= x && x < right && top <= y && y < bottom);
  return index + 1;
}

/**
 * Finds the arrow focus of a point.
 * @param {number} advisor advisor id of the open page
 * @param {number} x pointer x in the 640 x 480 area
 * @param {number} y pointer y in the 640 x 480 area
 * @returns {number} the id of the arrow under the point (10 and up), or 0
 */
export function advisorArrowFocus(advisor, x, y) {
  const arrows = ADVISOR_ARROWS[advisor] ?? [];
  const index = arrows.findIndex(([left, top, size]) => left <= x && x < left + size && top <= y && y < top + size);
  return index < 0 ? 0 : FIRST_ARROW_ID + index;
}
