/**
 * Food supply: the granary and house stocks of the city, the monthly food consumption of the houses and the
 * granary candidates for the distribution of stock.
 * Original owners: game/city/FoodSupply.c (CityRebuildFood, CityUpdateFood), game/population/HouseFoodConsumption.c
 * (HouseFoodConsumption) and game/commerce/GranarySupply.c (GranarySupplyCalculate).
 * Ticks: GranarySupply in phase 8, the food rebuild in phase 17 (runFoodStep); the house consumption in the monthly
 * block (runHouseFoodStep). Building and storage tables, the road access test, the consumption rate, the food
 * resource list and the house food models come from `state.foodConfig`, supplied by the host. Without that config
 * the food steps are skipped. The tutorial flags of CityRebuildFood are set through tutorialFlags.js.
 */
import { BuildingState } from "./cityState.js";
import { setTutorialFlag, tutorialIsDue } from "./tutorialFlags.js";

/** Tutorial rules of the stored game meat and figs, the rule that must be set first, and the amounts (native CityRebuildFood). */
const TUTORIAL_GAME_STORED = 2;
const TUTORIAL_FOOD_PREREQUISITE = 1;
const TUTORIAL_FIGS_STORED = 7;
const TUTORIAL_GAME_AMOUNT = 400;
const TUTORIAL_FIGS_AMOUNT = 800;
import { BuildingType, ResourceId } from "./buildMenu.js";
import { adjustByPercentage, scaleValueToPercent } from "./percentage.js";
import { refreshFoodSupply } from "./foodSupply.js";

/** Granary workforce coverage (percent) below which the granary counts as under half staffed (FoodSupply.c: under50). */
const GRANARY_COVERAGE_HALF = 50;
/** Granary workforce coverage (percent) below which the granary counts as under fully staffed (FoodSupply.c: under100). */
const GRANARY_COVERAGE_FULL = 100;
/** Storage order value that means the resource is not taken into the granary (TradeIds.h: StorageOrderGet). */
const STORAGE_ORDER_GET = 2;
/** Number of food stock types (granaryFood and house food index 0..8). */
const FOOD_STOCK_TYPES = 9;
/** Number of inventory slots of a house (houseInventory array). */
const INVENTORY_SLOTS = 12;
/** Number of food types summed for the granary under-staffing check (indexes 1..8). */
const FOOD_TYPE_LAST = 8;
/** Granary candidate limit of the distribution list (GranarySupply.c). */
const GRANARY_CANDIDATE_LIMIT = 98;
/** Minimum stock of a granary to be a distribution candidate. */
const GRANARY_CANDIDATE_STOCK = 100;
/** Number of resource totals indexed by resource id. */
const RESOURCE_TOTAL_COUNT = 36;
/** Number of food resources that are stored in granaries (Grain to ResourceFoodEnd, exclusive). */
const GRANARY_FOOD_END = 9;
/** Index of the granary stock that counts for the tutorial and the stored figs and game totals. */
const FIGS_INDEX = 6;
const GAME_INDEX = 8;

/**
 * Wraps a value to a signed 32-bit integer.
 * @param {number} value integer value
 * @returns {number} the int32 value
 */
function int32(value) { return value | 0; }

/**
 * Reports whether a building record is an active building.
 * @param {Object|undefined} building building record
 * @returns {boolean} true for an in-use building
 */
function isInUse(building) {
  return building !== undefined && building.state === BuildingState.InUse;
}

/**
 * Reads the highest building id of the state.
 * @param {Object} state city state
 * @returns {number} the highest id
 */
function highestBuildingId(state) {
  return state.highestBuildingId ?? Math.max(0, state.buildings.length - 1);
}

/**
 * Maps a food resource to its house inventory slot (InventoryIndex of HouseFoodConsumption.c).
 * @param {number} resource resource id
 * @returns {number} slot index, -1 for the slot before the inventory, or -2 when the resource is not a food
 */
function inventorySlot(resource) {
  if (resource >= ResourceId.Grain && resource <= ResourceId.GameMeat) return resource - 1;
  switch (resource) {
    case ResourceId.Pottery: return 9;
    case ResourceId.Beer: return 8;
    case ResourceId.Linen: return 10;
    case ResourceId.LuxuryGoods: return 11;
    default: return -2;
  }
}

/**
 * Reads the house stock of a slot (HouseStock: index -1 is the word before the inventory).
 * @param {Object} building house record
 * @param {number} slot inventory slot
 * @returns {number} stored amount
 */
function getHouseStock(building, slot) {
  if (slot < 0) return building.houseStockBeforeInventory ?? 0;
  return building.houseInventory?.[slot] ?? 0;
}

/**
 * Writes the house stock of a slot.
 * @param {Object} building house record
 * @param {number} slot inventory slot
 * @param {number} value new amount
 */
function setHouseStock(building, slot, value) {
  if (slot < 0) {
    building.houseStockBeforeInventory = value;
    return;
  }
  if (!building.houseInventory) building.houseInventory = Array.from({ length: INVENTORY_SLOTS }, () => 0);
  building.houseInventory[slot] = value;
}

/**
 * Rebuilds the granary and house food totals of the city (CityRebuildFood). Writes the city fields
 * foodStoredTotal, foodTypesAvailable, foodMonthlyNeed, foodMonths, staffedGranaries, granaryFoodTotals and the three
 * under-staffing counts, which state.foodSupply holds too.
 * @param {Object} state city state with foodConfig
 */
export function rebuildFood(state) {
  const config = state.foodConfig;
  const city = state.city;
  const stocks = Array.from({ length: FOOD_STOCK_TYPES }, () => 0);
  const houseFood = Array.from({ length: FOOD_STOCK_TYPES }, () => 0);
  const counts = { under100: 0, under50: 0, under50WithFood: 0 };
  let storedFigs = 0;
  let storedGame = 0;
  let staffed = 0;
  const bound = highestBuildingId(state);
  for (let id = 1; id <= bound; id += 1) {
    const building = state.buildings[id];
    if (!isInUse(building)) continue;
    if (building.buildingType === BuildingType.Granary || building.buildingType === BuildingType.GranaryUp) {
      building.hasRoadAccess = 0;
      if (!config.roadAccessGranary(state, building.x, building.y)) continue;
      building.hasRoadAccess = 1;
      const coverage = scaleValueToPercent(building.numWorkers ?? 0, config.laborersOf(building.buildingType)).value;
      if (coverage < GRANARY_COVERAGE_FULL) counts.under100 += 1;
      const food = building.granaryFood ?? [];
      if (coverage < GRANARY_COVERAGE_HALF) {
        let total = 0;
        for (let i = 1; i <= FOOD_TYPE_LAST; i += 1) total = int32(total + (food[i] ?? 0));
        counts.under50 += 1;
        if (total > 0) counts.under50WithFood += 1;
      } else {
        storedFigs = int32(storedFigs + (food[FIGS_INDEX] ?? 0));
        storedGame = int32(storedGame + (food[GAME_INDEX] ?? 0));
        for (let i = 0; i < FOOD_STOCK_TYPES; i += 1) stocks[i] = int32(stocks[i] + (food[i] ?? 0));
        staffed += 1;
        // Native CityRebuildFood: the game meat and figs tutorials (rules 2 and 7) after each staffed granary.
        if (tutorialIsDue(state, TUTORIAL_GAME_STORED) && state.tutorialFlags?.[TUTORIAL_FOOD_PREREQUISITE] && storedGame >= TUTORIAL_GAME_AMOUNT) {
          setTutorialFlag(state, TUTORIAL_GAME_STORED);
        }
        if (tutorialIsDue(state, TUTORIAL_FIGS_STORED) && storedFigs >= TUTORIAL_FIGS_AMOUNT) setTutorialFlag(state, TUTORIAL_FIGS_STORED);
      }
    } else if ((building.houseSize ?? 0) !== 0 && (building.housePopulation ?? 0) !== 0) {
      const inventory = building.houseFood ?? [];
      for (let i = 0; i < FOOD_TYPE_LAST; i += 1) houseFood[i + 1] = int32(houseFood[i + 1] + (inventory[i] ?? 0));
    }
  }
  let totalStored = 0;
  let availableTypes = 0;
  for (let i = 1; i <= FOOD_TYPE_LAST; i += 1) {
    if (stocks[i] !== 0 || houseFood[i] !== 0) {
      totalStored = int32(totalStored + stocks[i]);
      availableTypes += 1;
    }
  }
  const rate = config.consumptionRate(state);
  const need = adjustByPercentage(city.population, rate);
  city.foodMonthlyNeed = need;
  city.foodMonths = need <= 0 ? (totalStored > 0 ? 1 : 0) : Math.trunc(totalStored / need);
  city.foodStoredTotal = totalStored;
  city.foodTypesAvailable = availableTypes;
  city.staffedGranaries = staffed;
  city.granariesUnderFullStaff = counts.under100;
  city.granariesUnderHalfStaff = counts.under50;
  city.granariesUnderHalfStaffWithFood = counts.under50WithFood;
  city.granaryFoodTotals = stocks.slice(0, FOOD_STOCK_TYPES);
  state.foodSupply = { ...counts, storedFigs, storedGame };
}

/**
 * Runs the food step (TickStepFood, phase 17): the granary and house food totals.
 * @param {Object} state city state with foodConfig
 */
export function runFoodStep(state) {
  if (!state.foodConfig || !state.city || state.foodEnabled === false) return;
  rebuildFood(state);
  refreshFoodSupply(state);
}

/**
 * Computes the granary distribution candidates (GranarySupplyCalculate). Stores state.granarySupply with the
 * candidate building ids, their count and the stock total per resource.
 * Needs state.storages (one record per storage id with resourceState) and the granary flags of the last food step.
 * @param {Object} state city state with storages and foodConfig
 */
export function calculateGranarySupply(state) {
  const candidateIds = Array.from({ length: GRANARY_CANDIDATE_LIMIT + 1 }, () => 0);
  const resourceTotals = Array.from({ length: RESOURCE_TOTAL_COUNT }, () => 0);
  let candidateCount = 0;
  let output = 0;
  const bound = highestBuildingId(state);
  for (let id = 1; id <= bound; id += 1) {
    const building = state.buildings[id];
    if (!isInUse(building)) continue;
    if (building.buildingType !== BuildingType.Granary && building.buildingType !== BuildingType.GranaryUp) continue;
    if (!building.hasRoadAccess || !(building.distanceFromEntry > 0)) continue;
    const storage = state.storages[building.storageId];
    if (!storage) continue;
    let total = 0;
    for (let resource = ResourceId.Grain; resource < GRANARY_FOOD_END; resource += 1) {
      if (storage.resourceState?.[resource] === STORAGE_ORDER_GET) continue;
      const amount = building.granaryResourceStored?.[resource] ?? 0;
      total = int32(total + amount);
      resourceTotals[resource] = int32(resourceTotals[resource] + amount);
    }
    if (total > GRANARY_CANDIDATE_STOCK) {
      candidateIds[output] = id;
      if (output < GRANARY_CANDIDATE_LIMIT) {
        candidateCount += 1;
        output += 1;
      }
    }
  }
  state.granarySupply = { candidateIds, candidateCount, resourceTotals };
}

/**
 * Runs the granary supply step (TickStepGranarySupply, phase 8). Skipped without state.storages.
 * @param {Object} state city state
 */
export function runGranarySupplyStep(state) {
  if (!state.storages || !state.foodConfig) return;
  calculateGranarySupply(state);
}

/**
 * Maps the inventory of each house to the food it consumes this month (HouseFoodConsumption). Writes the city
 * fields foodConsumedLastMonth, foodProducedLastMonth and prosperitySupplyLevel.
 * @param {Object} state city state with foodConfig
 */
export function consumeHouseFood(state) {
  const config = state.foodConfig;
  const city = state.city;
  rebuildFood(state);
  city.prosperitySupplyLevel = 0;
  city.unusedFoodState = 0;
  const rate = config.consumptionRate(state);
  city.prosperitySupplyLevel = 1;
  let total = 0;
  const bound = highestBuildingId(state);
  for (let id = 1; id <= bound; id += 1) {
    const building = state.buildings[id];
    if (!isInUse(building) || building.houseSize === 0) continue;
    const types = config.houseModels[building.subtype]?.foodTypes ?? 0;
    let amount = adjustByPercentage(building.housePopulation ?? 0, rate);
    if (types > 1) amount = Math.trunc(amount / types);
    building.houseFoodVariety = 0;
    if (types <= 0) continue;
    for (const resource of config.foodResources) {
      if (resource === 0) continue;
      const slot = inventorySlot(resource);
      if (slot === -2) continue;
      const stock = getHouseStock(building, slot);
      if (stock >= amount) {
        setHouseStock(building, slot, stock - amount);
        total = int32(total + amount);
        building.houseFoodVariety += 1;
      } else if (stock !== 0) {
        setHouseStock(building, slot, 0);
        total = int32(total + amount);
        building.houseFoodVariety += 1;
      }
      if (city.prosperitySupplyLevel < building.houseFoodVariety) {
        city.prosperitySupplyLevel = building.houseFoodVariety;
      }
      if (types <= building.houseFoodVariety) break;
    }
  }
  city.foodConsumedLastMonth = total;
  city.foodProducedLastMonth = city.foodProducedThisMonth ?? 0;
  city.foodProducedThisMonth = 0;
}

/**
 * Runs the house food step of the monthly block (DayStepHouseFood). Skipped without state.foodConfig.
 * @param {Object} state city state with foodConfig
 */
export function runHouseFoodStep(state) {
  if (!state.foodConfig || !state.city) return;
  consumeHouseFood(state);
}

/** Temple god groups (native BuildingGroupIndex): Osiris 0, Ra 1, Ptah 2, Seth 3, Bast 4. */
const TEMPLE_GROUP_OSIRIS = 0;
const TEMPLE_GROUP_BAST = 4;
/** Consumption rates in percent of the population (native CityFoodConsumptionRate): 20 with a Bast temple or an Osiris temple with its first upgrade, else 25. */
const FOOD_RATE_TEMPLE = 20;
const FOOD_RATE_PLAIN = 25;
/** Upgrade value that holds every temple upgrade (native TempleUpgradePresent). */
const TEMPLE_ALL_UPGRADES = 3;

/**
 * Temple god group of a building type (native BuildingGroupIndex), for the temples and temple complexes.
 * @param {number} type building type
 * @returns {number} god group index, or -1 for other types
 */
function templeGroupOf(type) {
  switch (type) {
    case BuildingType.TempleOsiris: case BuildingType.TempleComplexOsiris: return TEMPLE_GROUP_OSIRIS;
    case BuildingType.TempleRa: case BuildingType.TempleComplexRa: return 1;
    case BuildingType.TemplePtah: case BuildingType.TempleComplexPtah: return 2;
    case BuildingType.TempleSeth: case BuildingType.TempleComplexSeth: return 3;
    case BuildingType.TempleBast: case BuildingType.TempleComplexBast: return TEMPLE_GROUP_BAST;
    default: return -1;
  }
}

/**
 * Whether a building has a temple upgrade (native TempleUpgradePresent): the all-upgrades value or the given level.
 * @param {Array<{templeUpgrade?: number}>} buildings building records
 * @param {number} id building id
 * @param {number} level upgrade level to test
 * @returns {boolean} true when the upgrade is present
 */
function templeUpgradePresent(buildings, id, level) {
  const current = buildings[id]?.templeUpgrade ?? 0;
  return current === TEMPLE_ALL_UPGRADES || current === level;
}

/**
 * Consumption rate of the house food in percent of the population (native CityFoodConsumptionRate). The temple
 * complex of the city counts only when the city has one placed. The native query checks a requested and a selected
 * city; the web state holds one city, so both checks read the same record.
 * @param {Object} state city state with city, buildings
 * @returns {number} 20 or 25
 */
export function cityFoodConsumptionRate(state) {
  const city = state.city;
  if (!city || !city.templeComplexPlaced) return FOOD_RATE_PLAIN;
  const id = city.templeComplexBuildingId ?? 0;
  const group = templeGroupOf(state.buildings[id]?.buildingType);
  if (group === TEMPLE_GROUP_BAST) return FOOD_RATE_TEMPLE;
  if (group === TEMPLE_GROUP_OSIRIS && templeUpgradePresent(state.buildings, id, 1)) return FOOD_RATE_TEMPLE;
  return FOOD_RATE_PLAIN;
}
