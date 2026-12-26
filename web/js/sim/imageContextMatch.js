/**
 * Neighbour-match helpers of the native surface passes (game/map/ImageContext.c MapImageContextMatch, and the
 * adjacency helpers of game/map/TileAdjacency.c). A pass fills an eight-slot neighbour array from the terrain flags,
 * then picks the first record of its table whose neighbour requirements agree with the array. The record gives the
 * orientation offset and the value of the match; the frame is either cycled (record state) or taken from the
 * animation value.
 */

/** Neighbour requirement of a record that accepts either state (native control value 2). */
export const NEIGHBOUR_ANY = 2;

/** Animation value of a forward match that cycles the frame of its record (the native passes -1). */
export const CYCLE_FRAME = -1;

/** Neighbour offsets in native order: north-west, north, north-east, east, south-east, south, south-west, west. */
export const NEIGHBOUR_DELTAS = [-228, -227, 1, 229, 228, 227, -1, -229];

/** Number of neighbour slots of a match (native eight DWORD slots). */
const NEIGHBOUR_SLOTS = 8;

/** Range of a byte-sized frame counter (native uint8 currentFrame). */
const BYTE_RANGE = 256;

/** Index of the south-west neighbour slot, the last one tested by the record match. */
const LAST_SLOT = NEIGHBOUR_SLOTS;

/**
 * Creates the mutable records of one match table. Each record keeps its frame state, which the native pass keeps
 * between calls (cycled matches) and which a reset clears.
 * @param {ReadonlyArray<[number[], number[], number, number]>} rows table rows: neighbours, orientation offsets, value, frame count
 * @returns {Array<{neighbours: number[], offsets: number[], value: number, frameCount: number, currentFrame: number}>} records
 */
export function createMatchRecords(rows) {
  return rows.map(([neighbours, offsets, value, frameCount]) => ({
    neighbours, offsets, value, frameCount, currentFrame: 0,
  }));
}

/**
 * Clears the frame state of every record, the native MapImageContextReset.
 * @param {Array<{currentFrame: number}>} records the records of one table
 * @returns {void}
 */
export function resetMatchRecords(records) {
  for (const record of records) record.currentFrame = 0;
}

/**
 * Creates the match selection that a pass reads after a match (native MapImageSelection). It keeps its last values
 * when a later match fails, as the native global does.
 * @returns {{frame: number, recordValue: number, orientationOffset: number}} selection with zero values
 */
export function createSelection() {
  return { frame: 0, recordValue: 0, orientationOffset: 0 };
}

/**
 * The match selection of the program (the native global MapImageSelection). Every surface pass publishes its match to it
 * and reads its picture from it: the roads, the canals, the walls, the water, the marsh, the floodplain, the faults and
 * the groundwater. A tile that matches no record of its table therefore takes what the last match of any pass left
 * there. No game and no map clears it; a program that has just started holds zeros.
 */
export const mapImageSelection = createSelection();

/**
 * Fills a neighbour array with the terrain flag test of the eight neighbours of a tile (native
 * MapAdjacentTerrainAny). Neighbours outside the grid read as no flag, since the grid holds no tile there.
 * @param {number[] | Uint8Array} out the eight-slot array to fill
 * @param {Uint32Array} terrain the terrain flags of the grid
 * @param {number} index grid index of the tile
 * @param {number} mask the terrain flag bit(s) tested
 * @returns {void}
 */
export function adjacentTerrainAny(out, terrain, index, mask) {
  for (let i = 0; i < NEIGHBOUR_SLOTS; i++) out[i] = (terrain[index + NEIGHBOUR_DELTAS[i]] & mask) !== 0 ? 1 : 0;
}

/**
 * Inverts every slot of a neighbour array (native MapAdjacentFlagsInvert): a slot becomes 1 when it was 0.
 * @param {number[] | Uint8Array} flags the eight-slot array to invert in place
 * @returns {void}
 */
export function invertAdjacentFlags(flags) {
  for (let i = 0; i < NEIGHBOUR_SLOTS; i++) flags[i] = flags[i] === 0 ? 1 : 0;
}

/**
 * Counts the set slots of a neighbour array (native MapAdjacentFlagsCount).
 * @param {ArrayLike<number>} flags the eight-slot array
 * @returns {number} number of non-zero slots
 */
export function countAdjacentFlags(flags) {
  let count = 0;
  for (let i = 0; i < NEIGHBOUR_SLOTS; i++) if (flags[i] !== 0) count++;
  return count;
}

/**
 * Wraps a slot index into the eight neighbour slots (the native "& 7" of a direction value).
 * @param {number} value a direction value, possibly negative
 * @returns {number} the slot index from 0 to 7
 */
export function wrapSlot(value) {
  return ((value % NEIGHBOUR_SLOTS) + NEIGHBOUR_SLOTS) % NEIGHBOUR_SLOTS;
}

/**
 * Tests a record against a neighbour array: every slot must match its requirement, where the wildcard matches both
 * states and 0 and 1 require an empty and a set neighbour.
 * @param {ArrayLike<number>} adjacent the eight-slot neighbour array
 * @param {{neighbours: number[]}} record the record to test
 * @returns {boolean} true when every slot agrees
 */
function recordAgrees(adjacent, record) {
  for (let i = 0; i < LAST_SLOT; i++) {
    const control = record.neighbours[i];
    if (control !== NEIGHBOUR_ANY && ((control !== 0) !== (adjacent[i] !== 0))) return false;
  }
  return true;
}

/**
 * Finds the first record of a table that agrees with a neighbour array and publishes it to the selection (native
 * MapImageContextMatch). The orientation offset comes from the record's entry for the view orientation (two steps
 * per entry). A cycled match (animation below zero, or zero on a reverse search) advances the record's frame; any
 * other match takes its frame from the animation value.
 * @param {ArrayLike<number>} adjacent the eight-slot neighbour array
 * @param {number} orientation the surface orientation, a value from 0 to 7
 * @param {Array<{neighbours: number[], offsets: number[], value: number, frameCount: number, currentFrame: number}>} records the table
 * @param {number} animation the animation value: a frame index, or a negative value (or zero when reversed) to cycle
 * @param {boolean} reverse true to search the table from its last record
 * @param {{frame: number, recordValue: number, orientationOffset: number}} selection the selection to publish to
 * @returns {number} the one-based ordinal of the matched record, or 0 when none agrees
 */
export function matchRecords(adjacent, orientation, records, animation, reverse, selection) {
  const count = records.length;
  if (count <= 0) return 0;
  for (let ordinal = 0; ordinal < count; ordinal++) {
    const record = records[reverse ? count - ordinal - 1 : ordinal];
    if (!recordAgrees(adjacent, record)) continue;
    selection.orientationOffset = record.offsets[Math.trunc(orientation / 2)];
    selection.recordValue = record.value;
    if (reverse ? animation === 0 : animation < 0) {
      record.currentFrame = (record.currentFrame + 1) % BYTE_RANGE;
      if (record.currentFrame >= record.frameCount) record.currentFrame = 0;
      selection.frame = record.currentFrame;
    } else {
      selection.frame = animation % record.frameCount;
    }
    return ordinal + 1;
  }
  return 0;
}
