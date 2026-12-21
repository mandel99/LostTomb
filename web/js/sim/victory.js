/**
 * City victory and defeat checks.
 * Original owners: game/scenario/MissionOutcomeLive.c (MissionEvaluateOutcomeLive, the outcome rule of a mission)
 * and the tick's victory step (game/platform/WindowsSimulation.c NativeOutcome, run by game/runtime/SimulationTick.c).
 *
 * Inputs: state.city (population, highestPopulation, cultureRating, prosperityRating, monumentRating,
 * kingdomRating, soldiers, kingdomSoldiersPresent, enemiesInCity, difficulty, countdownActive, countdownValue,
 * missionLostMessageShown, missionWonWindowShown), state.scenario (goals: culture, prosperity, monument, kingdom
 * as {enabled, value}; populationGoal {enabled, value}; houses {count, level}; deadline and survival {enabled,
 * years}; deadlineYear), state.year, state.forceWin, state.suppressOutcome, state.victoryDisabled and
 * state.victoryHooks (countHousesAtLevel(state, level), resourcesComplete(state)).
 *
 * Each outcome emits state.onEvent?.("victory" | "defeat", info) for the UI. Defeat also publishes the
 * defeat message (MessageDefeat) when the city is lost by population or the first time without survival.
 */
import { publish } from "./cityMessages.js";
import { setTutorialFlag, tutorialIsDue } from "./tutorialFlags.js";

/** Mission outcome values (MissionOutcomeLive: -1 lost, 0 open, 1 won). */
export const Outcome = Object.freeze({ lost: -1, open: 0, won: 1 });

/** Message id of the defeat popup (game/ui/MessageIds.h MessageDefeat). */
export const MESSAGE_DEFEAT = 311;

/** Mission id from which the game-won movie replaces the victory movies, and the movie files (MissionEvaluateOutcomeLive). */
const LAST_MISSION_MOVIE_FROM = 10;
/** Tutorial rule set by the mission check (education rule), the rule that must be set before it, and the house level it waits for. */
const TUTORIAL_HOUSE_UPGRADE = 11;
const TUTORIAL_HOUSE_PREREQUISITE = 10;
const TUTORIAL_HOUSE_LEVEL = 9;
export const MOVIE_GAME_WON = "SMK/win_game.smk";
export const MOVIE_SENATE = "SMK/victory_senate.smk";
export const MOVIE_BALCONY = "SMK/victory_balcony.smk";

/** Extra years of a survival mission by difficulty: easy 7, normal 2, hard none (MissionOutcomeLive). */
const SURVIVAL_EXTRA_YEARS = Object.freeze([7, 2]);
/** Divisor of the highest population for the population collapse rule. */
const COLLAPSE_DIVISOR = 4;
/** Soldiers allowed above the losses before a collapse counts. */
const SOLDIER_MARGIN = 2;

/**
 * Reads a goal entry, treating a missing entry as disabled.
 * @param {{enabled?: boolean, value?: number}|undefined} goal scenario goal
 * @returns {{enabled: boolean, value: number}} normalised goal
 */
function goalOf(goal) {
  return { enabled: goal?.enabled === true, value: goal?.value ?? 0 };
}

/**
 * Evaluates the mission outcome for the current tick (MissionEvaluateOutcomeLive), without any side effects other
 * than the population failure flag.
 * @param {Object} state city state
 * @returns {{outcome: number, populationFailure: boolean, goals: number}} the outcome and the goal count
 */
export function evaluateMissionOutcome(state) {
  const city = state.city;
  const scenario = state.scenario ?? {};
  const hooks = state.victoryHooks ?? {};
  let populationFailure = false;
  if (state.victoryDisabled) return { outcome: state.outcome ?? Outcome.open, populationFailure, goals: 0 };
  let outcome = Outcome.won;
  let goals = 0;
  const goalCulture = goalOf(scenario.goals?.culture);
  const goalProsperity = goalOf(scenario.goals?.prosperity);
  const goalMonument = goalOf(scenario.goals?.monument);
  const goalKingdom = goalOf(scenario.goals?.kingdom);
  const goalPopulation = goalOf(scenario.populationGoal);
  const houses = scenario.houses ?? { count: 0, level: 0 };
  if (goalCulture.enabled) {
    goals += 1;
    if (city.cultureRating < goalCulture.value) outcome = Outcome.open;
  }
  if (goalProsperity.enabled) {
    goals += 1;
    if (city.prosperityRating < goalProsperity.value) outcome = Outcome.open;
  }
  if (goalPopulation.enabled) {
    goals += 1;
    if (city.population < goalPopulation.value) outcome = Outcome.open;
  }
  if (goalMonument.enabled) {
    goals += 1;
    if (city.monumentRating < goalMonument.value) outcome = Outcome.open;
    if (hooks.resourcesComplete && !hooks.resourcesComplete(state)) outcome = Outcome.open;
  }
  if (goalKingdom.enabled) {
    goals += 1;
    if (city.kingdomRating < goalKingdom.value) outcome = Outcome.open;
  }
  if (houses.count > 0) {
    goals += 1;
    const count = hooks.countHousesAtLevel ? hooks.countHousesAtLevel(state, houses.level) : 0;
    if (count < houses.count) outcome = Outcome.open;
  }
  // The first mission's tutorial sets its house-upgrade rule once a house of the tutorial level stands (TutorialSetFlag).
  if (hooks.countHousesAtLevel && tutorialIsDue(state, TUTORIAL_HOUSE_UPGRADE) && state.tutorialFlags?.[TUTORIAL_HOUSE_PREREQUISITE] && hooks.countHousesAtLevel(state, TUTORIAL_HOUSE_LEVEL) > 0) {
    setTutorialFlag(state, TUTORIAL_HOUSE_UPGRADE);
  }
  const survival = scenario.survival?.enabled === true;
  const deadline = scenario.deadline?.enabled === true;
  let skipDate = false;
  if (goals === 0) {
    outcome = Outcome.open;
    if (survival) goals += 1;
    if (deadline) goals += 1;
  } else if (outcome === Outcome.won && !deadline) {
    skipDate = true;
  }
  if (!skipDate) {
    let year = scenario.deadlineYear ?? 0;
    if (survival) {
      const extra = SURVIVAL_EXTRA_YEARS[city.difficulty];
      if (extra !== undefined) year += extra;
    }
    if ((state.year ?? 0) < year) {
      if (deadline) outcome = Outcome.open;
    } else if (survival || (deadline && outcome === Outcome.open)) {
      outcome = Outcome.lost;
    }
  }
  const losses = city.kingdomSoldiersPresent + city.enemiesInCity;
  if (losses > city.soldiers + SOLDIER_MARGIN && city.population < Math.trunc(city.highestPopulation / COLLAPSE_DIVISOR)) {
    outcome = Outcome.lost;
    populationFailure = true;
  }
  if (losses > 0 && city.population <= 0) {
    outcome = Outcome.lost;
    populationFailure = true;
  }
  if (state.suppressOutcome === 1) outcome = Outcome.open;
  if (goals === 0) outcome = Outcome.open;
  if (city.countdownActive) outcome = city.countdownValue <= 0 ? Outcome.won : Outcome.open;
  if (state.forceWin) outcome = Outcome.won;
  return { outcome, populationFailure, goals };
}

/**
 * Handles a lost mission: the defeat message the first time (population failure, or no survival, or no difficulty),
 * and the defeat event for the UI.
 * @param {Object} state city state
 * @param {boolean} populationFailure true when the population collapsed
 * @param {boolean} survival whether the mission is a survival mission
 * @returns {void}
 */
function reportDefeat(state, populationFailure, survival) {
  const city = state.city;
  if (!city.missionLostMessageShown && (populationFailure || !survival || city.difficulty <= 0)) {
    city.missionLostMessageShown = 1;
    if (state.cityMessages) publish(state, MESSAGE_DEFEAT, {});
    state.onEvent?.("defeat", { stage: "message", populationFailure, year: state.year ?? 0 });
    return;
  }
  state.onEvent?.("defeat", { stage: "end", populationFailure, year: state.year ?? 0 });
}

/**
 * Handles a won mission: the victory window once, then the victory video once.
 * @param {Object} state city state
 * @returns {void}
 */
function reportVictory(state) {
  const city = state.city;
  if (!city.missionWonWindowShown) {
    city.missionWonWindowShown = 1;
    state.onEvent?.("victory", { stage: "window", year: state.year ?? 0 });
    return;
  }
  if (state.victoryVideoShown) return;
  state.victoryVideoShown = true;
  state.forceWin = false;
  // From mission ten on the game-won movie plays; before it the senate and balcony movies alternate (the SMK files).
  if ((state.missionId ?? 0) >= LAST_MISSION_MOVIE_FROM && !state.advisorOverride) {
    state.onEvent?.("victory", { stage: "video", movie: MOVIE_GAME_WON, year: state.year ?? 0 });
    return;
  }
  const alternate = state.victoryAlternate === true;
  state.victoryAlternate = !alternate;
  state.onEvent?.("victory", { stage: "video", alternate, movie: alternate ? MOVIE_SENATE : MOVIE_BALCONY, year: state.year ?? 0 });
}

/**
 * City victory and defeat check of the tick (NativeOutcome and MissionEvaluateOutcomeLive). It evaluates the
 * outcome, emits "victory" or "defeat" through state.onEvent and returns the outcome.
 * @param {Object} state city state
 * @returns {number} the outcome: -1 lost, 0 open, 1 won
 */
export function checkCityVictory(state) {
  if (!state.city) return Outcome.open;
  const { outcome, populationFailure } = evaluateMissionOutcome(state);
  state.outcome = outcome;
  state.populationFailure = populationFailure ? 1 : 0;
  if (state.victoryDisabled || outcome === Outcome.open) return outcome;
  const survival = state.scenario?.survival?.enabled === true;
  if (outcome === Outcome.lost) {
    state.forceWin = false;
    reportDefeat(state, populationFailure, survival);
    return outcome;
  }
  reportVictory(state);
  return outcome;
}
