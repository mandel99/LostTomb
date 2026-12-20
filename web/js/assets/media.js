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

/**
 * Interface sound effects through Web Audio, decoded once so a click sounds without delay. Like the
 * native sample request, a sound that is still playing is not started again.
 */
export class SoundEffects {
  #gameFolder;
  #audio = null;
  #buffers = new Map();
  #playing = new Set();

  constructor(gameFolder) {
    this.#gameFolder = gameFolder;
  }

  /** Reads and decodes a sound file once; resolves to null when it is missing or unreadable. */
  #buffer(path) {
    if (!this.#buffers.has(path)) {
      this.#buffers.set(path, (async () => {
        const bytes = await this.#gameFolder.tryReadBytes(path);
        if (!bytes) return null;
        this.#audio ??= new AudioContext();
        return this.#audio.decodeAudioData(bytes.slice().buffer).catch(() => null);
      })());
    }
    return this.#buffers.get(path);
  }

  /** Loads a sound ahead of its first use. */
  prepare(path) {
    return this.#buffer(path);
  }

  /** Plays a sound at a volume from 0 to 1 unless it is already playing. */
  async play(path, volume = 1) {
    if (this.#playing.has(path)) return;
    const buffer = await this.#buffer(path);
    if (!buffer || this.#playing.has(path)) return;
    if (this.#audio.state === "suspended") await this.#audio.resume().catch(() => null);
    const source = this.#audio.createBufferSource();
    const gain = this.#audio.createGain();
    gain.gain.value = Math.min(1, Math.max(0, volume));
    source.buffer = buffer;
    source.connect(gain).connect(this.#audio.destination);
    this.#playing.add(path);
    source.addEventListener("ended", () => this.#playing.delete(path));
    source.start();
  }
}
