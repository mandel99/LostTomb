/**
 * Industry production: the progress of workshops and raw-material buildings, the start of a new production cycle,
 * the crop image cycle of native crops and the month schedule of the farm and quarry seasons.
 * Original owners: game/simulation/IndustryProduction.c (IndustryHasProducedResource, IndustryStartNewProduction,
 * NativeCropsAdvance, IndustryUpdateMonthSchedule), game/building/IndustryProduction.c (IndustryProductionUpdate).
 * Tick: IndustryProductionUpdate runs in the production phase (20, TickStepProduction), before vegetation.
 * The farm growth of a farm is run from the same loop (farmGrow), as the native productionPaused gate does.
 * Building models (laborers) and temple upgrades come from `state.buildingModels` and `state.industryHooks`.
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { BuildingState, WalkerState } from "./cityState.js";
import { farmGrow, isFarmType, isFloodplainFarm } from "./farms.js";
import { spawnCartPusher } from "./cargoWalkers.js";
import { WalkerTypeNumber } from "./walkerImages.js";

/** Progress needed for one input (IndustryProgressPerInput). */
export const PROGRESS_PER_INPUT = 200;
/** Input load taken per cycle (IndustryInputLoad) and the straw load of brickworks (IndustryStrawLoad). */
export const INPUT_LOAD = 100;
export const STRAW_LOAD = 25;
/** Progress caps: 200 for a raw input building, 400 for a workshop with an input (IndustryProduction.c). */
const PROGRESS_CAP_RAW = 200;
const PROGRESS_CAP_WORKSHOP = 400;
/** Stock needed before the workshop runs (building/IndustryProduction.c: 100, brickworks 25). */
const INPUT_NEEDED = 100;
const BRICKWORKS_INPUT_NEEDED = 25;
/** Native crops cycle through five images (NativeCropsAdvance). */
const NATIVE_CROPS_STAGES = 5;
/** Number of building records scanned (BuildingRecordCount). */
const BUILDING_LIMIT = 4000;
/** Temple complex god group that speeds up industry (group 2). */
const TEMPLE_SPEED_GROUP = 2;
/** Load a producer sends with its cart pusher (payload 100 in WalkerGenerationLive.c Industry). */
const INDUSTRY_LOAD = 100;

/**
 * Wraps a value to a signed 16-bit integer (native int16 store).
 * @param {number} value integer value
 * @returns {number} the int16 value
 */
function int16(value) { return ((value + 32768) & 65535) - 32768; }

/**
 * Whether a building record has produced enough progress for a new cycle (IndustryHasProducedResource).
 * @param {Array<Object>} buildings building records by id
 * @param {number} id building id
 * @returns {boolean} true when the progress covers one input per input stock
 */
export function industryHasProducedResource(buildings, id) {
  const b = buildings[id];
  const required = PROGRESS_PER_INPUT + (b.subtype !== 0 ? PROGRESS_PER_INPUT : 0);
  return b.farmProgress >= required;
}

/**
 * Starts a new production cycle: resets the progress and takes the input load from the first and second stocks
 * (IndustryStartNewProduction). Brickworks take the straw load from the second stock.
 * @param {Object} state city state with buildings
 * @param {number} id building id
 * @returns {void}
 */
export function startNewProduction(state, id) {
  const b = state.buildings[id];
  b.farmProgress = 0;
  if (b.subtype !== 0 && b.storedAmount !== 0) {
    b.storedAmount = int16(b.storedAmount - INPUT_LOAD);
  }
  if (b.secondaryResourceModel !== 0 && b.secondaryInputStock !== 0) {
    const load = b.buildingType === BuildingType.Brickworks ? STRAW_LOAD : INPUT_LOAD;
    b.secondaryInputStock = int16(b.secondaryInputStock - load);
  }
}

/**
 * Advances the image of a native crops building one stage and writes it to the image grid (NativeCropsAdvance).
 * @param {Object} state city state; grids.images receives the image id
 * @param {number} id building id
 * @param {number} cropImageBase image id of stage 0
 * @returns {void}
 */
export function nativeCropsAdvance(state, id, cropImageBase) {
  const b = state.buildings[id];
  b.farmProgress = int16(b.farmProgress + 1);
  if (b.farmProgress >= NATIVE_CROPS_STAGES) b.farmProgress = 0;
  if (state.grids && state.grids.images) {
    state.grids.images[b.gridOffset] = cropImageBase + b.farmProgress;
  }
}

/**
 * Updates the month schedule of the seasonal producers (IndustryUpdateMonthSchedule). A row is switched on in its
 * month and off in the month before it. Does nothing in alternate mode. Mirrors the native loop, including the
 * restart of the row index after a row is switched off.
 * @param {Array<number>} schedule 10 flags, set to 1 in a row's month and 0 in the month before
 * @param {Array<Array<number>>} months 10 rows of 4 months, -1 ends a row
 * @param {number} currentMonth month 0..11
 * @param {number} alternateMode nonzero leaves the schedule as it is
 * @returns {void}
 */
export function updateMonthSchedule(schedule, months, currentMonth, alternateMode) {
  if (alternateMode !== 0) return;
  const previous = ((currentMonth - 1) | 0) % 11;
  let row = 0;
  while (row < 10) {
    let column = 0;
    while (column < 4) {
      const month = months[row][column];
      if (month === previous && schedule[row] !== 0) {
        schedule[row] = 0;
        row = 0;
      } else {
        if (month === -1) break;
        if (month === currentMonth) {
          schedule[row] = 1;
          break;
        }
      }
      column += 1;
    }
    row += 1;
  }
}

/**
 * Whether the temple complex of the player speeds up industry (TempleComplexSpeedsIndustry). The complex must be
 * placed and belong to group 2 (`state.industryHooks.godGroup`).
 * @param {Object} state city state with city.templeComplexPlaced and city.templeComplexBuildingId
 * @returns {boolean} true when production is sped up
 */
function templeSpeedsIndustry(state) {
  const hooks = state.industryHooks || {};
  const god = state.city.templeComplexBuildingId;
  return state.city.templeComplexPlaced !== 0 && !!hooks.godGroup && hooks.godGroup(state, god) === TEMPLE_SPEED_GROUP;
}

/** Building types whose progress is sped up by the temple complex (first list). */
const TEMPLE_SPEED_FIRST = new Set([
  BuildingType.Shipwright, BuildingType.ClayPit, BuildingType.Weaver, BuildingType.Jeweler,
  BuildingType.GoldMine, BuildingType.GemstoneMine, BuildingType.CopperMine,
]);
/** Building types sped up by a temple upgrade of level 1 (second list). */
const TEMPLE_SPEED_SECOND = new Set([
  BuildingType.StoneQuarry, BuildingType.LimestoneQuarry, BuildingType.CarpentersGuild,
  BuildingType.BricklayersGuild, BuildingType.StonemasonsGuild, BuildingType.Brickworks,
  BuildingType.GraniteQuarry, BuildingType.SandstoneQuarry, BuildingType.ArtisansGuild,
]);

/**
 * Harvest months of the farm crops, four per crop row and -1 for none (native farmHarvestMonths, the table after the
 * first four words of farmHarvestBacking in MissionSceneProgram.c).
 */
export const FARM_HARVEST_MONTHS = Object.freeze([
  [1, 7, -1, -1], [11, -1, -1, -1], [4, 0, -1, -1], [3, -1, -1, -1], [5, 10, -1, -1],
  [3, -1, -1, -1], [-1, -1, -1, -1], [8, -1, -1, -1], [2, 6, -1, -1], [11, -1, -1, -1],
]);

/**
 * Runs the production progress of every in-use building for one tick (IndustryProductionUpdate). It first updates the
 * harvest schedule of the farms (native ProductionPrepareFarms: the month schedule with the day as its alternate mode,
 * so only day 0 changes it) into state.cropHarvestEnabled. Floodplain farms
 * take their laborers from the assigned walkers; a farm's paused progress comes from its farm growth.
 * @param {Object} state city state with buildings, buildingModels, city and optional highestBuildingId
 * @returns {void}
 */
export function updateIndustry(state) {
  state.cropHarvestEnabled ??= new Array(FARM_HARVEST_MONTHS.length).fill(0);
  updateMonthSchedule(state.cropHarvestEnabled, FARM_HARVEST_MONTHS, state.month ?? 0, state.day ?? 0);
  const hooks = state.industryHooks || {};
  const models = state.buildingModels || [];
  const last = Math.min(state.highestBuildingId ?? state.buildings.length - 1, BUILDING_LIMIT - 1);
  for (let id = 1; id <= last; id += 1) {
    const b = state.buildings[id];
    if (!b) continue;
    const type = b.buildingType;
    if (b.state !== BuildingState.InUse || b.resourceId === ResourceId.ResourceNone) {
      if (type === BuildingType.CarpentersGuild && b.state !== BuildingState.Unused && b.numWorkers > 0 &&
          (b.subtype === 0 || b.storedAmount > 0)) {
        b.farmProgress = int16(b.farmProgress + b.numWorkers);
        if (b.farmProgress > PROGRESS_CAP_WORKSHOP) b.farmProgress = PROGRESS_CAP_WORKSHOP;
      }
      continue;
    }
    const floodplainFarm = isFloodplainFarm(state, id);
    if (floodplainFarm) {
      const blocked = hooks.resourceBlocked ? !!hooks.resourceBlocked(state, id) : false;
      const laborers = models[type]?.laborers ?? 0;
      b.numWorkers = b.assignedWalkerCount !== 0 && !blocked ? laborers : 0;
    }
    if (b.housesCovered < 1 && !floodplainFarm) continue;
    if (b.numWorkers <= 0 || (b.subtype !== 0 && b.storedAmount < INPUT_NEEDED)) continue;
    const secondaryNeeded = type !== BuildingType.Brickworks ? INPUT_NEEDED : BRICKWORKS_INPUT_NEEDED;
    if (b.secondaryResourceModel !== 0 && b.secondaryInputStock < secondaryNeeded) continue;
    if (b.industryCurseDays !== 0) {
      b.industryCurseDays -= 1;
      continue;
    }
    if (b.industryPauseDays !== 0) b.industryPauseDays -= 1;
    /* Native productionPaused is FarmGrow: a farm grows here and its progress stays paused. */
    const paused = farmGrow(state, id);
    if (paused === 0) b.farmProgress = int16(b.farmProgress + b.numWorkers);

    if (TEMPLE_SPEED_FIRST.has(type)) {
      if (templeSpeedsIndustry(state)) b.farmProgress = int16(b.farmProgress + Math.trunc(b.numWorkers / 2));
    } else if (TEMPLE_SPEED_SECOND.has(type)) {
      const god = state.city.templeComplexBuildingId;
      if (templeSpeedsIndustry(state) && hooks.templeUpgradePresent && hooks.templeUpgradePresent(state, god, 1)) {
        b.farmProgress = int16(b.farmProgress + Math.trunc(b.numWorkers / 2));
      }
    }
    if (!isFarmType(type)) {
      const limit = b.subtype !== 0 ? PROGRESS_CAP_WORKSHOP : PROGRESS_CAP_RAW;
      if (b.farmProgress > limit) b.farmProgress = limit;
    }
  }
  spawnIndustryDeliveries(state);
}

/**
 * Whether a building already has a cart pusher out for it (the walker slot of the building is alive).
 * @param {Object} state city state with walkers
 * @param {Object} b producer record
 * @returns {boolean} true when the slot holds a live cart pusher
 */
export function hasLiveDelivery(state, b) {
  const walker = state.walkers?.[b.walkerId];
  return !!walker && walker.type === WalkerTypeNumber.cartPusher && walker.state !== WalkerState.Dead &&
    walker.state !== WalkerState.Unused;
}

/**
 * Starts the delivery of every producer that has finished a cycle (native Industry walker generation): the cycle
 * restarts and a cart pusher carrying one full load leaves the producer for a workshop or a storage yard. Farms
 * are harvested elsewhere and are skipped. Runs at the end of updateIndustry.
 * @param {Object} state city state with buildings, walkers and highestBuildingId
 * @returns {void}
 */
export function spawnIndustryDeliveries(state) {
  if (!state.walkers) return;
  const last = Math.min(state.highestBuildingId ?? state.buildings.length - 1, BUILDING_LIMIT - 1);
  for (let id = 1; id <= last; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || b.resourceId === ResourceId.ResourceNone) continue;
    if (isFarmType(b.buildingType) || !b.hasRoadAccess || hasLiveDelivery(state, b)) continue;
    if (!industryHasProducedResource(state.buildings, id)) continue;
    startNewProduction(state, id);
    const walkerId = spawnCartPusher(state, b, b.resourceId, INDUSTRY_LOAD);
    if (walkerId) b.walkerId = walkerId;
  }
}
