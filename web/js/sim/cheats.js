/**
 * The cheat codes of the city: the code table, the search for a typed code and the effect of each code.
 *
 * Original owners: game/platform/WindowsCheats.c (the code table), game/ui/CheatLookup.c (CheatFind, CheatExecute),
 * game/ui/CheatActions.c (the effects) and game/ui/CheatSubmit.c.
 */
import { God, checkBlessingWrathTrigger } from "./gods.js";
import { cityLocustsStart, frogPlague, hailstorm } from "./godCurses.js";
import { bloodRiver, crimeWave } from "./scenarioEffects.js";
import { spawnMummyEffect } from "./walkerTypes/mummy.js";
import { HIPPO_TYPE, searchTarget } from "./walkerTypes/predators.js";
import { monumentHurryWork, pyramidProgressBand } from "./pyramidProgress.js";
import { pyramidReadyForCompletion } from "./monumentScore.js";
import { allocateInvasionFormation, launchInvasion } from "./military/invasionLaunch.js";
import { createWalkerRecord } from "./walkerSpawn.js";
import { advanceRandom } from "./random.js";
import { animalTerrainAllowed } from "./animalTerrain.js";
import { SHORT_OFFSETS } from "./mapStartWalkers.js";
import { publish } from "./cityMessages.js";
import { WalkerDirection } from "./walkers.js";
import { cheatSession } from "./cheatSession.js";

/** Longest code that is compared, in characters. */
const COMPARED_LENGTH = 99;
/** Forced outcomes of the god cheats, in the order of the codes of each god. */
const GodOutcome = Object.freeze({ majorBlessing: 1, minorBlessing: 2, majorWrath: 3, minorWrath: 4 });
/** Messages the event cheats announce. */
const CheatMessage = Object.freeze({
  locusts: 483, frogs: 484, hailstorm: 485, blood: 486, mummy: 496, attack: 122, distantAttack: 313,
});
/** Strengths of the event cheats. */
const FROG_STRENGTH = 6;
const BLOOD_STRENGTH = 5;
const JAIL_BREAK_CRIMINALS = 3;
const MUMMY_EFFECT = 10;
/** "Treasure Chest": the treasury it needs to be below, and the money it adds. */
const TREASURE_LIMIT = 15000;
const TREASURE_MONEY = 1000;
/** Months of the pyramid hurry of "Ancient Astronauts". */
const HURRY_MONTHS = 2;
/** Values of the mock attacks. */
const MOCK_TARGET = 0;
const MOCK_EVENT = 140;
const MOCK_DISTANT_ENEMY = 12;
/** Values of the hippo herd of "Hippo Stomp". */
const HIPPO_LAYOUT = 5;
const HIPPO_COUNT = 8;
const HIPPO_ATTEMPTS = 8;
const HIPPO_OWNER = 1;
const HIPPO_HERD_KIND = 1;
const HIPPO_FORMATION_WAIT = 24;
const HIPPO_ACTION = 25;
const HIPPO_WAIT = 1000;
const HIPPO_FRAMES_PER_IMAGE = 7;
const PREDATOR_TERRAIN = 0;
/** Cells per grid row. */
const ROW = 228;

/**
 * Announces an event that always pops up (native PostUrgent).
 * @param {Object} state city state
 * @param {number} message message id
 * @returns {void}
 */
function postUrgent(state, message) {
  state.eventPopup = 1;
  publish(state, message, {});
}

/**
 * Builds the effect of a god cheat (native GodCheat).
 * @param {number} god god id
 * @param {number} outcome GodOutcome value
 * @returns {function(Object): void} the effect
 */
function godCheat(god, outcome) {
  return (state) => checkBlessingWrathTrigger(state, god, outcome);
}

/**
 * "Pharaohs Tomb": wins the mission (native CheatPharaohsTomb).
 * @param {Object} state city state
 * @returns {void}
 */
function pharaohsTomb(state) {
  state.forceWin = true;
  state.victoryCheated = 1;
}

/**
 * "Treasure Chest": adds money to a treasury below the limit (native CheatTreasureChest).
 * @param {Object} state city state
 * @returns {void}
 */
function treasureChest(state) {
  if (state.city.treasury >= TREASURE_LIMIT) return;
  state.city.treasury += TREASURE_MONEY;
  state.city.cityScoreBase = (state.city.cityScoreBase ?? 0) + TREASURE_MONEY;
}

/**
 * "Hippo Stomp": eight hippos around the tile under the pointer (native CheatHippoStomp). The terrain test reads the tile
 * without the row stride of the pointer row and ends at the first tile that is not allowed, and the offset steps on before
 * the test, so the hippo stands on the offset after the tested tile; all three as in the original.
 * @param {Object} state city state
 * @param {{x: number, y: number}} pointer map tile under the pointer
 * @returns {void}
 */
function hippoStomp(state, pointer) {
  const id = allocateInvasionFormation(state, HIPPO_TYPE, HIPPO_LAYOUT, WalkerDirection.top, pointer.x, pointer.y);
  if (id <= 0) return;
  const formation = state.formations[id];
  formation.herdKind = HIPPO_HERD_KIND;
  formation.waitTicks = HIPPO_FORMATION_WAIT;
  formation.maximumWalkers = HIPPO_COUNT;
  for (let ordinal = 0; ordinal < HIPPO_COUNT; ordinal += 1) {
    advanceRandom(state.rng);
    let n = ordinal;
    for (let attempt = 0; attempt < HIPPO_ATTEMPTS; attempt += 1) {
      const tile = SHORT_OFFSETS[n][0] + SHORT_OFFSETS[n][1] * ROW + (state.mapOrigin ?? 0) + pointer.x + pointer.y;
      const allowed = animalTerrainAllowed(state, state.grids.terrain[tile], PREDATOR_TERRAIN);
      n += 1;
      if (n >= HIPPO_ATTEMPTS) n = 0;
      if (!allowed) break;
    }
    advanceRandom(state.rng);
    const walkerId = createWalkerRecord(state, {
      owner: HIPPO_OWNER, type: HIPPO_TYPE, x: SHORT_OFFSETS[n][0] + pointer.x, y: SHORT_OFFSETS[n][1] + pointer.y,
      direction: state.rng.values.seed1 & 7, maxRoamLength: 0,
    });
    const walker = state.walkers[walkerId];
    // The original writes the unused record 0 when the walker table is full.
    if (!walker || walkerId === 0) continue;
    walker.actionState = HIPPO_ACTION;
    walker.formationIndex = id;
    walker.waitTicks = HIPPO_WAIT;
    walker.indexInFormation = ordinal;
    walker.framesPerImage = HIPPO_FRAMES_PER_IMAGE;
    searchTarget(state, walker);
  }
}

/**
 * Builds a mock attack: an invasion of the scenario's enemy (native MockAttack).
 * @param {number} size soldiers of the invasion
 * @param {number} point entry point of the invasion
 * @returns {function(Object): void} the effect
 */
function mockAttack(size, point) {
  return (state) => {
    const enemy = state.enemyKind ?? 0;
    const tile = launchInvasion(state, enemy, size, point, MOCK_TARGET, MOCK_EVENT);
    if (tile === 0) return;
    state.eventPopup = 1;
    publish(state, enemy < MOCK_DISTANT_ENEMY ? CheatMessage.attack : CheatMessage.distantAttack, {
      argument0: state.invasionCounter ?? 0, argument1: tile,
    });
  };
}

/**
 * "Ancient Astronauts": hurries the pyramids of the city (native WindowsSimulationAncientAstronauts).
 * @param {Object} state city state
 * @returns {void}
 */
function ancientAstronauts(state) {
  if (pyramidProgressBand(state) !== 0) monumentHurryWork(state, HURRY_MONTHS, pyramidReadyForCompletion);
}

/**
 * "Mummys Revenge": announces and starts the mummies (native CheatMummysRevenge). The flag offers the mummy event in the
 * event list of the map editor.
 * @param {Object} state city state
 * @returns {void}
 */
function mummysRevenge(state) {
  postUrgent(state, CheatMessage.mummy);
  spawnMummyEffect(state, MUMMY_EFFECT);
  state.mummyRevenge = 1;
}

/** The codes in the native table order: the text, the effect, and whether it works without the debug switch. */
export const CHEATS = Object.freeze([
  ["Pharaohs Tomb", pharaohsTomb, true],
  ["Treasure Chest", treasureChest, true],
  ["Side Show", () => { cheatSession.sideShow = !cheatSession.sideShow; }, true],
  ["Hippo Stomp", hippoStomp, true],
  ["mockattack1", mockAttack(15, 8), false],
  ["mockattack2", mockAttack(16, 9), false],
  // The original counter callback is empty.
  ["framecounter", () => {}, false],
  ["Life from Death", godCheat(God.osiris, GodOutcome.majorBlessing), true],
  ["Bounty", godCheat(God.osiris, GodOutcome.minorBlessing), true],
  ["Mummys Curse", godCheat(God.osiris, GodOutcome.majorWrath), true],
  ["Underworld", godCheat(God.osiris, GodOutcome.minorWrath), true],
  ["Pharaohs Glory", godCheat(God.ra, GodOutcome.majorBlessing), true],
  ["Sun Disk", godCheat(God.ra, GodOutcome.minorBlessing), true],
  ["Mesektet", godCheat(God.ra, GodOutcome.majorWrath), true],
  ["Bird of Prey", godCheat(God.ra, GodOutcome.minorWrath), true],
  ["Supreme Craftsman", godCheat(God.ptah, GodOutcome.majorBlessing), true],
  ["Noble Djed", godCheat(God.ptah, GodOutcome.minorBlessing), true],
  ["Big Dave", godCheat(God.ptah, GodOutcome.majorWrath), true],
  ["Grenow", godCheat(God.ptah, GodOutcome.minorWrath), true],
  ["Spirit of Typhon", godCheat(God.seth, GodOutcome.majorBlessing), true],
  ["Typhonian Relief", godCheat(God.seth, GodOutcome.minorBlessing), true],
  ["Fury of Seth", godCheat(God.seth, GodOutcome.majorWrath), true],
  ["Seth Strikes", godCheat(God.seth, GodOutcome.minorWrath), true],
  ["Cat Nip", godCheat(God.bast, GodOutcome.majorBlessing), true],
  ["Meow", godCheat(God.bast, GodOutcome.minorBlessing), true],
  ["Cat Fight", godCheat(God.bast, GodOutcome.majorWrath), true],
  ["Kitty Litter", godCheat(God.bast, GodOutcome.minorWrath), true],
  ["Crop Busters", (state) => { postUrgent(state, CheatMessage.locusts); cityLocustsStart(state); }, true],
  ["Amphibious Assault", (state) => { postUrgent(state, CheatMessage.frogs); frogPlague(state, FROG_STRENGTH); }, true],
  ["Hail to the Chief", (state) => { postUrgent(state, CheatMessage.hailstorm); hailstorm(state); }, true],
  ["Crimson Tide", (state) => { postUrgent(state, CheatMessage.blood); bloodRiver(state, BLOOD_STRENGTH); }, true],
  ["Ancient Astronauts", ancientAstronauts, true],
  ["Jail Break", (state) => crimeWave(state, JAIL_BREAK_CRIMINALS), true],
  ["Mummys Revenge", mummysRevenge, true],
].map(([name, effect, withoutDebug]) => Object.freeze({ name, effect, withoutDebug })));

/**
 * Finds a typed code (native CheatFind): the letter case counts, nothing is found while the cheats are off, and a debug
 * code is only found with the debug switch.
 * @param {string} text typed text
 * @param {{enabled: boolean, debug: boolean}} [session] cheat switches
 * @returns {number} index in CHEATS, or -1
 */
export function findCheat(text, session = cheatSession) {
  if (!session.enabled) return -1;
  const typed = text.slice(0, COMPARED_LENGTH);
  return CHEATS.findIndex((cheat) => (session.debug || cheat.withoutDebug) && cheat.name === typed);
}

/**
 * Runs the typed code (native CheatSubmit with CheatExecute). Every run code adds one to the score base of the city.
 * @param {Object} state city state
 * @param {string} text typed text
 * @param {{x: number, y: number}} pointer map tile under the pointer
 * @returns {boolean} true when a code was run
 */
export function submitCheat(state, text, pointer) {
  const index = findCheat(text);
  if (index < 0) return false;
  state.city.cityScoreBase = (state.city.cityScoreBase ?? 0) + 1;
  CHEATS[index].effect(state, pointer);
  return true;
}

/**
 * Runs one of the debug keys that change the picked god effect (native DebugKey): G steps the god, H the unused counter,
 * J the effect, and K sends the picked effect.
 * @param {Object} state city state
 * @param {string} key upper case letter of the key
 * @returns {boolean} true when the key belongs to the god effects
 */
export function debugGodKey(state, key) {
  const session = cheatSession;
  if (key === "G") session.debugGod = session.debugGod + 1 > 4 ? 0 : session.debugGod + 1;
  else if (key === "H") session.debugUnused = session.debugUnused + 1 > 3 ? 1 : session.debugUnused + 1;
  else if (key === "J") session.debugEffect = session.debugEffect + 1 > 4 ? 0 : session.debugEffect + 1;
  else if (key === "K") {
    if (session.debugEffect !== 0) checkBlessingWrathTrigger(state, session.debugGod, session.debugEffect);
  } else return false;
  return true;
}
