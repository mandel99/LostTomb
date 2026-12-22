/**
 * Pyramid worker selection: the frontier helpers (layout pairs, next work piece, claim test, frontier sort), the piece
 * selection of a stone mason or bricklayer, the ramp walk, the stonemason arrival at a piece and the laborer-side pairing
 * with a waiting mason. All of them act on the monument travel fields of the walker record (monumentTravel.js).
 * Original owners: game/monuments/PyramidWorkers.c (PyramidWorkerSelectPiece, PyramidWalkerWalkOnRamp,
 * PyramidStonemasonArrivePart, PyramidFindWaitingMason, PyramidLaborerDeliverBlock, PyramidLaborerPairWithMason),
 * game/monuments/Stages.c (MonumentFindLayoutPair, PyramidFindPairedWorkPiece, PyramidPartIsPairSecond,
 * PyramidPairWaitingMason, PyramidNextWorkPiece), game/monuments/PyramidClaim.c (PyramidWorkerClaimActive),
 * game/monuments/PyramidFrontierSort.c (PyramidSortWorkList, PyramidFrontierCompare) and game/core/CrtQsort.c.
 *
 * Notes on the original:
 * - PyramidPairWaitingMason reads the building's walker slot (the walkerId word), not pyramidWorkerId; the port keeps it.
 * - A walker that changes tile moves in the city tile chain (monumentTravel.js tileChainSteps); options.detach and
 *   options.attach replace those steps when given.
 * - The loop of the stonemason arrival is bounded by ARRIVAL_STEP_LIMIT (the native loop ends when the walk around the
 *   work ring returns to the first piece; the bound only stops a ring that never returns).
 */
import { BuildingType } from "./buildMenu.js";
import { WalkerState } from "./cityState.js";
import { PyramidStyle, pyramidPartCount } from "./pyramidPlacement.js";
import { collectFrontierParts, partHasPendingWork } from "./pyramidProgress.js";
import { pyramidAvailableWorkerSlot } from "./pyramidCrew.js";
import {
  PYRAMID_WORK_SELECTION, MASTABA_WORK_SELECTION, PYRAMID_WORK_SEGMENTS, MASTABA_PAIRS, PYRAMID_PAIRS,
} from "./pyramidWorkTables.js";
import {
  beginMonumentTravel, advanceMonumentTravel, snapMonumentWalkerToTarget, MonumentWalkMode, tileChainSteps,
} from "./monumentTravel.js";

/** Walker type ids (walker/WalkerTypeIds.h). */
export const WorkerType = Object.freeze({ carpenter: 79, bricklayer: 80, stoneMason: 81, laborer: 85 });

/** Carpenter action states (walker/WalkerActionIds.h CarpenterAction). */
export const CarpenterAction = Object.freeze({
  roaming: 8, goingToSite: 9, working: 10, headingHome: 11, onRamp: 12, returningToRoute: 13,
});

/** Bricklayer action states (walker/WalkerActionIds.h BricklayerAction). */
export const BricklayerAction = Object.freeze({
  roaming: 8, goingHome: 9, goingToSite: 10, waiting: 11, working: 12, onRamp: 13, selectingPiece: 14, travelling: 15,
});

/** Stonemason action states (walker/WalkerActionIds.h StonemasonAction). */
export const StonemasonAction = Object.freeze({
  roaming: 8, goingToSite: 9, waiting: 10, working: 11, goingHome: 12, onRamp: 13, selectingPiece: 14, travelling: 15,
  arrivingAtPiece: 16,
});

/** Laborer action states a pyramid worker looks at (walker/WalkerActionIds.h LaborerAction). */
export const LaborerPyramidAction = Object.freeze({
  goingToStorage: 15, atStorage: 16, haulingToPyramid: 17, waitingForMason: 18, onPyramidRamp: 19,
  travellingOnPyramid: 20, crossingToLevel: 21, waitingOnLevel: 22, resting: 29, waitingForTeam: 30,
});

/** Ferry action states a walker returns from through actionStateBeforeWait (walker/WalkerActionIds.h). */
const FerryAction = Object.freeze({ onFerry: 6, waitingForFerry: 7 });

/** Rows of the ramp walk selection per size variant: pyramid 60, mastaba 16 (native PyramidWorkerSelectPiece count). */
const PYRAMID_SELECTION_ROWS = 60;
const MASTABA_SELECTION_ROWS = 16;
/** Work positions per row of a part (native column + row * 6). */
const COLUMNS_PER_ROW = 6;
/** Upper bound of the work ring walk of the stonemason arrival. */
const ARRIVAL_STEP_LIMIT = 4096;

/**
 * Flat rows of the selection tables as the native words follow each other: the five pyramid rows of 60 entries, then the
 * mastaba rows of 16 entries. A walk past the end of a row reads the next row, as in the native table.
 */
const SELECTION_FLAT = Object.freeze([...PYRAMID_WORK_SELECTION.flat(), ...MASTABA_WORK_SELECTION.flat()]);
/** Index in SELECTION_FLAT where the mastaba rows start. */
const MASTABA_SELECTION_START = PYRAMID_WORK_SELECTION.length * PYRAMID_SELECTION_ROWS;

/**
 * One entry of the work selection table of a size variant.
 * @param {number} style PyramidStyle value of the monument
 * @param {number} kind size variant
 * @param {number} row entry index within the variant's rows (a walk past the end reads the next row)
 * @returns {number[]} [part offset, position], or [-1, 0] past the table
 */
export function workSelectionEntry(style, kind, row) {
  const index = style === PyramidStyle.mastaba
    ? MASTABA_SELECTION_START + kind * MASTABA_SELECTION_ROWS + row
    : kind * PYRAMID_SELECTION_ROWS + row;
  return SELECTION_FLAT[index] ?? [-1, 0];
}

/**
 * Number of selection rows per size variant of a style.
 * @param {number} style PyramidStyle value
 * @returns {number} 16 for the mastaba, 60 otherwise
 */
function selectionRowCount(style) {
  return style === PyramidStyle.mastaba ? MASTABA_SELECTION_ROWS : PYRAMID_SELECTION_ROWS;
}

/**
 * Grid cell contents: the building id on a tile.
 * @param {{grids: {buildingIds: ArrayLike<number>}}} state city state
 * @param {number} cell grid index
 * @returns {number} building id (0 for none)
 */
function buildingAt(state, cell) {
  return state.grids.buildingIds[cell];
}

/**
 * Pyramid style of the city.
 * @param {{pyramidStyle?: number}} state city state
 * @returns {number} PyramidStyle value
 */
function styleOf(state) {
  return state.pyramidStyle ?? 0;
}

/**
 * Collects the frontier parts of the monument a part belongs to (native PyramidCollectWorkPieces).
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {number} buildingId any part of the monument
 * @returns {number[]} frontier part ids in collection order
 */
export function collectWorkPieces(state, buildingId) {
  return collectFrontierParts(state.buildings, buildingId, styleOf(state), state.buildings[buildingId].pyramidSizeVariant);
}

/**
 * Layout pairs of the monument size of a part (native regularPairs or styleFivePairs row).
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {number} buildingId part id
 * @returns {ReadonlyArray<ReadonlyArray<number>>} the [left, right] pairs of its size variant
 */
function pairsOf(state, buildingId) {
  const variant = state.buildings[buildingId].pyramidSizeVariant;
  return (styleOf(state) === PyramidStyle.mastaba ? MASTABA_PAIRS : PYRAMID_PAIRS)[variant] ?? [];
}

/**
 * The part paired with a part in the layout (native MonumentFindLayoutPair).
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {number} buildingId part id
 * @returns {number} the paired part id, or -1 when the part has no pair
 */
export function findLayoutPair(state, buildingId) {
  const part = state.buildings[buildingId].subtype;
  const root = buildingId - part;
  for (const [left, right] of pairsOf(state, buildingId)) {
    if (left < 0) break;
    if (right === part) return root + left;
    if (left === part) return root + right;
  }
  return -1;
}

/**
 * Finds the paired part of a part in the frontier (native PyramidFindPairedWorkPiece).
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {number} buildingId part id
 * @param {number[]} frontier frontier part ids
 * @returns {{piece: number, secondSide: number}} the frontier part carrying the pair's subtype (-1 when none) and 1 when the
 *   asked part is the right side of its pair
 */
export function findPairedWorkPiece(state, buildingId, frontier) {
  const part = state.buildings[buildingId].subtype;
  let target = 0;
  let side = 0;
  let found = false;
  for (const [left, right] of pairsOf(state, buildingId)) {
    if (left < 0) break;
    if (part === right) {
      target = left;
      side = 1;
      found = true;
      break;
    }
    if (part === left) {
      target = right;
      side = 0;
      found = true;
      break;
    }
  }
  if (!found) return { piece: -1, secondSide: 0 };
  for (const candidate of frontier) {
    if (state.buildings[candidate].subtype === target) return { piece: candidate, secondSide: side };
  }
  return { piece: -1, secondSide: 0 };
}

/**
 * Whether a part is the second side of its pair in the frontier (native PyramidPartIsPairSecond).
 * @param {Object} state city state
 * @param {number} buildingId part id
 * @param {number[]} frontier frontier part ids
 * @returns {boolean} true when a pair exists and the part is its right side
 */
export function partIsPairSecond(state, buildingId, frontier) {
  const found = findPairedWorkPiece(state, buildingId, frontier);
  return found.piece >= 1 && found.secondSide !== 0;
}

/**
 * The walker that waits on a part's pair (native PyramidPairWaitingMason).
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId part id
 * @param {number[]} frontier frontier part ids
 * @returns {number} the waiting walker id, 0 when the pair holds none, -1 when the part has no paired piece
 */
export function pairWaitingMason(state, buildingId, frontier) {
  const { piece } = findPairedWorkPiece(state, buildingId, frontier);
  if (piece < 1) return -1;
  const walkerId = state.buildings[piece].pyramidWorkerId ?? 0;
  if (walkerId !== 0) {
    const walker = state.walkers[walkerId];
    if (walker.type === WorkerType.bricklayer) return walker.actionState === BricklayerAction.waiting ? walkerId : 0;
    if (walker.type === WorkerType.stoneMason) return walker.actionState === StonemasonAction.selectingPiece ? walkerId : 0;
  }
  return 0;
}

/**
 * Next part of the work ring around the monument (native PyramidNextWorkPiece).
 * @param {Object} state city state with buildings
 * @param {number} buildingId part id
 * @returns {number} the next part id (the same part when no segment holds it)
 */
export function nextWorkPiece(state, buildingId) {
  const part = state.buildings[buildingId].subtype;
  const root = buildingId - part;
  for (const [low, descendingEnd, ascendingStart, high] of PYRAMID_WORK_SEGMENTS) {
    if (part < low || part > high) continue;
    if (part >= low && part <= descendingEnd) {
      return part === low ? root + descendingEnd + 1 : buildingId - 1;
    }
    if (part >= ascendingStart && part <= high) {
      return part === high ? root + ascendingStart - 1 : buildingId + 1;
    }
    return buildingId + ((part & 1) !== 0 ? -2 : 2);
  }
  return buildingId;
}

/**
 * The action state of a walker with the ferry states resolved to the state before the wait.
 * @param {{actionState: number, actionStateBeforeWait: number}} walker walker record
 * @returns {number} action state
 */
function effectiveAction(walker) {
  const state = walker.actionState;
  return state === FerryAction.onFerry || state === FerryAction.waitingForFerry ? walker.actionStateBeforeWait : state;
}

/**
 * Whether the worker that holds a part still works on it, clearing the claim when it does not (native
 * PyramidWorkerClaimActive).
 * @param {Object} state city state with buildings, walkers and grids
 * @param {number} buildingId part id
 * @returns {boolean} true when the claim is active
 */
export function pyramidWorkerClaimActive(state, buildingId) {
  const part = state.buildings[buildingId];
  const workerId = part.pyramidWorkerId;
  if (!workerId) return false;
  const walker = state.walkers[workerId];
  const clear = () => {
    part.pyramidWorkerId = 0;
    return false;
  };
  if (walker.state === WalkerState.Unused) return clear();
  const action = effectiveAction(walker);
  switch (walker.type) {
    case WorkerType.carpenter:
      return action === CarpenterAction.goingToSite || action === CarpenterAction.onRamp || action === CarpenterAction.working;
    case WorkerType.bricklayer:
      return action === BricklayerAction.goingToSite || action === BricklayerAction.onRamp
        || action === BricklayerAction.travelling || action === BricklayerAction.working
        || action === BricklayerAction.selectingPiece || action === BricklayerAction.waiting;
    case WorkerType.stoneMason:
      if (pyramidAvailableWorkerSlot(state.buildings, buildingId, styleOf(state)) !== 0) return clear();
      if (action === StonemasonAction.goingToSite || action === StonemasonAction.onRamp
        || action === StonemasonAction.travelling || action === StonemasonAction.working
        || action === StonemasonAction.selectingPiece || action === StonemasonAction.arrivingAtPiece) return true;
      if (action === StonemasonAction.waiting) {
        return buildingAt(state, walker.destinationGridOffset) === buildingId ? true : clear();
      }
      return false;
    case WorkerType.laborer:
      return action === LaborerPyramidAction.goingToStorage || action === LaborerPyramidAction.atStorage
        || action === LaborerPyramidAction.haulingToPyramid || action === LaborerPyramidAction.waitingForTeam
        || action === LaborerPyramidAction.waitingForMason || action === LaborerPyramidAction.onPyramidRamp
        || action === LaborerPyramidAction.travellingOnPyramid || action === LaborerPyramidAction.crossingToLevel
        || action === LaborerPyramidAction.resting || action === LaborerPyramidAction.waitingOnLevel;
    default:
      return false;
  }
}

/**
 * Whether a laborer linked to a mason still serves it (native PyramidLinkedWorkerActive).
 * @param {Object} state city state with walkers
 * @param {number} walkerId laborer id
 * @param {number} ownerId mason id the laborer should be linked to
 * @returns {boolean} true when the laborer is alive, a laborer in a delivery state, and linked to the owner
 */
export function linkedWorkerActive(state, walkerId, ownerId) {
  const walker = state.walkers[walkerId];
  if (walker.state === WalkerState.Unused || walker.type !== WorkerType.laborer) return false;
  const action = effectiveAction(walker);
  switch (action) {
    case LaborerPyramidAction.goingToStorage: case LaborerPyramidAction.atStorage:
    case LaborerPyramidAction.haulingToPyramid: case LaborerPyramidAction.waitingForTeam:
    case LaborerPyramidAction.waitingForMason: case LaborerPyramidAction.onPyramidRamp:
    case LaborerPyramidAction.resting: case LaborerPyramidAction.travellingOnPyramid:
      return walker.leadingWalkerId === ownerId;
    default:
      return false;
  }
}

/**
 * Whether a walker is a mason that waits for its laborer (native PyramidWaitingMason).
 * @param {{type: number, actionState: number}} walker walker record
 * @returns {boolean} true for a waiting stone mason or bricklayer
 */
function isWaitingMason(walker) {
  return (walker.type === WorkerType.stoneMason && walker.actionState === StonemasonAction.waiting)
    || (walker.type === WorkerType.bricklayer && walker.actionState === BricklayerAction.waiting);
}

/**
 * Whether a laborer is on its way to a pyramid (native PyramidLaborerOnWay).
 * @param {{actionState: number, actionStateBeforeWait: number}} walker laborer record
 * @returns {boolean} true in a delivery state
 */
function laborerOnWay(walker) {
  const action = effectiveAction(walker);
  return action === LaborerPyramidAction.waitingForMason || action === LaborerPyramidAction.onPyramidRamp
    || action === LaborerPyramidAction.travellingOnPyramid || action === LaborerPyramidAction.resting
    || action === LaborerPyramidAction.haulingToPyramid || action === LaborerPyramidAction.waitingForTeam;
}

/**
 * Squared distance between a tile and a building (native MonumentSquaredDistance).
 * @param {number} x column
 * @param {number} y row
 * @param {{x: number, y: number}} building building record
 * @returns {number} dx squared plus dy squared (32 bit)
 */
function squaredDistance(x, y, building) {
  const dx = x - building.x;
  const dy = y - building.y;
  return (Math.imul(dx, dx) + Math.imul(dy, dy)) | 0;
}

/**
 * Fails a piece selection (native PyramidSelectFail).
 * @param {Object} walker walker record
 * @param {number} failedState action state to take
 * @returns {void}
 */
function selectFail(walker, failedState) {
  walker.actionState = failedState;
  walker.monumentWalkMode = 0;
}

/**
 * Chooses the piece a mason works next (native PyramidWorkerSelectPiece): the frontier piece nearest the anchor of the
 * walker's work position, claimed by the walker, preferring unclaimed pieces, pieces with a waiting partner and pieces with
 * a pair. A piece that is being taken down is ready at once; otherwise the walker travels to it (walk mode 4).
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker mason or bricklayer record
 * @param {boolean} refreshPosition true to store the frontier's position as the walker's position
 * @param {number} failedState action state after a failed selection
 * @param {number} readyState action state when the piece is ready to work
 * @param {number} travellingState action state while travelling to the piece
 * @returns {void}
 */
export function selectPyramidPiece(state, walker, refreshPosition, failedState, readyState, travellingState) {
  const buildings = state.buildings;
  const style = styleOf(state);
  const buildingId = buildingAt(state, walker.gridOffset);
  let building = buildings[buildingId];
  let best = 0;
  let bestScore = 0;
  let bestPair = false;
  let bestWorker = false;
  if (building.buildingType !== BuildingType.Pyramid) {
    selectFail(walker, failedState);
    return;
  }
  let root = buildingId - building.subtype;
  const frontier = collectWorkPieces(state, root);
  if (frontier.length < 1) {
    selectFail(walker, failedState);
    return;
  }
  let anchor = frontier[0];
  building = buildings[anchor];
  anchor -= building.subtype;
  const position = building.pyramidWorkColumn + building.pyramidWorkRow * COLUMNS_PER_ROW;
  if (refreshPosition) walker.monumentToPosition = (position << 16) >> 16;
  if (position !== walker.monumentToPosition) {
    selectFail(walker, failedState);
    return;
  }
  const kind = buildings[root].pyramidSizeVariant;
  const count = selectionRowCount(style);
  root = anchor;
  for (let i = 0; i < count; i++) {
    const row = workSelectionEntry(style, kind, i);
    anchor = root + row[0];
    if (row[1] >= position) break;
  }
  building = buildings[anchor];
  const anchorX = building.x;
  const anchorY = building.y;
  for (const candidate of frontier) {
    let hasPair = partHasPendingWork(buildings, candidate, style);
    if (style === PyramidStyle.mudbrick) {
      if (walker.type === WorkerType.bricklayer) {
        if (!hasPair) continue;
      } else if (hasPair) {
        continue;
      }
    } else if (style !== PyramidStyle.bent && style !== PyramidStyle.stepped && style !== PyramidStyle.pyramid
      && style !== PyramidStyle.mastaba) {
      continue;
    }
    building = buildings[candidate];
    let score = squaredDistance(anchorX, anchorY, building);
    const paired = findPairedWorkPiece(state, candidate, frontier).piece;
    hasPair = paired > 0;
    if (hasPair) {
      const pairedScore = squaredDistance(anchorX, anchorY, buildings[paired]);
      if (score < pairedScore) score = pairedScore;
    }
    score = Math.imul(score, 2);
    const hasWorker = pairWaitingMason(state, candidate, frontier) > 0;
    if (best !== 0) {
      const bestOwner = buildings[best].pyramidWorkerId;
      const owner = building.pyramidWorkerId;
      let preferUnclaimed = false;
      if (bestOwner > 0 && bestOwner !== walker.id) {
        if (owner === 0 || owner === walker.id) preferUnclaimed = true;
      } else if (owner !== 0 && owner !== walker.id) {
        continue;
      }
      if (!preferUnclaimed) {
        if (score < bestScore) continue;
        if (score === bestScore && !((hasWorker && !bestWorker) || (hasPair && !bestPair))) continue;
      }
    }
    best = candidate;
    bestScore = score;
    bestWorker = hasWorker;
    bestPair = hasPair;
  }
  if (best === 0) {
    selectFail(walker, failedState);
    return;
  }
  building = buildings[best];
  const owner = building.pyramidWorkerId;
  if (owner !== 0 && owner !== walker.id && pyramidWorkerClaimActive(state, best)) {
    selectFail(walker, failedState);
    return;
  }
  if (building.pyramidWorkPhase === 1) {
    building.pyramidWorkerId = 0;
    walker.actionState = readyState;
    return;
  }
  building.pyramidWorkerId = walker.id;
  walker.monumentWalkMode = MonumentWalkMode.betweenParts;
  walker.actionState = travellingState;
  beginMonumentTravel(state, walker, best, walker.monumentFromPosition, false);
}

/**
 * Position of the first frontier part (native RampFirstPosition).
 * @param {Array<Object>} buildings building records
 * @param {number[]} frontier frontier part ids (not empty)
 * @returns {number} column plus six times row of the first part
 */
function rampFirstPosition(buildings, frontier) {
  const first = buildings[frontier[0]];
  return first.pyramidWorkColumn + first.pyramidWorkRow * COLUMNS_PER_ROW;
}

/**
 * Walks a walker on the pyramid ramp (native PyramidWalkerWalkOnRamp): after each leg it snaps to its destination tile and
 * picks the next ramp position from the size variant's work table. Mode 1 checks an owned slot, mode 2 stops at a free
 * slot, mode 0 ends at the last row to the frontier.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker walker record that walks (also the current walker)
 * @param {number} mode 0 stone mason and bricklayer, 1 carpenter, 2 laborer
 * @param {number} failedState action state on failure
 * @param {number} readyState action state when the walker is ready
 * @param {{detach?: Function, attach?: Function}} [options] tile chain hooks
 * @returns {void}
 */
export function walkOnPyramidRamp(state, walker, mode, failedState, readyState, options = {}) {
  const buildings = state.buildings;
  const style = styleOf(state);
  const buildingId = buildingAt(state, walker.destinationGridOffset);
  const b = buildings[buildingId];
  const failed = () => {
    walker.actionState = failedState;
    walker.monumentWalkMode = 0;
  };
  const ready = () => {
    walker.monumentWalkMode = MonumentWalkMode.betweenParts;
    walker.actionState = readyState;
  };
  if (b.buildingType !== BuildingType.Pyramid) {
    walker.state = WalkerState.Dead;
    return;
  }
  if (!advanceMonumentTravel(state, walker, 1, options)) return;
  const rows = selectionRowCount(style);
  const kind = b.pyramidSizeVariant;
  const entry = (row) => workSelectionEntry(style, kind, row);
  const steps = tileChainSteps(state, options);
  steps.detach(walker);
  walker.x = walker.destinationX;
  walker.y = walker.destinationY;
  walker.gridOffset = walker.destinationGridOffset;
  steps.attach(walker);
  const slot = (part) => pyramidAvailableWorkerSlot(buildings, part, style);
  const travel = (row) => {
    const part = entry(row)[0] - b.subtype + buildingId;
    if (mode === 2 && slot(part) !== 0) {
      walker.animationFrame = 0;
      return;
    }
    const same = part === walker.monumentToBuilding;
    beginMonumentTravel(state, walker, part, entry(row)[1], true);
    if (same) walker.monumentTravelProgress = walker.monumentTravelLength;
  };
  let row = 0;
  let firstPart = 0;
  if (mode === 1) {
    if (b.pyramidWorkerId === walker.id) {
      if (slot(buildingId) !== 0) ready();
      else failed();
      return;
    }
    for (let i = 0; ; i++) {
      if (i >= rows) {
        failed();
        return;
      }
      const part = buildingId - b.subtype + entry(i)[0];
      if (buildings[part].pyramidWorkerId === walker.id && slot(part) !== 0) break;
    }
  }
  if (walker.monumentWalkMode === MonumentWalkMode.rampWait) {
    const frontier = collectWorkPieces(state, buildingId - b.subtype);
    if (frontier.length < 1) {
      failed();
      return;
    }
    if (walker.monumentToPosition < rampFirstPosition(buildings, frontier)) {
      travel(row);
      return;
    }
    ready();
    return;
  }
  if (mode === 0 || mode === 2) {
    const frontier = collectWorkPieces(state, buildingId - b.subtype);
    if (frontier.length < 1) {
      walker.actionState = failedState;
      walker.monumentWalkMode = 0;
      return;
    }
    firstPart = frontier[0];
    if (walker.monumentToPosition >= rampFirstPosition(buildings, frontier)) {
      ready();
      return;
    }
  }
  for (row = 0; ; row++) {
    if (row >= rows) {
      failed();
      return;
    }
    if (entry(row)[0] === b.subtype && entry(row)[1] === walker.monumentToPosition) break;
  }
  row += 1;
  if (entry(row)[0] >= 0) {
    travel(row);
    return;
  }
  if (mode === 1) {
    failed();
    return;
  }
  if (mode !== 0 || walker.type !== WorkerType.stoneMason || buildings[firstPart].pyramidWorkPhase !== 1) {
    ready();
    return;
  }
  walker.actionState = StonemasonAction.arrivingAtPiece;
  beginMonumentTravel(state, walker, nextWorkPiece(state, walker.monumentToBuilding), walker.monumentToPosition, false);
}

/**
 * Whether a piece may be taken by a walker: no worker holds it, or its worker does not work on it right now (native
 * PyramidPieceAvailable).
 * @param {Object} state city state
 * @param {number} buildingId piece id
 * @returns {boolean} true when a mason may take the piece
 */
function pieceAvailable(state, buildingId) {
  const owner = state.buildings[buildingId].pyramidWorkerId;
  if (owner <= 0) return true;
  const walker = state.walkers[owner];
  if (walker.type === WorkerType.stoneMason && walker.actionState === StonemasonAction.working) return false;
  if (walker.type === WorkerType.bricklayer && walker.actionState === BricklayerAction.working) return false;
  return true;
}

/**
 * Stonemason arrival at a piece (native PyramidStonemasonArrivePart): the leg is completed, the walker snaps to the part
 * and takes the part when it is on the frontier and free; otherwise it takes the next free frontier part around the work
 * ring and starts a leg to it, and goes home when the ring brings it back to the start.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker stone mason record (also the current walker)
 * @param {{detach?: Function, attach?: Function}} [options] tile chain hooks
 * @returns {void}
 */
export function stonemasonArriveAtPiece(state, walker, options = {}) {
  const buildings = state.buildings;
  if (walker.monumentWalkMode < 1) {
    walker.actionState = StonemasonAction.goingHome;
    return;
  }
  if (!advanceMonumentTravel(state, walker, 1, options)) return;
  snapMonumentWalkerToTarget(state, walker, walker, options);
  const original = walker.monumentToBuilding;
  const frontier = collectWorkPieces(state, original - buildings[original].subtype);
  for (const piece of frontier) {
    if (piece === original && pieceAvailable(state, piece)) {
      walker.actionState = StonemasonAction.working;
      walker.waitTicks = 0;
      buildings[piece].pyramidWorkerId = walker.id;
      return;
    }
  }
  let current = original;
  for (let step = 0; step < ARRIVAL_STEP_LIMIT; step++) {
    for (const piece of frontier) {
      if (piece === current && pieceAvailable(state, piece)) {
        buildings[piece].pyramidWorkerId = walker.id;
        beginMonumentTravel(state, walker, nextWorkPiece(state, original), walker.monumentToPosition, true);
        return;
      }
    }
    current = nextWorkPiece(state, current);
    if (current === original) break;
  }
  walker.actionState = StonemasonAction.goingHome;
  walker.monumentWalkMode = 0;
}

/**
 * Sorts the frontier parts by distance from the layout anchor of the first part, farthest first (native PyramidSortWorkList
 * with the CRT quick sort and PyramidFrontierCompare).
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {number[]} frontier frontier part ids, sorted in place
 * @returns {void}
 */
export function sortWorkList(state, frontier) {
  if (frontier.length < 2) return;
  const buildings = state.buildings;
  const style = styleOf(state);
  const first = frontier[0];
  const firstBuilding = buildings[first];
  const root = first - firstBuilding.subtype;
  const position = firstBuilding.pyramidWorkColumn + firstBuilding.pyramidWorkRow * COLUMNS_PER_ROW;
  const limit = selectionRowCount(style);
  const kind = firstBuilding.pyramidSizeVariant;
  let anchor = first;
  for (let index = 0; index < limit; index++) {
    const row = workSelectionEntry(style, kind, index);
    anchor = root + row[0];
    if (row[1] >= position) break;
  }
  const originX = buildings[anchor].x;
  const originY = buildings[anchor].y;
  const distance = (part) => {
    const dx = originX - buildings[part].x;
    const dy = originY - buildings[part].y;
    let best = (Math.imul(dy, dy) + Math.imul(dx, dx)) | 0;
    const pair = findLayoutPair(state, part);
    if (pair > 0) {
      const pdx = originX - buildings[pair].x;
      const pdy = originY - buildings[pair].y;
      const other = (Math.imul(pdy, pdy) + Math.imul(pdx, pdx)) | 0;
      if (best <= other) best = other;
    }
    return best;
  };
  crtQuickSort(frontier, (left, right) => (distance(right) - distance(left)) | 0);
}

/**
 * The CRT quick sort of the original: partition around the middle element for more than eight
 * elements, a selection sort below that. The sort is not stable, so ties keep the original order of the algorithm.
 * @param {number[]} items array sorted in place
 * @param {(left: number, right: number) => number} compare comparison of two items
 * @returns {void}
 */
export function crtQuickSort(items, compare) {
  if (items.length < 2) return;
  const cutoff = 8;
  const loStack = [];
  const hiStack = [];
  let lo = 0;
  let hi = items.length - 1;
  const swap = (a, b) => {
    const t = items[a];
    items[a] = items[b];
    items[b] = t;
  };
  for (;;) {
    const size = hi - lo + 1;
    if (size <= cutoff) {
      let end = hi;
      while (lo < end) {
        let selected = lo;
        for (let candidate = lo + 1; candidate <= end; candidate++) {
          if (compare(items[candidate], items[selected]) > 0) selected = candidate;
        }
        swap(selected, end);
        end -= 1;
      }
    } else {
      let lowGuy = lo;
      let highGuy = hi + 1;
      swap(lo + (size >> 1), lo);
      for (;;) {
        do lowGuy += 1; while (lowGuy <= hi && compare(items[lowGuy], items[lo]) <= 0);
        do highGuy -= 1; while (highGuy > lo && compare(items[highGuy], items[lo]) >= 0);
        if (highGuy < lowGuy) break;
        swap(lowGuy, highGuy);
      }
      swap(lo, highGuy);
      if ((highGuy - lo - 1) < (hi - lowGuy)) {
        if (lowGuy < hi) {
          loStack.push(lowGuy);
          hiStack.push(hi);
        }
        if (lo + 1 < highGuy) {
          hi = highGuy - 1;
          continue;
        }
      } else {
        if (lo + 1 < highGuy) {
          loStack.push(lo);
          hiStack.push(highGuy - 1);
        }
        if (lowGuy < hi) {
          lo = lowGuy;
          continue;
        }
      }
    }
    if (loStack.length === 0) return;
    lo = loStack.pop();
    hi = hiStack.pop();
  }
}

/**
 * The mason that waits at the first suitable sorted piece of a monument (native PyramidFindWaitingMason).
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {number} buildingId any part of the monument
 * @param {boolean} detachWaiting true to take the mason from a laborer that is not on its way
 * @returns {number} the mason's walker id, or 0
 */
export function findWaitingMason(state, buildingId, detachWaiting) {
  const buildings = state.buildings;
  const walkers = state.walkers;
  const frontier = collectWorkPieces(state, buildingId - buildings[buildingId].subtype);
  sortWorkList(state, frontier);
  for (const piece of frontier) {
    if (partIsPairSecond(state, piece, frontier)) continue;
    const part = buildings[piece];
    const owner = part.pyramidWorkerId;
    if (owner === 0) continue;
    if (!pyramidWorkerClaimActive(state, piece)) {
      if (part.pyramidWorkerId !== 0) part.pyramidWorkerId = 0;
      continue;
    }
    const mason = walkers[owner];
    if (!isWaitingMason(mason)) continue;
    const linked = mason.leadingWalkerId;
    let hasLink = false;
    let busy = false;
    if (linked !== 0 && linkedWorkerActive(state, linked, owner)) {
      hasLink = true;
      busy = laborerOnWay(walkers[linked]);
    }
    /* The original treats -1 (no paired piece) as nonzero here. */
    if (pairWaitingMason(state, piece, frontier) !== 0) {
      if (!hasLink) return owner;
      if (!busy && detachWaiting) {
        mason.leadingWalkerId = 0;
        return owner;
      }
    }
  }
  return 0;
}

/**
 * A laborer delivered its block to a pyramid part: the mason that waits for the part's pair starts working (native
 * PyramidLaborerDeliverBlock).
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} laborer laborer walker record
 * @returns {void}
 */
export function laborerDeliverBlock(state, laborer) {
  const part = buildingAt(state, laborer.destinationGridOffset);
  const frontier = collectWorkPieces(state, part - state.buildings[part].subtype);
  const masonId = pairWaitingMason(state, part, frontier);
  if (masonId > 0) {
    const mason = state.walkers[masonId];
    if (mason.type === WorkerType.bricklayer) mason.actionState = BricklayerAction.working;
    else if (mason.type === WorkerType.stoneMason) mason.actionState = StonemasonAction.working;
    mason.waitTicks = 0;
  }
}

/**
 * Carrier laborer states in which a lead laborer is delivering (native PairLeadDelivering).
 * @param {{type: number, actionState: number}} lead walker record
 * @returns {boolean} true for a laborer in a hauling, waiting or resting delivery state
 */
function leadDelivering(lead) {
  const a = lead.actionState;
  return lead.type === WorkerType.laborer && (a === LaborerPyramidAction.goingToStorage || a === LaborerPyramidAction.atStorage
    || a === LaborerPyramidAction.waitingForTeam || a === LaborerPyramidAction.haulingToPyramid);
}

/**
 * A laborer that brings material to a pyramid takes or keeps a waiting mason, then swaps partners with the mason whose
 * part comes earliest in the sorted frontier and whose laborer carries the same resource (native
 * PyramidLaborerPairWithMason).
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
export function laborerPairWithMason(state, walker) {
  const buildings = state.buildings;
  const walkers = state.walkers;
  const style = styleOf(state);
  const buildingId = buildingAt(state, walker.destinationGridOffset);
  if (buildingId === 0 || buildings[buildingId].buildingType !== BuildingType.Pyramid) return;
  const root = buildingId - buildings[buildingId].subtype;
  const variant = buildings[root].pyramidSizeVariant;
  let partner = walker.leadingWalkerId;
  if (partner === 0 || buildingAt(state, walkers[partner].destinationGridOffset) === 0
    || !pyramidWorkerClaimActive(state, buildingAt(state, walkers[partner].destinationGridOffset))) {
    partner = findWaitingMason(state, buildingId, true);
    if (partner === 0) return;
    walker.leadingWalkerId = partner;
    walkers[partner].leadingWalkerId = walker.id;
  }
  const target = buildingAt(state, walkers[partner].destinationGridOffset);
  const frontier = collectWorkPieces(state, root);
  sortWorkList(state, frontier);
  const start = frontier.indexOf(target);
  if (start <= 0) return;
  let best = start;
  let bestMason = 0;
  let bestLead = 0;
  const count = pyramidPartCount(style, variant);
  for (let part = root; part < count + root; part++) {
    const mason = buildings[part].pyramidWorkerId;
    if (mason === 0 || partIsPairSecond(state, part, frontier) || !isWaitingMason(walkers[mason])) continue;
    let lead = walkers[mason].leadingWalkerId;
    if (lead === walker.id) continue;
    if (lead !== 0) {
      if (walkers[lead].leadingWalkerId === mason) {
        if (!leadDelivering(walkers[lead])) continue;
      } else {
        lead = 0;
        walkers[mason].leadingWalkerId = 0;
      }
    }
    const found = frontier.indexOf(part);
    const position = found < 0 ? 999 : found;
    if (position < best && lead !== 0 && walker.carrierStockIndex === walkers[lead].carrierStockIndex) {
      best = position;
      bestMason = mason;
      bestLead = lead;
    }
  }
  if (best !== start) {
    const old = walker.leadingWalkerId;
    walkers[bestMason].leadingWalkerId = walker.id;
    walker.leadingWalkerId = bestMason;
    if (bestLead !== 0) {
      walkers[old].leadingWalkerId = bestLead;
      walkers[bestLead].leadingWalkerId = old;
    }
  }
}
