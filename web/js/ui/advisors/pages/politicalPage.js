/**
 * Request (political) advisor page (RequestAdvisorDrawLive in RequestAdvisorLive.c): the player's name, the kingdom
 * rating and its explanation over the advisor background, then one bordered button row per pending request. A goods
 * row shows the amount, the months left, the stock and whether it is enough; a troop row shows the distant battle's
 * city, the size of the force and the months until it is due.
 */
import { panel, innerPanel, border, sprite, text, centred, multiline, gameText, runText, penLine } from "../advisorPage.js";
import { el, hold, place } from "../../dom.js";
import { familyPopup } from "../../popups.js";
import { cityForTradeRoute, dispatchRows, isPendingRequest } from "../../../sim/requests.js";
import { troopMonthsUntilDue } from "../../../sim/legionRequests.js";
import { PlayerCount } from "../../../sim/military/formationFigures.js";
import { GameFont } from "../../gameFont.js";
import { updateGiftCosts } from "../requestDialogs.js";

/** Text groups: the page texts, the goods names, the month label, the amounts, the city names and the player titles. */
const TEXTS = 52;
const GOODS_TEXTS = 23;
const MONTH_TEXTS = 12;
const AMOUNT_TEXTS = 8;
const MONTHS_AMOUNT = 4;
const CITY_NAMES = 195;
const CLASSICAL_CITY_NAMES = 21;
const PLAYER_TITLES = 152;
/** Image tags: the advisor portraits and the resource icons. */
const ImageTag = Object.freeze({ Portraits: 397, Resources: 713, TradeRoutes: 490 });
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
  AvailableGoods: 43, AvailableTreasury: 44, ExplanationBase: 22, BattleLand: 72, BattleSea: 80,
  SmallForce: 73, MediumForce: 74, LargeForce: 75,
});
/** Requested strengths from which a troop request asks for a medium and a large force. */
const MEDIUM_FORCE = 46;
const LARGE_FORCE = 89;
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
/** The stock comparison starts this far from the panel plus the pen of the stock line (native CursorX of 80). */
const STATUS_LEFT = 80;
/** Troop rows: the route icon and the two text lines. */
const ROUTE_ICON_LEFT = 50;
const ROUTE_ICON_TOP = 10;
const ROUTE_TEXT_LEFT = 80;
/** Text lines of a row below its top. */
const FIRST_LINE = 6;
const SECOND_LINE = 24;
/** Popup ids of the request rows (PoliticalRules). */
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
 * Requests shown on the page: the pending ones (RequestEnabled), capped to the rows that fit in the list.
 * @param {Array<object>} [events] scenario events
 * @returns {Array<object>} requests to draw, at most ROW_LIMIT / ROW_STEP rows
 */
export function visibleRequests(events) {
  const rows = Math.ceil(ROW_LIMIT / ROW_STEP);
  return (events ?? []).filter(isPendingRequest).slice(0, rows);
}

/**
 * Text entry of the force a troop request asks for by its strength (DrawRoute).
 * @param {number} strength requested strength
 * @returns {number} entry of the TEXTS group
 */
export function forceEntry(strength) {
  if (strength < MEDIUM_FORCE) return Entry.SmallForce;
  return strength < LARGE_FORCE ? Entry.MediumForce : Entry.LargeForce;
}

/**
 * Stock of a request item as the page shows it: the treasury, or the stored goods with the unscaled and unit goods in
 * whole units (DrawGoods).
 * @param {{treasury?: number, resourcesStored?: ArrayLike<number>}} city player record
 * @param {number} item request item code
 * @returns {number} the stock
 */
export function requestStock(city, item) {
  if (item === ITEM_TREASURY) return city.treasury ?? 0;
  const stored = city.resourcesStored?.[item] ?? 0;
  return isUnscaledItem(item) || UNIT_ITEMS.includes(item) ? Math.trunc(stored / 100) : stored;
}

/**
 * Name of the player with the title of the scenario (RequestPlayerName): the family name, then the title when one is
 * set.
 * @param {object} context render context with the family name and the texts
 * @param {number} [title] title entry of the scenario, 0 for none
 * @returns {string} the name
 */
function playerNameText(context, title = 0) {
  const name = context.playerName ?? "";
  return title ? `${name} ${gameText(context, PLAYER_TITLES, title)}` : name;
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
 * A row click (PoliticalRequestButton): a pending row clears the count of the legions on kingdom service, opens the
 * popup of requestRowAction (a message without a button, or a question) and, when it is confirmed, dispatches the
 * request.
 * @param {object} context render context with the texts
 * @param {{id: number}} request request event of the row
 * @param {number} status dispatch status of the row
 * @param {{select?: Function, dispatch?: Function}} actions request actions of the advisor; select makes the request the
 *   current one when its question opens
 * @param {{militaryCounts?: number[]}} [city] player record
 * @returns {Promise<void>} resolves when the popup flow ends
 */
export async function requestRowClick(context, request, status, actions, city = {}) {
  const action = requestRowAction(status);
  if (action.kind === "none") return;
  if (city.militaryCounts) city.militaryCounts[PlayerCount.LegionsReady] = 0;
  if (action.kind === "message") {
    await familyPopup(context, action.id, { buttons: 0 });
    return;
  }
  actions.select?.(request.id);
  if (await familyPopup(context, action.id, { ask: true })) actions.dispatch?.(request.id);
}

/**
 * Pen advance of a line of runs from its start, as the native text width holds it after the last run.
 * @param {object} context render context with the fonts
 * @param {string[]} parts drawn strings
 * @returns {Promise<number>} the advance in pixels
 */
async function penWidth(context, parts) {
  let pen = 0;
  for (const part of parts) pen += await context.fonts.penAdvance(part, GameFont[HEADING_FONT]);
  return pen;
}

/**
 * Amount run of a number of months (text group 8).
 * @param {object} context render context
 * @param {number} value number of months
 * @returns {object} the penLine run
 */
function monthsRun(context, value) {
  return { amount: { value, word: (plural) => runText(context, AMOUNT_TEXTS, MONTHS_AMOUNT + (plural ? 1 : 0)) } };
}

/**
 * Contents of a troop request row (DrawRoute): the land or sea icon, the battle's city, the force and the months until
 * it is due.
 * @param {object} context render context
 * @param {object} state city state with the empire tables
 * @param {object} request request event
 * @param {number} top row top in window pixels
 * @returns {Promise<Array>} the nodes
 */
async function troopRow(context, state, request, top) {
  const route = request.routeRuntimeValue;
  const sea = state.eventHooks?.isSeaRoute?.(state, route) === true ? 1 : 0;
  const cities = state.empire?.cities ?? [];
  const nameId = cities[cityForTradeRoute(cities, route)]?.nameId ?? 0;
  const names = context.settings?.classicalNames ? CLASSICAL_CITY_NAMES : CITY_NAMES;
  return [
    await sprite(context, ImageTag.TradeRoutes, sea, ROUTE_ICON_LEFT, top + ROUTE_ICON_TOP),
    ...await penLine(context, ROUTE_TEXT_LEFT, top + FIRST_LINE, [
      { text: runText(context, TEXTS, sea ? Entry.BattleSea : Entry.BattleLand) }, { text: runText(context, names, nameId) },
    ], HEADING_FONT),
    ...await penLine(context, ROUTE_TEXT_LEFT, top + SECOND_LINE, [
      { text: runText(context, TEXTS, forceEntry(request.amountRuntimeValue)) }, monthsRun(context, troopMonthsUntilDue(state, request)),
    ], HEADING_FONT),
  ];
}

/**
 * Contents of a goods or money request row (DrawGoods): the icon, the amount, the months left, the stock and whether
 * the stock covers the amount.
 * @param {object} context render context
 * @param {object} city player record
 * @param {object} request request event
 * @param {number} top row top in window pixels
 * @returns {Promise<Array>} the nodes
 */
async function goodsRow(context, city, request, top) {
  const item = request.itemRuntimeValue;
  const amount = requestAmount(item, request.amountRuntimeValue);
  const available = requestStock(city, item);
  const label = runText(context, TEXTS, item === ITEM_TREASURY ? Entry.AvailableTreasury : Entry.AvailableGoods);
  const statusPen = await penWidth(context, [`@${available} `, label]);
  return [
    await sprite(context, ImageTag.Resources, item === ITEM_TREASURY ? TREASURY_ICON : item, GOODS_LEFT, top + 4),
    ...await penLine(context, AMOUNT_LEFT, top + FIRST_LINE, [{ number: amount }, { text: runText(context, GOODS_TEXTS, requestLabelEntry(item, amount)) }], HEADING_FONT),
    ...await penLine(context, MONTHS_LEFT, top + FIRST_LINE, [monthsRun(context, request.monthsLeft), { text: runText(context, MONTH_TEXTS, MONTHS_ENTRY) }], HEADING_FONT),
    ...await penLine(context, GOODS_LEFT, top + SECOND_LINE, [{ number: available }, { text: label }], HEADING_FONT),
    text(STATUS_LEFT + statusPen, top + SECOND_LINE, gameText(context, TEXTS, requestStatusEntry(available, amount)), HEADING_FONT),
  ];
}

/**
 * Button of one of the controls rows, holding the row's border and texts; it lights its border while hovered.
 * @param {{x: number, y: number, width: number, height: number}} box rectangle in window pixels
 * @param {string|null} label accessible name, null when the held texts name the button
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
  const savingsLabel = runText(context, TEXTS, ControlEntry.Savings);
  nodes.push(text(CONTROLS.savings.x, CONTROLS.savings.y, savingsLabel, HEADING_FONT));
  const labelPen = await context.fonts.penAdvance(savingsLabel, GameFont[HEADING_FONT]);
  nodes.push(text(CONTROLS.savings.labelEnd + labelPen, CONTROLS.savings.y, `@${city.personalSavings ?? 0}${SAVINGS_SUFFIX}`, HEADING_FONT));
  nodes.push(...await penLine(context, CONTROLS.stolen.x, CONTROLS.stolen.y, [
    { number: city.festivalEventsCurrentYear ?? 0 }, { text: runText(context, TEXTS, ControlEntry.Stolen) },
  ], HEADING_FONT));
  const donateFrame = border(CONTROLS.donate.x, CONTROLS.donate.y, CONTROLS.donate.width, CONTROLS.donate.height);
  nodes.push(controlsHit(CONTROLS.hitDonate, t(ControlEntry.Donate), () => actions.openDonate?.(), donateFrame,
    centred(CONTROLS.donate.x, CONTROLS.donate.labelY, CONTROLS.donate.width, t(ControlEntry.Donate), HEADING_FONT)));
  if (!city.mansionPlaced) {
    nodes.push(text(CONTROLS.noMansion.x, CONTROLS.noMansion.y, t(ControlEntry.NoMansion), HEADING_FONT));
  } else {
    const salaryFrame = border(CONTROLS.salary.x, CONTROLS.salary.y, CONTROLS.salary.width, CONTROLS.salary.height);
    const salaryLine = await penLine(context, CONTROLS.salary.labelX, CONTROLS.salary.y, [
      { text: runText(context, TEXTS, ControlEntry.SalaryRank + (city.rankClamped ?? 0)) }, { number: city.salary ?? 0 }, { text: runText(context, TEXTS, ControlEntry.SalaryUnit) },
    ], HEADING_FONT);
    nodes.push(controlsHit(CONTROLS.hitSalary, t(ControlEntry.SalaryRank + (city.rankClamped ?? 0)), () => actions.openSalary?.(), salaryFrame, ...salaryLine));
  }
  const giftFrame = border(CONTROLS.gift.x, CONTROLS.gift.y, CONTROLS.gift.width, CONTROLS.gift.height);
  nodes.push(controlsHit(CONTROLS.hitGift, t(ControlEntry.GiftLabel), () => actions.openGift?.(), giftFrame,
    centred(CONTROLS.gift.x, CONTROLS.gift.labelY, CONTROLS.gift.width, t(ControlEntry.GiftLabel), HEADING_FONT)));
  return nodes;
}

/**
 * Draws the request page. `data.state` holds the player record (kingdom rating, treasury, stored goods) and the
 * scenario events with the requests; `data.info` the scenario info with the player's title.
 * @param {object} context render context with the texts and image lookups
 * @param {{state: object, info: object, parsed: object}} data advisor data
 * @returns {Promise<Array>} nodes placed in the advisor area
 */
export async function politicalPage(context, data) {
  const city = data.state?.city ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const rating = city.kingdomRating ?? 0;
  const nodes = [
    panel(0, 0, PANEL_WIDTH, PANEL_HEIGHT),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    ...await penLine(context, TITLE_LEFT, 12, [{ text: runText(context, TEXTS, Entry.Title) }, { text: playerNameText(context, data.info?.playerTitle) }], TITLE_FONT),
    ...await penLine(context, TITLE_LEFT, RATING_TOP, [{ text: runText(context, TEXTS, Entry.KingdomRating) }, { number: rating }], NORMAL_FONT),
    multiline(TITLE_LEFT, EXPLANATION_TOP, EXPLANATION_WIDTH, t(Entry.ExplanationBase + Math.trunc(rating / 5)), NORMAL_FONT),
    innerPanel(LIST_PANEL_LEFT, LIST_PANEL_TOP, LIST_PANEL_WIDTH, LIST_PANEL_HEIGHT),
  ];
  const rows = visibleRequests(data.state?.scenarioEvents);
  const statuses = new Map(dispatchRows(data.state ?? {}).map((row) => [row.id, row.status]));
  const actions = data.requestActions ?? {};
  for (const [index, request] of rows.entries()) {
    const top = ROW_TOP + index * ROW_STEP;
    const content = request.itemRuntimeValue === ITEM_ROUTE
      ? await troopRow(context, data.state, request, top) : await goodsRow(context, city, request, top);
    nodes.push(controlsHit({ x: ROW_LEFT, y: top, width: ROW_WIDTH, height: ROW_HEIGHT }, null,
      () => requestRowClick(context, request, statuses.get(request.id) ?? REQUEST_NONE, actions, city),
      border(ROW_LEFT, top, ROW_WIDTH, ROW_HEIGHT), ...content));
  }
  if (rows.length === 0) {
    nodes.push(multiline(EMPTY_LEFT, EMPTY_TOP, EMPTY_WIDTH, t(Entry.NoRequests), HEADING_FONT));
  }
  nodes.push(...await politicalControls(context, city, actions));
  return nodes;
}
