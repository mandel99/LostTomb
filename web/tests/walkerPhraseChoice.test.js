import test from "node:test";
import assert from "node:assert/strict";
import { hasOtherPhrase, nextWalkerPhrase, phraseMemory, updateWalkerPhrase } from "../js/sim/walkerPhraseChoice.js";

/** City in which every subject is fine; `extra` changes city fields. */
function city(extra = {}) {
  const rows = Array.from({ length: 10 }, () => ({ allocated: 10, demand: 10 }));
  return {
    city: { healthRating: 80, foodMonths: 5, laborCategories: rows, godDisplayedMoods: [60, 60, 60, 60, 60], kingdomRating: 60,
      population: 100, laborFreeWorkers: 2, averageEntertainment: 50, militaryCounts: [0, 0, 0, 0, 0], unemploymentRate: 0, laborUnfilled: 0,
      taxPopulationCollected: [0, 0], taxPopulationUncollected: [0, 0], enemiesInCity: 0, boatsOut: 0, happiness: 60,
      sentimentLowMoodCause: 0, reservedWaitFlag: 0, ...extra },
    buildings: [], walkers: [], formations: [], scenarioEvents: [], rng: { values: { random1_7Bit: 0 } }, year: 0, month: 0,
  };
}

test("a service walker of a content city says so and has no other phrase", () => {
  const state = city();
  const walker = { type: 29 };
  updateWalkerPhrase(state, walker);
  assert.deepEqual([walker.phraseId, walker.phraseGroup], [9, 13]);
  assert.equal(hasOtherPhrase(state, walker), false);
});

test("a problem of the city is named with its advisor and the next phrase moves on", () => {
  const state = city({ healthRating: 10, averageEntertainment: 0 });
  const walker = { type: 29 };
  updateWalkerPhrase(state, walker);
  assert.deepEqual([walker.phraseId, walker.phraseGroup], [0, 8]);
  assert.equal(hasOtherPhrase(state, walker), true);
  nextWalkerPhrase(state, walker);
  assert.deepEqual([walker.phraseId, walker.phraseGroup], [7, 10]);
  assert.equal(phraseMemory(state).weights[7], 0);
  assert.equal(hasOtherPhrase(state, walker), false);
});

test("the labour need hides behind the unemployment and the other way round", () => {
  const short = city();
  short.city.laborCategories[0] = { allocated: 0, demand: 100 };
  updateWalkerPhrase(short, { type: 29 });
  assert.deepEqual([phraseMemory(short).weights[3], phraseMemory(short).weights[6]], [8, 0]);
  const idle = city({ laborFreeWorkers: 30 });
  updateWalkerPhrase(idle, { type: 29 });
  assert.deepEqual([phraseMemory(idle).weights[3], phraseMemory(idle).weights[6]], [0, 8]);
});

test("walkers with their own work speak of it", () => {
  const state = city({ sentimentLowMoodCause: 3 });
  const cases = [
    [{ type: 2 }, 2, 12], [{ type: 73, actionState: 12 }, 1, 0], [{ type: 25, actionState: 12 }, 2, 0], [{ type: 91 }, 10, 11],
    [{ type: 4, actionState: 9, sourceX: 0, sourceY: 0, destinationX: 25, destinationY: 3 }, 2, 0],
    [{ type: 4, actionState: 9, sourceX: 0, sourceY: 0, destinationX: 24, destinationY: 3 }, 255, 0],
    [{ type: 20, actionState: 13, traderRecordId: 0 }, 2, 6], [{ type: 78, actionState: 8 }, 4, 3], [{ type: 42 }, 0, 2],
    [{ type: 43 }, 255, 0], [{ type: 7, serviceMetric: 0 }, 0, 0],
  ];
  for (const [walker, phrase, group] of cases) {
    updateWalkerPhrase(state, walker);
    assert.deepEqual([walker.phraseId, walker.phraseGroup], [phrase, group], `type ${walker.type}`);
  }
});

test("the counter of an immigrant changes its phrase on every look", () => {
  const state = city();
  const walker = { type: 1, phraseCounter: 0 };
  const seen = [1, 2, 3, 4].map(() => { updateWalkerPhrase(state, walker); return walker.phraseId; });
  assert.deepEqual(seen, [1, 2, 0, 1]);
});
