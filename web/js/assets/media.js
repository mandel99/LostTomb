/**
 * Sound from the game folder: music and speech streams, and interface effects. Bink movies are played by
 * ui/binkPlayer.js.
 */
import { audioOutput } from "./audioOutput.js";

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

/** Plays one sound effect; resolves when it ends (or immediately when missing). */
export async function playSound(gameFolder, path, volume = 1) {
  const url = await mediaUrl(gameFolder, path);
  if (!url) return;
  const audio = new Audio(url);
  audio.volume = volume;
  await audio.play().catch(() => {});
}

/**
 * One streamed sound channel (native DigitalSoundStream): a new track replaces the one playing, the volume moves from 0 to 1,
 * and a missing file leaves the channel silent. Subclasses only add how a channel is used.
 */
class SoundStream {
  #gameFolder;
  #audio = new Audio();
  #currentPath = null;
  /** Path that is still being read, so the channel counts as playing meanwhile. */
  #pendingPath = null;
  /** Files that the game folder does not have, so a request repeated every frame does not search again. */
  #missing = new Set();

  constructor(gameFolder) {
    this.#gameFolder = gameFolder;
  }

  /** Volume from 0 to 1. */
  get volume() {
    return this.#audio.volume;
  }

  set volume(value) {
    this.#audio.volume = Math.min(1, Math.max(0, value));
  }

  /** Whether a track plays or is being read (native DigitalSoundStreamIsPlaying). */
  get playing() {
    return this.#pendingPath !== null || (this.#currentPath !== null && !this.#audio.paused && !this.#audio.ended);
  }

  /**
   * Starts a track unless it is already playing; missing files are ignored.
   * @param {string} path path inside the game folder
   * @param {{loop?: boolean}} [options] whether the track repeats until it is stopped
   * @returns {Promise<void>} resolves when the track started
   */
  async play(path, { loop = true } = {}) {
    if (this.playing && path === (this.#pendingPath ?? this.#currentPath)) return;
    if (this.#missing.has(path)) return;
    this.#pendingPath = path;
    const url = await mediaUrl(this.#gameFolder, path);
    // Another track was asked for, or the channel was stopped, while the file was read.
    if (this.#pendingPath !== path) return;
    if (!url) {
      this.#pendingPath = null;
      this.#missing.add(path);
      return;
    }
    this.#currentPath = path;
    this.#audio.loop = loop;
    this.#audio.src = url;
    const started = this.#audio.play();
    this.#pendingPath = null;
    await started?.catch(() => {});
  }

  /** Stops the track. */
  stop() {
    this.#audio.pause();
    this.#currentPath = null;
    this.#pendingPath = null;
  }
}

/** The background-music channel (native stream 0): the menu theme, the city music and the battle track. */
export class MusicPlayer extends SoundStream {}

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

/** The city ambience channel (native stream 2), also used by the locust, frog and hailstorm tracks. */
export class AmbientLoop extends SoundStream {}

/**
 * Interface sound effects through the shared Web Audio output, decoded once so a click sounds without
 * delay. Like the native sample request, a sound that is still playing is not started again.
 */
export class SoundEffects {
  #gameFolder;
  #loading = new Map();
  #ready = new Map();
  #playing = new Set();

  constructor(gameFolder) {
    this.#gameFolder = gameFolder;
  }

  /** Reads and decodes a sound file once; resolves to null when it is missing or unreadable. */
  #buffer(path) {
    if (!this.#loading.has(path)) {
      this.#loading.set(path, (async () => {
        const bytes = await this.#gameFolder.tryReadBytes(path);
        const buffer = bytes ? await audioOutput().decodeAudioData(bytes).catch(() => null) : null;
        if (buffer) this.#ready.set(path, buffer);
        return buffer;
      })());
    }
    return this.#loading.get(path);
  }

  /** Loads a sound ahead of its first use. */
  prepare(path) {
    return this.#buffer(path);
  }

  /**
   * Plays a sound at a volume from 0 to 1 unless it is already playing, with a stereo position from -1 (left) to 1 (right).
   * A prepared sound starts synchronously, inside the input handler that asked for it, which phones require.
   */
  play(path, volume = 1, pan = 0) {
    if (this.#playing.has(path)) return;
    const buffer = this.#ready.get(path);
    if (!buffer) {
      // The native sample cache loads a file the moment it is asked for (DigitalSoundLoadSampleCache), so the first play
      // waits for the decode and then sounds.
      this.#playing.add(path);
      void this.#buffer(path).then((loaded) => {
        this.#playing.delete(path);
        if (loaded) this.play(path, volume, pan);
      });
      return;
    }
    const audio = audioOutput();
    const source = audio.createBufferSource();
    const gain = audio.createGain();
    gain.gain.value = Math.min(1, Math.max(0, volume));
    source.buffer = buffer;
    if (pan !== 0) {
      const panner = audio.createStereoPanner();
      panner.pan.value = Math.min(1, Math.max(-1, pan));
      source.connect(gain).connect(panner).connect(audio.destination);
    } else {
      source.connect(gain).connect(audio.destination);
    }
    this.#playing.add(path);
    source.addEventListener("ended", () => this.#playing.delete(path));
    source.start();
  }
}
