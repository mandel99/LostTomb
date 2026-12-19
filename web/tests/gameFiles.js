// Test helper: reads files from a local game installation when one is available.
// Set LOSTTOMB_GAME_DIR to override the default path. Tests that need game files
// call `gameFile()` and skip themselves when it returns null (e.g. on CI).
import { existsSync, readFileSync, readdirSync } from "node:fs";
import { join } from "node:path";

const DEFAULT_DIR = "C:/Program Files (x86)/GOG.com/Pharaoh";

/** Folder of the local game installation, or null when none is present. */
export const GAME_DIR = [process.env.LOSTTOMB_GAME_DIR, DEFAULT_DIR].find((d) => d && existsSync(d)) ?? null;

/** Reads a game file (path relative to the game folder) as an ArrayBuffer, or null. */
export function gameFile(relativePath) {
  if (!GAME_DIR) return null;
  const full = join(GAME_DIR, relativePath);
  if (!existsSync(full)) return null;
  const data = readFileSync(full);
  return data.buffer.slice(data.byteOffset, data.byteOffset + data.byteLength);
}

/** Lists file names in a game subfolder, or [] when unavailable. */
export function gameDir(relativePath = "") {
  if (!GAME_DIR) return [];
  const full = join(GAME_DIR, relativePath);
  return existsSync(full) ? readdirSync(full) : [];
}
