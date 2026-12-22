/**
 * Progress of a placed sun temple (native SunTempleProgress): the stages of the main part, the missing and unfinished
 * stone parts and the stone still to be delivered. The building of the monument counts parts by their kind in the sun
 * temple part table (SUN_TEMPLE_PARTS of monumentPlacement.js).
 * Original owner: game/monuments/ComplexProgress.c (SunTempleProgress).
 * With the city state the pass also releases each part whose worker no longer works (SunTempleMonumentWorkerActive), as
 * every native call does. Not ported: the worker counts of the native report (outputs 7 to 10, which only feed the
 * information window).
 */
import { SUN_TEMPLE_PARTS } from "./monumentPlacement.js";
import { sunTempleWorkerActive } from "./complexWorkers.js";

/** Parts of the sun temple monument and the cost of one stone part (SunTemplePartCount, the stone part cost). */
const SUN_TEMPLE_PART_COUNT = 100;
const PART_COST = 400;
/** Stage values of the main part and of a stone part. */
const MAIN_STAGES = 13;
const MAIN_STAGE_STARTED = 3;
const MAIN_STAGE_BUILDING = 12;
/** Part kinds of the table: the main part, the cornerstones, the wall parts, the column parts and the special part. */
const KIND_MAIN = 0;
const KIND_CORNERSTONE = 1;
const KIND_WALL_FIRST = 2;
const KIND_WALL_LAST = 7;
const KIND_COLUMN_FIRST = 8;
const KIND_COLUMN_LAST = 11;
const KIND_SPECIAL = 12;
/** Stage limits of the special part, and its amount in the first stages. */
const SPECIAL_LAST_STAGE = 3;
const SPECIAL_FULL_AMOUNT = 3;
const SPECIAL_AMOUNT_BASE = 4;
/** Total count of the progress parts, for the percentage. */
const PROGRESS_TOTAL = 213;

/**
 * Progress of a sun temple. The record of the root part holds the complex flag (second bit of complexProgressFlags).
 * @param {Array<{subtype?: number, monumentStage?: number, complexProgressFlags?: number}>} buildings building records
 * @param {number} buildingId id of any part record of the sun temple
 * @param {Object | null} [state] city state with buildings and walkers; with it inactive worker claims are released
 * @returns {{phase: number, missing: number, stages: number, cornerstones: number, wallParts: number,
 *   columnParts: number, special: number, cost: number, percent: number}} the report; cost is the stone still needed
 */
export function sunTempleProgress(buildings, buildingId, state = null) {
  const root = buildingId - (buildings[buildingId]?.subtype ?? 0);
  const flag = ((buildings[root]?.complexProgressFlags ?? 0) >>> 1) & 1;
  let phase = 1;
  let missing = 0;
  let stages = 0;
  let cornerstones = 0;
  let wallParts = 0;
  let columnParts = 0;
  let special = 0;
  let cost = 0;
  for (let part = 0; part < SUN_TEMPLE_PART_COUNT; part += 1) {
    const record = buildings[root + part];
    if (state) sunTempleWorkerActive(state, root + part);
    const stage = record?.monumentStage ?? 0;
    const kind = SUN_TEMPLE_PARTS[record?.subtype ?? 0]?.kind;
    if (kind === KIND_MAIN) {
      stages += MAIN_STAGES - stage;
      if (!stage) phase = flag + 1;
      else if (stage <= MAIN_STAGE_STARTED) phase = 2;
      else if (stage <= MAIN_STAGE_BUILDING) phase = 3;
      else if (stage === MAIN_STAGES) phase = 4;
    } else if (kind === KIND_CORNERSTONE) {
      if (!stage) { missing += 1; cornerstones += 1; cost += PART_COST; }
      else if (stage === 1) { cornerstones += 1; cost += PART_COST; }
    } else if (kind >= KIND_WALL_FIRST && kind <= KIND_WALL_LAST) {
      if (!stage) { missing += 1; wallParts += 1; cost += PART_COST; }
      else if (stage === 1) { wallParts += 1; cost += PART_COST; }
    } else if (kind >= KIND_COLUMN_FIRST && kind <= KIND_COLUMN_LAST) {
      if (!stage) { missing += 1; columnParts += 1; }
      else if (stage === 1) columnParts += 1;
    } else if (kind === KIND_SPECIAL && stage <= SPECIAL_LAST_STAGE) {
      const amount = stage <= 1 ? SPECIAL_FULL_AMOUNT : SPECIAL_AMOUNT_BASE - stage;
      if (!stage) missing += 1;
      special += amount;
      cost += amount * PART_COST;
    }
  }
  const percent = Math.trunc(((PROGRESS_TOTAL - special - columnParts - wallParts - stages - missing) * 100) / PROGRESS_TOTAL);
  return { phase, missing, stages, cornerstones, wallParts, columnParts, special, cost, percent };
}
