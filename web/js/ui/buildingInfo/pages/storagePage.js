/**
 * Storage info pages (Title, GranaryStock and the stock rows of BuildingInfoDrawLive.c and the orders windows of
 * BuildingInfoLive.c). The granary page lists the stored food with resource icons and the amounts; the bazaar and
 * the storage yard list their stored resources. The native order buttons do not change any order here.
 */
import { BuildingType, ResourceId } from "../../../sim/buildMenu.js";
import {
  BLOCK, WIDTH, WIDTH_BLOCKS, centred, innerPanel, multiline, panel, text, resourceImage, gameText, amountText, frameTitle,
  hasRoad, noRoadNode, employmentNodes,
} from "../buildingInfoPage.js";
import { border } from "../../advisors/advisorPage.js";
import { el, place } from "../../dom.js";
import { openSpecialOrders } from "../storageOrdersWindow.js";

/** Title text group of each storage type; the info window title is entry 0 of the group (Title in BuildingInfoDrawLive.c). */
export const STORAGE_GROUPS = Object.freeze(new Map([
  [BuildingType.Bazaar, 97],
  [BuildingType.BazaarUp, 97],
  [BuildingType.Granary, 98],
  [BuildingType.GranaryUp, 98],
  [BuildingType.StorageYard, 99],
  [BuildingType.StorageYardUp, 99],
]));

/** Granary text group 98 entries: "Storing", "Space for" and the special orders button label. */
export const GranaryText = Object.freeze({ Group: 98, Storing: 2, SpaceFor: 3, SpecialOrders: 5 });
/** Amount suffix entry of "units" (InfoDrawGranary passes 16) and the cart message (group 99, entry 15). */
const UNITS_ENTRY = 16;
const CART_GROUP = 99;
const CART_MESSAGE = 15;
/** The walker message is drawn in the green font, as wide as the window less 4 blocks (WalkerText). */
const CART_TEXT_TRIM_BLOCKS = 4;
/** Resource name group (group 23) and the food range stored in granaries (Grain to ResourceFoodEnd, exclusive). */
const RESOURCE_NAME_GROUP = 23;
const FOOD_FIRST = ResourceId.Grain;
const FOOD_END = 9;
/** Food icons shown in the granary (two columns of two rows). */
const FOOD_SLOTS = 4;

/** Resource rows shown at most, and the row spacing and first row top of the list (window pixels). */
export const STORAGE_ROWS_MAX = 12;
const ROW_STEP = 20;
const ROW_TOP = 46;
const NAME_GROUP = 23;
const AMOUNT_X = 260;
const NAME_X = 48;
const IMAGE_X = 24;
const INNER_X = 16;
const INNER_WIDTH = WIDTH_BLOCKS - 2;
/** Outer panel blocks beyond the inner list (OrdersBackground: blocks + 7). */
const FRAME_EXTRA_BLOCKS = 7;
const TITLE_Y = 10;

/** Granary layout (InfoDrawGranary): stock line at 40, food rows at 68 and 92, the workers inner panel at 163. */
const STOCK_Y = 40;
const FOOD_Y = 68;
const FOOD_ROW_STEP = 24;
const FOOD_X = [34, 240];
const WORKERS_Y = 163;
const WORKERS_BLOCKS = 5;
const CART_Y = 200;
/** Storage yard text group 99 entry 2 is the "Special orders" button label. */
const ORDERS_TEXT_GROUP = 99;
const ORDERS_TEXT_ENTRY = 2;
const SPECIAL_ORDERS = Object.freeze({ x: 100, up: 34, height: 20, widthTrimBlocks: 12, labelX: 80, labelUp: 30, labelTrimBlocks: 10 });

/**
 * True for the granary types (their window has the granary page and the window class of height 18).
 * @param {number} type BuildingType value
 * @returns {boolean} true for a granary
 */
export function isGranary(type) {
  return type === BuildingType.Granary || type === BuildingType.GranaryUp;
}

/**
 * Stored resources of a storage building: the resource ids whose stored amount is positive, in id order.
 * @param {object} building building record fields (granaryResourceStored)
 * @returns {{resource:number, amount:number}[]} rows, at most STORAGE_ROWS_MAX
 */
export function storedRows(building) {
  const stored = building.granaryResourceStored ?? [];
  const rows = [];
  for (let resource = 0; resource < stored.length && rows.length < STORAGE_ROWS_MAX; resource++) {
    if (stored[resource] > 0) rows.push({ resource, amount: stored[resource] });
  }
  return rows;
}

/**
 * Food stock of a granary (GranaryStock): the sum of the stored food resources, Grain to ResourceFoodEnd.
 * @param {object} building building record fields (granaryResourceStored)
 * @returns {number} total stored food
 */
export function granaryFoodTotal(building) {
  const stored = building.granaryResourceStored ?? [];
  let total = 0;
  for (let resource = FOOD_FIRST; resource < FOOD_END; resource++) total += stored[resource] ?? 0;
  return total;
}

/**
 * Food rows of a granary: the stored food resources in id order, at most FOOD_SLOTS of them.
 * @param {object} building building record fields (granaryResourceStored)
 * @returns {{resource:number, amount:number}[]} food rows
 */
export function granaryFoodRows(building) {
  const stored = building.granaryResourceStored ?? [];
  const rows = [];
  for (let resource = FOOD_FIRST; resource < FOOD_END && rows.length < FOOD_SLOTS; resource++) {
    if ((stored[resource] ?? 0) > 0) rows.push({ resource, amount: stored[resource] });
  }
  return rows;
}

/**
 * Window height in blocks of a storage window: the outer panel of the rows plus the frame (OrdersBackground).
 * @param {number} rowCount number of resource rows
 * @returns {number} height in blocks
 */
export function storageHeightBlocks(rowCount) {
  return Math.ceil((rowCount * 4) / 3) + FRAME_EXTRA_BLOCKS;
}

/**
 * Special orders button at the bottom of a storage window (StorageOrderForeground.c DrawOrdersButton): a button border
 * 100 pixels in, 34 above the window bottom, (window width - 12 blocks) wide and 20 high, with the label centred over
 * a (window width - 10 blocks) wide box 30 above the bottom. The button opens the orders window of the building.
 * @param {object} context game context
 * @param {{state: object, buildingId: number, heightBlocks: number}} view window view
 * @param {number} group text group of the button label
 * @param {number} entry text entry of the button label
 * @returns {HTMLElement[]} the border, the label and the click area
 */
function specialOrdersButton(context, view, group, entry) {
  const bottom = view.heightBlocks * BLOCK;
  const frame = border(SPECIAL_ORDERS.x, bottom - SPECIAL_ORDERS.up, (WIDTH_BLOCKS - SPECIAL_ORDERS.widthTrimBlocks) * BLOCK, SPECIAL_ORDERS.height);
  const label = centred(SPECIAL_ORDERS.labelX, bottom - SPECIAL_ORDERS.labelUp, (WIDTH_BLOCKS - SPECIAL_ORDERS.labelTrimBlocks) * BLOCK, [gameText(context, group, entry)]);
  const hit = el("button", { type: "button", class: "image-button", "aria-label": gameText(context, group, entry) });
  hit.addEventListener("click", () => openSpecialOrders(context, view.state, view.buildingId));
  hit.addEventListener("pointerenter", () => frame.classList.add("focused"));
  hit.addEventListener("pointerleave", () => frame.classList.remove("focused"));
  return [frame, label, place(hit, SPECIAL_ORDERS.x, bottom - SPECIAL_ORDERS.up, (WIDTH_BLOCKS - SPECIAL_ORDERS.widthTrimBlocks) * BLOCK, SPECIAL_ORDERS.height)];
}

/**
 * Granary page (InfoDrawGranary): the title, the stock line with the space left, the stored food with its icons and
 * amounts, the workers, the delivery man message and the special orders button (no order changes are made here).
 * @param {object} context game context
 * @param {object} view window view (building, heightBlocks, laborers, cityPopulation)
 * @returns {Promise<object[]>} nodes
 */
export async function granaryPage(context, view) {
  const { building, heightBlocks } = view;
  const nodes = frameTitle(context, heightBlocks, GranaryText.Group, 0, TITLE_Y);
  if (!hasRoad(building)) {
    nodes.push(noRoadNode(context, STOCK_Y));
  } else {
    const stored = building.granaryResourceStored ?? [];
    nodes.push(text(34, STOCK_Y, [gameText(context, GranaryText.Group, GranaryText.Storing), " ",
      amountText(context, granaryFoodTotal(building), UNITS_ENTRY)]));
    nodes.push(text(220, STOCK_Y, [gameText(context, GranaryText.Group, GranaryText.SpaceFor), " ",
      amountText(context, stored[0] ?? 0, UNITS_ENTRY)]));
    const foods = granaryFoodRows(building);
    for (let index = 0; index < foods.length; index++) {
      const x = FOOD_X[index < 2 ? 0 : 1];
      const y = index % 2 === 0 ? FOOD_Y : FOOD_Y + FOOD_ROW_STEP;
      nodes.push(await resourceImage(context, foods[index].resource, x, y));
      nodes.push(text(x + 34, y + 7, [`@${foods[index].amount}  `, gameText(context, RESOURCE_NAME_GROUP, foods[index].resource)]));
    }
  }
  nodes.push(innerPanel(INNER_X, WORKERS_Y, INNER_WIDTH, WORKERS_BLOCKS));
  nodes.push(...await employmentNodes(context, WORKERS_Y, building, view.laborers ?? 0, view.cityPopulation ?? 0, false));
  if ((building.numWorkers ?? 0) > 0 && !((building.walkerId ?? 0) > 0)) {
    nodes.push(multiline(32, CART_Y, (WIDTH_BLOCKS - CART_TEXT_TRIM_BLOCKS) * BLOCK, [gameText(context, CART_GROUP, CART_MESSAGE)], "Green"));
  }
  nodes.push(...specialOrdersButton(context, view, GranaryText.Group, GranaryText.SpecialOrders));
  return nodes;
}

/**
 * Storage page of the bazaar and the storage yard: title, inner list of stored resources and their amounts.
 * @param {object} context game context
 * @param {object} view window view (building, type, heightBlocks)
 * @returns {Promise<object[]>} nodes
 */
export async function storagePage(context, view) {
  const { building, type, heightBlocks } = view;
  if (isGranary(type)) return granaryPage(context, view);
  const group = STORAGE_GROUPS.get(type) ?? 0;
  const nodes = [panel(0, 0, WIDTH_BLOCKS, heightBlocks), centred(0, TITLE_Y, WIDTH, [gameText(context, group, 0)], "Title")];
  const rows = storedRows(building);
  nodes.push(innerPanel(INNER_X, ROW_TOP - 4, INNER_WIDTH, Math.ceil((rows.length * 4) / 3)));
  nodes.push(...specialOrdersButton(context, view, ORDERS_TEXT_GROUP, ORDERS_TEXT_ENTRY));
  for (let index = 0; index < rows.length; index++) {
    const row = rows[index];
    const y = ROW_TOP + index * ROW_STEP;
    nodes.push(await resourceImage(context, row.resource, IMAGE_X, y));
    nodes.push(text(NAME_X, y + 4, [gameText(context, NAME_GROUP, row.resource)]));
    nodes.push(text(AMOUNT_X, y + 4, [amountText(context, row.amount)]));
  }
  return nodes;
}
