// Tests for the city victory and defeat port (js/sim/victory.js) on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import { createMessageQueue } from "../js/sim/cityMessages.js";
import { checkCityVictory, evaluateMissionOutcome, Outcome, MESSAGE_DEFEAT } from "../js/sim/victory.js";

/**
 * Builds a city record with the fields the outcome rule reads.
 * @param {Object} overrides fields replaced on the record
 * @returns {Object} city record
 */
function makeCity(overrides = {}) {
  return {
    population: 1000, highestPopulation: 1000, cultureRating: 0, prosperityRating: 0, monumentRating: 0,
    kingdomRating: 0, soldiers: 0, kingdomSoldiersPresent: 0, enemiesInCity: 0, difficulty: 1,
    countdownActive: 0, countdownValue: 0, missionLostMessageShown: 0, missionWonWindowShown: 0,
    ...overrides,
  };
}

/**
 * Builds a city state with a scenario that has no goals unless overridden.
 * @param {Object} overrides fields replaced on the state (scenario fields merged into scenario)
 * @returns {Object} city state
 */
function makeState(overrides = {}) {
  const { scenario, ...rest } = overrides;
  return {
    year: 1210,
    cityMessages: createMessageQueue(),
    messageOptions: 0,
    city: makeCity(),
    scenario: {
      startYear: 1200,
      deadlineYear: 1220,
      goals: {
        culture: { enabled: false, value: 0 }, prosperity: { enabled: false, value: 0 },
        monument: { enabled: false, value: 0 }, kingdom: { enabled: false, value: 0 },
      },
      populationGoal: { enabled: false, value: 0 },
      houses: { count: 0, level: 0 },
      deadline: { enabled: false, years: 0 },
      survival: { enabled: false, years: 0 },
      ...scenario,
    },
    ...rest,
  };
}

/**
 * Builds a state whose onEvent hook records every emitted event.
 * @param {Object} [overrides] fields replaced on the state
 * @returns {{state: Object, events: {name: string, info: Object}[]}} state and the recorded events
 */
function recordingState(overrides = {}) {
  const events = [];
  const state = makeState({ ...overrides, onEvent: (name, info) => events.push({ name, info }) });
  return { state, events };
}

/**
 * Returns the message ids posted to a state.
 * @param {Object} state city state
 * @returns {number[]} message ids
 */
function postedTypes(state) {
  return state.cityMessages.records.filter((record) => record.type !== 0).map((record) => record.type);
}

test("a scenario with no goals is never won", () => {
  const state = makeState();
  assert.equal(evaluateMissionOutcome(state).outcome, Outcome.open);
});

test("meeting the population goal wins and emits the victory window once, then the video once", () => {
  const { state, events } = recordingState({
    scenario: { populationGoal: { enabled: true, value: 500 } },
  });
  assert.equal(checkCityVictory(state), Outcome.won);
  assert.deepEqual(events.map((e) => e.info.stage), ["window"]);
  assert.equal(state.city.missionWonWindowShown, 1);
  checkCityVictory(state);
  assert.deepEqual(events.map((e) => [e.name, e.info.stage]), [["victory", "window"], ["victory", "video"]]);
  checkCityVictory(state);
  assert.equal(events.length, 2);
});

test("missing a rating goal at the deadline loses and posts the defeat message", () => {
  const { state, events } = recordingState({
    scenario: { goals: { culture: { enabled: true, value: 40 }, prosperity: { enabled: false, value: 0 },
      monument: { enabled: false, value: 0 }, kingdom: { enabled: false, value: 0 } },
      deadline: { enabled: true, years: 10 } },
    year: 1220,
    city: makeCity({ cultureRating: 10 }),
  });
  assert.equal(checkCityVictory(state), Outcome.lost);
  assert.ok(postedTypes(state).includes(MESSAGE_DEFEAT));
  assert.deepEqual(events.map((e) => [e.name, e.info.stage]), [["defeat", "message"]]);
});

test("a second defeat after the message is the end stage and posts nothing new", () => {
  const { state, events } = recordingState({
    scenario: { populationGoal: { enabled: true, value: 5000 }, survival: { enabled: true, years: 5 } },
    year: 1230,
    city: makeCity({ population: 100, difficulty: 2, missionLostMessageShown: 1 }),
  });
  checkCityVictory(state);
  assert.deepEqual(events.map((e) => e.info.stage), ["end"]);
});

test("a population collapse is a defeat with the population failure flag", () => {
  const { state, events } = recordingState({
    scenario: { populationGoal: { enabled: true, value: 100 } },
    city: makeCity({ population: 100, highestPopulation: 1000, soldiers: 0, kingdomSoldiersPresent: 5,
      enemiesInCity: 0 }),
  });
  assert.equal(checkCityVictory(state), Outcome.lost);
  assert.equal(state.populationFailure, 1);
  assert.equal(events[0].info.populationFailure, true);
});

test("an active countdown decides the outcome by its value", () => {
  const done = makeState({ city: makeCity({ countdownActive: 1, countdownValue: 0 }),
    scenario: { populationGoal: { enabled: true, value: 1 } } });
  assert.equal(evaluateMissionOutcome(done).outcome, Outcome.won);
  const running = makeState({ city: makeCity({ countdownActive: 1, countdownValue: 3 }),
    scenario: { populationGoal: { enabled: true, value: 1 } } });
  assert.equal(evaluateMissionOutcome(running).outcome, Outcome.open);
});

test("suppressOutcome keeps the mission open, forceWin wins it and clears the flag", () => {
  const suppressed = makeState({ suppressOutcome: 1, scenario: { populationGoal: { enabled: true, value: 1 } } });
  assert.equal(evaluateMissionOutcome(suppressed).outcome, Outcome.open);
  const { state } = recordingState({ forceWin: true, scenario: { populationGoal: { enabled: true, value: 99999 } } });
  assert.equal(checkCityVictory(state), Outcome.won);
  assert.equal(state.forceWin, true);
  checkCityVictory(state);
  assert.equal(state.forceWin, false);
});

test("the house goal counts houses through the host hook", () => {
  const state = makeState({
    scenario: { houses: { count: 3, level: 2 } },
    victoryHooks: { countHousesAtLevel: (_s, level) => (level === 2 ? 3 : 0) },
  });
  assert.equal(evaluateMissionOutcome(state).outcome, Outcome.won);
  state.victoryHooks.countHousesAtLevel = () => 2;
  assert.equal(evaluateMissionOutcome(state).outcome, Outcome.open);
});
