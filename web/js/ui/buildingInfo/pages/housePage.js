/**
 * House info page (HouseDraw, HouseDrawPopulation, HouseDrawTaxes, HouseDrawCrime and HouseDrawVacantLot in
 * BuildingInfoPanels.c; InfoDrawHouse, HouseGood, HouseWorst and InfoHouseFindWorstDesirability in
 * BuildingInfoContentLive.c): population, tax, crime, food, the goods rows, the evolve text and the nearby
 * desirability message, or the vacant lot with its road message.
 */
import {
  BLOCK, WIDTH_BLOCKS, ImageTag, InfoIcon, amountText, frameTitle, rightClickHint, innerPanel,
  sprite, text, gameText, multiline, resourceImage,
} from "../buildingInfoPage.js";
import { penLine, runText } from "../../advisors/advisorPage.js";
import { BuildingType, ResourceId } from "../../../sim/buildMenu.js";
import { BuildingState } from "../../../sim/cityState.js";
import { houseTaxDebens } from "../../../sim/finance.js";
import { houseEvolveText } from "../../../sim/houseEvolve.js";
import { MAP_SIDE, mapTileGridIndex } from "../../../render/cityGeometry.js";
import { determineAvailable, supplyFromState } from "../../../sim/resourceSupply.js";
import { houseTradeGoods } from "../../../sim/houseTradeGoods.js";
import { roadNear } from "../../../sim/migration.js";
import { GameFont } from "../../gameFont.js";
import { walkerPanelNodes } from "./terrainPage.js";

/** House text group and entries (GroupHouse 127, GroupVacant 128). */
export const HouseText = Object.freeze({
  Group: 127, Occupants: 20, TooMany: 21, Room: 22, NoTax: 23, TaxGenerated: 24, TaxSoFar: 25,
  NoCrime: 26, Thieves: 32, HutsNeedFood: 33,
});
export const VacantText = Object.freeze({ Group: 128, Vacant: 1, NoRoad: 2, TitleY: 8, MessageY: 113 });
/** House level names: group 29 with one entry per house type from the first house type (Crude Hut, entry 0). */
export const HOUSE_NAME_GROUP = 29;
const FIRST_HOUSE_TYPE = 10;

/** Row tops of the house lines (y of Emit calls in HouseDraw). */
const INNER_Y = 148;
const INNER_BLOCKS = 10;
/** Left of the population line and its drop below the population row. */
const POPULATION_X = 50;
const POPULATION_LINE_DROP = 14;
const POPULATION_Y = 154;
const TAX_Y = 194;
const CRIME_Y = 214;
const FOOD_Y = 234;
const TEXT_X = 36;

/**
 * Crime thresholds of the house sentiment, highest first (InfoDrawHouseCrime): sentiment 50 and up reports no
 * crime (entry NoCrime), each lower threshold one entry further, and below 1 the thieves entry.
 */
export const CRIME_THRESHOLDS = Object.freeze([50, 40, 30, 20, 10, 1]);

/**
 * Crime entry of a house sentiment (CrimeText): the first threshold the sentiment reaches, else thieves.
 * @param {number} sentiment house sentiment
 * @param {number[]} thresholds crime thresholds from the scenario data, highest first
 * @returns {number} entry of HouseText.Group
 */
export function crimeEntry(sentiment, thresholds = []) {
  for (let i = 0; i < thresholds.length; i++) {
    if (sentiment >= thresholds[i]) return HouseText.NoCrime + i;
  }
  return HouseText.Thieves;
}

/** Text group of the tax amount word (InfoTextDrawAmount group 8, entry 0, plural after it). */
const TAX_AMOUNT_GROUP = 8;
const TAX_AMOUNT_ENTRY = 0;
/** Width of the "needs food" description in blocks less than the window (InfoDrawHouse: widthBlocks - 6). */
const FOOD_WIDTH = (WIDTH_BLOCKS - 6) * BLOCK;

/**
 * Tax line of a house (InfoDrawHouseTaxes): "not visited" when no tax collector covers the house, else the label, the
 * tax income with its word and the closing label, each drawn after the pen of the one before, in the green font.
 * @param {object} context game context with texts and fonts
 * @param {object} building building record fields
 * @returns {Promise<object[]>} the text nodes
 */
async function taxNodes(context, building) {
  if (!(building.taxCollectorService > 0)) return [text(TEXT_X, TAX_Y, [gameText(context, HouseText.Group, HouseText.NoTax)], "Green")];
  return penLine(context, TEXT_X, TAX_Y, [
    { text: runText(context, HouseText.Group, HouseText.TaxGenerated) },
    { amount: { value: houseTaxDebens(building), word: (plural) => runText(context, TAX_AMOUNT_GROUP, TAX_AMOUNT_ENTRY + (plural ? 1 : 0)) } },
    { text: runText(context, HouseText.Group, HouseText.TaxSoFar) },
  ], "Green");
}

/**
 * Vacant lot page (HouseDrawVacantLot).
 * @param {object} context game context
 * @param {object} view window view (building, heightBlocks, walkers and the walker panel fields)
 * @returns {Promise<object[]>} nodes
 */
export async function vacantLotPage(context, view) {
  const { building, heightBlocks, state } = view;
  const road = roadNear(state, building.x, building.y, 1, VACANT_ROAD_DISTANCE) >= 0;
  const nodes = [
    ...frameTitle(context, heightBlocks, VacantText.Group, 0, VacantText.TitleY),
    rightClickHint(context, heightBlocks),
    ...await walkerPanelNodes(context, view),
    multiline(DESCRIPTION_X, heightBlocks * BLOCK - VacantText.MessageY, DESCRIPTION_WIDTH,
      [gameText(context, VacantText.Group, road ? VacantText.Vacant : VacantText.NoRoad)]),
  ];
  return nodes;
}

/**
 * Population line (InfoDrawHousePopulation): the occupants with their label, then the people too many, or the room
 * left, each as a drawn run after the pen of the run before. The numbers carry a blank prefix glyph and a space suffix.
 * @param {object} context game context with texts and fonts
 * @param {{housePopulationRoom?: number}} building building record fields
 * @param {number} population occupants
 * @returns {Promise<object[]>} the text nodes
 */
async function populationLine(context, building, population) {
  const room = building.housePopulationRoom ?? 0;
  const label = (entry) => ({ text: runText(context, HouseText.Group, entry) });
  const runs = [{ number: population }, label(HouseText.Occupants)];
  if (room < 0) runs.push({ number: -room }, label(HouseText.TooMany));
  else if (room > 0) runs.push(label(HouseText.Room), { number: room });
  return penLine(context, POPULATION_X, POPULATION_Y + POPULATION_LINE_DROP, runs, "Green");
}

/**
 * House page with population, taxes, crime and food.
 * @param {object} context game context
 * @param {object} view window view: building (BuildingField values), type, heightBlocks, info (crime thresholds)
 * @returns {Promise<object[]>} nodes
 */
export async function housePage(context, view) {
  const { building, type, heightBlocks } = view;
  view.helpId = HOUSE_HELP;
  if ((building.housePopulation ?? 0) <= 0 && !building.houseDiseaseState) return vacantLotPage(context, view);
  const population = building.housePopulation ?? 0;
  return [
    ...frameTitle(context, heightBlocks, HOUSE_NAME_GROUP, type - FIRST_HOUSE_TYPE),
    innerPanel(16, INNER_Y, WIDTH_BLOCKS - 2, INNER_BLOCKS),
    await sprite(context, ImageTag.ContextIcons, InfoIcon.Population, 34, POPULATION_Y + 4),
    ...await populationLine(context, building, population),
    ...await taxNodes(context, building),
    text(TEXT_X, CRIME_Y, [gameText(context, HouseText.Group,
      crimeEntry(building.houseSentiment ?? 0, view.info?.crimeThresholds ?? CRIME_THRESHOLDS))], "Green"),
    ...(view.state?.houseModels?.[building.subtype]?.foodTypes !== 0 ? [] : [multiline(TEXT_X, FOOD_Y, FOOD_WIDTH, [gameText(context, HouseText.Group, HouseText.HutsNeedFood)], "Green")]),
    ...(await goodsRows(context, building, listedFoods(view.state ?? {}))),
    ...await conditionNodes(context, view, building),
  ];
}

/** Evolve text entries of group 127: the worst-desirability code, its label offset and the second line offset. */
const WORST_CODE = 62;
const EVOLVE_OFFSET = 40;
const WORST_SECOND_LINE = 41;
/** Building names of the nearby building message (group 41, entry = building type). */
const NEARBY_NAME_GROUP = 41;
/** Pure red in RGB565, the colour of that name. */
const NEARBY_NAME_COLOUR = 63488;
const EVOLVE_Y = 36;
const EVOLVE_SECOND_Y = 52;
/** Height of an evolve description line and the label offset of the needed-goods line (HouseNeededGoods). */
const EVOLVE_LINE_HEIGHT = 16;
const NEEDED_LABEL_OFFSET = 23;
const DESCRIPTION_WIDTH = (WIDTH_BLOCKS - 4) * BLOCK;
const DESCRIPTION_X = 32;
/** Goods rows (HouseGood): the food row at 110, the house goods row at 130, columns 110 pixels apart. */
const FOOD_ROW_Y = 110;
const GOODS_ROW_Y = 130;
const GOOD_COLUMN = 110;
const GOOD_ICON_X = 32;
const GOOD_AMOUNT_X = 64;
/** Market stock index of the goods that are not foods (HouseInventoryIndex); foods use resource - 1. */
const GOOD_INVENTORY = Object.freeze({
  [ResourceId.Pottery]: 9, [ResourceId.Beer]: 8, [ResourceId.Linen]: 10, [ResourceId.LuxuryGoods]: 11,
});
/** House goods shown in the second row, in native order. */
const HOUSE_GOODS = Object.freeze([ResourceId.Pottery, ResourceId.LuxuryGoods, ResourceId.Linen, ResourceId.Beer]);
/** Luxury name labels of the needed-goods line (group 23, entry 39 + slot) and the line offset (HouseNeededGoods). */
const LUXURY_NAME_GROUP = 23;
const LUXURY_NAME_FIRST_ENTRY = 39;
/** Needed-goods line below a two-line description: the cursor after two lines plus one line gap. */
/** Help page of the houses, the road distance of a vacant lot, and the disease line with its entries and day words. */
const HOUSE_HELP = 56;
const VACANT_ROAD_DISTANCE = 2;
const DISEASE_Y = 76;
const DISEASE_ENTRIES = Object.freeze({ 1: 107, 2: 109 });
const DAYS_ENTRY = 4;
/** Evolve codes of the goods lines: 68 and 72 list the exports (imports 0), 70 and 74 the imports. */
const EXPORT_GOODS_CODES = Object.freeze([68, 72]);
const IMPORT_GOODS_CODES = Object.freeze([70, 74]);
/** Largest number of luxury names on the needed-goods line (HouseEvolveGoods). */
const MAX_NEEDED_GOODS = 4;
/** Radius of the desirability search around a house (InfoHouseFindWorstDesirability). */
const NEARBY_RADIUS = 6;

/**
 * Market stock index of a resource (HouseInventoryIndex), -1 when the resource is not a house good.
 * @param {number} resource ResourceId value
 * @returns {number} stock index or -1
 */
function inventoryIndex(resource) {
  if (resource >= ResourceId.Grain && resource <= ResourceId.GameMeat) return resource - 1;
  return GOOD_INVENTORY[resource] ?? -1;
}

/**
 * Stock of a house resource (HouseGood amount).
 * @param {object} building building record fields (houseInventory)
 * @param {number} resource ResourceId value
 * @returns {number} stock amount, 0 when the resource is not kept
 */
function stockAmount(building, resource) {
  const index = inventoryIndex(resource);
  return index >= 0 ? (building.houseInventory?.[index] ?? 0) : 0;
}

/**
 * Known flags of the player (native resourceKnown and foodKnown), created on first use.
 * @param {object} state city state
 * @returns {{resourceKnown: number[], foodKnown: number[]}} the flags, stored on state.city
 */
function knownFlags(state) {
  state.city ??= {};
  state.city.resourceKnown ??= [];
  state.city.foodKnown ??= [];
  return { resourceKnown: state.city.resourceKnown, foodKnown: state.city.foodKnown };
}

/**
 * Foods listed for the player (the u->foods list that CityResourceDetermineAvailable rebuilds for the house info).
 * @param {object} state city state with the empire data
 * @returns {number[]} ResourceId values in native order
 */
function listedFoods(state) {
  return determineAvailable(supplyFromState(state), knownFlags(state)).foods;
}

/**
 * Goods rows of a house (HouseGood): each good is an icon with its amount, the foods on the first row and the four
 * house goods on the second.
 * @param {object} context game context with sprites and texts
 * @param {object} building building record fields
 * @param {number[]} foods listed foods of the player (listedFoods)
 * @returns {Promise<object[]>} nodes
 */
async function goodsRows(context, building, foods) {
  const nodes = [];
  const rows = [[foods, FOOD_ROW_Y], [HOUSE_GOODS, GOODS_ROW_Y]];
  for (const [resources, y] of rows) {
    for (let column = 0; column < resources.length; column++) {
      const x = column * GOOD_COLUMN;
      nodes.push(await resourceImage(context, resources[column], x + GOOD_ICON_X, y));
      /* UiTextDrawNumber: the blank prefix glyph, the digits and the employee suffix (a space). */
      nodes.push(text(x + GOOD_AMOUNT_X, y, [`@${stockAmount(building, resources[column])} `]));
    }
  }
  return nodes;
}

/**
 * Nearby building with the worst desirability (InfoHouseFindWorstDesirability): the square of radius six around
 * the house, buildings in use that lower the desirability (a value below zero, reduced by distance), the lowest
 * value wins. Only a house is compared with buildings of a lower type.
 * @param {object} state city state with buildings, grids, desirabilityModels and map size
 * @param {number} buildingId index of the house in state.buildings
 * @returns {{score: number, building: number}} worst score (0 when none) and the building id (0 when none)
 */
export function worstNearbyDesirability(state, buildingId) {
  const result = { score: 0, building: 0 };
  const selected = state.buildings?.[buildingId];
  const ids = state.grids?.buildingIds;
  if (!selected || !ids) return result;
  const models = state.desirabilityModels ?? [];
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const left = Math.max(0, selected.x - NEARBY_RADIUS);
  const right = Math.min(width - 1, selected.x + NEARBY_RADIUS);
  const top = Math.max(0, selected.y - NEARBY_RADIUS);
  const bottom = Math.min(height - 1, selected.y + NEARBY_RADIUS);
  for (let y = top; y <= bottom; y++) {
    for (let x = left; x <= right; x++) {
      const id = ids[mapTileGridIndex(x, y, state.gridStart)];
      if (!(id > 0) || id === buildingId) continue;
      const b = state.buildings[id];
      if (!b || b.state !== BuildingState.InUse) continue;
      if (b.houseSize && b.buildingType >= selected.buildingType) continue;
      const model = models[b.buildingType];
      if (!model || model.value >= 0) continue;
      const distance = Math.max(Math.abs(x - selected.x), Math.abs(y - selected.y));
      if (distance > model.range) continue;
      const value = distance > 1 ? model.value + (distance - 1) * model.stepSize : model.value;
      if (value < result.score) {
        result.score = value;
        result.building = id;
      }
    }
  }
  return result;
}

/**
 * Needed-goods line of an evolve text (HouseEvolveGoods and HouseNeededGoods): the luxury names of the counted
 * slots, the last two joined by "or". Up to four names are shown; with none, the first name.
 * @param {object} context game context with texts
 * @param {object} state city state
 * @param {boolean} imports true for the imports list, false for the exports list
 * @param {number} top native text y of the line
 * @returns {Promise<object[]>} text nodes
 */
async function neededGoods(context, state, imports, top) {
  const { counts, count: found } = houseTradeGoods(state, imports);
  const shown = [...counts];
  let count = Math.min(found, MAX_NEEDED_GOODS);
  if (count === 0) {
    count = 1;
    shown.fill(0);
    shown[0] = 1;
  }
  const runs = [];
  let drawn = 0;
  for (let slot = 0; slot < shown.length && drawn < count; slot++) {
    if (!shown[slot]) continue;
    if (count > 1 && drawn === count - 1) runs.push({ text: "or" });
    else if (drawn > 0) runs.push({ text: "," });
    runs.push({ text: runText(context, LUXURY_NAME_GROUP, slot + LUXURY_NAME_FIRST_ENTRY) });
    drawn += 1;
  }
  return penLine(context, DESCRIPTION_X, top, runs, "Black");
}

/**
 * What the upper part of the house window says: a disease with the days it lasts, else the evolve text.
 * @param {object} context game context with texts
 * @param {object} view window view
 * @param {object} building building record fields
 * @returns {Promise<object[]>} nodes
 */
async function conditionNodes(context, view, building) {
  const entry = DISEASE_ENTRIES[building.houseDiseaseState];
  if (entry === undefined) return evolveNodes(context, view, building);
  const description = gameText(context, HouseText.Group, entry);
  const { pen } = await context.fonts.wrapEnd(description, GameFont.Black, DESCRIPTION_WIDTH);
  return [
    multiline(DESCRIPTION_X, DISEASE_Y, DESCRIPTION_WIDTH, [description]),
    ...await penLine(context, DESCRIPTION_X + pen, DISEASE_Y, [
      { amount: { value: building.houseDiseaseCountdown ?? 0, word: (plural) => runText(context, TAX_AMOUNT_GROUP, DAYS_ENTRY + (plural ? 1 : 0)) } },
    ], "Black"),
  ];
}

/**
 * Evolve code of a house from the house rules and its surroundings, as the window computes it when it opens.
 * @param {object} state city state
 * @param {number} buildingId house id
 * @returns {number} the evolve code
 */
export function currentEvolveText(state, buildingId) {
  const building = state.buildings[buildingId];
  const ctx = { models: state.houseModels ?? [], foods: state.foodConfig?.foodResources ?? [], luxuryKinds: state.city?.luxuryKindsAvailable ?? 0 };
  return houseEvolveText(ctx, building, worstNearbyDesirability(state, buildingId).building !== 0, building.houseNoSpaceToExpand === 1);
}

/**
 * Evolve text of a house (InfoDrawHouse): the evolve code from the house rules, then the description of its entry
 * in group 127. The worst-desirability code names the nearby building that lowers the desirability.
 * @param {object} context game context with texts
 * @param {object} view window view (state, buildingId)
 * @param {object} building building record fields
 * @returns {Promise<object[]>} nodes
 */
async function evolveNodes(context, view, building) {
  const state = view.state ?? {};
  const worst = worstNearbyDesirability(state, view.buildingId);
  const code = building.houseEvolveText;
  if (code !== WORST_CODE) {
    const description = multiline(DESCRIPTION_X, EVOLVE_Y, DESCRIPTION_WIDTH,
      [gameText(context, HouseText.Group, code + EVOLVE_OFFSET)]);
    const imports = IMPORT_GOODS_CODES.includes(code);
    if (!imports && !EXPORT_GOODS_CODES.includes(code)) return [description];
    /* The goods line follows the wrapped description: its lines, one empty line and the label offset below the window top. */
    const { lines } = await context.fonts.wrapEnd(gameText(context, HouseText.Group, code + EVOLVE_OFFSET), GameFont.Black, DESCRIPTION_WIDTH);
    return [description, ...await neededGoods(context, state, imports, (lines + 1) * EVOLVE_LINE_HEIGHT + NEEDED_LABEL_OFFSET)];
  }
  const nearby = state.buildings[worst.building];
  const vacant = nearby.buildingType === BuildingType.HouseCrudeHut && (nearby.housePopulation ?? 0) === 0;
  const nearbyName = vacant ? runText(context, VacantText.Group, 0) : runText(context, NEARBY_NAME_GROUP, nearby.buildingType);
  const line = await penLine(context, DESCRIPTION_X, EVOLVE_Y, [
    { text: runText(context, HouseText.Group, code + EVOLVE_OFFSET) }, { text: nearbyName }, { text: ")" },
  ], "Black");
  /* The native passes pure red for the nearby building's name; the black font's plain glyphs do not take a colour. */
  line[1].dataset.colour = String(NEARBY_NAME_COLOUR);
  return [
    ...line,
    multiline(DESCRIPTION_X, EVOLVE_SECOND_Y, DESCRIPTION_WIDTH,
      [gameText(context, HouseText.Group, code + WORST_SECOND_LINE)]),
  ];
}
