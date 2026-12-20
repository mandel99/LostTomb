/**
 * Native routing terrain grids of the city: the citizen routing class per tile (state.grids.citizenRouting, an Int8Array
 * with the native byte values; -1 is blocked, 0 a road, 1 and above the costs of open ground).
 *
 * Original owners: game/scenario/SceneRouting.c (MapRoutingUpdateCitizenRect, MapRoutingInitializeCitizen).
 *
 * Done: the full citizen cost table of MapRoutingUpdateCitizenRect for each tile, the whole-map initialisation and the
 * rectangle refresh that construction and clearing call.
 * Not ported: the flood-tile branch (the Nile flood image records), the road-link clear of water tiles that need the
 * native tile direction, the ferry tile updates of the landing records, the cleared-rubble side effect (a building
 * tile without a building record keeps its previous cost), the wall routing grid and the noncitizen grid. The water routing grid is floodDepth.js.
 * The water-lift cost uses the building orientation as stored by the web port.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { buildFloodDepth } from "./floodDepth.js";

/** Terrain flags used by the citizen cost table (native TerrainFlags.h, decimal values). */
const FLAG_TREE = 1;
const FLAG_ROCK = 2;
const FLAG_WATER = 4;
const FLAG_BUILDING = 8;
const FLAG_SHRUB = 16;
const FLAG_GARDEN = 32;
const FLAG_ROAD = 64;
const FLAG_CANAL = 256;
const FLAG_ACCESS_RAMP = 1024;
const FLAG_MEADOW = 2048;
const FLAG_RUBBLE = 4096;
const FLAG_GATEHOUSE = 32768;
const FLAG_FLOODPLAIN = 65536;
const FLAG_MARSHLAND = 262144;
const FLAG_OUTSIDE_MAP = 524288;
const FLAG_DUNE = 33554432;
const FLAG_MONUMENT_SITE = 268435456;
const FLAG_MONUMENT_FLOOR = 1073741824;
/** Native TerrainMaskNotClearOrFloodplain: the flags that make a clear tile unroutable, with the floodplain flag. */
const MASK_NOT_CLEAR_OR_FLOODPLAIN = 4009744255;

/** Citizen costs (native byte values as signed bytes). */
const COST_BLOCKED = -1;
const COST_ROAD = 0;
const COST_RAMP = 2;
const COST_RUBBLE = 2;
const COST_OPEN = 4;
const COST_MONUMENT_SITE = 5;
const COST_FORT_GROUND = 6;
const COST_FESTIVAL = 4;
const COST_WATER_LIFT_EVEN = -4;
const COST_WATER_LIFT_ODD = -6;

/**
 * Converts a byte to its signed value.
 * @param {number} value byte value
 * @returns {number} the value in -128 to 127
 */
function signedByte(value) {
  return ((value & 255) << 24) >> 24;
}

/**
 * Citizen cost of a building tile (the switch of MapRoutingUpdateCitizenRect).
 * @param {Object} state city state with buildings
 * @param {number} id building id stored in the grid
 * @param {number} index grid index (unused by the table, kept for the caller's clarity)
 * @returns {number} the signed cost byte
 */
function buildingCost(state, id, index) {
  void index;
  const b = state.buildings?.[id];
  if (!b) return COST_BLOCKED;
  switch (b.buildingType) {
    case BuildingType.Roadblock:
    case BuildingType.PyramidEntryTile:
    case BuildingType.FerryLanding:
      return COST_ROAD;
    case BuildingType.FortGround:
      return COST_FORT_GROUND;
    case BuildingType.FestivalSquare:
      return COST_FESTIVAL;
    case BuildingType.WaterLift:
      return (((b.orientation ?? 0) - Math.floor((state.mapOrientation ?? 0) / 2)) & 1) !== 0
        ? COST_WATER_LIFT_ODD : COST_WATER_LIFT_EVEN;
    default:
      return COST_BLOCKED;
  }
}

/**
 * Citizen routing cost of one tile (the per-tile branch order of MapRoutingUpdateCitizenRect).
 * @param {Object} state city state with grids and buildings
 * @param {number} index grid index
 * @returns {number|null} the signed cost, or null when the tile keeps its previous cost (a building tile without a record)
 */
export function citizenCostAt(state, index) {
  const grids = state.grids;
  const flags = grids.terrain[index];
  if ((flags & FLAG_OUTSIDE_MAP) !== 0 || (flags & (FLAG_WATER | FLAG_FLOODPLAIN)) === (FLAG_WATER | FLAG_FLOODPLAIN)) {
    return COST_BLOCKED;
  }
  if ((flags & (FLAG_ROAD | FLAG_MONUMENT_FLOOR)) !== 0) return COST_ROAD;
  if ((flags & FLAG_ACCESS_RAMP) !== 0) return COST_RAMP;
  if ((flags & FLAG_MONUMENT_SITE) !== 0) return COST_MONUMENT_SITE;
  if ((flags & (FLAG_BUILDING | FLAG_GATEHOUSE)) !== 0) {
    const id = grids.buildingIds[index];
    if (id === 0) return null;
    return buildingCost(state, id, index);
  }
  if ((flags & FLAG_CANAL) !== 0) return COST_OPEN;
  if ((flags & (FLAG_TREE | FLAG_SHRUB | FLAG_FLOODPLAIN | FLAG_MARSHLAND | FLAG_DUNE)) !== 0) return COST_OPEN;
  if ((flags & FLAG_RUBBLE) !== 0) return COST_RUBBLE;
  return (flags & MASK_NOT_CLEAR_OR_FLOODPLAIN) !== 0 ? COST_BLOCKED : COST_OPEN;
}

/**
 * Refreshes the citizen routing cost of a rectangle of the map (native MapRoutingUpdateCitizenRect with updateLinks 0).
 * The rectangle is clipped to the map; the grid is created on first use.
 * @param {Object} state city state with grids (terrain, buildingIds), buildings, mapOrigin, mapWidth, mapHeight
 * @param {number} x1 left column
 * @param {number} y1 top row
 * @param {number} x2 right column
 * @param {number} y2 bottom row
 * @returns {void}
 */
export function updateCitizenRect(state, x1, y1, x2, y2) {
  const grids = state.grids;
  if (!grids?.terrain || !grids.buildingIds) return;
  if (!grids.citizenRouting || grids.citizenRouting.length !== grids.terrain.length) {
    grids.citizenRouting = new Int8Array(grids.terrain.length).fill(COST_BLOCKED);
  }
  const origin = state.mapOrigin ?? 0;
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const left = Math.max(0, x1);
  const top = Math.max(0, y1);
  const right = Math.min(width - 1, x2);
  const bottom = Math.min(height - 1, y2);
  for (let y = top; y <= bottom; y += 1) {
    for (let x = left; x <= right; x += 1) {
      const index = origin + y * MAP_SIDE + x;
      const cost = citizenCostAt(state, index);
      if (cost !== null) grids.citizenRouting[index] = signedByte(cost);
    }
  }
}

/**
 * Builds the whole citizen routing grid (native MapRoutingInitializeCitizen): every cell starts blocked, then the map is
 * refreshed. Stored as state.grids.citizenRouting.
 * @param {Object} state city state with grids, buildings
 * @returns {Int8Array} the citizen routing grid
 */
export function buildCitizenRouting(state) {
  const grids = state.grids;
  grids.citizenRouting = new Int8Array(grids.terrain.length).fill(COST_BLOCKED);
  updateCitizenRect(state, 0, 0, (state.mapWidth ?? MAP_SIDE) - 1, (state.mapHeight ?? MAP_SIDE) - 1);
  return grids.citizenRouting;
}

/**
 * Builds the citizen routing grid when the city grids are present and it is not built yet. Called at attach time and
 * by the road step, because the screen assigns state.grids after the host configuration is attached.
 * @param {Object} state city state
 * @returns {boolean} true when the grid exists after the call
 */
export function ensureRoutingGrids(state) {
  const grids = state.grids;
  if (!grids?.terrain || !grids.buildingIds) return false;
  if (!grids.citizenRouting) buildCitizenRouting(state);
  if (!grids.floodDepth) buildFloodDepth(state);
  return true;
}

/**
 * Refreshes the citizen routing grid over the rectangle around a building or a cleared area; does nothing until the
 * grid is built.
 * @param {Object} state city state
 * @param {number} x1 left column
 * @param {number} y1 top row
 * @param {number} x2 right column
 * @param {number} y2 bottom row
 * @returns {void}
 */
export function refreshCitizenRouting(state, x1, y1, x2, y2) {
  if (!state.grids?.citizenRouting) return;
  updateCitizenRect(state, x1, y1, x2, y2);
}
