/**
 * Farms: the crop growth of a farm building, the harvest loads of a farm on harvest days (day 0 and day 7) and the
 * food storage warning for floodplain farms.
 * Original owners: game/building/FarmGrowth.c (FarmGrow), game/building/FarmHarvest.c (FarmHarvestLoads and
 * FarmWarnFoodStorage), game/simulation/FarmInitialization.c (the maximum farm progress of 2000).
 * Ticks: farm growth runs inside the production step (phase 20, through updateIndustry); the harvest loads are read
 * by the delivery walker generation (phase 31) through updateFarms. Map, food and walker operations come from
 * `state.farmHooks`; without a hook the operation is skipped and the value defaults to zero.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState, WalkerState } from "./cityState.js";
import { startNewProduction } from "./industry.js";

/** Farm progress limit (FarmInitialization.c: FarmMaxProgressInitialize). */
export const FARM_MAX_PROGRESS = 2000;
/** Harvest days of the year (FarmHarvest.c: day 0 and day 7). */
const HARVEST_DAY = 0;
const HARVEST_DAY_ALT = 7;
/** Fertility cost of a harvest, with water access and without it (FarmHarvest.c). */
const FERTILITY_COST_WATER = 50;
const FERTILITY_COST_DRY = 80;
/** Loads per growth percent (growthPercentage << 3). */
const LOADS_SHIFT = 3;
/** Flood state of the flood imminent warning (FloodStateIds.h: FloodStateImminent). */
const FLOOD_IMMINENT = 1;
/** Walker action states that keep a laborer on the ferry (FarmHarvest.c: WalkerOnFerry, WalkerWaitForFerry). */
const WALKER_ON_FERRY = 6;
const WALKER_WAIT_FOR_FERRY = 7;
/** Walker type of the farm laborer (walker/WalkerTypeIds.h: Laborer). */
const LABORER_WALKER_TYPE = 85;
/** Terrain flag of a floodplain tile (TerrainFlagFloodplain), used when no hook decides the floodplain. */
const TERRAIN_FLOODPLAIN = 65536;
/** Warning messages of the food storage check (FarmHarvest.c: WarningBuildGranary, WarningBuildGranaries). */
const WARNING_BUILD_GRANARY = 204;
const WARNING_BUILD_GRANARIES = 205;
/** Stored food thresholds of the warning (FarmWarnFoodStorage). */
const GAP_BUILD_GRANARIES = 3200;
const GAP_BUILD_GRANARY = 50;
const EXPECTED_FLOOR = 800;
/** Building record count (BuildingRecordCount). */
const BUILDING_LIMIT = 4000;

/**
 * Crop row of each farm building type (FarmHarvest.c switch). Farm types are the keys.
 * The crop row indexes the harvest-enabled table; row 6 is not used by any farm.
 */
export const CROP_ROW = Object.freeze({
  [BuildingType.BarleyFarm]: 0,
  [BuildingType.FlaxFarm]: 1,
  [BuildingType.GrainFarm]: 2,
  [BuildingType.LettuceFarm]: 3,
  [BuildingType.PomegranatesFarm]: 4,
  [BuildingType.ChickpeasFarm]: 5,
  [BuildingType.FigFarm]: 7,
  [BuildingType.ReedGatherer]: 8,
  [BuildingType.HennaFarm]: 9,
});

/**
 * Whether a building type is a farm (the types of the crop table).
 * @param {number} type building type
 * @returns {boolean} true for farm types
 */
export function isFarmType(type) {
  return Object.prototype.hasOwnProperty.call(CROP_ROW, type);
}

/**
 * Wraps a value to a signed 16-bit integer (native int16 store).
 * @param {number} value integer value
 * @returns {number} the int16 value
 */
function int16(value) { return ((value + 32768) & 65535) - 32768; }

/**
 * Whether a building is a farm and in use by the city.
 * @param {Object} state city state
 * @param {number} id building id
 * @returns {boolean} true for an in-use farm building
 */
function isFarmBuilding(state, id) {
  const b = state.buildings[id];
  return !!b && isFarmType(b.buildingType);
}

/**
 * Whether a building stands on floodplain. Uses the floodplain hook, or the terrain flag of its grid tile.
 * @param {Object} state city state
 * @param {number} id building id
 * @returns {boolean} true on floodplain
 */
function onFloodplain(state, id) {
  const hooks = state.farmHooks || {};
  if (hooks.isOnFloodplain) return !!hooks.isOnFloodplain(state, id);
  const b = state.buildings[id];
  const terrain = state.grids && state.grids.terrain;
  return !!terrain && (terrain[b.gridOffset] & TERRAIN_FLOODPLAIN) !== 0;
}

/**
 * Whether a building is a farm standing on floodplain (BuildingIsFloodplainFarm).
 * @param {Object} state city state
 * @param {number} id building id
 * @returns {boolean} true for a floodplain farm
 */
export function isFloodplainFarm(state, id) {
  return isFarmBuilding(state, id) && onFloodplain(state, id);
}

/**
 * Grows one farm by its capacity for the tick (native FarmGrow). A farm under an industry curse only counts down.
 * @param {Object} state city state; farmHooks.farmCapacity(state, id, 0) gives the food growth
 * @param {number} id building id
 * @returns {number} 1 when the building is a farm (the production step reads it as paused), otherwise 0
 */
export function farmGrow(state, id) {
  if (!isFarmBuilding(state, id)) return 0;
  const b = state.buildings[id];
  const hooks = state.farmHooks || {};
  if (b.industryCurseDays) {
    b.industryCurseDays = (b.industryCurseDays - 1) & 255;
    return 1;
  }
  const growth = hooks.farmCapacity ? hooks.farmCapacity(state, id, 0) : 0;
  if (growth) {
    b.farmProgress = int16(b.farmProgress + growth);
    const maximum = state.farmMaxProgress ?? FARM_MAX_PROGRESS;
    if (b.farmProgress > maximum) b.farmProgress = int16(maximum);
  }
  if (hooks.placeFarm) hooks.placeFarm(state, id);
  return 1;
}

/**
 * Harvest loads a farm delivers on a harvest day (native FarmHarvestLoads). Floodplain farms harvest only while the
 * flood is imminent; other farms harvest on day 0 when their crop is enabled.
 * @param {Object} state city state with day, flood, cropHarvestEnabled (by crop row), walkers, buildings
 * @param {number} id building id
 * @returns {number} loads delivered, 0 when the farm does not harvest now
 */
export function farmHarvestLoads(state, id) {
  if (state.day !== HARVEST_DAY && state.day !== HARVEST_DAY_ALT) return 0;
  const building = state.buildings[id];
  const hooks = state.farmHooks || {};
  const crop = isFarmBuilding(state, id) ? CROP_ROW[building.buildingType] : -1;
  const floodplain = onFloodplain(state, id);
  if (floodplain) {
    if (!state.flood || state.flood.state !== FLOOD_IMMINENT) return 0;
  } else if (!(state.cropHarvestEnabled && state.cropHarvestEnabled[crop]) || state.day !== HARVEST_DAY) {
    return 0;
  }

  let loads = (hooks.growthPercentage ? hooks.growthPercentage(state, id) : 0) << LOADS_SHIFT;
  startNewProduction(state, id);
  if (hooks.placeFarm) hooks.placeFarm(state, id);
  const water = hooks.hasWaterAccess ? !!hooks.hasWaterAccess(state, id) : false;
  if (hooks.reduceFertility) hooks.reduceFertility(state, id, water ? FERTILITY_COST_WATER : FERTILITY_COST_DRY);
  if (floodplain) {
    if (state.osirisDoubleFarmYield) {
      loads *= 2;
      state.osirisDoubleYieldUsed = true;
    }
    building.farmLaborDays = 0;
    building.numWorkers = 0;
    const walkerId = building.farmLaborerId;
    if (walkerId) {
      const walker = state.walkers[walkerId];
      if (walker && walker.state !== WalkerState.Dead && walker.type === LABORER_WALKER_TYPE &&
          walker.actionState !== WALKER_ON_FERRY && walker.actionState !== WALKER_WAIT_FOR_FERRY && hooks.laborerFindWork) {
        hooks.laborerFindWork(state, walkerId);
      }
      building.farmLaborerId = 0;
    }
  }
  return loads;
}

/**
 * Harvest pass of the delivery walker generation (phase 31): every in-use farm is asked for its harvest loads.
 * The caller creates a delivery for each entry with loads, as WalkerGenerationLive.c does per building.
 * @param {Object} state city state
 * @returns {Array<{buildingId: number, loads: number}>} farms that deliver this tick, in building order
 */
export function updateFarms(state) {
  const out = [];
  const last = Math.min(state.highestBuildingId ?? state.buildings.length - 1, BUILDING_LIMIT - 1);
  for (let id = 1; id <= last; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !isFarmBuilding(state, id)) continue;
    const loads = farmHarvestLoads(state, id);
    if (loads) out.push({ buildingId: id, loads });
  }
  return out;
}

/**
 * Food storage warning for floodplain farms (native FarmWarnFoodStorage). Sums the expected harvest of floodplain
 * farms and the first food word of the granaries; warns when the harvest outgrows the storage.
 * The expected amount is floored at 800 as the native does; barley, flax and henna farms are skipped.
 * @param {Object} state city state; farmHooks.expectedProduce(state, id, 1), growthPercentage, showWarning(state, id)
 * @returns {void}
 */
export function warnFoodStorage(state) {
  const hooks = state.farmHooks || {};
  let produced = 0;
  let stored = 0;
  const last = Math.min(state.highestBuildingId ?? state.buildings.length - 1, BUILDING_LIMIT - 1);
  for (let id = 1; id <= last; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    if (isFloodplainFarm(state, id)) {
      const produce = hooks.expectedProduce ? hooks.expectedProduce(state, id, 1) : 0;
      const growth = hooks.growthPercentage ? hooks.growthPercentage(state, id) : 0;
      let amount = (produce + growth) * 8;
      if (amount < EXPECTED_FLOOR) amount = EXPECTED_FLOOR;
      if (b.buildingType === BuildingType.BarleyFarm || b.buildingType === BuildingType.FlaxFarm ||
          b.buildingType === BuildingType.HennaFarm) continue;
      if (state.osirisDoubleFarmYield) amount *= 2;
      produced += amount;
    } else if (b.buildingType === BuildingType.Granary || b.buildingType === BuildingType.GranaryUp) {
      stored += (b.granaryFood ? b.granaryFood[0] : 0) | 0;
    }
  }
  const gap = produced - stored;
  if (gap > GAP_BUILD_GRANARIES) {
    if (hooks.showWarning) hooks.showWarning(state, WARNING_BUILD_GRANARIES);
  } else if (gap > GAP_BUILD_GRANARY) {
    if (hooks.showWarning) hooks.showWarning(state, WARNING_BUILD_GRANARY);
  }
}
