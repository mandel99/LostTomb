/**
 * Industry info page (InfoIndustryDraw* in BuildingInfoIndustryLive.c): raw producers, quarries, crop farms, workshops,
 * guilds, the hunting lodge, the cattle ranch, the reed gatherer, the work camp and the water buildings, plus the
 * monument-era industries the monuments page reuses (InfoMonumentsDraw* calls of the same draws).
 */
import { BuildingType, ResourceId as RES } from "../../../sim/buildMenu.js";
import { scaleValueToPercent } from "../../../sim/percentage.js";
import { FARM_HARVEST_MONTHS } from "../../../sim/industry.js";
import { CROP_ROW, onFloodplain } from "../../../sim/farmTypes.js";
import { farmQuality, CROP_FARMS } from "../../../sim/foodSupply.js";
import { housesWaterInRadius } from "../../../render/animationSource.js";
import { penLine } from "../../advisors/advisorPage.js";
import {
  BLOCK, WIDTH_BLOCKS, WORKERS_PANEL_Y, WORKERS_PANEL_BLOCKS, ImageTag, InfoIcon, AMOUNT_ENTRY, frameTitle, hasRoad,
  noRoadNode, workersNodes, employmentNodes, innerPanel, multiline, centred, resourceImage, sprite, gameText, WIDTH, HINT_GROUP,
  HINT_RIGHT_CLICK,
} from "../buildingInfoPage.js";
import { workerPercentage } from "./servicePage.js";

/** Kinds of industry spec (the Draw function each one follows). */
export const IndustryKind = Object.freeze({
  Raw: "raw", Farm: "farm", Workshop: "workshop", Guild: "guild", WaterSupply: "waterSupply", WaterLift: "waterLift",
  Well: "well", WorkCamp: "workCamp", Reeds: "reeds", Cattle: "cattle", Artisans: "artisans", Hunting: "hunting",
});

/** Left of the drawn text lines (line and Multiline: the window x plus 32). */
const TEXT_X = 32;
/** Width of the multiline texts: the window minus four blocks. */
const TEXT_WIDTH = (WIDTH_BLOCKS - 4) * BLOCK;
/** Line y of the production line of producers and farms, and of workshops (Production dy 44 and 40). */
const PRODUCER_LINE_Y = 44;
const WORKSHOP_LINE_Y = 40;
/** Progress scales of raw producers and of workshops and the cattle ranch (Progress(c, 200) and Progress(c, 400)). */
const PRODUCER_SCALE = 200;
const WORKSHOP_SCALE = 400;
/** Farm progress maximum (FarmMaxProgressInitialize). */
const FARM_PROGRESS_MAX = 2000;
/** State line y of producers and farms (ProducerState at y 70) and of workshops (WorkshopState at y 86). */
const PRODUCER_STATE_Y = 70;
const WORKSHOP_STATE_Y = 86;
/** Description line: entry 1 of the group, 113 above the window bottom (Description). */
const DESCRIPTION_ENTRY = 1;
const DESCRIPTION_BOTTOM = 113;
/** Production text entries: "Production is " (2) and " complete." (3). */
const PRODUCTION_BEFORE = 2;
const PRODUCTION_AFTER = 3;
/** Number suffixes: the percent sign (industry percentSuffix) and the blank of the stock count (employeeSuffix). */
const PERCENT_SUFFIX = "%";
const STOCK_SUFFIX = " ";
/** State entries of the producers and workshops: halted (4), no workers (5), staffed from 6 by the worker share. */
const HALTED_ENTRY = 4;
const NO_WORKERS_ENTRY = 5;
const FULL_STAFF_ENTRY = 6;
/** Blighted producer entry (11) and the curse days that show it (industryCurseDays >= 5). */
const BLIGHTED_ENTRY = 11;
const BLIGHT_DAYS = 5;
/** Worker share steps of Staffing: 100, 75, 50 and 25 percent add 0 to 3, a smaller share adds 4. */
const STAFFING_STEPS = Object.freeze([[100, 0], [75, 1], [50, 2], [25, 3]]);
const STAFFING_LOW = 4;
/** Farm fertility line: the text group and entries around the fertility percent (line(c, 112, 12/13, 44)). */
const FERTILITY_GROUP = 112;
const FERTILITY_BEFORE = 12;
const FERTILITY_AFTER = 13;
/** Farm crop lines (InfoIndustryDrawFarmCrop): next harvest 158 and water access 143 above the window bottom. */
const HARVEST_BOTTOM = 158;
const WATER_BOTTOM = 143;
const HARVEST_ENTRY = 14;
const FARM_TEXT_GROUP = 177;
const FLOODPLAIN_HARVEST_ENTRY = 2;
const MONTH_GROUP = 160;
const WATER_ACCESS_ENTRY = 0;
const NO_WATER_ACCESS_ENTRY = 1;
/** Floodplain farm worker lines (InfoDrawFarmWorkers): entries 5 and 6 of group 177 in green at x 65. */
const FARM_NO_WORKERS_ENTRY = 5;
const FARM_WORKERS_ENTRY = 6;
const FARM_WORKERS_X = 65;
const FARM_WORKERS_ICON_X = 40;
/** Months of a year and the harvests listed per crop (FarmNextHarvestMonth). */
const MONTHS_PER_YEAR = 12;
/** Workers block y: the employment line 142 below the window top (Workers). */
const WORKERS_LINE_Y = 142;
/** Stock line placement: icon, text left and y of the first and second stock (Stock arguments). */
const STOCK_FIRST = Object.freeze({ iconX: 32, textX: 60 });
const STOCK_SECOND = Object.freeze({ iconX: 230, textX: 260 });
const STOCK_Y = 60;
/** Stock icon sits 4 above the stock line. */
const STOCK_ICON_LIFT = 4;
/** Water lift and water supply state line, 193 above the window bottom. */
const WATER_STATE_BOTTOM = 193;
/** Water lift hint line: the right-click hint centred 24 above the window bottom. */
const WATER_LIFT_HINT_BOTTOM = 24;
/** Water supply entry base: entry 7 less the workers. */
const WATER_SUPPLY_ENTRY_BASE = 7;
/** Well line 126 above the window bottom and its search radius (MapHousesWaterInRadius(.., 2)). */
const WELL_BOTTOM = 126;
const WELL_RADIUS = 2;
/** Work camp: state line y 56, inner panel of 6 blocks, employment at 138, description 105 above the bottom (InfoIndustryDrawWorkCamp). */
const WORK_CAMP_STATE_Y = 56;
const WORK_CAMP_PANEL_BLOCKS = 6;
const WORK_CAMP_EMPLOYMENT_Y = 138;
const WORK_CAMP_DESCRIPTION_BOTTOM = 105;

/**
 * Industry specs by building type: the help id, text group, resource of the title image and, for workshops, the raw,
 * secondary raw and halt resources of the native draw calls (InfoIndustryDraw* and InfoMonumentsDraw*).
 */
export const INDUSTRY_SPECS = Object.freeze(new Map([
  [BuildingType.StoneQuarry, { kind: IndustryKind.Raw, help: 95, group: 118, resource: RES.PlainStone }],
  [BuildingType.LimestoneQuarry, { kind: IndustryKind.Raw, help: 95, group: 119, resource: RES.Limestone }],
  [BuildingType.GraniteQuarry, { kind: IndustryKind.Raw, help: 95, group: 192, resource: RES.Granite }],
  [BuildingType.SandstoneQuarry, { kind: IndustryKind.Raw, help: 95, group: 194, resource: RES.Sandstone }],
  [BuildingType.ClayPit, { kind: IndustryKind.Raw, help: 92, group: 121, resource: RES.Clay }],
  [BuildingType.GoldMine, { kind: IndustryKind.Raw, help: 93, group: 162, resource: RES.Gold }],
  [BuildingType.CopperMine, { kind: IndustryKind.Raw, help: 93, group: 193, resource: RES.Copper }],
  [BuildingType.GemstoneMine, { kind: IndustryKind.Raw, help: 361, group: 163, resource: RES.Gems }],
  [BuildingType.WoodCutter, { kind: IndustryKind.Raw, help: 94, group: 120, resource: RES.Wood, showsStock: true }],
  [BuildingType.BarleyFarm, { kind: IndustryKind.Farm, help: 89, group: 181, resource: RES.Barley }],
  [BuildingType.GrainFarm, { kind: IndustryKind.Farm, help: 89, group: 112, resource: RES.Grain }],
  [BuildingType.LettuceFarm, { kind: IndustryKind.Farm, help: 90, group: 113, resource: RES.Lettuce }],
  [BuildingType.FlaxFarm, { kind: IndustryKind.Farm, help: 91, group: 115, resource: RES.Flax }],
  [BuildingType.HennaFarm, { kind: IndustryKind.Farm, help: 91, group: 306, resource: RES.Henna }],
  [BuildingType.FigFarm, { kind: IndustryKind.Farm, help: 90, group: 183, resource: RES.Figs }],
  [BuildingType.PomegranatesFarm, { kind: IndustryKind.Farm, help: 90, group: 114, resource: RES.Pomegranates }],
  [BuildingType.ChickpeasFarm, { kind: IndustryKind.Farm, help: 90, group: 182, resource: RES.Chickpeas }],
  [BuildingType.Brewery, { kind: IndustryKind.Workshop, help: 96, group: 122, resource: RES.Beer, raw: RES.Barley, secondary: 0, halt: RES.Beer }],
  [BuildingType.Weaver, { kind: IndustryKind.Workshop, help: 60, group: 123, resource: RES.Linen, raw: RES.Flax, secondary: 0, halt: RES.Linen }],
  [BuildingType.Weaponsmith, { kind: IndustryKind.Workshop, help: 98, group: 124, resource: RES.Weapons, raw: RES.Copper, secondary: 0, halt: RES.Weapons }],
  [BuildingType.CarpentersGuild, { kind: IndustryKind.Workshop, help: 363, group: 171, resource: RES.Wood, raw: RES.Wood, secondary: 0, halt: RES.ResourceNone }],
  [BuildingType.PapyrusMaker, { kind: IndustryKind.Workshop, help: 97, group: 190, resource: RES.Papyrus, raw: RES.Reeds, secondary: 0, halt: RES.Papyrus }],
  [BuildingType.LampMaker, { kind: IndustryKind.Workshop, help: 473, group: 314, resource: RES.Lamps, raw: RES.Oil, secondary: RES.Pottery, halt: RES.Lamps }],
  [BuildingType.PaintMaker, { kind: IndustryKind.Workshop, help: 470, group: 313, resource: RES.Paint, raw: RES.Henna, secondary: 0, halt: RES.Paint }],
  [BuildingType.ChariotMaker, { kind: IndustryKind.Workshop, help: 98, group: 185, resource: RES.Chariots, raw: RES.Wood, secondary: 0, halt: RES.Wood }],
  [BuildingType.Brickworks, { kind: IndustryKind.Workshop, help: 364, group: 180, resource: RES.Bricks, raw: RES.Clay, secondary: RES.Straw, halt: RES.Bricks }],
  [BuildingType.Jeweler, { kind: IndustryKind.Workshop, help: 99, group: 125, resource: RES.LuxuryGoods, raw: RES.Gems, secondary: 0, halt: RES.LuxuryGoods }],
  [BuildingType.Potter, { kind: IndustryKind.Workshop, help: 1, group: 126, resource: RES.Pottery, raw: RES.Clay, secondary: 0, halt: RES.Pottery }],
  [BuildingType.BricklayersGuild, { kind: IndustryKind.Guild, help: 363, group: 172, resource: RES.Bricks, noRaw: -1 }],
  [BuildingType.StonemasonsGuild, { kind: IndustryKind.Guild, help: 363, group: 173, resource: RES.PlainStone, noRaw: 11 }],
  [BuildingType.ArtisansGuild, { kind: IndustryKind.Artisans, help: 472, group: 312, resource: null }],
  [BuildingType.HuntingLodge, { kind: IndustryKind.Hunting, help: 359, group: 154, resource: null }],
  [BuildingType.CattleRanch, { kind: IndustryKind.Cattle, help: 360, group: 117, resource: RES.Meat }],
  [BuildingType.ReedGatherer, { kind: IndustryKind.Reeds, help: 94, group: 116, resource: RES.Reeds }],
  [BuildingType.WorkCamp, { kind: IndustryKind.WorkCamp, help: 8, group: 179, resource: null }],
  [BuildingType.WaterLift, { kind: IndustryKind.WaterLift, help: 59, group: 107, resource: null }],
  [BuildingType.WaterSupply, { kind: IndustryKind.WaterSupply, help: 61, group: 108, resource: null }],
  [BuildingType.Well, { kind: IndustryKind.Well, help: 62, group: 109, resource: null }],
]));

/**
 * Title of an industry page (Title): the help id, the outer panel, the resource image at (10, 10) when the spec names
 * a resource and the title entry 0 of the group.
 * @param {object} context game context
 * @param {object} view window view (heightBlocks; helpId is set here)
 * @param {object} spec an INDUSTRY_SPECS entry
 * @returns {Promise<object[]>} nodes
 */
async function title(context, view, spec) {
  view.helpId = spec.help;
  const nodes = frameTitle(context, view.heightBlocks, spec.group, 0);
  if (spec.resource !== null && spec.resource !== RES.ResourceNone) nodes.push(await resourceImage(context, spec.resource, 10, 10));
  return nodes;
}

/** One black multiline text of the page at window y (Multiline: x 32, the window width less four blocks). */
function line(context, group, entry, y) {
  return multiline(TEXT_X, y, TEXT_WIDTH, [gameText(context, group, entry)]);
}

/**
 * Staffing entry (Staffing): the base entry plus 0 to 4 by the worker share of the window.
 * @param {object} view window view (building, laborers)
 * @param {number} base first entry
 * @returns {number} the entry
 */
function staffing(view, base) {
  const percent = workerPercentage(view.building, view.laborers ?? 0);
  const step = STAFFING_STEPS.find(([from]) => percent >= from);
  return base + (step ? step[1] : STAFFING_LOW);
}

/**
 * Whether the city halted the use of a resource (Halted: the player's resource permission is set).
 * @param {object} view window view (state)
 * @param {number} resource resource id
 * @returns {boolean} true when halted
 */
function halted(view, resource) {
  return (view.state?.city?.resourcePermissions?.[resource] ?? 0) !== 0;
}

/**
 * Production runs (Production): "Production is ", the percent and " complete." of the group, drawn from the pen start.
 * @param {object} context game context
 * @param {number} group text group of the industry
 * @param {number} percent production percent
 * @returns {object[]} pen runs
 */
function productionRuns(context, group, percent) {
  return [
    { text: gameText(context, group, PRODUCTION_BEFORE) },
    { number: percent, suffix: PERCENT_SUFFIX },
    { text: gameText(context, group, PRODUCTION_AFTER) },
  ];
}

/**
 * Production percent of a building on a progress scale (Progress: ScaleValueToPercent of farmProgress).
 * @param {{farmProgress?: number}} building building record fields
 * @param {number} maximum progress scale
 * @returns {number} percent
 */
function progress(building, maximum) {
  return scaleValueToPercent(building.farmProgress ?? 0, maximum).value;
}

/**
 * State line of a raw producer or farm (ProducerState): no road, halted, blighted (when it can be), no workers or
 * the staffing entry.
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} group text group
 * @param {number} resource produced resource
 * @param {boolean} canBeBlighted whether the curse days show the blight entry
 * @param {number} y line y
 * @returns {object} the text node
 */
function producerState(context, view, group, resource, canBeBlighted, y) {
  const { building } = view;
  if (!hasRoad(building)) return noRoadNode(context, y);
  let entry;
  if (halted(view, resource)) entry = HALTED_ENTRY;
  else if (canBeBlighted && (building.industryCurseDays ?? 0) >= BLIGHT_DAYS) entry = BLIGHTED_ENTRY;
  else if ((building.numWorkers ?? 0) < 1) entry = NO_WORKERS_ENTRY;
  else entry = staffing(view, FULL_STAFF_ENTRY);
  return line(context, group, entry, y);
}

/**
 * State line of a workshop or guild (WorkshopState at y 86): no road, halted, no workers, no raw stock, no secondary
 * raw stock or the staffing entry; a negative entry skips its test.
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} group text group
 * @param {number} haltResource resource whose halt stops the workshop, 0 for none
 * @param {{noWorkers: number, noRaw: number, noSecondaryRaw: number, fullStaff: number}} entries state entries
 * @returns {object} the text node
 */
function workshopState(context, view, group, haltResource, entries) {
  const { building } = view;
  if (!hasRoad(building)) return noRoadNode(context, WORKSHOP_STATE_Y);
  let entry;
  if (haltResource !== 0 && halted(view, haltResource)) entry = HALTED_ENTRY;
  else if ((building.numWorkers ?? 0) < 1) entry = entries.noWorkers;
  else if (entries.noRaw >= 0 && (building.storedAmount ?? 0) < 1) entry = entries.noRaw;
  else if (entries.noSecondaryRaw >= 0 && (building.secondaryInputStock ?? 0) < 1) entry = entries.noSecondaryRaw;
  else entry = staffing(view, entries.fullStaff);
  return line(context, group, entry, WORKSHOP_STATE_Y);
}

/**
 * Stock line (Stock): the resource image 4 above the line, the label entry and the amount with its singular or
 * plural word; an amount below 1 shows 0.
 * @param {object} context game context
 * @param {number} resource resource of the image
 * @param {number} group label group
 * @param {number} entry label entry
 * @param {{iconX: number, textX: number}} at icon and text left
 * @param {number} y line y
 * @param {number} amount stored amount
 * @returns {Promise<object[]>} nodes
 */
async function stock(context, resource, group, entry, at, y, amount) {
  return [
    await resourceImage(context, resource, at.iconX, y - STOCK_ICON_LIFT),
    ...await penLine(context, at.textX, y, [
      { text: gameText(context, group, entry) },
      { amount: { value: amount < 1 ? 0 : amount, word: (plural) => gameText(context, 8, AMOUNT_ENTRY + (plural ? 1 : 0)) } },
    ], "Black"),
  ];
}

/** Description entry of the group, 113 above the window bottom (Description). */
function description(context, view, group) {
  return line(context, group, DESCRIPTION_ENTRY, view.heightBlocks * BLOCK - DESCRIPTION_BOTTOM);
}

/**
 * Next harvest month of a farm (FarmNextHarvestMonth): the flood season month for a floodplain farm, otherwise the
 * listed harvest month of the crop that comes soonest after the current month, -1 when the crop lists none.
 * @param {object} state city state (buildings, month, flood)
 * @param {number} buildingId farm id
 * @returns {number} month index or -1
 */
export function farmNextHarvestMonth(state, buildingId) {
  if (onFloodplain(state, buildingId)) return state.flood?.seasonMonth ?? 0;
  const crop = CROP_ROW[state.buildings[buildingId].buildingType];
  let nearest = MONTHS_PER_YEAR;
  let month = -1;
  for (const harvest of FARM_HARVEST_MONTHS[crop] ?? []) {
    if (harvest === -1) break;
    let ahead = harvest - (state.month ?? 0);
    if (ahead <= 0) ahead += MONTHS_PER_YEAR;
    if (ahead < nearest) {
      nearest = ahead;
      month = harvest;
    }
  }
  return month;
}

/**
 * Farm crop lines (InfoIndustryDrawFarmCrop): the next harvest month (the floodplain text for a floodplain farm) and
 * whether the meadow farm has water access.
 * @param {object} context game context
 * @param {object} view window view (state, buildingId, building, heightBlocks)
 * @param {number} group text group of the farm
 * @returns {Promise<object[]>} nodes
 */
async function farmCrop(context, view, group) {
  const nodes = [];
  const month = farmNextHarvestMonth(view.state, view.buildingId);
  const bottom = view.heightBlocks * BLOCK;
  if (month >= 0) {
    const floodplain = onFloodplain(view.state, view.buildingId);
    nodes.push(...await penLine(context, TEXT_X, bottom - HARVEST_BOTTOM, [
      { text: floodplain ? gameText(context, FARM_TEXT_GROUP, FLOODPLAIN_HARVEST_ENTRY) : gameText(context, group, HARVEST_ENTRY) },
      { text: gameText(context, MONTH_GROUP, month) },
    ], "Black"));
  }
  if (CROP_FARMS.has(view.building.buildingType)) {
    const entry = (view.building.farmWaterAccess ?? 0) !== 0 ? WATER_ACCESS_ENTRY : NO_WATER_ACCESS_ENTRY;
    nodes.push(...await penLine(context, TEXT_X, bottom - WATER_BOTTOM, [{ text: gameText(context, FARM_TEXT_GROUP, entry) }], "Black"));
  }
  return nodes;
}

/**
 * Workers block of a farm (InfoDrawFarmWorkers): a floodplain farm shows the green worker line of group 177 with the
 * workers icon, any other farm the employment block.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function farmWorkers(context, view) {
  const nodes = [innerPanel(16, WORKERS_PANEL_Y, WIDTH_BLOCKS - 2, WORKERS_PANEL_BLOCKS)];
  if (onFloodplain(view.state, view.buildingId)) {
    const entry = (view.building.numWorkers ?? 0) === 0 ? FARM_NO_WORKERS_ENTRY : FARM_WORKERS_ENTRY;
    nodes.push(multiline(FARM_WORKERS_X, WORKERS_LINE_Y + 10, TEXT_WIDTH, [gameText(context, FARM_TEXT_GROUP, entry)], "Green"));
    nodes.push(await sprite(context, ImageTag.ContextIcons, InfoIcon.Workers, FARM_WORKERS_ICON_X, WORKERS_LINE_Y + 6));
  } else {
    nodes.push(...await employmentNodes(context, WORKERS_LINE_Y, view.building, view.laborers ?? 0, view.cityPopulation ?? 0, view.allocated ?? false));
  }
  return nodes;
}

/**
 * Farm page (InfoIndustryDrawFarm): the production and fertility line, the state line, the workers block, the crop
 * lines and the description.
 * @param {object} context game context
 * @param {object} view window view
 * @param {object} spec farm spec
 * @returns {Promise<object[]>} nodes
 */
async function farmPage(context, view, spec) {
  const nodes = await title(context, view, spec);
  const fertility = farmQuality(view.state, view.state.buildings[view.buildingId]);
  nodes.push(...await penLine(context, TEXT_X, PRODUCER_LINE_Y, [
    ...productionRuns(context, spec.group, progress(view.building, view.state.farmMaxProgress ?? FARM_PROGRESS_MAX)),
    { text: gameText(context, FERTILITY_GROUP, FERTILITY_BEFORE) },
    { number: fertility, suffix: PERCENT_SUFFIX },
    { text: gameText(context, FERTILITY_GROUP, FERTILITY_AFTER) },
  ], "Black"));
  nodes.push(producerState(context, view, spec.group, spec.resource, true, PRODUCER_STATE_Y));
  nodes.push(...await farmWorkers(context, view));
  nodes.push(...await farmCrop(context, view, spec.group));
  nodes.push(description(context, view, spec.group));
  return nodes;
}

/**
 * Raw producer page (InfoIndustryDrawRawProducer and the quarries of DrawQuarry): the stock count (wood cutter) or the
 * production line, the state line, the workers block and the description.
 * @param {object} context game context
 * @param {object} view window view
 * @param {object} spec raw producer spec
 * @returns {Promise<object[]>} nodes
 */
async function rawPage(context, view, spec) {
  const nodes = await title(context, view, spec);
  const runs = spec.showsStock
    ? [{ text: gameText(context, spec.group, PRODUCTION_BEFORE) }, { number: view.building.storedAmount ?? 0, suffix: STOCK_SUFFIX },
      { text: gameText(context, spec.group, PRODUCTION_AFTER) }]
    : productionRuns(context, spec.group, progress(view.building, PRODUCER_SCALE));
  nodes.push(...await penLine(context, TEXT_X, PRODUCER_LINE_Y, runs, "Black"));
  nodes.push(producerState(context, view, spec.group, spec.resource, false, PRODUCER_STATE_Y));
  nodes.push(...await workersNodes(context, view), description(context, view, spec.group));
  return nodes;
}

/**
 * Workshop page (InfoIndustryDrawWorkshop): the production line, the raw stock and the secondary raw stock, the state
 * line and the workers block.
 * @param {object} context game context
 * @param {object} view window view
 * @param {object} spec workshop spec
 * @returns {Promise<object[]>} nodes
 */
async function workshopPage(context, view, spec) {
  const { building } = view;
  const nodes = await title(context, view, spec);
  nodes.push(...await penLine(context, TEXT_X, WORKSHOP_LINE_Y, productionRuns(context, spec.group, progress(building, WORKSHOP_SCALE)), "Black"));
  const twoRaw = spec.secondary !== 0;
  nodes.push(...await stock(context, spec.raw, spec.group, twoRaw ? 13 : 12, STOCK_FIRST, STOCK_Y, building.storedAmount ?? 0));
  if (twoRaw) nodes.push(...await stock(context, spec.secondary, spec.group, 14, STOCK_SECOND, STOCK_Y, building.secondaryInputStock ?? 0));
  nodes.push(workshopState(context, view, spec.group, spec.halt, {
    noWorkers: NO_WORKERS_ENTRY, noRaw: 11, noSecondaryRaw: twoRaw ? 12 : -1, fullStaff: FULL_STAFF_ENTRY,
  }));
  nodes.push(...await workersNodes(context, view));
  return nodes;
}

/**
 * Industry page of the remaining kinds: guilds, the artisans guild, the hunting lodge, the cattle ranch, the reed
 * gatherer, the work camp and the water buildings, each as its native draw.
 * @param {object} context game context
 * @param {object} view window view
 * @param {object} spec industry spec
 * @returns {Promise<object[]>} nodes
 */
async function otherPage(context, view, spec) {
  const { building, heightBlocks } = view;
  const bottom = heightBlocks * BLOCK;
  const nodes = await title(context, view, spec);
  const stored = building.storedAmount ?? 0;
  switch (spec.kind) {
    case IndustryKind.Guild:
      nodes.push(workshopState(context, view, spec.group, RES.ResourceNone, {
        noWorkers: NO_WORKERS_ENTRY, noRaw: spec.noRaw, noSecondaryRaw: -1, fullStaff: FULL_STAFF_ENTRY,
      }));
      nodes.push(...await workersNodes(context, view));
      break;
    case IndustryKind.Artisans:
      nodes.push(...await stock(context, RES.Paint, spec.group, 10, STOCK_FIRST, STOCK_Y, stored));
      nodes.push(...await stock(context, RES.Clay, spec.group, 11, STOCK_SECOND, STOCK_Y, building.secondaryInputStock ?? 0));
      nodes.push(workshopState(context, view, spec.group, RES.ResourceNone, { noWorkers: 2, noRaw: 8, noSecondaryRaw: 9, fullStaff: 3 }));
      nodes.push(...await workersNodes(context, view));
      break;
    case IndustryKind.Hunting:
      nodes.push(...await stock(context, RES.GameMeat, spec.group, 13, STOCK_FIRST, STOCK_Y, stored));
      nodes.push(workshopState(context, view, spec.group, RES.GameMeat, {
        noWorkers: NO_WORKERS_ENTRY, noRaw: 11, noSecondaryRaw: -1, fullStaff: FULL_STAFF_ENTRY,
      }));
      nodes.push(...await workersNodes(context, view));
      break;
    case IndustryKind.Cattle:
      nodes.push(...await penLine(context, TEXT_X, PRODUCER_LINE_Y, productionRuns(context, FERTILITY_GROUP, progress(building, WORKSHOP_SCALE)), "Black"));
      nodes.push(...await stock(context, RES.Straw, 23, 9, STOCK_FIRST, 100, stored));
      nodes.push(producerState(context, view, spec.group, RES.Meat, true, PRODUCER_STATE_Y));
      nodes.push(...await workersNodes(context, view), description(context, view, spec.group));
      break;
    case IndustryKind.Reeds:
      nodes.push(...await stock(context, RES.Reeds, spec.group, 2, STOCK_FIRST, 54, stored));
      nodes.push(producerState(context, view, spec.group, RES.Reeds, true, PRODUCER_STATE_Y));
      nodes.push(...await workersNodes(context, view), description(context, view, spec.group));
      break;
    case IndustryKind.WorkCamp: {
      let entry;
      if (!hasRoad(building)) nodes.push(noRoadNode(context, WORK_CAMP_STATE_Y));
      else {
        if ((building.numWorkers ?? 0) < 1) entry = 2;
        else if ((building.assignedWalkerCount ?? 0) === 0) entry = 3;
        else entry = 4 + ((building.farmLaborDays ?? 0) !== 0 ? 1 : 0) + ((building.monumentLaborDays ?? 0) !== 0 ? 2 : 0);
        nodes.push(line(context, spec.group, entry, WORK_CAMP_STATE_Y));
      }
      nodes.push(innerPanel(16, WORKERS_PANEL_Y, WIDTH_BLOCKS - 2, WORK_CAMP_PANEL_BLOCKS));
      nodes.push(...await employmentNodes(context, WORK_CAMP_EMPLOYMENT_Y, building, view.laborers ?? 0, view.cityPopulation ?? 0, view.allocated ?? false));
      nodes.push(line(context, spec.group, DESCRIPTION_ENTRY, bottom - WORK_CAMP_DESCRIPTION_BOTTOM));
      break;
    }
    case IndustryKind.WaterLift: {
      nodes.push(centred(0, bottom - WATER_LIFT_HINT_BOTTOM, WIDTH, [gameText(context, HINT_GROUP, HINT_RIGHT_CLICK)]));
      const y = bottom - WATER_STATE_BOTTOM;
      if (!hasRoad(building)) nodes.push(noRoadNode(context, y));
      else nodes.push(line(context, spec.group, (building.farmWaterAccess ?? 0) === 0 ? 3 : (building.numWorkers ?? 0) < 1 ? 2 : 1, y));
      nodes.push(...await workersNodes(context, view));
      break;
    }
    case IndustryKind.WaterSupply: {
      const y = bottom - WATER_STATE_BOTTOM;
      if (!hasRoad(building)) nodes.push(noRoadNode(context, y));
      else nodes.push(line(context, spec.group, WATER_SUPPLY_ENTRY_BASE - (building.numWorkers ?? 0), y));
      nodes.push(...await workersNodes(context, view));
      break;
    }
    case IndustryKind.Well: {
      const houses = housesWaterInRadius(view.state, view.buildingId, WELL_RADIUS);
      nodes.push(line(context, spec.group, houses === 1 ? 2 : houses === 2 ? 3 : 1, bottom - WELL_BOTTOM));
      break;
    }
    default:
      break;
  }
  return nodes;
}

/**
 * Renders an industry building from its spec, dispatching like the native industry draws.
 * @param {object} context game context
 * @param {object} view window view (state, buildingId, building, type, heightBlocks, laborers, cityPopulation)
 * @param {object} spec an INDUSTRY_SPECS entry
 * @returns {Promise<object[]>} nodes
 */
export async function renderIndustry(context, view, spec) {
  if (spec.kind === IndustryKind.Farm) return farmPage(context, view, spec);
  if (spec.kind === IndustryKind.Raw) return rawPage(context, view, spec);
  if (spec.kind === IndustryKind.Workshop) return workshopPage(context, view, spec);
  return otherPage(context, view, spec);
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
