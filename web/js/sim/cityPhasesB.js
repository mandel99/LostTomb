/**
 * City tick phases, part B (TickStep owners in game/simulation/TickPhases.c): the highest building id, the well and
 * irrigation water access, the workshop and warehouse stock and the entertainment culture of the city.
 * Original owners: game/scenario/SceneRecordRebuild.c (BuildingUpdateHighestIds), game/building/Lifecycle.c
 * (CityUpdateWaterAccess, CityWorkshopStockRebuild), game/map/NativeLeafFlags.c (MapMarkWellAccess),
 * game/map/SurfaceQueries.c (MapTerrainAnyTileInSquareWith), game/commerce/WarehouseTrade.c (WarehouseRebuildStock),
 * game/population/CultureMetrics.c (EntertainmentCalculateCulture).
 * Road access is the native ring search with the road network ranks (findRoadAccess of walkerSpawn.js, MapHasRoadAccess).
 * The warehouse tutorial flags (pottery, beer and bricks stored) are checked after the stock refresh (tutorialFlags.js).
 * Dock water, vegetation and service decay are not in this module.
 */
import { BuildingState, BUILDING_CAPACITY } from "./cityState.js";
import { writeSharedId } from "./sharedIdList.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { findRoadAccess } from "./walkerSpawn.js";
import {
  checkStoredTutorial, TUTORIAL_BEER_STORED, TUTORIAL_BRICKS_STORED, TUTORIAL_POTTERY_STORED, TUTORIAL_SCRIBE,
} from "./tutorialFlags.js";

/** Stock of the warehouse tutorials: rule index, prerequisite rule, resource and minimum (CheckTutorial calls). */
const WAREHOUSE_TUTORIALS = Object.freeze([
  Object.freeze({ flag: TUTORIAL_POTTERY_STORED, prerequisite: 0, resource: ResourceId.Pottery, minimum: 200 }),
  Object.freeze({ flag: TUTORIAL_BEER_STORED, prerequisite: 0, resource: ResourceId.Beer, minimum: 300 }),
  Object.freeze({ flag: TUTORIAL_BRICKS_STORED, prerequisite: TUTORIAL_SCRIBE, resource: ResourceId.Bricks, minimum: 800 }),
]);

/** Row stride of the tile grids (native 228-wide map grid, MapGridWidth). */
const GRID_STRIDE = 228;
/** Terrain flag of irrigated land (TerrainFlagIrrigated, game/map/TerrainFlags.h). */
const TERRAIN_IRRIGATED = 2 ** 24;
/** Scan radius of a well, in tiles (CityUpdateWaterAccess WellRadius). */
const WELL_RADIUS = 2;
/** Largest well count kept in the well list (CityUpdateWaterAccess MaxWells). */
const MAX_WELLS = 499;
/** Farm building types (game/scenario/SceneIndustry.c BuildingTypeIsFarm). */
const FARM_TYPES = new Set([100, 101, 102, 103, 104, 105, 196, 224]);
/** Resource count of the workshop stock tables (UnusedResource). */
const WORKSHOP_RESOURCE_COUNT = 27;
/** Resource count of the warehouse stock tables (WarehouseResourceCount). */
const WAREHOUSE_RESOURCE_COUNT = 36;
/** Storage capacity of one warehouse room (WarehouseTrade.c RoomCapacity). */
const ROOM_CAPACITY = 400;
/** Warehouse yard upgraded to the later building type (WarehouseYardUpgraded, WarehouseTrade.h). */
const WAREHOUSE_YARD_UPGRADED = 193;
/** Road access codes of a yard (WarehouseTrade.c RoadNone, RoadAtFootprint, RoadNearby). */
const RoadAccess = Object.freeze({ none: 0, atFootprint: 1, nearby: 2 });
/** Footprint size of the nearby road search of a yard (WarehouseTrade.c RoadNearbySize). */
const ROAD_NEARBY_SIZE = 3;
/** Input model of a workshop without a secondary input (WorkshopInputIds.h WorkshopInputNone). */
const WORKSHOP_INPUT_NONE = 0;
/** Building count of the culture pass (EntertainmentCalculateCulture CultureBuildingLimit). */
const CULTURE_BUILDING_LIMIT = 4000;
/** Beer resource that the grand festival needs (CultureMetrics.c CultureBeerResource). */
const BEER_RESOURCE = 15;
/** Festival size values (game/religion/GodIds.h). */
const FESTIVAL_LARGE = 2;
const FESTIVAL_GRAND = 3;
/** Entertainment advice mode of the zoo (CultureMetrics.c VenueZoo). */
const VENUE_ZOO = 5;
/** Advice modes of the four show venues, in native order (VenueJugglers, VenueMusicians, VenueDancers, VenueSenet). */
const VENUE_ADVICE_MODES = Object.freeze([1, 2, 3, 4]);

/** Building types that count as industry for the workshop stock (Lifecycle.c IsIndustryTarget, besides Brewery..Potter). */
const INDUSTRY_TYPES = new Set([
  BuildingType.SenetHouse, BuildingType.Mortuary, BuildingType.ScribalSchool, BuildingType.Library,
  BuildingType.Shipwright, BuildingType.Jeweler, BuildingType.CarpentersGuild, BuildingType.BricklayersGuild,
  BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.CattleRanch,
  BuildingType.PapyrusMaker, BuildingType.Brickworks, BuildingType.ChariotMaker, BuildingType.Zoo,
  BuildingType.ArtisansGuild, BuildingType.LampMaker, BuildingType.PaintMaker,
]);
/** Building types with the 100000 workshop capacity (Lifecycle.c WorkshopCapacity). */
const UNLIMITED_CAPACITY_TYPES = new Set([
  BuildingType.VillagePalace, BuildingType.TownPalace, BuildingType.TaxCollector, BuildingType.TaxCollectorUp,
  BuildingType.Courthouse, BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace,
]);

/**
 * Highest building id in use: the last building record whose state is not unused, and the highest id the city ever
 * had (native BuildingUpdateHighestIds, TickStepHighestIds). The native highest storage slot is not kept here: the
 * storage loops of this port walk every slot.
 * @param {Object} state city state with buildings, highestBuildingId and highestBuildingEver
 * @returns {void}
 */
export function stepHighestIds(state) {
  let highest = 0;
  const limit = Math.min(BUILDING_CAPACITY, state.buildings.length);
  for (let id = 1; id < limit; id += 1) {
    const b = state.buildings[id];
    if (b && b.state !== BuildingState.Unused) highest = id;
  }
  state.highestBuildingId = highest;
  if ((state.highestBuildingEver ?? 0) < highest) state.highestBuildingEver = highest;
}

/**
 * Returns the highest building id to scan, clamped to the building table.
 * @param {Object} state city state with buildings and highestBuildingId
 * @returns {number} the highest id
 */
function highestOf(state) {
  return Math.min(state.highestBuildingId ?? BUILDING_CAPACITY - 1, state.buildings.length - 1, BUILDING_CAPACITY - 1);
}

/**
 * Wraps a value to a signed 8-bit integer (native int8 cast).
 * @param {number} value integer value
 * @returns {number} the int8 value
 */
function int8(value) { return (value << 24) >> 24; }

/**
 * Tests whether any tile of the square of a building has a terrain flag (MapTerrainAnyTileInSquareWith). The square
 * runs from x + 1 - size to x + size - 1, as in the native query; tiles outside the map are not counted.
 * @param {Object} state city state with grids.terrain, mapOrigin, mapWidth and mapHeight
 * @param {{x: number, y: number, size: number}} b building footprint
 * @param {number} flag terrain flag mask
 * @returns {boolean} true when a tile in the square has the flag
 */
function squareHasTerrain(state, b, flag) {
  const terrain = state.grids.terrain;
  const origin = state.mapOrigin ?? 0;
  for (let y = b.y + 1 - b.size; y <= b.y + b.size - 1; y += 1) {
    if (y < 0 || y >= state.mapHeight) continue;
    for (let x = b.x + 1 - b.size; x <= b.x + b.size - 1; x += 1) {
      if (x < 0 || x >= state.mapWidth) continue;
      if ((terrain[origin + y * GRID_STRIDE + x] & flag) !== 0) return true;
    }
  }
  return false;
}

/**
 * Marks every house or building in the square around a well as having well access (native MapMarkWellAccess).
 * The square is clipped to the map.
 * @param {Object} state city state with grids.buildingIds, buildings, mapOrigin, mapWidth and mapHeight
 * @param {number} wellId building id of the well
 * @returns {void}
 */
function markWellAccess(state, wellId) {
  const well = state.buildings[wellId];
  const ids = state.grids.buildingIds;
  const origin = state.mapOrigin ?? 0;
  const left = Math.max(0, well.x - WELL_RADIUS);
  const right = Math.min(state.mapWidth - 1, well.x + WELL_RADIUS);
  const top = Math.max(0, well.y - WELL_RADIUS);
  const bottom = Math.min(state.mapHeight - 1, well.y + WELL_RADIUS);
  for (let y = top; y <= bottom; y += 1) {
    for (let x = left; x <= right; x += 1) {
      const occupant = ids[origin + y * GRID_STRIDE + x] ?? 0;
      if (occupant !== 0 && state.buildings[occupant]) state.buildings[occupant].hasWellAccess = 1;
    }
  }
}

/**
 * Water access of the wells, the farms and the houses (native CityUpdateWaterAccess). Each tick the well list is
 * rebuilt in the shared id list; a well marks the buildings around it, a farm is watered when irrigated land lies in its
 * square, and a house takes its water service as its access.
 * @param {Object} state city state with grids, buildings, mapOrigin, mapWidth and mapHeight
 * @returns {void}
 */
export function stepWaterAccess(state) {
  if (!state.grids?.terrain || !state.grids?.buildingIds) return;
  const highest = highestOf(state);
  const wellList = [];
  let wellCount = 0;
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    if (b.buildingType === BuildingType.Well) {
      wellList[wellCount] = id;
      writeSharedId(state, wellCount, id);
      wellCount += 1;
      if (wellCount > MAX_WELLS) wellCount = MAX_WELLS;
    } else if (!b.houseSize) {
      if (FARM_TYPES.has(b.buildingType)) {
        b.waterAccessState = squareHasTerrain(state, b, TERRAIN_IRRIGATED) ? 1 : 0;
      }
    } else {
      b.waterAccessState = 0;
      b.hasWellAccess = 0;
      if (b.houseWaterService) b.waterAccessState = 1;
    }
  }
  for (let index = 0; index < wellCount; index += 1) markWellAccess(state, wellList[index]);
}

/**
 * Capacity of one workshop for the stock sums (native WorkshopCapacity).
 * @param {number} type building type
 * @returns {number} the capacity
 */
export function workshopCapacity(type) {
  if (type === BuildingType.SenetHouse || type === BuildingType.ScribalSchool) return 300;
  if (type === BuildingType.Mortuary || type === BuildingType.Library) return 500;
  if (UNLIMITED_CAPACITY_TYPES.has(type)) return 100000;
  return 200;
}

/**
 * Whether a building type is an industry that holds workshop stock (native IsIndustryTarget).
 * @param {number} type building type
 * @returns {boolean} true for the industry types
 */
function isIndustryTarget(type) {
  return (type >= BuildingType.Brewery && type <= BuildingType.Potter) || INDUSTRY_TYPES.has(type);
}

/**
 * Finds the road access of a footprint (native MapHasRoadAccess through findRoadAccess).
 * @param {Object} state city state with grids and mapOrigin
 * @param {{x: number, y: number, size: number}} b footprint
 * @returns {boolean} true when a road is near the footprint
 */
function hasRoad(state, b) {
  return findRoadAccess(state.grids, b, state.mapOrigin ?? 0, state) !== null;
}

/**
 * Rebuilds the raw-material stock and free space of the workshops of player one (native CityWorkshopStockRebuild):
 * each connected industry adds its stock and its free capacity for its output and, when it has one, its secondary input.
 * Runs only when the second player slot is active (native CityWorkshopStockUpdate).
 * @param {Object} state city state with cities, buildings, grids and highestBuildingId
 * @returns {void}
 */
export function stepWorkshopStock(state) {
  if (!state.grids?.terrain || !state.cities[1]?.playerActive) return;
  const city = state.cities[1];
  city.workshopStock.fill(0, 0, WORKSHOP_RESOURCE_COUNT);
  city.workshopSpace.fill(0, 0, WORKSHOP_RESOURCE_COUNT);
  const highest = highestOf(state);
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !isIndustryTarget(b.buildingType)) continue;
    b.hasRoadAccess = 0;
    if (!hasRoad(state, b)) continue;
    b.hasRoadAccess = 1;
    const capacity = workshopCapacity(b.buildingType);
    const space = capacity - b.storedAmount;
    city.workshopSpace[b.subtype] += space < 0 ? 0 : space;
    city.workshopStock[b.subtype] += b.storedAmount;
    if (b.secondaryResourceModel !== WORKSHOP_INPUT_NONE) {
      const inputSpace = capacity - b.secondaryInputStock;
      city.workshopSpace[b.secondaryResourceModel] += inputSpace < 0 ? 0 : inputSpace;
      city.workshopStock[b.secondaryResourceModel] += b.secondaryInputStock;
    }
  }
}

/**
 * Walks the previous-part links of a warehouse part to its yard (native BuildingFollowLink).
 * @param {Object} state city state with buildings
 * @param {number} id any part id
 * @returns {number} the root yard id
 */
function yardOf(state, id) {
  let current = id;
  for (let step = 0; step < BUILDING_CAPACITY; step += 1) {
    const previous = state.buildings[current]?.prevPartBuildingId ?? 0;
    if (!previous) break;
    current = previous;
  }
  return current;
}

/**
 * Rebuilds the storage space and the stock of the warehouses of player one (native WarehouseRebuildStock, without the
 * tutorial checks): each yard gets its road access, and each room of an accessible yard adds its capacity and stock.
 * Runs only when the first player slot is active (native WarehouseUpdateStock).
 * @param {Object} state city state with cities, buildings, grids and highestBuildingId
 * @returns {void}
 */
export function stepWarehouseStock(state) {
  if (!state.grids?.terrain || !state.cities[1]?.playerActive) return;
  const city = state.cities[1];
  city.storageSpace.fill(0, 0, WAREHOUSE_RESOURCE_COUNT);
  city.resourcesStored.fill(0, 0, WAREHOUSE_RESOURCE_COUNT);
  const highest = highestOf(state);
  for (let id = 1; id <= highest; id += 1) {
    const yard = state.buildings[id];
    if (!yard || yard.state !== BuildingState.InUse || !isYard(yard)) continue;
    const footprint = { x: yard.x, y: yard.y, size: yard.size };
    yard.hasRoadAccess = RoadAccess.none;
    if (hasRoad(state, footprint)) yard.hasRoadAccess = RoadAccess.atFootprint;
    else if (hasRoad(state, { x: yard.x, y: yard.y, size: ROAD_NEARBY_SIZE })) yard.hasRoadAccess = RoadAccess.nearby;
  }
  for (let id = 1; id <= highest; id += 1) {
    const room = state.buildings[id];
    if (!room || room.state !== BuildingState.InUse || room.buildingType !== BuildingType.StorageRoom) continue;
    const access = state.buildings[yardOf(state, id)]?.hasRoadAccess ?? RoadAccess.none;
    if (access === RoadAccess.none) continue;
    room.hasRoadAccess = access;
    if (room.subtype === 0) {
      city.storageSpace[0] += ROOM_CAPACITY;
    } else {
      const stock = room.storedAmount;
      city.storageSpace[room.subtype] += ROOM_CAPACITY - stock;
      city.resourcesStored[room.subtype] += stock;
    }
  }
  for (const tutorial of WAREHOUSE_TUTORIALS) {
    checkStoredTutorial(state, tutorial.flag, tutorial.prerequisite, city.resourcesStored, tutorial.resource, tutorial.minimum);
  }
}

/**
 * Whether a building is a warehouse yard (native WarehouseTrade.c IsYard).
 * @param {{buildingType: number}} b building record
 * @returns {boolean} true for the two yard types
 */
function isYard(b) {
  return b.buildingType === BuildingType.StorageYard || b.buildingType === WAREHOUSE_YARD_UPGRADED;
}

/**
 * Counts one show venue: a venue with show days counts a show, a venue without one adds its weight to the no-show
 * total (native CultureShow).
 * @param {number[]} counts [shows, no-shows]
 * @param {Object} b venue building record
 * @param {number} day show slot: 0 jugglers, 1 musicians, 2 dancers
 * @param {number} weight weight of a no-show
 * @returns {void}
 */
function countShow(counts, b, day, weight) {
  const days = day === 0 ? b.jugglerShowDays : day === 1 ? b.musicianShowDays : b.dancerShowDays;
  if (days) counts[0] += 1;
  else counts[1] += weight;
}

/**
 * Entertainment culture of the city (native EntertainmentCalculateCulture): the averages of the houses, the venue
 * show counts, the advice mode of the entertainment advisor and the festival costs of the current population.
 * The venue shows are stored flat as the native [venue][jugglers, musicians, dancers, senet] pairs.
 * @param {Object} state city state with buildings and city
 * @returns {void}
 */
export function stepEntertainment(state) {
  const city = state.city;
  const buildings = state.buildings;
  const shows = [[0, 0], [0, 0], [0, 0], [0, 0]];
  const zoo = [0, 0];
  let houses = 0;
  city.averageEntertainment = 0;
  city.averageReligion = 0;
  city.averageEducation = 0;
  city.averageHealth = 0;
  const limit = Math.min(CULTURE_BUILDING_LIMIT, buildings.length);
  for (let id = 1; id < limit; id += 1) {
    const b = buildings[id];
    if (!b || b.state !== BuildingState.InUse || !b.houseSize) continue;
    houses += 1;
    city.averageEntertainment += int8(b.houseEntertainment);
    city.averageReligion += int8(b.houseGodCount);
    city.averageEducation += int8(b.houseEducationLevel);
    city.averageHealth += int8(b.houseHealthLevel);
  }
  if (houses !== 0) {
    city.averageEntertainment = Math.trunc(city.averageEntertainment / houses);
    city.averageReligion = Math.trunc(city.averageReligion / houses);
    city.averageEducation = Math.trunc(city.averageEducation / houses);
    city.averageHealth = Math.trunc(city.averageHealth / houses);
  }
  for (let id = 1; id < limit; id += 1) {
    const b = buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    switch (b.buildingType) {
      case BuildingType.Booth: countShow(shows[0], b, 0, 1); break;
      case BuildingType.Bandstand:
        countShow(shows[0], b, 0, 2);
        countShow(shows[1], b, 1, 2);
        break;
      case BuildingType.Pavilion:
        countShow(shows[0], b, 0, 3);
        countShow(shows[1], b, 1, 3);
        countShow(shows[2], b, 2, 3);
        break;
      case BuildingType.SenetHouse: countShow(shows[3], b, 0, 100); break;
      case BuildingType.Zoo: countShow(zoo, b, 0, 100); break;
      default: break;
    }
  }
  for (let venue = 0; venue < shows.length; venue += 1) {
    city.venueShows[venue * 2] = shows[venue][0];
    city.venueShows[venue * 2 + 1] = shows[venue][1];
  }
  city.festivalSquareShows = zoo[0];
  city.festivalSquareNoShows = zoo[1];
  city.entertainmentAdviceMode = adviceMode(shows, zoo);
  const population = city.population;
  city.festivalCosts[0] = Math.trunc(population / 20) + 10;
  city.festivalCosts[1] = Math.trunc(population / 10) + 20;
  city.festivalCosts[2] = Math.trunc(population / 5) + 40;
  city.festivalGrandBeer = (Math.trunc(population / 500) + 1) * 100;
  city.festivalGrandUnavailable = 0;
  if (city.resourcesStored[BEER_RESOURCE] < city.festivalGrandBeer) {
    city.festivalGrandUnavailable = 1;
    if (city.festivalSizeChoice === FESTIVAL_GRAND) city.festivalSizeChoice = FESTIVAL_LARGE;
  }
}

/**
 * Advice mode of the entertainment advisor: the venue with the most no-show weight, the zoo last (native order).
 * @param {number[][]} shows [shows, no-shows] of the four show venues
 * @param {number[]} zoo [shows, no-shows] of the zoo
 * @returns {number} the advice mode, 0 when no venue is counted
 */
function adviceMode(shows, zoo) {
  let most = 0;
  let mode = 0;
  for (let venue = 0; venue < shows.length; venue += 1) {
    if (shows[venue][1] > most) {
      most = shows[venue][1];
      mode = VENUE_ADVICE_MODES[venue];
    }
  }
  if (zoo[1] > most) mode = VENUE_ZOO;
  return mode;
}
