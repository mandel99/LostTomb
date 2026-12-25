import test from "node:test";
import assert from "node:assert/strict";
import {
  WALKER_SOUND_FILES, walkerSoundFile, requestWalkerSound, takeWalkerSoundRequests, walkerKindSound, walkerCombatSound,
} from "../js/sim/walkerSoundRequests.js";
import { planWalkerSound } from "../js/ui/walkerSound.js";
import { stalkerTick, ASP_TYPE, LION_TYPE, HYENA_TYPE, SCORPION_TYPE } from "../js/sim/walkerTypes/predators.js";

/** Walker types used by the checks (WalkerTypeIds.h). */
const OSTRICH = 69;
const ARCHER = 11;
const CITIZEN = 4;
const FIGHTING = 5;
const KILLED = 12;

test("the walker catalog holds 33 groups of five slots with the native bindings", () => {
  assert.equal(WALKER_SOUND_FILES.length, 165);
  assert.equal(walkerSoundFile(0, 2), "audio/wavs/hyenaatk.wav");
  assert.equal(walkerSoundFile(1, 0), "audio/wavs/lion_r.wav");
  assert.equal(walkerSoundFile(1, 3), "audio/wavs/liondie.wav");
  assert.equal(walkerSoundFile(7, 2), "audio/wavs/crocatk.wav");
  assert.equal(walkerSoundFile(18, 2), "audio/wavs/arch_atk.wav");
  assert.equal(walkerSoundFile(32, 3), "audio/wavs/dieg4.wav");
  assert.equal(walkerSoundFile(0, 4), null);
  assert.equal(WALKER_SOUND_FILES.filter(Boolean).length, 59);
});

test("a request beyond the catalog is refused, a valid one is queued once and taken once", () => {
  const state = {};
  const walker = { type: OSTRICH, x: 5, y: 6 };
  requestWalkerSound(state, walker, 33, 2);
  requestWalkerSound(state, walker, 3, 5);
  requestWalkerSound(state, walker, 3, 2);
  assert.deepEqual(takeWalkerSoundRequests(state), [{ type: OSTRICH, x: 5, y: 6, sound: 3, variant: 2 }]);
  assert.deepEqual(takeWalkerSoundRequests(state), []);
});

test("the death sound is chosen by walker type, and a citizen's draws a cry from the C generator", () => {
  const state = { crtSeed: 7 };
  walkerKindSound(state, { type: OSTRICH, x: 1, y: 1 });
  walkerKindSound(state, { type: LION_TYPE, x: 1, y: 1 });
  assert.equal(state.crtRandom, undefined);
  walkerKindSound(state, { type: CITIZEN, x: 1, y: 1 });
  assert.ok(state.crtRandom);
  const [ostrich, lion, citizen] = takeWalkerSoundRequests(state);
  assert.deepEqual([ostrich.sound, ostrich.variant, lion.sound, lion.variant], [4, 3, 1, 3]);
  assert.ok(citizen.sound >= 21 && citizen.sound <= 28 && citizen.variant === 3);
});

test("the blow sound exists for archers and not for animals", () => {
  const state = {};
  walkerCombatSound(state, { type: ARCHER, x: 0, y: 0 });
  walkerCombatSound(state, { type: OSTRICH, x: 0, y: 0 });
  const requests = takeWalkerSoundRequests(state);
  assert.equal(requests.length, 1);
  assert.deepEqual([requests[0].sound, requests[0].variant], [11, 2]);
});

test("a sound plays at the effects volume, pans by column, is silent off screen unless a soldier makes it, and obeys the setting", () => {
  const view = { width: 1000, height: 600 };
  const settings = { soundEffectsEnabled: 1, soundEffectsVolume: 80 };
  const lion = { type: LION_TYPE, sound: 1, variant: 3 };
  assert.deepEqual(planWalkerSound(lion, { sx: 500, sy: 300 }, view, settings), { path: "audio/wavs/liondie.wav", volume: 0.8, pan: 0 });
  assert.equal(planWalkerSound(lion, { sx: 1000, sy: 300 }, view, settings).pan, 1);
  assert.ok(planWalkerSound(lion, { sx: 0, sy: 0 }, view, settings).pan <= -0.98);
  assert.equal(planWalkerSound(lion, { sx: -1, sy: 300 }, view, settings), null);
  const archer = { type: ARCHER, sound: 11, variant: 2 };
  assert.equal(planWalkerSound(archer, { sx: 2000, sy: 300 }, view, settings).volume, 0.2);
  assert.equal(planWalkerSound(lion, { sx: 500, sy: 300 }, view, { ...settings, soundEffectsEnabled: 0 }), null);
  assert.equal(planWalkerSound({ ...lion, variant: 4 }, { sx: 500, sy: 300 }, view, settings), null);
});

test("a fighting stalker asks for the fight sound of its animal and a killed one for its death sound", () => {
  const cases = [[HYENA_TYPE, 0], [LION_TYPE, 1], [SCORPION_TYPE, 2], [ASP_TYPE, 3]];
  for (const [type, sound] of cases) {
    const state = { walkers: [], orientation: 0, figureSpeeds: {}, formations: [], walkerHooks: { melee() {}, corpseTick() {} } };
    const walker = { type, x: 3, y: 4, actionState: FIGHTING, frameTick: 0, framesPerImage: 1, animationFrame: 0, direction: 0, previousDirection: 0, waitTicks: 0 };
    stalkerTick(state, walker);
    walker.actionState = KILLED;
    stalkerTick(state, walker);
    const [fight, die] = takeWalkerSoundRequests(state);
    assert.deepEqual([fight.sound, fight.variant, die.sound, die.variant], [sound, 2, sound, 3], `type ${type}`);
  }
});

test("a stalker shows the image group of its animal for walking, fighting and dying", () => {
  const state = { walkers: [], orientation: 0, figureSpeeds: {}, formations: [], walkerHooks: { melee() {}, corpseTick() {} } };
  const stalker = (type, actionState, waitTicks = 0) => ({ type, x: 3, y: 4, actionState, frameTick: 0, framesPerImage: 1, animationFrame: 0, direction: 2, previousDirection: 2, waitTicks });
  const fighter = stalker(LION_TYPE, FIGHTING);
  stalkerTick(state, fighter);
  assert.deepEqual([fighter.imageGroup, fighter.imageOffset], [665, 2]);
  const corpse = stalker(HYENA_TYPE, 4, 9);
  stalkerTick(state, corpse);
  assert.deepEqual([corpse.imageGroup, corpse.imageOffset], [202, 5]);
  const asp = stalker(ASP_TYPE, FIGHTING);
  stalkerTick(state, asp);
  assert.deepEqual([asp.imageGroup, asp.imageOffset], [660, 2]);
  const scorpion = stalker(SCORPION_TYPE, 4, 2);
  stalkerTick(state, scorpion);
  assert.deepEqual([scorpion.imageGroup, scorpion.imageOffset], [672, 2]);
});
