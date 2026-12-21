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
import { pyramidBuildProgressReport } from "../../../sim/pyramidProgress.js";

/** Text entries of the monument text (Described, Text and the tower states). */
const DESCRIPTION_ENTRY = 1;
const NO_WORKERS_ENTRY = 2;
const WORKING_ENTRY = 3;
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
    const entry = (view.building.numWorkers ?? 0) < 1 ? NO_WORKERS_ENTRY : WORKING_ENTRY;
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
 * Pyramid info page (BuildingInfoMonumentsLive.c InfoMonumentsDrawPyramid, reduced): the foreman title, the percent
 * complete and the remainder line of the progress report.
 * @param {object} context game context
 * @param {object} view window view (state, buildingId, heightBlocks)
 * @returns {object[]} nodes
 */
function pyramidPage(context, view) {
  const report = pyramidBuildProgressReport(view.state, view.buildingId);
  const width = (WIDTH_BLOCKS - 4) * BLOCK;
  const nodes = frameTitle(context, view.heightBlocks, PYRAMID_TEXT_GROUP, PYRAMID_FOREMAN_ENTRY);
  if (report.percent < 100) {
    nodes.push(multiline(32, PYRAMID_TEXT_TOP, width, [gameText(context, PYRAMID_TEXT_GROUP, PYRAMID_PERCENT_ENTRY), " ", report.percent, "%"]));
  }
  const remainder = pyramidRemainderEntry(report);
  if (remainder >= 0) {
    nodes.push(multiline(32, PYRAMID_REMAINDER_TOP, width, [gameText(context, PYRAMID_TEXT_GROUP, remainder)]));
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
  if (type === BuildingType.BullfightSchool) return renderService(context, view, { help: 0, group: 78 });
  if (GATEHOUSES.has(type)) return described(context, view, GATEHOUSE_HELP, GATEHOUSES.get(type));
  if (type === BuildingType.Roadblock) return described(context, view, ROADBLOCK_HELP, ROADBLOCK_GROUP);
  if (TOWERS.has(type)) return towerPage(context, view, TOWERS.get(type));
  if (FORTS.has(type)) return fortPage(context, view);
  return [];
}
