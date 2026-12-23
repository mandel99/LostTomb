/**
 * Info pages of the bazaar, the granary and the storage yard (InfoDrawBazaar, InfoDrawGranary and InfoDrawStorageYard
 * of BuildingInfoDrawLive.c) with their special orders button (StorageOrderForeground.c). The button switches the
 * window to the orders view (storageOrdersWindow.js).
 */
import { BuildingType, ResourceId } from "../../../sim/buildMenu.js";
import { WalkerState } from "../../../sim/cityState.js";
import { ServiceRoamerAction } from "../../../sim/walkerTypes/serviceRoamers.js";
import { storageOrdersVisibleRows, storageyardResourceAmount, storageyardSpaceInfo } from "../../../sim/storage.js";
import {
  BLOCK, WIDTH_BLOCKS, centred, innerPanel, multiline, resourceImage, gameText, frameTitle, hasRoad, noRoadNode, employmentNodes,
} from "../buildingInfoPage.js";
import { border, hitArea, penLine, runText } from "../../advisors/advisorPage.js";
import { DEFAULT_DISPLAY_MODE, availableLists, ordersPage, storageOrdersKey } from "../storageOrdersWindow.js";

/** Text groups of the three pages, the resource names and the amount words. */
const BAZAAR_GROUP = 97;
const GRANARY_GROUP = 98;
const YARD_GROUP = 99;
const RESOURCE_NAME_GROUP = 23;
const AMOUNT_WORD_GROUP = 8;
/** Amount word entry of the granary lines (singular; the plural follows). */
const AMOUNT_WORD_ENTRY = 16;
/** Plural names of the chariots and weapons follow this many entries after the singular ones. */
const PLURAL_NAME_OFFSET = 54;

const BazaarText = Object.freeze({ NoWorkers: 2, NoStock: 4, SpecialOrders: 6, BuyerWaiting: 10, BuyerGoing: 11, BuyerReturning: 12 });
const GranaryText = Object.freeze({ Storing: 2, SpaceFor: 3, NoGrain: 4, SpecialOrders: 5 });
const YardText = Object.freeze({ SpecialOrders: 2, Full: 13, NearlyFull: 14, CartWaiting: 15, CartReturning: 16, CartDelivering: 17, Block: 23, Blocks: 24, Empty: 22, CartFetching: 33 });

/** Help ids of the pages. */
const BAZAAR_HELP = 2;
const GRANARY_HELP = 3;
const YARD_HELP = 4;

/** Text left, message width, and the top of the no-road message of the bazaar and the storage yard. */
const TEXT_X = 32;
const TEXT_WIDTH = (WIDTH_BLOCKS - 4) * BLOCK;
const MESSAGE_Y = 56;
/** Text beside a carrier's load. */
const LOAD_TEXT_X = 64;
const LOAD_TEXT_WIDTH = (WIDTH_BLOCKS - 6) * BLOCK;
const INNER_X = 16;
const INNER_BLOCKS = 5;
/** Bazaar layout: the foods at 84, the goods at 104 (amounts at 110), 110 pixels a column, the workers and the buyer. */
const BAZAAR = Object.freeze({ emptyY: 45, foodY: 84, goodsY: 104, goodsAmountY: 110, column: 110, amountX: 32, innerY: 128,
  employmentY: 142, traderY: 184, returningIconY: 190 });
/** Granary layout: the stock line, the food cells, the workers and the cart line. */
const GRANARY = Object.freeze({ stockY: 40, storingX: 34, spaceX: 220, leftX: 34, rightX: 240, evenY: 68, oddY: 92, amountX: 34, amountDown: 7,
  innerY: 163, employmentY: 163, cartIconY: 200, cartTextY: 200 });
/** Storage yard layout: rows of 30 pixels from 45 in two columns of four, the workers, the cart line and the space line. */
const YARD = Object.freeze({ rowsY: 45, rowStep: 30, columnRows: 4, leftX: 10, rightX: 220, amountX: 24, amountDown: 7, nameDown: 22,
  innerY: 183, employmentY: 188, cartIconY: 228, cartTextY: 231, spaceUp: 85 });
/** Bays of a yard and the goods that fill one bay. */
const YARD_BAYS = 8;
const BAY_CAPACITY = 400;

/** Goods row of the bazaar, in native order. */
const BAZAAR_GOODS = Object.freeze([ResourceId.Pottery, ResourceId.LuxuryGoods, ResourceId.Linen, ResourceId.Beer]);
/** Stock index of the bazaar goods that are not foods (InventoryIndex). */
const GOODS_INDEX = Object.freeze({ [ResourceId.Beer]: 8, [ResourceId.Pottery]: 9, [ResourceId.Linen]: 10, [ResourceId.LuxuryGoods]: 11 });
/** Resources counted in blocks of 100 and those counted in single units of 100 (CountedBlocks and CountedUnits). */
const BLOCK_RESOURCES = new Set([ResourceId.PlainStone, ResourceId.Limestone, ResourceId.Granite, ResourceId.Sandstone, ResourceId.Marble]);
const UNIT_RESOURCES = new Set([...BLOCK_RESOURCES, ResourceId.Chariots, ResourceId.Weapons, ResourceId.Deben]);
const UNIT_SIZE = 100;

/** Cart actions on a ferry, whose text follows the action before the wait, and the actions of the two other cart texts. */
const FERRY_ACTIONS = new Set([6, 7]);
const DELIVERING_ACTIONS = new Set([11, 14, 17]);
const FETCHING_ACTIONS = new Set([15, 16, 18, 19, 20, 21]);

/** Special orders button (DrawOrdersButton): the border and click area, and the centred label above the window bottom. */
const ORDERS_BUTTON = Object.freeze({ x: 100, up: 34, width: (WIDTH_BLOCKS - 12) * BLOCK, height: 20, clickWidth: 272,
  labelX: 80, labelUp: 30, labelWidth: (WIDTH_BLOCKS - 10) * BLOCK });

/**
 * True for the granary types.
 * @param {number} type BuildingType value
 * @returns {boolean} true for a granary
 */
export function isGranary(type) {
  return type === BuildingType.Granary || type === BuildingType.GranaryUp;
}

/**
 * Bazaar stock of a resource (MarketInventory). A resource without a slot reads the word before the slots.
 * @param {{resourceStock?: number[], farmProgress?: number}} building bazaar record
 * @param {number} resource resource id
 * @returns {number} the stock
 */
export function bazaarStock(building, resource) {
  const index = resource >= ResourceId.Grain && resource <= ResourceId.GameMeat ? resource - ResourceId.Grain : GOODS_INDEX[resource] ?? -1;
  return index < 0 ? building.farmProgress ?? 0 : building.resourceStock?.[index] ?? 0;
}

/**
 * Text entry of a cart by its action (CartText); a cart at a ferry shows the action it had before the wait.
 * @param {{actionState: number, actionStateBeforeWait?: number}} cart walker record of the cart
 * @returns {number} entry of the storage yard group
 */
export function cartTextEntry(cart) {
  const action = FERRY_ACTIONS.has(cart.actionState) ? cart.actionStateBeforeWait ?? 0 : cart.actionState;
  if (DELIVERING_ACTIONS.has(action)) return YardText.CartDelivering;
  return FETCHING_ACTIONS.has(action) ? YardText.CartFetching : YardText.CartReturning;
}

/**
 * Goods held by the bays of a storage yard (InfoDrawStorageYard): the resources with stock in id order, the used bays.
 * @param {{buildings: object[]}} state city state
 * @param {number} buildingId storage yard root
 * @returns {{resources: number[], partsUsed: number}} stored resources and the number of bays holding goods
 */
export function yardStock(state, buildingId) {
  const held = new Set();
  let partsUsed = 0;
  let part = buildingId;
  for (let bay = 0; bay < YARD_BAYS; bay += 1) {
    part = state.buildings[part]?.nextPartBuildingId ?? 0;
    if (part <= 0) continue;
    const room = state.buildings[part];
    if ((room?.storedAmount ?? 0) > 0) {
      held.add(room.subtype);
      partsUsed += 1;
    }
  }
  const resources = [...held].filter((resource) => resource >= ResourceId.Grain && resource < ResourceId.ResourceStorableEnd);
  return { resources: resources.sort((a, b) => a - b), partsUsed };
}

/**
 * Living walker of a walker slot, or null (WalkerAlive).
 * @param {object} state city state
 * @param {number} id walker id
 * @returns {object|null} the walker record
 */
function livingWalker(state, id) {
  const walker = id ? state.walkers?.[id] : null;
  return walker && walker.state === WalkerState.Alive ? walker : null;
}

/**
 * Green message under the workers panel (WalkerText).
 * @param {object} context game context
 * @param {number} group text group
 * @param {number} entry text entry
 * @param {number} y top in window pixels
 * @param {boolean} [beside] whether the text stands beside a load picture
 * @returns {object} the text node
 */
function walkerMessage(context, group, entry, y, beside = false) {
  return multiline(beside ? LOAD_TEXT_X : TEXT_X, y, beside ? LOAD_TEXT_WIDTH : TEXT_WIDTH, [gameText(context, group, entry)], "Green");
}

/**
 * Black message of a page (Description).
 * @param {object} context game context
 * @param {number} group text group
 * @param {number} entry text entry
 * @param {number} y top in window pixels
 * @returns {object} the text node
 */
function description(context, group, entry, y) {
  return multiline(TEXT_X, y, TEXT_WIDTH, [gameText(context, group, entry)]);
}

/**
 * Inner panel with the workers of the building.
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} innerY panel top
 * @param {number} employmentY top of the employment block
 * @returns {Promise<object[]>} nodes
 */
async function workersBlock(context, view, innerY, employmentY) {
  return [innerPanel(INNER_X, innerY, WIDTH_BLOCKS - 2, INNER_BLOCKS),
    ...await employmentNodes(context, employmentY, view.building, view.laborers ?? 0, view.cityPopulation ?? 0, view.allocated)];
}

/**
 * Line about the building's cart (CartWalker): its load and errand, or that it waits while the building has workers.
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} iconY top of the load picture
 * @param {number} textY top of the text
 * @returns {Promise<object[]>} nodes
 */
async function cartNodes(context, view, iconY, textY) {
  const { building, state } = view;
  const cart = livingWalker(state, building.walkerId) ?? livingWalker(state, building.shipwrightBoatId);
  if (!cart) return (building.numWorkers ?? 0) > 0 ? [walkerMessage(context, YARD_GROUP, YardText.CartWaiting, textY)] : [];
  return [await resourceImage(context, cart.resourceId, TEXT_X, iconY), walkerMessage(context, YARD_GROUP, cartTextEntry(cart), textY, true)];
}

/**
 * Special orders button at the bottom of the window (DrawOrdersButton). It switches the window to the orders view.
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} group text group of the label
 * @param {number} entry text entry of the label
 * @returns {object[]} the border, the label and the click area
 */
function specialOrdersButton(context, view, group, entry) {
  const bottom = view.heightBlocks * BLOCK;
  const label = gameText(context, group, entry);
  const frame = border(ORDERS_BUTTON.x, bottom - ORDERS_BUTTON.up, ORDERS_BUTTON.width, ORDERS_BUTTON.height);
  const hit = hitArea(ORDERS_BUTTON.x, bottom - ORDERS_BUTTON.up, ORDERS_BUTTON.clickWidth, ORDERS_BUTTON.height, () => {
    view.ordersShown = true;
    view.redraw?.();
  }, frame);
  hit.setAttribute("aria-label", label);
  return [frame, centred(ORDERS_BUTTON.labelX, bottom - ORDERS_BUTTON.labelUp, ORDERS_BUTTON.labelWidth, [label]), hit];
}

/**
 * Stock rows of a bazaar (BazaarStock): the available foods and the four goods with their amounts.
 * @param {object} context game context
 * @param {object} building bazaar record
 * @param {number[]} foods foods available to the city
 * @returns {Promise<object[]>} nodes
 */
async function bazaarStockNodes(context, building, foods) {
  const nodes = [];
  const total = foods.reduce((sum, food) => sum + bazaarStock(building, food), 0);
  if (foods.length < 1 || total === 0) nodes.push(description(context, BAZAAR_GROUP, BazaarText.NoStock, BAZAAR.emptyY));
  const rows = [[foods, BAZAAR.foodY, BAZAAR.foodY], [BAZAAR_GOODS, BAZAAR.goodsY, BAZAAR.goodsAmountY]];
  for (const [resources, iconY, amountY] of rows) {
    for (const [column, resource] of resources.entries()) {
      const x = TEXT_X + column * BAZAAR.column;
      nodes.push(await resourceImage(context, resource, x, iconY));
      nodes.push(...await penLine(context, x + BAZAAR.amountX, amountY, [{ number: bazaarStock(building, resource) }], "Black"));
    }
  }
  return nodes;
}

/**
 * Bazaar page (InfoDrawBazaar): the stock, the workers and the buyer.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function bazaarPage(context, view) {
  const { building, state, heightBlocks } = view;
  view.helpId = BAZAAR_HELP;
  const nodes = frameTitle(context, heightBlocks, BAZAAR_GROUP, 0);
  if (!hasRoad(building)) nodes.push(noRoadNode(context, MESSAGE_Y));
  else if ((building.numWorkers ?? 0) < 1) nodes.push(description(context, BAZAAR_GROUP, BazaarText.NoWorkers, MESSAGE_Y));
  else nodes.push(...await bazaarStockNodes(context, building, availableLists(state).foods));
  nodes.push(...await workersBlock(context, view, BAZAAR.innerY, BAZAAR.employmentY));
  const buyer = livingWalker(state, building.walkerId);
  if (buyer) {
    const returning = buyer.actionState === ServiceRoamerAction.returning;
    nodes.push(await resourceImage(context, buyer.resourceId, TEXT_X, returning ? BAZAAR.returningIconY : BAZAAR.traderY),
      walkerMessage(context, BAZAAR_GROUP, returning ? BazaarText.BuyerReturning : BazaarText.BuyerGoing, BAZAAR.traderY, true));
  } else if ((building.numWorkers ?? 0) > 0) nodes.push(walkerMessage(context, BAZAAR_GROUP, BazaarText.BuyerWaiting, BAZAAR.traderY));
  nodes.push(...specialOrdersButton(context, view, BAZAAR_GROUP, BazaarText.SpecialOrders));
  return nodes;
}

/**
 * Stock lines of a granary (GranaryStock): the stored food, the free space and one cell for each available food.
 * @param {object} context game context
 * @param {object} building granary record
 * @param {number[]} foods foods available to the city
 * @returns {Promise<object[]>} nodes
 */
async function granaryStockNodes(context, building, foods) {
  const stored = building.granaryResourceStored ?? [];
  let total = 0;
  for (let resource = ResourceId.Grain; resource <= ResourceId.GameMeat; resource += 1) total += stored[resource] ?? 0;
  const word = (plural) => runText(context, AMOUNT_WORD_GROUP, AMOUNT_WORD_ENTRY + (plural ? 1 : 0));
  const line = (x, entry, value) => penLine(context, x, GRANARY.stockY,
    [{ text: runText(context, GRANARY_GROUP, entry) }, { amount: { value, word } }], "Black");
  const nodes = [...await line(GRANARY.storingX, GranaryText.Storing, total), ...await line(GRANARY.spaceX, GranaryText.SpaceFor, stored[0] ?? 0)];
  for (const [index, food] of foods.entries()) {
    const x = index < 2 ? GRANARY.leftX : GRANARY.rightX;
    const y = index % 2 === 0 ? GRANARY.evenY : GRANARY.oddY;
    nodes.push(await resourceImage(context, food, x, y), ...await penLine(context, x + GRANARY.amountX, y + GRANARY.amountDown,
      [{ number: stored[food] ?? 0 }, { text: runText(context, RESOURCE_NAME_GROUP, food) }], "Black"));
  }
  return nodes;
}

/**
 * Granary page (InfoDrawGranary): the stock, the workers and the cart.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function granaryPage(context, view) {
  const { building, state, heightBlocks } = view;
  view.helpId = GRANARY_HELP;
  const nodes = frameTitle(context, heightBlocks, GRANARY_GROUP, 0);
  if (!hasRoad(building)) nodes.push(noRoadNode(context, GRANARY.stockY));
  else if ((state.kingdomSuppliesGrain ?? 0) !== 0) nodes.push(description(context, GRANARY_GROUP, GranaryText.NoGrain, GRANARY.stockY));
  else nodes.push(...await granaryStockNodes(context, building, availableLists(state).foods));
  nodes.push(...await workersBlock(context, view, GRANARY.innerY, GRANARY.employmentY));
  nodes.push(...await cartNodes(context, view, GRANARY.cartIconY, GRANARY.cartTextY));
  nodes.push(...specialOrdersButton(context, view, GRANARY_GROUP, GranaryText.SpecialOrders));
  return nodes;
}

/**
 * One goods cell of a storage yard (StorageGood): the picture, the amount and the name; red when every bay is used and
 * the bays of the resource are full.
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} resource resource id
 * @param {number} row cell index
 * @param {number} partsUsed bays holding goods
 * @returns {Promise<object[]>} nodes
 */
async function yardGood(context, view, resource, row, partsUsed) {
  const stored = storageyardResourceAmount(view.state, view.buildingId, resource);
  const right = row >= YARD.columnRows;
  const x = right ? YARD.rightX : YARD.leftX;
  const y = YARD.rowsY + (row - (right ? YARD.columnRows : 0)) * YARD.rowStep;
  const font = stored % BAY_CAPACITY === 0 && partsUsed === YARD_BAYS ? "Red" : "Black";
  const amount = UNIT_RESOURCES.has(resource) ? Math.trunc(stored / UNIT_SIZE) : stored;
  const line = (top, last) => penLine(context, x + YARD.amountX, top, [{ number: amount }, last], font);
  const nodes = [await resourceImage(context, resource, x, y)];
  if (BLOCK_RESOURCES.has(resource)) {
    nodes.push(...await line(y + YARD.amountDown, { text: runText(context, YARD_GROUP, amount === 1 ? YardText.Block : YardText.Blocks) }));
    /* The name stands below the block word, at the same pen position. */
    nodes.push((await line(y + YARD.nameDown, { text: runText(context, RESOURCE_NAME_GROUP, resource) })).at(-1));
    return nodes;
  }
  const plural = (resource === ResourceId.Chariots || resource === ResourceId.Weapons) && amount !== 1;
  nodes.push(...await line(y + YARD.amountDown, { text: runText(context, RESOURCE_NAME_GROUP, resource + (plural ? PLURAL_NAME_OFFSET : 0)) }));
  return nodes;
}

/**
 * Storage yard page (InfoDrawStorageYard): the stored goods, the workers, the cart and the space left.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function yardPage(context, view) {
  const { building, state, buildingId, heightBlocks } = view;
  view.helpId = YARD_HELP;
  const nodes = frameTitle(context, heightBlocks, YARD_GROUP, 0);
  const { resources, partsUsed } = yardStock(state, buildingId);
  if (!hasRoad(building)) nodes.push(noRoadNode(context, MESSAGE_Y));
  else if (partsUsed === 0) nodes.push(description(context, YARD_GROUP, YardText.Empty, MESSAGE_Y));
  else for (const [row, resource] of resources.entries()) nodes.push(...await yardGood(context, view, resource, row, partsUsed));
  nodes.push(...await workersBlock(context, view, YARD.innerY, YARD.employmentY));
  nodes.push(...await cartNodes(context, view, YARD.cartIconY, YARD.cartTextY));
  const space = storageyardSpaceInfo(state, buildingId);
  if (space !== 0) nodes.push(description(context, YARD_GROUP, space === 1 ? YardText.Full : YardText.NearlyFull, heightBlocks * BLOCK - YARD.spaceUp));
  nodes.push(...specialOrdersButton(context, view, YARD_GROUP, YardText.SpecialOrders));
  /* The arrow and page keys change the first order row behind the stock view too (WindowProcedureKeys.c). */
  view.onKey = (key) => {
    const visible = storageOrdersVisibleRows(context.settings?.displayMode || DEFAULT_DISPLAY_MODE);
    storageOrdersKey(state.buildings[buildingId], key, { ordersShown: false, visible, count: availableLists(state).resources.length });
  };
  return nodes;
}

/**
 * Page of a storage building: its orders view once the special orders button was pressed, else its stock page.
 * @param {object} context game context
 * @param {object} view window view (building, buildingId, type, state, heightBlocks, ordersShown)
 * @returns {Promise<object[]>} nodes
 */
export async function storagePage(context, view) {
  const { type } = view;
  if (view.ordersShown) return ordersPage(context, view);
  if (isGranary(type)) return granaryPage(context, view);
  return type === BuildingType.StorageYard || type === BuildingType.StorageYardUp ? yardPage(context, view) : bazaarPage(context, view);
}
