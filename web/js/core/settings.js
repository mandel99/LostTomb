/**
 * Game settings kept in Pharaoh.inf in the game folder, as the original does.
 * Original owner: game/runtime/SettingsLoad.c.
 */
import { parseSettings, serializeSettings } from "../assets/settingsFile.js";

export const SETTINGS_FILE = "Pharaoh.inf";

/** Loads Pharaoh.inf; returns null when the file is missing. */
export async function loadSettings(gameFolder) {
  const bytes = await gameFolder.tryReadBytes(SETTINGS_FILE);
  return bytes ? parseSettings(bytes) : null;
}

/** Writes the settings back to Pharaoh.inf. */
export async function saveSettings(gameFolder, settings) {
  await gameFolder.writeBytes(SETTINGS_FILE, serializeSettings(settings));
}

/** Applies the music switch and volume to the music player. */
export function applyMusicSettings(music, settings) {
  music.volume = settings.soundMusicVolume / 100;
  if (!settings.soundMusicEnabled) music.stop();
}
