/**
 * Storage info page (the orders windows of BuildingInfoLive.c: OrdersBackground, bazaar, granary and storage yard).
 * It lists the stored resources with their amounts. The native order toggles are not drawn.
 */
import { BuildingType } from "../../../sim/buildMenu.js";
import {
  WIDTH, WIDTH_BLOCKS, centred, innerPanel, panel, text, resourceImage, gameText, amountText,
} from "../buildingInfoPage.js";

/** Title text group and entry of each storage type (OrdersBackground calls). */
export const STORAGE_TITLES = Object.freeze(new Map([
  [BuildingType.Bazaar, { group: 97, entry: 7 }],
  [BuildingType.BazaarUp, { group: 97, entry: 7 }],
  [BuildingType.Granary, { group: 98, entry: 6 }],
  [BuildingType.GranaryUp, { group: 98, entry: 6 }],
  [BuildingType.StorageYard, { group: 99, entry: 3 }],
  [BuildingType.StorageYardUp, { group: 99, entry: 3 }],
]));

/** Resource rows shown at most, and the row spacing and first row top of the list (window pixels). */
export const STORAGE_ROWS_MAX = 12;
const ROW_STEP = 20;
const ROW_TOP = 46;
const NAME_GROUP = 23;
const TITLE_Y = 10;
const AMOUNT_X = 260;
const NAME_X = 48;
const IMAGE_X = 24;
const INNER_X = 16;
const INNER_WIDTH = WIDTH_BLOCKS - 2;
/** Outer panel blocks beyond the inner list (OrdersBackground: blocks + 7). */
const FRAME_EXTRA_BLOCKS = 7;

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
 * Window height in blocks of a storage window: the outer panel of the rows plus the frame (OrdersBackground).
 * @param {number} rowCount number of resource rows
 * @returns {number} height in blocks
 */
export function storageHeightBlocks(rowCount) {
  return Math.ceil((rowCount * 4) / 3) + FRAME_EXTRA_BLOCKS;
}

/**
 * Storage page: title, inner list of stored resources and their amounts.
 * @param {object} context game context
 * @param {object} view window view (building, type, heightBlocks)
 * @returns {Promise<object[]>} nodes
 */
export async function storagePage(context, view) {
  const { building, type, heightBlocks } = view;
  const title = STORAGE_TITLES.get(type) ?? { group: 0, entry: type };
  const nodes = [panel(0, 0, WIDTH_BLOCKS, heightBlocks), centred(0, TITLE_Y, WIDTH, [gameText(context, title.group, title.entry)], "Title")];
  const rows = storedRows(building);
  nodes.push(innerPanel(INNER_X, ROW_TOP - 4, INNER_WIDTH, Math.ceil((rows.length * 4) / 3)));
  for (let index = 0; index < rows.length; index++) {
    const row = rows[index];
    const y = ROW_TOP + index * ROW_STEP;
    nodes.push(await resourceImage(context, row.resource, IMAGE_X, y));
    nodes.push(text(NAME_X, y + 4, [gameText(context, NAME_GROUP, row.resource)]));
    nodes.push(text(AMOUNT_X, y + 4, [amountText(context, row.amount)]));
  }
  return nodes;
}
