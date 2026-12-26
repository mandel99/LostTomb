/**
 * Host configuration of the daily simulation steps. attachHostConfig builds the static tables that the labour,
 * sentiment, health and food steps read (state.laborConfig, sentimentConfig, healthConfig, foodConfig, storages,
 * ratingHooks, raTempleComplex) from a loaded saved game, its scenario info and the building, figure and tax models.
 * Native sources: game/platform/WindowsSimulation.c (labour weights, sentiment base mood, health population bonus,
 * the sentiment and health wiring), game/scenario/MissionSceneProgram.c (labour category per building type,
 * BuildingTypeProperties rows), game/building/ModelTypes.h (model rows), game/commerce/StorageQueries.h (storage
 * records) and game/population/PlayerCensusLive.c (housing mood).
 */
import { cityFoodConsumptionRate } from "./food.js";
import { buildingMoneyValue } from "./finance.js";
import { removeFromCensus } from "./migration.js";
import { postCityWarning } from "./cityWarnings.js";
import { FlagGroup } from "./walkerTypes/mapFlags.js";
import { findRoadAccess, patrolSetTarget } from "./walkerSpawn.js";
import { bindRouteStatistics } from "./routeStatistics.js";
import { createCriminalConfig } from "./criminalConfig.js";
import { createRandomGenerator } from "./random.js";
import { BuildingType, ResourceId, buildingGroupIndex } from "./buildMenu.js";
import { BuildingState, MESSAGE_COUNT_COLLAPSE, MESSAGE_COUNT_FIRE } from "./cityState.js";
import { decodeFormations } from "./military/formations.js";
import { createSoldierCombatHooks } from "./military/combat.js";
import { createProjectileHooks, PROJECTILE_IMAGE_GROUPS } from "./military/projectiles.js";
import { HUNTER_ARROW_GROUP } from "./walkerTypes/hunterSpear.js";
import { TOWER_SENTRY_IMAGE_GROUPS, BALLISTA_GROUP, BALLISTA_FIRING_GROUP } from "./military/towerSentry.js";
import { createPlayerSoldierHooks } from "./military/playerSoldierCombat.js";
import { enemySoldierTick } from "./military/soldierTick.js";
import {
  SoldierImageGroup, StandardBearerImageGroup, ENEMY_SOLDIER_IMAGE_GROUPS, SPEAR_IMAGE_GROUPS, SHIP_IMAGE_GROUPS, FERRY_IMAGE_GROUPS, LOCUST_IMAGE_GROUPS,
} from "./walkerImages.js";
import "./warships.js";
import { scaleValueToPercent } from "./percentage.js";
import { META, decodeScenarioEvents } from "../assets/saveFile.js";
import { createEventHooks, createEventTrade, createVictoryHooks } from "./scenarioHooks.js";
import { readEmpire } from "./empire.js";
import { createGodEffects } from "./godEffects.js";
import { updateHouseHealth, spreadPlague, spreadMalaria, decreasePlagueDistance, postDiseaseMessages } from "./disease.js";
import { cityStartPlague, housePlagueClear } from "./godCurses.js";
import { changeHouseToVacantLots, changeHouseType } from "./houseEvolve.js";
import { updateCultureRating, updateProsperityCap } from "./cultureRatings.js";
import { monumentGoalScore } from "./monumentScore.js";
import { checkBlessingWrathTrigger, decreaseGodEffectTimers } from "./gods.js";
import { setTutorialFlag } from "./tutorialFlags.js";
import { calculateFigures } from "./military/formationFigures.js";
import { spawnDust } from "./collapseDust.js";
import { undoVenueRemove } from "./venues.js";
import { followLink } from "./fire.js";
import { announcementText } from "./eventReasonPhrases.js";
import { buildPayload, callOffInvasion } from "./military/invasionLaunch.js";
import { scheduleFollowup } from "./eventFollowup.js";
import { empireCityImage } from "./empireCityImage.js";
import { waterFindFreeTile } from "./shipWaterLine.js";
import { boatInitCombat, boatInitTransport } from "./shipwrightBoats.js";
import { deleteWalker } from "./walkerDelete.js";
import { collapseCell } from "./cellHeat.js";
import { earthquakeBreakTile, earthquakeTileFree } from "./earthquake.js";
import { ringTerrainSearch } from "./animalSearch.js";
import { MessageId, publish } from "./cityMessages.js";
import { dispatchRequest } from "./requests.js";
import { mapGridGeometry } from "./mapGeometry.js";
import { segmentMissingTile } from "./pyramidPlacement.js";
import { PYRAMID_COMPLEX_TEMPLE_OFFSETS } from "./pyramidPlacementData.js";
import { createFireHooks } from "./destruction.js";
import { releaseBuildingLinks } from "./buildingLinks.js";
import { attachShipServices } from "./shipRouting.js";
import { pyramidStyleOfGoals } from "./pyramidPlacement.js";
import { mausoleumSizeOfGoals } from "./mausoleumProgress.js";
import { ensureRoutingGrids } from "./routingGrids.js";
import { createMonumentRegistry, loadSavedWorkSpots } from "./monumentRegistry.js";
import { repairKingdomRoute, removeHighestBuilding } from "./kingdomAccess.js";
import { monumentAccessPosition, buildingSpecialEntry } from "./buildingAccess.js";
import { LIBRARY_PART_WIDTHS } from "./monumentPlacement.js";
import { pyramidEntranceMap } from "./pyramidEntranceTables.js";
import { createFarmHooks } from "./farmOperations.js";
import { updateSoldierStrength } from "./military/soldierStrength.js";
import { isFloodplainFarm } from "./farmTypes.js";

import { isQueuedForFerry } from "./military/playerSoldierCombat.js";
import { detachRouteSlot } from "./walkerRouteSlots.js";
import { attachToTile, detachFromTile, ensureTileChain, refreshTileOrdinal } from "./tileChain.js";
import { requestEffectSound } from "./effectSoundRequests.js";

/** Text group whose record the robber target check selects (TextSelect group 307). */
const ROBBER_TEXT_GROUP = 307;

/** Labour category of each building type (BuildingTypeProperties.laborCategory, rows 0 to 236; -1 employs nobody). */
const LABOR_CATEGORY_BY_TYPE = Object.freeze([
  -1, -1, -1, -1, -1, -1, -1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 2, 2, 2, 2, 2, 2, 2, -1, -1, -1,
  -1, -1, -1, -1, -1, -1, 5, 5, -1, 5, -1, 4, -1, 4, -1, 6, -1, 8, 8, 8,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0, 1, -1, 1, 1, 0, -1, -1, -1,
  -1, 6, -1, -1, 7, 7, 7, 7, -1, -1, 0, -1, -1, -1, 8, 8, -1, 0, -1, -1,
  1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 8, 1, 1, 0, -1, -1, -1, -1,
  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 6, -1, -1, -1,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, -1, 3, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 1, 1, -1, -1, -1, -1, 6, -1, -1, -1, -1, 8, 8, -1, -1, -1, 1, 1, 1,
  5, 8, 8, -1, 7, 8, 8, 7, 7, 7, 0, 0, 0, 0, 0, 1, 0, -1, -1, 0,
  8, 8, 8, 1, 1, 8, 5, 7, 7, -1, 7, -1, -1, 7, -1, 7, 1, 1, 7, 7,
  7, 1, 7, -1, 1, 7, 2, 7, 7, 7, 7, 1, 1, 1, 0, 0, 0
]);

/** Allocation weights of the first nine labour categories: category index and weight (laborWeights). */
const LABOR_WEIGHTS = Object.freeze([
  { category: 0, weight: 4 }, { category: 1, weight: 3 }, { category: 6, weight: 2 },
  { category: 3, weight: 3 }, { category: 5, weight: 1 }, { category: 8, weight: 2 },
  { category: 7, weight: 1 }, { category: 2, weight: 1 }, { category: 4, weight: 1 },
]);

/** Number of labour categories that carry a priority and a weight. */
const RANKED_CATEGORY_COUNT = 9;

/** Base house mood per difficulty level (sentimentBaseMood in WindowsSimulation.c). */
const SENTIMENT_BASE_MOOD = Object.freeze([80, 70, 60, 55, 50]);

/** Health population bonus pairs: [population below, bonus] (healthPopulationBonus in WindowsSimulation.c). */
const HEALTH_POPULATION_BONUS = Object.freeze([
  [200, 100], [400, 90], [600, 80], [800, 70], [1000, 60],
  [1100, 50], [1200, 40], [1300, 30], [1400, 20], [1500, 10],
]);

/** Food resources of a mission: the eight food types from grain to game meat. */
const FOOD_RESOURCES = Object.freeze(
  Array.from({ length: ResourceId.GameMeat - ResourceId.Grain + 1 }, (_, i) => ResourceId.Grain + i),
);

/** Scenario metadata offset of debtInterestRate (ScenarioMetadata static assert). */
const DEBT_INTEREST_RATE_OFFSET = 1284;

/** Stride of one BuildingStorageRecord (StorageQueries.h static assert). */
export const STORAGE_RECORD_SIZE = 196;
/** Storage table entries kept (BuildingStorageCount). */
export const STORAGE_CAPACITY = 200;
/** Byte offsets inside one storage record. */
export const STORAGE_BUILDING_ID_OFFSET = 4;
export const STORAGE_IN_USE_OFFSET = 8;
export const STORAGE_EMPTY_ALL_OFFSET = 9;
export const STORAGE_RESOURCE_STATE_OFFSET = 10;
export const STORAGE_ACCEPT_AMOUNT_OFFSET = 52;
export const STORAGE_GET_AMOUNT_OFFSET = 124;
/** Resource slots of one storage record. */
export const STORAGE_RESOURCE_COUNT = 36;

/** Columns of the building model row (BuildingModelRecord): laborers, the fire and damage risk of a pass and the walker cost. */
const BUILDING_MODEL_LABORERS = 5;
const BUILDING_MODEL_FIRE_RISK = 6;
const BUILDING_MODEL_DAMAGE_RISK = 7;
const BUILDING_MODEL_WALKER_COST = 8;
/** Column of the service reduction in a building model row (BuildingModelRecord serviceReduction, the tenth field). */
const BUILDING_MODEL_SERVICE_REDUCTION = 9;
/** Field indexes of the house model row (HouseModel): foodTypes, crimeGrowth and taxMultiplier. */
const HOUSE_MODEL_FOOD_TYPES = 10;
/** Named house model fields in their native order (HouseModel in game/building/ModelTypes.h). */
const HOUSE_MODEL_FIELDS = Object.freeze([
  "devolveDesirability", "evolveDesirability", "entertainment", "water", "religion", "education", "market", "dentist", "courthouse",
  "health", "foodTypes", "pottery", "linen", "jewelry", "beer", "crimeGrowth", "crimeBase", "prosperity", "maxPeople",
  "taxMultiplier", "malariaRisk", "diseaseRisk",
]);
const HOUSE_MODEL_CRIME_GROWTH = 15;
const HOUSE_MODEL_TAX_MULTIPLIER = 19;


/** Housing mood thresholds (PopulationRatioPenalty): percent of people in huts. */
const HUT_SHARE_HIGH = 56;
const HUT_SHARE_MIDDLE = 40;
const HUT_SHARE_LOW = 26;
const HUT_SHARE_MINIMUM = 10;

/** Saved single-value chunks that the port keeps as same-named flat state fields (written back by sim/saveGameWriter.js). */
const SAVED_COUNTER_CHUNKS = Object.freeze([
  "locustCountdown", "hailstormCountdown", "frogsCountdown", "pyramidSpeedupCountdown",
  "sweepTotal", "sweepCountdown", "soldiersAvailable", "mummyLimit", "highestBuildingEver", "repairAttempts", "repairFailures",
  "routeSearchCount", "weightedRouteCount", "tutorialCounter", "firstTutorialActive",
]);

/**
 * Reads one little-endian int32 of a section, or 0 when the section or the bytes are missing.
 * @param {{data:Uint8Array}|undefined} section a parsed section
 * @param {number} offset byte offset of the value
 * @returns {number} the stored value
 */
function sectionInt32(section, offset = 0) {
  if (!section || section.data.byteLength < offset + 4) return 0;
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  return view.getInt32(offset, true);
}

/**
 * Reads the first byte of a section, or 0 when the section is missing (the mission id is an 8-bit chunk).
 * @param {{data:Uint8Array}|undefined} section a parsed section
 * @returns {number} the stored byte
 */
function sectionByte(section) {
  return section && section.data.byteLength > 0 ? section.data[0] : 0;
}

/**
 * Decodes the storage records of the saved game (BuildingStorageRecord, the table index is the storage id).
 * @param {{data:Uint8Array}|undefined} section the storages section
 * @returns {{id:number, buildingId:number, inUse:number, emptyAll:number, resourceState:number[], acceptAmount:number[],
 *   getAmount:number[]}[]} one record per storage id
 */
export function decodeStorages(section) {
  if (!section) return [];
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  const count = Math.min(STORAGE_CAPACITY, Math.floor(view.byteLength / STORAGE_RECORD_SIZE));
  return Array.from({ length: count }, (_, id) => {
    const at = id * STORAGE_RECORD_SIZE;
    return {
      id,
      buildingId: view.getInt16(at + STORAGE_BUILDING_ID_OFFSET, true),
      inUse: view.getUint8(at + STORAGE_IN_USE_OFFSET),
      emptyAll: view.getUint8(at + STORAGE_EMPTY_ALL_OFFSET),
      resourceState: Array.from({ length: STORAGE_RESOURCE_COUNT },
        (_, r) => view.getUint8(at + STORAGE_RESOURCE_STATE_OFFSET + r)),
      acceptAmount: Array.from({ length: STORAGE_RESOURCE_COUNT },
        (_, r) => view.getInt16(at + STORAGE_ACCEPT_AMOUNT_OFFSET + r * 2, true)),
      getAmount: Array.from({ length: STORAGE_RESOURCE_COUNT },
        (_, r) => view.getInt16(at + STORAGE_GET_AMOUNT_OFFSET + r * 2, true)),
    };
  });
}

/**
 * Tests whether the active city's temple complex is of a given building type.
 * @param {Object} state city state
 * @param {number} type building type id (BuildingType)
 * @returns {boolean} true when a temple complex is placed and has that type
 */
function templeTypeIs(state, type) {
  const city = state.city;
  if (!city || !city.templeComplexPlaced) return false;
  return state.buildings[city.templeComplexBuildingId]?.buildingType === type;
}

/** Temple upgrade value that holds every upgrade (native TempleUpgradePresent). */
const TEMPLE_ALL_UPGRADES = 3;
/** Wage change of an Ra temple complex with its second upgrade (native CityTempleComplexWageBonus). */
const RA_WAGE_BONUS = -2;

/** Number of building records (native BuildingRecordCount). */
const BUILDING_RECORD_COUNT = 4000;
/** Sphinx stage from which the sphinx counts as a completed monument (native CityHasCompletedMonument). */
const SPHINX_COMPLETE_STAGE = 16;
/** Cells per grid row (native 228). */
const GRID_ROW = 228;

/**
 * Whether the city has a completed monument (native CityHasCompletedMonument): a pyramid without blocks left whose
 * temple segment search finds no missing piece, or a sphinx at its last stages.
 * @param {Object} state city state with buildings, grids, city and map size
 * @returns {boolean} true when a monument is complete
 */
function hasCompletedMonumentOf(state) {
  const geometry = mapGridGeometry(state.mapWidth, state.mapHeight);
  for (let id = 1; id < Math.min(BUILDING_RECORD_COUNT, state.buildings.length); id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    if (b.buildingType === BuildingType.Pyramid) {
      if (b.monumentRemainingBlocks >= 1) continue;
      const relative = (PYRAMID_COMPLEX_TEMPLE_OFFSETS[b.pyramidSizeVariant] ?? 0) + b.gridOffset;
      const missing = segmentMissingTile(state.grids, relative % GRID_ROW, Math.trunc(relative / GRID_ROW), geometry);
      if (missing.tile === 0) return true;
    } else if (b.buildingType === BuildingType.Sphinx && state.city.sphinxStage >= SPHINX_COMPLETE_STAGE) {
      return true;
    }
  }
  return false;
}

/**
 * Whether a temple complex building has an upgrade (native TempleUpgradePresent).
 * @param {Object} state city state with buildings
 * @param {number} buildingId temple complex building id
 * @param {number} level asked upgrade level
 * @returns {boolean} true when the upgrade value is the level or every upgrade
 */
function templeUpgradeAt(state, buildingId, level) {
  const current = state.buildings[buildingId]?.templeUpgrade ?? 0;
  return current === TEMPLE_ALL_UPGRADES || current === level;
}

/**
 * Whether the temple complex of the city has an upgrade (native TempleUpgradePresent on templeComplexBuildingId).
 * @param {Object} state city state with city and buildings
 * @param {number} level asked upgrade level
 * @returns {boolean} true when present
 */
function cityTempleUpgrade(state, level) {
  return templeUpgradeAt(state, state.city?.templeComplexBuildingId ?? 0, level);
}

/**
 * Wage bonus of the temple complex (native CityTempleComplexWageBonus): an Ra complex with its second upgrade.
 * @param {Object} state city state with city and buildings
 * @returns {number} the wage change, 0 or -2
 */
function templeWageBonusOf(state) {
  if (!state.city?.templeComplexPlaced) return 0;
  return templeTypeIs(state, BuildingType.TempleComplexRa) && cityTempleUpgrade(state, 2) ? RA_WAGE_BONUS : 0;
}

/**
 * Computes the housing mood of the city from the share of people in huts (PopulationRatioPenalty).
 * @param {Object} state city state with the census fields of the active city
 * @returns {number} the housing mood effect
 */
function housingMoodOf(state) {
  const city = state.city;
  const share = scaleValueToPercent(city.populationInHuts ?? 0, city.population ?? 0).value;
  const minimumStep = share >= HUT_SHARE_MINIMUM ? 1 : 0;
  if ((city.populationInFineHousing ?? 0) > 0) {
    if (share > HUT_SHARE_HIGH) return 0;
    if (share >= HUT_SHARE_MIDDLE) return -3;
    if (share >= HUT_SHARE_LOW) return -4;
    return minimumStep - 6;
  }
  if ((city.populationInResidences ?? 0) > 0) {
    if (share > HUT_SHARE_HIGH) return 0;
    if (share >= HUT_SHARE_MIDDLE) return -2;
    if (share >= HUT_SHARE_LOW) return -3;
    return minimumStep - 5;
  }
  if (share >= HUT_SHARE_MIDDLE) return 0;
  if (share >= HUT_SHARE_LOW) return -1;
  return minimumStep - 3;
}

/** Row stride of the tile grids (native 228-wide map grid). */
const MAP_GRID_STRIDE = 228;

/**
 * Grid index of map tile (0, 0). Every building record keeps gridOffset = origin + y * 228 + x (native
 * BuildingRecord), so the origin is read from the first building in use; the save does not store it.
 * @param {Object[]} buildings building records, index 0 unused
 * @returns {number} the grid index of tile (0, 0), 0 when no building is in use
 */
function mapOriginOf(buildings) {
  for (const b of buildings) {
    if (b && b.state === BuildingState.InUse && b.gridOffset) return b.gridOffset - (b.y * MAP_GRID_STRIDE + b.x);
  }
  return 0;
}

/**
 * Builds the desirability ring model of each building type, indexed by type id: the value, step, step size and range
 * (the first four building model fields after the cost). Native ModelTypes.h BuildingModelRecord.
 * @param {{typeId:number|null, fields:number[]}[]} buildings building model rows
 * @returns {({value:number, step:number, stepSize:number, range:number}|undefined)[]} models by type id
 */
function desirabilityModelsOf(buildings) {
  const models = [];
  for (const row of buildings) {
    if (row.typeId === null || row.typeId === undefined) continue;
    models[row.typeId] = {
      value: row.fields[1] ?? 0,
      step: row.fields[2] ?? 0,
      stepSize: row.fields[3] ?? 0,
      range: row.fields[4] ?? 0,
    };
  }
  return models;
}

/**
 * Builds the house model table the sentiment and food steps index by house subtype.
 * @param {{fields:number[]}[]} houses house model rows, in subtype order
 * @returns {{foodTypes:number, crimeGrowth:number}[]} one entry per subtype
 */
function houseModelsOf(houses) {
  return houses.map((row) => ({
    ...Object.fromEntries(HOUSE_MODEL_FIELDS.map((name, index) => [name, row.fields[index] ?? 0])),
    foodTypes: row.fields[HOUSE_MODEL_FOOD_TYPES] ?? 0,
    crimeGrowth: row.fields[HOUSE_MODEL_CRIME_GROWTH] ?? 0,
  }));
}

/**
 * Builds the labour configuration. Priorities are read live from the saved category records of the city.
 * @param {Object} state city state the functions read
 * @param {Map<number, number>} laborersByType laborers per building type from the building model
 * @returns {Object} the labour config of the labour steps
 */
function laborConfigOf(state, laborersByType) {
  return {
    categoryOf: (type) => LABOR_CATEGORY_BY_TYPE[type] ?? -1,
    laborersOf: (type) => laborersByType.get(type) ?? 0,
    isFloodplainFarm: (st, id) => isFloodplainFarm(st, id),
    resourcePermitted: (st, id) => (st.city.resourcePermissions?.[st.buildings[id].resourceId] ?? 0) !== 0,
    availableWorkers: (st) => st.city.laborAvailable ?? 0,
    postEmployeesNeeded: (st) => { if (st.cityMessages) publish(st, MessageId.EmployeesNeeded); },
    get priorities() {
      return state.city.laborCategories.slice(0, RANKED_CATEGORY_COUNT).map((category) => category.priority);
    },
    weights: LABOR_WEIGHTS,
  };
}

/**
 * Builds the sentiment configuration (mood tables, house models, housing mood and warnings).
 * @param {Object} state city state
 * @param {Object} parts difficulty, tax mood rows, house models and the message poster
 * @returns {Object} the sentiment config
 */
function sentimentConfigOf(state, { difficulty, taxRows, houseModels }) {
  return {
    difficulty,
    wageBonus: templeWageBonusOf,
    taxMood: taxRows.flat(),
    baseMood: SENTIMENT_BASE_MOOD,
    houseModels,
    housingMood: housingMoodOf,
    templeIsBast: (st) => templeTypeIs(st, BuildingType.TempleComplexBast),
    templeUpgradePresent: cityTempleUpgrade,
    /* Native SentimentRemoveCensus: the people a house lost leave the age buckets. */
    removeCensus: (st, people) => removeFromCensus(st, st.city.peopleAtAge, people),
    postWarning: postCityWarning,
  };
}

/**
 * Rolls whether a disease strikes this month (native RandomGeneratorRollDisease): a 15-bit roll modulo 100 below
 * 40 minus the health rating.
 * @param {Object} state city state with rng
 * @param {number} healthRating health rating of the city
 * @returns {boolean} true when the plague starts
 */
function rollDiseaseOf(state, healthRating) {
  return state.rng.advance().random1_15Bit % 100 < 40 - healthRating;
}

/**
 * Builds the health configuration: the house health update, the plague and malaria spread and the plague countdown are
 * disease.js, the plague start is godCurses.js; the health rating messages are city warnings.
 * @returns {Object} the health config
 */
function healthConfigOf() {
  return {
    populationBonus: HEALTH_POPULATION_BONUS,
    updateHouse: updateHouseHealth,
    spreadPlague,
    spreadMalaria,
    rollDisease: rollDiseaseOf,
    startPlague: (st) => cityStartPlague(st, 0),
    decreasePlagueDistance,
    postDiseaseMessages,
    postMessage: postCityWarning,
    templeIsBast: (st) => templeTypeIs(st, BuildingType.TempleComplexBast),
    templeUpgradePresent: cityTempleUpgrade,
  };
}

/**
 * Ratio prices of the food query: the DWORDs 8 (first) and 7 (second) of the saved industry-active chunk
 * (CityFoodSupplyQuery reads destinations[ChunkIndustryActive] + 8 and + 7). Zero when the section is missing.
 * @param {{data: Uint8Array}} [section] industry-active section
 * @returns {{first: number, second: number}} the two ratio prices
 */
function industryRatioPrices(section) {
  if (!section || section.data.byteLength < 36) return { first: 0, second: 0 };
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  return { first: view.getUint32(8 * 4, true), second: view.getUint32(7 * 4, true) };
}

/**
 * Builds the food configuration: consumption rate, granary road access, laborers and the house food models.
 * @param {Object} state city state
 * @param {Object} parts laborer lookup, house models and the granary road access snapshot
 * @returns {Object} the food config
 */
function foodConfigOf(state, { laborersByType, houseModels, granaryRoadAccess, ratioPrices }) {
  return {
    /** Ratio prices of the import and export balance (FoodSupplyQuery firstRatioPrice and secondRatioPrice). */
    firstRatioPrice: ratioPrices.first,
    secondRatioPrice: ratioPrices.second,
    /** Consumption rate in percent of the population (CityFoodConsumptionRate): a Bast complex, or an Osiris complex with its first upgrade, lowers it. */
    consumptionRate: cityFoodConsumptionRate,
    /** Granary road access at a tile (MapHasRoadAccessGranary): the ring search of the granary when the grids exist,
        else the saved flags of the granaries (snapshot taken at attach time). */
    roadAccessGranary: (st, x, y) => {
      if (st.grids?.terrain) {
        const granary = st.buildings.find((record) => record && record.state === BuildingState.InUse && record.x === x && record.y === y &&
          (record.buildingType === BuildingType.Granary || record.buildingType === BuildingType.GranaryUp));
        if (granary) return findRoadAccess(st.grids, granary, st.mapOrigin ?? 0, st) !== null;
      }
      return granaryRoadAccess.get(`${x},${y}`) === true;
    },
    laborersOf: (type) => laborersByType.get(type) ?? 0,
    houseModels,
    foodResources: FOOD_RESOURCES,
  };
}

/** Names of the columns of a figure model row, in the native WalkerTypeProperties order. */
const WALKER_TYPE_COLUMNS = Object.freeze([
  "category", "maximumDamage", "attack", "defense", "missileDefense", "missileAttack", "missileRange", "missileDelay",
  "speed", "invasionPercentage", "fastRunTileLimit", "activeMoveCallLimit", "modelColumnM", "modelColumnN",
]);

/**
 * Walker type columns of the figure model rows, keyed by walker type id (the native WalkerTypeProperties table).
 * @param {{figures?: Array<{typeId: number|null, fields: number[]}>}|undefined} figureModel parsed Figure_model file
 * @returns {Object<number, Object<string, number>>} the columns of each typed row
 */
export function walkerTypesOf(figureModel) {
  const types = {};
  for (const row of figureModel?.figures ?? []) {
    if (row.typeId === null) continue;
    const columns = {};
    WALKER_TYPE_COLUMNS.forEach((name, index) => { columns[name] = row.fields[index] ?? 0; });
    types[row.typeId] = Object.freeze(columns);
  }
  return types;
}

/** Enemy nations of the figure model's enemy section and the five enemy rows of each (native EnemyModelTable). */
const ENEMY_NATION_COUNT = 12;
const ENEMY_KINDS_PER_NATION = 5;
/** Walker types that take the enemy rows of the scenario's nation, by enemy row (native SceneInitializeEnemyProperties). */
const ENEMY_WALKER_TYPES = Object.freeze([44, 43, 45, 93, 92]);
/** Sprite libraries of the enemy nations and their slot (native SpriteLibraryLoadFile(names[selected], 2)). */
export const ENEMY_LIBRARIES = Object.freeze(["HYKSOS", "SEAPEOPLE", "HITTITE", "MITANI", "KUSHITE", "LIBIAN", "NUBIAN",
  "CANAANITE", "ASSYRIAN", "ROMAN", "PHOENICIAN", "PERSIAN"]);
export const ENEMY_LIBRARY_SLOT = 2;

/**
 * Nation the scenario's enemies come from (native SceneInitializeEnemyProperties: an enemy kind of 12 or more becomes 11).
 * @param {number} enemyKind enemy kind of the scenario metadata
 * @returns {number} the nation index
 */
export function enemyNationOf(enemyKind) {
  return enemyKind >= ENEMY_NATION_COUNT ? ENEMY_NATION_COUNT - 1 : enemyKind;
}

/**
 * Copies the five enemy rows of the nation into the walker types 44, 43, 45, 93 and 92, all 14 columns (native
 * SceneInitializeEnemyProperties). A nation without rows in the model (a negative kind) leaves the types unchanged.
 * @param {Object} walkerTypes walker type columns keyed by type id (walkerTypesOf)
 * @param {{enemies?: Array<{fields: number[]}>}} figureModel parsed figure model
 * @param {number} enemyKind enemy kind of the scenario metadata
 * @returns {Object} the walker types with the enemy rows
 */
export function applyEnemyProperties(walkerTypes, figureModel, enemyKind) {
  const nation = enemyNationOf(enemyKind);
  const types = { ...walkerTypes };
  ENEMY_WALKER_TYPES.forEach((type, column) => {
    const row = figureModel?.enemies?.[nation * ENEMY_KINDS_PER_NATION + column];
    if (!row) return;
    const columns = {};
    WALKER_TYPE_COLUMNS.forEach((name, index) => { columns[name] = row.fields[index] ?? 0; });
    types[type] = Object.freeze(columns);
  });
  return types;
}

/**
 * Loads the sprite library of the scenario's enemy nation into its slot (the library part of native
 * SceneInitializeEnemyProperties), so the enemy pictures follow that nation.
 * @param {Object} context game context with runtimeImages, imageTags, gameFolder and the sprite cache
 * @param {number} enemyKind enemy kind of the scenario metadata
 * @param {(context: Object, slot: number, name: string, sg3: Object | null) => void} loadSlot the slot loader (spriteSlots.js)
 * @returns {Promise<void>}
 */
export async function loadEnemyLibrary(context, enemyKind, loadSlot) {
  const name = ENEMY_LIBRARIES[enemyNationOf(enemyKind)];
  const entry = context.runtimeImages?.[ENEMY_LIBRARY_SLOT];
  if (!name || !entry || entry.name.toLowerCase() === name.toLowerCase()) return;
  const present = await context.gameFolder.has(`Data/${name}.sg3`);
  loadSlot(context, ENEMY_LIBRARY_SLOT, name, present ? await context.sprites.library(name) : null);
}

/** Invasion inputs of the scenario metadata (ScenarioMetadata field byte positions, little endian). */
const InvasionMetadata = Object.freeze({
  enemyKind: 36, landEntryX: 908, landEntryY: 910, landExitX: 912, landExitY: 914,
  invasionPointX: 744, invasionPointY: 776, seaLandingX: 1260, seaLandingY: 1272,
});
/** Invasion strength percentages by difficulty (native table read by InvasionBind). */
const INVASION_DIFFICULTY_PERCENT = Object.freeze([40, 60, 80, 100, 120]);
/** Count of invasion point slots the launch code indexes (eight land and eight sea slots) and of sea landing points. */
const INVASION_POINT_COUNT = 16;
const SEA_LANDING_COUNT = 3;
/** Bytes of one coordinate of an invasion point (a signed 16-bit cell). */
const INVASION_POINT_BYTES = 2;

/**
 * Writes invasion point `index` into the scenario metadata, the cells a saved game and a map file hold.
 * @param {{data: Uint8Array}|undefined} section scenario metadata section
 * @param {number} index point slot, from 0
 * @param {number} x map column, -1 for none
 * @param {number} y map row, -1 for none
 * @returns {void}
 */
export function storeInvasionPoint(section, index, x, y) {
  if (!section?.data || index < 0 || index >= INVASION_POINT_COUNT) return;
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  view.setInt16(InvasionMetadata.invasionPointX + index * INVASION_POINT_BYTES, x, true);
  view.setInt16(InvasionMetadata.invasionPointY + index * INVASION_POINT_BYTES, y, true);
}

/**
 * Reads the land entry and land exit of the scenario metadata (native ScenarioMetadata landEntryX, landEntryY, landExitX and
 * landExitY, signed 16-bit), the points the entry and exit flags stand by (MapUpdateEntryExitFlags).
 * @param {{data: Uint8Array}|undefined} section scenario metadata section
 * @returns {{entry: {x: number, y: number}, exit: {x: number, y: number}}|null} the markers, or null without the section
 */
export function landMarkersOf(section) {
  if (!section?.data) return null;
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  const i16 = (offset) => view.getInt16(offset, true);
  return {
    entry: { x: i16(InvasionMetadata.landEntryX), y: i16(InvasionMetadata.landEntryY) },
    exit: { x: i16(InvasionMetadata.landExitX), y: i16(InvasionMetadata.landExitY) },
  };
}

/**
 * Reads the invasion launch inputs of the scenario metadata like the native InvasionBind: the invasion entry is the land
 * exit tile and the invasion exit the land entry tile; the 16 point slots are signed 16-bit values (land slots 0 to 7,
 * sea slots 8 to 15); a point is unset when its x is -1.
 * @param {{data: Uint8Array}|undefined} section scenario metadata section
 * @returns {{enemyKind: number, entry: {x: number, y: number}, exit: {x: number, y: number}, invasionPoints: Array<{x: number, y: number}>, seaPoints: Array<{x: number, y: number}>}|null} the inputs, or null without the section
 */
export function invasionInputsOf(section) {
  if (!section?.data) return null;
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  const i32 = (offset) => (offset + 4 <= view.byteLength ? view.getInt32(offset, true) : 0);
  const i16 = (offset) => view.getInt16(offset, true);
  return {
    enemyKind: i16(InvasionMetadata.enemyKind),
    entry: { x: i16(InvasionMetadata.landExitX), y: i16(InvasionMetadata.landExitY) },
    exit: { x: i16(InvasionMetadata.landEntryX), y: i16(InvasionMetadata.landEntryY) },
    invasionPoints: Array.from({ length: INVASION_POINT_COUNT }, (_, i) => ({
      x: i16(InvasionMetadata.invasionPointX + i * 2), y: i16(InvasionMetadata.invasionPointY + i * 2),
    })),
    seaPoints: Array.from({ length: SEA_LANDING_COUNT }, (_, i) => ({
      x: i32(InvasionMetadata.seaLandingX + i * 4), y: i32(InvasionMetadata.seaLandingY + i * 4),
    })),
  };
}

/**
 * Runtime base image of each soldier and standard bearer image group (the walker image group bases of the save),
 * resolved on first read through the caller's group lookup and cached once known.
 * @param {((group: number) => number|null)|undefined} groupBase lookup of a group's first runtime image, or null
 * @returns {Object<number, number|undefined>} bases by group number; an unknown group reads undefined
 */
export function imageGroupBasesOf(groupBase) {
  const groups = new Set([
    ...Object.values(SoldierImageGroup.walk), ...Object.values(SoldierImageGroup.alternateWalk),
    StandardBearerImageGroup.flag, StandardBearerImageGroup.pole, ...ENEMY_SOLDIER_IMAGE_GROUPS, ...SPEAR_IMAGE_GROUPS,
    ...PROJECTILE_IMAGE_GROUPS, ...SHIP_IMAGE_GROUPS, ...Object.values(FERRY_IMAGE_GROUPS), LOCUST_IMAGE_GROUPS.swarm, LOCUST_IMAGE_GROUPS.eat, HUNTER_ARROW_GROUP, ...Object.values(TOWER_SENTRY_IMAGE_GROUPS), BALLISTA_GROUP, BALLISTA_FIRING_GROUP,
    ...Object.values(FlagGroup),
  ]);
  const bases = {};
  for (const group of groups) {
    let known;
    Object.defineProperty(bases, group, {
      enumerable: true,
      get() {
        if (known === undefined && groupBase) known = groupBase(group) ?? undefined;
        return known;
      },
    });
  }
  return bases;
}

/**
 * Tables of a building model: the laborers by building type, the building models read by industry.js,
 * buildingProblems.js, serviceProvision.js, fire.js and walkerSpawn.js (the laborers, fire and damage risk, walker cost
 * and service reduction columns) and the house models.
 * @param {{buildings: Array, houses: Array}} buildingModel parsed building model
 * @returns {{laborersByType: Map<number, number>, buildingModels: Object, houseModels: Array}} the tables
 */
function buildingTablesOf(buildingModel) {
  const modelRows = buildingModel.buildings.filter((row) => row.typeId !== null);
  const laborersByType = new Map(modelRows.map((row) => [row.typeId, row.fields[BUILDING_MODEL_LABORERS] ?? 0]));
  const buildingModels = Object.fromEntries(modelRows.map((row) => [row.typeId, {
    laborers: laborersByType.get(row.typeId),
    fireRiskIncrement: row.fields[BUILDING_MODEL_FIRE_RISK] ?? 0,
    damageRiskIncrement: row.fields[BUILDING_MODEL_DAMAGE_RISK] ?? 0,
    walkerCost: row.fields[BUILDING_MODEL_WALKER_COST] ?? 0,
    serviceReduction: row.fields[BUILDING_MODEL_SERVICE_REDUCTION] ?? 0,
  }]));
  return { laborersByType, buildingModels, houseModels: houseModelsOf(buildingModel.houses) };
}

/** Message delay slots of the fire and collapse popups (fireMessageCooldown and collapseMessageCooldown). */
const DELAY_FIRE = 1;
const DELAY_COLLAPSE = 2;

/**
 * Message state of the fires and collapses (the message cells of the native LifecycleContext): the popup cooldowns are
 * slots of the saved message delays, which the month end counts down, and the counts come from the saved message counts.
 * @param {Object} state city state with messageDelays and the optional cityMessages
 * @param {{data: Uint8Array}|undefined} counts message counts section
 * @returns {Object} the disaster state of fire.js
 */
function disasterStateOf(state, counts) {
  return {
    lastFire: 0,
    lastCollapse: 0,
    fireCount: sectionInt32(counts, MESSAGE_COUNT_FIRE * 4),
    collapseCount: sectionInt32(counts, MESSAGE_COUNT_COLLAPSE * 4),
    get fireCooldown() { return state.messageDelays[DELAY_FIRE]; },
    set fireCooldown(months) { state.messageDelays[DELAY_FIRE] = months; },
    get collapseCooldown() { return state.messageDelays[DELAY_COLLAPSE]; },
    set collapseCooldown(months) { state.messageDelays[DELAY_COLLAPSE] = months; },
    set messageFlag(posted) { if (state.cityMessages) state.cityMessages.postedOnce = posted; },
  };
}

/**
 * Points the running city at the models of a new difficulty (native WindowsAdjustDifficulty: BuildingModelLoad,
 * FigureModelLoad and TaxSentimentModelLoad rewrite the tables the city reads, then SceneInitializeEnemyProperties copies
 * the enemy rows again): the building, house, labour, food and sentiment tables and the walker types.
 * @param {Object} state city state built by attachHostConfig
 * @param {{building?: Object, figure?: Object, taxSentiment?: number[][]}} models the reloaded models
 * @returns {void}
 */
export function refreshDifficultyModels(state, models) {
  const buildingModel = models?.building ?? { buildings: [], houses: [] };
  const { laborersByType, buildingModels, houseModels } = buildingTablesOf(buildingModel);
  state.buildingModels = buildingModels;
  state.houseModels = houseModels;
  state.houseTaxMultipliers = buildingModel.houses.map((row) => row.fields[HOUSE_MODEL_TAX_MULTIPLIER] ?? 0);
  state.desirabilityModels = desirabilityModelsOf(buildingModel.buildings);
  state.laborConfig = laborConfigOf(state, laborersByType);
  if (state.foodConfig) Object.assign(state.foodConfig, { laborersOf: (type) => laborersByType.get(type) ?? 0, houseModels });
  state.sentimentConfig = sentimentConfigOf(state, {
    difficulty: state.sentimentConfig?.difficulty ?? state.difficulty,
    taxRows: models?.taxSentiment ?? [],
    houseModels,
  });
  state.walkerTypes = applyEnemyProperties(walkerTypesOf(models?.figure), models?.figure, state.enemyKind ?? 0);
  state.figureSpeeds = Object.fromEntries(Object.entries(state.walkerTypes).map(([type, row]) => [type, row.speed]));
}

/** Temple complex type of each god (native ReligionBuildingTypeForGod with GodBuildingTempleComplex). */
const GOD_TEMPLE_COMPLEXES = Object.freeze([BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa,
  BuildingType.TempleComplexPtah, BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast]);
/** First byte of the tutorial flags chunk that the gods mood step reads (native flags + 4, the gods rule). */
const GODS_TUTORIAL_FLAG = 4;

/**
 * Inputs of the gods mood step (GodsMoodStep of the native host): the host settings cells (custom scenario flag,
 * mission id, campaign byte, difficulty, gods enabled), the tutorial flags from the gods rule on, the god status and
 * coverage, the Ra timers, the tutorial completion and the god effect dispatcher, which the step calls with no forced
 * effect. Without host settings the saved difficulty, mission and scenario flag are used and the god effects stay off.
 * @param {Object} state city state with hostSettings (optional), tutorialFlags, godStatus and godCoverage
 * @returns {Object} the configuration of cityPhases.js stepGodsMood
 */
function godConfigOf(state) {
  return {
    get scenarioMode() { return state.hostSettings?.isCustomScenario ?? state.scenarioMode; },
    get tutorialFlags() { return (state.tutorialFlags ?? []).slice(GODS_TUTORIAL_FLAG); },
    get warningText() { return state.hostSettings?.missionId ?? state.missionId; },
    get warningMode() { return state.hostSettings?.campaign ?? 0; },
    get godStatus() { return state.godStatus; },
    get godCoverage() { return state.godCoverage ?? [0, 0, 0, 0, 0]; },
    get difficulty() { return state.hostSettings?.difficulty ?? state.difficulty; },
    get effectsEnabled() { return state.hostSettings?.godsEnabled ?? 0; },
    templeComplexTypeForGod: (god) => GOD_TEMPLE_COMPLEXES[god],
    decreaseEffectTimers: (st) => decreaseGodEffectTimers(st.city),
    tutorialComplete: (st, flag) => setTutorialFlag(st, flag),
    applyEffect: (st, god) => checkBlessingWrathTrigger(st, god, -1),
  };
}

/**
 * Attaches the host configuration to a city state so that the daily steps run on the loaded save.
 * Takes the labour, sentiment, health and food tables from the models and the saved game sections, the scenario
 * scalars from the scenario info, and the storage records from the storages section. The ratings hooks read the temple wage
 * bonus and the monument check live. raTempleComplex is live: it follows the
 * temple complex of the active city.
 * @param {Object} state city state from createCityState
 * @param {{parsed:Object, info:Object, models:{building?:Object, figure?:Object, taxSentiment?:number[][]}, groupBase?: (group: number) => number|null, tradeRecommendations?: number[][]}} host
 *   the parsed saved game, its scenario info (scenarioInfo), the loaded models, and the runtime base image of an image
 *   group (buildingImages.js groupRuntimeId, bound to the renderer's image tables)
 * @returns {Object} the same state, for chaining; host.scenarioText(group, entry) returns a raw text record (the robber kind)
 */
export function attachHostConfig(state, { parsed, info, models, groupBase, reasonTable, tradeRecommendations, scenarioText }) {
  const sections = parsed.sections;
  /* Export keep inputs (exportKeep.js): the trade recommendation rows and the scenario metadata section. */
  state.tradeRecommendations = tradeRecommendations ?? [];
  state.scenarioMetadata = sections.scenario;
  const buildingModel = models?.building ?? { buildings: [], houses: [] };
  const { laborersByType, buildingModels, houseModels } = buildingTablesOf(buildingModel);
  state.buildingModels = buildingModels;
  const difficulty = sectionInt32(sections.difficulty);
  const missionId = sectionByte(sections.missionId);
  const isCustomScenario = sectionInt32(sections.isCustomScenario);
  const granaryRoadAccess = new Map();
  for (const building of state.buildings) {
    if (!building || building.state !== BuildingState.InUse) continue;
    if (building.buildingType === BuildingType.Granary || building.buildingType === BuildingType.GranaryUp) {
      granaryRoadAccess.set(`${building.x},${building.y}`, building.hasRoadAccess === 1);
    }
  }
  state.difficulty = difficulty;
  // The climate byte of the scenario (native metadata difficultyLevel) that the fires, the malaria and the trade phrases read.
  state.climate = info.climate ?? 0;
  state.warningMode = missionId;
  state.missionId = missionId;
  state.tutorialFlags = Array.from(sections.tutorialFlags?.data ?? []);
  state.scenarioMode = isCustomScenario;
  state.highestBuildingId = sectionInt32(sections.highestBuilding);
  // Saved counters of the disasters, the sweep, the hurry order and the soldier/mummy limits, read back like the native load.
  for (const name of SAVED_COUNTER_CHUNKS) if (sections[name]) state[name] = sectionInt32(sections[name]);
  bindRouteStatistics(state);
  if (sections.invasionSequence) state.invasionCounter = new DataView(sections.invasionSequence.data.buffer, sections.invasionSequence.data.byteOffset).getInt16(0, true);
  if (sections.nextBuildingSerial) state.allocation = { nextSerial: sectionInt32(sections.nextBuildingSerial) };
  state.houseTaxMultipliers = buildingModel.houses.map((row) => row.fields[HOUSE_MODEL_TAX_MULTIPLIER] ?? 0);
  // An open-play scenario is never won or lost (native MissionOutcomeLive disabled cell).
  state.victoryDisabled = info.kingdomFixed !== 0;
  state.scenario = {
    debtInterestRate: sectionInt32(sections.scenario, DEBT_INTEREST_RATE_OFFSET),
    /* Money of the one bailout of a city in debt (native ScenarioMetadata bailoutAmount, read by CityDebtBailoutTick). */
    bailoutAmount: sectionInt32(sections.scenario, META.bailoutAmount),
    startYear: info.startYear,
    kingdomFixed: info.kingdomFixed,
    milestoneYears: info.milestoneYears,
    ratingGoals: info.winCriteria.ratingGoals,
    populationGoal: info.population,
    /* The native robber warning is the mission id and the scenario penalty is the custom-scenario flag. */
    robberWarning: missionId,
    scenarioPenalty: isCustomScenario,
    goals: info.goals,
    houses: info.houses,
    deadline: info.deadline,
    survival: info.survival,
    deadlineYear: sectionInt32(sections.deadlineYear),
  };
  // The scenario flag that the kingdom supplies the grain (native kingdomSuppliesGrain); the bazaars then skip granaries.
  state.kingdomSuppliesGrain = info.kingdomSuppliesGrain ?? 0;
  // The open-play byte of the scenario: nonzero selects the alternate soldier images (native alternateImages, openPlay).
  state.openPlay = (info.openPlayByte ?? 0) !== 0;
  state.alternateImages = state.openPlay;
  // The ferry queue test and the slot release that the walker actions call (native HunterFerry and WalkerDetachSlotLink).
  for (const name of ["walkerHooks", "laborerHooks", "cargoHooks"]) {
    state[name] ??= {};
    state[name].queuedForFerry ??= isQueuedForFerry;
  }
  state.cargoHooks.detachSlot ??= detachRouteSlot;
  // A mummy raised by an attack takes a patrol target around its home (native MiscPatrol, WalkerPatrolSetTarget).
  state.walkerHooks.initRoaming ??= patrolSetTarget;
  state.criminalConfig = { ...createCriminalConfig(scenarioText?.(ROBBER_TEXT_GROUP, missionId) ?? ""), robberWarning: missionId };
  state.laborConfig = laborConfigOf(state, laborersByType);
  // A compliance notice that the message policy silences sends the current request (native ScenarioRequestDispatch).
  state.onComplianceDispatch = (eventId) => dispatchRequest(state, eventId);
  state.sentimentConfig = sentimentConfigOf(state, {
    difficulty,
    taxRows: models?.taxSentiment ?? [],
    houseModels,
  });
  state.healthConfig = healthConfigOf();
  state.moneyConfig = { moneyValueForBuilding: buildingMoneyValue };
  // The house changes of the migrants (native MigrantHouseType through EvolveChange, and HouseChangeToVacantLots).
  state.migrationHooks = {
    ...state.migrationHooks,
    changeHouseType: (st, id, type) => changeHouseType(st, id, type),
    changeHouseToVacantLot: (st, id) => changeHouseToVacantLots(st, id),
  };
  state.diseaseHooks = {
    // Native DiseaseInfect: a house the plague or malaria reaches is emptied and marked sick (HousePlagueClear).
    infectHouse: (st, id) => housePlagueClear(st, id),
    nearestTerrain: (st, x, y, flag, radius) => ringTerrainSearch(st, x, y, flag, radius),
    publishMessage: (st, message, type, grid) => publish(st, message, { argument0: type, argument1: grid }),
  };
  state.houseModels = houseModels;
  state.desirabilityModels = desirabilityModelsOf(buildingModel.buildings);
  /* Map size of the scenario, read by the disease and service walkers (scenario info mapWidth and mapHeight). */
  state.mapWidth = info?.mapWidth ?? state.mapWidth;
  state.mapHeight = info?.mapHeight ?? state.mapHeight;
  state.gridBorder = info?.gridBorder ?? state.gridBorder;
  state.mapOrigin = mapOriginOf(state.buildings);
  /* Pyramid style of the scenario goals (native ScenarioGetPyramidStyle over the three goal definition ids). */
  state.pyramidStyle = pyramidStyleOfGoals(info?.requirements);
  /* Mausoleum size of the scenario goals (native ScenarioGetMausoleumSize); selects the block sprite libraries. */
  state.mausoleumSize = mausoleumSizeOfGoals(info?.requirements);
  /* Goal definition ids of the scenario: the monument slots obelisks and the sphinx register in (obeliskWork.js). */
  state.goalDefinitionIds = info?.requirements ?? [0, 0, 0];
  /* Status of the five gods (scenario info godStatus: 0 unknown, 1 local, 2 patron), read by the service coverage. */
  state.godStatus = info?.godStatus ?? [0, 0, 0, 0, 0];
  state.godConfig = godConfigOf(state);
  /* The formation recount after a new recruit (FormationCalculateFigures in RecruiterCreateSoldierLive). */
  state.recruitHooks = { recountFigures: () => calculateFigures(state) };
  state.monumentAnimation = createMonumentRegistry(state);
  loadSavedWorkSpots(state.monumentAnimation, sections);
  state.rng = createRandomGenerator(state.random?.first ?? 0, state.random?.second ?? 0);
  state.farmHooks = createFarmHooks();
  /* ProductionResourceBlocked: BuildingResourceIsPermitted, a nonzero resource permission word. */
  state.industryHooks = { ...state.industryHooks, resourceBlocked: (st, id) => (st.city.resourcePermissions?.[st.buildings[id].resourceId] ?? 0) !== 0 };
  state.foodConfig = foodConfigOf(state, { laborersByType, houseModels, granaryRoadAccess, ratioPrices: industryRatioPrices(sections.industryActive) });
  state.storages = decodeStorages(sections.storages);
  /* Formation (company) records of the save, named fields in native order (military/formations.js). */
  state.formations = decodeFormations(sections.formations);
  /* The temple wage bonus is read from the temple complex when asked; the monument completion check is hasCompletedMonumentOf. */
  state.ratingHooks = {
    get templeWageBonus() { return templeWageBonusOf(state); },
    get hasCompletedMonument() { return hasCompletedMonumentOf(state); },
    /* RatingsCulture, RatingsProsperityCap and RatingsMonumentValue of the native rating context. */
    updateCulture: updateCultureRating,
    updateProsperityCap,
    get monumentValue() { return monumentGoalScore(state); },
  };
  /* The temple complex bonuses of the industry and the plants ask for the god of the complex (native BuildingGroupIndex). */
  state.industryHooks = {
    ...state.industryHooks,
    templeUpgradePresent: templeUpgradeAt,
    godGroup: (st, id) => buildingGroupIndex(st.buildings[id]),
  };
  /* Kingdom route repair (BuildingUpdateKingdomAccess repair loop, always active natively), the monument position
     finders (sun temple, library, Abu Simbel, Caesareum, lighthouse, mausoleum, royal tombs) and the removal of the
     highest building. The library reads its part widths here (native LibraryEntranceDefinition), and the pyramid entry
     comes from the entrance tables (native BuildingSpecialEntry). */
  state.libraryWidths = LIBRARY_PART_WIDTHS;
  state.kingdomHooks = {
    ...state.kingdomHooks,
    repairRoute: repairKingdomRoute,
    findPosition: monumentAccessPosition,
    findPyramidEntry: (host, id) => buildingSpecialEntry(pyramidEntranceMap(host), id),
    removeHighestBuilding,
  };
  /* Melee and corpse hooks of the soldiers (military/combat.js), the walker type columns of the figure model, the
     move speeds (the model speed column) and the runtime base image of the soldier image groups. */
  state.soldierHooks = {
    ...createSoldierCombatHooks(), ...createProjectileHooks(), ...createPlayerSoldierHooks(), updateSoldierStrength,
    /* Slot release and tile chain of the soldier walkers (native WalkerDetachSlotLink, WalkerDetachFromTile,
       WalkerAttachToTile, WalkerRefreshTileOrdinal). */
    detachSlot: detachRouteSlot,
    detachTile: (host, walker) => { const chain = ensureTileChain(host); if (chain) detachFromTile(chain, walker); },
    leaveTile: (host, walker) => { const chain = ensureTileChain(host); if (chain) detachFromTile(chain, walker); },
    attachTile: (host, walker) => { const chain = ensureTileChain(host); if (chain) attachToTile(chain, walker); },
    refreshTile: (host, walker) => { const chain = ensureTileChain(host); if (chain) refreshTileOrdinal(chain, walker); },
  };
  /* Enemy soldier movement and combat tick (military/soldierTick.js, native SoldierTickLive). */
  state.enemySoldierTick = enemySoldierTick;
  state.walkerTypes = applyEnemyProperties(walkerTypesOf(models?.figure), models?.figure,
    invasionInputsOf(sections.scenario)?.enemyKind ?? 0);
  state.figureSpeeds = Object.fromEntries(Object.entries(state.walkerTypes).map(([type, row]) => [type, row.speed]));
  state.imageGroupBases = imageGroupBasesOf(groupBase);
  /* First runtime image of any image group: the image tail of the walker actions stores runtime image ids (walkerImages.js). */
  state.groupBaseOf = groupBase ?? null;
  /* Scenario events of the save (records with named fields), the price table and the event and victory hooks. */
  state.scenarioEvents = sections.events ? decodeScenarioEvents(sections.events) : [];
  /* Invasion launch inputs (entry, exit, point slots, sea landings, enemy kind and the difficulty percentages). */
  Object.assign(state, invasionInputsOf(sections.scenario) ?? {}, { difficultyPercent: INVASION_DIFFICULTY_PERCENT });
  // Native SceneInitializeEnemyProperties writes the capped nation back to the scenario's enemy kind.
  if (state.enemyKind !== undefined) state.enemyKind = enemyNationOf(state.enemyKind);
  /* Scenario building permissions by AllowedBuilding slot (the native allowedBuildings table of the scenario). */
  state.allowedBuildings = info?.allowedBuildingSlots ?? [];
  state.trade = createEventTrade(sections.resourcePrices, state);
  state.eventHooks = {
    ...createEventHooks(),
    // The announcement text and message payload of an event (EventsAnnouncement32 and InvasionPayload of the host).
    announcementText: (st, event) => announcementText(event),
    buildPayload: (st, event, phrases) => buildPayload(st, event, phrases),
    // QuakeBreakTile and QuakeTileFree of the host.
    breakTile: (st, x, y) => earthquakeBreakTile(st, x, y),
    tileFree: (st, x, y) => (earthquakeTileFree(st, x, y) ? 1 : 0),
    // InvasionFollowup and InvasionCalledOff of the debt bailout.
    scheduleFollowup: (st, event, templateId, reason) => scheduleFollowup(st, event, templateId, reason),
    calledOff: (st, event) => callOffInvasion(event),
    // EventsCityImage: the new image of a city whose status changed.
    cityImage: (st, city) => empireCityImage(st.lifecycleContext ?? null, city, st.city?.initialRank ?? 0),
  };
  // InvasionFreeWater, InvasionTransport and InvasionCollapse of the invasion launch and the enemy landing.
  state.invasionHooks = {
    ...state.invasionHooks,
    freeWaterTile: (st, x, y) => waterFindFreeTile(st, x, y),
    // InvasionCombat (WalkerInitCombat): the warship's combat set-up, counted among the boats out.
    initCombat: (st, id) => {
      boatInitCombat(st, id);
      if (st.city) st.city.boatsOut = (st.city.boatsOut ?? 0) + 1;
    },
    initTransport: (st, id) => boatInitTransport(st, id),
    collapseCell: (st, x, y, cell) => collapseCell(st, x, y, cell),
  };
  /* Reason phrase table of the outcomes (auto reason phrases.txt, eventReasonPhrases.js). */
  state.reasonTable = reasonTable ?? null;
  /* Empire objects and routes of the save: the trade and route hooks read state.empire. */
  state.empire = readEmpire({ sections });
  state.victoryHooks = createVictoryHooks();
  /* God effects of the curses and blessings that are ported (godEffects.js); the others stay no-ops. */
  state.godEffects = createGodEffects();
  /* Building destruction of fires and curses: rubble tiles, cleared building tiles and the house population (destruction.js). */
  // WalkerDelete of the walker update: a dead walker releases its links and its record is cleared.
  state.deleteWalker = deleteWalker;
  // SoundEffectRequest of a demolition, a collapse and a fire: the host plays the slots after the tick (ui/effectSound.js).
  state.soundEffect = requestEffectSound;
  state.disaster = disasterStateOf(state, sections.messageCounts);
  state.fireHooks = {
    ...createFireHooks(),
    sound: requestEffectSound,
    // CityMessagePost of PostDisaster: the message carries the building type and its tile.
    postDisaster: (st, message, type, tile) => { if (st.cityMessages) publish(st, message, { argument0: type, argument1: tile }); },
    // BuildingSpawnDust of a collapse, and CityUndoVenueRemove of a burnt venue's main part (BuildingDestroyByFire).
    dust: (st, x, y, size, collapse) => spawnDust(st, x, y, size, collapse),
    // BuildingReleaseLinks of a burnt or collapsed building.
    releaseLinks: releaseBuildingLinks,
    removeVenue: (st, id) => {
      const main = followLink(st.buildings, id);
      if (main > 0 && main === id) undoVenueRemove(st, main, st.buildings[main].buildingType);
    },
  };
  state.city.festivalGod ??= state.city.festivalGodChoice ?? 0;
  /* Fishing points of the fishing boats (scenario metadata, eight raw slots). */
  if (info?.fishingPoints) state.fishingPoints = info.fishingPoints;
  /* River entry and exit of the ships (scenario metadata; -1 means none) and the trade and ship services of the sea. */
  if (info?.riverEntry) {
    Object.assign(state.city, {
      riverEntryX: info.riverEntry.x, riverEntryY: info.riverEntry.y,
      riverExitX: info.riverExit.x, riverExitY: info.riverExit.y,
    });
  }
  /* Earthquake point a rearmed earthquake event starts from (native EventsRearmRecurring civicEntryX and civicEntryY). */
  if (info?.earthquakeEntry) state.earthquakeEntry = info.earthquakeEntry;
  /* Scenario entry points that refuse wall and road drags (native ConstructionEntryPoints; wallPlacement.js). */
  if (info?.scenarioEntries) state.scenarioEntries = info.scenarioEntries;
  /* Grid offset of the map's first tile: map coordinates (x, y) address grid cell gridStart + y * 228 + x. */
  if (info && Number.isFinite(info.gridStart)) state.gridStart = info.gridStart;
  /* mapOrigin (read by the sim grid walkers) is the same grid index; the scenario value wins over the value read from the buildings. */
  if (Number.isFinite(state.gridStart)) state.mapOrigin = state.gridStart;
  /* The water routes and the ship and landing searches only get the grids, so the origin is kept on them too. */
  if (state.grids) state.grids.mapOrigin = state.mapOrigin;
  attachShipServices(state);
  /* A ram of a warship (native RamTarget): the ram sound request and four dust clouds on the rammed ship's tile. */
  state.shipHooks.sound ??= requestEffectSound;
  state.shipHooks.dust ??= (st, x, y) => spawnDust(st, x, y, 0, false);
  Object.defineProperty(state, "raTempleComplex", {
    /* Ra group of BuildingGroupIndex: the placed complex building is a Ra temple or a Ra temple complex. */
    get() { return templeTypeIs(state, BuildingType.TempleComplexRa) || templeTypeIs(state, BuildingType.TempleRa); },
    configurable: true,
    enumerable: true,
  });
  ensureRoutingGrids(state);
  return state;
}
