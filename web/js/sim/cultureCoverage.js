/**
 * Building counts and the venue coverage that feed the house culture step. Original owners:
 * game/scenario/SceneCounts.c (CityRebuildBuildingCounts, the house and venue branches) and game/scenario/SceneUi.c
 * (CityUpdateServiceCoverage, the five venue percentages). The count covers every branch of the native rebuild: houses,
 * water buildings, the service slots, fishing wharves, docks, temple complexes, shrines, the venues and the generic
 * types, with the immigrant link cleanup and the show-day countdown of the venues and floodplain farms.
 * The floodplain test of the native count (RegionHasActiveOccupant over the 3 x 3 footprint) is isFloodplainFarm of
 * farmTypes.js, which tests the terrain flag and the flood-list tiles of the whole footprint.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { scaleValueToPercent } from "./percentage.js";
import { roadAccessNearby } from "./military/recruiterSpawn.js";
import { BuildingType } from "./buildMenu.js";
import { followLink } from "./fire.js";
import { isFloodplainFarm } from "./farms.js";

/** Number of building type slots in the native count arrays (memset of 237 entries). */
const TYPE_SLOTS = 237;

/** Building type ids of the venues and the count slots the native count stores them in (BuildingTypeIds.h). */
const BuildingKind = Object.freeze({
  Bandstand: 30,
  Booth: 31,
  SenetHouse: 32,
  Pavilion: 33,
  Zoo: 226,
  ShrineOsiris: 140,
  ShrineGod9: 149,
});

/** The five venue types of the entertainment coverage, in native order, with their population capacity. */
const VENUE_TYPES = Object.freeze([BuildingKind.Booth, BuildingKind.Bandstand, BuildingKind.Pavilion,
  BuildingKind.SenetHouse, BuildingKind.Zoo]);
const VENUE_CAPACITY = Object.freeze([400, 700, 1200, 5000, 7500]);

/** Count slot of the walker-bearing services in the 36-entry service arrays (SceneCounts.c ServiceSlot, with its holes). */
const SERVICE_SLOTS = new Map([
  [BuildingType.GrainFarm, 1], [BuildingType.CattleRanch, 2], [BuildingType.LettuceFarm, 3],
  [BuildingType.ChickpeasFarm, 4], [BuildingType.PomegranatesFarm, 5], [BuildingType.FigFarm, 6],
  [BuildingType.HuntingLodge, 8], [BuildingType.Weaponsmith, 10], [BuildingType.ClayPit, 11],
  [BuildingType.Brickworks, 12], [BuildingType.Potter, 13], [BuildingType.BarleyFarm, 14],
  [BuildingType.Brewery, 15], [BuildingType.FlaxFarm, 16], [BuildingType.HennaFarm, 32],
  [BuildingType.Weaver, 17], [BuildingType.GemstoneMine, 18], [BuildingType.Jeweler, 19],
  [BuildingType.WoodCutter, 20], [BuildingType.GoldMine, 21], [BuildingType.ReedGatherer, 22],
  [BuildingType.PapyrusMaker, 23], [BuildingType.StoneQuarry, 24], [BuildingType.LimestoneQuarry, 25],
  [BuildingType.GraniteQuarry, 26], [BuildingType.ChariotMaker, 28], [BuildingType.CopperMine, 29],
  [BuildingType.SandstoneQuarry, 30], [BuildingType.LampMaker, 34], [BuildingType.PaintMaker, 33],
]);
/** Entries of the service arrays, and the slot of the fishing wharves. */
const SERVICE_SLOT_COUNT = 36;
const FISHING_WHARF_SLOT = 7;
/** Docks the count remembers (native dockBuildingIds length). */
const DOCK_LIMIT = 10;

/**
 * Counts one non-house building (the else branch of CityRebuildBuildingCounts for venues and generic types).
 * @param {Object} state city state (activeBuildings, city)
 * @param {Array<Object>} buildings building records
 * @param {number} id building id
 * @param {Array<number>} active active counts by type slot
 * @returns {{skip: boolean, forceServices: boolean}} skip when a non-root venue part ends the pass for this building
 */
function countGeneric(state, buildings, id, active) {
  const b = buildings[id];
  const kind = b.buildingType;
  if (kind === BuildingKind.Booth || kind === BuildingKind.Bandstand) {
    const root = followLink(buildings, id);
    if (root !== id) return { skip: true, forceServices: false };
    if (buildings[root].numWorkers > 0) {
      active[BuildingKind.Booth] += 1;
      if (kind === BuildingKind.Bandstand) active[BuildingKind.Bandstand] += 1;
    }
    return { skip: false, forceServices: true };
  }
  if (kind === BuildingKind.Pavilion) {
    if (b.numWorkers > 0) {
      active[BuildingKind.Booth] += 1;
      active[BuildingKind.Bandstand] += 1;
      active[BuildingKind.Pavilion] += 1;
    }
    return { skip: false, forceServices: true };
  }
  if (kind === BuildingKind.SenetHouse) {
    if (b.numWorkers > 0) active[BuildingKind.SenetHouse] += 1;
  } else if (kind === BuildingKind.Zoo) {
    if (b.numWorkers > 0) active[BuildingKind.Zoo] += 1;
  } else {
    if (kind === BuildingType.Recruiter && state.city) state.city.recruiterBuildingId = id;
    if (b.numWorkers > 0) active[kind] += 1;
  }
  return { skip: false, forceServices: false };
}

/**
 * Whether a shrine has road access nearby (native MapHasRoadAccessNearby, roadAccessNearby). Shrines need no workers,
 * so their active count depends on the road only.
 * @param {Object} state city state with grids and mapOrigin
 * @param {{x: number, y: number, size: number}} b the shrine record
 * @returns {boolean} true when a road is near
 */
function shrineHasRoad(state, b) {
  return roadAccessNearby(state, b.x, b.y) !== null;
}

/**
 * Counts the buildings by type (native CityRebuildBuildingCounts): state.totalBuildings and state.activeBuildings by
 * building type slot, state.serviceTotals and state.serviceActives by service slot, the staffed fishing wharves and
 * their boatless count, the dock list of the city record, and the recruiter id. Dead immigrant links are cleared, and
 * venues and floodplain farms count their show days down (the show-day bytes of the record).
 * @param {Object} state city state with buildings, highestBuildingId and city
 * @returns {void}
 */
export function countActiveBuildings(state) {
  const total = new Array(TYPE_SLOTS).fill(0);
  const active = new Array(TYPE_SLOTS).fill(0);
  const serviceTotal = new Array(SERVICE_SLOT_COUNT).fill(0);
  const serviceActive = new Array(SERVICE_SLOT_COUNT).fill(0);
  const city = state.city;
  if (city) {
    city.staffedFishingWharves = 0;
    city.fishingWharvesWithoutBoat = 0;
    city.dockBuildingIds = new Array(DOCK_LIMIT).fill(0);
  }
  const highest = Math.min(state.highestBuildingId ?? state.buildings.length - 1, state.buildings.length - 1);
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || (b.state !== BuildingState.InUse && b.state !== BuildingState.Created)) continue;
    let kind = b.buildingType;
    if (b.houseSize) {
      total[kind] += 1;
      if (b.housePopulation) active[kind] += 1;
      continue;
    }
    let forceServices = false;
    const slot = SERVICE_SLOTS.get(kind) ?? 0;
    if (kind === BuildingType.WaterLift || kind === BuildingType.Well || kind === BuildingType.WaterSupply) {
      total[kind] += 1;
      if (b.farmWaterAccess && (kind === BuildingType.Well || b.numWorkers > 0)) active[kind] += 1;
    } else if (slot !== 0) {
      serviceTotal[slot] += 1;
      if (b.numWorkers > 0) serviceActive[slot] += 1;
    } else if (kind === BuildingType.FishingWharf) {
      serviceTotal[FISHING_WHARF_SLOT] += 1;
      if (b.numWorkers > 0) {
        if (city) {
          city.staffedFishingWharves += 1;
          if ((b.boatWalkerId ?? 0) === 0) city.fishingWharvesWithoutBoat += 1;
        }
        serviceActive[FISHING_WHARF_SLOT] += 1;
      }
    } else if (kind === BuildingType.Dock || kind === BuildingType.DockUp) {
      const docks = total[BuildingType.Dock];
      if (docks < DOCK_LIMIT) {
        if (b.numWorkers > 0 && b.farmWaterAccess && city) city.dockBuildingIds[docks] = id;
        total[BuildingType.Dock] = docks + 1;
      }
    } else if ((kind >= BuildingType.TempleComplexOsiris && kind <= BuildingType.TempleComplexBast) ||
        (kind >= BuildingType.TempleComplexGod5 && kind <= BuildingType.TempleComplexGod9)) {
      if (followLink(state.buildings, id) === id) {
        kind = b.buildingType;
        total[kind] += 1;
        if (b.numWorkers > 0) active[kind] += 1;
      }
    } else if (kind >= BuildingKind.ShrineOsiris && kind <= BuildingKind.ShrineGod9) {
      total[kind] += 1;
      if (shrineHasRoad(state, b)) active[b.buildingType] += 1;
    } else {
      total[kind] += 1;
      const counted = countGeneric(state, state.buildings, id, active);
      if (counted.skip) continue;
      forceServices = counted.forceServices;
    }
    const linked = b.immigrantWalkerId ?? 0;
    if (linked) {
      const walker = state.walkers?.[linked];
      if (!walker || walker.state !== WalkerState.Alive || walker.entertainmentBuildingId !== id) b.immigrantWalkerId = 0;
    }
    if (forceServices || isFloodplainFarm(state, id)) {
      let count = 0;
      if (b.jugglerShowDays) { b.jugglerShowDays -= 1; count += 1; }
      if (b.musicianShowDays) { b.musicianShowDays -= 1; count += 1; }
      if (b.templeUpgrade) { b.templeUpgrade -= 1; count += 1; }
      b.activeShowCount = count;
    }
  }
  state.totalBuildings = total;
  state.activeBuildings = active;
  state.serviceTotals = serviceTotal;
  state.serviceActives = serviceActive;
}

/**
 * Computes the five venue coverage percentages (native CityUpdateServiceCoverage, entertainment part): each venue
 * type's active count times its capacity, as a percent of the city population, stored in state.venueCoverage.
 * @param {Object} state city state with activeBuildings and city.population
 * @returns {void}
 */
export function updateVenueCoverage(state) {
  const active = state.activeBuildings ?? [];
  const population = state.city?.population ?? 0;
  state.venueCoverage = VENUE_TYPES.map((type, i) => {
    const product = (active[type] ?? 0) * VENUE_CAPACITY[i];
    return scaleValueToPercent(product, population).value;
  });
}
