/**
 * Recruiter spawns of the daily tick (native SpawnFromRecruiter, game/building/WalkerGenerationLive.c, and
 * RecruiterCreateTowerSentry, game/military/RecruiterSpawn.c): the recruiter first sends a sentry to an idle tower of
 * its road network, and otherwise creates a recruit for the legion that asks for one (createRecruitSoldier).
 *
 * The spawn marks the no-houses problem, waits for road access (keeping the labor seeker of the recruiter) and for the
 * spawn delay of the labor share (spawnDelayPassed). The road query returns its
 * tile here; the native leaves it in a shared cell that its next caller overwrites.
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { BuildingType } from "../buildMenu.js";
import { createWalkerRecord, spawnDelayPassed, spawnFloodplainWalker } from "../walkerSpawn.js";
import { createRecruitSoldier } from "./recruitment.js";
import { MAP_SIDE, mapTileGridIndex } from "../../render/cityGeometry.js";
import { roadRingOffset, roadRingStep, RING_SLOTS } from "../ringTables.js";
import { TERRAIN_BUILDING, TERRAIN_ROAD, TERRAIN_WATER } from "../constructionRequirements.js";

/** Spawn delay table of the recruiter (native SpawnFromRecruiter ticks, by labor share). */
const RECRUITER_SPAWN_TICKS = Object.freeze([8, 12, 16, 32, 48]);
/** Problem flag of a building that covers no houses (native Warning: problemFlag 2). */
const PROBLEM_NO_HOUSES = 2;
/** Houses covered up to which the recruiter keeps its labor seeker (native HasRoadAccess limit 100). */
const SEEKER_COVERED_LIMIT = 100;
/** Walker type of a tower sentry (native WalkerTypeIds.h Sentry). */
export const SENTRY_WALKER_TYPE = 42;
/** Action of a sentry that walks to its tower (native ActionGoingToTower). */
export const ACTION_GOING_TO_TOWER = 12;
/** Walker direction facing the top of the map (native WalkerDirectionTop). */
const DIRECTION_TOP = 0;
/** Ranked road networks of the city (native RoadNetworkRanks). */
const ROAD_NETWORK_RANKS = 10;
/** Rank of a road tile whose network is not ranked (native RankUnlisted); the largest rank that gives access. */
const RANK_UNLISTED = 11;
/** Rank a search starts with before any road tile is found (native RankNone). */
const RANK_NONE = 12;
/** Largest footprint size with a road ring table (the ring tables cover sizes 0 to 6). */
const MAX_FOOTPRINT = 6;

/**
 * Whether a ring tile is a road that can give access: a road that is not water and not a roadblock or a ferry
 * landing (native Usable); water is rejected unless rejectWater is false.
 * @param {Object} state city state with buildings
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>}} grids city grids
 * @param {number} index absolute grid index of the tile
 * @param {boolean} [rejectWater=true] whether a water tile is refused
 * @returns {boolean} true when the tile is usable road access
 */
function isRoadAccessTile(state, grids, index, rejectWater = true) {
  const flags = grids.terrain[index] ?? 0;
  if ((flags & TERRAIN_BUILDING) !== 0) {
    const kind = state.buildings?.[grids.buildingIds?.[index] ?? 0]?.buildingType;
    if (kind === BuildingType.Roadblock || kind === BuildingType.FerryLanding) return false;
  }
  return (flags & TERRAIN_ROAD) !== 0 && !(rejectWater && (flags & TERRAIN_WATER) !== 0);
}

/**
 * Rank of a road tile among the largest road networks (native Rank): its position in the ranked networks, or
 * RANK_UNLISTED when its network is not ranked.
 * @param {Object} state city state with largestRoadNetworks
 * @param {ArrayLike<number> | undefined} labels road network label per grid tile
 * @param {number} index absolute grid index of the tile
 * @returns {number} the rank, 0 (best) to RANK_UNLISTED
 */
function roadRankOf(state, labels, index) {
  const label = labels ? labels[index] : 0;
  const ranks = state.largestRoadNetworks ?? [];
  for (let i = 0; i < ranks.length && i < ROAD_NETWORK_RANKS; i += 1) {
    if (ranks[i].id === label) return i;
  }
  return RANK_UNLISTED;
}

/**
 * Finds the road tile a building takes its access from (native MapHasRoadAccess): the ring table of its footprint
 * size is walked in order, and the usable road tile of the best (lowest) rank wins, the first one on a tie. Sizes
 * below 1 use the 1x1 ring, since the building records of this port may leave the size unset.
 * @param {Object} state city state with grids, buildings, mapOrigin and largestRoadNetworks
 * @param {number} x building column in map tiles
 * @param {number} y building row in map tiles
 * @param {number} size footprint size
 * @returns {{x: number, y: number} | null} the access tile in map tiles, or null when no ranked road is in range
 */
export function recruiterRoadAccess(state, x, y, size) {
  const grids = state.grids;
  if (!grids?.terrain) return null;
  const footprint = Math.min(MAX_FOOTPRINT, Math.max(1, size | 0));
  const origin = mapTileGridIndex(x, y, state.mapOrigin ?? 0);
  let best = RANK_NONE;
  let bestSlot = -1;
  for (let slot = 0; slot < RING_SLOTS; slot += 1) {
    const delta = roadRingOffset(footprint, slot);
    if (delta === 0) break;
    const index = origin + delta;
    if (index < 0 || index >= grids.terrain.length || !isRoadAccessTile(state, grids, index)) continue;
    const rank = roadRankOf(state, grids.roadNetwork, index);
    if (rank < best) {
      best = rank;
      bestSlot = slot;
    }
  }
  if (bestSlot < 0 || best > RANK_UNLISTED) return null;
  const [dx, dy] = roadRingStep(footprint, bestSlot);
  return { x: x + dx, y: y + dy };
}

/** Neighbour tiles of the nearby road access: grid delta, then column and row step (native nearby table, literal). */
const NEARBY_ROAD_TILES = Object.freeze([
  [-228, 0, -1], [1, 1, 0], [228, -1, 0], [-1, 0, 1], [-456, 0, -2], [2, 2, 0], [456, -2, 0], [-2, 0, 2],
]);

/**
 * Finds the road tile next to a one-tile building (native MapHasRoadAccessNearby): the eight table tiles are tried in
 * order, water roads are allowed, and the road of the best network rank wins, the first one on a tie. The native table
 * keeps grid deltas and coordinate steps that disagree in two entries; both are used as they are.
 * @param {Object} state city state with grids, buildings, mapOrigin and largestRoadNetworks
 * @param {number} x building column in map tiles
 * @param {number} y building row in map tiles
 * @returns {{x: number, y: number} | null} the access tile in map tiles, or null when no ranked road is near
 */
export function roadAccessNearby(state, x, y) {
  const grids = state.grids;
  if (!grids?.terrain) return null;
  const origin = mapTileGridIndex(x, y, state.mapOrigin ?? 0);
  let best = RANK_NONE;
  let bestIndex = -1;
  for (let i = 0; i < NEARBY_ROAD_TILES.length; i += 1) {
    const index = origin + NEARBY_ROAD_TILES[i][0];
    if (index < 0 || index >= grids.terrain.length || !isRoadAccessTile(state, grids, index, false)) continue;
    const rank = roadRankOf(state, grids.roadNetwork, index);
    if (rank < best) {
      best = rank;
      bestIndex = i;
    }
  }
  if (bestIndex < 0 || best > RANK_UNLISTED) return null;
  return { x: x + NEARBY_ROAD_TILES[bestIndex][1], y: y + NEARBY_ROAD_TILES[bestIndex][2] };
}

/** Facings of a temple complex whose road search area is wide (native OrientationTop and OrientationBottom). */
const COMPLEX_TOP = 0;
const COMPLEX_BOTTOM = 4;

/**
 * Finds the road tile of a temple complex (native MapHasRoadAccessTempleComplex): the border of a 15 by 9 area (9 by 15
 * for the side facings) around the complex is walked column by column; the inner columns visit only their two end rows.
 * Water roads are refused and the road of the best network rank wins, the first one on a tie.
 * @param {Object} state city state with grids, buildings, mapOrigin and largestRoadNetworks
 * @param {number} x complex column in map tiles
 * @param {number} y complex row in map tiles
 * @param {number} orientation complex facing (industryOrientation: 0, 2, 4 or 6)
 * @returns {{x: number, y: number} | null} the access tile in map tiles, or null when no ranked road is near
 */
export function roadAccessTempleComplex(state, x, y, orientation) {
  const grids = state.grids;
  if (!grids?.terrain) return null;
  const wide = orientation === COMPLEX_TOP || orientation === COMPLEX_BOTTOM;
  const rows = wide ? 9 : 15;
  const columns = wide ? 15 : 9;
  const startX = wide ? x - 1 : x - 3;
  const startY = wide ? y - 3 : y - 1;
  const origin = state.mapOrigin ?? 0;
  let best = RANK_NONE;
  let bestIndex = -1;
  for (let column = 0; column < columns; column += 1) {
    const step = column === 0 || column === columns - 1 ? 1 : rows - 1;
    for (let row = 0; row < rows; row += step) {
      const index = mapTileGridIndex(startX + column, startY + row, origin);
      if (index < 0 || index >= grids.terrain.length || !isRoadAccessTile(state, grids, index)) continue;
      const rank = roadRankOf(state, grids.roadNetwork, index);
      if (rank < best) {
        best = rank;
        bestIndex = index;
      }
    }
  }
  if (bestIndex < 0 || best > RANK_UNLISTED) return null;
  const offset = bestIndex - origin;
  return { x: offset % MAP_SIDE, y: Math.trunc(offset / MAP_SIDE) };
}

/**
 * Sends a tower sentry from a recruiter to an idle tower of its road network (native RecruiterCreateTowerSentry).
 * The tower must be in use, have workers and no sentry yet. A sentry whose tower cannot be reached is marked dead and
 * keeps the recruiter's road tile as its destination (the native road query leaves its result on a failure). The
 * native loop stops one record short of the highest building id, so the newest building is never the tower.
 * @param {Object} state city state with buildings, walkers, grids, soldiersAvailable, highestBuildingId and mapOrigin
 * @param {number} recruiterId building id of the recruiter
 * @returns {number} 1 when a sentry was sent, 0 otherwise
 */
export function createTowerSentry(state, recruiterId) {
  const recruiter = state.buildings[recruiterId];
  if (!recruiter || (state.soldiersAvailable ?? 0) <= 0) return 0;
  const at = recruiterRoadAccess(state, recruiter.x, recruiter.y, recruiter.size) ?? { x: recruiter.x, y: recruiter.y };
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id < highest; id += 1) {
    const tower = state.buildings[id];
    if (!tower || tower.state !== BuildingState.InUse || tower.roadNetworkId !== recruiter.roadNetworkId ||
        tower.buildingType !== BuildingType.Tower || tower.numWorkers <= 0 || tower.walkerId !== 0) continue;
    const walkerId = createWalkerRecord(state, {
      owner: recruiter.player ?? 0, type: SENTRY_WALKER_TYPE, x: at.x, y: at.y, direction: DIRECTION_TOP, maxRoamLength: 0,
    });
    // With a full walker table the native writes the unused record zero and still names it in the tower.
    const sentry = state.walkers[walkerId];
    if (!sentry) return 0;
    sentry.actionState = ACTION_GOING_TO_TOWER;
    const reach = recruiterRoadAccess(state, tower.x, tower.y, tower.size);
    if (!reach) sentry.state = WalkerState.Dead;
    sentry.destinationX = (reach ?? at).x;
    sentry.destinationY = (reach ?? at).y;
    sentry.buildingId = id;
    /* The pinned executable stores the sentry in the tower's first walker slot (the reconstructed C names the second). */
    tower.walkerId = walkerId;
    return 1;
  }
  return 0;
}

/**
 * Daily recruiter spawn (native SpawnFromRecruiter): a recruiter covering no houses shows the no-houses problem; with
 * road access it keeps its labor seeker while it covers at most 100 houses. Once the spawn delay allows it, a tower
 * sentry is sent when one is due, and otherwise a recruit is created for a legion that needs one.
 * @param {Object} state city state with buildings, walkers, grids and formations
 * @param {number} buildingId building id of the recruiter
 * @returns {void}
 */
export function spawnFromRecruiter(state, buildingId) {
  const building = state.buildings[buildingId];
  if (!building) return;
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  const road = recruiterRoadAccess(state, building.x, building.y, building.size);
  if (road === null) return;
  if ((building.housesCovered ?? 0) <= SEEKER_COVERED_LIMIT) spawnFloodplainWalker(state, building, road);
  if (!spawnDelayPassed(state, building, RECRUITER_SPAWN_TICKS)) return;
  building.walkerSpawnDelay = 0;
  if (!createTowerSentry(state, buildingId)) createRecruitSoldier(state, buildingId, state.recruitHooks ?? {});
}
