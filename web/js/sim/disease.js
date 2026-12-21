/**
 * Disease: the house plague and malaria risks, the plague spread around a plague house, the plague countdowns that
 * infect houses, and the disease messages posted to the player.
 * Original owners: game/simulation/Disease.c (CityHealthFindPlagueHouse, CityHealthChange, CityHealthPlagueSpread,
 * CityHealthSpreadPlague, CityHealthDecreasePlagueDistance, CityHealthPostDiseaseMessages, HouseSpreadMalaria),
 * game/building/HouseHealth.c (HouseUpdateHealth, the risk of one house).
 * Ticks: updateDisease runs in the monthly block right after the health step (runHealthStep, the non-shortcut
 * branch of the health rating). updateHouseHealth is the per-house step of the health rating (health.js updateHouse).
 * Infection, message posting and the nearest-terrain search come from `state.diseaseHooks`. The random generator
 * is `state.rng`. Map rows have a stride of 228 tiles.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";

/** Message ids posted for the disease events (ui/MessageIds.h). */
export const DiseaseMessage = Object.freeze({ Plague: 327, DiseaseStrikes: 326, Malaria: 328 });

/** Plague risk and malaria risk limits of a house (HouseHealth.c). */
const RISK_MIN = 0;
const RISK_MAX = 1000;
/** Health range (CityHealthChange). */
const HEALTH_MIN = 0;
const HEALTH_MAX = 100;
/** Plague spread box around a plague victim: two tiles each side (Disease.c). */
const PLAGUE_SPREAD_RADIUS = 2;
/** Largest plague radius of a spread (CityHealthSpreadPlague). */
const SPREAD_RADIUS_MAX = 4;
/** Health points per radius step, and the extra step of autumn (months 9, 10, 11). */
const HEALTH_PER_RADIUS = 20;
const AUTUMN_MONTHS = new Set([9, 10, 11]);
/** Row stride of the map grids. */
const GRID_STRIDE = 228;
/** Terrain flags used by the malaria search (TerrainFlags.h: Marshland, Water). */
const TERRAIN_MARSHLAND = 262144;
const TERRAIN_WATER = 4;
/** Malaria tuning: base bonus, the bonus on the hard setting and the difficulty ids (Disease.c, HouseHealth.c). */
const MALARIA_BONUS_BASE = 16;
const MALARIA_BONUS_HARD = 8;
const MALARIA_DIVISOR_HARD = 2;
const DIFFICULTY_EASY = 0;
const DIFFICULTY_HARD = 2;
const HEALTH_REFERENCE = 50;
const WATER_REFERENCE = 55;
/** Houses in the plague range are the house types from the crude hut to the palatial estate. */
const HOUSE_FIRST = BuildingType.HouseCrudeHut;
const HOUSE_LAST = BuildingType.HousePalatialEstate;
/** Lowest tile coordinate of the map. */
const MAP_MIN = 0;
/** Maximum buildings searched (BuildingRecordCount). */
const BUILDING_LIMIT = 4000;

/**
 * Clamps a value to the house risk range 0..1000.
 * @param {number} value risk value
 * @returns {number} the value within the range
 */
function clampRisk(value) {
  if (value < RISK_MIN) return RISK_MIN;
  return value > RISK_MAX ? RISK_MAX : value;
}

/**
 * Finds the house with the highest plague risk (CityHealthFindPlagueHouse). Only populated houses count; the first
 * house with the highest risk wins.
 * @param {Array<Object>} buildings building records by id
 * @param {number} highestId highest building id to scan
 * @returns {number} the house id, or 0 when no house qualifies
 */
export function findPlagueHouse(buildings, highestId) {
  let selected = 0;
  let greatestRisk = 0;
  for (let id = 1; id <= highestId; id += 1) {
    const b = buildings[id];
    if (b && b.state !== BuildingState.Unused && b.housePopulation !== 0 && b.houseSize !== 0 &&
        greatestRisk < b.housePlagueRisk) {
      selected = id;
      greatestRisk = b.housePlagueRisk;
    }
  }
  return selected;
}

/**
 * Adds an amount to a health value and clamps it to 0..100 (CityHealthChange).
 * @param {number} health current health
 * @param {number} amount change, may be negative
 * @returns {number} the new health
 */
export function changeHealth(health, amount) {
  const value = health + amount;
  if (value > HEALTH_MAX) return HEALTH_MAX;
  return value < HEALTH_MIN ? HEALTH_MIN : value;
}

/**
 * Infects a house through the host hook (`state.diseaseHooks.infectHouse`), when a hook is present.
 * @param {Object} state city state
 * @param {number} id house id
 * @returns {void}
 */
function infect(state, id) {
  const hooks = state.diseaseHooks || {};
  if (hooks.infectHouse) hooks.infectHouse(state, id);
}

/**
 * Whether a building can catch the plague: a populated house of the house types with no disease yet.
 * @param {Object} b building record
 * @returns {boolean} true when a plague spreads to the house
 */
function plagueTarget(b) {
  return b.state !== BuildingState.Unused && b.buildingType >= HOUSE_FIRST && b.buildingType <= HOUSE_LAST &&
    b.housePopulation !== 0 && b.houseDiseaseState === 0;
}

/**
 * Spreads a plague from a tile to the houses within two tiles (CityHealthPlagueSpread). Coordinates are clamped to
 * the map.
 * @param {Object} state city state with grids.buildingIds, buildings, mapWidth, mapHeight, mapOrigin
 * @param {number} x tile x of the plague victim
 * @param {number} y tile y of the plague victim
 * @returns {void}
 */
export function plagueSpread(state, x, y) {
  const left = Math.max(0, x - PLAGUE_SPREAD_RADIUS);
  const right = Math.min(state.mapWidth - 1, x + PLAGUE_SPREAD_RADIUS);
  const top = Math.max(0, y - PLAGUE_SPREAD_RADIUS);
  const bottom = Math.min(state.mapHeight - 1, y + PLAGUE_SPREAD_RADIUS);
  const origin = state.mapOrigin ?? 0;
  for (let row = top; row <= bottom; row += 1) {
    for (let column = left; column <= right; column += 1) {
      const id = state.grids.buildingIds[origin + row * GRID_STRIDE + column];
      const b = state.buildings[id];
      if (id !== 0 && b && plagueTarget(b)) infect(state, id);
    }
  }
}

/**
 * Sets a house as the malaria house of the turn (HouseSpreadMalaria): infects it and flags the malaria message.
 * @param {Object} state city state with malaria message fields
 * @param {number} id house id
 * @returns {void}
 */
export function spreadMalaria(state, id) {
  infect(state, id);
  state.malariaHouse = id;
  state.malariaPending = true;
}

/**
 * Spreads the plague from a plague house (CityHealthSpreadPlague): infects the house, flags the disease message,
 * and sets the countdown of every populated house within a radius of it. The radius falls with the city health,
 * grows by one in autumn and is at most four.
 * @param {Object} state city state with city.healthRating, month and buildings
 * @param {number} id plague house id
 * @returns {void}
 */
export function spreadPlague(state, id) {
  const source = state.buildings[id];
  infect(state, id);
  state.diseasePending = true;
  state.diseaseHouse = id;
  let radius = Math.trunc((HEALTH_MAX - state.city.healthRating) / HEALTH_PER_RADIUS);
  if (AUTUMN_MONTHS.has(state.month)) radius += 1;
  if (radius < 1) return;
  if (radius > SPREAD_RADIUS_MAX) radius = SPREAD_RADIUS_MAX;
  const left = Math.max(MAP_MIN, source.x - radius);
  const right = Math.min(state.mapWidth - 1, source.x + radius);
  const top = Math.max(MAP_MIN, source.y - radius);
  const bottom = Math.min(state.mapHeight - 1, source.y + radius);
  const origin = state.mapOrigin ?? 0;
  for (let row = top; row <= bottom; row += 1) {
    for (let column = left; column <= right; column += 1) {
      const target = state.grids.buildingIds[origin + row * GRID_STRIDE + column];
      const b = state.buildings[target];
      if (target !== 0 && b && b.state !== BuildingState.Unused && b.houseSize !== 0 && b.housePopulation !== 0) {
        const dx = Math.abs(column - source.x);
        const dy = Math.abs(row - source.y);
        b.houseDiseaseCountdown = dx > dy ? dx : dy;
      }
    }
  }
}

/**
 * Counts down the plague distance of every populated house and infects the houses whose countdown ends
 * (CityHealthDecreasePlagueDistance).
 * @param {Object} state city state with buildings and highestBuildingId
 * @returns {void}
 */
export function decreasePlagueDistance(state) {
  const last = Math.min(state.highestBuildingId ?? state.buildings.length - 1, BUILDING_LIMIT - 1);
  for (let id = 1; id <= last; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state === BuildingState.Unused || b.houseSize === 0 || b.housePopulation === 0) continue;
    let value = b.housePlagueDistance >>> 0;
    if (value !== 0) {
      value = (value - 1) >>> 0;
      b.housePlagueDistance = value | 0;
      if (value === 0) infect(state, id);
    }
  }
}

/**
 * Posts the pending disease messages (CityHealthPostDiseaseMessages) in the order plague, malaria, disease strikes.
 * Each posted flag is cleared. The message poster is `state.diseaseHooks.publishMessage(state, message, type, grid)`.
 * @param {Object} state city state with the pending flags and house ids
 * @returns {void}
 */
export function postDiseaseMessages(state) {
  const hooks = state.diseaseHooks || {};
  const events = [
    { flag: "plaguePending", house: "plagueHouse", message: DiseaseMessage.Plague },
    { flag: "malariaPending", house: "malariaHouse", message: DiseaseMessage.Malaria },
    { flag: "diseasePending", house: "diseaseHouse", message: DiseaseMessage.DiseaseStrikes },
  ];
  for (const event of events) {
    if (!state[event.flag]) continue;
    const b = state.buildings[state[event.house]];
    state.messagePopup = true;
    if (hooks.publishMessage && b) hooks.publishMessage(state, event.message, b.buildingType, b.gridOffset);
    state[event.flag] = false;
  }
}

/**
 * Runs the disease step of the monthly health block: counts down the plague distances and posts the disease
 * messages. Run only when the health rating is not on its shortcut, as HealthRatingLive.c does.
 * @param {Object} state city state
 * @returns {void}
 */
export function updateDisease(state) {
  decreasePlagueDistance(state);
  postDiseaseMessages(state);
}

/**
 * Computes the distance between a house and a point, truncated (DistanceTo with the native square root).
 * @param {Object} b house record
 * @param {number} x point x
 * @param {number} y point y
 * @returns {number} the whole-tile distance
 */
function distanceTo(b, x, y) {
  const dx = b.x - x;
  const dy = b.y - y;
  return Math.floor(Math.sqrt(dx * dx + dy * dy));
}

/**
 * Updates the plague and malaria risk of one house (HouseUpdateHealth). The plague risk rises by the model's
 * disease risk and the health shortfall; the malaria risk uses the nearest marshland and water distances and the
 * difficulty. With `recalculate` the distances are searched again; otherwise the stored distances are used.
 * The nearest-terrain search comes from `state.diseaseHooks.nearestTerrain(state, x, y, flag, radius)` which returns
 * `{x, y}` or null; the search radius is `state.diseaseHooks.searchRadius(state)` or the larger map side.
 * @param {Object} state city state with buildings, houseModels, city, difficulty, rng
 * @param {number} id house id
 * @param {boolean} recalculate true to search the water and marsh distances again
 * @returns {void}
 */
export function updateHouseHealth(state, id, recalculate) {
  const hooks = state.diseaseHooks || {};
  const b = state.buildings[id];
  const models = state.houseModels || [];
  const model = models[b.subtype] || {};
  const healthRating = state.city.healthRating;
  if (state.rng) state.rng.advance();

  b.housePlagueRisk = clampRisk(b.housePlagueRisk + (model.diseaseRisk ?? 0) + (HEALTH_REFERENCE - healthRating) * 2);

  let water;
  let road;
  let bonus = MALARIA_BONUS_BASE;
  let divisor = 1;
  if (recalculate) {
    const radius = hooks.searchRadius ? hooks.searchRadius(state) : Math.max(state.mapWidth ?? 0, state.mapHeight ?? 0);
    const marsh = hooks.nearestTerrain ? hooks.nearestTerrain(state, b.x, b.y, TERRAIN_MARSHLAND, radius) : null;
    water = marsh ? distanceTo(b, marsh.x, marsh.y) : radius;
    const wet = hooks.nearestTerrain ? hooks.nearestTerrain(state, b.x, b.y, TERRAIN_WATER, radius) : null;
    road = wet ? distanceTo(b, wet.x, wet.y) : radius;
    b.waterDistance = road;
    b.marshDistance = water;
  } else {
    water = b.marshDistance;
    road = b.waterDistance;
  }
  if (state.difficulty === DIFFICULTY_EASY) {
    road = 1;
  } else if (state.difficulty === DIFFICULTY_HARD) {
    bonus = MALARIA_BONUS_HARD;
    divisor = MALARIA_DIVISOR_HARD;
  }
  const value = (model.malariaRisk ?? 0) - healthRating + (WATER_REFERENCE - water) * 2 - road + bonus;
  b.houseMalariaRisk = clampRisk(b.houseMalariaRisk + Math.trunc(value / divisor));
}
