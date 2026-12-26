/**
 * Irrigation ditch pass of the web port, ported from MapRefreshCanals (game/map/ChannelImages.c). Every wall tile
 * without a building takes an irrigation ditch image chosen by its neighbouring walls (the wall table, 48 records);
 * a ditch beside a floodplain gatehouse takes the flood table instead (15 records). The kingdom route repair runs
 * this pass (kingdomAccess.js, native BuildingUpdateKingdomAccess).
 * Native owners of the neighbour helpers: game/map/TileAdjacency.c and game/map/ImageContext.c, read through
 * imageContextMatch.js.
 */
import {
  adjacentTerrainAny, createMatchRecords, invertAdjacentFlags, mapImageSelection, matchRecords, NEIGHBOUR_DELTAS,
} from "./imageContextMatch.js";
import { DITCH_FLOOD_RECORDS, DITCH_RECORDS } from "./ditchMatchTables.js";
import { groupRuntimeId } from "./buildingImages.js";
import { DRAW_TILE_FLAG } from "./construction.js";

/** Native sprite group of the irrigation ditch images (ImageGroupIrrigationDitch). */
export const IRRIGATION_DITCH_GROUP = 407;
/** Terrain bit of a wall tile (native TerrainFlagWall). */
const TERRAIN_WALL = 16384;
/** Terrain bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a gatehouse tile (native TerrainFlagGatehouse). */
const TERRAIN_GATEHOUSE = 32768;
/** Property byte bits kept by the ditch pass (native propertyFlags &= 240). */
const PROPERTY_KEPT = 240;
/** Neighbour slots: the four cardinal slots of the eight-slot array (native order, north first). */
const CARDINAL_SLOTS = [0, 2, 4, 6];

/** Wall tables of the ditch pass: the wall records and the flood records, with their frame state. */
const WALL_MATCH = createMatchRecords(DITCH_RECORDS);
const WALL_FLOOD_MATCH = createMatchRecords(DITCH_FLOOD_RECORDS);

/**
 * Marks the cardinal slots that hold a gatehouse (native MapAdjacentFloodplainCardinals). The diagonal slots are
 * cleared; the cardinal slots keep the gatehouse flag value.
 * @param {Array<number>} out the eight-slot array to fill in place
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {number} index grid index of the tile
 * @returns {boolean} true when a cardinal neighbour is a gatehouse
 */
function markGatehouseCardinals(out, terrain, index) {
  let any = 0;
  for (let slot = 1; slot < out.length; slot += 2) out[slot] = 0;
  for (const slot of CARDINAL_SLOTS) {
    out[slot] = terrain[index + NEIGHBOUR_DELTAS[slot]] & TERRAIN_GATEHOUSE;
    any |= out[slot];
  }
  return any !== 0;
}

/**
 * Adds the wall bit of every neighbour to the array (native MapAdjacentAddCanalFlags): each slot gains 1 when the
 * neighbour is a wall.
 * @param {Array<number>} out the eight-slot array to add to in place
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {number} index grid index of the tile
 * @returns {void}
 */
function addWallFlags(out, terrain, index) {
  for (let slot = 0; slot < out.length; slot++) {
    out[slot] += (terrain[index + NEIGHBOUR_DELTAS[slot]] >>> 14) & 1;
  }
}

/**
 * Re-images every wall tile without a building as an irrigation ditch (native MapRefreshCanals). The wall table
 * picks the ditch image; a ditch beside a gatehouse on floodplain takes the flood table image when that table
 * matches. Frames and orientation come from the match selection, as in the native passes.
 * @param {{terrain: Uint32Array, images: Uint32Array | Uint8Array, footprints: Uint8Array, edges: Uint8Array,
 *   orientation?: number}} grids city grids
 * @param {Object | null} context game context with imageTags (the sprite group lookup)
 * @returns {void}
 */
export function refreshIrrigationDitches(grids, context = null) {
  const base = groupRuntimeId(context, IRRIGATION_DITCH_GROUP);
  const work = createWallWork(grids, base);
  for (let index = 0; index < grids.terrain.length; index++) refreshWallDitchTile(grids, index, work);
}

/**
 * Creates the scratch state of the wall tile refresh: the match selection of the program, the neighbour array and the
 * image lookup.
 * @param {{orientation?: number}} grids city grids
 * @param {number | null} base runtime id of the first ditch image, or null when the group is unknown
 * @returns {{base: number | null, orientation: number, selection: Object, adjacent: number[]}} the work state
 */
export function createWallWork(grids, base) {
  return { base, orientation: grids.orientation ?? 0, selection: mapImageSelection, adjacent: [0, 0, 0, 0, 0, 0, 0, 0] };
}

/**
 * Re-images one wall tile without a building as an irrigation ditch (the body of native MapRefreshCanals, and the WallCell
 * of MapRefreshWallRegion without its surrounding refresh).
 * @param {Object} grids city grids
 * @param {number} index grid index of the tile
 * @param {{base: number | null, orientation: number, selection: Object, adjacent: number[]}} work scratch state of createWallWork
 * @returns {boolean} true when the tile was re-imaged
 */
export function refreshWallDitchTile(grids, index, work) {
  const { adjacent, selection, orientation } = work;
  const imageOf = (offset) => (work.base === null ? 0 : work.base + offset);
  const flags = grids.terrain[index];
  if ((flags & TERRAIN_WALL) === 0 || (flags & TERRAIN_BUILDING) !== 0) return false;
  adjacentTerrainAny(adjacent, grids.terrain, index, TERRAIN_WALL);
  invertAdjacentFlags(adjacent);
  matchRecords(adjacent, orientation, WALL_MATCH, -1, false, selection);
  grids.footprints[index] &= PROPERTY_KEPT;
  grids.edges[index] |= DRAW_TILE_FLAG;
  grids.images[index] = imageOf(selection.frame + selection.orientationOffset);
  if (markGatehouseCardinals(adjacent, grids.terrain, index)) {
    addWallFlags(adjacent, grids.terrain, index);
    if (matchRecords(adjacent, orientation, WALL_FLOOD_MATCH, -1, false, selection) !== 0) {
      grids.images[index] = imageOf(selection.frame + selection.orientationOffset);
    }
  }
  return true;
}
