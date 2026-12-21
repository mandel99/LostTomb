/**
 * Terrain info page of an empty tile (InfoDrawTerrain in BuildingInfoContentLive.c): the title and description of the
 * terrain kind, and the inner list of walkers, which reads "No people in this locality" when there are none.
 */
import { BLOCK, TITLE_Y, WIDTH, WIDTH_BLOCKS, centred, innerPanel, multiline, gameText, panel, sprite, text } from "../buildingInfoPage.js";
import { border } from "../../advisors/advisorPage.js";
import { ENEMY_FORMATION_GROUP, ENEMY_FORMATION_OFFSET, WALKER_KIND_GROUP, enemyPanelKind, selectedWalkerIndex,
  walkerNameEntry, walkerPreviewNode } from "../walkerInfo.js";
import { WalkerKind, phraseEntry, phraseGroup, phraseTop, portraitImage } from "../walkerPhrase.js";
import { ImageTag } from "../buildingInfoPage.js";
import { HeightBlocks } from "../buildingKinds.js";
import { hasTradeLimit, raTradeValues } from "../../../sim/empire.js";
import { traderRecordOf, TRADER_RESOURCE_COUNT } from "../../../sim/traderRecords.js";
import { TradeCaravanAction } from "../../../sim/walkerTypes/traders.js";
import { TradeShipAction } from "../../../sim/walkerTypes/tradeShips.js";
import { isUnitResource } from "../../advisors/pages/tradePage.js";
import { el } from "../../dom.js";
import { tagImageUrl } from "../../uiTextures.js";

import { TerrainInfo } from "../terrainKind.js";

export { TerrainInfo };

/** Text group of the terrain info titles and descriptions (InfoDrawTerrain uses group 70). */
const TERRAIN_GROUP = 70;
/** Title entry offset, description entry offset and the "No people" entry (kind + 10, kind + 36, entry 0). */
const TITLE_OFFSET = 10;
const DESCRIPTION_OFFSET = 36;
const NO_PEOPLE_ENTRY = 0;

/** Walker list inner panel (window pixels: top 40, 12 blocks high) and the "No people" line at 120. */
const LIST_TOP = 40;
const LIST_BLOCKS = 12;
const NO_PEOPLE_Y = 120;
/** Description top above the bottom of the window and its left edge (InfoUiDrawMultiline at y + height - 113). */
const DESCRIPTION_UP = 113;
const DESCRIPTION_X = 36;

/** Walker list boxes (native InfoDrawWalkerList): the first box at 25, 45, 52 pixels square, 60 pixels per walker. */
const BOX_LEFT = 25;
const BOX_TOP = 45;
const BOX_SIZE = 52;
const BOX_STEP = 60;
/** Inset of a walker picture in its box (native picture at 27, 47 inside the box at 25, 45). */
const PREVIEW_INSET = 2;
/** Name and kind lines of the selected walker (native WalkerName at 90, 108 and WalkerKind at 92, 139). */
const NAME_LEFT = 90;
const NAME_TOP = 108;
const KIND_LEFT = 92;
const KIND_TOP = 139;
/** Enemy panel lines (native WalkerName at 28, 108, the enemy kind at 28, 149 and the ship kind at 28, 108). */
const ENEMY_LEFT = 28;
const ENEMY_NAME_TOP = 108;
const ENEMY_FORMATION_TOP = 149;
/** Walker box of the selected walker (native InfoDrawWalker border at 24, 102; 416 wide, 122 high), the portrait at 28, 112 and the phrase line from 90. */
const DETAIL_LEFT = 24;
const DETAIL_TOP = 102;
const DETAIL_WIDTH = 416;
const DETAIL_HEIGHT = 122;
const PORTRAIT_LEFT = 28;
const PORTRAIT_TOP = 112;
const PHRASE_LEFT = 90;
const PHRASE_WIDTH = (WIDTH_BLOCKS - 9) * BLOCK;
/** Portrait code of "no text" (native group -1). */
const NO_TEXT_GROUP = -1;

/**
 * Walker list of the tile: one box per walker, the selected walker's box focused, and its name and kind lines. A click
 * on a box selects that walker (native InfoDrawWalkerList). The selected walker's box shows its portrait and phrase.
 * @param {object} context game context with texts and sprites
 * @param {Array<object>} walkers walker records on the tile
 * @param {number} selected index of the walker shown
 * @param {Function} [onSelect] called with the index of a clicked box
 * @param {{buildings?: Array<object>, climate?: number}} [ctx] buildings and scenario climate for portraits and phrases
 * @returns {Promise<object[]>} nodes of the list
 */
export async function walkerListNodes(context, walkers, selected = 0, onSelect = null, ctx = {}) {
  const nodes = [];
  for (const [index, walker] of walkers.entries()) {
    const left = BOX_LEFT + index * BOX_STEP;
    const box = border(left, BOX_TOP, BOX_SIZE, BOX_SIZE, index === selected);
    const click = onSelect ? () => onSelect(index) : null;
    if (click) box.addEventListener("click", click);
    nodes.push(box, await walkerPreviewNode(context, walker, left + PREVIEW_INSET, BOX_TOP + PREVIEW_INSET, ctx.orientation, click, ctx.renderer ?? null));
  }
  const walker = walkers[selected];
  if (!TRADER_KINDS.has(walker.type)) nodes.push(...walkerTextNodes(context, walker, ctx));
  nodes.push(...await walkerDetailNodes(context, walker, ctx));
  return nodes;
}

/**
 * Name and kind lines of the selected walker (native InfoDrawWalker). Enemy soldiers name themselves at the left edge
 * and show their formation kind below; enemy ships show only their kind at the top; all others show name and kind.
 * @param {object} context game context with texts
 * @param {{type: number, nameGroup?: number, nameId?: number, formationId?: number}} walker walker record shown
 * @param {{formations?: Array<object>}} [ctx] formations of the city, for the enemy kind
 * @returns {object[]} nodes
 */
function walkerTextNodes(context, walker, ctx = {}) {
  const name = walkerNameEntry(walker);
  const panel = enemyPanelKind(walker.type);
  if (panel === "ship") return [text(ENEMY_LEFT, ENEMY_NAME_TOP, gameText(context, WALKER_KIND_GROUP, walker.type), "Green")];
  if (panel === "soldier") {
    const nodes = [];
    if (name) nodes.push(text(ENEMY_LEFT, ENEMY_NAME_TOP, gameText(context, name.group, name.entry), "Black"));
    const formation = ctx.formations?.[walker.formationId ?? 0];
    if (formation) {
      nodes.push(text(ENEMY_LEFT, ENEMY_FORMATION_TOP,
        gameText(context, ENEMY_FORMATION_GROUP, (formation.enemyType ?? 0) + ENEMY_FORMATION_OFFSET), "Green"));
    }
    return nodes;
  }
  const nodes = [];
  if (name) nodes.push(text(NAME_LEFT, NAME_TOP, gameText(context, name.group, name.entry), "Black"));
  nodes.push(text(KIND_LEFT, KIND_TOP, gameText(context, WALKER_KIND_GROUP, walker.type), "Green"));
  return nodes;
}

/**
 * Walker box of the selected walker (native InfoDrawWalker): the bordered box, the portrait and the phrase line.
 * @param {object} context game context with texts and sprites
 * @param {object} walker walker record shown
 * @param {{buildings?: Array<object>, climate?: number}} ctx buildings and scenario climate
 * @returns {Promise<object[]>} nodes of the box
 */
async function walkerDetailNodes(context, walker, ctx) {
  const nodes = [border(DETAIL_LEFT, DETAIL_TOP, DETAIL_WIDTH, DETAIL_HEIGHT)];
  if (TRADER_KINDS.has(walker.type)) {
    nodes.push(...await traderNodes(context, walker, ctx));
    return nodes;
  }
  const portrait = portraitImage(walker, ctx);
  if (portrait) nodes.push(await sprite(context, portrait.group, portrait.offset, PORTRAIT_LEFT, PORTRAIT_TOP));
  const top = phraseTop(walker.type);
  const group = phraseGroup(walker, ctx);
  const entry = phraseEntry(walker);
  if (top !== null && group !== NO_TEXT_GROUP && entry !== null) {
    nodes.push(multiline(PHRASE_LEFT, top, PHRASE_WIDTH, [gameText(context, group, entry)]));
  }
  return nodes;
}

/** Walker kinds with the trader panel (native InfoDrawWalker calls TraderInfo for these). */
const TRADER_KINDS = new Set([WalkerKind.TradeCaravan, WalkerKind.TradeShip, WalkerKind.CaravanDonkey]);
/** Trader panel layout (native TraderInfo at x + 40): kind and city line, action line, buy row and sell row. */
const TRADER_LEFT = 40;
const TRADER_KIND_TOP = 110;
const TRADER_ACTION_TOP = 150;
const TRADER_BUY_TOP = 170;
const TRADER_SELL_TOP = 200;
/** Text group of the trader texts (native WalkerText group 129) and entries: buy 2, sell 3, bought 4, sold 5. */
const TRADER_TEXT_GROUP = 129;
const TRADER_BUY_ENTRY = 2;
const TRADER_SELL_ENTRY = 3;
const TRADER_BOUGHT_ENTRY = 4;
const TRADER_SOLD_ENTRY = 5;
/** City name groups (native classical names use group 21, the others group 195). */
const CITY_NAMES_GROUP = 195;
const CLASSICAL_CITY_NAMES_GROUP = 21;
/** Action entries of group 129 (native TraderInfo): ship waiting 6, docked 7, leaving 8, other 9. */
const SHIP_ACTION = Object.freeze({ atWaitingPoint: 6, docked: 7, leaving: 8, other: 9 });
/** Caravan action entries: trading 10, leaving 8 after trade or 13 before, to the yard 12, other 8. */
const CARAVAN_ACTION = Object.freeze({ trading: 10, leavingTraded: 8, leavingEmpty: 13, toYard: 12, other: 8 });
/** Trader text colour (native WalkerText with the green font) and the first resource index of the goods. */
const TRADER_FONT = "Green";
const FIRST_RESOURCE = 1;

/**
 * Text entry of a trader's action line (native TraderInfo): the ship entries for trade ships, the caravan entries for
 * caravan leaders and donkeys.
 * @param {number} type walker type (TradeShip, or the caravan kinds)
 * @param {number} action walker action state
 * @param {boolean} traded whether the trader has bought or sold anything
 * @returns {number} entry of group 129
 */
function traderActionEntry(type, action, traded) {
  if (type === WalkerKind.TradeShip) {
    if (action === TradeShipAction.atWaitingPoint) return SHIP_ACTION.atWaitingPoint;
    if (action === TradeShipAction.docked) return SHIP_ACTION.docked;
    if (action === TradeShipAction.leaving) return SHIP_ACTION.leaving;
    return SHIP_ACTION.other;
  }
  if (action === TradeCaravanAction.trading) return CARAVAN_ACTION.trading;
  if (action === TradeCaravanAction.leaving) return traded ? CARAVAN_ACTION.leavingTraded : CARAVAN_ACTION.leavingEmpty;
  if (action === TradeCaravanAction.toYard) return CARAVAN_ACTION.toYard;
  return CARAVAN_ACTION.other;
}

/**
 * Goods a city trades with the player that the route allows (native CityTradeRow): the resources of the city's list
 * that have a trade limit for the current player's RA values.
 * @param {Array<number>} goods resource ids the city buys or sells
 * @param {{limits: number[][]}} empire empire data
 * @param {object} city city object of the route
 * @param {object} state city state (for the RA trade values)
 * @returns {number[]} resource ids in resource order
 */
function cityGoods(goods, empire, city, state) {
  const ra = raTradeValues(state);
  const resources = [];
  for (let resource = FIRST_RESOURCE; resource < TRADER_RESOURCE_COUNT; resource += 1) {
    if (goods.includes(resource) && hasTradeLimit(city, empire.limits, resource, ra)) resources.push(resource);
  }
  return resources;
}

/**
 * One trader row: a heading followed by the goods (native TraderRow and CityTradeRow). Each good is drawn as its
 * resource picture, with its amount before it when `amounts` is given. Native amounts are hundredths for the unit
 * resources and whole units, multiplied by 100 for the others.
 * @param {object} context game context with texts and image tags
 * @param {number} top row top in window pixels
 * @param {string} heading text of the heading
 * @param {Array<{resource: number, amount?: number}>} goods goods of the row
 * @returns {Promise<object>} the row node
 */
async function traderRow(context, top, heading, goods) {
  const row = el("div", { class: "trader-row" });
  row.style.position = "absolute";
  row.style.left = `${TRADER_LEFT}px`;
  row.style.top = `${top}px`;
  row.style.display = "flex";
  row.style.alignItems = "center";
  row.style.whiteSpace = "nowrap";
  row.append(el("span", { class: "advisor-text", "data-font": TRADER_FONT }, heading));
  for (const { resource, amount } of goods) {
    if (amount !== undefined) {
      const shown = isUnitResource(resource) ? amount : amount * 100;
      row.append(el("span", { class: "advisor-text", "data-font": TRADER_FONT }, ` ${shown}`));
    }
    const picture = el("img", { alt: "", class: "advisor-sprite" });
    picture.src = (await tagImageUrl(context, ImageTag.Resources, resource)) ?? "";
    row.append(picture);
  }
  return row;
}

/**
 * Trader panel of a caravan leader, a donkey (through its leader) or a trade ship (native TraderInfo): the city line,
 * the action line, and the goods the trader bought and sold, or the goods the route allows before its first trade.
 * @param {object} context game context with texts and image tags
 * @param {object} walker selected walker (a donkey is shown with its leader's record)
 * @param {{state?: object}} ctx view context with the city state
 * @returns {Promise<object[]>} nodes of the panel
 */
async function traderNodes(context, walker, ctx) {
  const state = ctx.state;
  if (!state?.walkers) return [];
  let leader = walker;
  if (leader.type === WalkerKind.CaravanDonkey) leader = state.walkers[leader.leadingWalkerId] ?? leader;
  if (leader.type === WalkerKind.CaravanDonkey) leader = state.walkers[leader.leadingWalkerId] ?? leader;
  const empire = state.empire ?? { objects: [], limits: [] };
  const cityId = leader.tradeCityId ?? 0;
  const city = empire.objects[cityId];
  const record = traderRecordOf(state, leader);
  const traded = Boolean(record && (record.soldCount || record.boughtCount));
  const names = ctx.classicalNames ? CLASSICAL_CITY_NAMES_GROUP : CITY_NAMES_GROUP;
  const cityName = city ? gameText(context, names, city.nameId) : "";
  const nodes = [text(TRADER_LEFT, TRADER_KIND_TOP, [gameText(context, WALKER_KIND_GROUP, walker.type), " ", cityName], TRADER_FONT),
    text(TRADER_LEFT, TRADER_ACTION_TOP, gameText(context, TRADER_TEXT_GROUP, traderActionEntry(leader.type, leader.actionState, traded)), TRADER_FONT)];
  if (!city) return nodes;
  const boughtGoods = [];
  const soldGoods = [];
  if (traded && record) {
    for (let r = FIRST_RESOURCE; r < TRADER_RESOURCE_COUNT; r += 1) {
      if (record.boughtResources[r]) boughtGoods.push({ resource: r, amount: record.boughtResources[r] });
      if (record.soldResources[r]) soldGoods.push({ resource: r, amount: record.soldResources[r] });
    }
  }
  if (traded) {
    nodes.push(await traderRow(context, TRADER_BUY_TOP, gameText(context, TRADER_TEXT_GROUP, TRADER_BOUGHT_ENTRY), boughtGoods));
    nodes.push(await traderRow(context, TRADER_SELL_TOP, gameText(context, TRADER_TEXT_GROUP, TRADER_SOLD_ENTRY), soldGoods));
  } else {
    const buys = cityGoods(city.bought ?? [], empire, city, state).map((resource) => ({ resource }));
    const sells = cityGoods(city.sold ?? [], empire, city, state).map((resource) => ({ resource }));
    nodes.push(await traderRow(context, TRADER_BUY_TOP, gameText(context, TRADER_TEXT_GROUP, TRADER_BUY_ENTRY), buys));
    nodes.push(await traderRow(context, TRADER_SELL_TOP, gameText(context, TRADER_TEXT_GROUP, TRADER_SELL_ENTRY), sells));
  }
  return nodes;
}

/** Special terrain pages (TerrainPanels.c, InfoDrawMudWall, InfoDrawBrickWall and InfoDrawStrongWall): text group of each kind. */
const GARDENS_GROUP = 79;
const DITCH_GROUP = 141;
const PLAZA_GROUP = 137;
const RUBBLE_GROUP = 140;
const MUD_WALL_GROUP = 139;
const BRICK_WALL_GROUP = 165;
const STRONG_WALL_GROUP = 166;
/** Building type names (rubble line, group 41), title and description entries, and the ditch watered and dry entries. */
const BUILDING_TYPES_GROUP = 41;
const SPECIAL_X = 32;
const SPECIAL_TITLE_ENTRY = 0;
const SPECIAL_DESCRIPTION_ENTRY = 1;
const DITCH_WATERED_ENTRY = 1;
const DITCH_DRY_ENTRY = 2;
/** Description tops above the bottom of the window: gardens and walls, plaza (with its walker list), ditch, rubble. */
const SPECIAL_DESCRIPTION_UP = 158;
const RUBBLE_TYPE_UP = 173;
const RUBBLE_DESCRIPTION_UP = 143;
const DITCH_DESCRIPTION_BLOCKS_UP = 8;
/** Help ids of the terrain windows (InfoDrawTerrain). */
const TerrainHelp = Object.freeze({ Road: 57, Bridge: 58, Ditch: 59, Wall: 85, Gardens: 79, Plaza: 79, Walker: 42, ShipWalker: 330 });

/**
 * Window height of a terrain kind in blocks (BuildingInfoLiveHeightClass, terrain mode): gardens, the walls and rubble
 * take the middle height, the ditch the lowest.
 * @param {number} kind a TerrainInfo kind
 * @returns {number} window height in blocks
 */
export function terrainHeightBlocks(kind) {
  switch (kind) {
    case TerrainInfo.Gardens: case TerrainInfo.MudWall: case TerrainInfo.BrickWall: case TerrainInfo.Wall: case TerrainInfo.Rubble:
      return HeightBlocks.Mid;
    case TerrainInfo.IrrigationDitch: return HeightBlocks.Four;
    default: return HeightBlocks.Default;
  }
}

/**
 * Title and description of a special terrain page: frame, centred title and the description at the given distance
 * above the window bottom (FrameAndTitle and Description of TerrainPanels.c).
 * @param {object} context game context with texts
 * @param {number} heightBlocks window height in blocks
 * @param {number} group text group of the kind
 * @param {number} descriptionEntry description entry
 * @param {number} descriptionTop description top in window pixels
 * @returns {object[]} nodes
 */
function specialNodes(context, heightBlocks, group, descriptionEntry, descriptionTop) {
  return [panel(0, 0, WIDTH_BLOCKS, heightBlocks),
    centred(0, TITLE_Y, WIDTH, [gameText(context, group, SPECIAL_TITLE_ENTRY)], "Title"),
    multiline(SPECIAL_X, descriptionTop, (WIDTH_BLOCKS - 4) * BLOCK, [gameText(context, group, descriptionEntry)])];
}

/**
 * Special terrain page of gardens, the walls, the irrigation ditch and rubble (InfoDrawTerrain branches); null for
 * other kinds.
 * @param {object} context game context with texts
 * @param {object} view window view (terrainKind, heightBlocks, canalWater, rubbleType)
 * @returns {object[]|null} nodes, or null when the kind has no special page
 */
function specialTerrainNodes(context, view) {
  const { terrainKind, heightBlocks } = view;
  const bottom = heightBlocks * BLOCK;
  switch (terrainKind) {
    case TerrainInfo.Gardens:
      view.helpId = TerrainHelp.Gardens;
      return specialNodes(context, heightBlocks, GARDENS_GROUP, SPECIAL_DESCRIPTION_ENTRY, bottom - SPECIAL_DESCRIPTION_UP);
    case TerrainInfo.MudWall: case TerrainInfo.BrickWall: case TerrainInfo.Wall: {
      view.helpId = TerrainHelp.Wall;
      const group = terrainKind === TerrainInfo.MudWall ? MUD_WALL_GROUP : terrainKind === TerrainInfo.BrickWall ? BRICK_WALL_GROUP : STRONG_WALL_GROUP;
      return specialNodes(context, heightBlocks, group, SPECIAL_DESCRIPTION_ENTRY, bottom - SPECIAL_DESCRIPTION_UP);
    }
    case TerrainInfo.IrrigationDitch:
      view.helpId = TerrainHelp.Ditch;
      return specialNodes(context, heightBlocks, DITCH_GROUP, view.canalWater ? DITCH_WATERED_ENTRY : DITCH_DRY_ENTRY,
        (heightBlocks - DITCH_DESCRIPTION_BLOCKS_UP) * BLOCK);
    case TerrainInfo.Rubble: {
      view.helpId = null;
      const nodes = specialNodes(context, heightBlocks, RUBBLE_GROUP, SPECIAL_DESCRIPTION_ENTRY, bottom - RUBBLE_DESCRIPTION_UP);
      nodes.push(text(SPECIAL_X, bottom - RUBBLE_TYPE_UP, gameText(context, BUILDING_TYPES_GROUP, view.rubbleType ?? 0), "Black"));
      return nodes;
    }
    default: return null;
  }
}

/**
 * Terrain info page: frame, title (only while no walker stands on the tile), the walker list with the "No people" line
 * when empty, and the description of the terrain kind. Gardens, walls, the ditch and rubble have their own pages, and
 * an empty plaza uses the plaza texts (InfoDrawTerrain).
 * @param {object} context game context with texts
 * @param {object} view window view (terrainKind, heightBlocks, walkers: walker records on the tile)
 * @returns {Promise<object[]>} nodes
 */
export async function terrainPage(context, view) {
  const { terrainKind, heightBlocks } = view;
  const walkers = view.walkers ?? [];
  view.helpId = terrainKind === TerrainInfo.Road ? TerrainHelp.Road : terrainKind === TerrainInfo.Bridge ? TerrainHelp.Bridge : null;
  const special = specialTerrainNodes(context, view);
  if (special) return special;
  const plaza = terrainKind === TerrainInfo.Plaza && walkers.length === 0;
  if (plaza) view.helpId = TerrainHelp.Plaza;
  const nodes = [panel(0, 0, WIDTH_BLOCKS, heightBlocks)];
  if (walkers.length === 0) {
    nodes.push(centred(0, TITLE_Y, WIDTH, [plaza ? gameText(context, PLAZA_GROUP, SPECIAL_TITLE_ENTRY)
      : gameText(context, TERRAIN_GROUP, terrainKind + TITLE_OFFSET)], "Title"));
  }
  nodes.push(innerPanel(16, LIST_TOP, WIDTH_BLOCKS - 2, LIST_BLOCKS));
  if (walkers.length === 0) nodes.push(centred(0, NO_PEOPLE_Y, WIDTH, [gameText(context, TERRAIN_GROUP, NO_PEOPLE_ENTRY)], "Green"));
  else {
    const selected = selectedWalkerIndex(view.selectedWalker, walkers.length);
    view.helpId = walkers[selected].type < WalkerKind.Shipwreck ? TerrainHelp.Walker : TerrainHelp.ShipWalker;
    const onSelect = (index) => {
      view.selectedWalker = index;
      view.onSelectWalker?.(walkers[index]);
      view.redraw?.();
    };
    const ctx = { buildings: view.state?.buildings, climate: view.climate ?? 0, orientation: view.orientation ?? 0,
      formations: view.state?.formations ?? [], state: view.state, classicalNames: view.state?.classicalNames === true };
    nodes.push(...await walkerListNodes(context, walkers, selected, onSelect, ctx));
  }
  /* The road and plaza windows have no description (InfoDrawTerrain), an empty plaza has its own. */
  if (plaza) {
    nodes.push(multiline(SPECIAL_X, heightBlocks * BLOCK - DESCRIPTION_UP, (WIDTH_BLOCKS - 4) * BLOCK,
      [gameText(context, PLAZA_GROUP, SPECIAL_DESCRIPTION_ENTRY)]));
  } else if (terrainKind !== TerrainInfo.Road && terrainKind !== TerrainInfo.Plaza) {
    nodes.push(multiline(DESCRIPTION_X, heightBlocks * BLOCK - DESCRIPTION_UP, (WIDTH_BLOCKS - 4) * BLOCK,
      [gameText(context, TERRAIN_GROUP, terrainKind + DESCRIPTION_OFFSET)]));
  }
  return nodes;
}
