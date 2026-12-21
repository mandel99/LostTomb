/**
 * Monuments advisor page (DrawMonuments and the provision panel of MonumentProvisionLive.c): one row per
 * monument the city builds, with its message, its progress and the highlight of the focused row. The rows
 * come from `data.monumentRows`, built by the caller from the city's monument definitions; the port does not
 * decode those definitions yet, so without rows the page draws only its frame.
 */
import { el, place } from "../../dom.js";
import { panel, innerPanel, border, text, gameText, sprite, penLine } from "../advisorPage.js";
import { countProvisionKinds, burialRequired, burialDelivered } from "../../../sim/burialGoods.js";

/** Text group of the monument messages. */
const TEXTS = 199;
/** Pyramid style message bases (0052C524): bent 15, mudbrick 5, stepped 10, pyramid 0, other styles 20. */
const PYRAMID_BASE = Object.freeze({ bent: 15, mudbrick: 5, stepped: 10, pyramid: 0 });
const PYRAMID_DEFAULT_BASE = 20;
/** Row layout: the first row and its step, and the page's detail entry shown under a building row. */
const ROW_TOP = 66;
const ROW_STEP = 40;
const DETAIL_ENTRY = 13;
/** Inner panel of the monument rows (blocks). */
const INNER = Object.freeze({ x: 38, y: 282, width: 35, height: 8 });

/** Text groups of the provision rows: the resource names, and the monument text group (units and "complete"). */
const RESOURCE_NAMES = 23;
/** Provision row layout (MonumentProvisionDrawLive): the picture, the missing amount and the stock columns. */
const PROVISION = Object.freeze({ iconX: 40, amountX: 60, stockX: 300, top: 66, step: 42, buttonTop: 58, buttonLeft: 38, buttonWidth: 560, buttonHeight: 42 });
/** Image tag of the resource pictures. */
const RESOURCES_TAG = 713;
/** Number of provision rows with a button (the native page has five). */
const PROVISION_BUTTONS = 5;
/** Last resource listed and the resources whose row is skipped (table 0052C4B4, resources 1 to 30). */
const LAST_PROVISION_RESOURCE = 30;
const SKIPPED = new Set([2, 3, 4, 5, 6, 7, 9, 11, 12, 14, 16, 21, 22, 27, 29]);
/** First resource of the special units and which of them count by default (table of the 24..35 resources). */
const SPECIAL_FIRST = 24;
const SPECIAL_LAST = 35;
const SPECIAL_BY_DEFAULT = Object.freeze([0, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1, 0]);
/** Resources with a one by one unit besides the special ones. */
const ONE_BY_ONE = new Set([10, 28]);
/** Entry offset of the name of a goods counted by single pieces, and the monument texts of "complete", units and plural. */
const SINGLE_NAME_OFFSET = 54;
const Entry = Object.freeze({ Units: 1, Complete: 2, OnePiece: 57, Pieces: 58 });

/**
 * Whether a resource uses its own unit (Special in MonumentProvisionLive.c).
 * @param {number} resource resource id
 * @returns {boolean} true for the special resources
 */
function isSpecial(resource) {
  return resource >= SPECIAL_FIRST && resource <= SPECIAL_LAST && !SPECIAL_BY_DEFAULT[resource - SPECIAL_FIRST];
}

/**
 * Whether the amounts of a resource are counted in single pieces (SingleUnits in MonumentProvisionLive.c).
 * @param {number} resource resource id
 * @returns {boolean} true when counted in pieces
 */
function isSingleUnit(resource) {
  return isSpecial(resource) || ONE_BY_ONE.has(resource);
}

/**
 * Draws the provision rows of the monuments page (the first part of MonumentProvisionDrawLive): the resources the
 * monuments still need, with the missing amount and the stock, and the inner panel of the monument rows. A row is a button
 * that opens the burial goods window. Rows beyond the five native buttons are not drawn (their native rectangles belong to
 * the monument rows, which this page does not draw yet).
 * @param {object} context the port context with the texts and images
 * @param {object} data the page data `{ state, burialActions }`
 * @returns {Promise<object[]>} the nodes of the rows
 */
async function provisionRows(context, data) {
  const state = data.state;
  const nodes = [];
  if (state?.scenarioMetadata && countProvisionKinds(state, 0) !== 0) {
    let row = 0;
    for (let resource = 1; resource <= LAST_PROVISION_RESOURCE && row < PROVISION_BUTTONS; resource += 1) {
      if (SKIPPED.has(resource) || burialRequired(state, resource) <= 0) continue;
      const top = PROVISION.top + PROVISION.step * row;
      let amount = burialRequired(state, resource) - burialDelivered(state, resource);
      if (!isSingleUnit(resource)) amount = Math.imul(amount, 100);
      nodes.push(await sprite(context, RESOURCES_TAG, resource, PROVISION.iconX, top));
      const box = { x: PROVISION.buttonLeft, y: PROVISION.buttonTop + PROVISION.step * row, width: PROVISION.buttonWidth, height: PROVISION.buttonHeight };
      const frame = border(box.x, box.y, box.width, box.height);
      let nameEntry = resource;
      if (isSpecial(resource) || (ONE_BY_ONE.has(resource) && amount > 1)) nameEntry = resource + SINGLE_NAME_OFFSET;
      const runs = amount !== 0 ? [{ number: amount }] : [{ text: gameText(context, TEXTS, Entry.Complete) }];
      nodes.push(frame, ...await penLine(context, PROVISION.amountX, top, [...runs, { text: gameText(context, RESOURCE_NAMES, nameEntry) }], "White"));
      let stock = state.city.resourcesStored?.[resource] ?? 0;
      if (isSingleUnit(resource)) stock = Math.trunc(stock / 100);
      const unit = isSpecial(resource) ? (stock === 1 ? Entry.OnePiece : Entry.Pieces) : Entry.Units;
      nodes.push(...await penLine(context, PROVISION.stockX, top, [{ number: stock }, { text: gameText(context, TEXTS, unit) }], "White"));
      const index = row;
      const area = el("button", { type: "button", class: "plain", "aria-label": gameText(context, RESOURCE_NAMES, resource), onclick: () => data.burialActions?.open?.(index) });
      area.addEventListener("pointerenter", () => frame.classList.add("focused"));
      area.addEventListener("pointerleave", () => frame.classList.remove("focused"));
      nodes.push(place(area, box.x, box.y, box.width, box.height));
      row += 1;
    }
  }
  return nodes;
}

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
  const nodes = [panel(0, 0, 40, 27), ...await provisionRows(context, data), innerPanel(INNER.x, INNER.y, INNER.width, INNER.height)];
  rows.forEach((row, index) => {
    const top = ROW_TOP + ROW_STEP * index;
    if (row.kind !== "pyramid") return;
    const message = pyramidMessage(row);
    if (message.highlight && data.focus === index) nodes.push(border(40, top - 4, 560, ROW_STEP - 4, true));
    nodes.push(text(60, top, gameText(context, TEXTS, message.message), "White"));
    if (message.detail >= 0) nodes.push(text(60, top + 14, gameText(context, TEXTS, message.detail), "Black"));
    if (message.percent < 100) nodes.push(text(420, top, [message.percent, "%"], "Red"));
  });
  return nodes;
}
