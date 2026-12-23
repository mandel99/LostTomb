/**
 * Harbour and army info pages of BuildingInfoMonumentsLive.c: the shipwright, the dock, the fishing wharf, the ferry
 * landing (InfoMonumentsDrawShipwright, Dock, FishingWharf, Ferry), the military academy and the recruiter
 * (InfoMonumentsDrawMilitaryAcademy, Recruiter).
 */
import { BuildingType, ResourceId as RES } from "../../../sim/buildMenu.js";
import { BuildingState } from "../../../sim/cityState.js";
import { scaleValueToPercent } from "../../../sim/percentage.js";
import { shipwrightBoatNeeded, BoatType } from "../../../sim/shipwrightBoats.js";
import { FishingBoatAction } from "../../../sim/walkerTypes/fishingBoats.js";
import { penLine, runText } from "../../advisors/advisorPage.js";
import {
  BLOCK, WIDTH_BLOCKS, AMOUNT_ENTRY, frameTitle, hasRoad, noRoadNode, workersNodes, multiline, resourceImage, gameText, hasRoadAccessAt,
} from "../buildingInfoPage.js";
import { workerPercentage } from "./servicePage.js";

/** Left of the texts and the width of the Text lines (x 32, the window less four blocks). */
const TEXT_X = 32;
const TEXT_WIDTH = (WIDTH_BLOCKS - 4) * BLOCK;
/** Width of the shipwright state line: the window less six blocks. */
const SHIPWRIGHT_STATE_WIDTH = (WIDTH_BLOCKS - 6) * BLOCK;
/** Number suffix of the native UiTextDrawNumber calls here (numberSuffix, empty) and the percent sign. */
const NUMBER_SUFFIX = "";
const PERCENT_SUFFIX = "%";
/** Amount word group of InfoTextDrawAmount (group 8, singular entry 10, plural 11). */
const AMOUNT_GROUP = 8;

/** Help ids and text groups (Start arguments). */
const ACADEMY = Object.freeze({ help: 88, group: 135 });
const RECRUITER = Object.freeze({ help: 88, group: 136 });
const SHIPWRIGHT = Object.freeze({ help: 82, group: 100 });
const DOCK = Object.freeze({ help: 83, group: 101 });
const FISHING_WHARF = Object.freeze({ help: 84, group: 102 });
const FERRY = Object.freeze({ help: 58, group: 159 });

/** Shipwright boat order kinds (the top four bits of boatOrder): idle, building for the city, repairing. */
const ORDER_KIND_MASK = 61440;
const ORDER_TYPE_MASK = 4095;
const OrderKind = Object.freeze({ Idle: 0, Building: 4096, Repairing: 8192 });
/** Progress scale of a boat under construction (ScaleValueToPercent(farmProgress, 160)). */
const BOAT_PROGRESS_SCALE = 160;
/** Wood a shipwright needs before it starts a boat (storedAmount < 100). */
const BOAT_WOOD = 100;
/** Loads of one recruited weapon or chariot item (loads / 100). */
const LOADS_PER_ITEM = 100;
/** Fishing permission of the city (resourcePermissions[Fish]). */
const FISH_RESOURCE = RES.Fish;

/** Military academy types (catalog entries 94, 185 and 186). */
const ACADEMIES = new Set([BuildingType.MilitaryAcademy, BuildingType.MilitaryAcademy2, BuildingType.MilitaryAcademy3]);
/** Dock types (catalog entries 75 and 192). */
const DOCKS = new Set([BuildingType.Dock, BuildingType.DockUp]);
/** Every type this page draws. */
const HARBOR_TYPES = new Set([...ACADEMIES, ...DOCKS, BuildingType.Recruiter, BuildingType.Shipwright,
  BuildingType.FishingWharf, BuildingType.FerryLanding]);

/**
 * Whether a building type has a page here.
 * @param {number} type building type
 * @returns {boolean} true for the harbour buildings, the academies and the recruiter
 */
export function isHarborType(type) {
  return HARBOR_TYPES.has(type);
}

/** One Text line of the page (Text: Multiline at x 32 and window y). */
function line(context, group, entry, y) {
  return multiline(TEXT_X, y, TEXT_WIDTH, [gameText(context, group, entry)]);
}

/** Title frame of a spec (Start: the help id, the outer panel and entry 0 of the group). */
function start(context, view, spec) {
  view.helpId = spec.help;
  return frameTitle(context, view.heightBlocks, spec.group, 0);
}

/**
 * Whether a legion is recruiting (NativeLegionHasRecruiting): an in-use legion record whose recruit type is set.
 * @param {object} state city state with formations
 * @returns {number} 1 when one is, else 0
 */
function legionRecruiting(state) {
  for (const legion of state.formations ?? []) {
    if (legion && legion.state === BuildingState.InUse && legion.isLegion !== 0 && legion.recruitType > 0) return 1;
  }
  return 0;
}

/**
 * Military academy (InfoMonumentsDrawMilitaryAcademy): no road, no workers, short of workers or fully staffed.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function academyPage(context, view) {
  const { building } = view;
  const nodes = start(context, view, ACADEMY);
  const workers = building.numWorkers ?? 0;
  if (!hasRoad(building)) nodes.push(noRoadNode(context, 56));
  else nodes.push(line(context, ACADEMY.group, workers < 1 ? 2 : workers < (view.laborers ?? 0) ? 1 : 3, 56));
  nodes.push(...await workersNodes(context, view));
  return nodes;
}

/**
 * One recruiter stock line (RecruiterStock): the resource image at (30, iconY), the item count and its singular or
 * plural word of group 136.
 * @param {object} context game context
 * @param {number} resource resource of the image
 * @param {number} loads stored loads
 * @param {number} one entry for one item
 * @param {number} more entry for other counts
 * @param {number} iconY image y
 * @param {number} textY text y
 * @returns {Promise<object[]>} nodes
 */
async function recruiterStock(context, resource, loads, one, more, iconY, textY) {
  const items = Math.trunc(loads / LOADS_PER_ITEM);
  return [
    await resourceImage(context, resource, 30, iconY),
    ...await penLine(context, 58, textY, [
      { number: items, suffix: NUMBER_SUFFIX },
      { text: runText(context, RECRUITER.group, items === 1 ? one : more) },
    ], "Black"),
  ];
}

/**
 * Recruiter (InfoMonumentsDrawRecruiter): the weapon and chariot stocks and the state line, which needs an academy
 * (a recruiting legion or a sentry request) before it reports the stock and staffing.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function recruiterPage(context, view) {
  const { building, state } = view;
  const nodes = start(context, view, RECRUITER);
  nodes.push(...await recruiterStock(context, RES.Weapons, building.storedAmount ?? 0, 15, 2, 38, 44));
  if ((building.secondaryInputStock ?? 0) !== 0) {
    nodes.push(...await recruiterStock(context, RES.Chariots, building.secondaryInputStock, 14, 13, 64, 70));
  }
  if (!hasRoad(building)) nodes.push(noRoadNode(context, 90));
  else {
    let entry;
    const hasAcademy = (legionRecruiting(state) + (state.soldiersAvailable ?? 0)) | 0;
    if ((building.numWorkers ?? 0) < 1) entry = 3;
    else if (hasAcademy === 0) entry = 4;
    else {
      const p = workerPercentage(building, view.laborers ?? 0);
      entry = ((building.storedAmount ?? 0) < 1 ? 5 : 9) + (p >= 100 ? 0 : p >= 66 ? 1 : p >= 33 ? 2 : 3);
    }
    nodes.push(line(context, RECRUITER.group, entry, 90));
  }
  nodes.push(...await workersNodes(context, view));
  return nodes;
}

/**
 * State of a shipwright (ShipwrightState): idle, building a boat (with its progress line at y 62) or repairing; -1
 * draws no state line.
 * @param {object} context game context
 * @param {object} view window view
 * @param {object[]} nodes page nodes, given the progress line
 * @returns {Promise<number>} the state entry or -1
 */
async function shipwrightState(context, view, nodes) {
  const { building } = view;
  const order = building.boatOrder ?? 0;
  const stored = building.storedAmount ?? 0;
  switch (order & ORDER_KIND_MASK) {
    case OrderKind.Idle: {
      const needed = shipwrightBoatNeeded(view.state);
      if (needed === null) return 4;
      return stored < BOAT_WOOD && needed !== BoatType.Fishing ? 9 : -1;
    }
    case OrderKind.Building: {
      const progress = scaleValueToPercent(building.farmProgress ?? 0, BOAT_PROGRESS_SCALE).value;
      nodes.push(...await penLine(context, TEXT_X, 62, [
        { text: runText(context, SHIPWRIGHT.group, 2) },
        { number: progress, suffix: PERCENT_SUFFIX },
        { text: runText(context, SHIPWRIGHT.group, 3) },
      ], "Black"));
      return stored < BOAT_WOOD && (order & ORDER_TYPE_MASK) !== BoatType.Fishing ? 9 : 5;
    }
    case OrderKind.Repairing: return stored < 1 ? 10 : 6;
    default: return -1;
  }
}

/**
 * Shipwright (InfoMonumentsDrawShipwright): the wood stock, the no-road line or the state, and the workers block.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function shipwrightPage(context, view) {
  const { building } = view;
  const nodes = start(context, view, SHIPWRIGHT);
  const stock = building.storedAmount ?? 0;
  nodes.push(await resourceImage(context, RES.Wood, 30, 38));
  nodes.push(...await penLine(context, 58, 44, [
    { text: runText(context, SHIPWRIGHT.group, 7) },
    { amount: { value: stock < 1 ? 0 : stock, word: (plural) => runText(context, AMOUNT_GROUP, AMOUNT_ENTRY + (plural ? 1 : 0)) } },
  ], "Black"));
  if (!hasRoad(building)) nodes.push(noRoadNode(context, 62));
  else {
    const entry = await shipwrightState(context, view, nodes);
    if (entry >= 0) nodes.push(multiline(TEXT_X, 86, SHIPWRIGHT_STATE_WIDTH, [gameText(context, SHIPWRIGHT.group, entry)]));
  }
  nodes.push(...await workersNodes(context, view));
  return nodes;
}

/**
 * Dock (InfoMonumentsDrawDock): the trade state by whether a boat is in and the worker share.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function dockPage(context, view) {
  const { building } = view;
  const nodes = start(context, view, DOCK);
  if (!hasRoad(building)) nodes.push(noRoadNode(context, 56));
  else {
    const p = workerPercentage(building, view.laborers ?? 0);
    const entry = ((building.boatWalkerId ?? 0) === 0 ? 6 : 2) + (p < 1 ? 0 : p < 50 ? 1 : p < 75 ? 2 : 3);
    nodes.push(line(context, DOCK.group, entry, 56));
  }
  nodes.push(...await workersNodes(context, view));
  return nodes;
}

/**
 * Fishing wharf (InfoMonumentsDrawFishingWharf): the fish image, and the state of the halted fishing or the boat's
 * action; an unloading boat reports the sweep countdown.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function fishingWharfPage(context, view) {
  const { building, state } = view;
  const nodes = start(context, view, FISHING_WHARF);
  nodes.push(await resourceImage(context, RES.Fish, 10, 10));
  if (!hasRoad(building)) nodes.push(noRoadNode(context, 56));
  else {
    const boat = building.boatWalkerId ?? 0;
    let entry;
    if ((state.city?.resourcePermissions?.[FISH_RESOURCE] ?? 0) !== 0) entry = 9;
    else if (boat < 1) entry = 2;
    else {
      switch (state.walkers?.[boat]?.actionState) {
        case FishingBoatAction.sailing: entry = 3; break;
        case FishingBoatAction.fishing: entry = 4; break;
        case FishingBoatAction.toWharf: entry = 5; break;
        case FishingBoatAction.returning: entry = 7; break;
        case FishingBoatAction.unloading: entry = (state.sweepCountdown ?? 0) < 1 ? 6 : 10; break;
        default: entry = 8; break;
      }
    }
    nodes.push(line(context, FISHING_WHARF.group, entry, 56));
  }
  nodes.push(...await workersNodes(context, view));
  return nodes;
}

/**
 * Ferry landing (InfoMonumentsDrawFerry): no road, no linked landing, a linked landing without road, or a linked
 * landing without workers; a staffed linked landing draws no state line.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function ferryPage(context, view) {
  const { building, state } = view;
  const nodes = start(context, view, FERRY);
  if (!hasRoad(building)) nodes.push(noRoadNode(context, 60));
  else {
    const other = building.linkedFerryBuildingId ?? 0;
    let entry;
    if (other < 1) entry = 1;
    else if (!hasRoadAccessAt(state, state.buildings[other])) entry = 2;
    else entry = (state.buildings[other].numWorkers ?? 0) !== 0 ? -1 : 3;
    if (entry >= 0) nodes.push(line(context, FERRY.group, entry, 60));
  }
  nodes.push(...await workersNodes(context, view));
  return nodes;
}

/**
 * Harbour page entry point: dispatches on the building type like the native catalog.
 * @param {object} context game context
 * @param {object} view window view (state, building, type, heightBlocks, laborers)
 * @returns {Promise<object[]>} nodes
 */
export async function harborPage(context, view) {
  const { type } = view;
  if (ACADEMIES.has(type)) return academyPage(context, view);
  if (type === BuildingType.Recruiter) return recruiterPage(context, view);
  if (type === BuildingType.Shipwright) return shipwrightPage(context, view);
  if (DOCKS.has(type)) return dockPage(context, view);
  if (type === BuildingType.FishingWharf) return fishingWharfPage(context, view);
  if (type === BuildingType.FerryLanding) return ferryPage(context, view);
  return [];
}
