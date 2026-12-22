/**
 * City tick phases (TickStep owners in game/simulation/TickPhases.c) ported to the browser game:
 * gods mood, covered-houses and tax collector decay, counter reset, criminals and money values.
 * Original owners: game/religion/GodMoodLive.c (CityGodsUpdateMoodLive), game/building/TypeQueries.c
 * (BuildingsDecayHousesCovered, HouseServiceDecayTaxCollector, BuildingRefreshMoneyValues),
 * game/building/TickCounters.c (BuildingResetMaintenanceCounters), game/core/StaticObjects.c
 * (NativeTickFlagReset), game/population/Criminals.c (CriminalsUpdate, CriminalsSpawn).
 * Native callbacks (walker creation, road access, god effects, tutorial, money values) are host hooks:
 * state.godConfig, state.criminalConfig and state.moneyConfig. A step whose hooks are missing does nothing.
 */
import { BuildingState, WalkerState, BUILDING_CAPACITY } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { crtRandom } from "./gods.js";

/** Walker type ids (game/walker/WalkerTypeIds.h): none, thief and robber. */
const WALKER_TYPE_NONE = 0;
const WALKER_TYPE_THIEF = 23;
const WALKER_TYPE_ROBBER = 24;
/** Criminal walker action: lurking near the house (game/walker/WalkerActionIds.h). */
const CRIMINAL_ACTION_LURKING = 8;
/** Walker direction toward the bottom of the map (game/walker/WalkerMotionIds.h). */
const WALKER_DIRECTION_BOTTOM = 4;
/** Ticks between two criminal checks. */
const CRIMINAL_TICK_PERIOD = 10;
/** Criminal budget per check: population times the single-precision 0.02 (native float constant). */
const CRIMINAL_BUDGET_FRACTION = Math.fround(0.02);
/** Robbers spawned in one check. */
const ROBBERS_PER_CHECK = 3;
/** Crime risk of a house that is ready for a criminal. */
const FULL_CRIME_RISK = 1000;
/** Text group of the robber warning (native selectText group). */
const ROBBER_TEXT_GROUP = 307;
/** Scenario name index of the kind byte and the kinds with tomb robbers. */
const SCENARIO_KIND_INDEX = 4;
const TOMB_KINDS = ["A", "V"];
/** Resource ids below this bound are checked for robbers; the ignored table has one entry per id. */
const ROBBER_RESOURCE_COUNT = 30;
/** Resources ignored by the robbers (1 = ignored), from the native jump table. */
const ROBBER_IGNORED_RESOURCES = Object.freeze([
  0, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0,
]);
/** Tomb types whose unclaimed tombs bring robbers in the kinds A and V. */
const TOMB_TYPES = Object.freeze([
  BuildingType.Mausoleum, BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb,
  BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb,
]);
/** Tower types that the covered-houses decay skips. */
const TOWER_TYPES = Object.freeze([BuildingType.MudTower, BuildingType.BrickTower, BuildingType.Tower]);
/** Number of gods and the status of a patron god. */
const GOD_COUNT = 5;
const GOD_STATUS_PATRON = 2;
/** Mood of the gods when the scenario and the tutorial are off. */
const GOD_DEFAULT_MOOD = 30;
/** Tutorial warning text id that completes the god tutorial, and the tutorial step it completes. */
const TUTORIAL_WARNING_TEXT = 1;
const TUTORIAL_COMPLETE_STEP = 5;
/** Temple complex factors (percent) for the matching temple and the other statuses. */
const TEMPLE_MATCH_FACTOR = 115;
const TEMPLE_STATUS_TWO_FACTOR = 90;
const TEMPLE_STATUS_ONE_FACTOR = 95;
/** Happy and wrath tables by mood band (rows) and difficulty (columns). */
const GOD_HAPPY_TABLE = Object.freeze([
  Object.freeze([6, 4, 2, 1, 1]), Object.freeze([3, 2, 1, 1, 0]),
  Object.freeze([2, 1, 0, 0, 0]), Object.freeze([0, 0, 0, 0, 0]),
]);
const GOD_WRATH_TABLE = Object.freeze([
  Object.freeze([0, 0, 0, 0, 0]), Object.freeze([0, 0, 0, 1, 2]),
  Object.freeze([0, 1, 1, 2, 3]), Object.freeze([1, 1, 2, 4, 5]),
]);
/** Bounds of the god moods and the wrath and happy counters. */
const GOD_MOOD_MAX = 100;
const GOD_COUNTER_MAX = 50;
/** Months since a festival are capped at this value in the mood update. */
const MONTHS_SINCE_FESTIVAL_CAP = 40;
/** A displayed mood below this limit sets the low-mood delay to its months. */
const GOD_LOW_MOOD_LIMIT = 30;
const GOD_LOW_MOOD_DELAY = 20;

/**
 * Wraps a number to a signed 8-bit value, as the native int8 stores.
 * @param {number} value integer value
 * @returns {number} the int8 value
 */
function i8(value) { return (value << 24) >> 24; }

/**
 * Returns the highest building id to scan.
 * @param {Object} state city state
 * @returns {number} highest id, clamped to the building table
 */
function highestBuildingId(state) {
  return Math.min(state.highestBuildingId ?? BUILDING_CAPACITY - 1, BUILDING_CAPACITY - 1);
}

/**
 * Scales an integer by a percent with the native truncation (value times percent over 100).
 * @param {number} value integer value
 * @param {number} percent integer percent
 * @returns {number} the truncated value
 */
function percentOf(value, percent) { return Math.trunc((value * percent + 50) / 100) | 0; }

/**
 * Gods mood step (CityGodsUpdateMoodLive, phase 1). Moods follow the god coverage and the festival months, the
 * displayed mood moves one step toward the mood each tick, and a random god gains happy or wrath counters.
 * The monthly temple effect runs on day 0. The low-mood delay (godLowMoodDelay) is advanced after the effect.
 * @param {Object} state city state with state.godConfig (scenarioMode, tutorialFlags, warningText, warningMode,
 *   godStatus, godCoverage, difficulty, effectsEnabled, templeComplexTypeForGod, applyEffect, decreaseEffectTimers,
 *   tutorialComplete); the random rolls use the CRT generator of gods.js
 * @param {number} [advance] 0 only recomputes the moods (the advisor pages), 1 runs the whole step (the tick)
 */
export function stepGodsMood(state, advance = 1) {
  const cfg = state.godConfig;
  if (!cfg) return;
  const city = state.city;
  const status = cfg.godStatus;
  const difficulty = cfg.difficulty;
  const tutorial = cfg.tutorialFlags;
  const scenario = cfg.scenarioMode ? 1 : 0;
  if (!scenario && !tutorial[0]) {
    for (let i = 0; i < GOD_COUNT; i += 1) {
      city.godMoods[i] = GOD_DEFAULT_MOOD;
      city.godDisplayedMoods[i] = GOD_DEFAULT_MOOD;
    }
    return;
  }
  for (let i = 0; i < GOD_COUNT; i += 1) {
    if (status[i]) city.godMoods[i] = i8(cfg.godCoverage[i]);
  }
  for (let i = 0; i < GOD_COUNT; i += 1) {
    if (!status[i]) continue;
    const months = Math.min(city.godMonthsSinceFestival[i], MONTHS_SINCE_FESTIVAL_CAP);
    city.godMoods[i] = i8(city.godMoods[i] + 12 - months);
  }
  const pop = city.population;
  const minimum = pop < 400 ? 50 : pop < 450 ? 40 : pop < 500 ? 30 : pop < 550 ? 20 : pop < 600 ? 10 : 0;
  const maximum = GOD_MOOD_MAX - minimum;
  for (let i = 0; i < GOD_COUNT; i += 1) {
    if (!status[i]) continue;
    let mood = i8(city.godMoods[i]);
    if (mood > GOD_MOOD_MAX) mood = GOD_MOOD_MAX;
    if (mood < minimum) mood = minimum;
    if (mood > maximum) mood = maximum;
    city.godMoods[i] = mood;
  }
  if (!advance) return;
  const mode = cfg.warningMode;
  for (let i = 0; i < GOD_COUNT; i += 1) {
    if (!status[i]) continue;
    let shown = i8(city.godDisplayedMoods[i]);
    const target = i8(city.godMoods[i]);
    if (shown > target) shown -= 1;
    else if (shown < target) shown += 1;
    if (!cfg.warningText && !scenario && !mode && shown < GOD_COUNTER_MAX) shown = GOD_COUNTER_MAX;
    city.godDisplayedMoods[i] = shown;
  }
  const god = crtRandom(state) % GOD_COUNT;
  if (status[god]) {
    const mood = i8(city.godDisplayedMoods[god]);
    let happy = i8(city.godHappyAnkhs[god]);
    let wrath = i8(city.godWrathBolts[god]);
    if (mood > GOD_COUNTER_MAX) {
      const band = mood >= 90 ? 0 : mood >= 80 ? 1 : mood >= 70 ? 2 : 3;
      happy = i8(happy + GOD_HAPPY_TABLE[band][difficulty]);
      wrath = 0;
    } else if (mood === GOD_COUNTER_MAX) {
      wrath = 0;
    } else {
      const band = mood > 30 ? 0 : mood > 20 ? 1 : mood > 10 ? 2 : 3;
      happy = 0;
      wrath = i8(wrath + GOD_WRATH_TABLE[band][difficulty]);
    }
    if (wrath >= GOD_COUNTER_MAX) wrath = GOD_COUNTER_MAX;
    if (happy >= GOD_COUNTER_MAX) happy = GOD_COUNTER_MAX;
    city.godWrathBolts[god] = wrath;
    city.godHappyAnkhs[god] = happy;
  }
  for (let i = 0; i < GOD_COUNT; i += 1) {
    if (i8(city.godDisplayedMoods[i]) < GOD_COUNTER_MAX) city.godHappyAnkhs[i] = 0;
    if (i8(city.godDisplayedMoods[i]) > GOD_COUNTER_MAX) city.godWrathBolts[i] = 0;
  }
  if (!scenario && cfg.warningText === TUTORIAL_WARNING_TEXT && !tutorial[1] && tutorial[0]
      && i8(city.godDisplayedMoods[4]) >= 40) {
    cfg.tutorialComplete?.(state, TUTORIAL_COMPLETE_STEP);
  }
  if (state.day !== 0) return;
  cfg.decreaseEffectTimers?.(state);
  if (city.templeComplexPlaced === 0) {
    for (let i = 0; i < GOD_COUNT; i += 1) {
      if (status[i] === GOD_STATUS_PATRON) city.godMoods[i] = percentOf(i8(city.godMoods[i]), 98);
    }
  } else {
    for (let i = 0; i < GOD_COUNT; i += 1) {
      if (!status[i]) continue;
      const type = cfg.templeComplexTypeForGod(i);
      const temple = state.buildings[city.templeComplexBuildingId];
      const factor = temple.buildingType === type ? TEMPLE_MATCH_FACTOR
        : status[i] === GOD_STATUS_PATRON ? TEMPLE_STATUS_TWO_FACTOR
          : status[i] === 1 ? TEMPLE_STATUS_ONE_FACTOR : 0;
      if (factor) city.godMoods[i] = percentOf(i8(city.godMoods[i]), factor);
    }
  }
  for (let i = 0; i < GOD_COUNT; i += 1) {
    if (!status[i]) continue;
    let mood = i8(city.godMoods[i]);
    if (mood > GOD_MOOD_MAX) mood = GOD_MOOD_MAX;
    if (mood < minimum) mood = minimum;
    city.godMoods[i] = mood;
  }
  for (let i = 0; i < GOD_COUNT; i += 1) {
    if (status[i]) city.godMonthsSinceFestival[i] += 1;
  }
  if (!cfg.effectsEnabled) return;
  const roll = crtRandom(state) % 3;
  cfg.applyEffect(state, god, roll);
  let lowest = GOD_MOOD_MAX;
  for (let i = 0; i < GOD_COUNT; i += 1) {
    if (status[i] && i8(city.godDisplayedMoods[i]) < lowest) lowest = i8(city.godDisplayedMoods[i]);
  }
  const delay = city.godLowMoodDelay;
  if (delay) city.godLowMoodDelay = delay - 1;
  else if (lowest < GOD_LOW_MOOD_LIMIT) city.godLowMoodDelay = GOD_LOW_MOOD_DELAY;
}

/**
 * Flag reset (TickStepFlagReset, phase 9): clears the tick flag of the native global.
 * @param {Object} state city state; sets state.unusedTickFlag to 0
 */
export function stepFlagReset(state) {
  state.unusedTickFlag = 0;
}

/**
 * Covered houses decay (TickStepHousesCovered, phase 12): every building that is not unused and not a tower
 * loses one covered house per tick, and small counts drop to zero.
 * @param {Object} state city state
 */
export function stepHousesCovered(state) {
  const highest = highestBuildingId(state);
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state === BuildingState.Unused || TOWER_TYPES.includes(b.buildingType)) continue;
    b.housesCovered = b.housesCovered < 2 ? 0 : b.housesCovered - 1;
  }
}

/**
 * Maintenance counter reset (TickStepResetCounters, phase 47): the four counters go back to zero.
 * @param {Object} state city state; sets state.maintenanceCounters
 */
export function stepResetCounters(state) {
  state.maintenanceCounters = { first: 0, second: 0, third: 0, fourth: 0 };
}

/**
 * Tax collector service decay (TickStepTaxCollectorDecay, phase 48): every building in use with a tax collector
 * service loses one step per tick.
 * @param {Object} state city state
 */
export function stepTaxCollectorDecay(state) {
  const highest = highestBuildingId(state);
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (b && b.state === BuildingState.InUse && b.taxCollectorService !== 0) b.taxCollectorService -= 1;
  }
}

/**
 * Inhabited house test of the criminal check.
 * @param {Object} b building record
 * @returns {boolean} true for a house in use with people
 */
export function isInhabitedHouse(b) {
  return b.state === BuildingState.InUse && b.houseSize !== 0 && b.housePopulation !== 0;
}

/**
 * Keeps an existing criminal walker of the wanted type attached to the house.
 * @param {Object} state city state
 * @param {number} buildingId house id
 * @param {number} walkerId walker id stored on the house
 * @param {number} type walker type wanted
 * @returns {boolean} true when the walker is still alive, of that type and at the house
 */
function keepsWalker(state, buildingId, walkerId, type) {
  const w = state.walkers[walkerId];
  return w.state !== WalkerState.Unused && (w.type === type || w.type === WALKER_TYPE_NONE)
    && w.buildingId === buildingId;
}

/**
 * Tests whether robbers have a target: an unclaimed tomb in the kinds A and V, or a stocked resource that robbers
 * do not ignore. Also reports the robber warning level through the host.
 * @param {Object} state city state
 * @param {Object} cfg criminal config (scenarioName, robberWarning, selectText)
 * @returns {boolean} true when robbers can steal
 */
export function robbersHaveTarget(state, cfg) {
  cfg.selectText?.(state, ROBBER_TEXT_GROUP, cfg.robberWarning);
  if (TOMB_KINDS.includes(cfg.scenarioName.charAt(SCENARIO_KIND_INDEX))) {
    const highest = highestBuildingId(state);
    for (let id = 1; id <= highest; id += 1) {
      const b = state.buildings[id];
      if (TOMB_TYPES.includes(b.buildingType) && b.serialNumber === -1) return true;
    }
  }
  for (let r = 0; r < ROBBER_RESOURCE_COUNT; r += 1) {
    if (!ROBBER_IGNORED_RESOURCES[r] && state.city.resourcesStored[r] > 0) return true;
  }
  return false;
}

/**
 * Spawns a thief or a robber at a house (CriminalsSpawn). The walker needs road access within two tiles.
 * @param {Object} state city state
 * @param {Object} cfg criminal config (roadWithin, roadEntry, createWalker)
 * @param {number} buildingId house id
 * @param {boolean} robber true for a robber, false for a thief
 */
export function spawnCriminal(state, cfg, buildingId, robber) {
  const b = state.buildings[buildingId];
  if (b.walkerId > 0) {
    if (keepsWalker(state, buildingId, b.walkerId, WALKER_TYPE_THIEF)) return;
    b.walkerId = 0;
  }
  if (b.walkerId > 0) {
    if (keepsWalker(state, buildingId, b.walkerId, WALKER_TYPE_ROBBER)) return;
    b.walkerId = 0;
  }
  if (!cfg.roadWithin(state, b.x, b.y, b.size, 2)) return;
  const entry = cfg.roadEntry(state);
  const type = robber ? WALKER_TYPE_ROBBER : WALKER_TYPE_THIEF;
  const walkerId = cfg.createWalker(state, b.player, type, entry.x, entry.y, WALKER_DIRECTION_BOTTOM);
  if (!walkerId) return;
  b.walkerId = walkerId;
  const walker = state.walkers[walkerId];
  walker.actionState = CRIMINAL_ACTION_LURKING;
  walker.buildingId = buildingId;
  walker.waitTicks = (b.spawnWaitRandom & 15) + 10;
}

/**
 * Criminal check (TickStepCriminals, phase 45): every tenth tick, houses with full crime risk get a thief or a
 * robber, up to a budget of two percent of the population. Each spawned house resets its crime risk.
 * @param {Object} state city state with state.criminalConfig and state.houseModels (crimeBase by subtype)
 */
export function stepCriminals(state) {
  const cfg = state.criminalConfig;
  if (!cfg || !state.houseModels) return;
  state.criminalTick = (state.criminalTick ?? 0) + 1;
  if (state.criminalTick < CRIMINAL_TICK_PERIOD) return;
  state.criminalTick = 0;
  let budget = Math.trunc(state.city.population * CRIMINAL_BUDGET_FRACTION) | 0;
  let robbers = ROBBERS_PER_CHECK;
  const highest = highestBuildingId(state);
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (budget === 0) return;
    if (!isInhabitedHouse(b) || b.houseCrimeRisk !== FULL_CRIME_RISK) continue;
    spawnCriminal(state, cfg, id, robbersHaveTarget(state, cfg) && robbers !== 0);
    budget -= 1;
    b.houseCrimeRisk = state.houseModels[b.subtype].crimeBase;
    if (robbers > 0) robbers -= 1;
  }
}

/**
 * Money values of the buildings (TickStepMoneyValues, phase 34): buildings in use get the money value from the
 * host callback, houses keep zero.
 * @param {Object} state city state with state.moneyConfig.moneyValueForBuilding(state, id)
 */
export function stepMoneyValues(state) {
  const cfg = state.moneyConfig;
  if (!cfg?.moneyValueForBuilding) return;
  const highest = highestBuildingId(state);
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    b.moneyValue = 0;
    if (b.houseSize === 0) b.moneyValue = cfg.moneyValueForBuilding(state, id) >>> 0;
  }
}
