/**
 * Reader and writer for Pharaoh.inf, the binary settings record. Unknown bytes are kept and written back unchanged.
 */
import { BinaryReader, decodeCString } from "./binaryReader.js";

/** Total size of the settings record in bytes. */
export const SETTINGS_BYTES = 564;
/** Size of the zero-terminated player name field. */
const PLAYER_NAME_BYTES = 32;

/** Known fields: [public name, byte offset, type]. Types: i8, u8, i32, u32, char (one byte as a letter), name. */
const FIELDS = Object.freeze([
  ["desktopColorDepth", 0, "i32"],
  ["fullscreen", 4, "i32"],
  ["paused", 8, "u8"],
  ["cdDriveLetter", 10, "char"],
  ["soundEffectsEnabled", 11, "u8"],
  ["soundMusicEnabled", 12, "u8"],
  ["soundSpeechEnabled", 13, "u8"],
  ["displayMode", 16, "i32"],
  ["gameSpeed", 20, "i32"],
  ["scrollSpeed", 24, "i32"],
  ["playerName", 28, "name"],
  ["debugGridOverlay", 60, "i32"],
  ["lastAdvisor", 76, "i32"],
  ["missionId", 80, "i8"],
  ["campaign", 81, "u8"],
  ["previousCampaignLink", 82, "u8"],
  ["campaignLink", 83, "i8"],
  ["tooltips", 84, "i32"],
  ["startingFavor", 88, "i32"],
  ["personalSavingsLastMission", 92, "i32"],
  ["currentMissionId", 96, "i32"],
  ["isCustomScenario", 100, "i32"],
  ["soundCityEnabled", 104, "u8"],
  ["warnings", 105, "u8"],
  ["monthlyAutosave", 106, "u8"],
  ["pyramidSpeedup", 107, "u8"],
  ["soundEffectsVolume", 108, "i32"],
  ["soundMusicVolume", 112, "i32"],
  ["soundSpeechVolume", 116, "i32"],
  ["soundCityVolume", 120, "i32"],
  ["ram", 128, "i32"],
  ["cpu", 132, "i32"],
  ["displayModeStart", 140, "i32"],
  ["autosave", 148, "i32"],
  ["messageFilter", 152, "u32"],
  ["difficulty", 552, "i32"],
  ["godsEnabled", 556, "i32"],
  ["classicalNames", 560, "u8"],
  ["checkCd", 561, "u8"],
]);

/** Writes one known field into the byte array; names are zero-padded and only written when changed. */
function writeField(bytes, view, [, offset, type], value) {
  switch (type) {
    case "i32": view.setInt32(offset, value, true); break;
    case "u32": view.setUint32(offset, value, true); break;
    case "i8": view.setInt8(offset, value); break;
    case "u8": view.setUint8(offset, value); break;
    case "char": view.setUint8(offset, value.charCodeAt(0)); break;
    case "name": {
      bytes.fill(0, offset, offset + PLAYER_NAME_BYTES);
      for (let i = 0; i < Math.min(value.length, PLAYER_NAME_BYTES - 1); i++) {
        bytes[offset + i] = value.charCodeAt(i) & 0xff;
      }
      break;
    }
    default: throw new Error(`unknown field type ${type}`);
  }
}

/** Reads one known field from the record. */
function readField(bytes, [, offset, type]) {
  const reader = new BinaryReader(bytes, offset);
  switch (type) {
    case "i32": return reader.i32();
    case "u32": return reader.u32();
    case "i8": return reader.i8();
    case "u8": return reader.u8();
    case "char": return String.fromCharCode(reader.u8());
    case "name": return decodeCString(bytes.subarray(offset, offset + PLAYER_NAME_BYTES));
    default: throw new Error(`unknown field type ${type}`);
  }
}

/**
 * Parses Pharaoh.inf. Returns the known settings as named fields plus `raw`, the original bytes.
 * Throws when the record is not the expected size.
 */
export function parseSettings(buf) {
  const bytes = new Uint8Array(buf.slice(0, buf.byteLength));
  if (bytes.byteLength !== SETTINGS_BYTES) {
    throw new Error(`Pharaoh.inf must be ${SETTINGS_BYTES} bytes, got ${bytes.byteLength}`);
  }
  const settings = {};
  for (const field of FIELDS) settings[field[0]] = readField(bytes, field);
  Object.defineProperty(settings, "raw", { value: bytes, enumerable: true });
  return settings;
}

/**
 * Serializes settings back to Pharaoh.inf bytes. Starts from the original bytes (kept in `raw`)
 * and patches only the known fields whose values differ from the parsed ones.
 */
export function serializeSettings(settings) {
  const bytes = new Uint8Array(settings.raw);
  const view = new DataView(bytes.buffer);
  for (const field of FIELDS) {
    const [name] = field;
    if (settings[name] !== readField(settings.raw, field)) {
      writeField(bytes, view, field, settings[name]);
    }
  }
  return bytes;
}
