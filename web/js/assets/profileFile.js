/**
 * Reader and writer for Save\<player>.dat, the campaign profile. The campaign index block is kept as opaque bytes.
 */
import { BinaryReader, decodeCString } from "./binaryReader.js";

/** Size of a current profile file. */
export const PROFILE_BYTES = 19100;
/** Size of an older profile file, which has no suffix words. */
export const LEGACY_PROFILE_BYTES = 19052;
/** Size of the campaign index block at the start of the profile; kept opaque. */
const CAMPAIGN_INDEX_BYTES = 6404;
/** Number of mission-name slots. */
const MISSION_NAME_SLOTS = 100;
/** Size of one mission-name slot. */
const MISSION_NAME_BYTES = 50;
/** Size of the saved-game path field. */
const SAVED_PATH_BYTES = 65;
/** Number of values of a byte. */
const BYTE_VALUES = 256;
/** Padding bytes between the saved-game path and the mission records. */
const PATH_PADDING_BYTES = 3;
/** Number of mission-record slots. */
const MISSION_RECORD_SLOTS = 100;
/** Size of one mission record. */
const MISSION_RECORD_BYTES = 76;
/** Number of trailing 16-bit words after the campaign block. */
const SUFFIX_WORDS = 12;
/** Size of the player-name field inside a mission record. */
const PLAYER_NAME_BYTES = 32;

const NAME_COUNT_OFFSET = CAMPAIGN_INDEX_BYTES + MISSION_NAME_SLOTS * MISSION_NAME_BYTES;
const SAVED_PATH_OFFSET = NAME_COUNT_OFFSET + 4;
const RECORDS_OFFSET = SAVED_PATH_OFFSET + SAVED_PATH_BYTES + PATH_PADDING_BYTES;
const SUFFIX_OFFSET = RECORDS_OFFSET + MISSION_RECORD_SLOTS * MISSION_RECORD_BYTES;

/** Mission record fields: [public name, byte offset inside the record, type]. */
const RECORD_FIELDS = Object.freeze([
  ["score", 0, "i32"],
  ["mission", 4, "i32"],
  ["playerName", 8, "name"],
  ["ratingCulture", 40, "i32"],
  ["ratingProsperity", 44, "i32"],
  ["ratingKingdom", 48, "i32"],
  ["population", 52, "i32"],
  ["treasury", 56, "i32"],
  ["months", 60, "i32"],
  ["difficulty", 64, "i32"],
  ["monuments", 68, "i32"],
  ["used", 72, "i32"],
]);

/** Reads one typed field from a byte array at an absolute offset. */
function readValue(bytes, offset, type) {
  if (type === "name") return decodeCString(bytes.subarray(offset, offset + PLAYER_NAME_BYTES));
  return new BinaryReader(bytes, offset).i32();
}

/** Writes one typed field into a byte array at an absolute offset. */
function writeValue(bytes, offset, type, value) {
  if (type === "name") {
    bytes.fill(0, offset, offset + PLAYER_NAME_BYTES);
    for (let i = 0; i < Math.min(value.length, PLAYER_NAME_BYTES - 1); i++) {
      bytes[offset + i] = value.charCodeAt(i) & 255;
    }
    return;
  }
  new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength).setInt32(offset, value, true);
}

/** Parses one mission record starting at a byte offset. */
function parseRecord(bytes, start) {
  const record = {};
  for (const [name, offset, type] of RECORD_FIELDS) {
    record[name] = readValue(bytes, start + offset, type);
  }
  return record;
}

/**
 * Parses a profile file. Returns the saved-game path, the mission names, the 100 mission records,
 * the suffix words (null for legacy files) and `raw` (original bytes).
 */
export function parseProfile(buf) {
  const bytes = new Uint8Array(buf.slice(0, buf.byteLength));
  if (bytes.byteLength !== PROFILE_BYTES && bytes.byteLength !== LEGACY_PROFILE_BYTES) {
    throw new Error(`profile must be ${PROFILE_BYTES} or ${LEGACY_PROFILE_BYTES} bytes, got ${bytes.byteLength}`);
  }
  const reader = new BinaryReader(bytes, NAME_COUNT_OFFSET);
  const missionNameCount = reader.i32();
  const missionNames = [];
  for (let slot = 0; slot < missionNameCount; slot++) {
    const start = CAMPAIGN_INDEX_BYTES + slot * MISSION_NAME_BYTES;
    missionNames.push(decodeCString(bytes.subarray(start, start + MISSION_NAME_BYTES)));
  }
  const missionRecords = [];
  for (let slot = 0; slot < MISSION_RECORD_SLOTS; slot++) {
    missionRecords.push(parseRecord(bytes, RECORDS_OFFSET + slot * MISSION_RECORD_BYTES));
  }
  const suffix = bytes.byteLength === PROFILE_BYTES
    ? Array.from({ length: SUFFIX_WORDS }, (_, index) => new BinaryReader(bytes, SUFFIX_OFFSET + index * 2).u16())
    : null;
  const profile = {
    savedGamePath: decodeCString(bytes.subarray(SAVED_PATH_OFFSET, SAVED_PATH_OFFSET + SAVED_PATH_BYTES)),
    missionNames,
    missionRecords,
    suffix,
  };
  Object.defineProperty(profile, "raw", { value: bytes, enumerable: true });
  return profile;
}

/**
 * Encodes a saved-game path as the profile stores it: one byte a character, cut to the field and closed with a zero.
 * @param {string} path saved-game path
 * @returns {Uint8Array} the bytes of the path field
 */
function savedPathBytes(path) {
  const field = new Uint8Array(SAVED_PATH_BYTES);
  for (let i = 0; i < Math.min(path.length, SAVED_PATH_BYTES - 1); i++) field[i] = path.charCodeAt(i) & (BYTE_VALUES - 1);
  return field;
}

/**
 * Gives a saved-game path the way a profile file returns it. The field holds one byte a character, so a name with a letter
 * outside the Latin code page, or a path longer than the field, comes back changed; comparing with this form finds the file.
 * @param {string} path saved-game path
 * @returns {string} the path after a write and a read of the profile
 */
export function storedSavedGamePath(path) {
  return decodeCString(savedPathBytes(path));
}

/**
 * Serializes a profile back to bytes. Starts from `raw` and patches only the saved-game path,
 * the mission records and the suffix words whose values differ from the parsed ones.
 */
export function serializeProfile(profile) {
  const bytes = new Uint8Array(profile.raw);
  const original = profile.raw;
  if (profile.savedGamePath !== decodeCString(original.subarray(SAVED_PATH_OFFSET, SAVED_PATH_OFFSET + SAVED_PATH_BYTES))) {
    bytes.set(savedPathBytes(profile.savedGamePath), SAVED_PATH_OFFSET);
  }
  profile.missionRecords.forEach((record, slot) => {
    const start = RECORDS_OFFSET + slot * MISSION_RECORD_BYTES;
    const before = parseRecord(original, start);
    for (const [name, offset, type] of RECORD_FIELDS) {
      if (record[name] !== before[name]) writeValue(bytes, start + offset, type, record[name]);
    }
  });
  if (profile.suffix !== null && bytes.byteLength === PROFILE_BYTES) {
    profile.suffix.forEach((word, index) => {
      new DataView(bytes.buffer).setUint16(SUFFIX_OFFSET + index * 2, word, true);
    });
  }
  return bytes;
}

/**
 * Creates an empty profile for a new player as a parsed object. The name is the save file name
 * (Save\<name>.dat) and is not stored inside the file. The campaign index block is zero-filled.
 */
export function createProfile(name) {
  const profile = parseProfile(new ArrayBuffer(PROFILE_BYTES));
  profile.name = name;
  return profile;
}
