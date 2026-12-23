/**
 * Special orders window of a granary or a storage yard (native BuildingInfoLive orders windows and the policy
 * cycle of StorageOrderCycle). Each resource row shows its policy and a button that cycles it; the bottom buttons
 * set every row to one policy. A storage yard lists its resources in a scrolling column (ScrollArrows, the track
 * and the thumb of BuildingInfoDrawLive and BuildingInfoLive). The policies are written to the storage record
 * (state.storages[storageId].resourceState), which the storage walkers read (sim/storage.js).
 */
import { BuildingType, ResourceId } from "../../sim/buildMenu.js";
import { BuildingState } from "../../sim/cityState.js";
import {
  storageRecordOf, buildingOf, GOLD_RESOURCE, storageOrdersVisibleRows, storageVisibleResourceCount,
} from "../../sim/storage.js";
import { panel, innerPanel, centred, text, gameText, WIDTH, WIDTH_BLOCKS, BLOCK, ImageTag, HelpCloseOffset, windowImageButton } from "./buildingInfoPage.js";
import { nativeWindow } from "../dialogs.js";
import { el, place } from "../dom.js";
import { tagImageUrl } from "../uiTextures.js";

/** Storage order values (native StorageOrder: Accept 0, Refuse 1, Get 2, Empty 3). */
export const StorageOrder = Object.freeze({ Accept: 0, Refuse: 1, Get: 2, Empty: 3 });

/** Text groups and entries of the window (group 99 storage orders, group 98 granary, group 23 resource names). */
const ORDER_GROUP = 99;
const ORDER_TEXT = Object.freeze({ Title: 2, AcceptNone: 7, DontAccept: 8, Accept: 18, Get: 19, Empty: 21 });
const GRANARY_GROUP = 98;
const GRANARY_TITLE = 5;
const RESOURCE_NAME_GROUP = 23;
/** Window height in blocks: the rows plus the frame of the orders windows (OrdersBackground). */
const FRAME_EXTRA_BLOCKS = 7;
/** Food resources of a granary (Grain up to ResourceFoodEnd, exclusive). */
const FOOD_FIRST = ResourceId.Grain;
const FOOD_END = 9;

/** Row layout in window pixels: first row top, row step, name and button x, button size. */
const ROW_TOP = 46;
const ROW_STEP = 20;
const NAME_X = 24;
const BUTTON_X = 180;
const BUTTON_WIDTH = 210;
const BUTTON_HEIGHT = 20;
/** First row y of the native orders list (the row origin the native scroll column is placed from). */
const NATIVE_ROW_Y = 83;
/** Shift from the native scroll column y to window pixels (the rows and the column move together). */
const ROW_SHIFT = ROW_TOP - NATIVE_ROW_Y;
/** Bottom buttons row: distance above the window bottom and the close button record (window pixels). */
const BOTTOM_UP = 40;
const CLOSE_BUTTON = Object.freeze({ x: 424, y: 3, width: 24, height: 24 });
const ALL_EMPTY_LABEL = "Empty all";

/** Scroll column (native ScrollArrows, InfoStorageScrollbar): arrow tag and offsets, x positions and sizes. */
const SCROLL_TAG = 365;
const SCROLL_UP_OFFSET = 8;
const SCROLL_DOWN_OFFSET = 12;
const SCROLL_BUTTON = 24;
const SCROLL_UP = Object.freeze({ x: 390, y: 82 + ROW_SHIFT });
const SCROLL_DOWN = Object.freeze({ x: 414, bottomUp: 72 - ROW_SHIFT });
/** The thumb: picture 39 of the panel button images (ImageTag.PanelButton). */
const THUMB_OFFSET = 39;
const THUMB_X = 414;
/** Track: inner panel x and width in blocks, the hit area x and width, and the first row y of the track. */
const TRACK_PANEL_X = 411;
const TRACK_PANEL_BLOCKS = 2;
const TRACK_HIT_X = 414;
const TRACK_HIT_WIDTH = 33;
const TRACK_Y = 106 + ROW_SHIFT;
/** Track height below its top in the hit test: rows 106 to span + 122 inclusive (InfoStorageScrollbar). */
const TRACK_HIT_TAIL = 17;
/** Height of the track inner panel in blocks: 16 for the 15-row window, 24 for the others (native rule). */
const TRACK_TALL_BLOCKS = 16;
const TRACK_SHORT_BLOCKS = 24;
const TRACK_TALL_HEIGHT = 27;

/**
 * True for the granary types (their window has the food orders).
 * @param {number} type BuildingType value
 * @returns {boolean} true for a granary
 */
function isGranary(type) {
  return type === BuildingType.Granary || type === BuildingType.GranaryUp;
}

/**
 * True for the storage yard types (their window scrolls the resource list).
 * @param {number} type BuildingType value
 * @returns {boolean} true for a storage yard
 */
function isStorageYard(type) {
  return type === BuildingType.StorageYard || type === BuildingType.StorageYardUp;
}

/**
 * Next policy of a granary or storage yard resource when its order button is pressed (BuildingInfoLiveToggleResource):
 * Accept goes to Get, Don't Accept to Accept, Get to Empty and Empty to Don't Accept; another value stays.
 * @param {number} policy current StorageOrder value
 * @returns {number} the next StorageOrder value
 */
export function nextStorageOrder(policy) {
  switch (policy) {
    case StorageOrder.Accept: return StorageOrder.Get;
    case StorageOrder.Refuse: return StorageOrder.Accept;
    case StorageOrder.Get: return StorageOrder.Empty;
    case StorageOrder.Empty: return StorageOrder.Refuse;
    default: return policy;
  }
}

/**
 * Resources that a storage record holds orders for: all goods but gold for a storage yard, and the food
 * resources for a granary.
 * @param {number} type BuildingType of the storage building
 * @param {number} count number of resource slots in the storage record
 * @returns {number[]} resource ids in id order
 */
export function orderResources(type, count) {
  const resources = [];
  if (isGranary(type)) {
    for (let resource = FOOD_FIRST; resource < FOOD_END; resource++) resources.push(resource);
    return resources;
  }
  for (let resource = 1; resource < count; resource++) {
    if (resource !== GOLD_RESOURCE) resources.push(resource);
  }
  return resources;
}

/**
 * Sets the policy of every listed resource of a storage record (the bottom buttons of the window).
 * @param {{resourceState: number[]}} record storage record from state.storages
 * @param {number[]} resources resource ids to change
 * @param {number} policy StorageOrder value to set
 * @returns {void}
 */
export function setStorageOrders(record, resources, policy) {
  for (const resource of resources) record.resourceState[resource] = policy;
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
 * Returns the window text of a policy: the order name, and "Empty " followed by the resource name for Empty.
 * @param {object} context game context with texts
 * @param {number} policy StorageOrder value
 * @param {number} resource resource id
 * @returns {string} the label of the policy button
 */
function policyLabel(context, policy, resource) {
  if (policy === StorageOrder.Accept) return gameText(context, ORDER_GROUP, ORDER_TEXT.Accept);
  if (policy === StorageOrder.Get) return gameText(context, ORDER_GROUP, ORDER_TEXT.Get);
  if (policy === StorageOrder.Empty) return `${gameText(context, ORDER_GROUP, ORDER_TEXT.Empty)}${gameText(context, RESOURCE_NAME_GROUP, resource)}`;
  return gameText(context, ORDER_GROUP, ORDER_TEXT.DontAccept);
}

/**
 * Builds the scroll track and its thumb for a storage yard (native BuildingInfoDrawLive track and thumb).
 * @param {number} height window height in blocks
 * @param {string} thumbUrl picture URL of the thumb
 * @param {number} visible rows of the display mode
 * @param {number} count resources of the yard
 * @param {number} stored stored first row
 * @param {(position: number) => void} pick sets the stored first row from a pointer position on the track
 * @returns {object[]} the track panel, the thumb and the pointer area
 */
function scrollTrackNodes(height, thumbUrl, visible, count, stored, pick) {
  const trackBlocks = height === TRACK_TALL_HEIGHT ? TRACK_TALL_BLOCKS : TRACK_SHORT_BLOCKS;
  const span = trackSpan(visible);
  const nodes = [innerPanel(TRACK_PANEL_X, TRACK_Y, TRACK_PANEL_BLOCKS, trackBlocks)];
  if (count - visible > 0) {
    const thumb = el("img", { class: "scroll-thumb", alt: "", src: thumbUrl });
    const offset = Math.trunc((span * thumbPercent(stored, visible, count)) / 100);
    nodes.push(place(thumb, THUMB_X, TRACK_Y + offset));
  }
  const hit = place(el("div", { class: "scroll-track-hit" }), TRACK_HIT_X, TRACK_Y, TRACK_HIT_WIDTH, span + TRACK_HIT_TAIL);
  const point = (event) => {
    const scale = Number.parseFloat(getComputedStyle(document.documentElement).getPropertyValue("--px")) || 1;
    pick(event.offsetY / scale);
  };
  hit.addEventListener("pointerdown", (event) => {
    hit.setPointerCapture(event.pointerId);
    point(event);
  });
  hit.addEventListener("pointermove", (event) => {
    if (event.buttons & 1) point(event);
  });
  nodes.push(hit);
  return nodes;
}

/**
 * Builds the window nodes for the current policies of a storage record. Each order button writes the next
 * policy to the record and redraws. A storage yard lists its visible rows from the stored first row and scrolls.
 * @param {{context: object, record: object, type: number, resources: number[], visible: number, pageRows: number,
 *   scroll: {first: number}}} view window inputs: the record, the rows shown and the page size of the display mode
 * @param {() => void} redraw redraws the window after a change
 * @param {object} closeButton the close button node (built once by the caller)
 * @param {{up: object, down: object, thumbUrl: string}} scroller scroll arrows and the thumb picture URL
 * @returns {object[]} window nodes
 */
function ordersNodes(view, redraw, closeButton, scroller) {
  const { context, record, type, resources, visible, pageRows, scroll } = view;
  const count = resources.length;
  const scrolling = isStorageYard(type) && pageRows < count;
  const heightBlocks = Math.ceil((visible * 4) / 3) + FRAME_EXTRA_BLOCKS;
  const title = isGranary(type) ? gameText(context, GRANARY_GROUP, GRANARY_TITLE) : gameText(context, ORDER_GROUP, ORDER_TEXT.Title);
  const nodes = [panel(0, 0, WIDTH_BLOCKS, heightBlocks), centred(0, 10, WIDTH, [title], "Title")];
  const first = isStorageYard(type) ? drawnFirstRow(scroll.first, pageRows, count) : 1;
  const start = isStorageYard(type) ? first - 1 : 0;
  for (let row = 0; row < visible && start + row < count; row++) {
    const resource = resources[start + row];
    const y = ROW_TOP + row * ROW_STEP;
    const policy = record.resourceState[resource] ?? StorageOrder.Refuse;
    nodes.push(text(NAME_X, y + 4, [gameText(context, RESOURCE_NAME_GROUP, resource)]));
    const button = el("button", { type: "button", class: "label" }, policyLabel(context, policy, resource));
    button.addEventListener("click", () => {
      // A yard's press maps through the stored first row, clamped and written back as the native does; a granary row is its index.
      let index = row;
      if (isStorageYard(type)) {
        scroll.first = toggleFirstRow(scroll.first, count);
        index = scroll.first - 1 + row;
      }
      // The cycle reads the policy of the mapped resource, which a clamped first row can make another row's.
      const target = resources[index];
      record.resourceState[target] = nextStorageOrder(record.resourceState[target] ?? StorageOrder.Refuse);
      redraw();
    });
    nodes.push(place(button, BUTTON_X, y, BUTTON_WIDTH, BUTTON_HEIGHT));
  }
  const rowTop = heightBlocks * BLOCK - BOTTOM_UP;
  const acceptNone = el("button", { type: "button", class: "label" }, gameText(context, ORDER_GROUP, ORDER_TEXT.AcceptNone));
  acceptNone.addEventListener("click", () => {
    setStorageOrders(record, resources, StorageOrder.Refuse);
    redraw();
  });
  nodes.push(place(acceptNone, NAME_X, rowTop, BUTTON_WIDTH, BUTTON_HEIGHT));
  const emptyAll = el("button", { type: "button", class: "label" }, ALL_EMPTY_LABEL);
  emptyAll.addEventListener("click", () => {
    setStorageOrders(record, resources, StorageOrder.Empty);
    redraw();
  });
  nodes.push(place(emptyAll, BUTTON_X, rowTop, BUTTON_WIDTH, BUTTON_HEIGHT));
  nodes.push(place(closeButton, CLOSE_BUTTON.x, rowTop + CLOSE_BUTTON.y, CLOSE_BUTTON.width, CLOSE_BUTTON.height));
  if (scrolling) {
    nodes.push(place(scroller.up, SCROLL_UP.x, SCROLL_UP.y, SCROLL_BUTTON, SCROLL_BUTTON));
    nodes.push(place(scroller.down, SCROLL_DOWN.x, heightBlocks * BLOCK - SCROLL_DOWN.bottomUp, SCROLL_BUTTON, SCROLL_BUTTON));
    nodes.push(...scrollTrackNodes(heightBlocks, scroller.thumbUrl, pageRows, count, scroll.first, (position) => {
      scroll.first = trackFirstRow(position, pageRows, count);
      redraw();
    }));
  }
  return nodes;
}

/**
 * Opens the special orders window of a granary or storage yard. The edits go to the storage record of the
 * building (state.storages[storageId]). Resolves when the window closes, or at once when the building has no
 * storage record. The display mode comes from the settings (context.settings.displayMode), as the native
 * StorageOrdersVisibleRows reads it; without it the 10-row default applies.
 * @param {object} context game context (texts, imageTags, sprites, settings)
 * @param {{buildings: Array, storages: Array}} state city state
 * @param {number} buildingId index of the storage building in state.buildings
 * @returns {Promise<void>} resolves when the window is closed
 */
export async function openSpecialOrders(context, state, buildingId) {
  const building = buildingOf(state, buildingId);
  const record = building && building.state === BuildingState.InUse ? storageRecordOf(state, building) : null;
  if (!record) return;
  record.resourceState = record.resourceState ?? [];
  const type = building.buildingType;
  const displayMode = context.settings?.displayMode ?? 0;
  const resources = orderResources(type, record.resourceState.length);
  const count = resources.length;
  const pageRows = storageOrdersVisibleRows(displayMode);
  const visible = storageVisibleResourceCount({
    buildings: state.buildings, selectedBuilding: buildingId, displayMode, resourceCount: count,
    resources, otherCount: count,
  });
  // The first row lives on the building record (native firstResourceRow), so the list stays scrolled between openings.
  const scroll = {
    get first() { return building.firstResourceRow ?? 0; },
    set first(value) { building.firstResourceRow = value; },
  };
  let done = null;
  let redraw = () => {};
  const closeButton = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, x: 0, y: 0, width: CLOSE_BUTTON.width, height: CLOSE_BUTTON.height },
    "Close", () => done?.(true));
  const scroller = {
    up: await windowImageButton(context, { tag: SCROLL_TAG, offset: SCROLL_UP_OFFSET, x: 0, y: 0, width: SCROLL_BUTTON, height: SCROLL_BUTTON },
      "Scroll up", () => {
        scroll.first = scrollStorageOrders(scroll.first, true, pageRows, count);
        redraw();
      }),
    down: await windowImageButton(context, { tag: SCROLL_TAG, offset: SCROLL_DOWN_OFFSET, x: 0, y: 0, width: SCROLL_BUTTON, height: SCROLL_BUTTON },
      "Scroll down", () => {
        scroll.first = scrollStorageOrders(scroll.first, false, pageRows, count);
        redraw();
      }),
    thumbUrl: (await tagImageUrl(context, ImageTag.PanelButton, THUMB_OFFSET)) ?? "",
  };
  const view = { context, record, type, resources, visible, pageRows, scroll };
  await nativeWindow((draw, close) => {
    done = close;
    redraw = draw;
    return ordersNodes(view, draw, closeButton, scroller);
  }, null, "city-window building-info-window");
}
