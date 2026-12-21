/**
 * Floodplain settings of the saved game (ChunkFloodplain, the nine DWORDs of FloodplainSettings in game/simulation/FloodSettings.h).
 * The settings are one shared record: the god effects, the nilometer events and the flood season all read and write the same
 * values. This module loads that record from the chunk, holds it on the city state, and writes it back.
 */

/** Field names in stored order (FloodplainSettings; the reserved word is kept as read). */
export const FLOOD_SETTINGS_FIELDS = Object.freeze([
  "initialSeason", "initialDuration", "initialQuality", "season", "duration", "quality", "reserved", "nextQuality", "lastQuality",
]);

/**
 * Reads the floodplain settings from the chunk.
 * @param {{data: Uint8Array}|undefined} section floodplain chunk
 * @returns {Object|null} the settings by field name, or null when the chunk is missing or too short
 */
export function loadFloodSettings(section) {
  if (!section || section.data.length < FLOOD_SETTINGS_FIELDS.length * 4) return null;
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  return Object.fromEntries(FLOOD_SETTINGS_FIELDS.map((name, index) => [name, view.getInt32(index * 4, true)]));
}

/**
 * The settings record the city uses: the live flood world's when it exists, else the one loaded from the saved game.
 * @param {{flood?: {settings?: Object}, floodSettings?: Object}} state city state
 * @returns {Object|undefined} the settings, or undefined when the city has none
 */
export function floodSettingsOf(state) {
  return state.flood?.settings ?? state.floodSettings;
}

/**
 * Writes the settings into the chunk bytes.
 * @param {Uint8Array} bytes baseline chunk bytes, updated in place
 * @param {Object} settings settings by field name
 * @returns {Uint8Array} the bytes
 */
export function encodeFloodSettings(bytes, settings) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  FLOOD_SETTINGS_FIELDS.forEach((name, index) => {
    const value = settings[name];
    if (value !== undefined && index * 4 + 4 <= bytes.length && view.getInt32(index * 4, true) !== (value | 0)) view.setInt32(index * 4, value | 0, true);
  });
  return bytes;
}
