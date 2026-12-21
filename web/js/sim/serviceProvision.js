/**
 * Service provision of the walkers that visit houses: a service walker stamps the access level of every house within
 * two tiles of its position (native population/ServiceProvision.c ServiceScan and the Stamp effect) with the freshness
 * value that the daily culture decay then counts down. Original owners: game/walker/ServiceDispatchLive.c
 * (WalkerDispatchServiceLive chooses the house effect per walker type) and game/population/ServiceProvision.c.
 * The market effect (the bazaar trader hands food and goods to the houses it passes, HouseMarketSupply) is in
 * bazaarStock.js. The crime and the disease effects of ServiceProvision.c are not ported here.
 */
import { houseMarketSupply } from "./bazaarStock.js";

/** Row stride of the tile grids (native 228-wide map grid). */
const GRID_STRIDE = 228;
/** Scan radius around a visiting walker, in tiles (ServiceProvision.c ServiceScan calls with radius 2). */
const SERVICE_RADIUS = 2;
/** Freshness value a house access level is stamped with (ServiceProvision.c Stamp effect). */
const ACCESS_STAMP = 96;
/** Tax collector stamp: the service value written to a house instead of an access level (Tax effect). */
const TAX_SERVICE_STAMP = 50;
/** Upper clamp of the houses-covered count a service building keeps (WalkerDispatchServiceLive). */
const HOUSES_COVERED_MAX = 300;
/** First and last temple building types, in the order of the five gods (BuildingTypeIds.h TempleOsiris..TempleComplexBast). */
const TEMPLE_FIRST = 60;
const TEMPLE_LAST = 69;
/** Number of gods with a temple access level in a house. */
const GOD_COUNT = 5;

/** Walker type ids of the house-visiting service walkers (walker/WalkerTypeIds.h). */
export const ServiceWalkerType = Object.freeze({
  laborSeeker: 5,
  taxCollector: 7,
  marketTrader: 26,
  juggler: 15,
  musician: 16,
  dancer: 17,
  senetPlayer: 18,
  priest: 27,
  teacher: 29,
  librarian: 30,
  waterCarrier: 87,
  dentist: 31,
  physician: 32,
  herbalist: 33,
  embalmer: 34,
  magistrate: 89,
  zookeeper: 105,
});

/** House access field stamped by each walker type (the house record field names, see cityState.js BuildingField). */
const ACCESS_FIELD_BY_WALKER = Object.freeze(new Map([
  [ServiceWalkerType.juggler, "houseBoothAccess"],
  [ServiceWalkerType.musician, "houseBandstandAccess"],
  [ServiceWalkerType.dancer, "housePavilionAccess"],
  [ServiceWalkerType.senetPlayer, "houseSenetAccess"],
  [ServiceWalkerType.zookeeper, "houseZooAccess"],
  [ServiceWalkerType.teacher, "houseSchoolAccess"],
  [ServiceWalkerType.librarian, "houseLibraryAccess"],
  [ServiceWalkerType.waterCarrier, "houseWaterService"],
  [ServiceWalkerType.dentist, "houseDentistAccess"],
  [ServiceWalkerType.physician, "housePhysicianAccess"],
  [ServiceWalkerType.herbalist, "houseApothecaryAccess"],
  [ServiceWalkerType.embalmer, "houseMortuaryAccess"],
  [ServiceWalkerType.magistrate, "houseCourthouseAccess"],
]));

/**
 * Stamps one building when it is a house with people in it (native Stamp: a house needs a size and a population).
 * @param {Object} state city state with buildings
 * @param {number} id building index, 0 for none
 * @param {(house: Object) => void} apply writes the stamp to the house record
 * @returns {number} 1 when the house was stamped, else 0
 */
function stampHouse(state, id, apply) {
  if (id <= 0) return 0;
  const house = state.buildings[id];
  if (!house || !house.houseSize || house.housePopulation <= 0) return 0;
  apply(house);
  return 1;
}

/**
 * Applies a stamp to every house within the scan radius of a tile, clipped to the map (native ServiceScan).
 * @param {Object} state city state with grids.buildingIds, buildings, mapWidth and mapHeight
 * @param {number} x tile x of the walker
 * @param {number} y tile y of the walker
 * @param {(house: Object) => void} apply writes the stamp to one house
 * @returns {number} number of houses stamped
 */
export function serviceScan(state, x, y, apply) {
  const width = state.mapWidth;
  const height = state.mapHeight;
  const left = Math.max(0, x - SERVICE_RADIUS);
  const top = Math.max(0, y - SERVICE_RADIUS);
  const right = Math.min(width - 1, x + SERVICE_RADIUS);
  const bottom = Math.min(height - 1, y + SERVICE_RADIUS);
  const origin = state.mapOrigin ?? 0;
  const ids = state.grids.buildingIds;
  let count = 0;
  for (let row = top; row <= bottom; row += 1) {
    for (let column = left; column <= right; column += 1) {
      count += stampHouse(state, ids[origin + row * GRID_STRIDE + column] ?? 0, apply);
    }
  }
  return count;
}

/**
 * Chooses the house stamp of a service walker: the access level of its type, the god access of a priest from the
 * temple it is based on, or the tax collector's service value. Returns null for walker types without a house effect.
 * @param {Object} state city state with buildings
 * @param {Object} walker walker record fields (type, buildingId)
 * @returns {((house: Object) => void) | null} the stamp, or null
 */
function houseStampOf(state, walker) {
  if (walker.type === ServiceWalkerType.taxCollector) {
    return (house) => { house.taxCollectorService = TAX_SERVICE_STAMP; };
  }
  if (walker.type === ServiceWalkerType.marketTrader) {
    return (house) => { houseMarketSupply(state, house.id, walker.buildingId); };
  }
  if (walker.type === ServiceWalkerType.priest) {
    const kind = state.buildings[walker.buildingId]?.buildingType ?? 0;
    if (kind < TEMPLE_FIRST || kind > TEMPLE_LAST) return null;
    const god = (kind - TEMPLE_FIRST) % GOD_COUNT;
    return (house) => {
      if (!house.houseGodAccess) house.houseGodAccess = Array(GOD_COUNT).fill(0);
      house.houseGodAccess[god] = ACCESS_STAMP;
    };
  }
  // The labor seeker (HouseServiceLaborSeeker) writes no house field: its visit only counts the houses it covers.
  if (walker.type === ServiceWalkerType.laborSeeker) return () => {};
  const field = ACCESS_FIELD_BY_WALKER.get(walker.type);
  if (!field) return null;
  return (house) => { house[field] = ACCESS_STAMP; };
}

/**
 * One visit of a house-serving walker at its tile (native WalkerDispatchServiceLive): the houses around it get their
 * stamp, and the walker's home building counts the houses it covered (clamped to the native maximum).
 * @param {Object} state city state with grids.buildingIds, buildings, mapWidth and mapHeight
 * @param {Object} walker a living walker with type, x, y and buildingId
 * @returns {number} number of houses stamped this visit
 */
export function provideServiceVisit(state, walker) {
  if (!state.grids?.buildingIds) return 0;
  const apply = houseStampOf(state, walker);
  if (!apply) return 0;
  const count = serviceScan(state, walker.x, walker.y, apply);
  const home = state.buildings[walker.buildingId];
  if (home && walker.buildingId > 0) {
    const covered = ((home.housesCovered ?? 0) + count) << 16 >> 16;
    home.housesCovered = Math.min(HOUSES_COVERED_MAX, covered);
  }
  return count;
}
