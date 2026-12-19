/**
 * Reader for text INI files (Language.inf, Pharaoh.ini): `[Section]` headers and `key=value` lines.
 */
import { decodeText } from "./binaryReader.js";

/** Returns { [section]: { [key]: value } }; keys before any header go under the "" section. */
export function parseInf(buf) {
  const result = { "": {} };
  let current = result[""];
  for (const rawLine of decodeText(buf).split(/\r?\n/)) {
    const line = rawLine.trim();
    if (line === "" || line.startsWith(";")) continue;
    if (line.startsWith("[") && line.endsWith("]")) {
      const name = line.slice(1, -1).trim();
      result[name] ??= {};
      current = result[name];
      continue;
    }
    const eq = line.indexOf("=");
    if (eq > 0) current[line.slice(0, eq).trim()] = line.slice(eq + 1).trim();
  }
  return result;
}
