/**
 * Site requirements of the construction commit (ConstructionCommit.c, requirement branch and extra checks; the
 * requirement flags come from CityIngameDispatch.c). A building type may need a terrain feature near its
 * footprint: farms on meadow or floodplain, quarries and mines next to rock or ore, clay pits next to water,
 * towers on thick walls, roadblocks on roads, water lifts and wells on groundwater, and docks next to water.
 *
 * Docks use the native water field from the river entry (dockAccess.js). The gatehouse seating is not a requirement here:
 * its strip test (GatehouseSiteFits) is gatehousePlacement.js, called by canPlace. The forest and marshland
 * branches of the native have no part here: its dispatch never sets their flags.
 */
import { BuildingType } from "./buildMenu.js";
import { buildingSize } from "./buildingSizes.js";
import { BuildingState } from "./cityState.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { surfaceBoundsOf } from "./surfaceBounds.js";
import { isMonumentPlacementType, checkMonumentSite, monumentSiteGeometry } from "./monumentPlacement.js";

/** Terrain flag bits of the native TerrainFlags.h, as decimal values. */
export const TERRAIN_TREE = 1;
export const TERRAIN_ROCK = 2;
export const TERRAIN_WATER = 4;
export const TERRAIN_BUILDING = 8;
export const TERRAIN_ROAD = 64;
export const TERRAIN_GROUNDWATER = 128;
export const TERRAIN_CANAL = 256;
export const TERRAIN_ELEVATION = 512;
export const TERRAIN_WELL_ACCESS = 8192;
export const TERRAIN_MEADOW = 2048;
export const TERRAIN_GATEHOUSE = 32768;
export const TERRAIN_WALL = 16384;
export const TERRAIN_FLOODPLAIN = 65536;
export const TERRAIN_MARSHLAND = 262144;
export const TERRAIN_ORE_ROCK = 1048576;
export const TERRAIN_SECOND_ORE_ROCK = 2097152;
export const TERRAIN_MONUMENT_ROCK = 536870912;

/** Rock predicates of the native ConstructionTerrainRule* functions (ConstructionBasicWarnings.c). */
export const TERRAIN_MASK_ORE_ROCK = TERRAIN_ROCK | TERRAIN_ORE_ROCK;
export const TERRAIN_MASK_ANY_ROCK = TERRAIN_ORE_ROCK | TERRAIN_SECOND_ORE_ROCK | TERRAIN_MONUMENT_ROCK | TERRAIN_ROCK;

/** Maximum number of docks the native commit allows at once (WarningMayOnly10DocksActiveAtOnce). */
export const MAX_ACTIVE_DOCKS = 10;

/** Warning keys returned by checkPlacement, one per native warning message. */
export const SiteWarning = Object.freeze({
  farmsOnMeadow: "build-farms-on-meadow",
  rockyAreas: "build-next-rocky-areas",
  clayPitsCloseWater: "build-clay-pits-close-water",
  towersOnThickWalls: "only-build-towers-on-thick-walls",
  roadblocksOnRoads: "only-build-roadblocks-on-roads",
  needsGroundwater: "structure-needs-groundwater",
  inlandLakeNoAccessSea: "inland-lake-no-access-sea",
  maxDocks: "may-only-10-docks-active-at-once",
  scoutAlongRiver: "scout-along-river-find-suitable-site",
  fullWarshipWharves: "city-full-complement-warship-wharves",
  clearedLand: "must-build-on-cleared-land",
  fullForts: "army-full-complement-forts",
});

/** Native warning id the commit posts for each site warning (game/ui/WarningIds.h). */
export const SITE_WARNING_IDS = Object.freeze({
  [SiteWarning.clearedLand]: 2,
  [SiteWarning.farmsOnMeadow]: 20,
  [SiteWarning.clayPitsCloseWater]: 21,
  [SiteWarning.rockyAreas]: 22,
  [SiteWarning.scoutAlongRiver]: 25,
  [SiteWarning.towersOnThickWalls]: 49,
  [SiteWarning.fullForts]: 52,
  [SiteWarning.inlandLakeNoAccessSea]: 56,
  [SiteWarning.roadblocksOnRoads]: 66,
  [SiteWarning.needsGroundwater]: 76,
  [SiteWarning.fullWarshipWharves]: 84,
  [SiteWarning.maxDocks]: 206,
});

/** Maximum number of warship wharves the native commit allows (WarningCityFullComplementWarshipWharves). */
export const MAX_WARSHIP_WHARVES = 6;

/** Buildings on a 2x2 shore footprint whose water search must cost nothing (native wharf, lift and landing cases). */
const WHARF_TYPES = new Set([BuildingType.FishingWharf, BuildingType.TransportWharf, BuildingType.WaterLift,
  BuildingType.FerryLanding]);

/** Dock tools that need open water next to them (native dock case in ConstructionCommit.c). */
const DOCK_TYPES = new Set([BuildingType.WarshipWharf, BuildingType.Shipwright, BuildingType.Dock, BuildingType.DockUp]);

/** Dock tools that also count against the active dock limit. */
const LIMITED_DOCK_TYPES = new Set([BuildingType.Dock, BuildingType.DockUp]);

/** Farm tools that need meadow or floodplain beside them (CityIngameDispatch.c, floodplainOrMeadow = 1). */
const FARM_TYPES = new Set([
  BuildingType.GrainFarm, BuildingType.BarleyFarm, BuildingType.LettuceFarm, BuildingType.PomegranatesFarm,
  BuildingType.FlaxFarm, BuildingType.HennaFarm, BuildingType.ChickpeasFarm, BuildingType.FigFarm,
]);

/** Quarries and mines with a rock rule: which terrain predicate the neighbourhood must contain. */
const ROCK_RULE_TYPES = new Map([
  [BuildingType.StoneQuarry, "rock"],
  [BuildingType.SandstoneQuarry, "plain"],
  [BuildingType.LimestoneQuarry, "plain"],
  [BuildingType.GraniteQuarry, "plain"],
  [BuildingType.GemstoneMine, "plain"],
  [BuildingType.GoldMine, "ore"],
  [BuildingType.CopperMine, "ore"],
]);

/** Tower tools, which need a thick wall (every tile of a 2x2 area is a wall). */
const TOWER_TYPES = new Set([BuildingType.MudTower, BuildingType.BrickTower, BuildingType.Tower]);

/** Water lifts and the palaces and mansions that need groundwater under their footprint (floodplainCount = 1). */
const GROUNDWATER_TYPES = new Set([
  BuildingType.Well, BuildingType.WaterSupply, BuildingType.PersonalMansion, BuildingType.FamilyMansion,
  BuildingType.DynastyMansion, BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace,
]);

/** Rock predicate of a rule name (ConstructionTerrainRuleRock, PlainRock and Ore). */
const ROCK_PREDICATES = Object.freeze({
  rock: (terrain) => (terrain & TERRAIN_ROCK) === TERRAIN_ROCK,
  plain: (terrain) => (terrain & TERRAIN_MASK_ANY_ROCK) === TERRAIN_ROCK,
  ore: (terrain) => (terrain & TERRAIN_MASK_ANY_ROCK) === TERRAIN_MASK_ORE_ROCK,
});

/**
 * Clamps a square area of the native area queries to the map: the rectangle runs from (x - radius) to
 * (x + size - 1 + radius) on both axes, as MapAreaTest and MapRegionMatchesPredicate compute it.
 * @param {Object} grids grid object; its surface bounds give the map rectangle (the whole grid without them)
 * @param {number} x first column of the area
 * @param {number} y first row of the area
 * @param {number} size side of the area in tiles
 * @param {number} radius extra tiles on each side
 * @returns {{left: number, top: number, right: number, bottom: number}} inclusive clamped bounds
 */
function areaBounds(grids, x, y, size, radius) {
  const map = surfaceBoundsOf(grids);
  return {
    left: Math.max(map.left, x - radius),
    top: Math.max(map.top, y - radius),
    right: Math.min(map.right, x + size - 1 + radius),
    bottom: Math.min(map.bottom, y + size - 1 + radius),
  };
}

/**
 * Tests whether any tile of an area has one of the mask bits (native MapTerrainExistsInAreaWith).
 * @param {Object} grids grid object with a terrain array
 * @param {number} x first column
 * @param {number} y first row
 * @param {number} size side of the area
 * @param {number} radius extra tiles on each side
 * @param {number} mask terrain bits to look for
 * @returns {boolean} true when at least one tile has a bit of the mask
 */
export function areaExists(grids, x, y, size, radius, mask) {
  const { left, top, right, bottom } = areaBounds(grids, x, y, size, radius);
  for (let row = top; row <= bottom; row++) {
    for (let column = left; column <= right; column++) {
      if ((grids.terrain[gridIndex(column, row)] & mask) !== 0) return true;
    }
  }
  return false;
}

/**
 * Tests whether every tile of an area has one of the mask bits (native MapTerrainAllInAreaAre). An empty area
 * passes, as in the native loop.
 * @param {Object} grids grid object with a terrain array
 * @param {number} x first column
 * @param {number} y first row
 * @param {number} size side of the area
 * @param {number} radius extra tiles on each side
 * @param {number} mask terrain bits that each tile must carry
 * @returns {boolean} true when every tile has a bit of the mask
 */
export function areaAll(grids, x, y, size, radius, mask) {
  const { left, top, right, bottom } = areaBounds(grids, x, y, size, radius);
  for (let row = top; row <= bottom; row++) {
    for (let column = left; column <= right; column++) {
      if ((grids.terrain[gridIndex(column, row)] & mask) === 0) return false;
    }
  }
  return true;
}

/**
 * Tests whether any tile of an area satisfies a terrain predicate (native MapRegionMatchesPredicate).
 * @param {Object} grids grid object with a terrain array
 * @param {number} x first column
 * @param {number} y first row
 * @param {number} size side of the area
 * @param {number} radius extra tiles on each side
 * @param {(terrain: number) => boolean} predicate terrain test
 * @returns {boolean} true when at least one tile matches
 */
export function regionMatches(grids, x, y, size, radius, predicate) {
  const { left, top, right, bottom } = areaBounds(grids, x, y, size, radius);
  for (let row = top; row <= bottom; row++) {
    for (let column = left; column <= right; column++) {
      if (predicate(grids.terrain[gridIndex(column, row)])) return true;
    }
  }
  return false;
}

/**
 * Counts tiles of an area that carry any of the bits and tests the count against a minimum (native
 * MapRegionTerrainCountReached).
 * @param {Object} grids grid object with a terrain array
 * @param {number} x first column
 * @param {number} y first row
 * @param {number} size side of the area
 * @param {number} radius extra tiles on each side
 * @param {number} bits terrain bits to count
 * @param {number} required minimum number of matching tiles
 * @returns {boolean} true when the count reaches the minimum
 */
export function regionCountReached(grids, x, y, size, radius, bits, required) {
  const { left, top, right, bottom } = areaBounds(grids, x, y, size, radius);
  let count = 0;
  for (let row = top; row <= bottom; row++) {
    for (let column = left; column <= right; column++) {
      if ((grids.terrain[gridIndex(column, row)] & bits) !== 0) count++;
    }
  }
  return count >= required;
}

/** Dock water connection test registered by dockAccess.js (native DockIsConnectedToOpenWater); null until loaded. */
let dockConnection = null;

/**
 * Registers the dock connection test of dockAccess.js (a registration keeps this module free of the ship routing imports).
 * @param {(state: Object | null, x: number, y: number) => (boolean | null)} test returns null without a river entry
 * @returns {void}
 */
export function registerDockConnection(test) {
  dockConnection = test;
}

/**
 * Stand-in dock test for a city record that holds no river entry, or when dockAccess.js is not loaded: a water tile in
 * the ring of tiles that touches the footprint. The native test always builds the water field from the stored entry
 * (DockIsConnectedToOpenWater); the web state keeps no entry coordinates to build it from in that case.
 * @param {Object} grids grid object with a terrain array
 * @param {number} x placement column
 * @param {number} y placement row
 * @param {number} size footprint side
 * @returns {boolean} true when a water tile touches the footprint
 */
function touchesWater(grids, x, y, size) {
  return areaExists(grids, x - 1, y - 1, size + 2, 0, TERRAIN_WATER);
}

/**
 * Dock count of the building counts, for the active dock limit and the sea traders (native dockCount, the dock slot of
 * CityRebuildBuildingCounts). A dock placed since the last count step is in it already (recordPlacedBuilding); a dock
 * lost since that step still is.
 * @param {Object | null} state city state with totalBuildings (countActiveBuildings), or null
 * @returns {number} the counted docks, 0 before the first count
 */
export function countedDocks(state) {
  return state?.totalBuildings?.[BuildingType.Dock] ?? 0;
}

/**
 * Counts the warship wharves in use (native BuildingCountActiveWarshipWharves), the value the warship wharf count takes
 * when a city is loaded.
 * @param {Object | null} state city state with the buildings records and highestBuildingId, or null
 * @returns {number} the number of warship wharf records in use
 */
export function countActiveWarshipWharves(state) {
  const buildings = state?.buildings ?? [];
  const highest = Math.min(state?.highestBuildingId ?? buildings.length - 1, buildings.length - 1);
  let count = 0;
  for (let id = 1; id <= highest; id++) {
    const record = buildings[id];
    if (record && record.state === BuildingState.InUse && record.buildingType === BuildingType.WarshipWharf) count++;
  }
  return count;
}

/**
 * Warship wharf count of the wharf limit (native warshipWharfCount). A loaded city starts with its wharves in use
 * (loadRepairs.js); the count goes up with a placement and an undone removal, and down only when the links of a record
 * are released (buildingLinks.js), so a demolished wharf counts until then. A state without the count (a city built by
 * hand) counts the records not yet released.
 * @param {Object | null} state city state with warshipWharfCount, or with the buildings records, or null
 * @returns {number} the count
 */
function warshipWharfCount(state) {
  if (state?.warshipWharfCount !== undefined) return state.warshipWharfCount;
  let count = 0;
  for (const record of state?.buildings ?? []) {
    if (record && record.buildingType === BuildingType.WarshipWharf && record.state !== BuildingState.Unused) count++;
  }
  return count;
}

/**
 * Checks the site requirements of a building type at (x, y). The footprint must already be clear (see canPlace in
 * construction.js). The native order of the requirement branches is kept, and the first failed requirement returns
 * its warning key. The waterside buildings follow the native commit order: the dock limit, the water search cost, the
 * open water connection, then the warship wharf limit.
 * @param {Object} map grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object | null} state city state (totalBuildings) for the dock limit; null skips that limit
 * @param {number} type BuildingType value
 * @param {number} x placement column
 * @param {number} y placement row
 * @param {{[type: number]: {size?: number}}} [models] building models by BuildingType; a size there overrides the table
 * @param {number} [orientation] city orientation for the monument site test when the state holds none
 * @param {number} [waterCost] cost of the water search of a waterside building (waterLifts.js); only 0 is accepted
 * @returns {{ok: boolean, warning: string | null}} ok when the site qualifies; warning names the failed requirement
 */
export function checkPlacement(map, state, type, x, y, models = null, orientation = 0, waterCost = 0) {
  const size = models?.[type]?.size || buildingSize(type);
  if (isMonumentPlacementType(type)) {
    // Monument parts are checked by their own tile tests (monumentPlacement.js), not by a square footprint.
    return { ok: checkMonumentSite(map, type, x, y, state?.cityOrientation ?? orientation, monumentSiteGeometry(state)).ok, warning: null };
  }
  if (DOCK_TYPES.has(type)) {
    if (LIMITED_DOCK_TYPES.has(type) && countedDocks(state) >= MAX_ACTIVE_DOCKS) {
      return { ok: false, warning: SiteWarning.maxDocks };
    }
    if (waterCost !== 0) return { ok: false, warning: SiteWarning.scoutAlongRiver };
    const connected = dockConnection ? dockConnection(state, x, y) : null;
    if (!(connected ?? touchesWater(map, x, y, size))) return { ok: false, warning: SiteWarning.inlandLakeNoAccessSea };
    if (type === BuildingType.WarshipWharf && warshipWharfCount(state) >= MAX_WARSHIP_WHARVES) {
      return { ok: false, warning: SiteWarning.fullWarshipWharves };
    }
    return { ok: true, warning: null };
  }
  if (WHARF_TYPES.has(type)) {
    if (waterCost !== 0) return { ok: false, warning: SiteWarning.scoutAlongRiver };
    return { ok: true, warning: null };
  }
  if (FARM_TYPES.has(type)) {
    if (!areaExists(map, x, y, 3, 1, TERRAIN_MEADOW | TERRAIN_FLOODPLAIN)) {
      return { ok: false, warning: SiteWarning.farmsOnMeadow };
    }
    return { ok: true, warning: null };
  }
  if (ROCK_RULE_TYPES.has(type)) {
    if (!regionMatches(map, x, y, 2, 1, ROCK_PREDICATES[ROCK_RULE_TYPES.get(type)])) {
      return { ok: false, warning: SiteWarning.rockyAreas };
    }
    return { ok: true, warning: null };
  }
  if (type === BuildingType.ClayPit) {
    if (!areaExists(map, x, y, 2, 3, TERRAIN_WATER | TERRAIN_FLOODPLAIN)) {
      return { ok: false, warning: SiteWarning.clayPitsCloseWater };
    }
    return { ok: true, warning: null };
  }
  if (TOWER_TYPES.has(type)) {
    if (!areaAll(map, x, y, 2, 0, TERRAIN_WALL)) return { ok: false, warning: SiteWarning.towersOnThickWalls };
    return { ok: true, warning: null };
  }
  if (type === BuildingType.Roadblock) {
    if (!areaAll(map, x, y, 1, 0, TERRAIN_ROAD)) return { ok: false, warning: SiteWarning.roadblocksOnRoads };
    // A road tile that carries a bridge piece takes no roadblock.
    if ((map.tileDirection?.[gridIndex(x, y)] ?? 0) !== 0) return { ok: false, warning: SiteWarning.clearedLand };
    return { ok: true, warning: null };
  }
  if (GROUNDWATER_TYPES.has(type)) {
    if (!regionCountReached(map, x, y, size, 0, TERRAIN_GROUNDWATER, 1)) {
      return { ok: false, warning: SiteWarning.needsGroundwater };
    }
    return { ok: true, warning: null };
  }
  return { ok: true, warning: null };
}
