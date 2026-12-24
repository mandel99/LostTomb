/**
 * Monuments info page (BuildingInfoMonumentsLive.c): the monument-era industries and services reuse the industry
 * and service renderers; the gatehouses, towers, roadblock and forts have their own text here.
 */
import { BuildingType } from "../../../sim/buildMenu.js";
import {
  BLOCK, WIDTH_BLOCKS, frameTitle, hasRoad, noRoadNode, workersNodes, multiline, gameText, text,
} from "../buildingInfoPage.js";
import { INDUSTRY_SPECS, renderIndustry } from "./industryPage.js";
import { renderService } from "./servicePage.js";
import { fortPage } from "./fortPage.js";
import { isWharfType, wharfPage } from "./wharfPage.js";
import { pyramidBuildProgressReport } from "../../../sim/pyramidProgress.js";
import { ResourceId, BuildingType as Type } from "../../../sim/buildMenu.js";
import { BuildingState, WalkerState } from "../../../sim/cityState.js";
import { followLink } from "../../../sim/fire.js";
import { monumentDefinitionResources } from "../../../sim/monumentDemand.js";
import { pyramidAvailableWorkerSlot } from "../../../sim/pyramidCrew.js";
import { PyramidStyle } from "../../../sim/pyramidPlacement.js";
import { PYRAMID_WORK_DESCRIPTORS, PYRAMID_WORK_DESCRIPTOR_COUNTS, PyramidWorkDescriptorStride } from "../../../sim/pyramidWorkDescriptors.js";
import { mausoleumProgress } from "../../../sim/mausoleumProgress.js";
import { mausoleumWorkerCounts } from "../../../sim/mausoleumWorkers.js";
import { FloodState } from "../../../sim/flood.js";
import { expandMonumentText, monumentTokenValues } from "../monumentTokens.js";
import { GameFont, splitWords, wordGaps } from "../../gameFont.js";
import { SeededWalkerType, seededProgressPercent } from "../../../sim/seededMonumentWork.js";
import { obeliskBindings, obeliskPartNumber } from "../../../sim/obeliskWork.js";
import { sphinxWorkPercentages } from "../../../sim/sphinxWork.js";
import { penLine, runText } from "../../advisors/advisorPage.js";
import { sunTempleProgress } from "../../../sim/sunTempleProgress.js";
import { CHAMBER_COUNTS, royalTombClass, tombIsIdle } from "../../../sim/royalTombImages.js";
import { libraryPercent, lighthousePercent, royalTombPercent } from "../../../sim/monumentCompletion.js";
import { caesareumWorkerActive, libraryWorkerActive, lighthouseWorkerActive, monumentHasFreeSpot } from "../../../sim/monumentMaterialChecks.js";
import { TombWorkerType, royalTombWorkerActive } from "../../../sim/royalTombWorkers.js";
import { monumentResourcesComplete } from "../../../sim/missionEnd.js";
import { updateKingdomAccess } from "../../../sim/kingdomAccess.js";
import { SunTempleFlag, sunTempleHasFreeSpot, sunTempleWorkerCounts } from "../../../sim/sunTempleWorkers.js";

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
/** Remainder entries of the pyramid page (MonumentPyramidRemainderText). */
const REMAINDER = Object.freeze({ needsMain: 68, needsCasing: 69, needsBoth: 70, doneMain: 71, doneBoth: 72 });
/** Entries of the monument text group 178 used by the pyramid phases (native MonumentText* enum). */
const TEXT = Object.freeze({
  finishingOutside: 1, taskIs: 2, clearingSite: 3, roof: 11, noWorkCamp: 13, noStonemasons: 14, noBricklayers: 15,
  noCarpenters: 16, noPeasants: 17, stonemasonsNotComing: 18, bricklayersNotComing: 19, carpentersNotComing: 20,
  waitingForCarpenter: 21, needsStone: 22, needsLimestone: 23, needsSandstone: 24, needsGranite: 25, needsMarble: 26,
  needsBricks: 27, needsCopper: 29, stagingAreaBlocked: 52, courseNone: 62, courseOne: 63, courses: 64, courseNeedsMain: 65,
  courseNeedsCasing: 66, courseNeedsBoth: 67,
});
/** Pyramid phases of the progress report (native report phase 1 site, 2 blocks, 3 finishing). */
const PHASE = Object.freeze({ site: 1, blocks: 2, finishing: 3 });
/** Site levels of the pyramid site text (native PyramidFirstSiteLevel, PyramidLastEarlySiteLevel, PyramidLastSiteLevel). */
const SITE_LEVEL = Object.freeze({ firstClearing: 2, lastEarlyClearing: 5, lastRise: 11 });
/** Pyramid style of the mastaba and the line between the early site levels and the mastaba grooves. */
const MASTABA_STYLE = 5;
const MASTABA_LAST_GROOVE_LEVEL = 10;
/** Line height of the pyramid page text (native MonumentLineHeight). */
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
/** Stockpiled line of each material (native MonumentText*Stockpiled 98 to 104). */
const STOCKPILED_TEXT = Object.freeze(new Map([
  [ResourceId.PlainStone, 98], [ResourceId.Limestone, 99], [ResourceId.Sandstone, 100], [ResourceId.Marble, 101],
  [ResourceId.Granite, 102], [ResourceId.Bricks, 103], [ResourceId.Copper, 104],
]));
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
  const progress = mausoleumProgress(state.buildings, root, state);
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
  const noPeasants = noPeasantsText(state);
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
  const starts = await context.fonts.lineStarts(words, GameFont.Black, width, wordGaps(text.trim()));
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
  nodes.push(...await requirementLines(context, y, values, report.percent, report.material));
  return nodes;
}

/**
 * The requirement lines below a monument status (native MonumentDrawRequirementsOrDone): the percent line and, while
 * material is missing, the remainder line; or the done line at 100 percent. Each line starts below the last one.
 * @param {object} context game context
 * @param {number} y native text y of the first line
 * @param {Map<string, string>} values the token values
 * @param {number} percent the percent complete
 * @param {number} material the material still needed
 * @returns {Promise<object[]>} nodes
 */
async function requirementLines(context, y, values, percent, material) {
  const nodes = [];
  const width = WIDTH_BLOCKS * BLOCK - REQUIREMENT_MARGIN;
  const lines = percent < 100
    ? [MAUSOLEUM.percentComplete, ...(material !== 0 ? [MAUSOLEUM.remainderNeedsMain] : [])]
    : [MAUSOLEUM.doneMain];
  for (const line of lines) {
    const text = expandMonumentText(context, line, values);
    nodes.push(multiline(MAUSOLEUM.textX, y, width, [text]));
    y += await wrappedHeight(context, text, width);
  }
  return nodes;
}

/** Sun temple page texts and help (native MonumentTextSunTemple* and help 69). */
const SUN_TEMPLE = Object.freeze({ help: 69, begin: 53, scaffolding: 54, obelisk: 55, vestibule: 56, complete: 57 });
/** Material total of the sun temple report (native report cell 13). */
const SUN_TEMPLE_MATERIAL_TOTAL = 38000;

/**
 * Report of the sun temple page (native SunTempleProgress cells 0 to 12 for the window building).
 * @param {Object} state city state
 * @param {number} buildingId window building id
 * @returns {Object} the progress fields of sunTempleProgress with the worker counts
 */
export function sunTempleInfoReport(state, buildingId) {
  const counts = sunTempleWorkerCounts(state, buildingId);
  return { ...sunTempleProgress(state.buildings, buildingId, state), ...counts };
}

/**
 * Status entry of the sun temple page (native InfoMonumentsDrawSunTemple with MonumentSunTempleStoneText and
 * MonumentSunTempleTempleText); the flags and the spot stage are those of the window building.
 * @param {Object} state city state
 * @param {number} buildingId window building id
 * @param {ReturnType<typeof sunTempleInfoReport>} report the page report
 * @returns {number} the text entry, -1 when the page draws nothing
 */
export function sunTempleStatusEntry(state, buildingId, report) {
  const record = state.buildings[buildingId];
  const built = (type) => builtCount(state, type) !== 0;
  const noPeasants = noPeasantsText(state);
  const flags = record.complexProgressFlags ?? 0;
  const sandstoneOk = resourceUnavailable(state, ResourceId.Sandstone,
    (report.stonemasonsWaiting * SANDSTONE_BLOCKS_PER_MASON + SANDSTONE_BLOCKS_PER_MASON) * SANDSTONE_LOADS_PER_BLOCK);
  const { carpenter, stoneMason } = SeededWalkerType;
  switch (report.phase) {
    case 1:
      if (!built(Type.WorkCamp)) return TEXT.noWorkCamp;
      return !isWorking(state, Type.WorkCamp) && report.laborers === 0 ? noPeasants : SUN_TEMPLE.begin;
    case 2:
      if (!built(Type.CarpentersGuild)) return TEXT.noCarpenters;
      return !isWorking(state, Type.CarpentersGuild) && report.carpenters === 0 ? TEXT.carpentersNotComing : SUN_TEMPLE.scaffolding;
    case 3: {
      const stage = record.monumentStage ?? 0;
      if (sunTempleHasFreeSpot(state, stoneMason, stage)) {
        if (!built(Type.StonemasonsGuild)) return TEXT.noStonemasons;
        return !isWorking(state, Type.StonemasonsGuild) && report.stonemasons === 0 ? TEXT.stonemasonsNotComing : SUN_TEMPLE.obelisk;
      }
      if (!sunTempleHasFreeSpot(state, carpenter, stage)) return SUN_TEMPLE.obelisk;
      if (!built(Type.CarpentersGuild)) return TEXT.noCarpenters;
      return !isWorking(state, Type.CarpentersGuild) && report.carpenters === 0 ? TEXT.carpentersNotComing : SUN_TEMPLE.obelisk;
    }
    case 4:
      if (report.percent >= 100) return SUN_TEMPLE.complete;
      if (!built(Type.WorkCamp)) return TEXT.noWorkCamp;
      if (!built(Type.StonemasonsGuild)) return TEXT.noStonemasons;
      if (!isWorking(state, Type.WorkCamp) && report.laborers === 0 && !(flags & SunTempleFlag.columnsDone)) return TEXT.noPeasants;
      if (report.stonemasons === report.stonemasonsWaiting && !sandstoneOk) return TEXT.needsSandstone;
      if (report.stonemasons === 0 && (!(flags & SunTempleFlag.cornerstonesDone) || !(flags & SunTempleFlag.wallsDone))) {
        return TEXT.stonemasonsNotComing;
      }
      if (report.stonemasonsWaiting === 0 || !sandstoneOk || report.cost === 0) return SUN_TEMPLE.vestibule;
      return (state?.city?.resourceStockpiled?.[ResourceId.Sandstone] ?? 0) !== 0 ? MAUSOLEUM.sandstoneStockpiled : TEXT.needsSandstone;
    default:
      return -1;
  }
}

/**
 * Sun temple page (native InfoMonumentsDrawSunTemple): the status line, then the requirement lines with sandstone as
 * the main material.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function sunTemplePage(context, view) {
  const state = view.state ?? {};
  view.helpId = SUN_TEMPLE.help;
  const nodes = frameTitle(context, view.heightBlocks, MAUSOLEUM.group, MAUSOLEUM.title);
  if (!state.buildings?.[view.buildingId]) return nodes;
  const report = sunTempleInfoReport(state, view.buildingId);
  const entry = sunTempleStatusEntry(state, view.buildingId, report);
  if (entry < 0) return nodes;
  const status = gameText(context, MAUSOLEUM.group, entry);
  const statusWidth = WIDTH_BLOCKS * STATUS_WIDTH_PER_BLOCK;
  nodes.push(multiline(MAUSOLEUM.textX, MAUSOLEUM.textY, statusWidth, [status]));
  const y = MAUSOLEUM.textY + await wrappedHeight(context, status, statusWidth);
  const values = monumentTokenValues(context, state, {
    buildingId: view.buildingId, buildingType: BuildingType.SunTemple, resources: { first: ResourceId.Sandstone, second: 0 },
    sunTemple: { material: report.cost, percent: report.percent, materialTotal: SUN_TEMPLE_MATERIAL_TOTAL },
  });
  nodes.push(...await requirementLines(context, y, values, report.percent, report.cost));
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
 * The "no peasants" line (native MonumentNoPeasantsText): the peasants work on the floodplain while the flood nears,
 * rises or stands.
 * @param {Object} state city state with flood
 * @returns {number} the text entry
 */
function noPeasantsText(state) {
  const flood = state?.flood?.state;
  return flood === FloodState.Imminent || flood === FloodState.Rising || flood === FloodState.Crest
    ? MAUSOLEUM.peasantsOnFloodplain : TEXT.noPeasants;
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
  if (!isWorking(state, Type.WorkCamp) && report.laborers === 0) return noPeasantsText(state);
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

/** Resources each guild works on (native InfoMonumentsGuildServes). */
const GUILD_RESOURCES = Object.freeze(new Map([
  [Type.CarpentersGuild, [ResourceId.Wood]],
  [Type.BricklayersGuild, [ResourceId.Bricks]],
  [Type.StonemasonsGuild, [ResourceId.PlainStone, ResourceId.Limestone, ResourceId.Granite, ResourceId.Sandstone, ResourceId.Lamps]],
]));

/**
 * Tells whether a guild works on a monument definition (native InfoMonumentsGuildServes): the definition uses one of
 * the guild's resources.
 * @param {number} guild BuildingType of the guild
 * @param {number} definition monument definition index
 * @returns {boolean} true when the guild is needed
 */
function guildServes(guild, definition) {
  const used = monumentDefinitionResources(definition);
  return GUILD_RESOURCES.get(guild).some((resource) => used.includes(resource));
}

/**
 * Definition of the scenario monument a building belongs to (native MonumentMonumentDefOfInfoBuilding).
 * @param {Object} state city state with city.monumentBuildingIds and goalDefinitionIds
 * @param {number} main first part of the monument
 * @returns {number} the definition index, 0 when the building fills no goal
 */
function infoDefinition(state, main) {
  const slot = Array.from(state.city?.monumentBuildingIds ?? []).indexOf(main);
  return slot < 0 ? 0 : state.goalDefinitionIds?.[slot] ?? 0;
}

/**
 * Tells whether a pyramid still needs a material (native InfoMonumentsNeedsResource, pyramid branch).
 * @param {number} style PyramidStyle value
 * @param {{mainRemaining: number, casingRemaining: number}} report pyramid report
 * @param {number} resource ResourceId value
 * @returns {boolean} true when blocks of the material remain
 */
function pyramidNeedsResource(style, report, resource) {
  const any = report.mainRemaining > 0 || report.casingRemaining > 0;
  switch (style) {
    case PyramidStyle.bent:
    case PyramidStyle.pyramid:
      return resource === ResourceId.Limestone ? report.casingRemaining > 0 : resource === ResourceId.PlainStone && report.mainRemaining > 0;
    case PyramidStyle.mudbrick:
      return resource === ResourceId.Limestone ? report.casingRemaining > 0 : resource === ResourceId.Bricks && report.mainRemaining > 0;
    case PyramidStyle.stepped: return resource === ResourceId.PlainStone && any;
    case PyramidStyle.mastaba: return resource === ResourceId.Bricks && any;
    default: return false;
  }
}

/**
 * Tells whether a material the pyramid needs now cannot be had (native InfoMonumentsPyramidMaterialBlocked).
 * @param {Object} state city state
 * @param {Object} report pyramid report
 * @param {number} style PyramidStyle value
 * @param {number} definition monument definition index
 * @returns {boolean} true when one of the definition's stones or bricks is missing
 */
function pyramidMaterialBlocked(state, report, style, definition) {
  return monumentDefinitionResources(definition).some((resource) => resource !== 0 && resource !== ResourceId.Wood
    && pyramidNeedsResource(style, report, resource)
    && resourceUnavailable(state, resource, resource === ResourceId.Limestone ? report.materialCasing : report.materialMain));
}

/**
 * Tells whether a pyramid has ramp work for a carpenter (native InfoMonumentsHasRampWork).
 * @param {Object} state city state with buildings
 * @param {number} main first part of the pyramid
 * @param {number} style PyramidStyle value
 * @returns {boolean} true when a ramp part admits a worker
 */
function hasRampWork(state, main, style) {
  if (style === PyramidStyle.mastaba) return false;
  const variant = state.buildings[main].pyramidSizeVariant ?? 0;
  const count = PYRAMID_WORK_DESCRIPTOR_COUNTS[variant] ?? 0;
  for (let index = 0; index < count; index++) {
    const part = main + PYRAMID_WORK_DESCRIPTORS[variant * PyramidWorkDescriptorStride + index].part;
    if (state.buildings[part] && pyramidAvailableWorkerSlot(state.buildings, part, style) !== 0) return true;
  }
  return false;
}

/**
 * Blocks text of a pyramid in its block phase (native MonumentPyramidBlocksText): one guild or worker problem, or the
 * shortage lines of the main and the casing material.
 * @param {Object} state city state with buildings and stock
 * @param {number} buildingId building of the window
 * @param {Object} report pyramid report
 * @param {{main: number, casing: number, stonemasons: boolean, bricklayers: boolean}} rule pyramid style rule
 * @param {number} style PyramidStyle value
 * @returns {number[]} the text entries from top to bottom, empty when no line is shown
 */
function blocksText(state, buildingId, report, rule, style) {
  const main = followLink(state.buildings, buildingId);
  const definition = infoDefinition(state, main);
  const missing = (guild) => builtCount(state, guild) === 0;
  const serves = (guild) => guildServes(guild, definition);
  const blocked = pyramidMaterialBlocked(state, report, style, definition);
  const masonsTested = !rule.bricklayers || rule.stonemasons;
  if (missing(Type.WorkCamp)) return [TEXT.noWorkCamp];
  if (missing(Type.StonemasonsGuild) && masonsTested && serves(Type.StonemasonsGuild)) return [TEXT.noStonemasons];
  if (missing(Type.BricklayersGuild) && rule.bricklayers && serves(Type.BricklayersGuild)) return [TEXT.noBricklayers];
  if (report.blockWorkers === report.waiting && !blocked) return [TEXT.noPeasants];
  const masonsWanted = (!rule.bricklayers && report.frontierMain !== 0) || (rule.stonemasons && report.frontierCasing !== 0);
  if (report.stonemasons === 0 && masonsWanted && serves(Type.StonemasonsGuild)) return [TEXT.stonemasonsNotComing];
  if (report.bricklayers === 0 && rule.bricklayers && report.frontierMain !== 0 && serves(Type.BricklayersGuild)) {
    return [TEXT.bricklayersNotComing];
  }
  const ramps = hasRampWork(state, main, style) && serves(Type.CarpentersGuild);
  if (missing(Type.CarpentersGuild) && ramps) return [TEXT.noCarpenters];
  if (report.carpenters === 0 && ramps) return [TEXT.waitingForCarpenter];
  if (report.waiting === 0) return [];
  const short = (resource, amount) => resourceUnavailable(state, resource, amount) && pyramidNeedsResource(style, report, resource);
  const entries = [];
  if (short(rule.main, report.materialMain)) entries.push(materialShortageText(state, rule.main));
  if (rule.casing !== -1 && short(rule.casing, report.materialCasing)) entries.push(materialShortageText(state, rule.casing));
  return entries;
}

/**
 * Finishing problem of a pyramid in its finishing phase (native MonumentPyramidFinishingText).
 * @param {Object} state city state
 * @param {number} buildingId building of the window
 * @param {{stonemasons: number}} report pyramid report
 * @param {{stonemasons: boolean, bricklayers: boolean}} rule pyramid style rule
 * @returns {number} the entry of the warning line, or -1 when the finishing work lines are drawn
 */
function finishingText(state, buildingId, report, rule) {
  const serves = guildServes(Type.StonemasonsGuild, infoDefinition(state, followLink(state.buildings, buildingId)));
  if (builtCount(state, Type.StonemasonsGuild) === 0 && (!rule.bricklayers || rule.stonemasons) && serves) return TEXT.noStonemasons;
  return report.stonemasons === 0 && serves ? TEXT.stonemasonsNotComing : -1;
}

/**
 * Text of the pyramid info page below the title (native InfoMonumentsDrawPyramid): the status lines (site, blocks or
 * finishing problem, or the staging area one line lower when the workers cannot reach it), the finishing work lines,
 * and the percent, course and remainder lines.
 * @param {Object} state city state with buildings, stock and pyramid style
 * @param {number} buildingId building of the window
 * @returns {{help: number, status: number[], offset: number, finishing: boolean, details: number[][], report: Object, rule: Object}}
 *   the help id, the status entries with their extra line offset, whether the two finishing lines are drawn, the
 *   entries of each detail line (their tokens are expanded by the page), the report and the style rule
 */
export function pyramidPageLines(state, buildingId) {
  const report = pyramidBuildProgressReport(state, buildingId);
  const style = state?.pyramidStyle ?? 0;
  const rule = STYLE_RULES[style] ?? STYLE_RULES[0];
  let status = [];
  let offset = 0;
  let finishing = false;
  if (noRoadToStagingArea(state, buildingId) && report.percent < 100) {
    offset = LINE_HEIGHT;
    status = [TEXT.stagingAreaBlocked];
  } else if (report.phase === PHASE.site) status = [siteText(state, report, style)];
  else if (report.phase === PHASE.blocks) status = blocksText(state, buildingId, report, rule, style);
  else if (report.phase === PHASE.finishing) {
    const problem = finishingText(state, buildingId, report, rule);
    if (problem >= 0) status = [problem];
    else finishing = true;
  }
  const details = [];
  if (report.percent < 100) details.push([MAUSOLEUM.percentComplete]);
  if (report.frontierMain !== 0 || report.frontierCasing !== 0) {
    const courses = report.height === 0 ? TEXT.courseNone : report.height === 1 ? TEXT.courseOne : TEXT.courses;
    const needs = report.frontierMain !== 0
      ? (report.frontierCasing !== 0 ? TEXT.courseNeedsBoth : TEXT.courseNeedsMain)
      : TEXT.courseNeedsCasing;
    details.push([courses, needs]);
  }
  const remainder = pyramidRemainderEntry(report);
  if (remainder >= 0) details.push([remainder]);
  return { help: rule.help, status, offset, finishing, details, report, rule };
}

/**
 * Pyramid info page (native InfoMonumentsDrawPyramid): the foreman title and the lines of pyramidPageLines. The status
 * lines and the detail lines each start below the height the previous one took.
 * @param {object} context game context
 * @param {object} view window view (state, buildingId, heightBlocks)
 * @returns {Promise<object[]>} nodes
 */
async function pyramidPage(context, view) {
  const state = view.state ?? {};
  const { help, status, offset, finishing, details, report, rule } = pyramidPageLines(state, view.buildingId);
  view.helpId = help;
  // Native InfoMonumentsDrawPyramid sets the text resources to the style's main and casing materials for the tokens.
  const values = monumentTokenValues(context, state, {
    buildingId: view.buildingId, buildingType: BuildingType.Pyramid,
    resources: { first: rule.main, second: rule.casing }, pyramid: report,
  });
  const nodes = frameTitle(context, view.heightBlocks, MAUSOLEUM.group, MAUSOLEUM.title);
  let y = MAUSOLEUM.textY + offset;
  const statusWidth = WIDTH_BLOCKS * STATUS_WIDTH_PER_BLOCK;
  for (const entry of status) {
    const line = gameText(context, MAUSOLEUM.group, entry);
    nodes.push(multiline(MAUSOLEUM.textX, y, statusWidth, [line]));
    y += await wrappedHeight(context, line, statusWidth);
  }
  if (finishing) {
    nodes.push(text(MAUSOLEUM.textX, y, gameText(context, MAUSOLEUM.group, TEXT.finishingOutside)));
    y += LINE_HEIGHT;
    nodes.push(...await workLine(context, runText(context, MAUSOLEUM.group, TEXT.taskIs), report.phasePercent, y));
  }
  y += LINE_HEIGHT;
  const width = WIDTH_BLOCKS * BLOCK - REQUIREMENT_MARGIN;
  for (const entries of details) {
    const line = entries.map((entry) => expandMonumentText(context, entry, values)).join("");
    nodes.push(multiline(MAUSOLEUM.textX, y, width, [line]));
    y += await wrappedHeight(context, line, width);
  }
  return nodes;
}

/** Group 178 entries of the sphinx and obelisk pages (native MonumentText values). */
const WORK_TEXT = Object.freeze({
  complete: 0, noStonemasons: 14, noCarpenters: 16, stonemasonsNotComing: 18, carpentersNotComing: 20,
  obeliskCarpentersFinishing: 42, obeliskCarving: 43, obeliskComplete: 44, sphinxRoughShape: 45,
  sphinxFineCarving: 46, sphinxFinishing: 47, sphinxComplete: 48, carpentryIs: 49, masonWorkIs: 50, blocked: 149,
});
/** Help pages of the sphinx and the obelisks. */
const SPHINX_HELP = 362;
const OBELISK_HELP = 372;
/** Map row stride of the native road-access index (x + 228 * y). */
const MAP_STRIDE = 228;
/** Monuments of the scripted monument page. */
const SCRIPTED_TYPES = new Set([BuildingType.AbuSimbel, BuildingType.Caesareum, BuildingType.Lighthouse,
  BuildingType.AlexandriaLibrary]);
/** Stone mason action of a mason waiting for material (native StonemasonActionWaiting). */
const STONEMASON_WAITING = 10;
/** Native MonumentLineHeight: the gap below the lamps line of the tomb page. */
const MONUMENT_LINE_HEIGHT = 24;
/** The royal tomb types. */
const ROYAL_TOMBS = new Set([BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb,
  BuildingType.GrandRoyalTomb]);
/** Native MonumentRequirementsY: top of the sphinx work lines below the status text. */
const REQUIREMENTS_Y = 80;
/** Sphinx stages of the page (native SphinxStageFineCarving 7, SphinxStageFinishing 13, SphinxStageComplete 16). */
const SPHINX_STAGE = Object.freeze({ fineCarving: 7, finishing: 13, complete: 16 });
/** Obelisk progress at which it is finished (the unsigned progress byte). */
const OBELISK_COMPLETE = 100;

/**
 * A work line (native MonumentDrawWorkLine and the percent lines): the label, then at the pen the percent number with a
 * blank prefix glyph and the percent suffix, then the "complete. " label.
 * @param {object} context game context
 * @param {string} label the label text
 * @param {number} percent the percent
 * @param {number} y native text y
 * @returns {Promise<HTMLElement[]>} the nodes
 */
async function workLine(context, label, percent, y) {
  return penLine(context, MAUSOLEUM.textX, y,
    [{ text: label }, { percent }, { text: runText(context, MAUSOLEUM.group, WORK_TEXT.complete) }], "Black");
}

/**
 * Whether the citizen routing at the road access of a building is negative (native MonumentRoadTileBlocked). The native
 * routing view of the page starts at the first map tile, so the map origin is part of the cell.
 * @param {Object} state city state with grids.citizenRouting and mapOrigin
 * @param {Object} record building record
 * @returns {boolean} true when citizens cannot step on the tile
 */
function roadTileBlocked(state, record) {
  const cell = (state.mapOrigin ?? 0) + (record.roadAccessX ?? 0) + MAP_STRIDE * (record.roadAccessY ?? 0);
  return (state.grids?.citizenRouting?.[cell] ?? 0) < 0;
}

/**
 * Whether the staging road tile of a monument is blocked (native MonumentNoRoadToStagingArea): the citizen routing at
 * the road access is negative, or the building has no entry distance.
 * @param {Object} state city state with buildings and grids.citizenRouting
 * @param {number} id building id of the window
 * @returns {boolean} true when the workers cannot reach the staging area
 */
function noRoadToStagingArea(state, id) {
  const record = state.buildings?.[id] ?? {};
  return roadTileBlocked(state, record) || (record.distanceFromEntry ?? 0) === 0;
}

/**
 * Whether an alive walker of a type heads to a building whose destination tile matches (native
 * SphinxWalkerIsWorkingOnBorrowed and ObeliskWalkerIsWorkingOnBorrowed).
 * @param {Object} state city state with walkers, buildings and grids.buildingIds
 * @param {number} walkerType walker type
 * @param {(destinationId: number) => boolean} matches test of the destination tile's building id
 * @returns {boolean} true when such a walker exists
 */
function walkerHeadsTo(state, walkerType, matches) {
  const ids = state.grids?.buildingIds;
  for (const walker of state.walkers ?? []) {
    if (!walker || walker.state !== WalkerState.Alive || walker.type !== walkerType) continue;
    if (matches(ids?.[walker.destinationGridOffset] ?? 0)) return true;
  }
  return false;
}

/**
 * Status text of the sphinx page (native MonumentSphinxText, and the completion line at stage 16).
 * @param {Object} state city state
 * @param {number} buildingId building id of the window
 * @returns {number} the group 178 entry
 */
export function sphinxStatusEntry(state, buildingId) {
  const bindings = state.monumentAnimation?.sphinx ?? [];
  const stage = state.city?.sphinxStage ?? 0;
  if (stage >= SPHINX_STAGE.complete) return WORK_TEXT.sphinxComplete;
  const assigned = (type) => bindings.filter((b) => b.spot.walkerId !== 0 && b.aux === type).length;
  const free = (type) => bindings.some((b) => b.spot.walkerId === 0 && b.tag === stage && b.aux === type && b.spot.workRemaining > 0);
  const working = (type) => walkerHeadsTo(state, type, (id) => state.buildings?.[id]?.buildingType === BuildingType.Sphinx);
  const { carpenter, stoneMason } = SeededWalkerType;
  if (noRoadToStagingArea(state, buildingId)) return WORK_TEXT.blocked;
  if (builtCount(state, BuildingType.StonemasonsGuild) === 0) return WORK_TEXT.noStonemasons;
  if (builtCount(state, BuildingType.CarpentersGuild) === 0) return WORK_TEXT.noCarpenters;
  if (assigned(stoneMason) === 0 && !working(stoneMason) && free(stoneMason)) return WORK_TEXT.stonemasonsNotComing;
  if (assigned(carpenter) === 0 && !working(carpenter) && free(carpenter)) return WORK_TEXT.carpentersNotComing;
  if (stage < SPHINX_STAGE.fineCarving) return WORK_TEXT.sphinxRoughShape;
  return stage < SPHINX_STAGE.finishing ? WORK_TEXT.sphinxFineCarving : WORK_TEXT.sphinxFinishing;
}

/**
 * Carpentry and mason percentages of the sphinx (native SphinxGetWorkPercentages, see sphinxWorkPercentages).
 * @param {Object} state city state with city.sphinxStage and monumentAnimation.sphinx
 * @returns {{carpentry: number, masonry: number}} the two percentages
 */
export function sphinxWorkPercents(state) {
  const { carpenterPercent, masonPercent } = sphinxWorkPercentages(state);
  return { carpentry: carpenterPercent, masonry: masonPercent };
}

/**
 * Sphinx page (native InfoMonumentsDrawSphinx): the stage or problem text, then the carpentry and mason percentages,
 * or the completion line.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function sphinxPage(context, view) {
  const state = view.state ?? {};
  view.helpId = SPHINX_HELP;
  const nodes = frameTitle(context, view.heightBlocks, MAUSOLEUM.group, MAUSOLEUM.title);
  const entry = sphinxStatusEntry(state, view.buildingId);
  if (entry === WORK_TEXT.sphinxComplete) {
    nodes.push(text(MAUSOLEUM.textX, REQUIREMENTS_Y, gameText(context, MAUSOLEUM.group, entry)));
    return nodes;
  }
  const width = WIDTH_BLOCKS * STATUS_WIDTH_PER_BLOCK;
  const status = gameText(context, MAUSOLEUM.group, entry);
  nodes.push(multiline(MAUSOLEUM.textX, MAUSOLEUM.textY, width, [status]));
  let y = REQUIREMENTS_Y + await wrappedHeight(context, status, width);
  const { carpentry, masonry } = sphinxWorkPercents(state);
  const carpentryLabel = gameText(context, MAUSOLEUM.group, WORK_TEXT.carpentryIs);
  nodes.push(...await workLine(context, carpentryLabel, carpentry, y));
  y += await wrappedHeight(context, carpentryLabel, width);
  nodes.push(...await workLine(context, gameText(context, MAUSOLEUM.group, WORK_TEXT.masonWorkIs), masonry, y));
  return nodes;
}

/**
 * Status of the obelisk page (native MonumentObeliskWaitingText, the completion test and the carving choice).
 * @param {Object} state city state
 * @param {number} id obelisk building id
 * @returns {{entry: number, percentLine: boolean}} the group 178 entry and whether the percent line follows it
 */
export function obeliskStatus(state, id) {
  const record = state.buildings[id];
  const bindings = obeliskBindings(state, record);
  const part = obeliskPartNumber(record);
  const assigned = (type) => bindings.filter((b) => b.spot.walkerId !== 0 && b.aux === type).length;
  const free = (type) => bindings.some((b) => b.spot.walkerId === 0 && b.tag === part && b.aux === type && b.spot.workRemaining > 0);
  const working = (type) => walkerHeadsTo(state, type, (destination) => destination === id);
  const { carpenter, stoneMason } = SeededWalkerType;
  const carpenters = assigned(carpenter);
  const stonemasons = assigned(stoneMason);
  const carpenterWorking = working(carpenter);
  const stonemasonWorking = working(stoneMason);
  const plain = (entry) => ({ entry, percentLine: false });
  if (builtCount(state, BuildingType.StonemasonsGuild) === 0) return plain(WORK_TEXT.noStonemasons);
  if (builtCount(state, BuildingType.CarpentersGuild) === 0) return plain(WORK_TEXT.noCarpenters);
  if (stonemasons === 0 && !stonemasonWorking && free(stoneMason)) return plain(WORK_TEXT.stonemasonsNotComing);
  if (carpenters === 0 && !carpenterWorking && free(carpenter)) return plain(WORK_TEXT.carpentersNotComing);
  if ((record.pyramidWorkPhase ?? 0) >= OBELISK_COMPLETE) return plain(WORK_TEXT.obeliskComplete);
  const carpentersOnly = !(stonemasons !== 0 || stonemasonWorking) && (carpenters !== 0 || carpenterWorking);
  return { entry: carpentersOnly ? WORK_TEXT.obeliskCarpentersFinishing : WORK_TEXT.obeliskCarving, percentLine: true };
}

/**
 * Obelisk page (native InfoMonumentsDrawObelisk): a guild problem, the completion line, or the carving text with the
 * percent line below it.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function obeliskPage(context, view) {
  const state = view.state ?? {};
  view.helpId = OBELISK_HELP;
  const nodes = frameTitle(context, view.heightBlocks, MAUSOLEUM.group, MAUSOLEUM.title);
  const id = view.buildingId;
  const record = state.buildings?.[id];
  if (!record) return nodes;
  const { entry, percentLine } = obeliskStatus(state, id);
  const status = gameText(context, MAUSOLEUM.group, entry);
  const statusWidth = WIDTH_BLOCKS * STATUS_WIDTH_PER_BLOCK;
  if (entry === WORK_TEXT.obeliskComplete) {
    nodes.push(text(MAUSOLEUM.textX, MAUSOLEUM.textY, status));
    return nodes;
  }
  nodes.push(multiline(MAUSOLEUM.textX, MAUSOLEUM.textY, statusWidth, [status]));
  if (!percentLine) return nodes;
  const y = MAUSOLEUM.textY + await wrappedHeight(context, status, statusWidth);
  const values = monumentTokenValues(context, state, { buildingId: id, buildingType: record.buildingType, resources: { first: 0, second: 0 } });
  nodes.push(multiline(MAUSOLEUM.textX, y, WIDTH_BLOCKS * BLOCK - REQUIREMENT_MARGIN,
    [expandMonumentText(context, MAUSOLEUM.percentComplete, values)]));
  return nodes;
}

/** Royal tomb page texts, help and layout (native MonumentTextTomb*, help 478, TombLampsY, TombLampsAmountX). */
const TOMB = Object.freeze({
  help: 478, refused: 143, working: 144, complete: 145, ready: 146, lamps: 147, entranceBlocked: 148,
  noArtisans: 105, artisansNotComing: 106, lampsY: 60, lampsAmountX: 60, lampsWidthPerBlock: 6,
  unitGroup: 8, unitEntry: 10,
});
/** Serial number of a tomb that is kept for the Pharaoh (native serialNumber -1). */
const TOMB_READY_SERIAL = -1;

/**
 * Report of the royal tomb page (native RoyalTombProgress cells 1, 2, 4, 5 and 6). The worker pass keeps the native
 * use of the root part for the activity test while it reads the worker of each part, and stops at the first part
 * without a worker.
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId window building id
 * @returns {{stonemasons: number, laborers: number, artisans: number, percent: number, lamps: number}} the report
 */
export function royalTombInfoReport(state, buildingId) {
  const buildings = state.buildings;
  const root = buildingId - (buildings[buildingId].subtype ?? 0);
  const size = royalTombClass(buildings[buildingId]);
  const count = CHAMBER_COUNTS[size];
  const report = { stonemasons: 0, laborers: 0, artisans: 0, percent: royalTombPercent(buildings, buildingId, size), lamps: 0 };
  for (let index = 0; index < count; index++) {
    if (!royalTombWorkerActive(state, root)) continue;
    const worker = buildings[root + index]?.monumentWorkerId ?? 0;
    if (!worker) break;
    const type = state.walkers[worker]?.type;
    if (type === TombWorkerType.stoneMason) report.stonemasons++;
    else if (type === TombWorkerType.laborer) report.laborers++;
    else if (type === TombWorkerType.artisan) report.artisans++;
  }
  report.lamps = buildings[root].royalTombStock ?? 0;
  return report;
}

/**
 * Whether the tomb entrance is blocked (native MonumentMonumentBlocked): the citizen routing at the main part's road
 * access is negative, or the main part has no entry distance and, after the kingdom access update, the window building
 * has none either.
 * @param {Object} state city state
 * @param {number} mainId main part id
 * @param {number} recheckId window building id
 * @returns {boolean} true when blocked
 */
function monumentBlocked(state, mainId, recheckId) {
  const main = state.buildings[mainId];
  if (roadTileBlocked(state, main)) return true;
  if ((main.distanceFromEntry ?? 0) === 0) {
    updateKingdomAccess(state);
    if ((state.buildings[recheckId].distanceFromEntry ?? 0) === 0) return true;
  }
  return false;
}

/**
 * Status entry of the royal tomb page (native InfoMonumentsDrawRoyalTomb with MonumentTombWorkText).
 * @param {Object} state city state
 * @param {number} buildingId window building id
 * @param {ReturnType<typeof royalTombInfoReport>} report the page report
 * @returns {{entry: number, belowAmount: boolean}} the entry and whether it is drawn below the lamps line spacing
 */
export function royalTombStatus(state, buildingId, report) {
  const buildings = state.buildings;
  const mainId = buildingId - (buildings[buildingId].subtype ?? 0);
  const main = buildings[mainId];
  if (main.serialNumber === TOMB_READY_SERIAL) return { entry: TOMB.ready, belowAmount: true };
  if (report.percent >= 100) return { entry: monumentResourcesComplete(state) ? TOMB.ready : TOMB.complete, belowAmount: true };
  if (monumentBlocked(state, mainId, buildingId)) return { entry: TOMB.entranceBlocked, belowAmount: false };
  const chambers = CHAMBER_COUNTS[royalTombClass(main)];
  const chamberAt = (first, last) => {
    for (let index = 0; index < chambers; index++) {
      const stage = buildings[mainId + index]?.royalTombProgress ?? 0;
      if (stage >= first && stage <= last) return true;
    }
    return false;
  };
  const built = (type) => builtCount(state, type) !== 0;
  let entry = 0;
  if (!built(Type.WorkCamp)) entry = TEXT.noWorkCamp;
  else if (!isWorking(state, Type.WorkCamp) && report.laborers === 0) entry = TEXT.noPeasants;
  if (entry === 0 && tombIsIdle(state, mainId, chambers)) entry = TOMB.refused;
  if (entry === 0 && chamberAt(1, 1)) {
    if (!built(Type.StonemasonsGuild)) entry = TEXT.noStonemasons;
    else if (!isWorking(state, Type.StonemasonsGuild) && report.stonemasons === 0) entry = TEXT.stonemasonsNotComing;
  }
  if (entry === 0 && chamberAt(2, 3)) {
    if (!built(Type.ArtisansGuild)) entry = TOMB.noArtisans;
    else if (!isWorking(state, Type.ArtisansGuild) && report.artisans === 0) entry = TOMB.artisansNotComing;
  }
  return { entry: entry === 0 ? TOMB.working : entry, belowAmount: true };
}

/**
 * Royal tomb page (native InfoMonumentsDrawRoyalTomb): the lamps line with its unit amount, the status text and,
 * below 100 percent, the percent line.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function royalTombPage(context, view) {
  const state = view.state ?? {};
  view.helpId = TOMB.help;
  const nodes = frameTitle(context, view.heightBlocks, MAUSOLEUM.group, MAUSOLEUM.title);
  const record = state.buildings?.[view.buildingId];
  if (!record) return nodes;
  const report = royalTombInfoReport(state, view.buildingId);
  const lampsLabel = gameText(context, MAUSOLEUM.group, TOMB.lamps);
  const lampsWidth = WIDTH_BLOCKS * TOMB.lampsWidthPerBlock;
  nodes.push(multiline(MAUSOLEUM.textX, TOMB.lampsY, lampsWidth, [lampsLabel]));
  const labelPen = await context.fonts.penAdvance(lampsLabel, GameFont.Black);
  nodes.push(...await penLine(context, TOMB.lampsAmountX + labelPen, TOMB.lampsY, [{
    amount: { value: report.lamps, word: (plural) => runText(context, TOMB.unitGroup, TOMB.unitEntry + (plural ? 1 : 0)) },
  }], "Black"));
  const lampsHeight = await wrappedHeight(context, lampsLabel, lampsWidth);
  const y = MAUSOLEUM.textY + lampsHeight + MONUMENT_LINE_HEIGHT;
  const { entry, belowAmount } = royalTombStatus(state, view.buildingId, report);
  const status = gameText(context, MAUSOLEUM.group, entry);
  const statusWidth = WIDTH_BLOCKS * STATUS_WIDTH_PER_BLOCK;
  nodes.push(multiline(MAUSOLEUM.textX, belowAmount ? y + lampsHeight : y, statusWidth, [status]));
  if (entry === TOMB.ready && record && state.buildings[view.buildingId - (record.subtype ?? 0)].serialNumber === TOMB_READY_SERIAL) {
    return nodes;
  }
  if (report.percent >= 100) return nodes;
  const linesY = y + MONUMENT_LINE_HEIGHT + lampsHeight + await wrappedHeight(context, status, statusWidth);
  const values = monumentTokenValues(context, state, {
    buildingId: view.buildingId, buildingType: record.buildingType, resources: { first: 0, second: 0 }, tombPercent: report.percent,
  });
  nodes.push(multiline(MAUSOLEUM.textX, linesY, WIDTH_BLOCKS * BLOCK - REQUIREMENT_MARGIN,
    [expandMonumentText(context, MAUSOLEUM.percentComplete, values)]));
  return nodes;
}

/** Scripted monument page texts, helps and limits (native BuildingInfoMonumentsLive.c enum values). */
const SCRIPTED = Object.freeze({
  libraryHelp: 481, abuSimbelHelp: 492, caesareumHelp: 482, lighthouseHelp: 487,
  libraryClearing: 114, caesareumClearing: 122, lighthouseClearing: 132, lighthouseComplete: 140,
  abuSimbelWorking: 141, abuSimbelWalkers: 142, monumentBlocked: 149,
  materialLoadsPerBlock: 400, libraryMarbleStageEnd: 21, libraryCopperStock: 800,
  caesareumMarbleStageEnd: 18, caesareumGraniteStageEnd: 19, caesareumMarbleStock: 800, lighthouseStageDone: 9,
  abuSimbelWalkersStage: 56, caesareumComplete: 19, caesareumParts: 2, lighthouseParts: 3, libraryParts: 2,
  libraryFirstCostStage: 3, libraryStartCost: 14400, partLoad: 400,
});
/** Stage ends of the library and Caesareum stage texts (native MonumentLibraryStageText, MonumentCaesareumStageText). */
const LIBRARY_STAGE_ENDS = Object.freeze([3, 6, 9, 12, 16, 20]);
const CAESAREUM_STAGE_ENDS = Object.freeze([6, 9, 12, 14, 17]);
/** Lighthouse stage text offsets by stage 0 to 8 (native MonumentLighthouseStageText). */
const LIGHTHOUSE_STAGE_OFFSETS = Object.freeze([1, 2, 3, 3, 4, 5, 5, 6, 7]);
/**
 * The Caesareum report cells of the last Caesareum window (native report cells that the info init fills only for a
 * Caesareum; the library and Abu Simbel pages read its worker counts as the native does). They live as long as the
 * page module, like the native process globals; zero until a Caesareum window opens.
 */
const lastCaesareumReport = { stage: 0, stonemasons: 0, stonemasonsWaiting: 0, laborers: 0, carpenters: 0, material: 0, percent: 0 };

/**
 * Worker of the main part of a scripted monument (native CountWorker of BaseProgress.c): when the main part's worker is
 * active, its carpenter, stone mason (and whether it waits) or laborer gives a count of one.
 * @param {Object} state city state
 * @param {number} root main part id
 * @param {(state: Object, id: number) => boolean} active the monument's worker-active test
 * @returns {{stonemasons: number, stonemasonsWaiting: number, laborers: number, carpenters: number}} the counts
 */
function mainPartWorker(state, root, active) {
  const counts = { stonemasons: 0, stonemasonsWaiting: 0, laborers: 0, carpenters: 0 };
  if (!active(state, root)) return counts;
  const walker = state.walkers[state.buildings[root].monumentWorkerId];
  if (!walker) return counts;
  if (walker.type === SeededWalkerType.carpenter) counts.carpenters = 1;
  else if (walker.type === SeededWalkerType.stoneMason) {
    counts.stonemasons = 1;
    if (walker.actionState === STONEMASON_WAITING) counts.stonemasonsWaiting = 1;
  } else if (walker.type === TombWorkerType.laborer) counts.laborers = 1;
  return counts;
}

/**
 * Report of a scripted monument page (native CaesareumProgress, LighthouseProgress and LibraryProgress cells).
 * @param {Object} state city state
 * @param {number} buildingId window building id
 * @returns {{stage: number, stonemasons: number, stonemasonsWaiting: number, laborers: number, carpenters: number,
 *   material: number, percent: number}} the report
 */
export function scriptedMonumentReport(state, buildingId) {
  const buildings = state.buildings;
  const root = buildingId - (buildings[buildingId].subtype ?? 0);
  const type = buildings[root].buildingType;
  const stage = buildings[root].monumentStage ?? 0;
  const positive = (value) => Math.max(value, 0);
  if (type === BuildingType.Caesareum) {
    return { stage, ...mainPartWorker(state, root, caesareumWorkerActive),
      material: positive((38 - SCRIPTED.caesareumParts * stage) * SCRIPTED.partLoad),
      percent: stage === SCRIPTED.caesareumComplete ? 100 : stage * 5 + 5 };
  }
  if (type === BuildingType.Lighthouse) {
    return { stage, ...mainPartWorker(state, root, lighthouseWorkerActive),
      material: positive((SCRIPTED.lighthouseStageDone - stage) * SCRIPTED.lighthouseParts * SCRIPTED.partLoad),
      percent: lighthousePercent(buildings, buildingId) };
  }
  const material = stage > SCRIPTED.libraryFirstCostStage
    ? positive((36 - (stage - SCRIPTED.libraryFirstCostStage) * SCRIPTED.libraryParts) * SCRIPTED.partLoad) : SCRIPTED.libraryStartCost;
  return { stage, ...mainPartWorker(state, root, libraryWorkerActive), material, percent: libraryPercent(buildings, buildingId) };
}

/**
 * Guild line (native MonumentGuildText).
 * @param {Object} state city state
 * @param {boolean} stonemasonsWanted a stone mason spot is free
 * @param {boolean} carpentersWanted a carpenter spot is free
 * @param {number} stonemasons stone masons delivered
 * @param {number} carpenters carpenters delivered
 * @returns {number} the entry, 0 when none applies
 */
function guildText(state, stonemasonsWanted, carpentersWanted, stonemasons, carpenters) {
  if (stonemasonsWanted) {
    if (builtCount(state, Type.StonemasonsGuild) === 0) return TEXT.noStonemasons;
    if (!isWorking(state, Type.StonemasonsGuild) && stonemasons === 0) return TEXT.stonemasonsNotComing;
  }
  if (carpentersWanted) {
    if (builtCount(state, Type.CarpentersGuild) === 0) return TEXT.noCarpenters;
    if (!isWorking(state, Type.CarpentersGuild) && carpenters === 0) return TEXT.carpentersNotComing;
  }
  return 0;
}

/**
 * Work camp line (native MonumentWorkCampText).
 * @param {Object} state city state
 * @param {number} laborers laborers delivered
 * @returns {number} the entry, 0 when none applies
 */
function workCampText(state, laborers) {
  if (builtCount(state, Type.WorkCamp) === 0) return TEXT.noWorkCamp;
  return !isWorking(state, Type.WorkCamp) && laborers === 0 ? TEXT.noPeasants : 0;
}

/**
 * Shortage line of a material (native MonumentMaterialShortageText).
 * @param {Object} state city state
 * @param {number} resource ResourceId value
 * @returns {number} the entry
 */
function materialShortageText(state, resource) {
  const stockpiled = (state?.city?.resourceStockpiled?.[resource] ?? 0) !== 0;
  // The native switch gives every other material the copper lines.
  return stockpiled ? STOCKPILED_TEXT.get(resource) ?? STOCKPILED_TEXT.get(ResourceId.Copper)
    : NEEDS_TEXT.get(resource) ?? TEXT.needsCopper;
}

/**
 * Status entry and requirement lines of a scripted monument page (native InfoMonumentsDrawCaesareum,
 * InfoMonumentsDrawLighthouse, InfoMonumentsDrawGreatLibrary and InfoMonumentsDrawAbuSimbel).
 * @param {Object} state city state
 * @param {number} buildingId window building id
 * @returns {{help: number, entry: number, lines: Array<{first: number}>, cells: Object}} the help, the status entry
 *   (-1 for none), the requirement lines in order with their first material, and the token cells
 */
export function scriptedMonumentStatus(state, buildingId) {
  const buildings = state.buildings;
  const root = buildingId - (buildings[buildingId].subtype ?? 0);
  const type = buildings[root].buildingType;
  const { carpenter, stoneMason } = SeededWalkerType;
  const blocked = () => monumentBlocked(state, buildingId, buildingId);
  const unavailable = (resource, waiting) => resourceUnavailable(state, resource, waiting * SCRIPTED.materialLoadsPerBlock);
  const percentLine = { first: ResourceId.Marble, percent: true };
  if (type === BuildingType.AbuSimbel) {
    const stage = buildings[root].abuSimbelStage ?? 0;
    const bindings = state.monumentAnimation?.abuSimbel;
    const percent = seededProgressPercent(buildings[root]);
    let entry = blocked() ? SCRIPTED.monumentBlocked : guildText(state, monumentHasFreeSpot(bindings, stage, stoneMason),
      monumentHasFreeSpot(bindings, stage, carpenter), lastCaesareumReport.stonemasons, lastCaesareumReport.carpenters);
    if (entry === 0) entry = stage < SCRIPTED.abuSimbelWalkersStage ? SCRIPTED.abuSimbelWorking : SCRIPTED.abuSimbelWalkers;
    return { help: SCRIPTED.abuSimbelHelp, entry, lines: percent < 100 ? [percentLine] : [], cells: { abuSimbelPercent: percent } };
  }
  const report = scriptedMonumentReport(state, buildingId);
  const stage = report.stage;
  if (type === BuildingType.Caesareum) {
    Object.assign(lastCaesareumReport, report);
    const bindings = state.monumentAnimation?.caesareum;
    const resource = stage < SCRIPTED.caesareumMarbleStageEnd ? ResourceId.Marble
      : stage < SCRIPTED.caesareumGraniteStageEnd ? ResourceId.Granite : -1;
    const resourceOk = resource >= 0 && unavailable(resource, report.stonemasonsWaiting);
    let entry;
    if (blocked()) entry = SCRIPTED.monumentBlocked;
    else if (report.stonemasonsWaiting !== 0 && resourceOk && report.material !== 0) entry = materialShortageText(state, resource);
    else {
      entry = workCampText(state, report.laborers)
        || guildText(state, monumentHasFreeSpot(bindings, stage, stoneMason), monumentHasFreeSpot(bindings, stage, carpenter),
          report.stonemasons, report.carpenters)
        || caesareumStageText(stage);
    }
    const lines = report.percent >= 100 ? [] : [percentLine,
      ...(report.material > SCRIPTED.caesareumMarbleStock ? [{ first: ResourceId.Marble }] : []),
      ...(report.material !== 0 ? [{ first: ResourceId.Granite }] : [])];
    return { help: SCRIPTED.caesareumHelp, entry, lines, cells: { caesareum: { material: report.material, percent: report.percent } } };
  }
  const library = type === BuildingType.AlexandriaLibrary;
  const bindings = library ? state.monumentAnimation?.library : state.monumentAnimation?.lighthouse;
  const stonemasonFree = monumentHasFreeSpot(bindings, stage, stoneMason);
  const carpenterFree = monumentHasFreeSpot(bindings, stage, carpenter);
  let shortage = -1;
  let resourceOk;
  if (library) {
    // The native tests the marble end (21) before the copper ends (20 and 19), so its copper branches never run: marble
    // below stage 21, and from stage 21 no material check and no shortage line.
    shortage = stage < SCRIPTED.libraryMarbleStageEnd ? ResourceId.Marble : -1;
    resourceOk = shortage >= 0 && unavailable(shortage, report.stonemasonsWaiting);
  } else {
    shortage = ResourceId.Marble;
    resourceOk = unavailable(ResourceId.Marble, report.stonemasonsWaiting);
  }
  const masons = library ? lastCaesareumReport.stonemasons : report.stonemasons;
  const carpenters = library ? lastCaesareumReport.carpenters : report.carpenters;
  let entry;
  if (!library && stage >= SCRIPTED.lighthouseStageDone) entry = SCRIPTED.lighthouseComplete;
  else if (blocked()) entry = SCRIPTED.monumentBlocked;
  else if (report.stonemasonsWaiting !== 0 && resourceOk && report.material !== 0) {
    entry = shortage >= 0 ? materialShortageText(state, shortage) : -1;
  } else {
    entry = 0;
    if (stonemasonFree) entry = workCampText(state, report.laborers) || guildText(state, true, false, masons, 0);
    if (entry === 0 && carpenterFree) entry = guildText(state, false, true, 0, carpenters);
    if (entry === 0) entry = library ? libraryStageText(stage) : lighthouseStageText(stage);
  }
  const lines = report.percent >= 100 ? [] : [percentLine,
    ...(report.material !== 0 ? [{ first: ResourceId.Marble }] : []),
    ...(library && report.material > SCRIPTED.libraryCopperStock ? [{ first: ResourceId.Copper }] : [])];
  const cells = library ? { library: { material: report.material, percent: report.percent } }
    : { lighthouse: { material: report.material, percent: report.percent } };
  return { help: library ? SCRIPTED.libraryHelp : SCRIPTED.lighthouseHelp, entry, lines, cells };
}

/**
 * Library stage text (native MonumentLibraryStageText).
 * @param {number} stage main part stage
 * @returns {number} the entry
 */
function libraryStageText(stage) {
  const index = LIBRARY_STAGE_ENDS.findIndex((end) => stage < end);
  if (index >= 0) return SCRIPTED.libraryClearing + index;
  return SCRIPTED.libraryClearing + (stage === 20 ? 6 : 7);
}

/**
 * Caesareum stage text (native MonumentCaesareumStageText).
 * @param {number} stage main part stage
 * @returns {number} the entry
 */
function caesareumStageText(stage) {
  if (stage < 0) return SCRIPTED.caesareumClearing;
  if (stage === 0) return SCRIPTED.caesareumClearing + 1;
  const index = CAESAREUM_STAGE_ENDS.findIndex((end) => stage < end);
  if (index >= 0) return SCRIPTED.caesareumClearing + 2 + index;
  if (stage === 17) return SCRIPTED.caesareumClearing + 7;
  return SCRIPTED.caesareumClearing + (stage === 18 ? 8 : 9);
}

/**
 * Lighthouse stage text (native MonumentLighthouseStageText).
 * @param {number} stage main part stage
 * @returns {number} the entry, -1 past stage 8
 */
function lighthouseStageText(stage) {
  if (stage < 0) return SCRIPTED.lighthouseClearing;
  const offset = LIGHTHOUSE_STAGE_OFFSETS[stage];
  return offset === undefined ? -1 : SCRIPTED.lighthouseClearing + offset;
}

/**
 * Scripted monument page: the status text at the text top, then from the requirements line the percent line and the
 * remainder lines, each with its first material.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function scriptedMonumentPage(context, view) {
  const state = view.state ?? {};
  const record = state.buildings?.[view.buildingId];
  const nodes = frameTitle(context, view.heightBlocks, MAUSOLEUM.group, MAUSOLEUM.title);
  if (!record) return nodes;
  const { help, entry, lines, cells } = scriptedMonumentStatus(state, view.buildingId);
  view.helpId = help;
  const statusWidth = WIDTH_BLOCKS * STATUS_WIDTH_PER_BLOCK;
  let y = REQUIREMENTS_Y;
  if (entry >= 0) {
    const status = gameText(context, MAUSOLEUM.group, entry);
    nodes.push(multiline(MAUSOLEUM.textX, MAUSOLEUM.textY, statusWidth, [status]));
    y += await wrappedHeight(context, status, statusWidth);
  }
  const width = WIDTH_BLOCKS * BLOCK - REQUIREMENT_MARGIN;
  const root = view.buildingId - (record.subtype ?? 0);
  for (const line of lines) {
    const values = monumentTokenValues(context, state, {
      buildingId: view.buildingId, buildingType: state.buildings[root].buildingType, resources: { first: line.first, second: 0 }, ...cells,
    });
    const text = expandMonumentText(context, line.percent ? MAUSOLEUM.percentComplete : MAUSOLEUM.remainderNeedsMain, values);
    nodes.push(multiline(MAUSOLEUM.textX, y, width, [text]));
    y += await wrappedHeight(context, text, width);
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
  if (type === BuildingType.Sphinx) return sphinxPage(context, view);
  if (type === BuildingType.SunTemple) return sunTemplePage(context, view);
  if (ROYAL_TOMBS.has(type)) return royalTombPage(context, view);
  if (type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk) return obeliskPage(context, view);
  if (SCRIPTED_TYPES.has(type)) return scriptedMonumentPage(context, view);
  if (isWharfType(type)) return wharfPage(context, view);
  if (type === BuildingType.BullfightSchool) return renderService(context, view, { help: 75, group: 78 });
  if (GATEHOUSES.has(type)) return described(context, view, GATEHOUSE_HELP, GATEHOUSES.get(type));
  if (type === BuildingType.Roadblock) return described(context, view, ROADBLOCK_HELP, ROADBLOCK_GROUP);
  if (TOWERS.has(type)) return towerPage(context, view, TOWERS.get(type));
  if (FORTS.has(type)) return fortPage(context, view);
  return [];
}
