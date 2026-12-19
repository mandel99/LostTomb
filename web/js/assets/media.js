/**
 * Audio and video from the game folder. Browsers decode WAV, MP3 and MP4
 * natively; Bink (.bik) cannot be played, so an .mp4 beside it is used instead.
 */

/** Object URLs created here, released by `releaseMediaUrls()`. */
const createdUrls = new Set();

/** Returns a blob URL for a game file, or null when the file is missing. */
export async function mediaUrl(gameFolder, path) {
  const file = await gameFolder.getFile(path);
  if (!file) return null;
  const url = URL.createObjectURL(file);
  createdUrls.add(url);
  return url;
}

/** Frees every blob URL created by `mediaUrl`. */
export function releaseMediaUrls() {
  for (const url of createdUrls) URL.revokeObjectURL(url);
  createdUrls.clear();
}

/** Maps a video path to a playable one: ".bik" becomes the ".mp4" beside it if present. */
export async function playableVideoPath(gameFolder, path) {
  if (!/\.bik$/i.test(path)) return (await gameFolder.has(path)) ? path : null;
  const mp4 = path.replace(/\.bik$/i, ".mp4");
  return (await gameFolder.has(mp4)) ? mp4 : null;
}

/** Plays one sound effect; resolves when it ends (or immediately when missing). */
export async function playSound(gameFolder, path, volume = 1) {
  const url = await mediaUrl(gameFolder, path);
  if (!url) return;
  const audio = new Audio(url);
  audio.volume = volume;
  await audio.play().catch(() => {});
}

/** Single background-music channel that switches tracks smoothly. */
export class MusicPlayer {
  #gameFolder;
  #audio = new Audio();
  #currentPath = null;

  constructor(gameFolder) {
    this.#gameFolder = gameFolder;
    this.#audio.loop = true;
  }

  /** Volume from 0 to 1. */
  set volume(value) {
    this.#audio.volume = Math.min(1, Math.max(0, value));
  }

  /** Starts a track unless it is already playing; missing files are ignored. */
  async play(path) {
    if (path === this.#currentPath) return;
    const url = await mediaUrl(this.#gameFolder, path);
    if (!url) return;
    this.#currentPath = path;
    this.#audio.src = url;
    await this.#audio.play().catch(() => {});
  }

  /** Stops the music. */
  stop() {
    this.#audio.pause();
    this.#currentPath = null;
  }
}

/** Single speech channel (the mission speeches): a new speech replaces the one playing. */
export class SpeechPlayer {
  #gameFolder;
  #audio = new Audio();

  constructor(gameFolder) {
    this.#gameFolder = gameFolder;
  }

  /** Plays a speech at a volume from 0 to 1; missing files are ignored. */
  async play(path, volume = 1) {
    const url = await mediaUrl(this.#gameFolder, path);
    if (!url) return;
    this.#audio.src = url;
    this.#audio.volume = Math.min(1, Math.max(0, volume));
    await this.#audio.play().catch(() => {});
  }

  /** Stops the speech. */
  stop() {
    this.#audio.pause();
  }
}
