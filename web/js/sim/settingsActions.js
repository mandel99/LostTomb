/**
 * Settings changes made by the options windows, ported from game/ui/SettingsActions.c.
 * Functions change the parsed Pharaoh.inf object in place; sound side effects are
 * returned as `{ stopStream }` so the caller applies them to the audio player.
 */

/** Adjust direction of the arrow buttons (button parameter in the original). */
export const Adjust = Object.freeze({ Up: 0, Down: 1 });

/** Audio streams of the original sound device. */
export const SoundStream = Object.freeze({ Music: 0, Speech: 1, City: 2 });

/** Sound toggles in the order of the sound options window (button parameter 1..4). */
export const SoundToggle = Object.freeze({ Music: 1, Speech: 2, Effects: 3, City: 4 });

/** Number of message-filter options in the game options window (bits 1..12). */
export const GAME_OPTION_COUNT = 12;

/** Adds or subtracts `step` and clamps to 0..100 (AdjustValue). */
export function adjustValue(value, direction, step) {
  const next = direction === Adjust.Down ? value - step : direction === Adjust.Up ? value + step : value;
  return Math.min(100, Math.max(0, next));
}

/** Remembers the values the Cancel buttons restore (SettingsActionDefaults, taken when a window opens). */
export function captureDefaults(settings) {
  const {
    soundMusicEnabled, soundSpeechEnabled, soundEffectsEnabled, soundCityEnabled,
    soundMusicVolume, soundSpeechVolume, soundEffectsVolume, soundCityVolume,
    gameSpeed, scrollSpeed,
  } = settings;
  return {
    musicEnabled: soundMusicEnabled, speechEnabled: soundSpeechEnabled,
    effectsEnabled: soundEffectsEnabled, cityEnabled: soundCityEnabled,
    musicVolume: soundMusicVolume, speechVolume: soundSpeechVolume,
    effectsVolume: soundEffectsVolume, cityVolume: soundCityVolume,
    gameSpeed, scrollSpeed,
  };
}

/** Flips one sound toggle; turning music, speech or city sounds off stops that stream (SettingsSoundToggle). */
export function toggleSound(settings, toggle) {
  const flip = (field, stream) => {
    settings[field] = settings[field] ? 0 : 1;
    return { stopStream: settings[field] ? null : stream };
  };
  switch (toggle) {
    case SoundToggle.Music: return flip("soundMusicEnabled", SoundStream.Music);
    case SoundToggle.Speech: return flip("soundSpeechEnabled", SoundStream.Speech);
    case SoundToggle.Effects: return flip("soundEffectsEnabled", null);
    case SoundToggle.City: return flip("soundCityEnabled", SoundStream.City);
    default: return { stopStream: null };
  }
}

/** Volume fields by sound toggle; volumes move in steps of 1. */
const VOLUME_FIELDS = Object.freeze({
  [SoundToggle.Music]: "soundMusicVolume",
  [SoundToggle.Speech]: "soundSpeechVolume",
  [SoundToggle.Effects]: "soundEffectsVolume",
  [SoundToggle.City]: "soundCityVolume",
});

/** Raises or lowers one volume (Settings*VolumeAdjust). */
export function adjustVolume(settings, toggle, direction) {
  const field = VOLUME_FIELDS[toggle];
  settings[field] = adjustValue(settings[field], direction, 1);
}

/** Restores every sound value captured when the window opened (SettingsSoundCancel). */
export function cancelSound(settings, defaults) {
  Object.assign(settings, {
    soundMusicEnabled: defaults.musicEnabled, soundSpeechEnabled: defaults.speechEnabled,
    soundEffectsEnabled: defaults.effectsEnabled, soundCityEnabled: defaults.cityEnabled,
    soundMusicVolume: defaults.musicVolume, soundSpeechVolume: defaults.speechVolume,
    soundEffectsVolume: defaults.effectsVolume, soundCityVolume: defaults.cityVolume,
  });
  return { stopStream: settings.soundMusicEnabled ? null : SoundStream.Music };
}

/** Raises or lowers the scroll speed in steps of 10 (SettingsScrollSpeedAdjust). */
export function adjustScrollSpeed(settings, direction) {
  settings.scrollSpeed = adjustValue(settings.scrollSpeed, direction, 10);
}

/** Lowest and highest game speed and the step of one arrow click (SettingsChangeGameSpeed). */
const GAME_SPEED_MIN = 10;
const GAME_SPEED_MAX = 100;
const GAME_SPEED_STEP = 10;

/**
 * Raises or lowers the game speed by 10 within 10 to 100 (native SettingsChangeGameSpeed); the map editor keeps it.
 * @param {{gameSpeed: number}} settings settings record, changed in place
 * @param {number} direction Adjust value
 * @param {boolean} [editor] true in the map editor
 * @returns {void}
 */
export function adjustGameSpeed(settings, direction, editor = false) {
  if (editor) return;
  if (direction === Adjust.Down) settings.gameSpeed -= GAME_SPEED_STEP;
  else if (direction === Adjust.Up) settings.gameSpeed += GAME_SPEED_STEP;
  settings.gameSpeed = Math.min(GAME_SPEED_MAX, Math.max(GAME_SPEED_MIN, settings.gameSpeed));
}

/** Restores game and scroll speed (SettingsSpeedCancel). */
export function cancelSpeed(settings, defaults) {
  settings.gameSpeed = defaults.gameSpeed;
  settings.scrollSpeed = defaults.scrollSpeed;
}

/** Returns true when message option `index` (0..11) is enabled; bit n is `2 << n`. */
export function isGameOptionEnabled(flags, index) {
  return (flags & (2 << index)) !== 0;
}

/** Flips message option `index` (0..11) and returns the new flags (SettingsOptionToggle). */
export function toggleGameOption(flags, index) {
  return index >= 0 && index < GAME_OPTION_COUNT ? (flags ^ (2 << index)) >>> 0 : flags;
}
