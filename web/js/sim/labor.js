/**
 * City labour: worker demand per category, allocation of the available workers, the senate unemployment figure,
 * the per-building labour share and the workers assigned to each building.
 * Original owners: game/city/Labor.c (CityLaborRebuildDemand, CityLaborAllocateCategories,
 * CityLaborRebuildBuildingShares, CityLaborAssignBuildings) and game/city/LaborUnemployment.c
 * (CityLaborUpdateUnemployment).
 * The static building data (category and workforce per building type, floodplain farms, resource permits, the
 * available workforce and the category priorities and weights) come from `state.laborConfig`, supplied by the host.
 * Without that config the labour steps are skipped.
 */
import { BuildingState, MessageDelaySlot, MESSAGE_DELAY_COUNT } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { adjustByPercentage, scaleValueToPercent, PERCENTAGE_SCALE_OK } from "./percentage.js";
import { smoothSenateUnemployment } from "./ratings.js";
import { updateFerryLinksOfLabor } from "./ferry.js";

/** Number of labour categories (LaborCategory array of CityLaborContext). */
export const LABOR_CATEGORY_COUNT = 10;
/** Categories with a priority rank and a weight (the loops over the first nine). */
const RANKED_CATEGORY_COUNT = 9;
/** Highest priority rank of the first allocation pass. */
const MAX_PRIORITY_RANK = 9;
/** Months before the shortage message can repeat (LaborUnemployment.c: WorkersMessageDelay). */
const WORKERS_MESSAGE_DELAY = 6;
/** Building groups that the second assignment pass skips by name (native group ids). */
const GROUP_TWO = 2;
const GROUP_THREE = 3;
const GROUP_EIGHT = 8;

/**
 * Wraps a value to a signed 32-bit integer (the native DWORD arithmetic).
 * @param {number} value any integer-valued number
 * @returns {number} the int32 value
 */
function int32(value) { return value | 0; }

/**
 * Stores a value as a signed 16-bit field (native WORD storage read back as int16).
 * @param {number} value integer value
 * @returns {number} the int16 value
 */
function int16(value) { return (value << 16) >> 16; }

/**
 * Reports whether a building record is an active building (state InUse).
 * @param {Object|undefined} building building record
 * @returns {boolean} true for an in-use building
 */
function isInUse(building) {
  return building !== undefined && building.state === BuildingState.InUse;
}

/**
 * Reads the highest building id of the state (the native highestBuildingId).
 * @param {Object} state city state
 * @returns {number} the highest id, 0 when there are no buildings
 */
function highestBuildingId(state) {
  return state.highestBuildingId ?? Math.max(0, state.buildings.length - 1);
}

/**
 * Reads the prevPartBuildingId flag of a building (native BuildingFlag38, nonzero means a second part).
 * @param {Object} building building record
 * @returns {boolean} true when the flag is set
 */
function hasFlag38(building) {
  return (building.prevPartBuildingId ?? 0) !== 0;
}

/**
 * Creates the ten empty category records of one labour pass.
 * @param {Object} config labour config with the priorities of the first nine categories
 * @returns {{demand:number, allocated:number, covered:number, buildingCount:number, priority:number}[]} categories
 */
function newCategories(config) {
  return Array.from({ length: LABOR_CATEGORY_COUNT }, (_, i) => ({
    demand: 0,
    allocated: 0,
    covered: 0,
    buildingCount: 0,
    priority: i < RANKED_CATEGORY_COUNT ? (config.priorities?.[i] ?? 0) : 0,
  }));
}

/**
 * The category records of a labour pass with every count cleared. The native categories are part of the city record, which
 * the walker phrases, the advisors and the saved game read too; the priorities of the record stay.
 * @param {Object} state city state with laborConfig
 * @returns {Object[]} the records of state.city.laborCategories, or new ones when the city has none
 */
function clearedCategories(state) {
  const records = state.city?.laborCategories;
  if (records?.length !== LABOR_CATEGORY_COUNT) return newCategories(state.laborConfig);
  for (const record of records) Object.assign(record, { demand: 0, allocated: 0, covered: 0, buildingCount: 0 });
  return records;
}

/**
 * Builds the worker demand of every category from the houses covered by each building (CityLaborRebuildDemand).
 * The categories are the records of the city, also reachable as state.laborCategories.
 * @param {Object} state city state with laborConfig
 */
export function rebuildLaborDemand(state) {
  const config = state.laborConfig;
  const categories = clearedCategories(state);
  const bound = highestBuildingId(state);
  for (let id = 1; id <= bound; id += 1) {
    const building = state.buildings[id];
    if (!isInUse(building)) continue;
    let group = config.categoryOf(building.buildingType);
    if (group === 0 && config.isFloodplainFarm(state, id)) group = -1;
    building.laborCategory = group & 255;
    if (group < 0) continue;
    if (group === GROUP_THREE && hasFlag38(building)) continue;
    if ((group === 0 || group === 1) && config.resourcePermitted(state, id)) continue;
    const covered = building.housesCovered ?? 0;
    if (covered <= 0) continue;
    const category = categories[group];
    category.demand = int32(category.demand + config.laborersOf(building.buildingType));
    category.covered = int32(category.covered + covered);
    category.buildingCount = int32(category.buildingCount + 1);
  }
  state.laborCategories = categories;
}

/**
 * Shares the available workers over the categories by priority and weight (CityLaborAllocateCategories).
 * Sets city.laborEmployed, city.laborUnfilled, city.laborFreeWorkers and city.unemploymentRate.
 * @param {Object} state city state with laborCategories and laborConfig
 * @returns {number} PERCENTAGE_SCALE_OK when the unemployment rate was set, otherwise the scale status
 */
export function allocateLaborCategories(state) {
  const config = state.laborConfig;
  const city = state.city;
  const categories = state.laborCategories;
  for (const category of categories) category.allocated = 0;
  let total = 0;
  for (const category of categories) total = int32(total + category.demand);
  let unfilled = 0;
  const available = int32(config.availableWorkers(state));
  let left = available;
  let employed;
  if (total > left) {
    for (let rank = 1; rank <= MAX_PRIORITY_RANK; rank += 1) {
      for (let i = 0; i < RANKED_CATEGORY_COUNT; i += 1) {
        const category = categories[i];
        if (category.priority !== rank) continue;
        const take = Math.min(category.demand, left);
        category.allocated = take;
        left = int32(left - take);
        break;
      }
      if (left <= 0) break;
    }
    let round = 1;
    if (available > 1) {
      while (left > 0) {
        for (let i = 0; i < RANKED_CATEGORY_COUNT; i += 1) {
          const weight = config.weights[i];
          const category = categories[weight.category];
          if (category.priority !== 0) continue;
          const current = category.allocated;
          const space = int32(category.demand - current);
          if (space <= 0) continue;
          let take = weight.weight;
          if (take > left) take = left;
          if (take > space) take = space;
          left = int32(left - take);
          category.allocated = int32(current + take);
          if (left <= 0) break;
        }
        if (left <= 0) break;
        round += 1;
        if (round >= available) break;
      }
    }
    employed = available;
    for (let i = 0; i < RANKED_CATEGORY_COUNT; i += 1) {
      unfilled = int32(unfilled + int32(categories[i].demand - categories[i].allocated));
    }
  } else {
    for (const category of categories) category.allocated = category.demand;
    employed = total;
  }
  city.laborUnfilled = unfilled;
  city.laborEmployed = employed;
  city.laborFreeWorkers = int32(available - employed);
  const percentage = scaleValueToPercent(city.laborFreeWorkers, available);
  if (percentage.status !== PERCENTAGE_SCALE_OK) return percentage.status;
  city.unemploymentRate = percentage.value;
  return PERCENTAGE_SCALE_OK;
}

/**
 * Allocates the workers, smooths the senate unemployment figure and posts the worker shortage message once the
 * scenario has started (CityLaborUpdateUnemployment). Message posting uses config.postEmployeesNeeded(state).
 * @param {Object} state city state with laborCategories and laborConfig
 */
export function updateLaborUnemployment(state) {
  const city = state.city;
  const priorUnfilled = city.laborUnfilled;
  allocateLaborCategories(state);
  const shortageStarted = smoothSenateUnemployment(city, priorUnfilled);
  const startYear = state.scenario?.startYear;
  if (shortageStarted && startYear !== undefined && startYear <= state.year &&
      (state.messageDelays?.[MessageDelaySlot.workers] ?? 0) < 1) {
    state.messageDelays ??= new Int32Array(MESSAGE_DELAY_COUNT);
    state.messageDelays[MessageDelaySlot.workers] = WORKERS_MESSAGE_DELAY;
    state.laborConfig.postEmployeesNeeded?.(state);
  }
}

/**
 * Sets the labour share of every building from the houses it covers (CityLaborRebuildBuildingShares). The native
 * ScaleValueToPercent(100, count) call of category 8 has no effect and is omitted.
 * @param {Object} state city state with laborCategories and laborConfig
 */
export function rebuildBuildingShares(state) {
  const config = state.laborConfig;
  const categories = state.laborCategories;
  const bound = highestBuildingId(state);
  for (let id = 1; id <= bound; id += 1) {
    const building = state.buildings[id];
    if (!isInUse(building)) continue;
    const group = config.categoryOf(building.buildingType);
    if (group === 0) {
      if (config.isFloodplainFarm(state, id)) continue;
    } else if (group === GROUP_THREE) {
      if (hasFlag38(building)) continue;
    } else if (group < 0) {
      continue;
    }
    building.laborShare = 0;
    const denominator = categories[group].covered;
    const covered = building.housesCovered ?? 0;
    if (covered !== 0) {
      building.laborShare = int16(scaleValueToPercent(int32(covered * 100), denominator).value);
    }
  }
}

/**
 * Assigns the workers of the allocated categories to the buildings in two passes (CityLaborAssignBuildings).
 * The first pass gives each building its share of the category allocation, the second fills the remaining gaps.
 * @param {Object} state city state with laborCategories and laborConfig
 */
export function assignBuildingWorkers(state) {
  const config = state.laborConfig;
  const categories = state.laborCategories;
  const bound = highestBuildingId(state);
  const left = Array.from({ length: LABOR_CATEGORY_COUNT }, (_, i) => (categories[i].allocated < categories[i].demand ? 1 : 0));
  for (let id = 1; id <= bound; id += 1) {
    const building = state.buildings[id];
    if (!isInUse(building)) continue;
    const group = config.categoryOf(building.buildingType);
    if ((group === 0 || group === 1) && config.isFloodplainFarm(state, id)) continue;
    if (group < 0 || (group === GROUP_THREE && hasFlag38(building))) continue;
    building.numWorkers = 0;
    const type = building.buildingType;
    if (group === 0 || group === 1) {
      if (config.resourcePermitted(state, id)) continue;
    } else if (group === GROUP_TWO) {
      if ((type === BuildingType.Bandstand || type === BuildingType.Booth || type === BuildingType.Pavilion) &&
          hasFlag38(building)) continue;
    } else if (group === GROUP_EIGHT) {
      if ((type === BuildingType.Weaponsmith || type === BuildingType.ChariotMaker) &&
          config.resourcePermitted(state, id)) continue;
    }
    const share = building.laborShare ?? 0;
    if (share <= 0) continue;
    const cached = left[group];
    const maximum = config.laborersOf(type);
    if (cached === 0) {
      building.numWorkers = int16(maximum);
    } else {
      let amount = Math.trunc(adjustByPercentage(categories[group].allocated, share) / 100);
      if (amount >= maximum) amount = maximum;
      building.numWorkers = int16(amount);
      left[group] = int32(cached + amount);
    }
  }
  for (let i = 0; i < LABOR_CATEGORY_COUNT; i += 1) if (left[i] !== 0) left[i] = int32(left[i] - 1);
  for (let i = 0; i < LABOR_CATEGORY_COUNT; i += 1) {
    const allocated = categories[i].allocated;
    left[i] = left[i] < allocated ? int32(allocated - left[i]) : 0;
  }
  for (let id = 1; id <= bound; id += 1) {
    const building = state.buildings[id];
    if (!isInUse(building)) continue;
    const group = config.categoryOf(building.buildingType);
    if (group === 0) {
      if (config.isFloodplainFarm(state, id)) continue;
    } else if (group < 0 || group === GROUP_EIGHT) {
      continue;
    } else if (group === GROUP_TWO && hasFlag38(building)) {
      continue;
    }
    if ((group === 0 || group === 1) && config.resourcePermitted(state, id)) continue;
    const share = building.laborShare ?? 0;
    if (share <= 0 || left[group] === 0) continue;
    const workers = building.numWorkers ?? 0;
    const maximum = config.laborersOf(building.buildingType);
    if (workers >= maximum) continue;
    const needed = int32(maximum - workers);
    if (needed > left[group]) {
      building.numWorkers = int16(int32(workers + left[group]));
      left[group] = 0;
    } else {
      building.numWorkers = int16(int32(workers + needed));
      left[group] = int32(left[group] - needed);
    }
  }
  // Native Labor.c ends with the ferry pass: the crossings of staffed landings cost 1, the others 3 and release their queues.
  if (state.grids) updateFerryLinksOfLabor(state, state.grids);
}

/**
 * Runs the labour demand step (TickStepLaborDemand). Skipped without state.laborConfig or state.city.
 * @param {Object} state city state
 */
export function runLaborDemandStep(state) {
  if (!state.laborConfig || !state.city) return;
  rebuildLaborDemand(state);
}

/**
 * Runs the unemployment step (TickStepUnemployment). Needs the demand of runLaborDemandStep first.
 * @param {Object} state city state
 */
export function runLaborUnemploymentStep(state) {
  if (!state.laborConfig || !state.city || !state.laborCategories) return;
  updateLaborUnemployment(state);
}

/**
 * Runs the labour share step (TickStepLaborShares).
 * @param {Object} state city state
 */
export function runLaborSharesStep(state) {
  if (!state.laborConfig || !state.laborCategories) return;
  rebuildBuildingShares(state);
}

/**
 * Runs the worker assignment step (TickStepLaborAssign).
 * @param {Object} state city state
 */
export function runLaborAssignStep(state) {
  if (!state.laborConfig || !state.city || !state.laborCategories) return;
  assignBuildingWorkers(state);
}
