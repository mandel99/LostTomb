/**
 * Monuments info page (BuildingInfoMonumentsLive.c): the monument-era industries and services reuse the industry
 * and service renderers; the gatehouses, towers, roadblock and forts have their own text here.
 */
import { BuildingType } from "../../../sim/buildMenu.js";
import {
  BLOCK, WIDTH_BLOCKS, frameTitle, hasRoad, noRoadNode, workersNodes, multiline, gameText,
} from "../buildingInfoPage.js";
import { INDUSTRY_SPECS, renderIndustry } from "./industryPage.js";
import { renderService } from "./servicePage.js";
import { fortPage } from "./fortPage.js";
import { isWharfType, wharfPage } from "./wharfPage.js";
import { pyramidBuildProgressReport } from "../../../sim/pyramidProgress.js";
import { ResourceId, BuildingType as Type } from "../../../sim/buildMenu.js";
import { BuildingState } from "../../../sim/cityState.js";
import { yardStockOf } from "../../../sim/storage.js";
import { mausoleumProgress } from "../../../sim/mausoleumProgress.js";
import { mausoleumWorkerCounts } from "../../../sim/mausoleumWorkers.js";
import { FloodState } from "../../../sim/flood.js";
import { expandMonumentText, monumentTokenValues } from "../monumentTokens.js";
import { GameFont, splitWords } from "../../gameFont.js";
import { seededMonumentPage } from "./seededMonumentPage.js";

/** Text entries of the monument text (Described, Text and the tower states). */
const DESCRIPTION_ENTRY = 1;
const NO_WORKERS_ENTRY = 2;
const WORKING_ENTRY = 3;
/** Tower state line while no sentry stands on the tower (native entry 4). */
const NO_SENTRY_ENTRY = 4;
/** Description bottom of the gatehouses, forts and the roadblock (Described and Fort: y+158). */
const DESCRIPTION_BOTTOM = 158;
/** Gatehouse help id and roadblock help id (Described). */
const GATEHOUSE_HELP = 85;
const ROADBLOCK_HELP = 358;
const ROADBLOCK_GROUP = 155;
const TOWER_DESCRIPTION_Y = 220;
/** Pyramid page: monument text group, foreman title, percent complete and the remainder entries (native 178, 12, 61, 68-72). */
const PYRAMID_TEXT_GROUP = 178;
const PYRAMID_FOREMAN_ENTRY = 12;
const PYRAMID_PERCENT_ENTRY = 61;
const PYRAMID_TEXT_TOP = 60;
const PYRAMID_REMAINDER_TOP = 100;
/** Remainder entries of the pyramid page (MonumentPyramidRemainderText). */
const REMAINDER = Object.freeze({ needsMain: 68, needsCasing: 69, needsBoth: 70, doneMain: 71, doneBoth: 72 });
/** Entries of the monument text group 178 used by the pyramid phases (native MonumentText* enum). */
const TEXT = Object.freeze({
  finishingOutside: 1, taskIs: 2, clearingSite: 3, roof: 11, noWorkCamp: 13, noStonemasons: 14, noBricklayers: 15,
  noCarpenters: 16, noPeasants: 17, stonemasonsNotComing: 18, bricklayersNotComing: 19, carpentersNotComing: 20,
  waitingForCarpenter: 21, needsStone: 22, needsLimestone: 23, needsSandstone: 24, needsGranite: 25, needsMarble: 26,
  needsBricks: 27, stagingAreaBlocked: 52, courseNone: 62, courseOne: 63, courses: 64, courseNeedsMain: 65,
  courseNeedsCasing: 66, courseNeedsBoth: 67,
});
/** Pyramid phases of the progress report (native report phase 1 site, 2 blocks, 3 finishing). */
const PHASE = Object.freeze({ site: 1, blocks: 2, finishing: 3 });
/** Site levels of the pyramid site text (native PyramidFirstSiteLevel, PyramidLastEarlySiteLevel, PyramidLastSiteLevel). */
const SITE_LEVEL = Object.freeze({ firstClearing: 2, lastEarlyClearing: 5, lastRise: 11 });
/** Pyramid style of the mastaba and the line between the early site levels and the mastaba grooves. */
const MASTABA_STYLE = 5;
const MASTABA_LAST_GROOVE_LEVEL = 10;
/** Line height of the pyramid page text (native MonumentLineHeight) and its first text line (native MonumentTextY). */
const LINE_HEIGHT = 24;
/** Material and guild rule of each pyramid style (native pyramidStyleRules: help, main, casing, stonemasons, bricklayers). */
const STYLE_RULES = Object.freeze({
  0: Object.freeze({ help: 38, main: ResourceId.PlainStone, casing: ResourceId.Limestone, stonemasons: false, bricklayers: true }),
  1: Object.freeze({ help: 54, main: ResourceId.PlainStone, casing: ResourceId.Limestone, stonemasons: true, bricklayers: false }),
  2: Object.freeze({ help: 55, main: ResourceId.Bricks, casing: ResourceId.Limestone, stonemasons: true, bricklayers: true }),
  3: Object.freeze({ help: 375, main: ResourceId.PlainStone, casing: -1, stonemasons: false, bricklayers: false }),
  4: Object.freeze({ help: 38, main: ResourceId.PlainStone, casing: ResourceId.Limestone, stonemasons: true, bricklayers: false }),
  5: Object.freeze({ help: 371, main: ResourceId.Bricks, casing: -1, stonemasons: false, bricklayers: true }),
});
/** Stock text of each material the pyramid still needs (native MonumentMaterialShortageText, not stockpiled). */
const NEEDS_TEXT = Object.freeze(new Map([
  [ResourceId.PlainStone, TEXT.needsStone], [ResourceId.Limestone, TEXT.needsLimestone],
  [ResourceId.Sandstone, TEXT.needsSandstone], [ResourceId.Granite, TEXT.needsGranite],
  [ResourceId.Marble, TEXT.needsMarble], [ResourceId.Bricks, TEXT.needsBricks],
]));

/** Text group of each gatehouse type (mud 90, brick 167, clay 168). */
const GATEHOUSES = Object.freeze(new Map([
  [BuildingType.MudGatehouse, 90], [BuildingType.MudGatehouseUp, 90],
  [BuildingType.BrickGatehouse, 167], [BuildingType.BrickGatehouseUp, 167],
  [BuildingType.Gatehouse, 168], [BuildingType.GatehouseUp, 168],
]));

/** Tower groups and the state line top (mud and brick 56, clay 50 with its description at 220). */
const TOWERS = Object.freeze(new Map([
  [BuildingType.MudTower, { group: 91, stateY: 56 }],
  [BuildingType.BrickTower, { group: 169, stateY: 56 }],
  [BuildingType.Tower, { group: 170, stateY: 50, description: true }],
]));

/** Forts of the military buildings. */
const FORTS = Object.freeze(new Set([
  BuildingType.Fort, BuildingType.FortArchers, BuildingType.FortInfantry, BuildingType.FortGround,
  BuildingType.FortCharioteers,
]));

/**
 * Text described monument: title and the description at the bottom (Described).
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} help help id
 * @param {number} group text group
 * @returns {object[]} nodes
 */
function described(context, view, help, group) {
  view.helpId = help;
  return [
    ...frameTitle(context, view.heightBlocks, group, 0),
    multiline(32, view.heightBlocks * BLOCK - DESCRIPTION_BOTTOM, (WIDTH_BLOCKS - 4) * BLOCK,
      [gameText(context, group, DESCRIPTION_ENTRY)]),
  ];
}

/**
 * Mausoleum text: monument text group 178 (MonumentDrawText), title 12, help 368 (MonumentStartMonumentPanel), the text
 * position (MonumentTextX, MonumentTextY) and the entries of the native MonumentText enum that the mausoleum reads.
 */
const MAUSOLEUM = Object.freeze({
  group: 178, title: 12, help: 368, textX: 32, textY: 56,
  peasantsOnFloodplain: 51, begin: 58, working: 59, complete: 60, percentComplete: 61, remainderNeedsMain: 68, doneMain: 71,
  needsCarpenter: 97, sandstoneStockpiled: 100,
});
/** Sandstone a mausoleum mason works with: blocks per mason and loads per block (SandstoneBlocksPerMason, SandstoneLoadsPerBlock). */
const SANDSTONE_BLOCKS_PER_MASON = 5;
const SANDSTONE_LOADS_PER_BLOCK = 80;

/**
 * Tells whether a material cannot be had (native MonumentResourceUnavailable): the stored amount is below the amount, or
 * a positive amount is asked while the resource is stockpiled.
 * @param {Object} state city state with city.resourcesStored and city.resourceStockpiled
 * @param {number} resource ResourceId value
 * @param {number} amount required amount
 * @returns {boolean} true when the material is unavailable
 */
function resourceUnavailable(state, resource, amount) {
  const stored = state?.city?.resourcesStored?.[resource] ?? 0;
  const stockpiled = state?.city?.resourceStockpiled?.[resource] ?? 0;
  return !(amount <= stored && (amount < 1 || stockpiled === 0));
}

/**
 * Mausoleum progress report of the info panel (native MausoleumProgress output, InfoMausoleumReport): the phase, part
 * counts, the walker counts, the material and the carpenter steps left.
 * @param {Object} state city state with buildings and walkers
 * @param {number} root record id of part 0
 * @returns {{status: number, unfinishedParts: number, stonemasons: number, stonemasonsWaiting: number, laborers: number,
 *   material: number, percent: number, blocksLeft: number}} the report
 */
export function mausoleumInfoReport(state, root) {
  const counts = mausoleumWorkerCounts(state, root);
  const progress = mausoleumProgress(state.buildings, root);
  return {
    status: progress.phase, unfinishedParts: progress.empty, stonemasons: counts.stonemasons,
    stonemasonsWaiting: counts.stonemasonsWaiting, laborers: counts.laborers, material: progress.cost,
    percent: progress.percent, blocksLeft: progress.remaining,
  };
}

/**
 * Status line entry of the mausoleum page (native InfoMonumentsDrawMausoleum with MonumentMausoleumStoneText,
 * MonumentMausoleumBuildingText and MonumentNoPeasantsText). sandstoneOk keeps the value of the native
 * MonumentSandstoneAvailable, which is the result of MonumentResourceUnavailable.
 * @param {Object} state city state
 * @param {ReturnType<typeof mausoleumInfoReport>} report the progress report
 * @returns {number} the text entry, -1 when no line is drawn
 */
export function mausoleumStatusEntry(state, report) {
  const sandstoneOk = resourceUnavailable(state, ResourceId.Sandstone,
    (report.stonemasonsWaiting * SANDSTONE_BLOCKS_PER_MASON + SANDSTONE_BLOCKS_PER_MASON) * SANDSTONE_LOADS_PER_BLOCK);
  const built = (type) => builtCount(state, type) !== 0;
  const flood = state?.flood?.state;
  const noPeasants = flood === FloodState.Imminent || flood === FloodState.Rising || flood === FloodState.Crest
    ? MAUSOLEUM.peasantsOnFloodplain : TEXT.noPeasants;
  if (report.status === 1) {
    if (!built(Type.WorkCamp)) return TEXT.noWorkCamp;
    return isWorking(state, Type.WorkCamp) || report.laborers !== 0 ? MAUSOLEUM.begin : noPeasants;
  }
  if (report.status === 2) {
    if (!built(Type.WorkCamp)) return TEXT.noWorkCamp;
    if (!built(Type.StonemasonsGuild)) return TEXT.noStonemasons;
    if (report.stonemasons === report.stonemasonsWaiting && !sandstoneOk) return TEXT.needsSandstone;
    if (report.stonemasons === 0) return TEXT.stonemasonsNotComing;
    if (report.stonemasonsWaiting === 0 || !sandstoneOk || report.material === 0) return MAUSOLEUM.working;
    return (state?.city?.resourceStockpiled?.[ResourceId.Sandstone] ?? 0) === 0 ? TEXT.needsSandstone : MAUSOLEUM.sandstoneStockpiled;
  }
  if (report.status === 3) {
    if (report.percent >= 100) return MAUSOLEUM.complete;
    if (report.material === 0) {
      if (report.unfinishedParts === 0) return MAUSOLEUM.working;
      if (!built(Type.WorkCamp)) return TEXT.noWorkCamp;
      return report.laborers === 0 ? TEXT.noPeasants : MAUSOLEUM.working;
    }
    if (!built(Type.WorkCamp)) return TEXT.noWorkCamp;
    if (!built(Type.StonemasonsGuild)) return TEXT.noStonemasons;
    if (report.blocksLeft !== 0) return MAUSOLEUM.needsCarpenter;
    if (report.stonemasons === report.stonemasonsWaiting && !sandstoneOk) return TEXT.needsSandstone;
    if (report.stonemasons === 0) return TEXT.stonemasonsNotComing;
    return report.stonemasonsWaiting !== 0 && sandstoneOk ? TEXT.needsSandstone : MAUSOLEUM.working;
  }
  return -1;
}

/** Line advance of the black wrapped text (BitmapTextDrawWrappedNative: 5 plus the font baseline 11). */
const WRAPPED_LINE = 16;
/** Status text width per window block (MonumentTextWidthPerBlock) and the requirement width margin (MonumentTextWidth). */
const STATUS_WIDTH_PER_BLOCK = 15;
const REQUIREMENT_MARGIN = 16;
/** Text resource of the mausoleum material (InfoMonumentsDrawMausoleum sets the first resource to sandstone). */
const MAUSOLEUM_MATERIAL_TOTAL = 25600;

/**
 * Height a wrapped black text takes (the shared text height of the native wrapped draws): 16 pixels a line.
 * @param {object} context game context with the fonts
 * @param {string} text the text
 * @param {number} width wrap width in pixels
 * @returns {Promise<number>} the height in pixels
 */
async function wrappedHeight(context, text, width) {
  const words = splitWords(text.trim());
  if (words.length === 0 || !context.fonts?.lineStarts) return WRAPPED_LINE;
  const starts = await context.fonts.lineStarts(words, GameFont.Black, width);
  return (starts.size + 1) * WRAPPED_LINE;
}

/**
 * Mausoleum page (InfoMonumentsDrawMausoleum): the status line of the build at the monument text position, then the
 * requirement lines (MonumentDrawRequirementsOrDone): the percent and the remaining sandstone, or the done line, with
 * their tokens expanded (monumentTokens.js). Each line starts below the height the previous one took.
 * @param {object} context game context
 * @param {object} view window view with state and buildingId
 * @returns {Promise<object[]>} nodes
 */
async function mausoleumPage(context, view) {
  const state = view.state ?? {};
  const buildings = state.buildings ?? [];
  const root = view.buildingId - (buildings[view.buildingId]?.subtype ?? 0);
  view.helpId = MAUSOLEUM.help;
  const nodes = frameTitle(context, view.heightBlocks, MAUSOLEUM.group, MAUSOLEUM.title);
  const report = mausoleumInfoReport(state, root);
  const entry = mausoleumStatusEntry(state, report);
  if (entry < 0) return nodes;
  let y = MAUSOLEUM.textY;
  const statusText = gameText(context, MAUSOLEUM.group, entry);
  const statusWidth = WIDTH_BLOCKS * STATUS_WIDTH_PER_BLOCK;
  nodes.push(multiline(MAUSOLEUM.textX, y, statusWidth, [statusText]));
  y += await wrappedHeight(context, statusText, statusWidth);
  const values = monumentTokenValues(context, state, {
    buildingId: view.buildingId, buildingType: BuildingType.Mausoleum,
    resources: { first: ResourceId.Sandstone, second: 0 },
    mausoleum: { material: report.material, percent: report.percent, materialTotal: MAUSOLEUM_MATERIAL_TOTAL },
  });
  const width = WIDTH_BLOCKS * BLOCK - REQUIREMENT_MARGIN;
  const lines = report.percent < 100
    ? [MAUSOLEUM.percentComplete, ...(report.material !== 0 ? [MAUSOLEUM.remainderNeedsMain] : [])]
    : [MAUSOLEUM.doneMain];
  for (const line of lines) {
    const text = expandMonumentText(context, line, values);
    nodes.push(multiline(MAUSOLEUM.textX, y, width, [text]));
    y += await wrappedHeight(context, text, width);
  }
  return nodes;
}

/**
 * Tower page (DrawTowerText): the state line, the description for the clay tower and the workers block for the
 * mud and brick towers.
 * @param {object} context game context
 * @param {object} view window view
 * @param {{group:number, stateY:number, description?:boolean}} tower tower spec
 * @returns {Promise<object[]>} nodes
 */
async function towerPage(context, view, tower) {
  view.helpId = 85;
  const nodes = frameTitle(context, view.heightBlocks, tower.group, 0);
  if (!hasRoad(view.building)) nodes.push(noRoadNode(context, tower.stateY));
  else {
    const entry = (view.building.numWorkers ?? 0) < 1 ? NO_WORKERS_ENTRY : (view.building.walkerId ?? 0) < 1 ? NO_SENTRY_ENTRY : WORKING_ENTRY;
    nodes.push(multiline(32, tower.stateY, (WIDTH_BLOCKS - 4) * BLOCK, [gameText(context, tower.group, entry)]));
  }
  if (tower.description) {
    nodes.push(multiline(32, TOWER_DESCRIPTION_Y, (WIDTH_BLOCKS - 4) * BLOCK, [gameText(context, tower.group, DESCRIPTION_ENTRY)]));
  }
  nodes.push(...await workersNodes(context, view));
  return nodes;
}

/**
 * Remainder entry of a pyramid report (native MonumentPyramidRemainderText).
 * @param {{percent: number, mainRemaining: number, casingRemaining: number, casingTotal: number}} report pyramid report
 * @returns {number} the text entry, -1 when nothing remains to show
 */
export function pyramidRemainderEntry(report) {
  if (report.percent >= 100) return report.casingTotal !== 0 ? REMAINDER.doneBoth : REMAINDER.doneMain;
  if (report.mainRemaining !== 0) return report.casingRemaining !== 0 ? REMAINDER.needsBoth : REMAINDER.needsMain;
  return report.casingRemaining !== 0 ? REMAINDER.needsCasing : -1;
}

/**
 * Counts the buildings of a type that belong to the current city and are in use (native MonumentBuilt, the total count).
 * @param {Object} state city state with buildings and currentCity
 * @param {number} type BuildingType value
 * @returns {number} the number of buildings of that type
 */
function builtCount(state, type) {
  let count = 0;
  for (const b of state?.buildings ?? []) {
    if (b && b.buildingType === type && b.state === BuildingState.InUse && b.player === state.currentCity) count += 1;
  }
  return count;
}

/**
 * Tells whether a building type is staffed in the city (native MonumentWorking, the active count).
 * @param {Object} state city state with activeBuildings
 * @param {number} type BuildingType value
 * @returns {boolean} true when at least one building of that type is active
 */
function isWorking(state, type) {
  return (state?.activeBuildings?.[type] ?? 0) > 0;
}

/**
 * Site text of a pyramid in its clearing and rise phase (native MonumentPyramidSiteText).
 * @param {Object} state city state
 * @param {{laborers: number, prepMinStage: number, prepMaxStage: number}} report pyramid report
 * @param {number} style PyramidStyle value
 * @returns {number} the text entry of the site line
 */
function siteText(state, report, style) {
  if (builtCount(state, Type.WorkCamp) === 0) return TEXT.noWorkCamp;
  if (!isWorking(state, Type.WorkCamp) && report.laborers === 0) return TEXT.noPeasants;
  let level = report.prepMaxStage;
  if (level === report.prepMinStage) level += 1;
  if (style === MASTABA_STYLE && level > SITE_LEVEL.lastEarlyClearing && level <= MASTABA_LAST_GROOVE_LEVEL) {
    level = SITE_LEVEL.lastEarlyClearing;
  }
  if (level >= SITE_LEVEL.firstClearing && level <= SITE_LEVEL.lastEarlyClearing) {
    return TEXT.clearingSite + (style === MASTABA_STYLE ? 1 : 0);
  }
  if (level > SITE_LEVEL.lastEarlyClearing && level <= SITE_LEVEL.lastRise) return level - 1;
  return TEXT.roof;
}

/**
 * Blocks text of a pyramid in its block phase (native MonumentPyramidBlocksText). Guild service and the ramp work are
 * taken as served; the material line is the first missing material of the main and then the casing.
 * @param {Object} state city state with buildings and stock
 * @param {Object} report pyramid report
 * @param {{main: number, casing: number, stonemasons: boolean, bricklayers: boolean}} rule pyramid style rule
 * @returns {{text: number, y: number}|null} the entry and its line offset, or null when no line is shown
 */
function blocksText(state, report, rule) {
  const masonsTested = !rule.bricklayers || rule.stonemasons;
  if (builtCount(state, Type.WorkCamp) === 0) return { text: TEXT.noWorkCamp, y: 0 };
  if (builtCount(state, Type.StonemasonsGuild) === 0 && masonsTested) return { text: TEXT.noStonemasons, y: 0 };
  if (builtCount(state, Type.BricklayersGuild) === 0 && rule.bricklayers) return { text: TEXT.noBricklayers, y: 0 };
  const canBuild = !materialShort(state, rule.main, report.materialMain);
  if (report.blockWorkers === report.waiting && !canBuild) return { text: TEXT.noPeasants, y: 0 };
  const masonsWanted = (!rule.bricklayers && report.frontierMain !== 0) || (rule.stonemasons && report.frontierCasing !== 0);
  if (report.stonemasons === 0 && masonsWanted) return { text: TEXT.stonemasonsNotComing, y: 0 };
  if (report.bricklayers === 0 && rule.bricklayers && report.frontierMain !== 0) return { text: TEXT.bricklayersNotComing, y: 0 };
  if (report.waiting === 0) return null;
  const mainShort = materialShort(state, rule.main, report.materialMain);
  if (mainShort) return { text: NEEDS_TEXT.get(rule.main) ?? null, y: 0 };
  if (rule.casing !== -1 && materialShort(state, rule.casing, report.materialCasing)) {
    return { text: NEEDS_TEXT.get(rule.casing) ?? null, y: LINE_HEIGHT };
  }
  return null;
}

/**
 * Tells whether the storage yards hold less of a material than a pyramid needs (native ResourceUnavailable).
 * @param {Object} state city state with buildings
 * @param {number} resource ResourceId value
 * @param {number} amount units the pyramid needs now
 * @returns {boolean} true when the yards cannot cover the amount
 */
function materialShort(state, resource, amount) {
  return amount > 0 && yardStockOf(state, resource) < amount;
}

/**
 * Finishing text of a pyramid in its finishing phase (native MonumentPyramidFinishingText): a stonemason line when one
 * is missing, otherwise the outside work label with the phase percent.
 * @param {Object} state city state
 * @param {{stonemasons: number, phasePercent: number}} report pyramid report
 * @param {{stonemasons: boolean, bricklayers: boolean}} rule pyramid style rule
 * @returns {{text: number|null, phaseLine: boolean}} the entry of the warning line, and whether the phase line shows
 */
function finishingText(state, report, rule) {
  if (builtCount(state, Type.StonemasonsGuild) === 0 && (!rule.bricklayers || rule.stonemasons)) {
    return { text: TEXT.noStonemasons, phaseLine: false };
  }
  if (report.stonemasons === 0) return { text: TEXT.stonemasonsNotComing, phaseLine: false };
  return { text: null, phaseLine: true };
}

/**
 * Text lines of the pyramid info page below the title (native InfoMonumentsDrawPyramid): the phase line (site, blocks or
 * finishing, or the staging area when the road is missing), the percent line, the course line of the frontier and the
 * remainder line. Guild service and the ramp work are taken as served (see blocksText).
 * @param {Object} state city state with buildings, stock and pyramid style
 * @param {number} buildingId id of the pyramid root
 * @param {boolean} hasRoadAccess whether the pyramid has a road to its staging area
 * @returns {{help: number, lines: Array<{y: number, entries: number[], percent: number | null}>, report: Object, rule: Object}}
 *   the help id, the lines (their tokens are expanded by the page), the report and the style rule
 */
export function pyramidPageLines(state, buildingId, hasRoadAccess) {
  const report = pyramidBuildProgressReport(state, buildingId);
  const style = state?.pyramidStyle ?? 0;
  const rule = STYLE_RULES[style] ?? STYLE_RULES[0];
  const lines = [];
  let y = PYRAMID_TEXT_TOP;
  if (!hasRoadAccess && report.percent < 100) {
    lines.push({ y: y + LINE_HEIGHT, entries: [TEXT.stagingAreaBlocked], percent: null });
    y += LINE_HEIGHT;
  } else if (report.phase === PHASE.site) {
    lines.push({ y, entries: [siteText(state, report, style)], percent: null });
  } else if (report.phase === PHASE.blocks) {
    const line = blocksText(state, report, rule);
    if (line?.text) lines.push({ y: y + line.y, entries: [line.text], percent: null });
  } else if (report.phase === PHASE.finishing) {
    const line = finishingText(state, report, rule);
    if (line.text) lines.push({ y, entries: [line.text], percent: null });
    else {
      lines.push({ y, entries: [TEXT.finishingOutside], percent: null });
      lines.push({ y: y + LINE_HEIGHT, entries: [TEXT.taskIs], percent: report.phasePercent });
    }
  }
  y += LINE_HEIGHT;
  if (report.percent < 100) {
    lines.push({ y: y + LINE_HEIGHT, entries: [PYRAMID_PERCENT_ENTRY], percent: null });
    y += LINE_HEIGHT;
  }
  if (report.frontierMain !== 0 || report.frontierCasing !== 0) {
    const courses = report.height === 0 ? TEXT.courseNone : report.height === 1 ? TEXT.courseOne : TEXT.courses;
    const needs = report.frontierMain !== 0
      ? (report.frontierCasing !== 0 ? TEXT.courseNeedsBoth : TEXT.courseNeedsMain)
      : TEXT.courseNeedsCasing;
    lines.push({ y: y + LINE_HEIGHT, entries: [courses, needs], percent: null });
    y += LINE_HEIGHT;
  }
  const remainder = pyramidRemainderEntry(report);
  if (remainder >= 0) lines.push({ y: PYRAMID_REMAINDER_TOP, entries: [remainder], percent: null });
  return { help: rule.help, lines, report, rule };
}

/**
 * Pyramid info page (BuildingInfoMonumentsLive.c InfoMonumentsDrawPyramid): the foreman title and the lines of
 * pyramidPageLines.
 * @param {object} context game context
 * @param {object} view window view (state, buildingId, heightBlocks, building)
 * @returns {object[]} nodes
 */
function pyramidPage(context, view) {
  const { help, lines, report, rule } = pyramidPageLines(view.state, view.buildingId, hasRoad(view.building));
  view.helpId = help;
  // Native InfoMonumentsDrawPyramid sets the text resources to the style's main and casing materials for the tokens.
  const values = monumentTokenValues(context, view.state ?? {}, {
    buildingId: view.buildingId, buildingType: BuildingType.Pyramid,
    resources: { first: rule.main, second: rule.casing }, pyramid: report,
  });
  const width = (WIDTH_BLOCKS - 4) * BLOCK;
  const nodes = frameTitle(context, view.heightBlocks, PYRAMID_TEXT_GROUP, PYRAMID_FOREMAN_ENTRY);
  for (const line of lines) {
    const parts = line.entries.map((entry) => expandMonumentText(context, entry, values));
    if (line.percent !== null) parts.push(" ", line.percent, "%");
    nodes.push(multiline(32, line.y, width, parts));
  }
  return nodes;
}

/**
 * Monuments page entry point: dispatches on the building type like the native monuments draws.
 * @param {object} context game context
 * @param {object} view window view (type, building, heightBlocks, laborers, cityPopulation)
 * @returns {Promise<object[]>} nodes
 */
export async function monumentsPage(context, view) {
  const { type } = view;
  if (INDUSTRY_SPECS.has(type)) return renderIndustry(context, view, INDUSTRY_SPECS.get(type));
  if (type === BuildingType.Pyramid) return pyramidPage(context, view);
  if (type === BuildingType.Mausoleum) return mausoleumPage(context, view);
  if (type === BuildingType.AbuSimbel || type === BuildingType.Caesareum) return seededMonumentPage(context, view);
  if (isWharfType(type)) return wharfPage(context, view);
  if (type === BuildingType.BullfightSchool) return renderService(context, view, { help: 0, group: 78 });
  if (GATEHOUSES.has(type)) return described(context, view, GATEHOUSE_HELP, GATEHOUSES.get(type));
  if (type === BuildingType.Roadblock) return described(context, view, ROADBLOCK_HELP, ROADBLOCK_GROUP);
  if (TOWERS.has(type)) return towerPage(context, view, TOWERS.get(type));
  if (FORTS.has(type)) return fortPage(context, view);
  return [];
}
