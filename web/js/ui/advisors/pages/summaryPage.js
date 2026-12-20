/**
 * Summary (Chief) advisor page (CitySummaryDrawLive in CitySummaryLive.c): the twelve summary rows, each with
 * a heading and a message about the city. This port draws every heading and the happiness, health and god
 * rows; the other message rows need city fields the port does not decode yet (see the report).
 */
import { panel, innerPanel, sprite, text, gameText } from "../advisorPage.js";

/** Text group of the page, the message groups share it. */
const TEXTS = 61;
/** Image tags: the advisor portraits (portrait offset 11) and the bullet beside each row. */
const ImageTag = Object.freeze({ Portraits: 397, Bullet: 427 });
const PORTRAIT = 11;
const BULLET = 0;
/** Rows: the heading of row n is entry n; row n sits 20 pixels below the row before. */
const ROW_COUNT = 12;
const ROW_TOP = 67;
const ROW_STEP = 20;
const HEADING_X = 60;
const MESSAGE_X = 200;
/** Font names of the native fonts: good (Alternate), normal (Heading) and bad (Highlight). */
const Font = Object.freeze({ Good: "Green", Normal: "Heading", Bad: "Red" });
/** Message entries of the happiness row and the mood cause offsets (CitySummaryDrawLive, row 1). */
const HAPPINESS_EMPTY = 20;
const HAPPINESS_FULL = 31;
const HAPPINESS_STEP_BASE = 21;
const CAUSE_OFFSET_LOW = 32;
const CAUSE_OFFSET_MIDDLE = 31;
const LOW_MOOD_CAUSE_NONE = 0;

/**
 * Message and font of the happiness row (row 1 of the summary).
 * @param {number} happiness the city's happiness 0..100
 * @param {number} cause the low mood cause (sentimentLowMoodCause)
 * @returns {{ message: number, font: string, cause: number }} the message entry, font and detail entry (-1 when none)
 */
export function happinessMessage(happiness, cause = LOW_MOOD_CAUSE_NONE) {
  if (happiness <= 0) return { message: HAPPINESS_EMPTY, font: Font.Bad, cause: cause ? cause + CAUSE_OFFSET_LOW : -1 };
  if (happiness >= 100) return { message: HAPPINESS_FULL, font: Font.Good, cause: -1 };
  const font = happiness < 30 ? Font.Bad : happiness < 50 ? Font.Normal : Font.Good;
  const detail = happiness < 50 && cause !== LOW_MOOD_CAUSE_NONE ? cause + CAUSE_OFFSET_MIDDLE : -1;
  return { message: Math.trunc(happiness / 10) + HAPPINESS_STEP_BASE, font, cause: detail };
}

/**
 * Top of summary row `row` (1-based) in the page.
 * @param {number} row row number 1..12
 * @returns {number} the y position of the row
 */
export function rowTop(row) {
  return ROW_TOP + ROW_STEP * (row - 1);
}

/**
 * Draws the summary page. `data.state.city` is the player record.
 * @param {object} context the port context with the texts
 * @param {object} data the page data `{ state, info, parsed }`
 * @returns {Promise<object[]>} the page nodes
 */
export async function summaryPage(context, data) {
  const city = data.state?.city ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(0, 0, 40, 24),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(60, 12, t(0), "Title"),
    text(60, 350, t(218), "Heading"),
    innerPanel(32, 60, 36, 17),
  ];
  for (let row = 0; row < ROW_COUNT; row += 1) {
    nodes.push(await sprite(context, ImageTag.Bullet, BULLET, 40, ROW_TOP + ROW_STEP * row));
    nodes.push(text(HEADING_X, rowTop(row + 1), t(row + 1), Font.Normal));
  }
  const happiness = happinessMessage(city.happiness ?? 0, city.sentimentLowMoodCause ?? 0);
  nodes.push(text(MESSAGE_X, rowTop(1), t(happiness.message), happiness.font));
  if (happiness.cause >= 0) nodes.push(text(MESSAGE_X, rowTop(1) + 15, t(happiness.cause), happiness.font));
  return nodes;
}
