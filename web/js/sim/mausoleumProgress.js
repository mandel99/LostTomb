/**
 * Mausoleum stage progression: the completion percent and phase of a placed mausoleum, the per-part work tick of its
 * laborers, stonemasons and carpenters, and the part image stage (native MausoleumProgress in
 * game/monuments/ComplexProgress.c, MausoleumWalkerWorkTick in game/monuments/MausoleumImages.c, MausoleumQueryImage
 * and the subtile order in game/monuments/MausoleumImages.c). The root record keeps the progress flags
 * (complexProgressFlags); each part keeps its stage (monumentStage) and the worker that is on it (monumentWorkerId).
 *
 * Part kinds (MAUSOLEUM_PART_ROWS, low byte of the kind): 0 to 3 are block parts whose stage is a 16-bit subtile mask;
 * 4 to 12 are single parts that go from stage 0 (missing) to 1 (ground) to 2 (foundation).
 *
 * The laborer, stonemason and carpenter walkers that call these steps are in mausoleumWorkers.js. Not ported here: the
 * sprite-library images of the block parts (kinds 0 to 3, from the maus sprite libraries).
 */
import { MAUSOLEUM_PART_ROWS, MAUSOLEUM_PART_COUNT } from "./mausoleumParts.js";
import { mausoleumWorkerActive } from "./complexWorkers.js";

/** Stage of a single part before work starts, while the ground is cleared, and once the foundation is built. */
export const MausoleumStage = Object.freeze({ missing: 0, ground: 1, foundation: 2 });

/** Stage value of a block part whose subtiles are all built (native MausoleumDone). */
export const MAUSOLEUM_DONE = 65535;

/** Work ticks a worker spends on one step before the step lands (native wait threshold). */
export const MAUSOLEUM_WORK_TICKS = 50;

/** Sandstone cost of one missing block subtile or single part (native 400 units per subtile). */
const SUBTILE_COST = 400;

/** Tiles counted by the progress percent (native 288 part tiles of the progress report). */
const PROGRESS_TILES = 288;

/** Native monumentDefinitions index of the first mausoleum row; rows 25 to 27 are the mausoleum sizes 0 to 2. */
const MAUSOLEUM_DEFINITION_FIRST = 25;

/**
 * Mausoleum size of the scenario from its goal definition ids (native ScenarioGetMausoleumSize): the size of the first
 * of the two goals that is a mausoleum row, else 0. It selects the block sprite libraries (maus{size}_...).
 * @param {ArrayLike<number> | undefined} goalDefinitionIds goal definition ids of the scenario
 * @returns {number} mausoleum size from 0 to 2
 */
export function mausoleumSizeOfGoals(goalDefinitionIds) {
  for (let slot = 0; slot < 2; slot++) {
    const size = (goalDefinitionIds?.[slot] ?? 0) - MAUSOLEUM_DEFINITION_FIRST;
    if (size >= 0 && size <= 2) return size;
  }
  return 0;
}

/** Bit values of the root's complexProgressFlags (native mausoleum flags). */
export const MausoleumFlag = Object.freeze({
  lowDone: 1 << 0,
  fullDone: 1 << 1,
  started: 1 << 2,
  finished: 1 << 3,
  carpenterFirst: 1 << 4,
  carpenterSecond: 1 << 5,
  carpenterThird: 1 << 6,
  carpenterFourth: 1 << 7,
});

/** Walker kinds that work the mausoleum; the caller maps its walker types to these. */
export const MausoleumWorker = Object.freeze({ laborer: "laborer", stoneMason: "stoneMason", carpenter: "carpenter" });

/** Block-part descriptor fields (native MausoleumBlockOffset and MausoleumNextSubtile): row kind bits. */
const BLOCK_MASK = 3840;
const BLOCK_FIELDS = Object.freeze([256, 512, 1024, 2048]);
const SUBTILE_MASK = 61440;
const SUBTILE_FIRST = Object.freeze({ 4096: 1, 8192: 4, 16384: 16, 32768: 64 });

/**
 * Low byte of a part's kind: the single-part and block class of the part (native (uint8_t) kind).
 * @param {number} part part index 0 to 115
 * @returns {number} kind class from 0 to 255
 */
export function mausoleumPartKind(part) {
  return MAUSOLEUM_PART_ROWS[part][3] & 255;
}

/**
 * Counts the built subtiles of a block mask (the set bits of the low 16 bits).
 * @param {number} mask subtile mask of a block part
 * @returns {number} number of set bits, 0 to 16
 */
function subtileCount(mask) {
  let count = 0;
  for (let bit = 0; bit < 16; bit++) if (mask & (1 << bit)) count++;
  return count;
}

/**
 * Progress of a placed mausoleum (native MausoleumProgress). Counts the missing tiles and cost of the 116 parts of the
 * run that starts at the root, and the phase (1 nothing built, 2 building, 3 finishing) and the percent.
 * @param {Array<{monumentStage?: number, complexProgressFlags?: number}>} buildings building records
 * @param {number} rootId record id of part 0
 * @param {Object | null} [state] city state with buildings and walkers; with it each part whose worker no longer works is
 *   released (MausoleumMonumentWorkerActive), as every native call does
 * @returns {{percent: number, phase: number, missing: number, tiles: number, empty: number, cost: number, remaining: number}}
 *   the progress report; remaining is the number of carpenter and stone steps still to do
 */
export function mausoleumProgress(buildings, rootId, state = null) {
  const flags = buildings[rootId]?.complexProgressFlags ?? 0;
  let remaining = 0;
  if (flags & MausoleumFlag.lowDone) {
    remaining = flags & MausoleumFlag.carpenterFirst ? 3 : 4;
    if (flags & MausoleumFlag.carpenterSecond) remaining--;
    if (flags & MausoleumFlag.carpenterThird) remaining--;
    if (flags & MausoleumFlag.carpenterFourth) remaining--;
  }
  let phase = 1;
  let missing = 0;
  let empty = 0;
  let tiles = 0;
  let cost = 0;
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    const record = buildings[rootId + part];
    if (state && record) mausoleumWorkerActive(state, rootId + part);
    const stage = record?.monumentStage ?? 0;
    const kind = mausoleumPartKind(part);
    if (kind <= 3) {
      const built = subtileCount(stage);
      tiles += 16 - built;
      cost += (16 - built) * SUBTILE_COST;
      if (built) phase = 2;
    } else if ((kind >= 4 && kind <= 10) || kind === 12) {
      if (stage === MausoleumStage.missing) {
        missing++;
        empty++;
      } else if (stage === MausoleumStage.ground) {
        empty++;
      }
    }
  }
  if (!missing && phase === 1) phase = 2;
  if (flags & (MausoleumFlag.lowDone | MausoleumFlag.fullDone)) phase = 3;
  const percent = Math.trunc(((PROGRESS_TILES - empty - tiles - missing) * 100) / PROGRESS_TILES);
  return { percent, phase, missing, tiles, empty, cost, remaining };
}

/**
 * Next free subtile of a block part (native MausoleumNextSubtile): the first of the four subtile bits of the part's
 * layout that the mask does not hold yet.
 * @param {number} kind full row kind of the part (MAUSOLEUM_PART_ROWS column 3)
 * @param {number} mask subtile mask of the part
 * @returns {number} the bit to add, or 0 when the part is full or has no subtile layout
 */
export function mausoleumNextSubtile(kind, mask) {
  const first = SUBTILE_FIRST[kind & SUBTILE_MASK];
  if (first === undefined) return 0;
  const order = [first, first << 1, first << 8, first << 9];
  const free = order.find((bit) => (mask & bit) === 0);
  return free ?? 0;
}

/**
 * Block index of a block part within the mausoleum's four-part block row (native MausoleumBlockOffset).
 * @param {number} kind full row kind of the part
 * @returns {number} block index 0 to 3, or -1 when the part has no block
 */
export function mausoleumBlockOffset(kind) {
  const index = BLOCK_FIELDS.indexOf(kind & BLOCK_MASK);
  return index;
}

/**
 * Sets the stage of every part of the run that a finished single part also owes: kinds 10 and 12 set the next record
 * too (native MausoleumWalkerWorkTick).
 * @param {number} kind full row kind of the part
 * @returns {boolean} true when the stage is copied to the next record
 */
function copiesToNextPart(kind) {
  const low = kind & 255;
  return low === 10 || low === 12;
}

/**
 * Releases a worker from a part (native ReleaseWorker): the part forgets its worker. The walker's own done action is
 * set by the caller, which owns the walker record.
 * @param {Object} record part record
 * @returns {void}
 */
function releaseWorker(record) {
  record.monumentWorkerId = 0;
}

/**
 * Records whether the run of single parts has started or is finished, into the root flags (native MausoleumWalkerWorkTick
 * laborer branch): started when no single part is missing, finished when every part is at least on the ground.
 * @param {Array<Object>} buildings building records
 * @param {number} rootId record id of part 0
 * @returns {void}
 */
function updateRunFlags(buildings, rootId) {
  let started = true;
  let finished = true;
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    if (mausoleumPartKind(part) <= 3) continue;
    const stage = buildings[rootId + part]?.monumentStage ?? 0;
    if (stage === 0) started = false;
    if (stage < MausoleumStage.foundation) finished = false;
  }
  if (started) buildings[rootId].complexProgressFlags = (buildings[rootId].complexProgressFlags ?? 0) | MausoleumFlag.started;
  if (finished) buildings[rootId].complexProgressFlags = (buildings[rootId].complexProgressFlags ?? 0) | MausoleumFlag.finished;
}

/**
 * Laborer step on a single part (native MausoleumWalkerWorkTick, laborer branch): after the wait, the part's stage rises
 * by one and the run flags are refreshed.
 * @param {Array<Object>} buildings building records
 * @param {number} partId record id of the part
 * @param {{waitTicks: number}} worker laborer walker record
 * @param {(id: number) => void} update map update of a part (native MausoleumUpdateMap)
 * @returns {boolean} true when the step is finished and the worker released
 */
function laborerStep(buildings, partId, worker, update) {
  const record = buildings[partId];
  const rootId = partId - record.subtype;
  const kind = MAUSOLEUM_PART_ROWS[record.subtype][3];
  let stage = record.monumentStage ?? 0;
  if (stage !== MausoleumStage.missing && stage !== MausoleumStage.ground) {
    record.monumentStage = stage < 0 ? 0 : MausoleumStage.foundation;
    releaseWorker(record);
    return true;
  }
  worker.waitTicks = (worker.waitTicks ?? 0) + 1;
  if (worker.waitTicks < MAUSOLEUM_WORK_TICKS) return false;
  stage++;
  record.monumentStage = stage;
  if (copiesToNextPart(kind) && buildings[partId + 1]) {
    buildings[partId + 1].monumentStage = stage;
    update(partId + 1);
  }
  update(partId);
  updateRunFlags(buildings, rootId);
  releaseWorker(record);
  return true;
}

/**
 * Stonemason or carpenter step on a block part (native MausoleumWalkerWorkTick): the carpenter marks the root's
 * carpenter flag for the block, the stonemason adds the next subtile and sets the root's full and low-done flags when
 * the four block parts are done.
 * @param {Array<Object>} buildings building records
 * @param {number} partId record id of the part
 * @param {{type: string, waitTicks: number}} worker stonemason or carpenter record
 * @param {(id: number) => void} update map update of a part (native MausoleumUpdateMap)
 * @returns {boolean} true when the step is finished and the worker released
 */
function blockStep(buildings, partId, worker, update) {
  const record = buildings[partId];
  const kind = MAUSOLEUM_PART_ROWS[record.subtype][3];
  const rootId = partId - record.subtype;
  const block = mausoleumBlockOffset(kind);
  if (block < 0 || rootId + block === 0) {
    releaseWorker(record);
    return true;
  }
  const blockId = rootId + block;
  const mask = buildings[blockId].monumentStage ?? 0;
  const carpenter = worker.type === MausoleumWorker.carpenter;
  const bit = carpenter ? 1 << (4 + block) : mausoleumNextSubtile(kind, mask);
  if (bit === 0) {
    releaseWorker(record);
    return true;
  }
  worker.waitTicks = Math.max(0, worker.waitTicks ?? 0) + 1;
  if (worker.waitTicks < MAUSOLEUM_WORK_TICKS) return false;
  const root = buildings[rootId];
  if (carpenter) {
    releaseWorker(record);
    root.complexProgressFlags = (root.complexProgressFlags ?? 0) | bit;
    update(blockId);
    return true;
  }
  buildings[blockId].monumentStage = mask | bit;
  update(blockId);
  let full = true;
  let lowDone = true;
  for (let part = 0; part < 4; part++) {
    const stage = buildings[rootId + part].monumentStage ?? 0;
    if (stage < MAUSOLEUM_DONE) full = false;
    if ((stage & 255) !== 255) lowDone = false;
  }
  if (full) root.complexProgressFlags = (root.complexProgressFlags ?? 0) | MausoleumFlag.fullDone;
  if (lowDone) root.complexProgressFlags = (root.complexProgressFlags ?? 0) | MausoleumFlag.lowDone;
  releaseWorker(record);
  return true;
}

/**
 * One work tick of a mausoleum worker on a part (native MausoleumWalkerWorkTick). A laborer raises a single part, a
 * stonemason adds a block subtile and a carpenter marks the block's carpenter flag. A worker of any other kind is
 * released at once.
 * @param {Array<Object>} buildings building records
 * @param {number} partId record id of the part the worker is on
 * @param {{type: string, waitTicks: number}} worker worker record (type is a MausoleumWorker value)
 * @param {(id: number) => void} [update] map update of a changed part (native MausoleumUpdateMap)
 * @returns {boolean} true when the step finished and the worker is released
 */
export function mausoleumWorkTick(buildings, partId, worker, update = () => {}) {
  if (worker.type === MausoleumWorker.laborer) return laborerStep(buildings, partId, worker, update);
  if (worker.type === MausoleumWorker.stoneMason || worker.type === MausoleumWorker.carpenter) {
    return blockStep(buildings, partId, worker, update);
  }
  releaseWorker(buildings[partId]);
  return true;
}

/** Direction image table of the native query: [placement orientation / 2][map orientation / 2] (MausoleumQueryImage). */
const DIRECTION_IMAGE = Object.freeze([
  Object.freeze([0, 1, 0, 1]),
  Object.freeze([3, 2, 3, 2]),
  Object.freeze([0, 1, 0, 1]),
  Object.freeze([3, 2, 3, 2]),
]);

/**
 * Image of a single or foundation part for its stage (native MausoleumQueryImage, kinds 4 to 13). Returns the image
 * group and the image offset inside it; kinds 0 to 3 (sprite-library blocks) and missing parts have no group here.
 * @param {number} kind low byte of the part kind
 * @param {number} stage monument stage of the part
 * @param {number} orientation placement orientation of the mausoleum (0, 2, 4 or 6)
 * @param {number} mapOrientation map orientation of the view (0, 2, 4 or 6)
 * @returns {{group: number, offset: number} | null} the image group id and offset, or null when nothing is drawn
 */
export function mausoleumPartImage(kind, stage, orientation, mapOrientation) {
  const GROUND = 500;
  const FOUNDATION = 568;
  if (kind >= 4 && kind < 8) {
    if (stage === MausoleumStage.foundation) return { group: FOUNDATION, offset: kind - 4 };
    if (stage === MausoleumStage.ground) return { group: GROUND, offset: 0 };
    return null;
  }
  if (kind >= 8 && kind < 14) {
    if (stage === MausoleumStage.ground) return { group: GROUND, offset: 0 };
    if (stage !== MausoleumStage.foundation) return null;
    const direction = DIRECTION_IMAGE[orientation / 2]?.[mapOrientation / 2] ?? 0;
    const back = (direction - 2) & 3;
    const offsets = {
      8: 4 + direction,
      9: 4 + back,
      10: 9 + back * 2,
      11: 8 + back * 2,
      12: 8 + direction * 2,
      13: 9 + direction * 2,
    };
    return { group: FOUNDATION, offset: offsets[kind] };
  }
  return null;
}
