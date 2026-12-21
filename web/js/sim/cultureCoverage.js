/**
 * Building counts and the venue coverage that feed the house culture step. Original owners:
 * game/scenario/SceneCounts.c (CityRebuildBuildingCounts, the house and venue branches) and game/scenario/SceneUi.c
 * (CityUpdateServiceCoverage, the five venue percentages). Only the counts that the house culture reads are ported:
 * the venue types, the houses and the other building types by their generic count. The farm, dock, temple complex
 * and show-day side effects of the native count are not ported.
 */
import { BuildingState } from "./cityState.js";
import { scaleValueToPercent } from "./percentage.js";
import { findRoadAccess } from "./walkerSpawn.js";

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

/**
 * Adds the count of one active building to the count slots of its kind, with the native venue rules
 * (CityRebuildBuildingCounts): a booth counts as a booth, a bandstand as a booth and a bandstand, a pavilion as a
 * booth, a bandstand and a pavilion, a senet house and a zoo by their own slot. Other kinds count their own slot.
 * @param {number[]} active count slots, by building type
 * @param {{buildingType: number, numWorkers: number}} b the building record
 * @returns {void}
 */
function countVenue(active, b) {
  const staffed = b.numWorkers > 0;
  if (b.buildingType === BuildingKind.Booth) {
    if (staffed) active[BuildingKind.Booth] += 1;
  } else if (b.buildingType === BuildingKind.Bandstand) {
    if (staffed) {
      active[BuildingKind.Booth] += 1;
      active[BuildingKind.Bandstand] += 1;
    }
  } else if (b.buildingType === BuildingKind.Pavilion) {
    if (staffed) {
      active[BuildingKind.Booth] += 1;
      active[BuildingKind.Bandstand] += 1;
      active[BuildingKind.Pavilion] += 1;
    }
  } else if (b.buildingType === BuildingKind.SenetHouse || b.buildingType === BuildingKind.Zoo) {
    if (staffed) active[b.buildingType] += 1;
  } else if (staffed) {
    active[b.buildingType] += 1;
  }
}

/**
 * Whether a shrine has road access nearby (native MapHasRoadAccessNearby, approximated by the ring search of
 * findRoadAccess). Shrines need no workers, so their active count depends on the road only.
 * @param {Object} state city state with grids and mapOrigin
 * @param {{x: number, y: number, size: number}} b the shrine record
 * @returns {boolean} true when a road is near
 */
function shrineHasRoad(state, b) {
  return state.grids?.terrain !== undefined && findRoadAccess(state.grids, { x: b.x, y: b.y, size: 1 }, state.mapOrigin ?? 0) !== null;
}

/**
 * Counts the active buildings by type into state.activeBuildings (native CityRebuildBuildingCounts, partial). A house
 * counts when it has people in it; the venues use countVenue; other buildings count when staffed.
 * @param {Object} state city state with buildings and highestBuildingId
 * @returns {void}
 */
export function countActiveBuildings(state) {
  const active = new Array(TYPE_SLOTS).fill(0);
  const highest = Math.min(state.highestBuildingId ?? state.buildings.length - 1, state.buildings.length - 1);
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || (b.state !== BuildingState.InUse && b.state !== BuildingState.Created)) continue;
    if (b.houseSize) {
      if (b.housePopulation) active[b.buildingType] += 1;
      continue;
    }
    if (b.buildingType >= BuildingKind.ShrineOsiris && b.buildingType <= BuildingKind.ShrineGod9) {
      if (shrineHasRoad(state, b)) active[b.buildingType] += 1;
    } else if (b.buildingType >= 0 && b.buildingType < TYPE_SLOTS) {
      countVenue(active, b);
    }
  }
  state.activeBuildings = active;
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
