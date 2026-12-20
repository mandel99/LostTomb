/**
 * Monuments advisor page (DrawMonuments and the provision panel of MonumentProvisionLive.c): one row per
 * monument the city builds, with its message, its progress and the highlight of the focused row. The rows
 * come from `data.monumentRows`, built by the caller from the city's monument definitions; the port does not
 * decode those definitions yet, so without rows the page draws only its frame.
 */
import { panel, border, text, gameText } from "../advisorPage.js";

/** Text group of the monument messages. */
const TEXTS = 199;
/** Pyramid style message bases (0052C524): bent 15, mudbrick 5, stepped 10, pyramid 0, other styles 20. */
const PYRAMID_BASE = Object.freeze({ bent: 15, mudbrick: 5, stepped: 10, pyramid: 0 });
const PYRAMID_DEFAULT_BASE = 20;
/** Row layout: the first row and its step, and the page's detail entry shown under a building row. */
const ROW_TOP = 66;
const ROW_STEP = 40;
const DETAIL_ENTRY = 13;

/**
 * Message base of a pyramid style.
 * @param {string} style pyramid style key: bent, mudbrick, stepped or pyramid
 * @returns {number} the base of the pyramid's message entries
 */
export function pyramidBase(style) {
  return PYRAMID_BASE[style] ?? PYRAMID_DEFAULT_BASE;
}

/**
 * Message of a pyramid row (the pyramid branch of LocalMonumentLine).
 * @param {object} row `{ base, started, percent, completedWait }`; `percent` is the build progress and
 *   `completedWait` is true once the reserved wait of twelve months has passed
 * @returns {{ message: number, detail: number, percent: number, highlight: boolean }} the entries and state
 */
export function pyramidMessage(row) {
  const base = row.base ?? PYRAMID_DEFAULT_BASE;
  if (!row.started) return { message: base + 14, detail: base + 15, percent: 100, highlight: false };
  const percent = row.percent ?? 0;
  if (percent < 100) return { message: base + 16, detail: DETAIL_ENTRY, percent, highlight: true };
  return { message: base + (row.completedWait ? 17 : 18), detail: -1, percent: 100, highlight: false };
}

/**
 * Draws the monuments page. `data.monumentRows` lists the rows of the city's monuments (only `kind: "pyramid"` rows
 * are drawn; other monuments need their message tables) and `data.focus` the row (0-based) under the focus border.
 * @param {object} context the port context with the texts
 * @param {object} data the page data `{ state, info, parsed, monumentRows, focus }`
 * @returns {Promise<object[]>} the page nodes
 */
export async function monumentsPage(context, data) {
  const rows = data.monumentRows ?? [];
  const nodes = [panel(0, 0, 40, 27)];
  rows.forEach((row, index) => {
    const top = ROW_TOP + ROW_STEP * index;
    if (row.kind !== "pyramid") return;
    const message = pyramidMessage(row);
    if (message.highlight && data.focus === index) nodes.push(border(40, top - 4, 560, ROW_STEP - 4, true));
    nodes.push(text(60, top, gameText(context, TEXTS, message.message), "Heading"));
    if (message.detail >= 0) nodes.push(text(60, top + 14, gameText(context, TEXTS, message.detail), "Black"));
    if (message.percent < 100) nodes.push(text(420, top, [message.percent, "%"], "Red"));
  });
  return nodes;
}
