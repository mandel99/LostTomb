/**
 * Service provision of the walkers that visit houses: a service walker stamps the access level of every house within
 * two tiles of its position (native population/ServiceProvision.c ServiceScan and the Stamp effect) with the freshness
 * value that the daily culture decay then counts down. Original owners: game/walker/ServiceDispatchLive.c
 * (WalkerDispatchServiceLive chooses the house effect per walker type) and game/population/ServiceProvision.c.
 * The market effect (the bazaar trader hands food and goods to the houses it passes, HouseMarketSupply) is in
 * bazaarStock.js. The crime, health, Bast and missionary effects of ServiceProvision.c and the walker branches of
 * WalkerDispatchServiceLive that use them (constable, magistrate, physician, herbalist, missionary, temple complex
 * priests) are ported below. The crime effect reaches house records only: native applies it to any building and
 * reads the house model table by its subtype, outside the 20 house rows for a non-house building.
 */
import { houseMarketSupply } from "./bazaarStock.js";
import { BuildingType } from "./buildMenu.js";
import { followLink } from "./fire.js";
import { plagueSpread } from "./disease.js";
import { SERVICE_VISIT_CHANNEL_BY_TYPE, serviceVisitIncrement } from "./serviceDecay.js";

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
/** Walker type of the scribe, which the native service dispatch returns at once for (WalkerTypeIds.h Scribe). */
const SCRIBE_TYPE = 40;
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
  missionary: 64,
  constable: 88,
  architect: 8,
  fireman: 10,
  plaguedCitizen: 98,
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
    walker.serviceMetric = 0;
    let maximum = 0;
    return (house) => {
      /* The highest tax multiplier seen (native maximumTaxMetric), cut to one byte only when it is stored for the walker phrase. */
      maximum = Math.max(maximum, state.houseModels?.[house.subtype]?.taxMultiplier ?? 0);
      walker.serviceMetric = maximum & 255;
      house.taxCollectorService = TAX_SERVICE_STAMP;
    };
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
  // Native HouseServiceWater: while the river of blood runs (the sweep countdown above 0) the water carrier serves no house
  // and counts none.
  if (walker.type === ServiceWalkerType.waterCarrier && (state.sweepCountdown ?? 0) > 0) return null;
  const field = ACCESS_FIELD_BY_WALKER.get(walker.type);
  if (!field) return null;
  return (house) => { house[field] = ACCESS_STAMP; };
}

/** Walker types whose visit has effects beyond a house stamp. */
const EXTRA_EFFECT_WALKERS = new Set([ServiceWalkerType.constable, ServiceWalkerType.missionary, ServiceWalkerType.priest]);
/** Scan radius of the missionary (HouseServiceMissionary). */
const MISSIONARY_RADIUS = 4;
/** Highest crime risk of a house (the native clamp). */
const CRIME_RISK_MAX = 1000;
/** Temple complex upgrades that enable a priest's extra effect (TempleUpgradePresent arguments). */
const RA_CRIME_UPGRADE = 1;
const SETH_CRIME_UPGRADE = 2;
const BAST_UPGRADE = 10;
/** Group indexes of the temple groups (native BuildingGroupIndex: Osiris 0, Ra 1, Ptah 2, Seth 3, Bast 4). */
const GROUP_RA = 1;
const GROUP_SETH = 3;
const GROUP_BAST = 4;
/** Ticks of decay of a service metric that is not raised (DecayOrRaise). */
const METRIC_DECAY = 10;

/**
 * Scans the square of the given radius around a tile and applies an effect to every building on it (native
 * ServiceScan with a general cell effect), clipped to the map.
 * @param {Object} state city state with grids.buildingIds, buildings, mapWidth and mapHeight
 * @param {number} x tile x of the walker
 * @param {number} y tile y of the walker
 * @param {number} radius scan radius in tiles
 * @param {(building: Object) => void} apply effect on one building record
 * @returns {void}
 */
function scanBuildings(state, x, y, radius, apply) {
  const left = Math.max(0, x - radius);
  const top = Math.max(0, y - radius);
  const right = Math.min(state.mapWidth - 1, x + radius);
  const bottom = Math.min(state.mapHeight - 1, y + radius);
  const origin = state.mapOrigin ?? 0;
  const ids = state.grids.buildingIds;
  for (let row = top; row <= bottom; row += 1) {
    for (let column = left; column <= right; column += 1) {
      const id = ids[origin + row * GRID_STRIDE + column] ?? 0;
      if (id !== 0 && state.buildings[id]) apply(state.buildings[id]);
    }
  }
}

/**
 * Crime service (native HouseServiceCrime, the Crime cell effect): every building in range (the
 * native effect does not test for a house) loses crime risk by the amount, down to the crime base of its house model and up to 1000. Returns the highest risk seen before the cut.
 * @param {Object} state city state with houseModels (crimeBase by subtype)
 * @param {number} x tile x of the walker
 * @param {number} y tile y of the walker
 * @param {number} amount crime reduction (the serviceReduction of the building model)
 * @returns {number} the highest crime risk found (native maximumCrime)
 */
export function crimeService(state, x, y, amount) {
  let maximum = 0;
  scanBuildings(state, x, y, SERVICE_RADIUS, (building) => {
    const risk = building.houseCrimeRisk | 0;
    if (risk > maximum) maximum = risk;
    let value = (risk - amount) | 0;
    const minimum = state.houseModels?.[building.subtype]?.crimeBase ?? 0;
    if (value < minimum) value = minimum;
    building.houseCrimeRisk = Math.min(CRIME_RISK_MAX, value);
  });
  return maximum;
}

/**
 * Tells whether a building record is a house type in use (the Health and Bast cell effects test).
 * @param {Object} building building record
 * @returns {boolean} true for a house in use
 */
function isHouseInUse(building) {
  return building.buildingType >= BuildingType.HouseCrudeHut && building.buildingType <= BuildingType.HousePalatialEstate && !!building.state;
}

/**
 * Health service (native HouseServicePhysicianHealth and HouseServiceApothecaryHealth, the Health cell effect): each
 * house in use in range loses the amount from the named risk field, down to zero.
 * @param {Object} state city state
 * @param {number} x tile x of the walker
 * @param {number} y tile y of the walker
 * @param {string} field house record field (housePlagueRisk for the physician, houseMalariaRisk for the herbalist)
 * @param {number} amount risk reduction (the serviceReduction of the building model)
 * @returns {void}
 */
export function healthService(state, x, y, field, amount) {
  scanBuildings(state, x, y, SERVICE_RADIUS, (building) => {
    if (!isHouseInUse(building)) return;
    const value = ((building[field] | 0) - amount) | 0;
    building[field] = value < 0 ? 0 : value;
  });
}

/**
 * Bast service (native HouseServiceBast, the Bast cell effect): each house in use in range is cured of its disease state.
 * @param {Object} state city state
 * @param {number} x tile x of the walker
 * @param {number} y tile y of the walker
 * @returns {void}
 */
export function bastService(state, x, y) {
  scanBuildings(state, x, y, SERVICE_RADIUS, (building) => {
    if (isHouseInUse(building)) building.houseDiseaseState = 0;
  });
}

/**
 * Missionary service (native HouseServiceMissionary): native huts and meeting places within four tiles lose their anger
 * (the byte that a house record keeps as its sentiment).
 * @param {Object} state city state
 * @param {number} x tile x of the walker
 * @param {number} y tile y of the walker
 * @returns {void}
 */
export function missionaryService(state, x, y) {
  scanBuildings(state, x, y, MISSIONARY_RADIUS, (building) => {
    if (building.buildingType === BuildingType.NativeHut || building.buildingType === BuildingType.NativeMeeting) building.houseSentiment = 0;
  });
}

/**
 * Raises or decays the service metric of a walker (native DecayOrRaise): a larger value replaces it, otherwise it falls by
 * ten down to zero.
 * @param {Object} walker walker record
 * @param {number} value the new metric value
 * @returns {void}
 */
function decayOrRaise(walker, value) {
  const before = walker.serviceMetric ?? 0;
  walker.serviceMetric = value > before ? value & 255 : (before > METRIC_DECAY ? before - METRIC_DECAY : 0);
}

/**
 * Tells whether the temple complex of the player carries an upgrade (native TempleUpgradePresent: the record holds the
 * upgrade or all of them).
 * @param {Object} state city state with city.templeComplexBuildingId and buildings
 * @param {number} upgrade upgrade number
 * @returns {boolean} true when the upgrade is present
 */
function templeUpgradePresent(state, upgrade) {
  const current = state.buildings[state.city.templeComplexBuildingId]?.templeUpgrade ?? 0;
  return current === 3 || current === upgrade;
}

/**
 * Temple group of a building type (native BuildingGroupIndex: temples and their complexes by god, else -1).
 * @param {number} type building type
 * @returns {number} the group index 0 to 4, or -1
 */
function templeGroupOf(type) {
  const order = [
    [BuildingType.TempleOsiris, BuildingType.TempleComplexOsiris], [BuildingType.TempleRa, BuildingType.TempleComplexRa],
    [BuildingType.TemplePtah, BuildingType.TempleComplexPtah], [BuildingType.TempleSeth, BuildingType.TempleComplexSeth],
    [BuildingType.TempleBast, BuildingType.TempleComplexBast],
  ];
  return order.findIndex((pair) => pair.includes(type));
}

/**
 * The extra effects of a priest whose temple belongs to the temple complex group (native Priest branch after the
 * religion effect): Ra and Seth complexes with their upgrade cut crime, a Bast complex with its upgrade cures disease.
 * @param {Object} state city state
 * @param {Object} walker the priest
 * @returns {void}
 */
function priestComplexEffects(state, walker) {
  if (!state.city?.templeComplexPlaced) return;
  const complex = state.city.templeComplexBuildingId;
  const group = templeGroupOf(state.buildings[complex]?.buildingType);
  if (group !== templeGroupOf(state.buildings[walker.buildingId]?.buildingType)) return;
  if (group === GROUP_RA && templeUpgradePresent(state, RA_CRIME_UPGRADE)) {
    walker.serviceMetric = crimeService(state, walker.x, walker.y, state.buildingModels?.[BuildingType.TempleComplexRa]?.serviceReduction ?? 0) & 255;
  } else if (group === GROUP_SETH && templeUpgradePresent(state, SETH_CRIME_UPGRADE)) {
    walker.serviceMetric = crimeService(state, walker.x, walker.y, state.buildingModels?.[BuildingType.TempleComplexSeth]?.serviceReduction ?? 0) & 255;
  } else if (group === GROUP_BAST && templeUpgradePresent(state, BAST_UPGRADE)) {
    bastService(state, walker.x, walker.y);
  }
}

/** Starting maximum of the risk scans (native *maximum = 1000 of the nearby service and wall scans). */
const RISK_SCAN_START = 1000;
/** Terrain flag of a wall tile (native TerrainFlagWall), whose damage value the architect lowers. */
const TERRAIN_WALL = 16384;

/**
 * Lowers a building risk around a walker (native BuildingReduceNearbyServiceValue for the fire risk and
 * MapReduceWallAndBuildingValues for the damage risk): every building within two tiles, by its first part, loses the
 * reduction (not below 0), and the architect also lowers the damage value of the wall tiles (the heat grid). The scan
 * keeps the highest value it met, starting from 1000.
 * @param {Object} state city state with grids, buildings, mapWidth, mapHeight and mapOrigin
 * @param {Object} walker walker with x and y
 * @param {"fireRisk"|"damageRisk"} field building risk field
 * @param {number} reduction risk reduction (the serviceReduction of the building model)
 * @param {boolean} walls whether wall tiles lose their damage value too
 * @returns {{count: number, maximum: number}} the inhabited houses in range and the highest value met
 */
function reduceNearbyRisk(state, walker, field, reduction, walls) {
  const ids = state.grids.buildingIds;
  const terrain = state.grids.terrain ?? [];
  const wallValues = state.grids.heat;
  const left = Math.max(0, walker.x - SERVICE_RADIUS);
  const top = Math.max(0, walker.y - SERVICE_RADIUS);
  const right = Math.min(state.mapWidth - 1, walker.x + SERVICE_RADIUS);
  const bottom = Math.min(state.mapHeight - 1, walker.y + SERVICE_RADIUS);
  const origin = state.mapOrigin ?? 0;
  let count = 0;
  let maximum = RISK_SCAN_START;
  for (let row = top; row <= bottom; row += 1) {
    for (let column = left; column <= right; column += 1) {
      const tile = origin + row * GRID_STRIDE + column;
      const id = ids[tile] ?? 0;
      if (id > 0) {
        const first = followLink(state.buildings, id);
        const building = state.buildings[first];
        if (!building) continue;
        const value = building[field] ?? 0;
        if (value > maximum) maximum = value;
        const next = (value - reduction) << 16 >> 16;
        building[field] = next < 0 ? 0 : next;
        if (first > 0 && building.houseSize && building.housePopulation > 0) count += 1;
      } else if (walls && wallValues && (terrain[tile] & TERRAIN_WALL) !== 0) {
        const value = wallValues[tile];
        if (value > maximum) maximum = value;
        const next = (value - reduction) << 16 >> 16;
        wallValues[tile] = next < 0 ? 0 : next;
      }
    }
  }
  return { count, maximum };
}

/**
 * The service effects of a walker beyond the house stamps (native WalkerDispatchServiceLive): the crime cut of constables
 * and magistrates, the risk cuts of physicians and herbalists, the missionary and the priest's temple complex effects.
 * @param {Object} state city state with buildingModels and houseModels
 * @param {Object} walker a living walker
 * @returns {void}
 */
function extraServiceEffects(state, walker) {
  const models = state.buildingModels ?? {};
  switch (walker.type) {
    case ServiceWalkerType.constable:
      walker.serviceMetric = crimeService(state, walker.x, walker.y, models[BuildingType.PoliceStation]?.serviceReduction ?? 0) & 255;
      break;
    case ServiceWalkerType.magistrate:
      walker.serviceMetric = crimeService(state, walker.x, walker.y, models[BuildingType.Courthouse]?.serviceReduction ?? 0) & 255;
      break;
    case ServiceWalkerType.physician:
      healthService(state, walker.x, walker.y, "housePlagueRisk", models[BuildingType.Physician]?.serviceReduction ?? 0);
      break;
    case ServiceWalkerType.herbalist:
      healthService(state, walker.x, walker.y, "houseMalariaRisk", models[BuildingType.Apothecary]?.serviceReduction ?? 0);
      decayOrRaise(walker, 0);
      break;
    case ServiceWalkerType.missionary:
      missionaryService(state, walker.x, walker.y);
      break;
    case ServiceWalkerType.priest:
      priestComplexEffects(state, walker);
      break;
    default:
      break;
  }
}

/**
 * One visit of a walker at the end of a tile (native WalkerDispatchServiceLive, the prepare step of the route and roam
 * ticks): the houses around a service walker get their stamp, the walker's home building counts the houses it covered
 * (clamped to the native maximum), and the walker's visit channel of its tile counts one more visit. A scribe visits
 * nothing.
 * @param {Object} state city state with grids.buildingIds, grids.serviceVisits, buildings, mapWidth and mapHeight
 * @param {Object} walker a living walker with type, x, y, gridOffset and buildingId
 * @returns {number} number of houses stamped this visit
 */
export function provideServiceVisit(state, walker) {
  if (walker.type === SCRIBE_TYPE) return 0;
  let count = 0;
  if (state.grids?.buildingIds) {
    const apply = houseStampOf(state, walker);
    const models = state.buildingModels ?? {};
    if (walker.type === ServiceWalkerType.plaguedCitizen) {
      // Native PlaguedCitizen branch: the plague spreads to the houses around the walker (CityHealthPlagueSpread).
      plagueSpread(state, walker.x, walker.y);
    } else if (walker.type === ServiceWalkerType.fireman) {
      // Native Fireman branch: the fire risk scan, whose house count is also the walker's service metric.
      count = reduceNearbyRisk(state, walker, "fireRisk", models[BuildingType.Firehouse]?.serviceReduction ?? 0, false).count;
      walker.serviceMetric = count & 255;
    } else if (walker.type === ServiceWalkerType.architect) {
      // Native Architect branch: the damage scan over buildings and walls, then DecayOrRaise with the highest value met.
      const scan = reduceNearbyRisk(state, walker, "damageRisk", models[BuildingType.ArchitectPost]?.serviceReduction ?? 0, true);
      count = scan.count;
      decayOrRaise(walker, scan.maximum);
    } else if (apply || EXTRA_EFFECT_WALKERS.has(walker.type)) {
      // The missionary returns 1 in native HouseServiceMissionary; the constable and the magistrate add no covered count.
      count = apply ? serviceScan(state, walker.x, walker.y, apply) : 0;
      if (walker.type === ServiceWalkerType.missionary) count = 1;
      if (walker.type === ServiceWalkerType.magistrate) count = 0;
      extraServiceEffects(state, walker);
    }
  }
  const home = state.buildings?.[walker.buildingId];
  if (home && walker.buildingId > 0) {
    const covered = ((home.housesCovered ?? 0) + count) << 16 >> 16;
    home.housesCovered = Math.min(HOUSES_COVERED_MAX, covered);
  }
  const visits = state.grids?.serviceVisits;
  if (visits && Number.isInteger(walker.gridOffset)) {
    serviceVisitIncrement(visits, SERVICE_VISIT_CHANNEL_BY_TYPE[walker.type] ?? -1, walker.gridOffset);
  }
  return count;
}
