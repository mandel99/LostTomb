/**
 * Industry info page (InfoIndustryDraw* in BuildingInfoIndustryLive.c): raw producers, crop farms, workshops and
 * guilds, plus the monument-era industries the monuments page reuses. Production and stock figures are not in the
 * building record fields the port reads, so those lines are not drawn (see the port notes in buildingInfoWindow.js).
 */
import { BuildingType, ResourceId as RES } from "../../../sim/buildMenu.js";
import { GameFont } from "../../gameFont.js";
import {
  BLOCK, WIDTH_BLOCKS, frameTitle, hasRoad, noRoadNode, workersNodes, multiline, resourceImage, gameText, text,
} from "../buildingInfoPage.js";

/** Kinds of industry spec (the Draw function each one follows). */
export const IndustryKind = Object.freeze({ Raw: "raw", Farm: "farm", Workshop: "workshop", Guild: "guild", Water: "water" });

/** Description bottom of raw producers and farms (Description bottom 113) and their state line y. */
const DESCRIPTION_BOTTOM = 113;
const DESCRIPTION_ENTRY = 1;
const PRODUCER_STATE_Y = 70;
const WORKSHOP_STATE_Y = 86;
/** Production line of raw producers (Production, y 44) and its progress scale (Progress(c, 200)). */
const PRODUCTION_Y = 44;
const PRODUCTION_SCALE = 200;
/** The water supply's state line sits 193 above the window bottom; its text entry is 7 less the workers. */
const WATER_STATE_BOTTOM = 193;
const WATER_ENTRY_BASE = 7;
/** Left of the production line and the percent suffix of its number. */
const PRODUCTION_X = 32;
const PERCENT_SUFFIX = "%";
/** Production text entries: "Production is " (2) and " complete." (3). */
const PRODUCTION_BEFORE = 2;
const PRODUCTION_AFTER = 3;
/** State entries: no workers (5), full staff (6). */
const NO_WORKERS_ENTRY = 5;
const FULL_STAFF_ENTRY = 6;

/**
 * Industry specs by building type: the help id, text group, resource of the title image and, for workshops,
 * the raw and halt resources of the native draw calls.
 */
export const INDUSTRY_SPECS = Object.freeze(new Map([
  [BuildingType.StoneQuarry, { kind: IndustryKind.Raw, help: 95, group: 118, resource: RES.PlainStone }],
  [BuildingType.ClayPit, { kind: IndustryKind.Raw, help: 92, group: 121, resource: RES.Clay }],
  [BuildingType.GoldMine, { kind: IndustryKind.Raw, help: 93, group: 162, resource: RES.Gold }],
  [BuildingType.GemstoneMine, { kind: IndustryKind.Raw, help: 361, group: 163, resource: RES.Gems }],
  [BuildingType.WoodCutter, { kind: IndustryKind.Raw, help: 94, group: 120, resource: RES.Wood }],
  [BuildingType.BarleyFarm, { kind: IndustryKind.Farm, help: 89, group: 181, resource: RES.Barley }],
  [BuildingType.GrainFarm, { kind: IndustryKind.Farm, help: 89, group: 112, resource: RES.Grain }],
  [BuildingType.LettuceFarm, { kind: IndustryKind.Farm, help: 90, group: 113, resource: RES.Lettuce }],
  [BuildingType.FlaxFarm, { kind: IndustryKind.Farm, help: 91, group: 115, resource: RES.Flax }],
  [BuildingType.FigFarm, { kind: IndustryKind.Farm, help: 90, group: 183, resource: RES.Figs }],
  [BuildingType.PomegranatesFarm, { kind: IndustryKind.Farm, help: 90, group: 114, resource: RES.Pomegranates }],
  [BuildingType.ChickpeasFarm, { kind: IndustryKind.Farm, help: 90, group: 182, resource: RES.Chickpeas }],
  [BuildingType.Brewery, { kind: IndustryKind.Workshop, help: 96, group: 122, resource: RES.Beer, raw: RES.Barley, halt: RES.Beer }],
  [BuildingType.Weaver, { kind: IndustryKind.Workshop, help: 60, group: 123, resource: RES.Linen, raw: RES.Flax, halt: RES.Linen }],
  [BuildingType.Weaponsmith, { kind: IndustryKind.Workshop, help: 98, group: 124, resource: RES.Weapons, raw: RES.Copper, halt: RES.Weapons }],
  [BuildingType.PapyrusMaker, { kind: IndustryKind.Workshop, help: 97, group: 190, resource: RES.Papyrus, raw: RES.Reeds, halt: RES.Papyrus }],
  [BuildingType.LampMaker, { kind: IndustryKind.Workshop, help: 473, group: 314, resource: RES.Lamps, raw: RES.Oil, secondary: RES.Pottery, halt: RES.Lamps }],
  [BuildingType.PaintMaker, { kind: IndustryKind.Workshop, help: 470, group: 313, resource: RES.Paint, raw: RES.Henna, halt: RES.Paint }],
  [BuildingType.ChariotMaker, { kind: IndustryKind.Workshop, help: 98, group: 185, resource: RES.Chariots, raw: RES.Wood, halt: RES.Wood }],
  [BuildingType.Brickworks, { kind: IndustryKind.Workshop, help: 364, group: 180, resource: RES.Bricks, raw: RES.Clay, secondary: RES.Straw, halt: RES.Bricks }],
  [BuildingType.Jeweler, { kind: IndustryKind.Workshop, help: 99, group: 125, resource: RES.LuxuryGoods, raw: RES.Gems, halt: RES.LuxuryGoods }],
  [BuildingType.Potter, { kind: IndustryKind.Workshop, help: 1, group: 126, resource: RES.Pottery, raw: RES.Clay, halt: RES.Pottery }],
  [BuildingType.WaterSupply, { kind: IndustryKind.Water, help: 61, group: 108, resource: null }],
  [BuildingType.CarpentersGuild, { kind: IndustryKind.Guild, help: 363, group: 171, resource: null }],
  [BuildingType.BricklayersGuild, { kind: IndustryKind.Guild, help: 363, group: 172, resource: RES.Bricks, noRaw: -1 }],
  [BuildingType.StonemasonsGuild, { kind: IndustryKind.Guild, help: 363, group: 173, resource: RES.PlainStone, noRaw: 11 }],
]));

/**
 * Production line of a raw producer (Production in BuildingInfoIndustryLive.c): the "Production is" text, the percent
 * of the scale (Progress and ScaleValueToPercent, truncated and kept within 0 to 100) with a blank prefix glyph and the
 * percent suffix, then the "complete." text. Each drawn string advances the pen over its glyphs and one end space.
 * @param {object} context game context with the fonts
 * @param {{farmProgress?: number}} building building record fields
 * @param {number} group text group of the industry
 * @returns {Promise<object[]>} the three text nodes
 */
export async function productionNodes(context, building, group) {
  const percent = Math.min(100, Math.max(0, Math.trunc(((building.farmProgress ?? 0) * 100) / PRODUCTION_SCALE)));
  const before = gameText(context, group, PRODUCTION_BEFORE);
  const fonts = context.fonts;
  const space = await fonts.spaceWidth(GameFont.Black);
  const numberAt = PRODUCTION_X + await fonts.penAdvance(before, GameFont.Black);
  const afterAt = numberAt + await fonts.penAdvance(`@${percent}${PERCENT_SUFFIX}`, GameFont.Black);
  return [
    text(PRODUCTION_X, PRODUCTION_Y, [before]),
    text(numberAt + space, PRODUCTION_Y, [`${percent}${PERCENT_SUFFIX}`]),
    text(afterAt, PRODUCTION_Y, [gameText(context, group, PRODUCTION_AFTER)]),
  ];
}

/**
 * Renders an industry building from its spec: the title with its resource image, the state line, the workers
 * block and, for raw producers and farms, the description.
 * @param {object} context game context
 * @param {object} view window view (building, type, heightBlocks, laborers, cityPopulation)
 * @param {object} spec an INDUSTRY_SPECS entry
 * @returns {Promise<object[]>} nodes
 */
export async function renderIndustry(context, view, spec) {
  const { building, heightBlocks } = view;
  view.helpId = spec.help;
  const nodes = frameTitle(context, heightBlocks, spec.group, 0);
  if (spec.resource !== null && spec.resource !== undefined) nodes.push(await resourceImage(context, spec.resource, 10, 10));
  const producer = spec.kind === IndustryKind.Raw || spec.kind === IndustryKind.Farm;
  const stateY = spec.kind === IndustryKind.Water ? heightBlocks * BLOCK - WATER_STATE_BOTTOM : producer ? PRODUCER_STATE_Y : WORKSHOP_STATE_Y;
  if (!hasRoad(building)) nodes.push(noRoadNode(context, stateY));
  else {
    const entry = spec.kind === IndustryKind.Water ? WATER_ENTRY_BASE - (building.numWorkers ?? 0)
      : (building.numWorkers ?? 0) < 1 ? NO_WORKERS_ENTRY : FULL_STAFF_ENTRY;
    nodes.push(multiline(32, stateY, (WIDTH_BLOCKS - 4) * BLOCK, [gameText(context, spec.group, entry)]));
  }
  nodes.push(...await workersNodes(context, view));
  if (spec.kind === IndustryKind.Raw) nodes.push(...await productionNodes(context, building, spec.group));
  if (producer) {
    nodes.push(multiline(32, heightBlocks * BLOCK - DESCRIPTION_BOTTOM, (WIDTH_BLOCKS - 4) * BLOCK,
      [gameText(context, spec.group, DESCRIPTION_ENTRY)]));
  }
  return nodes;
}

/**
 * Industry page entry point.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
export async function industryPage(context, view) {
  const spec = INDUSTRY_SPECS.get(view.type);
  return spec ? renderIndustry(context, view, spec) : [];
}
