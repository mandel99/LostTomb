/**
 * Reader for Pharaoh_Text.eng, the UI string table (groups of zero-terminated strings).
 */
import { BinaryReader, decodeCString } from "./binaryReader.js";

/** Bytes of the file header before the group index. */
export const TEXT_HEADER_BYTES = 28;
/** Number of group index records in the file. */
export const TEXT_GROUP_COUNT = 1000;
/** Bytes per group index record (text offset + one unobserved word). */
const GROUP_RECORD_BYTES = 8;
/** Bytes of the group index region, directly after the header. */
const TEXT_INDEX_BYTES = TEXT_GROUP_COUNT * GROUP_RECORD_BYTES;
/** Byte where the string payload starts; group offsets are relative to it. */
export const TEXT_PAYLOAD_START = TEXT_HEADER_BYTES + TEXT_INDEX_BYTES;
/** Characters below this code are treated as control bytes between strings. */
const FIRST_PRINTABLE = 32;

/**
 * Returns true when a zero byte at `pos` ends an entry: it follows a printable
 * byte or another zero byte (the same rule the native selector uses).
 */
function isEntryTerminator(bytes, pos) {
  if (bytes[pos] !== 0) return false;
  if (pos === 0) return true;
  const previous = bytes[pos - 1];
  return previous >= FIRST_PRINTABLE || previous === 0;
}

/** Catalog of UI strings addressed by group number and entry index. */
class TextCatalog {
  #bytes;
  #groupStarts;

  /** Stores the payload bytes and the start offset of every group. */
  constructor(bytes, groupStarts) {
    this.#bytes = bytes;
    this.#groupStarts = groupStarts;
  }

  /** Number of groups in the table. */
  get groupCount() {
    return this.#groupStarts.length;
  }

  /** Returns entry `index` of `group` as a string, or '' when it does not exist. */
  get(group, index) {
    const start = this.#startOf(group);
    if (start === null) return "";
    const end = this.#endOf(group);
    const pos = this.#entryPosition(start, end, index);
    if (pos === null || pos >= end) return "";
    let stop = pos;
    while (stop < end && this.#bytes[stop] !== 0) stop++;
    return decodeCString(this.#bytes.subarray(pos, stop));
  }

  /** Returns every entry of `group` as an array of strings (empty array if none). */
  group(group) {
    const start = this.#startOf(group);
    if (start === null) return [];
    const end = this.#endOf(group);
    const out = [];
    let pos = start;
    while (pos < end) {
      const from = this.#skipControls(pos, end);
      let stop = from;
      while (stop < end && this.#bytes[stop] !== 0) stop++;
      if (from < end) out.push(decodeCString(this.#bytes.subarray(from, stop)));
      pos = stop + 1;
    }
    return out;
  }

  /** Start offset of a group in the payload, or null when the group is invalid. */
  #startOf(group) {
    if (!Number.isInteger(group) || group < 0 || group >= this.groupCount) return null;
    return this.#groupStarts[group];
  }

  /** Offset where the next larger group starts (or the payload end), used as the group limit. */
  #endOf(group) {
    const start = this.#groupStarts[group];
    let end = this.#bytes.length;
    for (const other of this.#groupStarts) {
      if (other > start && other < end) end = other;
    }
    return end;
  }

  /** Walks the zero terminators inside [start, end) to find where entry `index` begins (null if past the group). */
  #entryPosition(start, end, index) {
    let pos = start;
    let remaining = index;
    while (remaining > 0) {
      if (pos >= end) return null;
      if (isEntryTerminator(this.#bytes, pos)) remaining--;
      pos++;
    }
    return this.#skipControls(pos, end);
  }

  /** Skips control bytes (including zeros) that precede a string. */
  #skipControls(pos, limit) {
    let p = pos;
    while (p < limit && this.#bytes[p] < FIRST_PRINTABLE) p++;
    return p;
  }
}

/**
 * Parses Pharaoh_Text.eng.
 * Returns { groupCount, get(group, index), group(group) }.
 */
export function parseTextEng(arrayBuffer) {
  const reader = new BinaryReader(arrayBuffer);
  const payload = new Uint8Array(arrayBuffer, Math.min(TEXT_PAYLOAD_START, reader.length));
  const groupStarts = [];
  reader.seek(TEXT_HEADER_BYTES);
  for (let g = 0; g < TEXT_GROUP_COUNT; g++) {
    groupStarts.push(reader.i32());
    reader.u32(); // unobserved word of the group record
  }
  const catalog = new TextCatalog(payload, groupStarts);
  return {
    get groupCount() { return catalog.groupCount; },
    get: (group, index) => catalog.get(group, index),
    group: (group) => catalog.group(group),
  };
}
