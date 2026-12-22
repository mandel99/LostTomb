// Tests for the god port (js/sim/gods.js) on synthetic city states.
import { test } from "node:test";
import assert from "node:assert/strict";
import { createMessageQueue } from "../js/sim/cityMessages.js";
import {
  God, GOD_COUNT, Festival, checkBlessingWrathTrigger, decreaseGodEffectTimers, festivalMonthlyUpdate, updateDeityMood,
} from "../js/sim/gods.js";

/**
 * Fixed random generator with a 15-bit value.
 * @param {number} random1_15Bit value returned by advance()
 * @returns {{advance: function(): Object}} generator
 */
function fixedRng(random1_15Bit) {
  return { advance: () => ({ seed1: 0, random1_15Bit, random1_7Bit: 0 }) };
}

/**
 * C runtime rand state whose first CrtRandomNext value is the given 15-bit value (the seed is solved backwards).
 * @param {number} value first value wanted, 0 to 32767
 * @returns {{seed: number}} CRT rand state
 */
function crtGiving(value) {
  const multiplier = 214013n;
  const modulus = 1n << 32n;
  let inverse = 1n;
  for (let i = 0; i < 6; i += 1) inverse = (inverse * (2n - multiplier * inverse)) % modulus;
  const target = BigInt(value) << 16n;
  const seed = (((target - 2531011n) % modulus + modulus) % modulus * inverse) % modulus;
  return { seed: Number(seed) };
}

/**
 * Builds a city record with the god arrays used by the triggers.
 * @returns {Object} city record
 */
function makeCity() {
  return {
    godHappyAnkhs: [0, 0, 0, 0, 0],
    godWrathBolts: [0, 0, 0, 0, 0],
    godMonthsSinceFestival: [0, 0, 0, 0, 0],
    godDisplayedMoods: [0, 0, 0, 0, 0],
    godMoods: [0, 0, 0, 0, 0],
    kingdomRating: 50,
    festivalSize: Festival.none,
    festivalMonthsLeft: 0,
    festivalWaitA: 0,
    festivalWaitB: 0,
    festivalGod: God.osiris,
    monthsSinceFestival: 0,
  };
}

/**
 * Builds a city state with all gods enabled unless overridden.
 * @param {Object} overrides fields replaced on the state
 * @returns {Object} city state
 */
function makeState(overrides = {}) {
  return {
    cityMessages: createMessageQueue(),
    messageOptions: 0,
    year: 1200,
    month: 3,
    rng: fixedRng(0), crtRandom: crtGiving(0),
    godConfig: { godStatus: [1, 1, 1, 1, 1] },
    city: makeCity(),
    ...overrides,
  };
}

/**
 * Returns the message ids posted to a state.
 * @param {Object} state city state
 * @returns {number[]} message ids
 */
function postedTypes(state) {
  return state.cityMessages.records.filter((record) => record.type !== 0).map((record) => record.type);
}

test("the god table has five gods and disabled gods are left alone", () => {
  assert.equal(GOD_COUNT, 5);
  const state = makeState({ godConfig: { godStatus: [0, 0, 0, 0, 0] } });
  state.city.godHappyAnkhs[God.ra] = 50;
  checkBlessingWrathTrigger(state, God.ra, -1);
  assert.equal(state.city.godHappyAnkhs[God.ra], 50);
  assert.deepEqual(postedTypes(state), []);
});

test("a major blessing from Seth lets ten enemies leave and posts the Seth message", () => {
  const seen = [];
  const state = makeState({ godEffects: { enemiesToLeave: (_s, count) => seen.push(count) } });
  state.city.godHappyAnkhs[God.seth] = 50;
  checkBlessingWrathTrigger(state, God.seth, -1);
  assert.deepEqual(seen, [10]);
  assert.equal(state.city.godHappyAnkhs[God.seth], 0);
  assert.equal(state.city.godDisplayedMoods[God.seth], -30);
  assert.ok(postedTypes(state).includes(298));
});

test("a forced minor blessing from Osiris adds flood quality through the host", () => {
  const deltas = [];
  const state = makeState({
    rng: fixedRng(0), crtRandom: crtGiving(0),
    godEffects: { floodQualityAdd: (_s, delta) => deltas.push(delta) },
  });
  checkBlessingWrathTrigger(state, God.osiris, 2);
  assert.equal(deltas.length, 1);
  assert.equal(deltas[0], 5);
  assert.ok(postedTypes(state).includes(321));
});

test("a minor Ra blessing without the coin raises the kingdom rating by five", () => {
  const state = makeState({ rng: fixedRng(1), crtRandom: crtGiving(1) });
  checkBlessingWrathTrigger(state, God.ra, 2);
  assert.equal(state.city.kingdomRating, 55);
  assert.ok(postedTypes(state).includes(322));
});

test("a major wrath from Ra with the first roll lowers trade for a year", () => {
  const seen = [];
  const state = makeState({ rng: fixedRng(3), crtRandom: crtGiving(3), godEffects: { raTradePenaltyMonths: (_s, m) => seen.push(m) } });
  state.city.godWrathBolts[God.ra] = 50;
  state.city.godMonthsSinceFestival[God.ra] = 5;
  checkBlessingWrathTrigger(state, God.ra, -1);
  assert.deepEqual(seen, [12]);
  assert.equal(state.city.godWrathBolts[God.ra], 0);
  assert.ok(postedTypes(state).includes(332));
});

test("counters decide the outcome: a recent festival blocks a major blessing", () => {
  const state = makeState();
  state.city.godHappyAnkhs[God.osiris] = 50;
  state.city.godMonthsSinceFestival[God.osiris] = 15;
  checkBlessingWrathTrigger(state, God.osiris, -1);
  assert.equal(state.city.godHappyAnkhs[God.osiris], 50);
  assert.deepEqual(postedTypes(state), []);
});

test("a monthly common festival ends with the sentiment and mood effect and resets the festival", () => {
  const sentiment = [];
  const state = makeState({ godEffects: { adjustHouseSentiment: (_s, n) => sentiment.push(n),
    spawnCelebrants: () => 0 } });
  state.city.festivalSize = Festival.common;
  state.city.festivalMonthsLeft = 1;
  festivalMonthlyUpdate(state);
  assert.deepEqual(sentiment, [6]);
  assert.equal(state.city.festivalSize, Festival.none);
  assert.equal(state.city.festivalMonthsLeft, 0);
  assert.equal(state.city.monthsSinceFestival, 1);
  assert.equal(state.city.godMonthsSinceFestival[God.osiris], 0);
  assert.equal(state.city.godDisplayedMoods[God.osiris], 1);
  assert.ok(postedTypes(state).includes(137));
});

test("a festival that is still counting down changes nothing but the waits", () => {
  const state = makeState();
  state.city.festivalSize = Festival.lavish;
  state.city.festivalMonthsLeft = 3;
  state.city.festivalWaitA = 2;
  festivalMonthlyUpdate(state);
  assert.equal(state.city.festivalMonthsLeft, 2);
  assert.equal(state.city.festivalWaitA, 1);
  assert.equal(state.city.festivalSize, Festival.lavish);
});

test("updateDeityMood wraps the displayed mood as a signed byte", () => {
  const city = makeCity();
  city.godDisplayedMoods[God.ptah] = 120;
  updateDeityMood(city, God.ptah, 30);
  assert.equal(city.godDisplayedMoods[God.ptah], -106);
});

test("the Ra effect timers count down to -1 and stay there", () => {
  const city = { raTradeBonusMonths: 2, raTradePenaltyMonths: 0, raTradeMinorPenaltyMonths: -1, raExportsBonusMonths: 1,
    raNoTradeMonths: -1 };
  decreaseGodEffectTimers(city);
  assert.deepEqual(city, { raTradeBonusMonths: 1, raTradePenaltyMonths: -1, raTradeMinorPenaltyMonths: -1,
    raExportsBonusMonths: 0, raNoTradeMonths: -1 });
});
