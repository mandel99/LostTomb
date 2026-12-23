/**
 * Walker sound requests of the simulation. The native walker sound (WalkerSoundPlay) takes a walker, a sound group (0 to 32)
 * and a variant slot (0 to 4), looks the sample up in the walker catalog (33 groups of five slots, filled by
 * WalkerSoundInitializeCatalog) and plays it with a pan and volume from the walker's place on the screen. The simulation
 * only records what was asked; the host (ui/walkerSound.js) knows the view, the settings and the audio output, and plays
 * the requests after each tick.
 *
 * Original owners: game/walker/Sound.c (WalkerSoundPlay, WalkerCombatSound), game/walker/Contact.c (WalkerKindSound),
 * game/runtime/SoundCatalogLive.c and game/platform/WindowsGameInput.c (the catalog bindings and the sample paths).
 */
import { createCrtRandom, crtRandomNext } from "./random.js";

/** Groups and variant slots of the catalog: the native group count and the slots per group. */
export const WALKER_SOUND_GROUPS = 33;
export const WALKER_SOUND_SLOTS = 5;
/** Requests kept for the host between two flushes (a headless run never flushes; the oldest are dropped). */
const MAX_PENDING_REQUESTS = 256;

/** Sound files of the walker catalog, in native path order (game folder paths in lower case). */
const SAMPLE_PATHS = Object.freeze([
  "hyena_r", "hyenaroam", "hyenaatk", "hyenadie", "lion_r", "liondie", "scorpion_r", "scorpiondie", "asp_r", "aspdie",
  "ostrich_r", "ostrichroam", "ostrichdie", "ostrichrun", "antelop_r", "anteloproam", "antelopdie", "anteloprun",
  "hippo_r", "hippoatk", "hippodie", "croc_r", "crocatk", "crocdie", "bird_r", "birdroam", "birddie", "sentry_atk",
  "police_atk", "arch_atk", "spear_atk", "chariot_atk", "chariot_die", "hunt_ant_atk", "hunt_ost_atk", "hunt_bird_atk",
  "sword_atk", "ship_arrow", "ship_die", "die1", "die2", "die3", "die4", "die5", "die6", "die7", "die8", "dieg1", "dieg2",
  "dieg3", "dieg4",
].map((name) => `audio/wavs/${name}.wav`));

/** Bindings of the catalog in native order: sound group, path index and variant slot (walkerBindings). */
const BINDINGS = Object.freeze([
  [0, 0, 0], [0, 1, 1], [0, 2, 2], [0, 3, 3], [1, 4, 0], [1, 4, 1], [1, 4, 2], [1, 5, 3], [2, 6, 0], [2, 6, 1], [2, 6, 2],
  [2, 7, 3], [3, 8, 0], [3, 8, 1], [3, 8, 2], [3, 9, 3], [4, 10, 0], [4, 11, 1], [4, 12, 3], [4, 13, 4], [5, 14, 0],
  [5, 15, 1], [5, 16, 3], [5, 17, 4], [6, 18, 0], [6, 19, 2], [6, 20, 3], [7, 21, 0], [7, 22, 2], [7, 23, 3], [8, 24, 0],
  [8, 25, 1], [8, 26, 3], [9, 27, 2], [10, 28, 2], [11, 29, 2], [12, 30, 2], [13, 31, 2], [13, 32, 3], [14, 33, 2],
  [15, 34, 2], [16, 35, 2], [18, 29, 2], [19, 36, 2], [20, 30, 2], [17, 37, 2], [17, 38, 3], [21, 39, 3], [22, 40, 3],
  [23, 41, 3], [24, 42, 3], [25, 43, 3], [26, 44, 3], [27, 45, 3], [28, 46, 3], [29, 47, 3], [30, 48, 3], [31, 49, 3],
  [32, 50, 3],
]);

/**
 * The walker catalog: the sound file of each group and slot, null where nothing is bound (native sample id -1).
 * @type {ReadonlyArray<string|null>}
 */
export const WALKER_SOUND_FILES = (() => {
  const files = new Array(WALKER_SOUND_GROUPS * WALKER_SOUND_SLOTS).fill(null);
  for (const [group, path, slot] of BINDINGS) files[group * WALKER_SOUND_SLOTS + slot] = SAMPLE_PATHS[path];
  return Object.freeze(files);
})();

/**
 * Walker types whose sounds still play (quietly) off screen (native OffscreenSound): the soldiers and the first two ships.
 * The native remap is restricted by an unsigned guard to the types 0 to 90, so the later enemy and Egyptian ships and the
 * bedouin infantry (types from 92) stay silent off screen although the switch names them.
 */
export const OFFSCREEN_SOUND_TYPES = Object.freeze(new Set([11, 12, 13, 43, 44, 45, 54, 55, 56, 77, 78, 92, 93, 99, 100, 101]));

/** Walker type ids named by the kind sound (WalkerTypeIds.h). */
const KindType = Object.freeze({
  charioteer: 13, enemyChariot: 45, egyptianChariot: 56, bazaarTrader: 26, birds: 68, ostrich: 69, antelope: 70,
  transport: 77, warship: 78, enemyTransport: 92, enemyWarship: 93, egyptianWarship: 100, egyptianTransport: 101,
  crocodile: 82, hyena: 83, hippo: 84, asp: 102, lion: 103, scorpion: 104,
  archer: 11, infantry: 12, enemyArcher: 43, enemyInfantry: 44, egyptianInfantry: 54, egyptianArcher: 55, bedouinInfantry: 99,
});
/** Variant slot of the fight sound and of the death sound. */
export const MELEE_VARIANT = 2;
export const DEATH_VARIANT = 3;

/**
 * Looks up the sound file of a group and slot.
 * @param {number} sound sound group 0 to 32
 * @param {number} variant variant slot 0 to 4
 * @returns {string|null} the game folder path, or null when the slot is silent
 */
export function walkerSoundFile(sound, variant) {
  if (sound < 0 || sound >= WALKER_SOUND_GROUPS || variant < 0 || variant >= WALKER_SOUND_SLOTS) return null;
  return WALKER_SOUND_FILES[sound * WALKER_SOUND_SLOTS + variant];
}

/**
 * Asks for a walker sound (native WalkerSoundPlay without the screen and device part). Groups from 33 and slots from 5 are
 * refused as the native call does.
 * @param {Object} state city state; the request lands in state.walkerSoundRequests
 * @param {{x: number, y: number, type: number}} walker the walker that makes the sound
 * @param {number} sound sound group
 * @param {number} variant variant slot
 * @returns {void}
 */
export function requestWalkerSound(state, walker, sound, variant) {
  if (sound >= WALKER_SOUND_GROUPS || variant >= WALKER_SOUND_SLOTS) return;
  const queue = (state.walkerSoundRequests ??= []);
  if (queue.length >= MAX_PENDING_REQUESTS) queue.shift();
  queue.push({ type: walker.type, x: walker.x, y: walker.y, sound, variant });
}

/**
 * Hands the queued requests to the host and empties the queue.
 * @param {Object} state city state
 * @returns {Array<{type: number, x: number, y: number, sound: number, variant: number}>} the requests in order
 */
export function takeWalkerSoundRequests(state) {
  const queue = state.walkerSoundRequests ?? [];
  state.walkerSoundRequests = [];
  return queue;
}

/**
 * Cue of a random draw (native RandomCue): first + (sample << shift) / 32768.
 * @param {number} sample 15-bit random value
 * @param {number} shift shift of the sample
 * @param {number} first first sound group
 * @returns {number} the sound group
 */
function randomCue(sample, shift, first) {
  return first + Math.trunc((sample << shift) / 32768);
}

/**
 * Draws the next value of the C runtime generator of the city.
 * @param {Object} state city state
 * @returns {number} 15-bit value
 */
function crtNext(state) {
  state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
  return crtRandomNext(state.crtRandom);
}

/**
 * Plays the death sound of a walker by its type (native WalkerKindSound): the animals and ships have their own, the bazaar
 * trader and every other walker draw one of the death cries from the C runtime generator.
 * @param {Object} state city state with the optional crtRandom
 * @param {{x: number, y: number, type: number}} walker the walker that died
 * @returns {void}
 */
export function walkerKindSound(state, walker) {
  let sound;
  switch (walker.type) {
    case KindType.charioteer: case KindType.enemyChariot: case KindType.egyptianChariot: sound = 13; break;
    case KindType.bazaarTrader: sound = randomCue(crtNext(state), 2, 29); break;
    case KindType.birds: sound = 8; break;
    case KindType.ostrich: sound = 4; break;
    case KindType.antelope: sound = 5; break;
    case KindType.transport: case KindType.warship: case KindType.enemyTransport: case KindType.enemyWarship:
    case KindType.egyptianWarship: case KindType.egyptianTransport: sound = 17; break;
    case KindType.crocodile: sound = 7; break;
    case KindType.hyena: sound = 0; break;
    case KindType.hippo: sound = 6; break;
    case KindType.asp: sound = 3; break;
    case KindType.lion: sound = 1; break;
    case KindType.scorpion: sound = 2; break;
    default: sound = randomCue(crtNext(state), 3, 21); break;
  }
  requestWalkerSound(state, walker, sound, DEATH_VARIANT);
}

/**
 * Plays the blow sound of an attacker by its type (native WalkerCombatSound): archers, infantry, chariots and ships.
 * @param {Object} state city state
 * @param {{x: number, y: number, type: number}} walker the attacking walker
 * @returns {void}
 */
export function walkerCombatSound(state, walker) {
  switch (walker.type) {
    case KindType.archer: case KindType.enemyArcher: case KindType.egyptianArcher:
      requestWalkerSound(state, walker, 11, MELEE_VARIANT); break;
    case KindType.infantry: case KindType.enemyInfantry: case KindType.egyptianInfantry:
      requestWalkerSound(state, walker, 12, MELEE_VARIANT); break;
    case KindType.charioteer: case KindType.enemyChariot: case KindType.egyptianChariot: case KindType.bedouinInfantry:
      requestWalkerSound(state, walker, 13, MELEE_VARIANT); break;
    case KindType.warship: case KindType.enemyWarship: case KindType.egyptianWarship:
      requestWalkerSound(state, walker, 17, MELEE_VARIANT); break;
    default: break;
  }
}
