/**
 * Special orders window of a granary or a storage yard (native BuildingInfoLive orders windows and the policy
 * cycle of StorageOrderCycle). Each resource row shows its policy and a button that cycles it; the bottom buttons
 * set every row to one policy. The policies are written to the storage record (state.storages[storageId]
 * .resourceState), which the storage walkers read (sim/storage.js).
 */
import { BuildingType, ResourceId } from "../../sim/buildMenu.js";
import { BuildingState } from "../../sim/cityState.js";
import { storageRecordOf, buildingOf, GOLD_RESOURCE } from "../../sim/storage.js";
import { panel, centred, text, gameText, WIDTH, WIDTH_BLOCKS, BLOCK, ImageTag, HelpCloseOffset, windowImageButton } from "./buildingInfoPage.js";
import { nativeWindow } from "../dialogs.js";
import { el, place } from "../dom.js";

/** Storage order values (native StorageOrder: Accept 0, Refuse 1, Get 2, Empty 3). */
export const StorageOrder = Object.freeze({ Accept: 0, Refuse: 1, Get: 2, Empty: 3 });

/** Text groups and entries of the window (group 99 storage orders, group 98 granary, group 23 resource names). */
const ORDER_GROUP = 99;
const ORDER_TEXT = Object.freeze({ Title: 2, AcceptNone: 7, DontAccept: 8, Accept: 18, Get: 19, Empty: 21 });
const GRANARY_GROUP = 98;
const GRANARY_TITLE = 5;
const RESOURCE_NAME_GROUP = 23;
/** Rows shown at most (the native list scrolls; the rows past this are not reachable yet). */
const ROWS_SHOWN = 12;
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
/** Bottom buttons row: distance above the window bottom and the close button record (window pixels). */
const BOTTOM_UP = 40;
const CLOSE_BUTTON = Object.freeze({ x: 424, y: 3, width: 24, height: 24 });
const ALL_EMPTY_LABEL = "Empty all";

/**
 * True for the granary types (their window has the food orders).
 * @param {number} type BuildingType value
 * @returns {boolean} true for a granary
 */
function isGranary(type) {
  return type === BuildingType.Granary || type === BuildingType.GranaryUp;
}

/**
 * Next policy of a resource when its order button is pressed (native cycle): Accept goes to Don't Accept,
 * Don't Accept to Accept, Get to Empty and Empty to Don't Accept.
 * @param {number} policy current StorageOrder value
 * @returns {number} the next StorageOrder value
 */
export function nextStorageOrder(policy) {
  switch (policy) {
    case StorageOrder.Accept: return StorageOrder.Refuse;
    case StorageOrder.Refuse: return StorageOrder.Accept;
    case StorageOrder.Get: return StorageOrder.Empty;
    default: return StorageOrder.Refuse;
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
 * Builds the window nodes for the current policies of a storage record. Each order button writes the next
 * policy to the record and redraws.
 * @param {object} context game context
 * @param {object} record storage record whose resourceState is edited
 * @param {number} type BuildingType of the storage building
 * @param {() => void} redraw redraws the window after a change
 * @param {() => void} close closes the window
 * @param {object} closeButton the close button node (built once by the caller)
 * @returns {object[]} window nodes
 */
function ordersNodes(context, record, type, redraw, closeButton) {
  const resources = orderResources(type, record.resourceState.length);
  const shown = resources.slice(0, ROWS_SHOWN);
  const heightBlocks = Math.ceil((shown.length * 4) / 3) + FRAME_EXTRA_BLOCKS;
  const title = isGranary(type) ? gameText(context, GRANARY_GROUP, GRANARY_TITLE) : gameText(context, ORDER_GROUP, ORDER_TEXT.Title);
  const nodes = [panel(0, 0, WIDTH_BLOCKS, heightBlocks), centred(0, 10, WIDTH, [title], "Title")];
  shown.forEach((resource, index) => {
    const y = ROW_TOP + index * ROW_STEP;
    const policy = record.resourceState[resource] ?? StorageOrder.Refuse;
    nodes.push(text(NAME_X, y + 4, [gameText(context, RESOURCE_NAME_GROUP, resource)]));
    const button = el("button", { type: "button", class: "label" }, policyLabel(context, policy, resource));
    button.addEventListener("click", () => {
      record.resourceState[resource] = nextStorageOrder(policy);
      redraw();
    });
    nodes.push(place(button, BUTTON_X, y, BUTTON_WIDTH, BUTTON_HEIGHT));
  });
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
  return nodes;
}

/**
 * Opens the special orders window of a granary or storage yard. The edits go to the storage record of the
 * building (state.storages[storageId]). Resolves when the window closes, or at once when the building has no
 * storage record.
 * @param {object} context game context (texts, imageTags, sprites)
 * @param {{buildings: Array, storages: Array}} state city state
 * @param {number} buildingId index of the storage building in state.buildings
 * @returns {Promise<void>} resolves when the window is closed
 */
export async function openSpecialOrders(context, state, buildingId) {
  const building = buildingOf(state, buildingId);
  const record = building && building.state === BuildingState.InUse ? storageRecordOf(state, building) : null;
  if (!record) return;
  record.resourceState = record.resourceState ?? [];
  let done = null;
  const closeButton = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, x: 0, y: 0, width: CLOSE_BUTTON.width, height: CLOSE_BUTTON.height },
    "Close", () => done?.(true));
  await nativeWindow((redraw, close) => {
    done = close;
    return ordersNodes(context, record, building.buildingType, redraw, closeButton);
  }, null, "city-window building-info-window");
}
