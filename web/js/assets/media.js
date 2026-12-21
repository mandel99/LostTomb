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
 * Ambient loop on its own channel, used for the locust swarm (stream 2 of the native city ambience). A new track
 * replaces the one playing; `stop()` silences it.
 */
export class AmbientLoop {
  #gameFolder;
  #audio = new Audio();
  #currentPath = null;

  constructor(gameFolder) {
    this.#gameFolder = gameFolder;
  }

  /** Volume from 0 to 1. */
  set volume(value) {
    this.#audio.volume = Math.min(1, Math.max(0, value));
  }

  /** Starts a track, looping; a track already playing is left alone and missing files are ignored. */
  async play(path) {
    if (path === this.#currentPath) return;
    const url = await mediaUrl(this.#gameFolder, path);
    if (!url) return;
    this.#currentPath = path;
    this.#audio.loop = true;
    this.#audio.src = url;
    await this.#audio.play().catch(() => {});
  }

  /** Stops the track. */
  stop() {
    this.#audio.pause();
    this.#currentPath = null;
  }
}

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
