/**
 * Plays a Bink movie of the game the way the original video player does (VideoPlayerPlay and
 * VideoPlayerPlayLoop in game/runtime/VideoPlayer.c): the music, city and speech streams stop, the
 * movie is drawn at its own size in the middle of a black screen with the cursor hidden, its sound comes
 * from the movie itself at full volume (the original sets no movie volume), and a key press or a left
 * mouse press (a touch on phones) ends it.
 *
 * Frames and sound are decoded a little ahead of the picture shown, so a slow frame never delays the
 * sound; the picture follows the sound as it is heard.
 */
import { el, place, render } from "./dom.js";
import { BinkAudioDecoder, BinkVideoDecoder, parseBink, yuvToRgba } from "../assets/bink/index.js";
import { audioOutput, outputDelay } from "../assets/audioOutput.js";

/** Size of the area the interface is laid out in; the movie is centred in it. */
const SCREEN_WIDTH = 640;
const SCREEN_HEIGHT = 480;
/** Seconds of movie decoded ahead of the picture shown. */
const DECODE_AHEAD_SECONDS = 0.5;
/** Longest decoding work per animation frame, in milliseconds, so the page stays responsive. */
const DECODE_BUDGET_MS = 12;

/** Reads and parses a movie, or returns null when it is missing or not a Bink file. */
async function openMovie(gameFolder, path) {
  const bytes = await gameFolder.tryReadBytes(path).catch(() => null);
  if (!bytes) return null;
  try {
    return parseBink(new Uint8Array(bytes));
  } catch (error) {
    console.warn(`Movie ${path} unreadable:`, error.message);
    return null;
  }
}

/**
 * The movie's first audio track on the shared audio output. Returns `{ push(packets), begin(), clock(),
 * stop() }`, or null when the movie has no sound or the page may not play sound yet. Sound is queued by
 * sample count from `begin()`, so it never drifts from the movie time; `clock()` is the movie time heard.
 */
function movieSound(movie) {
  const track = movie.audioTracks[0];
  const audio = audioOutput();
  if (!track || audio.state !== "running") return null;
  const decoder = new BinkAudioDecoder(track);
  const channels = track.isStereo ? 2 : 1;
  const output = audio.createGain();
  output.connect(audio.destination);
  const pending = [];
  let start = null;
  let queuedSeconds = 0;

  /** Starts one decoded block at its place on the movie time line. */
  const schedule = (buffer) => {
    const source = audio.createBufferSource();
    source.buffer = buffer;
    source.connect(output);
    source.start(Math.max(audio.currentTime, start + queuedSeconds));
    queuedSeconds += buffer.duration;
  };

  return {
    /** Decodes the audio packets of one frame and queues them after the sound already queued. */
    push(packets) {
      for (const payload of packets) {
        const samples = decoder.decodePacket(payload);
        const length = Math.floor(samples.length / channels);
        if (length === 0) continue;
        const buffer = audio.createBuffer(channels, length, track.sampleRate);
        for (let channel = 0; channel < channels; channel++) {
          const data = buffer.getChannelData(channel);
          for (let index = 0; index < length; index++) data[index] = samples[index * channels + channel];
        }
        if (start === null) pending.push(buffer);
        else schedule(buffer);
      }
    },
    /** Starts the sound decoded so far; the movie time starts with it. */
    begin() {
      start = audio.currentTime + outputDelay();
      for (const buffer of pending.splice(0)) schedule(buffer);
    },
    /** Movie time in seconds, as heard. */
    clock() {
      return start === null ? 0 : Math.max(0, audio.currentTime - start);
    },
    /** Stops the sound. */
    stop() {
      output.disconnect();
    },
  };
}

/** Resolves at the next animation frame. */
function nextFrame() {
  return new Promise((resolve) => requestAnimationFrame(resolve));
}

/**
 * Plays the movie at `path` inside `root`; resolves true when it played (to its end or until skipped) and
 * false when it could not be opened.
 */
export async function playBinkMovie(root, context, path) {
  const movie = await openMovie(context.gameFolder, path);
  if (!movie || movie.frames.length === 0) return false;
  context.music?.stop();
  context.speech?.stop();

  const canvas = el("canvas", { class: "movie", width: movie.width, height: movie.height });
  const frame = el("div", { class: "native-frame movie-screen" },
    place(canvas, Math.trunc((SCREEN_WIDTH - movie.width) / 2), Math.trunc((SCREEN_HEIGHT - movie.height) / 2), movie.width, movie.height));
  render(root, frame);
  let stopped = false;
  const controller = new AbortController();
  const stop = () => (stopped = true);
  addEventListener("keydown", stop, { signal: controller.signal });
  addEventListener("pointerdown", (event) => event.button === 0 && stop(), { signal: controller.signal, capture: true });
  try {
    await runMovie(movie, canvas, () => stopped);
  } finally {
    controller.abort();
    render(root);
  }
  return true;
}

/**
 * Plays the movie of a message in its window (native SmackerWindowVideoStart from the message window): the picture stands at
 * its own size in the top left corner of the field, the window keeps its controls and closing it stops the movie. A
 * file that is missing or cannot be read leaves the field black, as in the original.
 * @param {HTMLElement} field element of the movie, in the open message window
 * @param {Object} context game context with the game folder
 * @param {string} path movie file named by the message layout
 * @returns {Promise<boolean>} true when the movie was played
 */
export async function playMessageMovie(field, context, path) {
  const movie = await openMovie(context.gameFolder, path);
  if (!movie || movie.frames.length === 0) return false;
  const canvas = el("canvas", { class: "movie", width: movie.width, height: movie.height });
  render(field, place(canvas, 0, 0, movie.width, movie.height));
  await nextFrame();
  await runMovie(movie, canvas, () => !field.isConnected);
  render(field);
  return true;
}

/**
 * Decodes a movie and shows it on a canvas by the clock of its sound, to its end or until it is stopped.
 * @param {Object} movie parsed movie
 * @param {HTMLCanvasElement} canvas canvas of the movie's size
 * @param {() => boolean} isStopped tells whether the movie has to stop
 * @returns {Promise<void>} resolves when the movie ended
 */
async function runMovie(movie, canvas, isStopped) {
  const graphics = canvas.getContext("2d");
  const video = new BinkVideoDecoder(movie);
  const secondsPerFrame = movie.fpsDenominator / movie.fpsNumerator;
  const frameCount = movie.frames.length;
  const aheadFrames = Math.max(1, Math.ceil(DECODE_AHEAD_SECONDS / secondsPerFrame));
  const sound = movieSound(movie);

  const decoded = [];
  let nextToDecode = 0;
  /** Decodes frames (picture and sound) until `aheadFrames` wait or the time budget is spent. */
  const decodeAhead = (budgetMs) => {
    const until = performance.now() + budgetMs;
    while (nextToDecode < frameCount && decoded.length < aheadFrames && performance.now() < until) {
      const packet = movie.readFrame(nextToDecode);
      sound?.push(packet.audioPackets);
      const picture = graphics.createImageData(movie.width, movie.height);
      yuvToRgba(video.decode(packet), picture.data);
      decoded.push({ index: nextToDecode, picture });
      nextToDecode++;
    }
  };

  try {
    // The first half second is ready before the movie time starts.
    decodeAhead(Number.POSITIVE_INFINITY);
    const wallStart = performance.now();
    sound?.begin();
    const clock = () => (sound ? sound.clock() : (performance.now() - wallStart) / 1000);
    let shown = -1;
    while (!isStopped() && (shown < frameCount - 1 || clock() < frameCount * secondsPerFrame)) {
      // Each frame waits for its time on the movie clock (BinkWait); late frames are drawn at once.
      let latest = null;
      while (decoded.length > 0 && decoded[0].index * secondsPerFrame <= clock()) latest = decoded.shift();
      if (latest) {
        graphics.putImageData(latest.picture, 0, 0);
        shown = latest.index;
      }
      decodeAhead(DECODE_BUDGET_MS);
      await nextFrame();
    }
  } finally {
    sound?.stop();
  }
}
