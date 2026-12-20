/**
 * Plays a Bink movie of the game the way the original video player does (VideoPlayerPlay and
 * VideoPlayerPlayLoop in game/runtime/VideoPlayer.c): the music, city and speech streams stop, the
 * movie is drawn at its own size in the middle of a black screen with the cursor hidden, its sound comes
 * from the movie itself at full volume (the original sets no movie volume), and a key press or a left mouse press (a touch on phones) ends it.
 */
import { el, place, render } from "./dom.js";
import { BinkAudioDecoder, BinkVideoDecoder, parseBink, yuvToRgba } from "../assets/bink/index.js";

/** Size of the area the interface is laid out in; the movie is centred in it. */
const SCREEN_WIDTH = 640;
const SCREEN_HEIGHT = 480;
/** Delay before the first sound, so the first buffers are queued in time. */
const SOUND_START_SECONDS = 0.05;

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

/** Longest wait for the browser to allow sound before the movie plays silently. */
const SOUND_PERMISSION_MS = 300;

/**
 * Schedules the movie's first audio track in Web Audio. Resolves to `{ push(packets), clock(), stop() }`,
 * or null when the movie has no sound or the browser does not allow sound now; `clock()` is the playing
 * time in seconds.
 */
async function movieSound(movie) {
  const track = movie.audioTracks[0];
  if (!track) return null;
  const audio = new AudioContext();
  await Promise.race([audio.resume().catch(() => null), new Promise((resolve) => setTimeout(resolve, SOUND_PERMISSION_MS))]);
  if (audio.state !== "running") {
    audio.close().catch(() => null);
    return null;
  }
  const decoder = new BinkAudioDecoder(track);
  const channels = track.isStereo ? 2 : 1;
  const start = audio.currentTime + SOUND_START_SECONDS;
  let queued = start;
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
        const source = audio.createBufferSource();
        source.buffer = buffer;
        source.connect(audio.destination);
        source.start(Math.max(queued, audio.currentTime));
        queued = Math.max(queued, audio.currentTime) + buffer.duration;
      }
    },
    /** Playing time of the movie in seconds. */
    clock() {
      return Math.max(0, audio.currentTime - start);
    },
    /** Stops the sound. */
    stop() {
      audio.close().catch(() => null);
    },
  };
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
  const graphics = canvas.getContext("2d");
  const picture = graphics.createImageData(movie.width, movie.height);
  const video = new BinkVideoDecoder(movie);
  const secondsPerFrame = movie.fpsDenominator / movie.fpsNumerator;
  const sound = await movieSound(movie);

  let stopped = false;
  const controller = new AbortController();
  const stop = () => (stopped = true);
  addEventListener("keydown", stop, { signal: controller.signal });
  addEventListener("pointerdown", (event) => event.button === 0 && stop(), { signal: controller.signal, capture: true });

  const started = performance.now();
  const clock = () => (sound ? sound.clock() : (performance.now() - started) / 1000);
  try {
    for (let index = 0; index < movie.frames.length && !stopped; index++) {
      const packet = movie.readFrame(index);
      sound?.push(packet.audioPackets);
      yuvToRgba(video.decode(packet), picture.data);
      // Each frame waits for its time on the movie clock (BinkWait).
      while (!stopped && clock() < index * secondsPerFrame) {
        await new Promise((resolve) => requestAnimationFrame(resolve));
      }
      graphics.putImageData(picture, 0, 0);
    }
    // The last frame stays until its sound has played out.
    while (!stopped && clock() < movie.frames.length * secondsPerFrame) {
      await new Promise((resolve) => requestAnimationFrame(resolve));
    }
  } finally {
    controller.abort();
    sound?.stop();
    render(root);
  }
  return true;
}
