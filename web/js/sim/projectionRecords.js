/**
 * Projection records of the startup geometry: the thirteen-word part record of a monument (native ProjectionRecord,
 * game/core/RecordGeometry.c), its projection update (ProjectionRecordUpdate, ProjectionRecordsUpdate) and the
 * royal tomb part tables that the startup projects (game/scenario/SceneMonumentImages.c, ConstructRoyalTombs). The
 * tile rectangles of each tomb come from projectionRecordData.js; the view scale and step are the tile half sizes.
 * Words are unsigned 32-bit values, so every product and difference wraps the way the native x86 code does.
 */
import { MAP_SIDE, TILE_HALF_HEIGHT, TILE_HALF_WIDTH } from "../render/cityGeometry.js";
import { ABU_SIMBEL_RECTANGLES, CAESAREUM_RECTANGLES, ROYAL_TOMB_RECTANGLES } from "./projectionRecordData.js";

/** Seed rows of the non-tomb monuments that the startup projects, keyed by monument name. */
const MONUMENT_SEED_ROWS = Object.freeze({ abuSimbel: ABU_SIMBEL_RECTANGLES, caesareum: CAESAREUM_RECTANGLES });

/** Cached part tables of the seeded monuments, keyed by monument name. */
const seededPartTables = new Map();

/** Special part index of each royal tomb (native defaults shaftPart: the part the tomb's special tile test uses). */
export const ROYAL_TOMB_SPECIAL_PART = Object.freeze({ small: 166, medium: 10, large: 436, grand: 31 });

/** Part count of each royal tomb (native static count checks: 167, 158, 437, 513). */
export const ROYAL_TOMB_PART_COUNT = Object.freeze({ small: 167, medium: 158, large: 437, grand: 513 });

/** Map of the cached part tables, keyed by tomb name. */
const tombPartTables = new Map();

/**
 * Wraps a value to an unsigned 32-bit word (native x86 wraparound).
 * @param {number} value any integer
 * @returns {number} the value modulo 2^32, non-negative
 */
function word(value) {
  return value >>> 0;
}

/**
 * Multiplies two words with 32-bit wraparound (native unsigned product).
 * @param {number} a first word
 * @param {number} b second word
 * @returns {number} the product modulo 2^32
 */
function wordProduct(a, b) {
  return Math.imul(a, b) >>> 0;
}

/**
 * Creates a projection record with all thirteen words zero except the map position and the two preserved words
 * (native ProjectionRecordCopy of a CRect-style temporary: left, top, right and bottom).
 * @param {number} mapX tile column of the part
 * @param {number} mapY tile row of the part
 * @param {number} preservedWord2 square size of the part (CRect right)
 * @param {number} preservedWord3 part kind or index (CRect bottom)
 * @returns {{mapX: number, mapY: number, preservedWord2: number, preservedWord3: number, mapTileOffset: number,
 *   differenceStep: number, sumStep: number, reverseDifferenceStep: number, reverseSumStep: number,
 *   sumScale: number, reverseDifferenceScale: number, reverseSumScale: number, differenceScale: number}}
 *   the new record
 */
export function createProjectionRecord(mapX, mapY, preservedWord2, preservedWord3) {
  return {
    mapX: word(mapX), mapY: word(mapY),
    preservedWord2: word(preservedWord2), preservedWord3: word(preservedWord3),
    mapTileOffset: 0, differenceStep: 0, sumStep: 0, reverseDifferenceStep: 0, reverseSumStep: 0,
    sumScale: 0, reverseDifferenceScale: 0, reverseSumScale: 0, differenceScale: 0,
  };
}

/**
 * Returns the startup projection settings: scale is the tile half height and step the tile half width (native
 * settings of SceneBindMonumentImages).
 * @returns {{scale: number, step: number}} the settings
 */
export function startupProjectionSettings() {
  return { scale: TILE_HALF_HEIGHT, step: TILE_HALF_WIDTH };
}

/**
 * Projects one record from its map position (native ProjectionRecordUpdate): the tile offset, the difference and
 * sum words, and their scaled and stepped forms with the reverse signs.
 * @param {ReturnType<typeof createProjectionRecord>} record record whose mapX and mapY are read; words 4..12 are written
 * @param {{scale: number, step: number}} settings projection scale and step
 * @returns {ReturnType<typeof createProjectionRecord>} the same record
 */
export function projectionRecordUpdate(record, settings) {
  const x = word(record.mapX);
  const y = word(record.mapY);
  const onePlusStep = word(settings.step + 1);
  const difference = word(x - y);
  const sum = word(x + y);
  const scaledSum = wordProduct(sum, settings.scale);
  const steppedSum = wordProduct(sum, onePlusStep);
  const reverseDifference = word(y - x);
  record.mapTileOffset = word(x + wordProduct(y, MAP_SIDE));
  record.differenceStep = wordProduct(difference, onePlusStep);
  record.sumScale = scaledSum;
  record.sumStep = steppedSum;
  record.differenceScale = wordProduct(difference, settings.scale);
  record.reverseSumStep = word(0 - steppedSum);
  record.reverseDifferenceScale = wordProduct(reverseDifference, settings.scale);
  record.reverseDifferenceStep = wordProduct(reverseDifference, onePlusStep);
  record.reverseSumScale = word(0 - scaledSum);
  return record;
}

/**
 * Projects the first count records in place (native ProjectionRecordsUpdate).
 * @param {Array<ReturnType<typeof createProjectionRecord>>} records records to update
 * @param {number} count number of leading records to project
 * @param {{scale: number, step: number}} settings projection scale and step
 * @returns {Array<ReturnType<typeof createProjectionRecord>>} the same array
 */
export function projectionRecordsUpdate(records, count, settings) {
  for (let index = 0; index < count; index++) projectionRecordUpdate(records[index], settings);
  return records;
}

/**
 * Builds and projects the records of one royal tomb from its static rectangles (native ConstructRoyalTombs followed by
 * the startup projection of its part array).
 * @param {"small" | "medium" | "large" | "grand"} tomb royal tomb name
 * @param {{scale: number, step: number}} [settings] projection settings; defaults to the startup settings
 * @returns {Array<ReturnType<typeof createProjectionRecord>>} one record per part, in native part order
 */
export function royalTombProjectionRecords(tomb, settings = startupProjectionSettings()) {
  const rows = ROYAL_TOMB_RECTANGLES[tomb];
  if (!rows) throw new Error(`unknown royal tomb: ${tomb}`);
  const records = rows.map(([x, y, kind, index]) => createProjectionRecord(x, y, kind, index));
  return projectionRecordsUpdate(records, records.length, settings);
}

/**
 * Part table of a royal tomb for placement: signed tile offsets, square size and kind of each part, in native order.
 * Computed once per tomb and cached.
 * @param {"small" | "medium" | "large" | "grand"} tomb royal tomb name
 * @returns {ReadonlyArray<{dx: number, dy: number, size: number, kind: number}>} frozen part table
 */
export function royalTombPartTable(tomb) {
  if (!tombPartTables.has(tomb)) {
    const parts = royalTombProjectionRecords(tomb).map((record) => Object.freeze({
      dx: record.mapX | 0,
      dy: record.mapY | 0,
      size: record.preservedWord2,
      kind: record.preservedWord3,
    }));
    tombPartTables.set(tomb, Object.freeze(parts));
  }
  return tombPartTables.get(tomb);
}

/**
 * Part table of a seeded monument (Abu Simbel or Caesareum) for placement: signed tile offsets, square size and kind of
 * each part, in native order, projected with the startup settings. Computed once per monument and cached.
 * @param {"abuSimbel" | "caesareum"} monument monument name
 * @returns {ReadonlyArray<{dx: number, dy: number, size: number, kind: number}>} frozen part table
 */
export function monumentPartTable(monument) {
  const rows = MONUMENT_SEED_ROWS[monument];
  if (!rows) throw new Error(`unknown seeded monument: ${monument}`);
  if (!seededPartTables.has(monument)) {
    const records = rows.map(([x, y, size, kind]) => createProjectionRecord(x, y, size, kind));
    const parts = projectionRecordsUpdate(records, records.length, startupProjectionSettings()).map((record) =>
      Object.freeze({ dx: record.mapX | 0, dy: record.mapY | 0, size: record.preservedWord2, kind: record.preservedWord3 }));
    seededPartTables.set(monument, Object.freeze(parts));
  }
  return seededPartTables.get(monument);
}
