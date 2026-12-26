/**
 * Vegetation regrowth of the city (TickStepVegetation, phase 20): trees and reeds on the map grow each tick by a rolled
 * amount, and the gatherers' search for a tree or a reed patch is run over the land-fallback route.
 * Original owners: game/map/VegetationGrowthLive.c (MapVegetationGrowLive, Roll, Search) and
 * game/map/RouteTargetsAndPaths.c (MapRouteFindLandFallback), called from game/platform/WindowsSimulation.c.
 *
 * Rows: the diamond map is walked row by row over its contiguous tile spans (native MapGridInitialize bounds, see
 * mapGeometry.js). A tree tile (terrain flag tree) is the "water" branch and a marsh tile is the "land" branch. An
 * empty tile (growth byte 255) is a candidate for the gatherer search; a grown tile gains a rolled amount (the rates
 * plus a 0 to 9 roll, scaled by 125% with the Osiris temple upgrade). The search finds whether a working woodcutter
 * (trees) or reed gatherer (reeds) can reach a candidate over the citizen routing grid; the result is stored as
 * state.treesFound and state.reedsFound for the gatherer spawn.
 * Each grown tile takes its vegetation image again (setVegetationImage, native MapSetVegetationImage).
 */
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { countRouteSearch } from "./routeStatistics.js";
import { adjustByPercentage } from "./percentage.js";
import { mapGridGeometry } from "./mapGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { BuildingState, VEGETATION_RATE_START } from "./cityState.js";
import { WalkerAction } from "./military/combat.js";
import { setVegetationImage } from "./surfaceImages.js";
import { sweepOfState } from "./mapSweep.js";

/** Terrain flag of a tree tile (native TerrainFlagTree); the native "water" branch is the tree branch. */
const TERRAIN_TREE = 1;
/** Terrain flag of a marsh tile (native TerrainFlagMarshland). */
const TERRAIN_MARSHLAND = 262144;
/** Terrain flag of a rubble tile (native TerrainFlagRubble). */
const TERRAIN_RUBBLE = 4096;
/** Growth byte of a tile with no vegetation image. */
const GROWTH_NONE = 255;
/** Capacity of the candidate list (native candidate table of 4000 entries). */
const CANDIDATE_CAPACITY = 4000;
/** Last index of the candidate list. */
const CANDIDATE_LAST = CANDIDATE_CAPACITY - 1;
/** Number of shifts of the random generator used by one roll (native Roll). */
const ROLL_MODULUS = 10;
/** Percentage of the growth when the Osiris temple upgrade is present (native percent 125). */
const OSIRIS_GROWTH_PERCENT = 125;
/** Percentage of growth with no temple bonus. */
const BASE_GROWTH_PERCENT = 100;
/** Upgrade level 2 of the temple complex (native TempleUpgradePresent level 2). */
const TEMPLE_UPGRADE_LEVEL = 2;
/** Any upgrade state of the temple building that holds every upgrade (native upgrade mask 3). */
const TEMPLE_UPGRADE_ALL = 3;
/** God group of Osiris (native Osiris group index 0). */
const OSIRIS_GROUP = 0;
/** Default rates used when the save has none (native VegetationSearchStaticInit). */
const DEFAULT_LAND_BASE = VEGETATION_RATE_START.landBase;
const DEFAULT_WATER_BASE = VEGETATION_RATE_START.waterBase;
/** Step offsets of the grid neighbours in the native order: north, east, south, west (the west step is last). */
const STEP_NORTH = -MAP_SIDE;
const STEP_SOUTH = MAP_SIDE;
const NEIGHBOUR_STEPS = Object.freeze([STEP_NORTH, 1, STEP_SOUTH, -1]);
/** Number of grid tiles of the route tables. */
const GRID_TILES = MAP_SIDE * MAP_SIDE;

/**
 * Creates the vegetation state of a city: the found and present flags and the candidate list.
 * @returns {{waterFound: boolean, waterPresent: boolean, landFound: boolean, landPresent: boolean, candidates: Int32Array}}
 *   the state with all flags cleared
 */
export function createVegetationState() {
  return {
    waterFound: false, waterPresent: false, landFound: false, landPresent: false,
    candidates: new Int32Array(CANDIDATE_CAPACITY),
  };
}

/**
 * Lists the contiguous tile spans of the diamond map rows (native MapGridInitialize: rowStartOffset, rowXStart and
 * rowXEnd of each row, with absolute grid columns here).
 * @param {number} width map width in tiles
 * @param {number} height map height in tiles
 * @returns {Array<{start: number, length: number}>} one span per row, from the top row down
 */
export function vegetationRows(width, height) {
  const g = mapGridGeometry(width, height);
  const rows = [];
  let topHalfLeftX = g.yCenter - g.yMin + g.xMin;
  for (let y = g.yMin; y <= g.yMax; y += 1, topHalfLeftX -= 1) {
    const leftX = y > g.yCenter ? g.xMin - g.yCenter + y - 1 : topHalfLeftX;
    rows.push({ start: leftX + y * MAP_SIDE, length: (g.xCenter - leftX) * 2 + 2 });
  }
  return rows;
}

/**
 * Rolls one random amount from 0 to 9 (native Roll): advances the city generator and reads its 15-bit value.
 * @param {{advance: () => {random1_15Bit: number}}} rng the city random generator
 * @returns {number} the roll from 0 to 9
 */
function rollVegetation(rng) {
  return rng.advance().random1_15Bit % ROLL_MODULUS;
}

/**
 * Lists the grid tiles with a friendly soldier fighting, once per tick.
 * @param {{walkers?: Array<Object>}} state city state
 * @returns {Set<number>} the blocked grid indices
 */
function fightingTiles(state) {
  const blocked = new Set();
  const walkers = state.walkers ?? [];
  for (let id = 1; id < walkers.length; id += 1) {
    const walker = walkers[id];
    if (walker && walker.isFriendly === 1 && walker.actionState === WalkerAction.fighting) {
      blocked.add((state.mapOrigin ?? 0) + gridIndex(walker.x, walker.y));
    }
  }
  return blocked;
}

/**
 * Tells whether a tile can be entered by the land fallback walk (native MapRouteFindLandFallback cost test): cost 0 to
 * 4 except 3, the -3 class, or a rubble tile of class -1.
 * @param {number} cost signed citizen routing cost of the tile
 * @param {number} flags terrain flags of the tile
 * @returns {boolean} true when the walk may enter the tile
 */
function landFallbackEnters(cost, flags) {
  const passable = cost >= 0 || cost === -3 || (cost === -1 && (flags & TERRAIN_RUBBLE) !== 0);
  return passable && cost <= 4 && cost !== 3;
}

/**
 * Builds the routing view of the land fallback walk from the city state: the citizen routing costs, the terrain flags
 * and the tiles of friendly walkers that are fighting.
 * @param {{grids: {citizenRouting: Int8Array, terrain: Uint32Array}, walkers?: Array<Object>}} state city state
 * @returns {{citizen: Int8Array, terrain: Uint32Array, blocked: Set<number>}} routing grids and fighting tiles
 */
export function createLandRouting(state) {
  return { citizen: state.grids.citizenRouting, terrain: state.grids.terrain, blocked: fightingTiles(state) };
}

/**
 * Walks from a source tile over the citizen routing grid until it reaches one of the targets (native
 * MapRouteFindLandFallback). The targets are marked before the walk, and the walk stops at the first target it enters.
 * @param {{citizen: Int8Array, terrain: Uint32Array, blocked: Set<number>}} routing routing grids and fighting tiles
 * @param {number} x source column
 * @param {number} y source row
 * @param {Int32Array} targets candidate tile indices
 * @param {number} offset first target position in the array
 * @param {number} count number of targets
 * @param {number} [origin=0] grid index added to the source column and row (native gridOrigin)
 * @returns {number} the one-based position of the target that was reached, or 0 when none is reachable
 */
export function routeFindLandFallbackIndex(routing, x, y, targets, offset, count, origin = 0) {
  if (count <= 0) return 0;
  const distance = new Int32Array(GRID_TILES);
  for (let i = 0; i < count; i += 1) distance[targets[offset + i]] = -1 - i;
  const source = origin + y * MAP_SIDE + x;
  countRouteSearch();
  distance[source] = 1;
  const queue = [source];
  for (let head = 0; head < queue.length; head += 1) {
    const tile = queue[head];
    const nextDistance = distance[tile] + 1;
    for (let step = 0; step < NEIGHBOUR_STEPS.length; step += 1) {
      const next = tile + NEIGHBOUR_STEPS[step];
      if (next < 0 || next >= GRID_TILES) continue;
      if (distance[next] > 0) continue;
      if (routing.blocked.has(next)) continue;
      if (!landFallbackEnters(routing.citizen[next], routing.terrain[next])) continue;
      const marker = distance[next];
      if (marker < 0) return -1 - marker + 1;
      distance[next] = nextDistance;
      queue.push(next);
    }
  }
  return 0;
}

/**
 * Tells whether a target is reachable by the land fallback walk (routeFindLandFallbackIndex).
 * @param {{citizen: Int8Array, terrain: Uint32Array, blocked: Set<number>}} routing routing grids and fighting tiles
 * @param {number} x source column
 * @param {number} y source row
 * @param {Int32Array} targets candidate tile indices
 * @param {number} offset first target position in the array
 * @param {number} count number of targets
 * @returns {boolean} true when a target is reachable
 */
export function routeFindLandFallback(routing, x, y, targets, offset, count) {
  return routeFindLandFallbackIndex(routing, x, y, targets, offset, count) > 0;
}

/**
 * Searches the working gatherers of one kind for a reachable candidate (native Search). A woodcutter searches the tree
 * candidates from the front of the list, a reed gatherer the marsh candidates from the back.
 * @param {Object} state city state
 * @param {Object} vegetation vegetation state with the found flags and candidates
 * @param {Object} routing routing grids and fighting tiles
 * @param {number} front number of tree candidates
 * @param {number} back index of the last marsh candidate (the list grows down from the end)
 * @returns {void}
 */
function searchGatherers(state, vegetation, routing, front, back) {
  const last = state.highestBuildingId ?? (state.buildings.length - 1);
  const origin = state.mapOrigin ?? 0;
  for (let id = 1; id <= last; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || b.numWorkers === 0) continue;
    if (b.buildingType === BuildingType.WoodCutter && !vegetation.waterFound) {
      if (routeFindLandFallbackIndex(routing, b.roadAccessX, b.roadAccessY, vegetation.candidates, 0, front, origin) > 0) {
        vegetation.waterFound = true;
      }
    } else if (b.buildingType === BuildingType.ReedGatherer && !vegetation.landFound) {
      /* Native passes the decremented index, not the first populated slot. */
      if (routeFindLandFallbackIndex(routing, b.roadAccessX, b.roadAccessY, vegetation.candidates, back,
        CANDIDATE_LAST - back, origin) > 0) {
        vegetation.landFound = true;
      }
    }
  }
}

/**
 * Works out the growth percentage of the tick: 125 with the Osiris temple upgrade, otherwise 100.
 * @param {Object} state city state with city, buildings and industryHooks
 * @returns {number} the growth percentage
 */
function growthPercent(state) {
  const city = state.city;
  if (!city || city.templeComplexPlaced === 0) return BASE_GROWTH_PERCENT;
  const hooks = state.industryHooks ?? {};
  const complex = city.templeComplexBuildingId;
  const isOsiris = !!hooks.godGroup && hooks.godGroup(state, complex) === OSIRIS_GROUP;
  const upgrade = state.buildings[complex]?.templeUpgrade ?? 0;
  const present = upgrade === TEMPLE_UPGRADE_ALL || upgrade === TEMPLE_UPGRADE_LEVEL;
  return isOsiris && present ? OSIRIS_GROWTH_PERCENT : BASE_GROWTH_PERCENT;
}

/**
 * Runs one vegetation tick (MapVegetationGrowLive): regrows the trees and reeds of every row, collects the candidates
 * of empty tiles, and runs the gatherer searches when the candidate list fills or the rows end. Needs the terrain,
 * the growth grid (grids.variation) and the citizen routing grid; without them nothing runs.
 * @param {Object} state city state with grids, buildings, walkers, rng, vegetation and vegetationRates
 * @returns {void}
 */
export function stepVegetationGrowth(state) {
  const grids = state.grids;
  if (!grids?.terrain || !grids.variation || !grids.citizenRouting || !state.rng || !state.buildings) return;
  const vegetation = state.vegetation ?? (state.vegetation = createVegetationState());
  const rates = state.vegetationRates ?? {};
  const landBase = rates.landBase ?? DEFAULT_LAND_BASE;
  const waterBase = rates.waterBase ?? DEFAULT_WATER_BASE;
  const landExtra = rates.landExtra ?? 0;
  const waterExtra = rates.waterExtra ?? 0;
  const routing = { citizen: grids.citizenRouting, terrain: grids.terrain, blocked: fightingTiles(state) };
  const context = state.evolveContext?.imageContext ?? null;
  const percent = growthPercent(state);
  const terrain = grids.terrain;
  const growth = grids.variation;
  const candidates = vegetation.candidates;
  vegetation.waterFound = false;
  vegetation.waterPresent = false;
  vegetation.landFound = false;
  vegetation.landPresent = false;
  let front = 0;
  let back = CANDIDATE_LAST;
  for (const row of vegetationRows(state.mapWidth ?? MAP_SIDE, state.mapHeight ?? MAP_SIDE)) {
    for (let j = 0; j < row.length; j += 1) {
      const tile = row.start + j;
      const flags = terrain[tile];
      const water = (flags & TERRAIN_TREE) !== 0;
      if (water || (flags & TERRAIN_MARSHLAND) !== 0) {
        if (growth[tile] === GROWTH_NONE) {
          if (water) {
            if (!vegetation.waterFound) candidates[front++] = tile;
          } else if (!vegetation.landFound) {
            candidates[back--] = tile;
          }
        } else {
          const roll = rollVegetation(state.rng);
          const value = roll + (water ? waterBase : landBase) + (water ? waterExtra : landExtra);
          const delta = adjustByPercentage(value, percent);
          growth[tile] = (growth[tile] + delta) & 255;
          setVegetationImage(grids, context, tile, sweepOfState(state));
        }
        if (water) vegetation.waterPresent = true;
        else vegetation.landPresent = true;
      }
      if (front === back) {
        searchGatherers(state, vegetation, routing, front, back);
        front = 0;
        back = CANDIDATE_LAST;
      }
    }
  }
  if (front !== 0 || back < CANDIDATE_LAST) searchGatherers(state, vegetation, routing, front, back);
  state.treesFound = vegetation.waterFound;
  state.reedsFound = vegetation.landFound;
}
