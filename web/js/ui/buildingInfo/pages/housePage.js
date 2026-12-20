/**
 * House info page (HouseDraw, HouseDrawPopulation, HouseDrawTaxes, HouseDrawCrime and HouseDrawVacantLot in
 * BuildingInfoPanels.c): population, tax, crime and food, or the vacant lot with its road message.
 */
import {
  BLOCK, WIDTH_BLOCKS, ImageTag, InfoIcon, amountText, frameTitle, rightClickHint, hasRoad, innerPanel,
  sprite, text, gameText,
} from "../buildingInfoPage.js";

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

/**
 * Tax lines of a house (HouseDrawTaxes): covered by a tax collector or not, and the tax income.
 * @param {object} context game context
 * @param {object} building building record fields
 * @returns {string} the tax line
 */
export function taxLine(context, building) {
  if (!(building.taxCollectorService > 0)) return gameText(context, HouseText.Group, HouseText.NoTax);
  return [
    gameText(context, HouseText.Group, HouseText.TaxGenerated),
    amountText(context, building.houseTaxIncome ?? 0),
    gameText(context, HouseText.Group, HouseText.TaxSoFar),
  ].join(" ");
}

/**
 * Vacant lot page (HouseDrawVacantLot).
 * @param {object} context game context
 * @param {object} view window view (building, heightBlocks)
 * @returns {Promise<object[]>} nodes
 */
export async function vacantLotPage(context, view) {
  const { building, heightBlocks } = view;
  view.helpId = null;
  const message = hasRoad(building) ? VacantText.Vacant : VacantText.NoRoad;
  return [
    ...frameTitle(context, heightBlocks, VacantText.Group, 0, VacantText.TitleY),
    rightClickHint(context, heightBlocks),
    text(TEXT_X, heightBlocks * BLOCK - VacantText.MessageY, [gameText(context, VacantText.Group, message)]),
  ];
}

/**
 * House page with population, taxes, crime and food.
 * @param {object} context game context
 * @param {object} view window view: building (BuildingField values), type, heightBlocks, info (crime thresholds)
 * @returns {Promise<object[]>} nodes
 */
export async function housePage(context, view) {
  const { building, type, heightBlocks } = view;
  if ((building.housePopulation ?? 0) < 1) return vacantLotPage(context, view);
  const population = building.housePopulation ?? 0;
  return [
    ...frameTitle(context, heightBlocks, HOUSE_NAME_GROUP, type - FIRST_HOUSE_TYPE),
    innerPanel(16, INNER_Y, WIDTH_BLOCKS - 2, INNER_BLOCKS),
    await sprite(context, ImageTag.PanelButton, InfoIcon.Population, 34, POPULATION_Y + 4),
    text(50, POPULATION_Y + 14, [population, " ", gameText(context, HouseText.Group, HouseText.Occupants)]),
    text(TEXT_X, TAX_Y, [taxLine(context, building)]),
    text(TEXT_X, CRIME_Y, [gameText(context, HouseText.Group,
      crimeEntry(building.houseSentiment ?? 0, view.info?.crimeThresholds ?? CRIME_THRESHOLDS))]),
    ...(building.houseFoodVariety ? [] : [text(TEXT_X, FOOD_Y, [gameText(context, HouseText.Group, HouseText.HutsNeedFood)])]),
  ];
}
