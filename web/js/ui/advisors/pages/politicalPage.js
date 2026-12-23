/**
 * Request (political) advisor page (RequestAdvisorDrawLive in RequestAdvisorLive.c): the kingdom rating and
 * its explanation over the advisor background, then one bordered row per open request with the goods or
 * the trade route, its amount, the months left, the stock in the treasury or the granary and whether the
 * empire has enough of it.
 */
import { panel, innerPanel, border, sprite, text, centred, multiline, gameText, penLine } from "../advisorPage.js";
import { button, el, hold, place } from "../../dom.js";
import { messageBox } from "../../dialogs.js";
import { askPopup, CommonText } from "../../popups.js";
import { dispatchRows } from "../../../sim/requests.js";
import { GameFont } from "../../gameFont.js";
import { updateGiftCosts } from "../requestDialogs.js";

/** Text groups: the page texts, the goods names, the month labels. */
const TEXTS = 52;
const GOODS_TEXTS = 23;
const MONTH_TEXTS = 12;
/** Image tags: the advisor portraits and the resource icons. */
const ImageTag = Object.freeze({ Portraits: 397, Resources: 713 });
/** Offset of the request advisor's portrait in its image group. */
const PORTRAIT = 2;
/** Font names: the title, the heading and the normal text font. */
const TITLE_FONT = "Title";
const HEADING_FONT = "White";
const NORMAL_FONT = "Black";
/** Item codes of a request: the treasury and the trade route (ScenarioEvent item values). */
const ITEM_TREASURY = 36;
const ITEM_ROUTE = 37;
/** Items whose amounts are not multiplied by 100 (native switch), and the unit-based goods. */
const UNSCALED_ITEMS = Object.freeze([24, 25, 26, 30, 35]);
const UNIT_ITEMS = Object.freeze([28, 10]);
/** Text entries of the page (TEXTS group). */
const Entry = Object.freeze({
  KingdomRating: 0, Title: 81, NoRequests: 21, Enough: 47, NotEnough: 48,
  AvailableGoods: 43, AvailableTreasury: 44, ExplanationBase: 22, RouteLand: 72, RouteSea: 80,
});
/** Text entries of the goods labels: a request of an unscaled item or units > 1 uses the plural. */
const PLURAL_OFFSET = 54;
/** Icon of the treasury in the resource image group. */
const TREASURY_ICON = 21;
/** Month label entry (MONTH_TEXTS group). */
const MONTHS_ENTRY = 2;
/** Layout in pixels (window origin at 0, 0) and the row step of the list. */
const PANEL_WIDTH = 40;
const PANEL_HEIGHT = 27;
const ROW_STEP = 42;
const ROW_LIMIT = 210;
const ROW_TOP = 96;
const ROW_LEFT = 38;
const ROW_WIDTH = 560;
const ROW_HEIGHT = 40;
const LIST_PANEL_LEFT = 32;
const LIST_PANEL_TOP = 90;
const LIST_PANEL_WIDTH = 36;
const LIST_PANEL_HEIGHT = 14;
const EMPTY_LEFT = 64;
const EMPTY_TOP = 160;
const EMPTY_WIDTH = 512;
const TITLE_LEFT = 60;
const RATING_TOP = 44;
const EXPLANATION_TOP = 60;
const EXPLANATION_WIDTH = 544;
const GOODS_LEFT = 40;
const AMOUNT_LEFT = 66;
const MONTHS_LEFT = 310;
const STATUS_LEFT = 80;
/** Popup message group (Pharaoh_Text group 5) and the popup ids of the request confirmations (PoliticalRules). */
const POPUP_TEXTS = 5;
const POPUP_DISPATCH_GOODS = 6;
const POPUP_RELIEF_FORCE = 14;
const POPUP_NOT_ENOUGH = 8;
/** Message popups of the request rows that cannot dispatch yet, by row status (native PoliticalRequestButton). */
const REQUEST_MESSAGE_POPUPS = new Map([[-6, 98], [-5, 100], [-4, 10], [-3, 12], [-1, POPUP_NOT_ENOUGH]]);
/** Controls panel under the list (AdvisorPoliticalControlsLive): geometry in window pixels and its text entries. */
const CONTROLS = Object.freeze({
  inner: { x: 64, y: 324, width: 32, height: 6 },
  title: { x: 72, y: 338 },
  savings: { x: 72, labelEnd: 80, y: 372 },
  stolen: { x: 250, y: 372 },
  donate: { x: 320, y: 352, width: 250, height: 20, labelY: 357 },
  gift: { x: 320, y: 330, width: 250, height: 20, labelY: 335 },
  salary: { x: 70, y: 393, width: 500, height: 20, labelX: 120, y: 398 },
  noMansion: { x: 100, y: 398 },
  hitDonate: { x: 320, y: 353, width: 250, height: 20 },
  hitSalary: { x: 70, y: 393, width: 500, height: 20 },
  hitGift: { x: 320, y: 332, width: 250, height: 20 },
});
/** Text entries of the controls (TEXTS group) and the player title group. */
const ControlEntry = Object.freeze({ Savings: 1, Donate: 2, SalaryUnit: 3, SalaryRank: 4, GiftLabel: 49, NoMansion: 78, Stolen: 79 });
const TITLE_GROUP = 32;
/** Suffix of the savings number (suffixDebens). */
const SAVINGS_SUFFIX = " Db";
/** Status of a troop request whose land legions are ready (troopsRequestStatus in legionRequests.js). */
const TROOPS_READY = -2;
/** Status of a request with no row action (native requestNone). */
const REQUEST_NONE = 0;

/**
 * Whether a request item is an unscaled amount (native amounts of these items are not multiplied by 100).
 * @param {number} item request item code
 * @returns {boolean} true for the unscaled items
 */
export function isUnscaledItem(item) {
  return UNSCALED_ITEMS.includes(item);
}

/**
 * Amount to show for a request: goods are stored in hundredths except for the unscaled items and the
 * unit-based goods, and the treasury and the trade route keep their amount.
 * @param {number} item request item code
 * @param {number} amount stored amount of the request
 * @returns {number} the amount as shown
 */
export function requestAmount(item, amount) {
  if (item === ITEM_TREASURY || isUnscaledItem(item) || UNIT_ITEMS.includes(item)) return amount;
  return amount * 100;
}

/**
 * Text entry of the goods label: the plural form for unscaled items and unit goods above one.
 * @param {number} item request item code
 * @param {number} amount amount as shown
 * @returns {number} entry of the GOODS_TEXTS group
 */
export function requestLabelEntry(item, amount) {
  const plural = isUnscaledItem(item) || (UNIT_ITEMS.includes(item) && amount > 1);
  return plural ? item + PLURAL_OFFSET : item;
}

/**
 * Status entry: whether the stock covers the requested amount.
 * @param {number} available stock available for the request
 * @param {number} amount requested amount
 * @returns {number} entry of the TEXTS group (Enough or NotEnough)
 */
export function requestStatusEntry(available, amount) {
  return available < amount ? Entry.NotEnough : Entry.Enough;
}

/**
 * Requests shown on the page: the enabled ones, capped to the rows that fit under the list.
 * @param {Array<{enabled?: boolean}>} requests request events of the scenario
 * @returns {Array} requests to draw, at most ROW_LIMIT / ROW_STEP rows
 */
export function visibleRequests(requests) {
  const rows = Math.ceil(ROW_LIMIT / ROW_STEP);
  return (requests ?? []).filter((request) => request.enabled !== false).slice(0, rows);
}

/**
 * Shows a one-button message popup of the request page (native RequestPopupMessage).
 * @param {object} context render context with the texts
 * @param {number} id popup id in the popup message group
 * @returns {Promise<void>} resolves when the message is closed
 */
async function showRequestMessage(context, id) {
  await messageBox(context, context.texts.get(POPUP_TEXTS, id), context.texts.get(POPUP_TEXTS, id + 1),
    [{ label: context.texts.get(...CommonText.Ok), value: true }]);
}

/**
 * The popup a row click opens (native PoliticalRequestButton): nothing, a message popup for the rows that
 * cannot dispatch yet, the relief-force question for troops, or the dispatch-goods question.
 * @param {number} status dispatch status of the row
 * @returns {{kind: string, id?: number}} kind "none", "message" or "confirm", with the popup id
 */
export function requestRowAction(status) {
  if (status === REQUEST_NONE) return { kind: "none" };
  const message = REQUEST_MESSAGE_POPUPS.get(status);
  if (message !== undefined) return { kind: "message", id: message };
  return { kind: "confirm", id: status === TROOPS_READY ? POPUP_RELIEF_FORCE : POPUP_DISPATCH_GOODS };
}

/**
 * A row click: opens the popup of requestRowAction and, when it is confirmed, dispatches the request.
 * @param {object} context render context with the texts
 * @param {{id: number}} request request event of the row
 * @param {number} status dispatch status of the row
 * @param {{dispatch?: Function}} actions request actions of the advisor
 * @returns {Promise<void>} resolves when the popup flow ends
 */
export async function requestRowClick(context, request, status, actions) {
  const action = requestRowAction(status);
  if (action.kind === "none") return;
  if (action.kind === "message") {
    await showRequestMessage(context, action.id);
    return;
  }
  if (await askPopup(context, action.id)) actions.dispatch?.(request.id);
}

/**
 * Button of one of the controls rows, holding the row's border and texts; it lights its border while hovered.
 * @param {{x: number, y: number, width: number, height: number}} box rectangle in window pixels
 * @param {string} label accessible name
 * @param {Function} onclick handler run on click
 * @param {HTMLElement} [frame] border drawn focused while the pointer is over the row
 * @param {...HTMLElement} contents the row's texts
 * @returns {HTMLElement} the placed button
 */
function controlsHit(box, label, onclick, frame, ...contents) {
  const node = el("button", { type: "button", class: "plain", "aria-label": label, onclick });
  if (frame) {
    node.addEventListener("pointerenter", () => frame.classList.add("focused"));
    node.addEventListener("pointerleave", () => frame.classList.remove("focused"));
  }
  return hold(place(node, box.x, box.y, box.width, box.height), frame, ...contents);
}

/**
 * The controls panel under the request list (AdvisorPoliticalControlsLive): the player's title, the personal
 * savings, the debens lost, the donate and gift rows and the salary row (or the missing-mansion hint).
 * @param {object} context render context with the texts and fonts
 * @param {object} city player record of the city state
 * @param {{openDonate?: Function, openGift?: Function}} actions request actions of the advisor
 * @returns {Promise<Array>} nodes placed in the advisor area
 */
async function politicalControls(context, city, actions) {
  const t = (entry) => gameText(context, TEXTS, entry);
  updateGiftCosts(city);
  const nodes = [innerPanel(CONTROLS.inner.x, CONTROLS.inner.y, CONTROLS.inner.width, CONTROLS.inner.height)];
  nodes.push(text(CONTROLS.title.x, CONTROLS.title.y, gameText(context, TITLE_GROUP, city.initialRank ?? 0), "Heading"));
  const savingsLabel = t(ControlEntry.Savings);
  nodes.push(text(CONTROLS.savings.x, CONTROLS.savings.y, savingsLabel, HEADING_FONT));
  const labelPen = await context.fonts.penAdvance(savingsLabel, GameFont[HEADING_FONT]);
  nodes.push(text(CONTROLS.savings.labelEnd + labelPen, CONTROLS.savings.y, `@${city.personalSavings ?? 0}${SAVINGS_SUFFIX}`, HEADING_FONT));
  nodes.push(...await penLine(context, CONTROLS.stolen.x, CONTROLS.stolen.y, [
    { number: city.festivalEventsCurrentYear ?? 0 }, { text: t(ControlEntry.Stolen) },
  ], HEADING_FONT));
  const donateFrame = border(CONTROLS.donate.x, CONTROLS.donate.y, CONTROLS.donate.width, CONTROLS.donate.height);
  nodes.push(controlsHit(CONTROLS.hitDonate, t(ControlEntry.Donate), () => actions.openDonate?.(), donateFrame,
    centred(CONTROLS.donate.x, CONTROLS.donate.labelY, CONTROLS.donate.width, t(ControlEntry.Donate), HEADING_FONT)));
  if (!city.mansionPlaced) {
    nodes.push(text(CONTROLS.noMansion.x, CONTROLS.noMansion.y, t(ControlEntry.NoMansion), HEADING_FONT));
  } else {
    const salaryFrame = border(CONTROLS.salary.x, CONTROLS.salary.y, CONTROLS.salary.width, CONTROLS.salary.height);
    const salaryLine = await penLine(context, CONTROLS.salary.labelX, CONTROLS.salary.y, [
      { text: t(ControlEntry.SalaryRank + (city.rankClamped ?? 0)) }, { number: city.salary ?? 0 }, { text: t(ControlEntry.SalaryUnit) },
    ], HEADING_FONT);
    nodes.push(controlsHit(CONTROLS.hitSalary, t(ControlEntry.SalaryRank + (city.rankClamped ?? 0)), () => actions.openSalary?.(), salaryFrame, ...salaryLine));
  }
  const giftFrame = border(CONTROLS.gift.x, CONTROLS.gift.y, CONTROLS.gift.width, CONTROLS.gift.height);
  nodes.push(controlsHit(CONTROLS.hitGift, t(ControlEntry.GiftLabel), () => actions.openGift?.(), giftFrame,
    centred(CONTROLS.gift.x, CONTROLS.gift.labelY, CONTROLS.gift.width, t(ControlEntry.GiftLabel), HEADING_FONT)));
  return nodes;
}

/**
 * Draws the request page. `data.state.city` is the player record (kingdom rating, treasury, stored goods),
 * `data.requests` the request events and `data.monthsLeft(request)` the months until each is due.
 * @param {object} context render context with the texts and image lookups
 * @param {{state: object, info: object, parsed: object}} data advisor data
 * @returns {Promise<Array>} nodes placed in the advisor area
 */
export async function politicalPage(context, data) {
  const city = data.state?.city ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const goods = (entry) => gameText(context, GOODS_TEXTS, entry);
  const months = (entry) => gameText(context, MONTH_TEXTS, entry);
  const rating = city.kingdomRating ?? 0;
  const nodes = [
    panel(0, 0, PANEL_WIDTH, PANEL_HEIGHT),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(TITLE_LEFT, 12, [t(Entry.Title), " ", city.playerName ?? ""], TITLE_FONT),
    text(TITLE_LEFT, RATING_TOP, [t(Entry.KingdomRating), " ", rating], NORMAL_FONT),
    multiline(TITLE_LEFT, EXPLANATION_TOP, EXPLANATION_WIDTH, t(Entry.ExplanationBase + Math.trunc(rating / 5)), NORMAL_FONT),
    innerPanel(LIST_PANEL_LEFT, LIST_PANEL_TOP, LIST_PANEL_WIDTH, LIST_PANEL_HEIGHT),
  ];
  const rows = visibleRequests(data.requests);
  const statuses = new Map(dispatchRows(data.state ?? {}).map((row) => [row.id, row.status]));
  const actions = data.requestActions ?? {};
  rows.forEach((request, index) => {
    const top = ROW_TOP + index * ROW_STEP;
    const item = request.itemRuntimeValue;
    nodes.push(border(ROW_LEFT, top, ROW_WIDTH, ROW_HEIGHT, false));
    if (item === ITEM_ROUTE) {
      const kind = request.routeSea ? Entry.RouteSea : Entry.RouteLand;
      nodes.push(text(GOODS_LEFT + 10, top + 6, [request.routeName ?? "", " ", t(kind)], HEADING_FONT));
      nodes.push(text(AMOUNT_LEFT, top + 6, [request.amountRuntimeValue ?? 0], HEADING_FONT));
      return;
    }
    const amount = requestAmount(item, request.amountRuntimeValue ?? 0);
    const available = item === ITEM_TREASURY
      ? city.treasury ?? 0
      : (city.resourcesStored?.[item] ?? 0) / (isUnscaledItem(item) || UNIT_ITEMS.includes(item) ? 100 : 1);
    nodes.push(sprite(context, ImageTag.Resources, item === ITEM_TREASURY ? TREASURY_ICON : item, GOODS_LEFT, top + 4));
    nodes.push(text(AMOUNT_LEFT, top + 6, [amount, " ", goods(requestLabelEntry(item, amount))], HEADING_FONT));
    nodes.push(text(MONTHS_LEFT, top + 6, [data.monthsLeft?.(request) ?? 0, " ", months(MONTHS_ENTRY)], HEADING_FONT));
    nodes.push(text(GOODS_LEFT, top + 24, [available, " ", t(item === ITEM_TREASURY ? Entry.AvailableTreasury : Entry.AvailableGoods), "  ", t(requestStatusEntry(available, amount))], HEADING_FONT));
    const status = statuses.get(request.id) ?? 0;
    nodes.push(place(button("", () => requestRowClick(context, request, status, actions), { className: "image-button request-row" }), ROW_LEFT, top, ROW_WIDTH, ROW_HEIGHT));
  });
  if (rows.length === 0) {
    nodes.push(multiline(EMPTY_LEFT, EMPTY_TOP, EMPTY_WIDTH, t(Entry.NoRequests), HEADING_FONT));
  }
  nodes.push(...await politicalControls(context, city, actions));
  return nodes;
}
