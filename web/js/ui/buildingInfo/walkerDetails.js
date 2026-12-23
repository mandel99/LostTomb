/**
 * The bordered box of the walker shown in the info window (InfoDrawWalker in BuildingInfoContentLive.c): its portrait,
 * name, kind, load, route and phrase, with the panels of the traders, enemies, ships, carriers and buyers.
 */
import { ResourceId } from "../../sim/buildMenu.js";
import { CartPusherAction, MarketBuyerAction, WarehousemanAction } from "../../sim/cargoWalkers.js";
import { cityObject, hasTradeLimit, raTradeValues } from "../../sim/empire.js";
import { traderRecordOf, TRADER_RESOURCE_COUNT } from "../../sim/traderRecords.js";
import { DockerAction } from "../../sim/walkerTypes/dockPushers.js";
import { HunterAction } from "../../sim/walkerTypes/hunters.js";
import { TradeCaravanAction } from "../../sim/walkerTypes/traders.js";
import { TradeShipAction } from "../../sim/walkerTypes/tradeShips.js";
import { border, runText } from "../advisors/advisorPage.js";
import { isUnitResource } from "../advisors/pages/tradePage.js";
import { GameFont } from "../gameFont.js";
import { BLOCK, ImageTag, WIDTH_BLOCKS, gameText, multiline, sprite, text } from "./buildingInfoPage.js";
import { ENEMY_FORMATION_GROUP, ENEMY_FORMATION_OFFSET, WALKER_KIND_GROUP, enemyPanelKind, walkerNameEntry } from "./walkerInfo.js";
import { WalkerKind, buildingGroupIndex, phraseEntry, phraseGroup, portraitImage } from "./walkerPhrase.js";

/** The box, the portrait and the text lines in window pixels. */
const BOX = Object.freeze({ x: 24, y: 102, width: (WIDTH_BLOCKS - 3) * BLOCK, height: 122 });
const PORTRAIT = Object.freeze({ x: 28, y: 112 });
const NAME = Object.freeze({ x: 90, y: 108 });
const KIND = Object.freeze({ x: 92, y: 139 });
const ENEMY = Object.freeze({ x: 28, nameY: 108, kindY: 149 });
const PHRASE = Object.freeze({ x: 90, y: 160, carrierY: 170, width: (WIDTH_BLOCKS - 9) * BLOCK });
/** Goods picture of a buyer, delivery boy or hunter, and the step between two pictures. */
const GOODS_ICON_Y = 135;
const GOODS_ICON_STEP = 32;
const BUYER_TEXT_X = 90;
const HUNTER_TEXT_X = 94;
/** Load and route lines of a carrier. */
const LOAD = Object.freeze({ iconX: 92, iconY: 150, x: 110, y: 152 });
const ROUTE = Object.freeze({ x: 40, y: 200 });

/** Text groups: the walker texts, building names, resource names, stone amounts and god titles. */
const WALKER_TEXT_GROUP = 129;
const BUILDING_NAME_GROUP = 41;
const RESOURCE_NAME_GROUP = 23;
const YARD_GROUP = 99;
const GOD_GROUP = 59;
/** Entries of the walker texts. */
const WalkerText = Object.freeze({
  buys: 2, sells: 3, bought: 4, sold: 5, shipWaiting: 6, shipDocked: 7, leaving: 8, shipOther: 9, caravanTrading: 10,
  caravanToYard: 12, leavingEmpty: 13, from: 14, goingTo: 15, returningTo: 16, fetching: 17, carrying: 18, unitsOf: 20, delivering: 21,
});
/** Yard entries: "block of", "blocks of"; the plural weapon and chariot names lie this far after the resource. */
const BLOCK_ENTRY = 23;
const BLOCKS_ENTRY = 24;
const PLURAL_NAME_OFFSET = 54;
/** Kind text of a carrier behind its building's name, and the title of a priest of Bast. */
const CARRIER_KIND_ENTRY = 4;
const BAST_PRIEST_ENTRY = 38;
const BAST_GROUP = 4;
/** Hundredths of a counted unit. */
const UNIT = 100;

/** Trader panel: left edge, kind line, action line and the top of the text and pictures of the two goods rows. */
const TRADER = Object.freeze({ x: 40, kindY: 110, actionY: 150, buyY: 170, buyIconY: 167, sellY: 200, sellIconY: 197, step: 25 });
/** City name groups, modern and classical. */
const CITY_NAMES_GROUP = 195;
const CLASSICAL_CITY_NAMES_GROUP = 21;

/** Walker types with a trader panel, and the carriers with a load and a route. */
const TRADER_KINDS = new Set([WalkerKind.TradeCaravan, WalkerKind.TradeShip, WalkerKind.CaravanDonkey]);
const CARRIER_KINDS = new Set([WalkerKind.DeliveryMan, WalkerKind.Warehouseman, WalkerKind.Docker]);
const LABORER = 85;
const SLED_PULLER = 96;

/** Resources of the twelve house stock slots a buyer or delivery boy carries. */
export const STOCK_SLOT_RESOURCES = Object.freeze([
  ResourceId.Grain, ResourceId.Meat, ResourceId.Lettuce, ResourceId.Chickpeas, ResourceId.Pomegranates, ResourceId.Figs,
  ResourceId.Fish, ResourceId.GameMeat, ResourceId.Beer, ResourceId.Pottery, ResourceId.Linen, ResourceId.LuxuryGoods,
]);
const STONES = new Set([ResourceId.PlainStone, ResourceId.Limestone, ResourceId.Granite, ResourceId.Sandstone, ResourceId.Marble]);

/** A line whose texts, numbers and pictures follow one pen, as the shared text width carries it. */
class PenRow {
  /**
   * @param {object} context game context with texts, fonts and sprites
   * @param {object[]} nodes page nodes the row draws into
   * @param {string} [font] font of the row
   */
  constructor(context, nodes, font = "Green") {
    this.context = context;
    this.nodes = nodes;
    this.font = font;
    this.pen = 0;
  }

  /** Draws a text entry at x plus the pen and moves the pen behind it. */
  async text(group, entry, x, y) {
    const run = runText(this.context, group, entry);
    this.nodes.push(text(x + this.pen, y, run, this.font));
    this.pen += await this.context.fonts.penAdvance(run, GameFont[this.font]);
  }

  /** Draws a number with its blank prefix and suffix at x plus the pen and moves the pen behind it. */
  async number(value, x, y) {
    const run = `@${value} `;
    const space = await this.context.fonts.spaceWidth(GameFont[this.font]);
    this.nodes.push(text(x + this.pen + space, y, String(value), this.font));
    this.pen += await this.context.fonts.penAdvance(run, GameFont[this.font]);
  }

  /** Draws a resource picture at x plus the pen; the pen stays. */
  async resource(resource, x, y) {
    this.nodes.push(await sprite(this.context, ImageTag.Resources, resource, x + this.pen, y));
  }
}

/** Name line of a walker, when it has a name. */
function nameNodes(context, walker, x, y) {
  const name = walkerNameEntry(walker);
  return name ? [text(x, y, gameText(context, name.group, name.entry), "Heading")] : [];
}

/** Phrase of a walker wrapped beside the portrait (WalkerPhrase). */
function phraseNodes(context, walker, ctx, y) {
  const group = phraseGroup(walker, ctx);
  const entry = phraseEntry(walker);
  return group !== -1 && entry !== null ? [multiline(PHRASE.x, y, PHRASE.width, [gameText(context, group, entry)], "Green")] : [];
}

/** Portrait of a walker, when its kind has one (WalkerPortrait). */
async function portraitNodes(context, walker, ctx) {
  const image = portraitImage(walker, ctx);
  return image ? [await sprite(context, image.group, image.offset, PORTRAIT.x, PORTRAIT.y)] : [];
}

/** True while a carrier brings goods home (CarrierReturning). */
function carrierReturning({ type, actionState: action }) {
  if (type === WalkerKind.DeliveryMan) return action === CartPusherAction.returning;
  if (type === WalkerKind.Warehouseman) {
    return action === WarehousemanAction.leave || action === WarehousemanAction.returnFood || action === WarehousemanAction.returnGoods;
  }
  return action === DockerAction.waitingToLoad || action === DockerAction.toShip || action === DockerAction.returning;
}

/**
 * Panel of a delivery man, warehouseman or docker (CarrierInfo): portrait, name, workplace, load, phrase and route.
 * @param {object} context game context
 * @param {object} walker walker record
 * @param {{buildings?: object[]}} ctx buildings and scenario climate
 * @returns {Promise<object[]>} nodes
 */
async function carrierNodes(context, walker, ctx) {
  const nodes = [...await portraitNodes(context, walker, ctx), ...nameNodes(context, walker, NAME.x, NAME.y)];
  const buildingName = (id) => ctx.buildings?.[id]?.buildingType ?? 0;
  const kind = new PenRow(context, nodes);
  await kind.text(BUILDING_NAME_GROUP, buildingName(walker.buildingId), KIND.x, KIND.y);
  await kind.text(WALKER_KIND_GROUP, CARRIER_KIND_ENTRY, KIND.x, KIND.y);
  const resource = walker.resourceId ?? 0;
  const idle = walker.type === WalkerKind.Docker && walker.actionState === DockerAction.idle;
  const load = new PenRow(context, nodes);
  if (!idle && walker.carriedAmount && resource !== ResourceId.ResourceNone) await load.resource(resource, LOAD.iconX, LOAD.iconY);
  const stored = ((walker.carriedAmount ?? 0) << 16) >> 16;
  const amount = isUnitResource(resource) ? Math.trunc(stored / UNIT) : stored;
  if (amount !== 0) {
    await load.number(amount, LOAD.x, LOAD.y);
    const counted = resource === ResourceId.Chariots || resource === ResourceId.Weapons;
    if (STONES.has(resource)) await load.text(YARD_GROUP, amount === 1 ? BLOCK_ENTRY : BLOCKS_ENTRY, LOAD.x, LOAD.y);
    else if (!counted && resource !== ResourceId.ResourceNone) await load.text(WALKER_TEXT_GROUP, WalkerText.unitsOf, LOAD.x, LOAD.y);
    await load.text(RESOURCE_NAME_GROUP, counted && amount !== 1 ? resource + PLURAL_NAME_OFFSET : resource, LOAD.x, LOAD.y);
  }
  nodes.push(...phraseNodes(context, walker, ctx, PHRASE.carrierY));
  const home = walker.buildingId;
  const destination = walker.entertainmentBuildingId;
  if (home && destination && !idle) {
    const returning = carrierReturning(walker);
    const route = new PenRow(context, nodes);
    await route.text(WALKER_TEXT_GROUP, returning ? WalkerText.returningTo : WalkerText.goingTo, ROUTE.x, ROUTE.y);
    await route.text(BUILDING_NAME_GROUP, buildingName(returning ? home : destination), ROUTE.x, ROUTE.y);
    await route.text(WALKER_TEXT_GROUP, WalkerText.from, ROUTE.x, ROUTE.y);
    await route.text(BUILDING_NAME_GROUP, buildingName(returning ? destination : home), ROUTE.x, ROUTE.y);
  }
  return nodes;
}

/**
 * Pictures of the goods of a bazaar buyer: the slots it goes for, or only those it bought any of on its way home
 * (BuildingInfoDrawCarriedGoods and BuildingInfoDrawWalkerGoods).
 * @param {{carriedGoods?: number[], buyerAmounts?: number[]}} walker walker record
 * @param {boolean} bought true for the goods bought
 * @returns {number[]} resource ids in drawing order
 */
export function buyerGoods(walker, bought) {
  const goods = [];
  (walker.carriedGoods ?? []).forEach((slot, index) => {
    if (slot !== -1 && (!bought || (walker.buyerAmounts?.[index] ?? 0) > 0)) goods.push(STOCK_SLOT_RESOURCES[slot]);
  });
  return goods;
}

/**
 * Panel of a bazaar buyer, delivery boy or hunter: the kind line goes on with what the walker brings.
 * @param {object} context game context
 * @param {object} walker walker record
 * @param {object} ctx buildings and scenario climate
 * @returns {Promise<object[]>} nodes
 */
async function goodsWalkerNodes(context, walker, ctx) {
  const nodes = [...await portraitNodes(context, walker, ctx), ...nameNodes(context, walker, NAME.x, NAME.y)];
  const row = new PenRow(context, nodes);
  await row.text(WALKER_KIND_GROUP, walker.type, KIND.x, KIND.y);
  if (walker.type === WalkerKind.DeliveryBoy) {
    await row.text(WALKER_TEXT_GROUP, WalkerText.delivering, BUYER_TEXT_X, KIND.y);
    const resource = STOCK_SLOT_RESOURCES[walker.carrierStockIndex ?? 0];
    if (resource !== undefined) await row.resource(resource, BUYER_TEXT_X, GOODS_ICON_Y);
  } else if (walker.type === WalkerKind.Hunter) {
    if (walker.actionState === HunterAction.returning) {
      await row.text(WALKER_TEXT_GROUP, WalkerText.carrying, HUNTER_TEXT_X, KIND.y);
      await row.resource(ResourceId.GameMeat, HUNTER_TEXT_X, GOODS_ICON_Y);
    }
  } else if (walker.actionState === MarketBuyerAction.toSource || walker.actionState === MarketBuyerAction.returnHome) {
    const home = walker.actionState === MarketBuyerAction.returnHome;
    await row.text(WALKER_TEXT_GROUP, home ? WalkerText.carrying : WalkerText.fetching, BUYER_TEXT_X, KIND.y);
    for (const [index, resource] of buyerGoods(walker, home).entries()) {
      await row.resource(resource, BUYER_TEXT_X + index * GOODS_ICON_STEP, GOODS_ICON_Y);
    }
  }
  nodes.push(...phraseNodes(context, walker, ctx, PHRASE.y));
  return nodes;
}

/**
 * Text entry of a trader's action line (TraderInfo).
 * @param {number} type type of the clicked walker
 * @param {number} action action state of the ship or caravan leader
 * @param {boolean} traded whether the trader has bought or sold anything
 * @returns {number} entry of the walker texts
 */
export function traderActionEntry(type, action, traded) {
  if (type === WalkerKind.TradeShip) {
    if (action === TradeShipAction.atWaitingPoint) return WalkerText.shipWaiting;
    if (action === TradeShipAction.docked) return WalkerText.shipDocked;
    return action === TradeShipAction.leaving ? WalkerText.leaving : WalkerText.shipOther;
  }
  if (action === TradeCaravanAction.trading) return WalkerText.caravanTrading;
  if (action === TradeCaravanAction.leaving) return traded ? WalkerText.leaving : WalkerText.leavingEmpty;
  return action === TradeCaravanAction.toYard ? WalkerText.caravanToYard : WalkerText.leaving;
}

/**
 * One goods row of a trader (CityTradeRow and TraderRow): the heading, then each good's amount, when given, and picture.
 * @param {object} context game context
 * @param {object[]} nodes page nodes
 * @param {number} entry heading entry
 * @param {{y: number, iconY: number}} place top of the texts and of the pictures
 * @param {Array<{resource: number, amount?: number}>} goods goods in resource order
 */
async function tradeRow(context, nodes, entry, { y, iconY }, goods) {
  const row = new PenRow(context, nodes);
  await row.text(WALKER_TEXT_GROUP, entry, TRADER.x, y);
  for (const { resource, amount } of goods) {
    if (amount !== undefined) await row.number(amount, TRADER.x, y);
    await row.resource(resource, TRADER.x, iconY);
    row.pen += TRADER.step;
  }
}

/**
 * Panel of a caravan leader, a donkey (through its leader) or a trade ship (TraderInfo): the kind and city, the action,
 * and the goods bought and sold, or those the route allows before the first trade.
 * @param {object} context game context
 * @param {object} walker clicked walker
 * @param {{state?: object, classicalNames?: boolean}} ctx city state and name choice
 * @returns {Promise<object[]>} nodes
 */
async function traderNodes(context, walker, ctx) {
  const { state } = ctx;
  let leader = walker;
  for (let step = 0; step < 2 && leader.type === WalkerKind.CaravanDonkey; step += 1) leader = state.walkers[leader.leadingWalkerId] ?? leader;
  const empire = state.empire ?? { objects: [], limits: [] };
  const city = cityObject(empire, leader.tradeCityId ?? 0);
  const record = traderRecordOf(state, leader);
  const traded = Boolean(record && (record.soldCount || record.boughtCount));
  const nodes = [];
  const kind = new PenRow(context, nodes);
  await kind.text(WALKER_KIND_GROUP, walker.type, TRADER.x, TRADER.kindY);
  if (city) await kind.text(ctx.classicalNames ? CLASSICAL_CITY_NAMES_GROUP : CITY_NAMES_GROUP, city.nameId, TRADER.x, TRADER.kindY);
  await new PenRow(context, nodes).text(WALKER_TEXT_GROUP, traderActionEntry(walker.type, leader.actionState, traded), TRADER.x, TRADER.actionY);
  const resources = Array.from({ length: TRADER_RESOURCE_COUNT - 1 }, (_, index) => index + 1);
  const buy = { y: TRADER.buyY, iconY: TRADER.buyIconY };
  const sell = { y: TRADER.sellY, iconY: TRADER.sellIconY };
  if (traded) {
    const moved = (amounts) => resources.filter((resource) => amounts[resource])
      .map((resource) => ({ resource, amount: isUnitResource(resource) ? amounts[resource] : amounts[resource] * UNIT }));
    await tradeRow(context, nodes, WalkerText.bought, buy, moved(record.boughtResources));
    await tradeRow(context, nodes, WalkerText.sold, sell, moved(record.soldResources));
  } else {
    const ra = raTradeValues(state);
    const allowed = (goods) => (city ? resources.filter((resource) => goods?.includes(resource) && hasTradeLimit(city, empire.limits, resource, ra)) : [])
      .map((resource) => ({ resource }));
    await tradeRow(context, nodes, WalkerText.buys, buy, allowed(city?.bought));
    await tradeRow(context, nodes, WalkerText.sells, sell, allowed(city?.sold));
  }
  return nodes;
}

/**
 * Text of the kind line of an ordinary walker: a festival priest names the kind of priest it stands for, a worker with a
 * partner pulls a sled, and a priest of Bast has a title of its own.
 * @param {object} walker walker record
 * @param {object[]} buildings building records
 * @returns {{group: number, entry: number}} text reference
 */
export function walkerKindText(walker, buildings) {
  let type = walker.type === WalkerKind.FestivalPriest ? walker.resourceId : walker.type;
  if (walker.type === LABORER) type = walker.leadingWalkerId ? SLED_PULLER : LABORER;
  if (type === WalkerKind.Priest && buildingGroupIndex(buildings, walker.buildingId) === BAST_GROUP) return { group: GOD_GROUP, entry: BAST_PRIEST_ENTRY };
  return { group: WALKER_KIND_GROUP, entry: type };
}

/**
 * The box of the walker shown (InfoDrawWalker).
 * @param {object} context game context with texts, fonts and sprites
 * @param {object} walker walker record shown
 * @param {{buildings?: object[], climate?: number, formations?: object[], state?: object, classicalNames?: boolean}} ctx city data
 * @returns {Promise<object[]>} nodes
 */
export async function walkerDetailNodes(context, walker, ctx) {
  const { type } = walker;
  const nodes = [border(BOX.x, BOX.y, BOX.width, BOX.height)];
  const enemy = enemyPanelKind(type);
  if (TRADER_KINDS.has(type)) nodes.push(...await traderNodes(context, walker, ctx));
  else if (enemy === "soldier") {
    nodes.push(...nameNodes(context, walker, ENEMY.x, ENEMY.nameY));
    const formation = ctx.formations?.[walker.formationIndex ?? 0];
    nodes.push(text(ENEMY.x, ENEMY.kindY, gameText(context, ENEMY_FORMATION_GROUP, (formation?.enemyType ?? 0) + ENEMY_FORMATION_OFFSET), "Green"));
  } else if (enemy === "ship") nodes.push(text(ENEMY.x, ENEMY.nameY, gameText(context, WALKER_KIND_GROUP, type), "Heading"));
  else if (type === WalkerKind.FishingBoat || (type >= WalkerKind.Shipwreck && type <= WalkerKind.Antelope)) {
    nodes.push(...await portraitNodes(context, walker, ctx), text(KIND.x, KIND.y, gameText(context, WALKER_KIND_GROUP, type), "Green"));
  } else if (CARRIER_KINDS.has(type)) nodes.push(...await carrierNodes(context, walker, ctx));
  else if (type === WalkerKind.BazaarBuyer || type === WalkerKind.DeliveryBoy || type === WalkerKind.Hunter) {
    nodes.push(...await goodsWalkerNodes(context, walker, ctx));
  } else {
    const kind = walkerKindText(walker, ctx.buildings);
    nodes.push(...await portraitNodes(context, walker, ctx), ...nameNodes(context, walker, NAME.x, NAME.y),
      text(KIND.x, KIND.y, gameText(context, kind.group, kind.entry), "Green"), ...phraseNodes(context, walker, ctx, PHRASE.y));
  }
  return nodes;
}
