/**
 * Reader for Pharaoh.ini: the memory and processor values the installer wrote.
 *
 * Original owner: game/runtime/SettingsIni.c (SettingsReadIni, IniFindKey, IniParseInteger).
 */
import { decodeText } from "./binaryReader.js";

/**
 * Number after the first "=" that follows the first occurrence of a key; without the key the search starts at the beginning.
 * @param {string} text the file
 * @param {string} key name to find
 * @returns {?number} the number (zero without digits), or null when no "=" follows
 */
function iniNumber(text, key) {
  const equals = text.indexOf("=", Math.max(0, text.indexOf(key)));
  if (equals < 0) return null;
  return Number(/^\s*([+-]?\d+)/.exec(text.slice(equals + 1))?.[1] ?? 0) | 0;
}

/**
 * Values Pharaoh.ini gives to the settings.
 * @param {ArrayBuffer} buffer the file
 * @returns {{ram?: number, cpu?: number}} the values found
 */
export function parseSettingsIni(buffer) {
  const text = decodeText(buffer);
  const values = {};
  const ram = iniNumber(text, "RAM");
  if (ram !== null) values.ram = ram;
  // Only the memory is read without its key.
  const cpu = text.indexOf("CPU") > 0 ? iniNumber(text, "CPU") : null;
  if (cpu !== null) values.cpu = cpu;
  return values;
}
