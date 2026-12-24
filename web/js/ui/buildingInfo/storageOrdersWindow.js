/**
 * Orders view of the bazaar, granary and storage yard windows (OrdersBackground, the orders foregrounds, the policy
 * toggle and the limit buttons of BuildingInfoLive.c). The info window switches to this view with its special orders
 * button; closing it leaves the whole window. The policies and limits are written to the storage record
 * (state.storages[storageId]), which the storage walkers read (sim/storage.js).
 */
import { BuildingType, ResourceId } from "../../sim/buildMenu.js";
import {
  storageRecordOf, buildingOf, nativeResourceIsFood, storageOrdersVisibleRows, storageVisibleResourceCount,
} from "../../sim/storage.js";
import { determineAvailable, supplyFromState } from "../../sim/resourceSupply.js";
import {
  panel, innerPanel, centred, text, gameText, resourceImage, sprite, WIDTH, WIDTH_BLOCKS, BLOCK, ImageTag, windowImageButton,
} from "./buildingInfoPage.js";
import { border, hitArea, penLine, runText } from "../advisors/advisorPage.js";
import { runtimeImageUrl } from "../runtimeImage.js";
import { el, place } from "../dom.js";
import { holdable } from "../holdRepeat.js";

/** Storage order values (native StorageOrder: Accept 0, Refuse 1, Get 2, Empty 3). */
export const StorageOrder = Object.freeze({ Accept: 0, Refuse: 1, Get: 2, Empty: 3 });

/** Kinds of orders view, one per storage building type. */
export const OrdersKind = Object.freeze({ Bazaar: "bazaar", Granary: "granary", Yard: "yard" });

/** Screen top of the orders panel (OrdersBackground); all other tops here are relative to it. */
export const ORDERS_TOP = 32;
/** Panel blocks beyond the rows, the title line, and the inner panel of the rows. */
const FRAME_EXTRA_BLOCKS = 7;
const TITLE_TOP = 10;
const LIST_X = 16;
const LIST_TOP = 42;
/** Row pitch and the top of the click areas of the policies (InfoRowPolicies at 250, 165 wide). */
const ROW_STEP = 20;
const POLICY_HIT = Object.freeze({ x: 250, y: 46, width: 165, height: 20 });
/** Left of the hover border of a row. */
const FOCUS_X = 180;

/** Text groups: resource names, storage orders and bazaar orders. */
const RESOURCE_NAME_GROUP = 23;
const ORDER_GROUP = 99;
const BAZAAR_GROUP = 97;
/** Entries of the orders group (OrderState, OrderLimit, AmountText and AcceptNone). */
const OrderText = Object.freeze({
  AcceptNone: 7, Refuse: 8, AcceptAll: 18, Get: 19, EmptyGranary: 20, EmptyYard: 21, Quarter: 25, Half: 26,
  ThreeQuarters: 27, AllAccepted: 28, InYard: 29, InGranary: 30, AllGot: 31, AcceptUpTo: 32,
});
const BazaarText = Object.freeze({ Buy: 8, DontBuy: 9 });

/**
 * Layout of each view: help id, title, row text columns, hover border width, state text column, the entry of the place
 * a limit refers to, and the accept-none bar and click tops relative to the panel bottom.
 */
const VIEWS = Object.freeze({
  [OrdersKind.Bazaar]: { helpId: 2, group: BAZAAR_GROUP, title: 7 },
  [OrdersKind.Granary]: { helpId: 3, group: 98, title: 6, iconX: 32, nameX: 72, focusWidth: 250, stateX: 250,
    placeText: OrderText.InGranary, barTop: -8, barHit: -16 },
  [OrdersKind.Yard]: { helpId: 4, group: ORDER_GROUP, title: 3, iconX: 25, nameX: 60, focusWidth: 230, stateX: 240,
    placeText: OrderText.InYard, barTop: 0, barHit: -4 },
});
/** Row text line of the granary and storage yard rows, and the tops of its picture, name and hover border above it. */
const ROW_Y = 51;
const PICTURE_UP = 5;
const NAME_UP = 1;
/** Bazaar rows: the row top, both pictures, the name and the two state texts (whole foreground of the bazaar). */
const BAZAAR_ROW = Object.freeze({ y: 46, leftIcon: 32, rightIcon: 408, nameX: 72, nameDown: 4, focusWidth: 210, buyX: 260, dontBuyX: 240, stateDown: 5 });
/** Accept-none bar and its click width; the bazaar has only the click area, without artwork. */
const NONE_BAR = Object.freeze({ x: 80, width: 304, height: 20, labelDown: 4 });
const BAZAAR_NONE_TOP = 404;
/** Limit buttons of an accepted or fetched resource: less and more, 17 pixels each. */
const LIMIT_BUTTONS = Object.freeze([
  { tag: 285, x: 200, step: -1, label: "Less" }, { tag: 481, x: 217, step: 1, label: "More" },
]);
const LIMIT_UP = 3;
const LIMIT_SIZE = 17;
/** Step and range of a limit, and the amounts up to which each limit text applies. */
const LIMIT_STEP = 800;
const LIMIT_MIN = 800;
const LIMIT_MAX = 3200;
const LIMIT_HALF = 1600;
const LIMIT_THREE_QUARTERS = 2400;
/** Help and close row above the panel bottom. */
const BUTTONS_UP = 8;

/** Scroll arrows: runtime images 16 (up) and 18 (down), 24 pixels high, and the click offset of the down arrow. */
const SCROLL_UP = Object.freeze({ image: 16, x: 414, y: 50, width: 16, height: 24 });
const SCROLL_DOWN = Object.freeze({ image: 18, x: 414, bottomUp: 72, hitUp: 6, width: 18, height: 24 });
/** The thumb: picture 39 of the panel button images. */
const THUMB_OFFSET = 39;
const THUMB_X = 414;
/** Track: inner panel x and width in blocks, the hit area x and width, and the top of the track. */
const TRACK_PANEL_X = 411;
const TRACK_PANEL_BLOCKS = 2;
const TRACK_HIT_X = 414;
const TRACK_HIT_WIDTH = 33;
const TRACK_Y = 74;
/** Track height below its span in the hit test (InfoStorageScrollbar). */
const TRACK_HIT_TAIL = 17;
/** Height of the track inner panel in blocks: 16 for the 27-block panel, 24 for the others (native rule). */
const TRACK_SHORT_BLOCKS = 16;
const TRACK_TALL_BLOCKS = 24;
const TRACK_SHORT_PANEL = 27;
/** Display mode the page is laid out for when the settings name none (1024 x 768). */
export const DEFAULT_DISPLAY_MODE = 3;

/**
 * Orders view kind of a building type.
 * @param {number} type BuildingType value
 * @returns {string} an OrdersKind value
 */
export function ordersKind(type) {
  if (type === BuildingType.Bazaar || type === BuildingType.BazaarUp) return OrdersKind.Bazaar;
  return type === BuildingType.StorageYard || type === BuildingType.StorageYardUp ? OrdersKind.Yard : OrdersKind.Granary;
}

/**
 * Next policy of a resource when its order row is pressed (BuildingInfoLiveToggleResource): Accept goes to Get (to
 * Refuse in a bazaar), Refuse to Accept, Get to Empty and Empty to Refuse; another value stays.
 * @param {number} policy current StorageOrder value
 * @param {boolean} [bazaar] whether the row belongs to a bazaar
 * @returns {number} the next StorageOrder value
 */
export function nextStorageOrder(policy, bazaar = false) {
  switch (policy) {
    case StorageOrder.Accept: return bazaar ? StorageOrder.Refuse : StorageOrder.Get;
    case StorageOrder.Refuse: return StorageOrder.Accept;
    case StorageOrder.Get: return StorageOrder.Empty;
    case StorageOrder.Empty: return StorageOrder.Refuse;
    default: return policy;
  }
}

/**
 * Resources available to the city, rebuilt as the info window does when it opens (CityResourceDetermineAvailable).
 * @param {object} state city state with the empire data
 * @returns {{resources: number[], foods: number[]}} the resource and food lists in native order
 */
export function availableLists(state) {
  state.city ??= {};
  state.city.resourceKnown ??= [];
  state.city.foodKnown ??= [];
  return determineAvailable(supplyFromState(state), state.city);
}

/**
 * Resources whose orders a view lists: the foods among the resources for a bazaar, the food list for a granary and
 * the whole resource list for a storage yard.
 * @param {string} kind an OrdersKind value
 * @param {{resources: number[], foods: number[]}} lists the available lists
 * @returns {number[]} resource ids in list order
 */
export function orderResources(kind, lists) {
  if (kind === OrdersKind.Granary) return lists.foods;
  return kind === OrdersKind.Bazaar ? lists.resources.filter((resource) => nativeResourceIsFood(resource)) : lists.resources;
}

/**
 * Sets the policy of every listed resource of a storage record (the accept-none bar).
 * @param {{resourceState: number[]}} record storage record from state.storages
 * @param {number[]} resources resource ids to change
 * @param {number} policy StorageOrder value to set
 * @returns {void}
 */
export function setStorageOrders(record, resources, policy) {
  for (const resource of resources) record.resourceState[resource] = policy;
}

/**
 * Changes the limit of an accepted or fetched resource by one step of 800, between 800 and 3200.
 * @param {{resourceState: number[], acceptAmount: number[], getAmount: number[]}} record storage record
 * @param {number} resource resource id
 * @param {number} step 1 for more, -1 for less
 * @returns {void}
 */
export function adjustOrderLimit(record, resource, step) {
  const policy = record.resourceState[resource];
  if (policy !== StorageOrder.Accept && policy !== StorageOrder.Get) return;
  const limits = policy === StorageOrder.Accept ? record.acceptAmount : record.getAmount;
  limits[resource] = Math.min(LIMIT_MAX, Math.max(LIMIT_MIN, limits[resource] + step * LIMIT_STEP));
}

/**
 * Entries of the orders group that make the state text of a granary or storage yard row (OrderState): the policy, the
 * share of the limit and, below the full limit, the place it refers to.
 * @param {number} policy StorageOrder value
 * @param {number} acceptAmount accept limit of the resource
 * @param {number} getAmount get limit of the resource
 * @param {number} placeText entry of the place (granary or storage yard)
 * @returns {number[]} entries in drawing order, empty for an unknown policy
 */
export function orderStateEntries(policy, acceptAmount, getAmount, placeText) {
  const limited = (first, limit, all) => {
    const share = limit <= LIMIT_MIN ? OrderText.Quarter : limit <= LIMIT_HALF ? OrderText.Half
      : limit <= LIMIT_THREE_QUARTERS ? OrderText.ThreeQuarters : all;
    return limit <= LIMIT_THREE_QUARTERS ? [first, share, placeText] : [first, share];
  };
  switch (policy) {
    case StorageOrder.Accept:
      return limited(acceptAmount <= LIMIT_THREE_QUARTERS ? OrderText.AcceptUpTo : OrderText.AcceptAll, acceptAmount, OrderText.AllAccepted);
    case StorageOrder.Refuse: return [OrderText.Refuse];
    case StorageOrder.Get: return limited(OrderText.Get, getAmount, OrderText.AllGot);
    case StorageOrder.Empty: return [placeText === OrderText.InGranary ? OrderText.EmptyGranary : OrderText.EmptyYard];
    default: return [];
  }
}

/**
 * Height of the orders panel in blocks (PanelBlocks plus the frame).
 * @param {number} rows rows shown
 * @returns {number} height in blocks
 */
export function ordersPanelBlocks(rows) {
  return Math.ceil((rows * 4) / 3) + FRAME_EXTRA_BLOCKS;
}

/**
 * Moves the first listed row of a storage yard by one step (native StorageOrdersScroll). Up stops at row 1; down
 * stops so that the last visible row is the last resource (`count - visible + 1`).
 * @param {number} first stored first row (1-based; 0 before any draw)
 * @param {boolean} up true for the up arrow, false for the down arrow
 * @param {number} visible rows of the display mode (StorageOrdersVisibleRows)
 * @param {number} count resources of the yard
 * @returns {number} the new first row
 */
export function scrollStorageOrders(first, up, visible, count) {
  if (up) return first - 1 < 1 ? 1 : first - 1;
  const next = first + 1;
  return count < visible - 1 + next ? count - visible + 1 : next;
}

/** The other first row the arrow keys give a yard whose orders are not shown (native BuildingToggleOrdersView). */
const TOGGLED_FIRST_ROW = 16;
/** Rows each scroll key moves the orders by; a page key moves by the visible rows. */
const SCROLL_KEYS = Object.freeze({ ArrowUp: { up: true, page: false }, ArrowDown: { up: false, page: false },
  PageUp: { up: true, page: true }, PageDown: { up: false, page: true } });

/**
 * Moves the first order row of a storage yard for an arrow or page key (native VerticalArrow and PageKey). While the
 * window shows the stock an arrow key swaps a first row of 1 with 16 and changes no other one; a page key scrolls in
 * both views.
 * @param {{firstResourceRow?: number}} building the storage yard; its first row is changed
 * @param {string} key pressed key
 * @param {{ordersShown: boolean, visible: number, count: number}} view whether the orders are shown, visible rows and resources
 * @returns {boolean} true when the key belongs to the orders
 */
export function storageOrdersKey(building, key, { ordersShown, visible, count }) {
  const scroll = SCROLL_KEYS[key];
  if (!scroll) return false;
  if (!ordersShown && !scroll.page) {
    if (building.firstResourceRow === 1) building.firstResourceRow = TOGGLED_FIRST_ROW;
    else if (building.firstResourceRow === TOGGLED_FIRST_ROW) building.firstResourceRow = 1;
    return true;
  }
  const steps = scroll.page ? visible : 1;
  for (let i = 0; i < steps; i += 1) building.firstResourceRow = scrollStorageOrders(building.firstResourceRow ?? 0, scroll.up, visible, count);
  return true;
}

/**
 * First row that the list draws (native BuildingInfoLiveDrawStorageOrdersForeground): an unset row is row 1, and a
 * first row past the resources is pulled back (`count - visible - 1` when more than visible + 1 resources exist,
 * else 1). The stored row is not changed by the draw.
 * @param {number} stored stored first row (0 when unset)
 * @param {number} visible rows of the display mode
 * @param {number} count resources of the yard
 * @returns {number} the first row drawn (1-based)
 */
export function drawnFirstRow(stored, visible, count) {
  let first = stored === 0 ? 1 : stored;
  if (count <= first) first = visible + 1 < count ? count - visible - 1 : 1;
  return first;
}

/**
 * First row that an order button of the list refers to (native BuildingInfoLiveToggleResource): an unset row becomes
 * row 1 and a row above 14 becomes `count - 13`; the result is written back to the stored row.
 * @param {number} stored stored first row
 * @param {number} count resources of the yard
 * @returns {number} the first row (1-based)
 */
export function toggleFirstRow(stored, count) {
  if (stored === 0) return 1;
  if (stored > 14) return count - 13;
  return stored;
}

/**
 * Thumb position in percent of the scroll track (native BuildingInfoLiveDrawStorageScrollThumb).
 * @param {number} stored stored first row
 * @param {number} visible rows of the display mode
 * @param {number} count resources of the yard
 * @returns {number} percent from 0 to 100
 */
export function thumbPercent(stored, visible, count) {
  if (stored <= 1) return 0;
  if (count < visible + stored) return 100;
  return percentOf(stored - 1, count - visible);
}

/**
 * Stored first row from a pointer on the track (native InfoStorageScrollbar): the position in the track's span
 * selects a share of the resources beyond the visible rows, plus one.
 * @param {number} position pointer y from the track top, in window pixels (clamped to the span by the caller)
 * @param {number} visible rows of the display mode
 * @param {number} count resources of the yard
 * @returns {number} the new stored first row (1-based)
 */
export function trackFirstRow(position, visible, count) {
  const span = trackSpan(visible);
  const clamped = position > span ? span : position;
  const extra = count - visible;
  return Math.trunc((extra * percentOf(clamped, span)) / 100) + 1;
}

/**
 * Track span in window pixels: (rows of the frame minus 6) blocks of 16 pixels (native InfoStorageScrollbar).
 * @param {number} visible rows of the display mode
 * @returns {number} track span in window pixels
 */
function trackSpan(visible) {
  return (Math.ceil((visible * 4) / 3) - 6) * BLOCK;
}

/**
 * Percent of `value` in `range` (native ScaleValueToPercent: the quotient truncated; 0 for a zero range).
 * @param {number} value value to scale
 * @param {number} range the range of 100 percent
 * @returns {number} the truncated percent
 */
function percentOf(value, range) {
  return range === 0 ? 0 : Math.trunc((value * 100) / range);
}

/**
 * First row that a limit button of the list refers to: an unset row becomes row 1 and a row past the number of visible
 * rows becomes the first row of the last page; the result is written back to the stored row.
 * @param {number} stored stored first row
 * @param {number} visible rows of the display mode
 * @param {number} count resources of the yard
 * @returns {number} the first row (1-based)
 */
export function limitFirstRow(stored, visible, count) {
  if (stored === 0) return 1;
  return visible < stored ? count - visible + 1 : stored;
}

/**
 * Hover border of a row: the focused border, visible only while the pointer is over the row's click area (RowFocus).
 * @param {number} y top of the border in window pixels
 * @param {number} width border width in pixels
 * @param {object} hit click area of the row
 * @returns {object} the border node
 */
function hoverBorder(y, width, hit) {
  const frame = border(FOCUS_X, y, width, ROW_STEP, true);
  frame.style.visibility = "hidden";
  hit.addEventListener("pointerenter", () => { frame.style.visibility = ""; });
  hit.addEventListener("pointerleave", () => { frame.style.visibility = "hidden"; });
  return frame;
}

/**
 * Click area with an accessible name.
 * @param {string} label accessible name
 * @param {{x: number, y: number, width: number, height: number}} box area in window pixels
 * @param {Function} onclick click handler
 * @param {object|null} [frame] border lit while hovered
 * @returns {object} the placed button
 */
function namedHit(label, box, onclick, frame = null) {
  const node = hitArea(box.x, box.y, box.width, box.height, onclick, frame);
  node.setAttribute("aria-label", label);
  return node;
}

/**
 * Rows of the bazaar orders (BuildingInfoLiveDrawBazaarOrdersForeground): the picture on both sides, the name and
 * whether the bazaar buys the food.
 * @param {object} context game context
 * @param {{record: object, resources: number[], redraw: Function}} orders the record, the listed foods and the redraw
 * @returns {Promise<object[]>} nodes
 */
async function bazaarRows(context, { record, resources, redraw }) {
  const nodes = [];
  for (const [row, resource] of resources.entries()) {
    const y = BAZAAR_ROW.y + row * ROW_STEP;
    const name = gameText(context, RESOURCE_NAME_GROUP, resource);
    const policy = record.resourceState[resource];
    const hit = namedHit(name, { ...POLICY_HIT, y: POLICY_HIT.y + row * ROW_STEP }, () => {
      record.resourceState[resource] = nextStorageOrder(record.resourceState[resource], true);
      redraw();
    });
    nodes.push(await resourceImage(context, resource, BAZAAR_ROW.leftIcon, y), await resourceImage(context, resource, BAZAAR_ROW.rightIcon, y),
      text(BAZAAR_ROW.nameX, y + BAZAAR_ROW.nameDown, name, "White"), hoverBorder(y, BAZAAR_ROW.focusWidth, hit));
    if (policy === StorageOrder.Accept) nodes.push(text(BAZAAR_ROW.buyX, y + BAZAAR_ROW.stateDown, gameText(context, BAZAAR_GROUP, BazaarText.Buy), "White"));
    else if (policy === StorageOrder.Refuse) nodes.push(text(BAZAAR_ROW.dontBuyX, y + BAZAAR_ROW.stateDown, gameText(context, BAZAAR_GROUP, BazaarText.DontBuy), "Red"));
    nodes.push(hit);
  }
  return nodes;
}

/**
 * One row of the granary or storage yard orders (RowName, RowFocus, OrderState and OrderButtons).
 * @param {object} context game context
 * @param {object} layout row layout of the view (VIEWS)
 * @param {object} record storage record
 * @param {number} resource resource id drawn in the row
 * @param {number} row row index
 * @param {{toggle: Function, adjust: Function}} actions press handlers of the row
 * @returns {Promise<object[]>} nodes
 */
async function orderRow(context, layout, record, resource, row, actions) {
  const y = ROW_Y + row * ROW_STEP;
  const name = gameText(context, RESOURCE_NAME_GROUP, resource);
  const policy = record.resourceState[resource];
  const hit = namedHit(name, { ...POLICY_HIT, y: POLICY_HIT.y + row * ROW_STEP }, () => actions.toggle(row));
  const nodes = [await resourceImage(context, resource, layout.iconX, y - PICTURE_UP), text(layout.nameX, y - NAME_UP, name, "White"),
    hoverBorder(y - PICTURE_UP, layout.focusWidth, hit)];
  const entries = orderStateEntries(policy, record.acceptAmount?.[resource] ?? 0, record.getAmount?.[resource] ?? 0, layout.placeText);
  const limited = policy === StorageOrder.Accept || policy === StorageOrder.Get;
  nodes.push(...await penLine(context, layout.stateX, y, entries.map((entry) => ({ text: runText(context, ORDER_GROUP, entry) })), limited ? "White" : "Red"), hit);
  if (limited) {
    for (const { tag, x, step, label } of LIMIT_BUTTONS) {
      nodes.push(await windowImageButton(context, { tag, offset: 0, x, y: y - LIMIT_UP, width: LIMIT_SIZE, height: LIMIT_SIZE }, label, () => actions.adjust(row, step)));
    }
  }
  return nodes;
}

/**
 * One scroll arrow (SquareButtonsDraw): the runtime picture with its click area.
 * @param {object} context game context with the runtime images
 * @param {number} image runtime image id
 * @param {{x: number, y: number, width: number, height: number}} box picture box in window pixels
 * @param {number} hitTop top of the click area in window pixels
 * @param {string} label accessible name
 * @param {Function} onclick click handler
 * @returns {Promise<object[]>} the picture and the click area
 */
async function scrollArrow(context, image, box, hitTop, label, onclick) {
  return [place(el("img", { alt: "", class: "advisor-sprite", src: await runtimeImageUrl(context, image) }), box.x, box.y), holdable(namedHit(label, { ...box, y: hitTop }, onclick))];
}

/**
 * Scroll column of a storage yard with more resources than rows (ScrollArrows and the scroll thumb).
 * @param {object} context game context
 * @param {{blocks: number, visible: number, count: number, building: object, redraw: Function}} list panel height, rows of
 *   the display mode, resource count and the building record that holds the first row
 * @returns {Promise<object[]>} nodes
 */
async function scrollColumn(context, { blocks, visible, count, building, redraw }) {
  const bottom = blocks * BLOCK - ORDERS_TOP;
  const step = (up) => () => {
    building.firstResourceRow = scrollStorageOrders(building.firstResourceRow ?? 0, up, visible, count);
    redraw();
  };
  const downTop = bottom - SCROLL_DOWN.bottomUp;
  const span = trackSpan(visible);
  const nodes = [
    ...await scrollArrow(context, SCROLL_DOWN.image, { ...SCROLL_DOWN, y: downTop }, downTop - SCROLL_DOWN.hitUp, "Scroll down", step(false)),
    ...await scrollArrow(context, SCROLL_UP.image, SCROLL_UP, SCROLL_UP.y, "Scroll up", step(true)),
    innerPanel(TRACK_PANEL_X, TRACK_Y, TRACK_PANEL_BLOCKS, blocks === TRACK_SHORT_PANEL ? TRACK_SHORT_BLOCKS : TRACK_TALL_BLOCKS),
    await sprite(context, ImageTag.PanelButton, THUMB_OFFSET, THUMB_X,
      TRACK_Y + Math.trunc((span * thumbPercent(building.firstResourceRow ?? 0, visible, count)) / 100)),
  ];
  const hit = place(el("div", { class: "scroll-track-hit" }), TRACK_HIT_X, TRACK_Y, TRACK_HIT_WIDTH, span + TRACK_HIT_TAIL);
  const pick = (event) => {
    const scale = Number.parseFloat(getComputedStyle(document.documentElement).getPropertyValue("--px")) || 1;
    building.firstResourceRow = trackFirstRow(event.offsetY / scale, visible, count);
    redraw();
  };
  // A finger on the track moves the list; the browser must not take the touch for a page scroll.
  hit.style.touchAction = "none";
  hit.addEventListener("pointerdown", pick);
  hit.addEventListener("pointermove", (event) => { if (event.buttons & 1) pick(event); });
  nodes.push(hit);
  return nodes;
}

/**
 * Orders view of a storage building's info window (OrdersBackground and the three orders foregrounds). It sets the
 * window layout the view is drawn with: `view.ordersLayout` holds the screen top and the top of the button row.
 * @param {object} context game context (texts, fonts, sprites, settings)
 * @param {object} view window view (state, buildingId, type, redraw)
 * @returns {Promise<object[]>} nodes relative to the panel's top left corner
 */
export async function ordersPage(context, view) {
  const { state, buildingId, type } = view;
  const building = buildingOf(state, buildingId);
  const record = storageRecordOf(state, building) ?? { resourceState: [], acceptAmount: [], getAmount: [] };
  const kind = ordersKind(type);
  const layout = VIEWS[kind];
  const lists = availableLists(state);
  const resources = orderResources(kind, lists);
  const displayMode = context.settings?.displayMode || DEFAULT_DISPLAY_MODE;
  const rows = storageVisibleResourceCount({ buildings: state.buildings, selectedBuilding: buildingId, displayMode,
    resourceCount: lists.resources.length, resources: lists.resources, otherCount: lists.foods.length });
  const blocks = ordersPanelBlocks(rows);
  const bottom = blocks * BLOCK - ORDERS_TOP;
  const redraw = () => view.redraw?.();
  view.helpId = layout.helpId;
  view.ordersLayout = { top: ORDERS_TOP, buttonsY: bottom - BUTTONS_UP };
  const nodes = [panel(0, 0, WIDTH_BLOCKS, blocks), centred(0, TITLE_TOP, WIDTH, [gameText(context, layout.group, layout.title)], "Title"),
    innerPanel(LIST_X, LIST_TOP, WIDTH_BLOCKS - 2, blocks - FRAME_EXTRA_BLOCKS)];
  const refuseAll = () => {
    setStorageOrders(record, resources, StorageOrder.Refuse);
    redraw();
  };
  const noneLabel = gameText(context, ORDER_GROUP, OrderText.AcceptNone);
  if (kind === OrdersKind.Bazaar) {
    nodes.push(...await bazaarRows(context, { record, resources, redraw }), namedHit(noneLabel, { ...NONE_BAR, y: BAZAAR_NONE_TOP }, refuseAll));
    return nodes;
  }
  const bar = border(NONE_BAR.x, bottom + layout.barTop, NONE_BAR.width, NONE_BAR.height);
  nodes.push(bar, centred(NONE_BAR.x, bottom + layout.barTop + NONE_BAR.labelDown, NONE_BAR.width, [noneLabel]),
    namedHit(noneLabel, { ...NONE_BAR, y: bottom + layout.barHit }, refuseAll, bar));
  const yard = kind === OrdersKind.Yard;
  const visible = yard ? storageOrdersVisibleRows(displayMode) : rows;
  const count = resources.length;
  const start = yard ? drawnFirstRow(building.firstResourceRow ?? 0, visible, count) - 1 : 0;
  const actions = {
    /* A yard's press maps through the stored first row, clamped and written back as the native does. */
    toggle: (row) => {
      if (yard) building.firstResourceRow = toggleFirstRow(building.firstResourceRow ?? 0, count);
      const resource = resources[(yard ? building.firstResourceRow - 1 : 0) + row];
      if (resource === undefined) return;
      record.resourceState[resource] = nextStorageOrder(record.resourceState[resource]);
      redraw();
    },
    adjust: (row, step) => {
      if (yard) building.firstResourceRow = limitFirstRow(building.firstResourceRow ?? 0, visible, count);
      const resource = resources[(yard ? building.firstResourceRow - 1 : 0) + row];
      if (resource === undefined) return;
      adjustOrderLimit(record, resource, step);
      redraw();
    },
  };
  for (let row = 0; row < visible && start + row < count; row += 1) {
    const resource = resources[start + row];
    if (resource === ResourceId.ResourceNone) continue;
    nodes.push(...await orderRow(context, layout, record, resource, row, actions));
  }
  /* The arrow and page keys scroll the orders of a storage yard (WindowProcedureKeys.c, VerticalArrow and PageKey). */
  view.onKey = yard ? (key) => {
    if (storageOrdersKey(building, key, { ordersShown: true, visible, count })) redraw();
  } : null;
  if (yard && visible < count) nodes.push(...await scrollColumn(context, { blocks, visible, count, building, redraw }));
  return nodes;
}
