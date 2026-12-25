/**
 * City migration and housing capacity: the housing capacity rebuild (phase 22), the migration tick (phase 23) and
 * the overcrowding step (phase 24), with the census helpers they use and the walkers they create.
 * Original owners: game/population/Migration.c (HousingRebuildCapacity, PopulationManagerProcessImmigration,
 * PopulationManagerProcessEmigration, CityPopulationChange, MigrationCreateImmigrants, MigrationCreateEmigrants,
 * PopulationManagerHandleHouseOverpopulation, PopulationManagerUpdateMigration, PopulationManagerMonthlyUpdate,
 * PopulationUpdateWorkforce), game/population/AgeCounts.c (census add and remove, working age),
 * game/population/Displaced.c (CitySpawnDisplacedPopulation), game/population/PlayerCensusLive.c
 * (PopulationAddDisplacedToCensus) and game/population/Migration.h (group sizes and walker types).
 *
 * Port-only fields (not in the save file, read with defaults of 0 when missing): on a city record
 * totalCapacity, playerActive, displacedPopulation, immigratedToday, emigratedToday, immigrationQueue,
 * emigrationQueue, immigrationAmountPerBatch, emigrationAmountPerBatch, immigrationDuration, emigrationDuration,
 * migrationNewcomers, refusedImmigrantsToday, lowerClassPercentage, workingAgePopulation, laborAvailable,
 * kingdomEntryX/Y and kingdomExitX/Y (the map entry and exit, set by the host); on a building record
 * immigrantWalkerId, housePopulationRoom, houseHighestPopulation and houseIsMerged; on the state
 * populationMilestones (9 flags), houseIds (the house list of the last capacity step) and grids (terrain flags).
 * Host hooks in state.migrationHooks (all optional): changeHouseType(state, buildingId, type),
 * changeHouseToVacantLot(state, buildingId). A changed migration percentage posts the migration warning
 * (migrationWarnings.js).
 *
 * The native house list cursor (houseIndex) only steps the loops here; no step reads it between the calls.
 */
import { AGE_BUCKET_COUNT, BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { adjustByPercentage, scaleValueToPercent } from "./percentage.js";
import { createWalkerRecord, spawnedRecord } from "./walkerSpawn.js";
import { WalkerDirection } from "./walkers.js";
import { MessageId, publish } from "./cityMessages.js";
import { runYearlyPopulationUpdate } from "./yearlyPopulation.js";
import { postMigrationMessage, NO_TOOL } from "./migrationWarnings.js";
import { listBuildings, listedBuildingIds } from "./buildingList.js";

/** Mask of a 16-bit house population (the native int16 field, read as unsigned). */
const UINT16_MASK = 65535;
/** Width of the city grids (cells per row); a grid offset is y * GRID_SIZE + x. */
const GRID_SIZE = 228;
/** Player index of the second city record (MigrationSecondPlayer). */
const SECOND_PLAYER = 1;
/** People moved by one walker group (MigrationGroupSize). */
const GROUP_SIZE = 4;
/** Room in a house from which immigrants are placed in the first pass (MigrationLargeRoom). */
const LARGE_ROOM = 8;
/** Number of house levels checked for emigration (MigrationEmigrationLevels). */
const EMIGRATION_LEVELS = 10;
/** Ticks an immigrant waits before it walks (MigrationArrivalDelay). */
const ARRIVAL_DELAY = 10;
/** Mask of the spawn wait value of a house (MigrationDelayMask). */
const DELAY_MASK = 127;
/** Mask of a random pool value that gives an age bucket (AgeCounts.c). */
const AGE_MASK = 63;
/** Building state written when a house is removed by overpopulation (MigrationBuildingDeleted, value 2). */
const BUILDING_DELETED_STATE = BuildingState.Undo;
/** Population at which migration stops (PopulationLimit). */
const POPULATION_LIMIT = 200000;
/** Soldiers and enemies in the city above which immigration stops (SoldierLimit). */
const SOLDIER_LIMIT = 3;
/** Population below which the city cannot send emigrants (MinimumEmigrationPopulation). */
const MINIMUM_EMIGRATION_POPULATION = 101;
/** Batch size before the percentage is applied (BaseBatchSize). */
const BASE_BATCH_SIZE = 12;
/** Monthly updates the opposite migration waits after a change (OppositeDirectionDelay). */
const OPPOSITE_DIRECTION_DELAY = 2;
/** Batches smaller than this accumulate in a queue (MinimumBatch in RunBatch). */
const MINIMUM_BATCH = 4;
/** House levels below this count as the lower class (LowerClassLevels). */
const LOWER_CLASS_LEVELS = 14;
/** Percentage of the population of working age (WorkingAgePercent). */
const WORKING_AGE_PERCENT = 60;
/** Tiles of a merged house (MergedHouseTileCount). */
const MERGED_HOUSE_TILES = 4;
/** Population milestones (500 to 25000) with their messages from MessageId.PopulationMilestone. */
const POPULATION_MILESTONES = Object.freeze([500, 1000, 2000, 3000, 5000, 10000, 15000, 20000, 25000]);
/** Action of a newly created migrant walker; the native created and start actions share this value. */
const CREATED_ACTION = 8;

/** Migrant walker actions (WalkerActionIds.h MigrantActionStart to MigrantActionLeaving). */
export const MigrantAction = Object.freeze({
  start: CREATED_ACTION,
  created: CREATED_ACTION,
  walking: 9,
  entering: 10,
  leaving: 11,
});

/** Walker types of the migration walkers (Migration.h and WalkerTypeIds.h). */
export const MigrantWalkerType = Object.freeze({ immigrant: 1, emigrant: 2, homeless: 3 });

/**
 * Reads a possibly missing numeric field as a 32-bit integer.
 * @param {*} value the field value
 * @returns {number} the value as int32, or 0 when it is missing
 */
export function num(value) {
  return value === undefined || value === null ? 0 : value | 0;
}

/**
 * Grid offset of a map tile (native gridStart + y * 228 + x; map coordinates start at the grid start of the scenario).
 * @param {number} x map x
 * @param {number} y map y
 * @param {number} [gridStart] grid offset of the map's first tile (scenario mapGridStart)
 * @returns {number} the offset in the city grids
 */
export function gridOffsetOf(x, y, gridStart = 0) {
  return num(gridStart) + num(y) * GRID_SIZE + num(x);
}

/**
 * Whether a building type is one of the house types (HouseCrudeHut to HousePalatialEstate).
 * @param {number} type BuildingType value
 * @returns {boolean} true for a house type
 */
export function isHouseType(type) {
  return type >= BuildingType.HouseCrudeHut && type <= BuildingType.HousePalatialEstate;
}

/**
 * Rebuilds the building list as the house list (HousePopulationRebuildList): the buildings in use with a house size, in
 * record order.
 * @param {{buildings: Array<Object>}} state city state
 * @returns {Int16Array} building ids of the houses
 */
export function rebuildHouseList(state) {
  const houses = [];
  const buildings = state.buildings;
  for (let id = 1; id < buildings.length; id += 1) {
    const building = buildings[id];
    if (building && building.state === BuildingState.InUse && num(building.houseSize) !== 0) houses.push(id);
  }
  return listBuildings(state, houses);
}

/**
 * The record of a listed building. The list may hold what an older rebuild left (the lift list, or the entries of a
 * loaded file), so an id need not be a house: a record the table lacks reads as the blank record.
 * @param {Object} state city state
 * @param {number} id listed building id
 * @returns {Object} the building record
 */
function listedRecord(state, id) {
  return state.buildings[id] ?? BLANK_RECORD;
}

/** Stands for a building record the table does not hold: every field reads as zero. */
const BLANK_RECORD = Object.freeze({});

/**
 * Maximum people of a house, doubled tiles counted for a merged house (HouseCapacity in MigrantActionsLive.c).
 * @param {{houseModels?: Array<Object>}} state city state with the house models by subtype
 * @param {Object} house building record
 * @returns {number} people the house holds
 */
export function houseCapacity(state, house) {
  const people = num(state.houseModels?.[num(house.subtype)]?.maxPeople);
  return num(house.houseIsMerged) !== 0 ? people * MERGED_HOUSE_TILES : people;
}

/**
 * Whether a house carries plague (the native plague byte of the house record, houseDiseaseState).
 * @param {Object} house building record
 * @returns {boolean} true when the house is plagued
 */
export function isPlagued(house) {
  return num(house.houseDiseaseState) !== 0;
}

/**
 * The record of the current city.
 * @param {{cities: Array<Object>, currentCity: number}} state city state
 * @returns {Object} the city record of the current player
 */
export function currentCityOf(state) {
  return state.cities[state.currentCity];
}

/**
 * Adds people to the age buckets, each from the random pool; alternate draws go to the young ages (AgeCounts.c).
 * @param {Object} state city state with the rng pool
 * @param {number[]} ages age buckets of the city (updated)
 * @param {number} people people to add
 * @returns {void}
 */
export function addToCensus(state, ages, people) {
  const pool = state.rng.pool;
  let cursor = state.rng.poolIndex;
  let alternate = 0;
  for (let remaining = people; remaining > 0; remaining -= 1) {
    let age = pool[cursor] & AGE_MASK;
    if (age > 50) age -= 30;
    else if (age < 10 && alternate !== 0) age += 20;
    ages[age] += 1;
    cursor += 1;
    if (cursor >= AGE_BUCKET_COUNT) cursor = 0;
    alternate = alternate ? 0 : 1;
  }
}

/**
 * Removes people from the age buckets: first by the random pool, then from the age bucket 10 onward (AgeCounts.c).
 * @param {Object} state city state with the rng pool
 * @param {number[]} ages age buckets of the city (updated)
 * @param {number} people people to remove
 * @returns {void}
 */
export function removeFromCensus(state, ages, people) {
  const pool = state.rng.pool;
  let cursor = state.rng.poolIndex;
  let misses = 0;
  // The native count is unsigned: a negative count empties the census.
  let remaining = people >>> 0;
  while (remaining !== 0 && misses < AGE_BUCKET_COUNT) {
    const age = pool[cursor] & AGE_MASK;
    if (ages[age] > 0) {
      ages[age] -= 1;
      remaining -= 1;
      misses = 0;
    } else {
      misses += 1;
    }
    cursor = (cursor + 1) % AGE_BUCKET_COUNT;
  }
  cursor = 10;
  misses = 0;
  while (remaining !== 0 && misses < AGE_BUCKET_COUNT) {
    if (ages[cursor] > 0) {
      ages[cursor] -= 1;
      remaining -= 1;
      misses = 0;
    } else {
      misses += 1;
    }
    cursor = (cursor + 1) % AGE_BUCKET_COUNT;
  }
}

/**
 * Sums the age buckets into the city population and keeps the highest population.
 * @param {Object} city city record
 * @returns {void}
 */
function recountPopulation(city) {
  let total = 0;
  for (let age = 0; age < AGE_BUCKET_COUNT; age += 1) total = (total + city.peopleAtAge[age]) | 0;
  city.population = total;
  if (city.highestPopulation < total) city.highestPopulation = total;
}

/**
 * Applies a census change to a city and recounts its population (CityPopulationChange).
 * @param {Object} state city state
 * @param {number} playerId city index
 * @param {number} change people added (positive) or removed (negative)
 * @returns {void}
 */
export function changeCityPopulation(state, playerId, change) {
  const city = state.cities[playerId];
  city.populationLastChange = change;
  if (change < 0) removeFromCensus(state, city.peopleAtAge, -change);
  else if (change > 0) addToCensus(state, city.peopleAtAge, change);
  recountPopulation(city);
}

/**
 * Moves people from the displaced count into the census (PopulationAddDisplacedToCensus).
 * @param {Object} state city state
 * @param {number} playerId city index
 * @param {number} people people who joined a house
 * @returns {void}
 */
export function addDisplacedToCensus(state, playerId, people) {
  const city = state.cities[playerId];
  city.displacedPopulation = num(city.displacedPopulation) - people;
  addToCensus(state, city.peopleAtAge, people);
  recountPopulation(city);
}

/**
 * Counts homeless people out of the census (CityPopulationRemoveHomeless).
 * @param {Object} state city state
 * @param {number} playerId city index
 * @param {number} people homeless people
 * @returns {void}
 */
export function removeHomelessFromCensus(state, playerId, people) {
  const city = state.cities[playerId];
  city.displacedPopulation = num(city.displacedPopulation) + people;
  removeFromCensus(state, city.peopleAtAge, people);
  recountPopulation(city);
}

/**
 * Removes the people of a destroyed house from the census (CityPopulationRemovePeople): they count as removed homeless
 * of the year, leave the age buckets and the population is recounted.
 * @param {Object} state city state
 * @param {number} playerId city index
 * @param {number} people people of the house
 * @returns {void}
 */
export function removePeopleFromCensus(state, playerId, people) {
  const city = state.cities[playerId];
  city.homelessRemovedThisYear = (num(city.homelessRemovedThisYear) + people) | 0;
  removeFromCensus(state, city.peopleAtAge, people);
  recountPopulation(city);
}

/** Terrain bits of a road and of water (native TerrainMaskWaterRoad); a road tile must not be water. */
const TERRAIN_ROAD_BIT = 64;
const TERRAIN_WATER_BIT = 4;
/** Ranked road networks that the closest-road search consults (native: the first five). */
const CLOSEST_ROAD_RANKS = 5;
/** Rank of a road whose network is not among the consulted ones, and the rank of no road. */
const ROAD_RANK_UNLISTED = 11;
const ROAD_RANK_NONE = 12;

/**
 * Finds the road of the best ranked network in the box of one radius around a footprint (native
 * MapClosestRoadWithinRadius): the box is clipped to the map, a road on water does not count, and the first road of
 * the best rank in scan order wins.
 * @param {Object} state city state with grids (terrain, roadNetwork), mapWidth, mapHeight, gridStart and
 *   largestRoadNetworks
 * @param {number} x footprint column in map tiles
 * @param {number} y footprint row in map tiles
 * @param {number} size footprint size in tiles
 * @param {number} radius tiles around the footprint
 * @returns {number} grid offset of the road tile, or -1 when there is none
 */
function closestRoadWithinRadius(state, x, y, size, radius) {
  const grids = state.grids;
  const width = num(state.mapWidth) || GRID_SIZE;
  const height = num(state.mapHeight) || GRID_SIZE;
  const left = Math.max(x - radius, 0);
  const top = Math.max(y - radius, 0);
  const right = Math.min(x + size + radius - 1, width - 1);
  const bottom = Math.min(y + size + radius - 1, height - 1);
  const ranks = state.largestRoadNetworks ?? [];
  const labels = grids.roadNetwork;
  let best = ROAD_RANK_NONE;
  let bestTile = -1;
  for (let row = top; row <= bottom; row += 1) {
    for (let column = left; column <= right; column += 1) {
      const tile = gridOffsetOf(column, row, state.gridStart ?? state.mapOrigin ?? 0);
      if ((grids.terrain[tile] & (TERRAIN_ROAD_BIT | TERRAIN_WATER_BIT)) !== TERRAIN_ROAD_BIT) continue;
      let rank = ROAD_RANK_UNLISTED;
      for (let i = 0; i < CLOSEST_ROAD_RANKS && i < ranks.length; i += 1) {
        if (ranks[i].id === (labels ? labels[tile] : 0)) {
          rank = i;
          break;
        }
      }
      if (rank < best) {
        best = rank;
        bestTile = tile;
      }
    }
  }
  return bestTile;
}

/**
 * Finds the road a footprint takes (native MapRoadExistsWithinDistance): the closest-road search runs with the radius
 * 1, 2 and so on up to the distance, and the first radius with a road gives it.
 * @param {{grids?: Object}} state city state with the grids
 * @param {number} x footprint column in map tiles
 * @param {number} y footprint row in map tiles
 * @param {number} size footprint size in tiles
 * @param {number} distance largest radius
 * @returns {number} grid offset of the road tile, or -1 when there is no road
 */
export function roadNear(state, x, y, size, distance) {
  if (!state.grids?.terrain) return -1;
  for (let radius = 1; radius <= distance; radius += 1) {
    const tile = closestRoadWithinRadius(state, num(x), num(y), num(size), radius);
    if (tile >= 0) return tile;
  }
  return -1;
}

/**
 * Creates a migrant walker (native WalkerCreate of the migration steps). The steps write the record of the returned id
 * without testing it: with a full walker table that is the unused record zero (spawnedRecord).
 * @param {Object} state city state
 * @param {number} type MigrantWalkerType value
 * @param {number} playerId owner city
 * @param {number} x spawn x
 * @param {number} y spawn y
 * @returns {{id: number, walker: Object}} the walker id (0 when the table is full) and the record the step writes
 */
function newMigrantWalker(state, type, playerId, x, y) {
  const id = createWalkerRecord(state, {
    type, x, y, direction: WalkerDirection.top, owner: playerId, maxRoamLength: 0,
  });
  return { id, walker: spawnedRecord(state, id) };
}

/**
 * Creates an immigrant walker at the map entry for a house (MigrationCreateImmigrants). With a full walker table the
 * house's immigrant slot takes id 0, so the house asks again.
 * @param {Object} state city state
 * @param {number} playerId city index
 * @param {number} buildingId house the immigrants go to
 * @param {number} people people in the group (one byte)
 * @returns {void}
 */
export function createImmigrantWalker(state, playerId, buildingId, people) {
  const city = state.cities[playerId];
  const { id, walker } = newMigrantWalker(state, MigrantWalkerType.immigrant, playerId,
    num(city.kingdomEntryX), num(city.kingdomEntryY));
  const house = state.buildings[buildingId];
  house.immigrantWalkerId = id;
  const delay = num(house.spawnWaitRandom) & DELAY_MASK;
  walker.actionState = MigrantAction.created;
  walker.targetBuildingId = buildingId;
  walker.waitTicks = delay + ARRIVAL_DELAY;
  walker.displacedPeople = people & 255;
}

/**
 * Removes people from a house and sends them out as an emigrant walker (MigrationCreateEmigrants).
 * @param {Object} state city state
 * @param {number} playerId city index
 * @param {number} buildingId house the people leave
 * @param {number} people people in the group
 * @returns {void}
 */
export function createEmigrantWalker(state, playerId, buildingId, people) {
  const house = state.buildings[buildingId];
  changeCityPopulation(state, playerId, -people);
  if (people < num(house.housePopulation)) {
    house.housePopulation = num(house.housePopulation) - people;
  } else {
    house.housePopulation = 0;
    state.migrationHooks?.changeHouseToVacantLot?.(state, buildingId);
  }
  const { walker } = newMigrantWalker(state, MigrantWalkerType.emigrant, playerId, num(house.x), num(house.y));
  walker.actionState = MigrantAction.created;
  walker.waitTicks = 0;
  walker.displacedPeople = people & 255;
}

/**
 * Sends homeless people out of a house as a homeless walker (CitySpawnDisplacedPopulation).
 * @param {Object} state city state
 * @param {number} playerId city index
 * @param {number} x house x
 * @param {number} y house y
 * @param {number} people homeless people
 * @returns {void}
 */
export function spawnDisplacedWalker(state, playerId, x, y, people) {
  const { walker } = newMigrantWalker(state, MigrantWalkerType.homeless, playerId, x, y);
  walker.actionState = MigrantAction.start;
  walker.waitTicks = 0;
  walker.displacedPeople = people & 255;
  removeHomelessFromCensus(state, playerId, people);
}

/**
 * Limits the walker's group to the free room of a house; an empty house is changed to a crude hut
 * by the caller (LimitGroup in MigrantActionsLive.c).
 * @param {Object} state city state
 * @param {Object} walker migrant walker (displacedPeople is updated)
 * @param {number} houseId house the group enters
 * @param {number} capacity people the house holds
 * @returns {void}
 */
export function limitWalkerGroup(state, walker, houseId, capacity) {
  let room = capacity - num(state.buildings[houseId].housePopulation);
  if (room < 0) room = 0;
  if (room < num(walker.displacedPeople)) walker.displacedPeople = room;
}

/**
 * Adds the walker's group to a house and sets the room (JoinHouse in MigrantActionsLive.c).
 * @param {Object} state city state
 * @param {Object} walker migrant walker with displacedPeople
 * @param {number} houseId house the group joins
 * @param {number} capacity people the house holds
 * @returns {number} the people who joined
 */
export function joinHouse(state, walker, houseId, capacity) {
  const house = state.buildings[houseId];
  const people = num(walker.displacedPeople);
  house.housePopulation = (num(house.housePopulation) + people) & UINT16_MASK;
  house.housePopulationRoom = capacity - num(house.housePopulation);
  return people;
}

/**
 * Sets the monthly migration percentage from the sentiment, then the batch sizes (PopulationManagerUpdateMigration).
 * @param {Object} state city state
 * @param {number} playerId city index
 * @returns {void}
 */
function updateMigrationPercentage(state, playerId) {
  const city = state.cities[playerId];
  const previous = num(city.migrationPercentage);
  const sentiment = num(city.happiness);
  let percentage;
  if (sentiment >= 71) percentage = 100;
  else if (sentiment >= 61) percentage = 75;
  else if (sentiment >= 50) percentage = 50;
  else if (sentiment >= 41) percentage = 0;
  else if (sentiment >= 31) percentage = -10;
  else percentage = sentiment >= 21 ? -25 : -50;
  city.migrationPercentage = percentage;
  city.emigrationAmountPerBatch = 0;
  city.immigrationAmountPerBatch = 0;

  if (num(city.population) >= POPULATION_LIMIT) {
    city.migrationPercentage = 0;
    return;
  }
  const soldiers = num(city.kingdomSoldiersPresent) + num(city.enemiesInCity);
  if (soldiers > SOLDIER_LIMIT && city.migrationPercentage > 0) {
    city.migrationPercentage = 0;
    return;
  }
  percentage = city.migrationPercentage;
  if (percentage > 0) {
    if (num(city.immigrationDuration) !== 0) {
      city.immigrationDuration = num(city.immigrationDuration) - 1;
      return;
    }
    city.immigrationAmountPerBatch = adjustByPercentage(BASE_BATCH_SIZE, percentage);
    city.emigrationDuration = OPPOSITE_DIRECTION_DELAY;
  } else if (percentage < 0) {
    if (num(city.emigrationDuration) !== 0) {
      city.emigrationDuration = num(city.emigrationDuration) - 1;
      return;
    }
    if (num(city.population) < MINIMUM_EMIGRATION_POPULATION) return;
    city.emigrationAmountPerBatch = adjustByPercentage(BASE_BATCH_SIZE, -percentage);
    city.immigrationDuration = OPPOSITE_DIRECTION_DELAY;
  }
  if (previous !== city.migrationPercentage) postMigrationMessage(state, NO_TOOL);
}

/**
 * Places immigrants in houses with room: large rooms first, then any room (PopulationManagerProcessImmigration).
 * @param {Object} state city state
 * @param {number} requested immigrants to place
 * @returns {void}
 */
function processImmigration(state, requested) {
  const ids = listedBuildingIds(state);
  const playerId = state.currentCity;
  let remaining = requested;

  for (const id of ids) {
    const house = listedRecord(state, id);
    const walkerId = num(house.immigrantWalkerId);
    if (walkerId && state.walkers[walkerId]?.state !== WalkerState.Alive) house.immigrantWalkerId = 0;
  }
  for (const id of ids) {
    if (remaining <= 0) break;
    const house = listedRecord(state, id);
    if (num(house.distanceFromEntry) > 0 && num(house.housePopulationRoom) >= LARGE_ROOM &&
        !num(house.immigrantWalkerId)) {
      const group = remaining > GROUP_SIZE ? GROUP_SIZE : remaining;
      createImmigrantWalker(state, playerId, id, group);
      remaining -= group;
    }
  }
  for (const id of ids) {
    if (remaining <= 0) break;
    const house = listedRecord(state, id);
    if (num(house.distanceFromEntry) > 0) {
      const space = num(house.housePopulationRoom);
      if (space > 0 && !num(house.immigrantWalkerId)) {
        const group = remaining > space ? space : remaining;
        createImmigrantWalker(state, playerId, id, group);
        remaining -= group;
      }
    }
  }
  const city = state.cities[playerId];
  const daily = (num(city.immigratedToday) + requested - remaining) | 0;
  city.immigratedToday = daily;
  city.migrationNewcomers = (num(city.migrationNewcomers) + daily) | 0;
  if (remaining && requested === remaining) {
    city.refusedImmigrantsToday = (num(city.refusedImmigrantsToday) + remaining) | 0;
  }
}

/**
 * Sends emigrants out of houses, one house level at a time from level 0 (PopulationManagerProcessEmigration).
 * @param {Object} state city state
 * @param {number} requested emigrants to send
 * @returns {void}
 */
function processEmigration(state, requested) {
  const ids = listedBuildingIds(state);
  const playerId = state.currentCity;
  let remaining = requested;

  for (let level = 0; remaining > 0 && level < EMIGRATION_LEVELS; level += 1) {
    for (const id of ids) {
      if (remaining <= 0) break;
      const house = listedRecord(state, id);
      const people = num(house.housePopulation);
      if (people > 0 && num(house.subtype) === level) {
        const group = people >= GROUP_SIZE ? GROUP_SIZE : people;
        if (remaining > group) {
          createEmigrantWalker(state, playerId, id, group);
          remaining -= group;
        } else {
          createEmigrantWalker(state, playerId, id, remaining);
          remaining = 0;
        }
      }
    }
  }
  const city = state.cities[playerId];
  city.emigratedToday = (num(city.emigratedToday) + requested - remaining) | 0;
}

/**
 * Runs a queued batch: small batches wait in the queue until they reach the minimum (RunBatch).
 * @param {Object} state city state
 * @param {Object} city city record with the queue
 * @param {number} amount batch size
 * @param {string} queueName name of the queue field of the city
 * @param {(state: Object, requested: number) => void} allocate places the batch
 * @returns {void}
 */
function runBatch(state, city, amount, queueName, allocate) {
  if (amount <= 0) return;
  if (amount >= MINIMUM_BATCH) {
    allocate(state, amount);
    return;
  }
  const queued = amount + num(city[queueName]);
  if (queued < MINIMUM_BATCH) {
    city[queueName] = queued;
    return;
  }
  allocate(state, queued);
  city[queueName] = 0;
}

/**
 * Sets the lower-class share, the working-age population and the labour available (PopulationUpdateWorkforce).
 * @param {Object} state city state
 * @returns {void}
 */
function updateWorkforce(state) {
  let lower = 0;
  let upper = 0;
  for (const id of listedBuildingIds(state)) {
    const house = listedRecord(state, id);
    const people = num(house.housePopulation);
    if (people > 0) {
      if (num(house.subtype) < LOWER_CLASS_LEVELS) lower += people;
      else upper += people;
    }
  }
  const city = currentCityOf(state);
  city.lowerClassPercentage = scaleValueToPercent(lower, upper + lower).value;
  let workingAge = 0;
  for (let age = 20; age < 50; age += 1) workingAge = (workingAge + city.peopleAtAge[age]) | 0;
  city.workingAgePopulation = workingAge;
  const working = adjustByPercentage(workingAge, WORKING_AGE_PERCENT);
  city.workingAgePopulation = working;
  city.laborAvailable = adjustByPercentage(working, city.lowerClassPercentage);
}

/** Offset of the first milestone flag in the saved populationMilestones chunk (its first byte is unused). */
const SAVED_MILESTONE_FIRST = 1;

/**
 * Reads the population milestone flags from a saved game, so milestones already reached stay silent on load
 * (the populationMilestones chunk of the native save).
 * @param {{sections: Object<string, {data: Uint8Array}>}} parsed parsed saved game
 * @returns {number[]} one flag (0 or 1) per milestone, zeros when the chunk is missing
 */
export function milestonesFromSave(parsed) {
  const data = parsed.sections.populationMilestones?.data;
  return Array.from({ length: POPULATION_MILESTONES.length }, (_, index) => (data?.[SAVED_MILESTONE_FIRST + index] ? 1 : 0));
}

/**
 * Posts the population milestone messages once each (PopulationManagerMonthlyUpdate).
 * @param {Object} state city state
 * @returns {void}
 */
function checkMilestones(state) {
  const city = currentCityOf(state);
  if (!state.populationMilestones) state.populationMilestones = new Array(POPULATION_MILESTONES.length).fill(0);
  for (let index = 0; index < POPULATION_MILESTONES.length; index += 1) {
    if (city.population >= POPULATION_MILESTONES[index] && state.populationMilestones[index] === 0) {
      state.eventPopup = 1;
      if (state.cityMessages) publish(state, MessageId.PopulationMilestone + index);
      state.populationMilestones[index] = 1;
    }
  }
}

/**
 * Phase 22: rebuilds the house list and the room and capacity totals of the city (HousingRebuildCapacity).
 * The list stays in the building list of the city for the later phases (buildingList.js).
 * @param {Object} state city state with buildings, houseModels, cities and currentCity
 * @returns {void}
 */
export function stepHousingCapacity(state) {
  const second = state.cities[SECOND_PLAYER];
  if (second && second.playerActive) {
    second.totalCapacity = 0;
    second.roomInHouses = 0;
  }
  const ids = rebuildHouseList(state);
  const city = currentCityOf(state);
  for (const id of ids) {
    const house = state.buildings[id];
    house.housePopulationRoom = 0;
    if (num(house.distanceFromEntry) <= 0) continue;
    const capacity = houseCapacity(state, house);
    const room = capacity - num(house.housePopulation);
    city.totalCapacity = (num(city.totalCapacity) + capacity) | 0;
    city.roomInHouses = (num(city.roomInHouses) + room) | 0;
    if (!num(house.houseDiseaseState)) house.housePopulationRoom = room;
    if (num(house.housePopulation) > num(house.houseHighestPopulation)) {
      house.houseHighestPopulation = num(house.housePopulation);
    }
  }
}

/**
 * Phase 23: the monthly migration tick: the percentage, the immigration and emigration batches, the workforce
 * and the population milestones (PopulationManagerMonthlyUpdate). The yearly ageing and births run in yearlyPopulation.js.
 * @param {Object} state city state
 * @returns {void}
 */
export function stepMigration(state) {
  const playerId = state.currentCity;
  updateMigrationPercentage(state, playerId);
  const city = state.cities[playerId];
  city.immigratedToday = 0;
  city.emigratedToday = 0;
  city.refusedImmigrantsToday = 0;
  runBatch(state, city, num(city.immigrationAmountPerBatch), "immigrationQueue", processImmigration);
  runBatch(state, city, num(city.emigrationAmountPerBatch), "emigrationQueue", processEmigration);
  city.immigrationAmountPerBatch = 0;
  city.emigrationAmountPerBatch = 0;
  runYearlyPopulationUpdate(state, playerId);
  updateWorkforce(state);
  checkMilestones(state);
}

/**
 * Phase 24: houses with negative room push the excess out as homeless walkers (PopulationManagerHandleHouseOverpopulation).
 * A house whose people all leave is removed.
 * @param {Object} state city state
 * @returns {void}
 */
export function stepOvercrowding(state) {
  const playerId = state.currentCity;
  for (const id of listedBuildingIds(state)) {
    const house = listedRecord(state, id);
    const room = num(house.housePopulationRoom);
    if (room < 0) {
      spawnDisplacedWalker(state, playerId, num(house.x), num(house.y), -room);
      if (-room < num(house.housePopulation)) house.housePopulation = num(house.housePopulation) + room;
      else house.state = BUILDING_DELETED_STATE;
    }
  }
}
