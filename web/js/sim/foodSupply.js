/**
 * Food supply of the city (CityFoodSupplyQuery, game/population/FoodSupplyQuery.c): the monthly food the food farms,
 * cattle ranches, open trade and the import and export balance provide, divided by the city's consumption rate.
 * The population advisor shows the value as `city.foodSupply`; the food step (runFoodStep) refreshes it each tick.
 * Farm yields use the fertility grid (soil), the water access of a farm (waterAccessState) and the floodplain of its
 * 3 by 3 area. The ratio prices of the native industry chunk come from `state.foodConfig` (firstRatioPrice,
 * secondRatioPrice); without them the ratio terms are zero.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { isFarmType } from "./farms.js";
import { isTradingCity, citySells, EmpireObjectKind } from "./empire.js";
import { adjustByPercentage } from "./percentage.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { TERRAIN_FLOODPLAIN } from "./constructionRequirements.js";

/** Map row stride of the grids (cityGeometry MAP_SIDE). */
const ROW_STRIDE = 228;
/** Building ids scanned by the query (the building table holds 4000 records). */
const BUILDING_LIMIT = 4000;
/** Farm side of the footprint: a farm covers 3 by 3 tiles. */
const FARM_SIDE = 3;
/** Crop farms whose water access adds to the quality (BuildingIsCropFarm). */
export const CROP_FARMS = new Set([BuildingType.BarleyFarm, BuildingType.FlaxFarm, BuildingType.GrainFarm, BuildingType.LettuceFarm,
  BuildingType.PomegranatesFarm, BuildingType.ChickpeasFarm, BuildingType.FigFarm, BuildingType.HennaFarm]);
/** Food farms counted by the supply (BuildingIsFoodFarm). */
const FOOD_FARMS = new Set([BuildingType.GrainFarm, BuildingType.LettuceFarm, BuildingType.PomegranatesFarm,
  BuildingType.ChickpeasFarm, BuildingType.FigFarm]);
/** Farms whose upgraded temple doubles the yield (native grain and barley farms). */
const DOUBLED_FARMS = new Set([BuildingType.GrainFarm, BuildingType.BarleyFarm]);
/** Quality bonus of a crop farm with water access: 20 with floodplain around it, 40 without. */
const WATER_BONUS_FLOODPLAIN = 20;
const WATER_BONUS_DRY = 40;
/** Highest farm quality. */
const QUALITY_CAP = 99;
/** Produce per worker and the soil scale of the yield (FoodSupplyQuery constants 0.16 and 1 / 99). */
const PRODUCE_PER_WORKER = 0.16;
const SOIL_SCALE = 1 / 99;
/** Yield multiplier of a worker-derived capacity, and the share of the cattle price kept (native constants). */
const CAPACITY_MULTIPLIER = 10;
const OTHER_PERCENT = 80;
/** Resource range of the trade terms (Grain through GameMeat) and the trade status values that allow it. */
const FIRST_TRADE_RESOURCE = ResourceId.Grain;
const LAST_TRADE_RESOURCE = ResourceId.GameMeat;
const TRADE_STATUS_ALLOWED = [1, 3];
/** Divisors of the trade terms: the sold price is divided by 12, the farm total by 10. */
const TRADE_PRICE_DIVISOR = 12;
const FARM_DIVISOR = 10;
/** Scale of the trade amount before the consumption division, and the farm weights (48 and 64). */
const FIRST_WEIGHT = 48;
const SECOND_SHIFT = 6;

/**
 * Truncates toward zero to an integer, the native integer conversion of a value.
 * @param {number} value number
 * @returns {number} the integer part
 */
function trunc(value) {
  return Math.trunc(value);
}

/**
 * Sum and count of the fertility of the 3 by 3 area at (x, y), as the native area quality: the quality is the mean
 * of the fertility plus one, truncated, plus one.
 * @param {Object} state city state with grids.meadow and gridStart
 * @param {number} x map column of the area's first tile
 * @param {number} y map row of the area's first tile
 * @returns {number} the area quality
 */
export function areaQuality(state, x, y) {
  const fertility = state.grids?.meadow; // The native soil values are the meadow grid.
  const base = mapTileGridIndex(x, y, state.gridStart ?? 0);
  let sum = 0;
  for (let row = 0; row < FARM_SIDE; row += 1) {
    for (let col = 0; col < FARM_SIDE; col += 1) sum += (fertility?.[base + row * ROW_STRIDE + col] ?? 0) + 1;
  }
  return trunc(sum / (FARM_SIDE * FARM_SIDE)) + 1;
}

/**
 * Whether the 3 by 3 area of a building stands on floodplain (the region test of the native active occupant).
 * @param {Object} state city state with grids.terrain and gridStart
 * @param {Object} building building record with x and y
 * @returns {boolean} true when any tile of the area is floodplain
 */
function onFloodplain(state, building) {
  const terrain = state.grids?.terrain;
  if (!terrain) return false;
  const base = mapTileGridIndex(building.x, building.y, state.gridStart ?? 0);
  for (let row = 0; row < FARM_SIDE; row += 1) {
    for (let col = 0; col < FARM_SIDE; col += 1) {
      if ((terrain[base + row * ROW_STRIDE + col] & TERRAIN_FLOODPLAIN) !== 0) return true;
    }
  }
  return false;
}

/**
 * Quality of a farm (FoodSupplyFarmQuality): the area quality plus the water bonus of a crop farm with water access,
 * capped at 99.
 * @param {Object} state city state
 * @param {Object} building farm record
 * @returns {number} the quality from 0 to 99
 */
export function farmQuality(state, building) {
  let score = areaQuality(state, building.x, building.y);
  if (building.waterAccessState && CROP_FARMS.has(building.buildingType)) {
    score += onFloodplain(state, building) ? WATER_BONUS_FLOODPLAIN : WATER_BONUS_DRY;
  }
  return score > QUALITY_CAP ? QUALITY_CAP : score;
}

/**
 * Yield capacity of a farm (FoodSupplyFarmCapacity). The configured form counts the full laborer count of the building
 * model, the other form the workers present. An upgraded temple doubles the yield of grain and barley farms. The result
 * is at least 1.
 * @param {Object} state city state with foodConfig.laborersOf
 * @param {Object} building farm record
 * @param {boolean} [configured] true to use the laborers of the building model, false for numWorkers
 * @returns {number} the capacity
 */
export function farmCapacity(state, building, configured = true) {
  const workers = configured ? state.foodConfig.laborersOf(building.buildingType) : building.numWorkers;
  let value = farmQuality(state, building) * (PRODUCE_PER_WORKER * SOIL_SCALE) * workers * CAPACITY_MULTIPLIER;
  if (building.templeUpgrade && isFarmType(building.buildingType) && DOUBLED_FARMS.has(building.buildingType)) value *= 2;
  const result = trunc(value);
  return result < 1 ? 1 : result;
}

/**
 * Trade terms of the open trading cities: the sold resources of each city, priced by the yearly limits of its route
 * (the native loop over EmpireCityRecord with its trade status checks).
 * @param {Object} state city state with empire
 * @returns {number} the trade total
 */
function tradeTotal(state) {
  const empire = state.empire;
  if (!empire) return 0;
  let total = 0;
  for (const object of empire.objects) {
    if (object.kind !== EmpireObjectKind.City || !isTradingCity(object.cityType) || !object.isOpen) continue;
    const limits = empire.limits[object.routeId] ?? [];
    for (let resource = FIRST_TRADE_RESOURCE; resource <= LAST_TRADE_RESOURCE; resource += 1) {
      if (!TRADE_STATUS_ALLOWED.includes(state.city.tradeStatus?.[resource])) continue;
      if (!citySells(empire, object, resource)) continue;
      total += trunc(((limits[resource] ?? 0) * 100) / TRADE_PRICE_DIVISOR);
    }
  }
  return total;
}

/**
 * Computes the food supply of the city (CityFoodSupplyQuery). Returns 0 when the city has no food configuration.
 * @param {Object} state city state with city, buildings, grids, empire and foodConfig (laborersOf, consumptionRate)
 * @returns {number} the food supply, in the advisor's units
 */
export function cityFoodSupply(state) {
  const config = state.foodConfig;
  const city = state.city;
  if (!config || !city) return 0;
  let first = 0;
  let second = 0;
  let other = 0;
  const bound = Math.min(BUILDING_LIMIT - 1, state.buildings.length - 1);
  for (let id = 1; id <= bound; id += 1) {
    const building = state.buildings[id];
    if (!building || building.state !== BuildingState.InUse) continue;
    const farm = isFarmType(building.buildingType);
    if (!farm && building.buildingType !== BuildingType.CattleRanch) continue;
    if (farm && !FOOD_FARMS.has(building.buildingType)) continue;
    if (farm) {
      if (onFloodplain(state, building)) first += farmCapacity(state, building);
      else second += farmCapacity(state, building);
      continue;
    }
    if ((building.numWorkers ?? 0) <= 0 || (building.farmProgress ?? 0) <= 0) continue;
    other += trunc((config.laborersOf(building.buildingType) * 16) / 4);
  }
  other = adjustByPercentage(other, OTHER_PERCENT);
  first *= FIRST_WEIGHT;
  second *= 2 ** SECOND_SHIFT;
  const ratioFirst = ratioTerm(city.importsCurrentYear, city.importsPreviousYear, config.firstRatioPrice);
  const ratioSecond = ratioTerm(city.exportsCurrentYear, city.exportsPreviousYear, config.secondRatioPrice);
  const amount = trunc((first + second) / FARM_DIVISOR + tradeTotal(state) + other + ratioSecond + ratioFirst);
  return trunc((amount * 100) / config.consumptionRate(state));
}

/**
 * Ratio term of the import or export balance: the previous year divided by the current year, times the ratio price.
 * Zero when the current year has no amount.
 * @param {number} current amount of the current year
 * @param {number} previous amount of the previous year
 * @param {number} [price] ratio price from the native industry chunk; zero when unknown
 * @returns {number} the term
 */
function ratioTerm(current, previous, price = 0) {
  if (!current) return 0;
  return trunc(trunc(previous / current) * price);
}

/**
 * Refreshes `city.foodSupply` from the city state (used by the food step each tick).
 * @param {Object} state city state
 * @returns {void}
 */
export function refreshFoodSupply(state) {
  if (state.city) state.city.foodSupply = cityFoodSupply(state);
}
