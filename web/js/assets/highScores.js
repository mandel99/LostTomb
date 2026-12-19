/**
 * Reader and writer for Save\highscore.jas: a fixed table of 100 score records of 76 bytes each.
 */
import { BinaryReader, decodeCString } from "./binaryReader.js";

/** Number of record slots in the table. */
export const HIGH_SCORE_SLOTS = 100;
/** Size of one record in bytes. */
export const HIGH_SCORE_RECORD_BYTES = 76;
/** Number of detail integers per record. */
export const HIGH_SCORE_DETAIL_COUNT = 6;
/** Size of the player-name field. */
const NAME_BYTES = 32;

/** Known record fields: [public name, byte offset, type]. */
const FIELDS = Object.freeze([
  ["score", 0, "i32"],
  ["mission", 4, "i32"],
  ["name", 8, "name"],
  ["details", 40, "details"],
  ["difficulty", 64, "i32"],
  ["extraField", 68, "i32"],
  ["valid", 72, "bool"],
]);

/** Reads one known field from a record's bytes. */
function readField(bytes, [, offset, type]) {
  const reader = new BinaryReader(bytes, offset);
  switch (type) {
    case "i32": return reader.i32();
    case "bool": return reader.i32() !== 0;
    case "name": return decodeCString(bytes.subarray(offset, offset + NAME_BYTES));
    case "details": return Array.from({ length: HIGH_SCORE_DETAIL_COUNT }, (_, index) => reader.seek(offset + index * 4).i32());
    default: throw new Error(`unknown field type ${type}`);
  }
}

/** Writes one known field into a record's bytes. */
function writeField(bytes, view, [, offset, type], value) {
  switch (type) {
    case "i32": view.setInt32(offset, value, true); break;
    case "bool": view.setInt32(offset, value ? 1 : 0, true); break;
    case "name":
      bytes.fill(0, offset, offset + NAME_BYTES);
      for (let i = 0; i < Math.min(value.length, NAME_BYTES - 1); i++) {
        bytes[offset + i] = value.charCodeAt(i) & 0xff;
      }
      break;
    case "details":
      value.forEach((detail, index) => view.setInt32(offset + index * 4, detail, true));
      break;
    default: throw new Error(`unknown field type ${type}`);
  }
}

/** Parses one record slot into a plain object; `raw` holds its original 76 bytes. */
function parseRecord(bytes) {
  const record = {};
  for (const field of FIELDS) record[field[0]] = readField(bytes, field);
  Object.defineProperty(record, "raw", { value: bytes, enumerable: true });
  return record;
}

/**
 * Parses highscore.jas into its 100 record slots, including empty ones (`valid: false`).
 * Each slot is { score, mission, name, details, difficulty, extraField, valid }.
 */
export function parseHighScores(buf) {
  const bytes = new Uint8Array(buf.slice(0, buf.byteLength));
  const expected = HIGH_SCORE_SLOTS * HIGH_SCORE_RECORD_BYTES;
  if (bytes.byteLength !== expected) {
    throw new Error(`highscore.jas must be ${expected} bytes, got ${bytes.byteLength}`);
  }
  const records = [];
  for (let slot = 0; slot < HIGH_SCORE_SLOTS; slot++) {
    const start = slot * HIGH_SCORE_RECORD_BYTES;
    records.push(parseRecord(bytes.slice(start, start + HIGH_SCORE_RECORD_BYTES)));
  }
  return records;
}

/**
 * Serializes slots back to highscore.jas bytes. Each slot starts from its own `raw` bytes
 * and only changed known fields are patched; missing slots are written as zero records.
 */
export function serializeHighScores(records) {
  const out = new Uint8Array(HIGH_SCORE_SLOTS * HIGH_SCORE_RECORD_BYTES);
  for (let slot = 0; slot < HIGH_SCORE_SLOTS; slot++) {
    const record = records[slot];
    const start = slot * HIGH_SCORE_RECORD_BYTES;
    if (!record) continue;
    const original = record.raw ?? new Uint8Array(HIGH_SCORE_RECORD_BYTES);
    const bytes = new Uint8Array(original);
    const view = new DataView(bytes.buffer);
    for (const field of FIELDS) {
      const [name] = field;
      const changed = Array.isArray(record[name])
        ? record[name].some((value, index) => value !== readField(original, field)[index])
        : record[name] !== readField(original, field);
      if (changed) writeField(bytes, view, field, record[name]);
    }
    out.set(bytes, start);
  }
  return out;
}
