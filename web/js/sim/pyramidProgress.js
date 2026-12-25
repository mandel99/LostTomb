/**
 * Pyramid build progress report (native PyramidBuildProgressReport in game/monuments/PyramidProgress.c): the block and
 * preparation totals of a monument, the placed blocks, the work still to do, the frontier courses and the workers of
 * one pyramid. It feeds the monument info page, the pyramid progress band and the monument hurry of gods.js.
 *
 * Record fields read: buildingType, state, subtype, pyramidSizeVariant, pyramidWorkPhase, pyramidWorkRow,
 * pyramidWorkColumn, pyramidWorkerId, pyramidPrepMask, monumentStage and monumentRemainingBlocks (root). Walkers
 * are read from state.walkers (type, state, targetBuildingId).
 *
 * A worker counts as claiming a part by the native claim test (pyramidWorkerClaimActive, which clears a stale claim as
 * the native does); waiting masons and bricklayers feed the waiting and material counts. A zero denominator gives 0
 * instead of the native abort.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { pyramidWorkerClaimActive, linkedWorkerActive, BricklayerAction, StonemasonAction } from "./pyramidWorkerSelection.js";
import { detachFromTile, ensureTileChain } from "./tileChain.js";
import { PyramidStyle, pyramidBlockTotal, pyramidPartCount, pyramidPartLayout } from "./pyramidPlacement.js";

/** Mask of one byte of a stage field (native uint8 casts). */
const BYTE_MASK = 255;
/** Blocks of a full layer and of a half layer of the bent pyramid (native Pyramid54FullLayerUnits, HalfLayerUnits). */
const FULL_LAYER_UNITS = 6;
const HALF_LAYER_UNITS = 3;
/** Share of the monument's percent that the construction takes (native Pyramid54BuildingPercent), and the rest. */
const BUILDING_PERCENT = 95;
const CONSTRUCTION_PERCENT_BASE = 5;
/** Stones per waiting worker in the material counts (native materialMain/materialCasing factor). */
const MATERIAL_PER_WORKER = 200;
/** Stage at which the preparation counts as complete on one part (native PrepDone stage 11). */
const PREP_COMPLETE_STAGE = 11;
/** Work of the preparation stages: stage 4 counts the quadrant weight; stages 6 to 10 add their level work. */
const LEVEL_WORK = Object.freeze({ 5: 5, 6: 5, 7: 9, 8: 13, 9: 17, 10: 21 });
const QUADRANT_WEIGHTS = Object.freeze([0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4]);
/** Layer totals by size variant (native infoLayerCounts, infoBentLayerCounts, infoMastabaLayerCounts). */
const LAYER_COUNTS = Object.freeze([12, 18, 24, 30, 36]);
const BENT_LAYER_COUNTS = Object.freeze([9, 12, 18, 0, 0]);
const MASTABA_LAYER_COUNTS = Object.freeze([6, 6, 12]);
/** Casing totals of the bent pyramid by size variant (native infoBentCasingTotals). */
const BENT_CASING_TOTALS = Object.freeze([84, 168, 336]);
/** Preparation totals by size variant (native infoPrepTotals, infoMastabaPrepTotals). */
const PREP_TOTALS = Object.freeze([401, 901, 1601, 2501, 3601]);
const MASTABA_PREP_TOTALS = Object.freeze([50, 126, 180]);
/** One-layer flags of the bent pyramid: six layers per size variant (native pyramidBentInitial halfLayers). */
const BENT_HALF_LAYERS = Object.freeze([
  0, 1, 0, 0, 0, 0,
  0, 1, 1, 0, 0, 0,
  0, 0, 1, 1, 0, 0,
  0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0,
]);
/** Bent layer slots per size variant of the one-layer flag table. */
const BENT_LAYERS_PER_VARIANT = 6;
/** Walker type ids (walker/WalkerTypeIds.h). */
const WalkerType = Object.freeze({
  carpenter: 79, bricklayer: 80, stoneMason: 81, laborer: 85, sledPuller: 96,
});
/** Walker types that the monument hurry may remove. */
const HURRY_WALKER_TYPES = Object.freeze(new Set([WalkerType.stoneMason, WalkerType.carpenter, WalkerType.bricklayer, WalkerType.sledPuller]));
/** Unset value of the hurry's smallest remaining work (native NoLimit). */
const NO_LIMIT = 2147483647;
/** Band limits of the pyramid progress (native PyramidProgressBand): below 50 percent is band 2, below 75 is band 1. */
const BAND_LOW_PERCENT = 50;
const BAND_HIGH_PERCENT = 75;

/**
 * Empty pyramid progress report (all counts 0).
 * @returns {Object} report with the native field names in camelCase
 */
export function emptyPyramidReport() {
  return {
    phase: 0, phasePercent: 0, percent: 0, prepTotal: 0, prepDone: 0, prepMinStage: 0, prepMaxStage: 0,
    phaseDone: 0, height: 0, heightNext: 0, layerCount: 0, mainTotal: 0, casingTotal: 0, mainPlaced: 0,
    casingPlaced: 0, mainRemaining: 0, casingRemaining: 0, frontierMain: 0, frontierCasing: 0, waiting: 0,
    waitingMain: 0, waitingCasing: 0, materialMain: 0, materialCasing: 0, carpenters: 0, bricklayers: 0,
    stonemasons: 0, laborers: 0, blockWorkers: 0,
  };
}

/**
 * Integer division that truncates toward zero, with 0 for a zero denominator.
 * @param {number} numerator dividend
 * @param {number} denominator divisor
 * @returns {number} the truncated quotient, 0 when the divisor is 0
 */
function divide(numerator, denominator) {
  return denominator === 0 ? 0 : Math.trunc(numerator / denominator);
}

/**
 * Bent-layer flag of a size variant and layer (native bentHalfLayerBytes; bytes past the table read as 0).
 * @param {number} size size variant
 * @param {number} layer layer index, 0 to 255
 * @returns {boolean} true when the layer is a half layer
 */
export function isHalfLayer(size, layer) {
  return (BENT_HALF_LAYERS[size * BENT_LAYERS_PER_VARIANT + layer] ?? 0) !== 0;
}

/**
 * Blocks of one bent layer (native Pyramid54BentLayerUnits).
 * @param {number} size size variant
 * @param {number} layer layer index
 * @returns {number} 3 for a half layer, else 6
 */
function bentLayerUnits(size, layer) {
  return isHalfLayer(size, layer) ? HALF_LAYER_UNITS : FULL_LAYER_UNITS;
}

/**
 * Blocks of the first layers of a bent pyramid part (native Pyramid54BentUnits).
 * @param {number} size size variant
 * @param {number} layers number of layers
 * @returns {number} total blocks of those layers
 */
function bentUnits(size, layers) {
  let total = 0;
  for (let layer = 0; layer < layers; layer++) total += bentLayerUnits(size, layer);
  return total;
}

/**
 * Casing blocks of a monument style and size (native Pyramid54CasingBlocks); 0 when the style has no casing.
 * @param {number} style PyramidStyle value
 * @param {number} size size variant
 * @returns {number} casing blocks
 */
function casingBlocks(style, size) {
  if (style === PyramidStyle.bent) return BENT_CASING_TOTALS[size] ?? 0;
  if (style === PyramidStyle.mudbrick || style === PyramidStyle.pyramid) return pyramidPartCount(style, size) * FULL_LAYER_UNITS;
  return 0;
}

/**
 * Preparation total of a style and size (native prepTotal by style).
 * @param {number} style PyramidStyle value
 * @param {number} size size variant
 * @returns {number} preparation total, 0 for an unknown style
 */
function preparationTotal(style, size) {
  if (style >= PyramidStyle.bent && style <= PyramidStyle.pyramid) return PREP_TOTALS[size] ?? 0;
  if (style === PyramidStyle.mastaba) return MASTABA_PREP_TOTALS[size] ?? 0;
  return 0;
}

/**
 * Layer count of a monument (native layerCounts, bentLayerCounts or mastabaLayerCounts by style).
 * @param {number} style PyramidStyle value
 * @param {number} size size variant
 * @returns {number} layer count
 */
function layerCountOf(style, size) {
  if (style === PyramidStyle.bent) return BENT_LAYER_COUNTS[size] ?? 0;
  if (style === PyramidStyle.mastaba) return MASTABA_LAYER_COUNTS[size] ?? 0;
  return LAYER_COUNTS[size] ?? 0;
}

/**
 * Collects the frontier parts of a monument: the parts whose work is furthest along (native PyramidCollectWorkPieces).
 * @param {Array<Object>} buildings building records by id
 * @param {number} buildingId a part of the monument
 * @param {number} style PyramidStyle value
 * @param {number} size size variant
 * @returns {number[]} ids of the frontier parts (empty when none)
 */
export function collectFrontierParts(buildings, buildingId, style, size) {
  const root = buildingId - (buildings[buildingId].subtype ?? 0);
  const count = pyramidPartCount(style, size);
  const frontier = [];
  let best = 0;
  for (let current = root; current < root + count; current++) {
    const candidate = buildings[current];
    const phase = candidate.pyramidWorkPhase ?? 0;
    const column = candidate.pyramidWorkColumn ?? 0;
    const row = candidate.pyramidWorkRow ?? 0;
    if (phase !== 0 && (column === 0 || style === PyramidStyle.stepped || style === PyramidStyle.mastaba)) continue;
    if (best !== 0) {
      const previous = buildings[best];
      const oldPhase = previous.pyramidWorkPhase ?? 0;
      const oldColumn = previous.pyramidWorkColumn ?? 0;
      const oldRow = previous.pyramidWorkRow ?? 0;
      if (phase !== oldPhase) {
        if (phase !== 0) continue;
      } else if (phase !== 0) {
        if (row < oldRow || (row === oldRow && column < oldColumn)) continue;
        if (row === oldRow && column === oldColumn) {
          frontier.push(current);
          continue;
        }
      } else {
        if (row > oldRow || (row === oldRow && column > oldColumn)) continue;
        if (row === oldRow && column === oldColumn) {
          frontier.push(current);
          continue;
        }
      }
    }
    frontier.length = 0;
    best = current;
    frontier.push(current);
  }
  return frontier;
}

/**
 * Whether a part still has blocks to lay or take down (native PyramidPieceHasPendingWork).
 * @param {Array<Object>} buildings building records by id
 * @param {number} partId part id
 * @param {number} style PyramidStyle value
 * @returns {boolean} true when the part has pending work
 */
export function partHasPendingWork(buildings, partId, style) {
  const part = buildings[partId];
  const row = part.pyramidWorkRow ?? 0;
  const height = (part.monumentStage ?? 0) & BYTE_MASK;
  if (row >= height) return false;
  let columns = FULL_LAYER_UNITS;
  if (style === PyramidStyle.bent) columns = isHalfLayer(part.pyramidSizeVariant ?? 0, row) ? HALF_LAYER_UNITS : FULL_LAYER_UNITS;
  else if (style === PyramidStyle.mastaba && part.subtype === 0) columns = 1;
  return (part.pyramidWorkColumn ?? 0) !== columns || row + 1 !== height;
}

/**
 * Whether a part's worker is actively working the part (native PyramidWorkerClaimActive).
 * @param {Object} state city state with buildings and walkers
 * @param {number} partId part id
 * @returns {boolean} true when the claim of the part's worker is active
 */
function claimIsActive(state, partId) {
  const workerId = state.buildings[partId].pyramidWorkerId ?? 0;
  if (!workerId || !state.walkers?.[workerId]) return false;
  return pyramidWorkerClaimActive(state, partId);
}

/**
 * Counts a waiting mason or bricklayer that no laborer serves (native Pyramid54WaitingWorker).
 * @param {Object} state city state with buildings and walkers
 * @param {Object} report report being built
 * @param {{partId: number, workerId: number, style: number, casing: number}} site part, worker, style and casing blocks
 * @returns {void}
 */
function addWaitingWorker(state, report, site) {
  const leader = state.walkers[site.workerId].leadingWalkerId ?? 0;
  if (leader && linkedWorkerActive(state, leader, site.workerId)) return;
  report.waiting += 1;
  if (!partHasPendingWork(state.buildings, site.partId, site.style) && site.casing) report.waitingCasing += 1;
  else report.waitingMain += 1;
}

/**
 * Adds one part's totals (native Pyramid54Totals).
 * @param {Object} report report being built
 * @param {Object} part part record
 * @param {{style: number, size: number, index: number, layers: number, casing: number}} info style, size, part index,
 *   layer count and the casing blocks of the monument (0 when it has no casing)
 * @returns {void}
 */
function addTotals(report, part, info) {
  const { style, size, index, layers, casing } = info;
  if (style === PyramidStyle.mastaba && index === 0) {
    report.mainTotal += 1;
  } else if (style === PyramidStyle.bent) {
    report.mainTotal += bentUnits(size, layers);
    report.casingTotal += bentLayerUnits(size, (part.monumentStage ?? 0) & BYTE_MASK);
  } else {
    report.mainTotal += layers * FULL_LAYER_UNITS;
    if (casing) report.casingTotal += FULL_LAYER_UNITS;
    else report.mainTotal += FULL_LAYER_UNITS;
  }
}

/**
 * Counts a part's worker into the report (native Pyramid54Workers).
 * @param {Object} state city state with buildings and walkers
 * @param {Object} report report being built
 * @param {number} partId part id
 * @param {{style: number, casing: number}} site monument style and casing blocks
 * @returns {void}
 */
function addWorkers(state, report, partId, site) {
  const workerId = state.buildings[partId].pyramidWorkerId ?? 0;
  if (!workerId) return;
  const walker = state.walkers?.[workerId];
  if (!walker || !claimIsActive(state, partId)) return;
  switch (walker.type) {
    case WalkerType.carpenter:
      report.carpenters += 1;
      break;
    case WalkerType.bricklayer:
      report.bricklayers += 1;
      report.blockWorkers += 1;
      if (walker.actionState === BricklayerAction.waiting) addWaitingWorker(state, report, { partId, workerId, ...site });
      break;
    case WalkerType.stoneMason:
      report.stonemasons += 1;
      report.blockWorkers += 1;
      if (walker.actionState === StonemasonAction.waiting) addWaitingWorker(state, report, { partId, workerId, ...site });
      break;
    case WalkerType.laborer:
      report.laborers += 1;
      break;
    default:
      break;
  }
}

/**
 * Preparation phase of the report (native Pyramid54Preparation): the levelling stages of every part.
 * @param {Object} state city state
 * @param {Object} report report being built
 * @param {{root: number, style: number, size: number, casing: number, count: number}} site monument description
 * @returns {void}
 */
function addPreparation(state, report, site) {
  const { root, style, size, casing, count } = site;
  report.phase = 1;
  report.prepMinStage = 999;
  for (let index = 0; index < count; index++) {
    const partId = root + index;
    const part = state.buildings[partId];
    const before = (part.pyramidWorkPhase ?? 0) & BYTE_MASK;
    const mask = part.pyramidPrepMask ?? 0;
    let work = 0;
    if (before > report.prepMaxStage) report.prepMaxStage = before;
    if (before < report.prepMinStage) report.prepMinStage = before;
    if (part.pyramidWorkerId && state.walkers?.[part.pyramidWorkerId]?.type === WalkerType.laborer && claimIsActive(state, partId)) {
      report.laborers += 1;
    }
    if (before === 4) work = QUADRANT_WEIGHTS[mask];
    else if (before === 5) work = LEVEL_WORK[5];
    else if (LEVEL_WORK[before] !== undefined) work = QUADRANT_WEIGHTS[mask] + LEVEL_WORK[before];
    report.prepDone += work;
  }
  if (report.prepMaxStage === PREP_COMPLETE_STAGE) report.prepDone += 1;
  report.phasePercent = divide(report.prepDone * 100, report.prepTotal);
  report.percent = divide(report.phasePercent * 5, 100);
  for (let index = 0; index < count; index++) {
    const partId = root + index;
    const layers = pyramidPartLayout(style, size, index)?.layers ?? 0;
    addTotals(report, state.buildings[partId], { style, size, index, layers, casing });
  }
}

/**
 * Construction phase of the report (native Pyramid54Construction): the placed blocks, the frontier and the workers.
 * @param {Object} state city state
 * @param {Object} report report being built
 * @param {{root: number, style: number, size: number, blocks: number, casing: number, count: number,
 *   prepTotal: number}} site monument description
 * @returns {void}
 */
function addConstruction(state, report, site) {
  const { root, style, size, blocks, casing, count, prepTotal } = site;
  const buildings = state.buildings;
  const rootRecord = buildings[root];
  report.prepDone = prepTotal;
  const frontier = collectFrontierParts(buildings, root, style, size);
  const first = buildings[frontier.length ? frontier[0] : root];
  report.height = (first.pyramidWorkColumn ?? 0) + (first.pyramidWorkRow ?? 0) * 6;
  report.heightNext = report.height + 1;
  report.layerCount = layerCountOf(style, size);
  if (frontier.length === 0) {
    report.phase = 4;
    report.phasePercent = 100;
    report.percent = 100;
  } else {
    const remaining = rootRecord.monumentRemainingBlocks ?? 0;
    let phaseBlocks;
    let phaseTotal;
    if (!first.pyramidWorkPhase) {
      report.phase = 2;
      phaseBlocks = blocks;
      phaseTotal = blocks - casing;
    } else {
      report.phase = 3;
      phaseBlocks = casing;
      phaseTotal = casing;
    }
    report.phasePercent = divide((phaseBlocks - remaining) * 100, phaseTotal);
    report.percent = divide((blocks - remaining) * BUILDING_PERCENT, blocks) + CONSTRUCTION_PERCENT_BASE;
  }
  for (let index = 0; index < count; index++) {
    const partId = root + index;
    const layers = pyramidPartLayout(style, size, index)?.layers ?? 0;
    const part = buildings[partId];
    if (!part.pyramidWorkPhase) {
      const completed = Math.max(0, Math.min(part.pyramidWorkRow ?? 0, layers));
      if (style === PyramidStyle.bent) report.mainPlaced += bentUnits(size, completed);
      else if (style !== PyramidStyle.mastaba || index !== 0) report.mainPlaced += completed * FULL_LAYER_UNITS;
      if ((part.pyramidWorkRow ?? 0) < ((part.monumentStage ?? 0) & BYTE_MASK) || !casing) report.mainPlaced += part.pyramidWorkColumn ?? 0;
      else report.casingPlaced += part.pyramidWorkColumn ?? 0;
    } else if (style === PyramidStyle.bent) {
      report.mainPlaced += bentUnits(size, layers);
      report.casingPlaced += bentLayerUnits(size, part.pyramidWorkRow ?? 0);
    } else if (style === PyramidStyle.mastaba && index === 0) {
      report.mainPlaced += 1;
    } else {
      report.mainPlaced += layers * FULL_LAYER_UNITS;
      if (casing) report.casingPlaced += FULL_LAYER_UNITS;
      else report.mainPlaced += FULL_LAYER_UNITS;
    }
    addTotals(report, part, { style, size, index, layers, casing });
    addWorkers(state, report, partId, { style, casing });
  }
  if (report.phase === 2) {
    for (const partId of frontier) {
      if (!partHasPendingWork(buildings, partId, style) && casing) report.frontierCasing += 1;
      else report.frontierMain += 1;
    }
  }
}

/**
 * Builds the progress report of one pyramid part's monument (native PyramidBuildProgressReport): the report of the
 * monument the part belongs to, with the totals halved as the native block counts are.
 * @param {{buildings: Array<Object>, walkers?: Array<Object>, pyramidStyle?: number}} state city state
 * @param {number} buildingId id of a pyramid part record
 * @returns {Object} the report (see emptyPyramidReport); all zero when the record is not a pyramid part
 */
export function pyramidBuildProgressReport(state, buildingId) {
  const report = emptyPyramidReport();
  const building = state.buildings?.[buildingId];
  if (!building || building.buildingType !== BuildingType.Pyramid) return report;
  const style = state.pyramidStyle ?? 0;
  const root = buildingId - (building.subtype ?? 0);
  const rootRecord = state.buildings[root];
  const size = rootRecord.pyramidSizeVariant ?? 0;
  const prepTotal = preparationTotal(style, size);
  const blocks = pyramidBlockTotal(style, size);
  const casing = casingBlocks(style, size);
  const count = pyramidPartCount(style, size);
  report.prepTotal = prepTotal;
  // The casing block count is both the flag of a cased monument and the size of its casing phase.
  const site = { root, style, size, blocks, casing, count, prepTotal };
  if ((rootRecord.pyramidWorkPhase ?? 0) >= 2) addPreparation(state, report, site);
  else addConstruction(state, report, site);
  report.mainRemaining = divide(report.mainTotal - report.mainPlaced, 2);
  report.casingRemaining = divide(report.casingTotal - report.casingPlaced, 2);
  report.mainTotal = divide(report.mainTotal, 2);
  report.casingTotal = divide(report.casingTotal, 2);
  report.mainPlaced = divide(report.mainPlaced, 2);
  report.casingPlaced = divide(report.casingPlaced, 2);
  report.frontierMain = divide(report.frontierMain, 2);
  report.frontierCasing = divide(report.frontierCasing, 2);
  report.materialMain = report.waitingMain * MATERIAL_PER_WORKER;
  report.materialCasing = report.waitingCasing * MATERIAL_PER_WORKER;
  return report;
}

/**
 * Highest building id in use for the scans (state.highestBuildingId, else the last record).
 * @param {{buildings: Array<Object>, highestBuildingId?: number}} state city state
 * @returns {number} highest building id
 */
function highestBuildingIdOf(state) {
  return state.highestBuildingId ?? state.buildings.length - 1;
}

/**
 * Progress band of the most advanced pyramid (native PyramidProgressBand): 2 below 50 percent, 1 below 75 percent,
 * else 0. The first in-use pyramid with the largest size variant is the one measured.
 * @param {Object} state city state
 * @returns {number} the band, 0 when the scenario has no pyramid style or no pyramid is in use
 */
export function pyramidProgressBand(state) {
  if (!(state.pyramidStyle >= PyramidStyle.bent && state.pyramidStyle <= PyramidStyle.mastaba)) return 0;
  let best = -1;
  let bestId = 0;
  const top = highestBuildingIdOf(state);
  for (let id = 1; id <= top; id++) {
    const b = state.buildings[id];
    if (b && b.state === BuildingState.InUse && b.buildingType === BuildingType.Pyramid && best < (b.pyramidSizeVariant ?? 0)) {
      bestId = id;
      best = b.pyramidSizeVariant ?? 0;
    }
  }
  if (best < 0) return 0;
  const percent = pyramidBuildProgressReport(state, bestId).percent;
  if (percent < BAND_LOW_PERCENT) return 2;
  if (percent < BAND_HIGH_PERCENT) return 1;
  return 0;
}

/** Action of a dying walker (native WalkerActionDying); its own update then ends it and releases its building slots. */
const WALKER_ACTION_DYING = 4;

/**
 * Kills a worker of a monument hurry: it takes the dying action and leaves the walker list of its tile.
 * @param {Object} state city state with grids and walkers
 * @param {Object} walker walker record
 * @returns {void}
 */
function removeHurriedWalker(state, walker) {
  walker.actionState = WALKER_ACTION_DYING;
  const chain = ensureTileChain(state);
  if (chain) detachFromTile(chain, walker);
}

/**
 * Pyramid hurry (native MonumentHurryWork): removes the workers that would be left without a part and records the
 * smallest remaining work in state.pyramidSpeedupActive (native pyramidHurryFlag, the active byte) and
 * state.pyramidSpeedupCountdown (native pyramidHurryParts, the speedup countdown cell).
 * @param {Object} state city state with buildings, walkers and pyramidStyle
 * @param {number} months months the hurry lasts (1 for a minor blessing; a major blessing gives 2 at band 2 and 1 otherwise)
 * @param {function(Object, number): boolean} isReady whether a pyramid is ready to be finished (pyramidReadyForCompletion of
 *   monumentScore.js, passed in because that module builds on this one)
 * @returns {void}
 */
export function monumentHurryWork(state, months, isReady) {
  const style = state.pyramidStyle ?? 0;
  const top = highestBuildingIdOf(state);
  const walkers = state.walkers ?? [];
  let best = NO_LIMIT;
  let id = 1;
  while (id < top) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || b.buildingType !== BuildingType.Pyramid) {
      id += 1;
      continue;
    }
    const variant = b.pyramidSizeVariant ?? 0;
    const parts = pyramidPartCount(style, variant);
    for (let walkerId = 1; walkerId < walkers.length; walkerId++) {
      const walker = walkers[walkerId];
      if (!walker || walker.state === WalkerState.Unused) continue;
      if (walker.type === WalkerType.laborer) {
        if ((walker.entertainmentBuildingId ?? 0) < id) continue;
      } else if (!HURRY_WALKER_TYPES.has(walker.type)) {
        continue;
      }
      if ((walker.entertainmentBuildingId ?? 0) < parts + id) removeHurriedWalker(state, walker);
    }
    let remaining = NO_LIMIT;
    if ((b.pyramidWorkPhase ?? 0) < 2) {
      if (!isReady(state, id)) remaining = parts * months;
    } else {
      const report = pyramidBuildProgressReport(state, id);
      remaining = (report.prepTotal - report.prepDone) + 1;
      const limit = parts * months * 2;
      if (limit < remaining) remaining = limit;
    }
    if (remaining < best) best = remaining;
    id += Math.max(1, parts);
  }
  if (top > 1 && best !== NO_LIMIT) {
    state.pyramidSpeedupActive = 1;
    state.pyramidSpeedupCountdown = best;
  }
}
