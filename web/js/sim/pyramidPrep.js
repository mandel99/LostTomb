/**
 * Pyramid site preparation: each part is levelled corner by corner before its blocks are laid (native
 * PyramidFindLevelTile, PyramidLevelTile, PyramidLevelOneTile, PyramidCheckSitePrepared and PyramidStartBlockPhase in
 * game/monuments/PyramidConstruction.c, PyramidLevelStageNext in game/monuments/Stages.c). The corner and stage tables
 * are the native pyramid work words (game/monuments/PyramidWorkTables.c).
 *
 * Record fields used: pyramidWorkPhase (a stage 2..11 while levelling, 0 once the blocks are laid), pyramidPrepMask
 * (the corner bits levelled in the current stage; PREP_DONE when all four are), x and y (map coordinates of the part).
 *
 * The ground image of a levelled tile and the part refresh go through the hooks of pyramidImages.js (pyramidLevelHooks, native
 * LevelTileImage and PyramidRefreshPartImages). The worker-claim checks of the native finder
 * are made only when the caller passes the claim test (the laborer search and retarget); the per-tick levelling passes none,
 * as native PyramidLevelOneTile does.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { PyramidStyle, pyramidPartCount } from "./pyramidPlacement.js";
import { pyramidLevelHooks } from "./pyramidImages.js";

/** Mask of all four corner bits of a part; a stage whose corners are all levelled (native PrepDone). */
export const PREP_DONE = 15;

/** Stage at which a pyramid's site is complete and the root is ready for block work (native stage of the root). */
const ROOT_READY_STAGE = 10;

/** Stage at which a mastaba part is ready (native PyramidCheckSitePrepared for style mastaba). */
const MASTABA_READY_STAGE = 5;

/** Stage at which a part's corner bits are all counted as levelled (native PyramidLevelTile, stage 5). */
const LEVELLED_STAGE = 5;

/** Last stage a pyramid corner is levelled in (native stageLimit for non-mastaba styles). */
const PYRAMID_STAGE_LIMIT = 10;

/** Last stage a mastaba corner is levelled in (native stageLimit for the mastaba style). */
const MASTABA_STAGE_LIMIT = 5;

/** Parts of the first row of corner parts that must reach the root-ready stage (native loop i < 4). */
const CORNER_PART_COUNT = 4;

/** Distance mode of each levelling stage 0..10 (native stageDistanceMode): 0 root, 1 far part, 2 far part inverted, 3 none. */
const STAGE_DISTANCE_MODE = Object.freeze([3, 3, 0, 0, 0, 0, 1, 0, 2, 1, 0]);

/** Offset of the far part of each size variant from its root (native farPartOffsets). */
const FAR_PART_OFFSETS = Object.freeze([11, 27, 51, 83, 123]);

/** Corner offsets in x of a part's four corners (native cornerDx). */
const CORNER_DX = Object.freeze([0, 1, 0, 1]);

/** Corner offsets in y of a part's four corners (native cornerDy). */
const CORNER_DY = Object.freeze([0, 0, 1, 1]);

/** Grid offsets of the four corner tiles of a part (native cornerOffsets). */
const CORNER_TILE_OFFSETS = Object.freeze([0, 1, 228, 229]);

/** Distance that never wins a corner comparison (native Far). */
const FAR = 99999;

/**
 * Next levelling stage (native PyramidLevelStageNext): one more, with stage 3 skipped.
 * @param {number} stage current stage of a part
 * @returns {number} the next stage
 */
export function levelStageNext(stage) {
  const next = stage + 1;
  return next === 3 ? 4 : next;
}

/**
 * Squared distance from a corner tile to the root or the far part, by distance mode (native PyramidFindLevelTile).
 * @param {number} mode distance mode of the stage: 0 root, 1 far part, 2 inverted far part, otherwise none
 * @param {number} tx corner tile column
 * @param {number} ty corner tile row
 * @param {{x: number, y: number}} root root record
 * @param {{x: number, y: number}} far far part record
 * @returns {number} the distance, or FAR when the mode has no distance
 */
function cornerDistance(mode, tx, ty, root, far) {
  if (mode === 0) return (ty - root.y) ** 2 + (tx - root.x) ** 2;
  if (mode === 1) return (ty - far.y) ** 2 + (tx - far.x) ** 2;
  if (mode === 2) return (1000 - (ty - far.y) ** 2) - (tx - far.x) ** 2;
  return FAR;
}

/**
 * Chooses the next corner to level in a pyramid (native PyramidFindLevelTile): the part at the
 * lowest stage, then the nearest corner by its stage's distance mode. A root at the last stage with all corners done
 * is chosen as the root corner (the tile diagonal to the root).
 * @param {Array<Object>} buildings building records indexed by id
 * @param {number} rootId building id of the root part
 * @param {number} style PyramidStyle value of the monument
 * @param {((partId: number) => boolean) | null} [claimActive] the native worker check (checkWorkers set): tells whether the
 *   worker that holds a part still works on it; a part with an active worker is skipped, and the root corner is not
 *   offered while a worker holds one of the four corner parts. Without it no claims are checked.
 * @returns {{partId: number, bit: number, x: number, y: number} | null} the part, the corner bit (0 for the root
 *   corner) and the tile, or null when no corner is left
 */
export function findLevelTile(buildings, rootId, style, claimActive = null) {
  const root = buildings[rootId];
  const variant = root.pyramidSizeVariant;
  const count = pyramidPartCount(style, variant);
  const far = buildings[rootId + (FAR_PART_OFFSETS[variant] ?? 0)] ?? root;
  const stageLimit = style === PyramidStyle.mastaba ? MASTABA_STAGE_LIMIT : PYRAMID_STAGE_LIMIT;
  let best = null;
  let busy = false;
  for (let partId = rootId; partId < rootId + count; partId++) {
    const part = buildings[partId];
    if (claimActive && part.pyramidWorkerId >= 1 && claimActive(partId)) {
      busy = true;
      continue;
    }
    let stage = part.pyramidWorkPhase;
    if (stage === 3) stage = 4;
    let mask = part.pyramidPrepMask ?? 0;
    if (mask === PREP_DONE) {
      mask = 0;
      stage = levelStageNext(stage);
    }
    if (stage > stageLimit) continue;
    let localBest = FAR;
    let localX = 0;
    let localY = 0;
    let localBit = 0;
    for (let k = 0; k < CORNER_DX.length; k++) {
      if ((mask & (1 << k)) !== 0) continue;
      const tx = part.x + CORNER_DX[k];
      const ty = part.y + CORNER_DY[k];
      const distance = cornerDistance(STAGE_DISTANCE_MODE[stage], tx, ty, root, far);
      if (distance < localBest) {
        localBest = distance;
        localX = tx;
        localY = ty;
        localBit = 1 << k;
      }
    }
    if (best === null || (stage === best.stage ? localBest < best.distance : stage < best.stage)) {
      best = { partId, bit: localBit, x: localX, y: localY, stage, distance: localBest };
    }
  }
  if (best) return { partId: best.partId, bit: best.bit, x: best.x, y: best.y };
  if (!busy && style !== PyramidStyle.mastaba && root.pyramidWorkPhase === ROOT_READY_STAGE && root.pyramidPrepMask === PREP_DONE) {
    if (claimActive) {
      for (let k = 0; k < CORNER_PART_COUNT; k++) {
        if (buildings[rootId + k].pyramidWorkerId > 0 && claimActive(rootId + k)) return null;
      }
    }
    return { partId: rootId, bit: 0, x: root.x + 1, y: root.y + 1 };
  }
  return null;
}

/**
 * Tells whether the root's site is prepared and every part is ready to lay blocks (native PyramidCheckSitePrepared),
 * and if so starts the block phase (startBlockPhase).
 * @param {Array<Object>} buildings building records indexed by id
 * @param {number} rootId building id of the root part
 * @param {number} style PyramidStyle value of the monument
 * @param {{refresh: (rootId: number) => void} | null} [images] map picture hooks (native PyramidRefreshPartImages after the block phase starts)
 * @returns {void}
 */
export function checkSitePrepared(buildings, rootId, style, images = null) {
  const variant = buildings[rootId].pyramidSizeVariant;
  const count = pyramidPartCount(style, variant);
  for (let i = 0; ; i++) {
    if (count <= i) {
      startBlockPhase(buildings, rootId, style, images);
      return;
    }
    const part = buildings[rootId + i];
    const mask = part.pyramidPrepMask ?? 0;
    if (style === PyramidStyle.mastaba) {
      if (part.pyramidWorkPhase < MASTABA_READY_STAGE || mask < PREP_DONE) return;
    } else if (i < CORNER_PART_COUNT) {
      if (part.pyramidWorkPhase < ROOT_READY_STAGE + 1) return;
    } else if (part.pyramidWorkPhase < ROOT_READY_STAGE || mask < PREP_DONE) {
      return;
    }
  }
}

/**
 * Starts block work on every part of a pyramid: each part's phase becomes 0, laying blocks up (native
 * PyramidStartBlockPhase).
 * @param {Array<Object>} buildings building records indexed by id
 * @param {number} rootId building id of the root part
 * @param {number} style PyramidStyle value of the monument
 * @param {{refresh: (rootId: number) => void} | null} [images] map picture hooks (native PyramidRefreshPartImages)
 * @returns {void}
 */
export function startBlockPhase(buildings, rootId, style, images = null) {
  const count = pyramidPartCount(style, buildings[rootId].pyramidSizeVariant);
  for (let i = 0; i < count; i++) buildings[rootId + i].pyramidWorkPhase = 0;
  images?.refresh(rootId);
}

/**
 * Levels one corner: the part's stage advances, or the corner bit is recorded for the current stage (native
 * PyramidLevelTile). A root past the last stage advances its four corner parts to the next stage.
 * @param {Array<Object>} buildings building records indexed by id
 * @param {number} partId building id of the part whose corner is levelled
 * @param {number} bit corner bit of the part (0 for the root corner)
 * @param {number} style PyramidStyle value of the monument
 * @param {{tile: number, levelImage: (tile: number) => void, refresh: (rootId: number) => void} | null} [images] map picture hooks:
 *   the grid index of the corner tile, the ground picture of a levelled tile (native LevelTileImage) and the part picture refresh
 *   (native PyramidRefreshPartImages)
 * @returns {void}
 */
export function levelTile(buildings, partId, bit, style, images = null) {
  const part = buildings[partId];
  const rootId = partId - part.subtype;
  if (part.pyramidPrepMask === PREP_DONE) {
    const phase = part.pyramidWorkPhase;
    if (phase < ROOT_READY_STAGE) {
      const next = levelStageNext(phase);
      part.pyramidWorkPhase = next;
      part.pyramidPrepMask = next === LEVELLED_STAGE ? PREP_DONE : bit;
    } else if (part.subtype === 0 && phase + 1 < ROOT_READY_STAGE + 2) {
      for (let k = 0; k < CORNER_PART_COUNT; k++) {
        buildings[partId + k].pyramidWorkPhase = phase + 1;
        buildings[partId + k].pyramidPrepMask = PREP_DONE;
      }
      images?.refresh(partId);
      checkSitePrepared(buildings, partId, style, images);
      return;
    } else if (part.subtype !== 0) {
      return;
    }
  } else {
    const bitToSet = part.pyramidWorkPhase === LEVELLED_STAGE ? PREP_DONE : bit;
    part.pyramidPrepMask = (part.pyramidPrepMask ?? 0) | bitToSet;
    if (part.pyramidWorkPhase === 3) {
      part.pyramidWorkPhase = 4;
      for (const offset of CORNER_TILE_OFFSETS) images?.levelImage(part.gridOffset + offset);
    }
  }
  if (part.pyramidWorkPhase < LEVELLED_STAGE) images?.levelImage(images.tile);
  checkSitePrepared(buildings, rootId, style, images);
  images?.refresh(rootId);
}

/**
 * One levelling step of a pyramid (native PyramidLevelOneTile and the levelling branch of PyramidConstructionTick): the
 * next corner is levelled, or when none is left the block phase starts.
 * @param {Array<Object>} buildings building records indexed by id
 * @param {number} rootId building id of the root part
 * @param {number} style PyramidStyle value of the monument
 * @param {((tile: number) => {tile: number, levelImage: Function, refresh: Function}) | null} [imagesOf] map picture hooks for a corner tile
 *   (the grid index of the tile) or null
 * @returns {void}
 */
export function stepPyramidPrep(buildings, rootId, style, imagesOf = null) {
  const found = findLevelTile(buildings, rootId, style);
  if (found) levelTile(buildings, found.partId, found.bit, style, imagesOf ? imagesOf(found) : null);
  else startBlockPhase(buildings, rootId, style, imagesOf ? imagesOf(null) : null);
}

/**
 * Levelling tick of every pyramid still preparing its site (native PyramidConstructionTick, branch of parts past the
 * block stage): each in-use pyramid root whose phase is past 1 takes one levelling step, and the scan skips the parts of
 * each monument as native does.
 * @param {{buildings: Array<Object>, pyramidStyle?: number}} state city state with buildings and the monument style
 * @returns {void}
 */
export function stepPyramidPreparation(state) {
  const buildings = state.buildings ?? [];
  const style = state.pyramidStyle ?? 0;
  for (let id = 1; id < buildings.length; id++) {
    const root = buildings[id];
    if (!root || root.state !== BuildingState.InUse || root.buildingType !== BuildingType.Pyramid) continue;
    if (root.pyramidWorkPhase > 1) stepPyramidPrep(buildings, id, style, (corner) => pyramidLevelHooks(state, corner));
    id += Math.max(1, pyramidPartCount(style, root.pyramidSizeVariant)) - 1;
  }
}
