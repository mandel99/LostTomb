/**
 * The service coverage of the city and the ratings it feeds. Original owners: game/scenario/SceneUi.c
 * (CityUpdateServiceCoverage), game/population/AgeCounts.c (PopulationCountSchoolAge, PopulationCountAcademyAge),
 * game/population/HealthCoverage.c (CityCultureUpdateHealthCoverage), game/simulation/CultureRatings.c
 * (CityRatingsCultureLowest, CityRatingsCultureBonus, CityRatingsUpdateCulture) and game/building/TypeQueries.c
 * (CityRatingsProsperityCap).
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { countActiveBuildings } from "./cultureCoverage.js";
import { scaleValueToPercent } from "./percentage.js";

/** Slots of the service coverage array (native CityServiceCoverage, the five venues first, the gods kept apart). */
export const CoverageSlot = Object.freeze({
  booth: 0, bandstand: 1, pavilion: 2, senetHouse: 3, zoo: 4, school: 5, academy: 6, religion: 7, dentist: 8,
  apothecary: 9, physician: 10, mortuary: 11,
});

/** Number of slots of the service coverage array. */
const COVERAGE_SLOTS = 12;
/** The venue types in coverage order and the people one venue serves. */
const VENUE_TYPES = Object.freeze([BuildingType.Booth, BuildingType.Bandstand, BuildingType.Pavilion,
  BuildingType.SenetHouse, BuildingType.Zoo]);
const VENUE_CAPACITY = Object.freeze([400, 700, 1200, 5000, 7500]);
/** Temple and temple complex type of each of the five gods (native ReligionBuildingTypeForGod). */
const GOD_TEMPLES = Object.freeze([BuildingType.TempleOsiris, BuildingType.TempleRa, BuildingType.TemplePtah,
  BuildingType.TempleSeth, BuildingType.TempleBast]);
const GOD_COMPLEXES = Object.freeze([BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa,
  BuildingType.TempleComplexPtah, BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast]);
/** Number of gods. */
const GOD_COUNT = 5;
/** God status values (GodIds.h). */
const GOD_STATUS_LOCAL = 1;
const GOD_STATUS_PATRON = 2;
/** People served by a temple complex, a temple and a shrine (a temple and a shrine count twice for a local god). */
const COMPLEX_CAPACITY = 8000;
const TEMPLE_CAPACITY = 375;
const SHRINE_CAPACITY = 150;
/** People served by a scribal school and by a library. */
const SCHOOL_CAPACITY = 300;
const ACADEMY_CAPACITY = 800;
/** Age buckets of school age (0 to 13) and of academy age (14 to 20). */
const SCHOOL_AGE_END = 14;
const ACADEMY_AGE_END = 21;
/** Highest coverage percent. */
const COVERAGE_MAX = 100;
/** The integer indefinite of the x87 store: the result of the religion average with no worshipped god. */
const INTEGER_INDEFINITE = -2147483648;

/** Culture rating rows (native table of eleven 56-byte rows): coverage slot, points of the seven bands, band limits. */
const CULTURE_RECORDS = Object.freeze([
  [0, [5, 15, 25, 40, 55, 75, 100], [0, 20, 40, 60, 80, 100]],
  [1, [10, 20, 30, 45, 60, 80, 100], [0, 20, 40, 60, 80, 100]],
  [2, [15, 25, 35, 50, 65, 85, 100], [0, 20, 40, 60, 80, 100]],
  [3, [50, 55, 65, 75, 85, 95, 100], [0, 20, 40, 60, 80, 100]],
  [4, [70, 75, 80, 85, 90, 95, 100], [0, 20, 40, 60, 80, 100]],
  [7, [0, 10, 25, 40, 60, 85, 100], [0, 20, 40, 60, 80, 100]],
  [5, [40, 45, 50, 60, 75, 85, 100], [0, 20, 40, 60, 80, 100]],
  [6, [60, 65, 70, 75, 80, 90, 100], [0, 20, 40, 60, 80, 100]],
  [8, [15, 20, 25, 35, 50, 65, 100], [0, 20, 40, 60, 80, 90]],
  [10, [20, 25, 30, 40, 55, 70, 100], [0, 20, 40, 60, 80, 90]],
  [11, [35, 45, 55, 70, 85, 100, 100], [0, 20, 40, 60, 80, 100]],
].map(([slot, points, limits]) => Object.freeze({ slot, points: Object.freeze(points), limits: Object.freeze(limits) })));
/** Upper bounds of the bonus bands (native CityRatingsCultureBonus). */
const BONUS_BOUNDS = Object.freeze([1, 20, 40, 60, 80, 100]);
/** Bonus points of a row far above the lowest row, and how far above it must be. */
const BONUS_POINTS = 5;
const BONUS_MARGIN = 30;
/** Highest rating. */
const RATING_MAX = 100;

/**
 * A capped coverage percent (native Percentage of SceneUi.c): the 32-bit product as a percent of the population.
 * @param {number} amount people served
 * @param {number} population people to serve
 * @returns {number} the percent, at most 100
 */
function percentage(amount, population) {
  const value = scaleValueToPercent(amount | 0, population).value;
  return value > COVERAGE_MAX ? COVERAGE_MAX : value;
}

/**
 * Sums the people of a range of age buckets (native PopulationCountSchoolAge and PopulationCountAcademyAge).
 * @param {ArrayLike<number>} peopleAtAge people of each age bucket
 * @param {number} first first bucket
 * @param {number} end bucket after the last
 * @returns {number} the count
 */
function countAges(peopleAtAge, first, end) {
  let count = 0;
  for (let age = first; age < end; age += 1) count += peopleAtAge?.[age] ?? 0;
  return count;
}

/**
 * Writes the four health coverage slots (native CityCultureUpdateHealthCoverage): the share of the people of the
 * occupied houses with access to each health service.
 * @param {Object} state city state with buildings
 * @param {number[]} out coverage array
 * @returns {void}
 */
function updateHealthCoverage(state, out) {
  let population = 0;
  let apothecary = 0;
  let mortuary = 0;
  let physician = 0;
  let dentist = 0;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !b.houseSize || !b.housePopulation) continue;
    const people = b.housePopulation;
    population += people;
    if (b.houseApothecaryAccess) apothecary += people;
    if (b.houseMortuaryAccess) mortuary += people;
    if (b.houseDentistAccess) dentist += people;
    if (b.housePhysicianAccess) physician += people;
  }
  out[CoverageSlot.apothecary] = scaleValueToPercent(apothecary, population).value;
  out[CoverageSlot.mortuary] = scaleValueToPercent(mortuary, population).value;
  out[CoverageSlot.dentist] = scaleValueToPercent(dentist, population).value;
  out[CoverageSlot.physician] = scaleValueToPercent(physician, population).value;
}

/**
 * Updates the service coverage of the city (native CityUpdateServiceCoverage): the venue, god, religion, school,
 * academy and health percentages, and the school and academy age populations of the city record. The results are
 * state.serviceCoverage, state.godCoverage and state.venueCoverage (the first five slots).
 * @param {Object} state city state with activeBuildings, buildings, godStatus and city (population, peopleAtAge)
 * @returns {void}
 */
export function updateServiceCoverage(state) {
  const active = state.activeBuildings ?? [];
  const city = state.city;
  const population = city?.population ?? 0;
  const out = new Array(COVERAGE_SLOTS).fill(0);
  for (let i = 0; i < VENUE_TYPES.length; i += 1) {
    out[i] = percentage(Math.imul(active[VENUE_TYPES[i]] ?? 0, VENUE_CAPACITY[i]), population);
  }
  const status = state.godStatus ?? [];
  const gods = new Array(GOD_COUNT).fill(0);
  let sum = 0;
  let godCount = 0;
  for (let i = 0; i < GOD_COUNT; i += 1) {
    if (status[i] === GOD_STATUS_LOCAL || status[i] === GOD_STATUS_PATRON) {
      const weight = status[i] === GOD_STATUS_PATRON ? 1 : 2;
      const served = Math.imul(active[GOD_COMPLEXES[i]] ?? 0, COMPLEX_CAPACITY)
        + Math.imul(active[GOD_TEMPLES[i]] ?? 0, TEMPLE_CAPACITY * weight)
        + Math.imul(active[BuildingType.ShrineOsiris + i] ?? 0, SHRINE_CAPACITY * weight);
      gods[i] = percentage(served, population);
      godCount += 1;
    }
    sum += gods[i];
  }
  // Native x87 division: no worshipped god gives 0/0, stored as the integer indefinite.
  out[CoverageSlot.religion] = godCount === 0 ? INTEGER_INDEFINITE : Math.trunc(sum / godCount);
  if (city) {
    city.schoolAgePopulation = countAges(city.peopleAtAge, 0, SCHOOL_AGE_END);
    city.academyAgePopulation = countAges(city.peopleAtAge, SCHOOL_AGE_END, ACADEMY_AGE_END);
  }
  out[CoverageSlot.school] = percentage(Math.imul(active[BuildingType.ScribalSchool] ?? 0, SCHOOL_CAPACITY),
    city?.schoolAgePopulation ?? 0);
  out[CoverageSlot.academy] = percentage(Math.imul(active[BuildingType.Library] ?? 0, ACADEMY_CAPACITY), population);
  updateHealthCoverage(state, out);
  state.serviceCoverage = out;
  state.godCoverage = gods;
  state.venueCoverage = out.slice(0, VENUE_TYPES.length);
}

/**
 * Counts the buildings and covers the services of a loaded city (SavedGameInitialize steps InitBuildingCounts and
 * InitCultureCoverage). The coverage is not in the file: without it the gods of the first tick would find no temple.
 * @param {Object} state city state with buildings, godStatus and city
 * @returns {void}
 */
export function rebuildLoadedCoverage(state) {
  countActiveBuildings(state);
  updateServiceCoverage(state);
}

/**
 * Updates the culture rating (native CityRatingsUpdateCulture): the points of the lowest covered row plus five for each
 * row more than 30 points above it, clamped to 0..100; the explanation is the index of the lowest row.
 * @param {Object} state city state with serviceCoverage and city
 * @returns {void}
 */
export function updateCultureRating(state) {
  const coverage = state.serviceCoverage ?? [];
  let lowest = RATING_MAX;
  let lowestIndex = state.cultureLowestIndex ?? 0;
  CULTURE_RECORDS.forEach((record, index) => {
    const value = coverage[record.slot] ?? 0;
    let band = 0;
    if (value <= record.limits[0]) band = 0;
    else {
      band = 1;
      while (band < record.limits.length && value >= record.limits[band]) band += 1;
    }
    const points = record.points[band];
    if (points < lowest) {
      lowestIndex = index;
      lowest = points;
    }
  });
  let bonus = 0;
  for (const record of CULTURE_RECORDS) {
    const value = coverage[record.slot] ?? 0;
    let band = 0;
    while (band < BONUS_BOUNDS.length && value >= BONUS_BOUNDS[band]) band += 1;
    if (record.points[band] + BONUS_MARGIN < lowest) bonus += BONUS_POINTS;
  }
  state.cultureLowestPoints = lowest;
  state.cultureLowestIndex = lowestIndex;
  state.cultureBonus = bonus;
  let rating = (lowest + bonus) | 0;
  if (rating >= RATING_MAX) rating = RATING_MAX;
  else if (rating < 0) rating = 0;
  state.city.cultureRating = rating;
  state.city.cultureExplanation = lowestIndex;
}

/**
 * Updates the prosperity cap (native CityRatingsProsperityCap): the people-weighted average prosperity of the house
 * levels.
 * @param {Object} state city state with buildings, houseModels and city
 * @returns {void}
 */
export function updateProsperityCap(state) {
  const models = state.houseModels ?? [];
  let weighted = 0;
  let population = 0;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state === BuildingState.Unused || !b.houseSize) continue;
    const people = b.housePopulation;
    weighted = (weighted + Math.imul(models[b.subtype]?.prosperity ?? 0, people)) >>> 0;
    population += people;
  }
  state.city.prosperityCap = population > 0 ? Math.trunc((weighted | 0) / population) : 0;
}
