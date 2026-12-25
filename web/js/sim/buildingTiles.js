/**
 * Building tiles of the city grids (native game/map/BuildingTiles.c: MapBuildingTilesTopLeft and MapClearBuildingTiles,
 * and CityUndoGatehouseRemove of game/ui/CityUndoLive.c): the tiles still owned by a building are cleared to land or
 * water, and the ground of the cleared block and around it is drawn again. Used by the lifecycle removal, the undo, the
 * house changes and the fire and collapse paths.
 */
import { MAP_SIDE, mapTileGridIndex } from "../render/cityGeometry.js";
import { groupRuntimeId } from "./buildingImages.js";
import {
  refreshEmptyGround, refreshMarshImages, refreshMeadowImages, refreshSurroundingEmpty, refreshWaterShoreImages,
} from "./surfaceImages.js";
import { refreshFloodplainImages } from "./floodplainImages.js";
import { refreshRubbleImages } from "./surfaceLoadPasses.js";
import { sweepOfState } from "./mapSweep.js";
import { BuildingType } from "./buildMenu.js";
import { GATE_PARTS } from "./gatehousePlacement.js";
import { SUN_TEMPLE_PARTS } from "./monumentPlacement.js";

/** Terrain bits kept when clear land removes a tile's content (native TerrainMaskKeptOnClear). */
export const TERRAIN_KEPT_ON_CLEAR = 512 | 1024 | 128 | 2048 | 8192 | 65536 | 262144 | 16777216 | 33554432;
/** Edge flag on the corner tile from which a building's image is drawn (native edge flag 64). */
export const DRAW_TILE_FLAG = 64;
/** Terrain bits of rock, water, road, canal and floodplain (native TerrainFlagRock, Water, Road, Canal, Floodplain). */
const TERRAIN_ROCK = 2;
const TERRAIN_WATER = 4;
const TERRAIN_ROAD = 64;
const TERRAIN_CANAL = 256;
const TERRAIN_FLOODPLAIN = 65536;
/** Edge byte bits a cleared tile keeps (native edge & 192). */
const EDGE_KEPT_BITS = 192;
/** Farm types whose clear covers 3x3 (native BuildingTypeIsFarm). */
const FARM_TYPES = new Set([100, 101, 102, 103, 104, 105, 196, 224]);
/** Footprint size bits and the edge column and row bits (native access & 15, edge & 7, edge & 56). */
const FOOTPRINT_SIZE_BITS = 15;
const EDGE_COLUMN_BITS = 7;
const EDGE_ROW_BITS = 56;
/** Footprint byte bits kept when a building's tiles are cleared (native access & 224). */
const FOOTPRINT_KEPT_BITS = 224;

/** Sprite group of the land image a cleared building tile takes (native ImageGroupMonumentGround). */
const LAND_GROUP = 500;

/**
 * @typedef {Object} ClearedSurface
 * @property {number} width map width
 * @property {number} height map height
 * @property {(index: number) => number} land land image of a cleared tile by its random byte
 * @property {(x: number, y: number) => void} water sets the water bit and the water images around a map tile
 * @property {(x: number, y: number, columns: number, rows: number) => void} redraw draws the ground again after a clear:
 *   the passes that end MapClearBuildingTiles, from a map tile to the tile one past the cleared block
 * @property {() => void} failed marks a point outside the map (native placementFailed)
 */

/**
 * The cleared-tile surface of a state (the MapSurfaceContext parts MapClearBuildingTiles reads): the land image is the
 * land group's first image plus the random byte's low three bits; the water image is native MapSetWaterImage; the redraw
 * runs the passes that end the native clear in their order (MapRefreshEmptyRegion widened by one tile,
 * MapRefreshSurroundingEmpty, MapRefreshMeadow, MapRefreshFloodplain, MapRefreshWater without the deep water update,
 * MapRefreshMarshland and MapRefreshRubble), each over the map tiles x to x + columns and y to y + rows.
 * @param {Object} state city state with grids, gridStart, mapWidth, mapHeight and the flood lists
 * @param {object | null} context game context with imageTags and runtimeImages
 * @returns {ClearedSurface} the surface
 */
export function clearedSurfaceOf(state, context) {
  const grids = state.grids;
  const base = groupRuntimeId(context, LAND_GROUP) ?? 0;
  return {
    width: state.mapWidth ?? MAP_SIDE,
    height: state.mapHeight ?? MAP_SIDE,
    land: (index) => base + ((grids.random?.[index] ?? 0) & 7),
    water: (x, y) => {
      const index = mapTileGridIndex(x, y, state.gridStart ?? 0);
      grids.terrain[index] = (grids.terrain[index] | TERRAIN_WATER) >>> 0;
      const gx = index % MAP_SIDE;
      const gy = Math.trunc(index / MAP_SIDE);
      refreshWaterShoreImages(grids, context, grids.orientation ?? 0, state.flood?.lists,
        { left: gx, top: gy, right: gx, bottom: gy }, sweepOfState(state));
    },
    redraw: (x, y, columns, rows) => {
      const corner = mapTileGridIndex(x, y, state.gridStart ?? 0);
      const left = corner % MAP_SIDE;
      const top = Math.trunc(corner / MAP_SIDE);
      const rect = { left, top, right: left + columns, bottom: top + rows };
      const orientation = grids.orientation ?? 0;
      const lists = state.flood?.lists;
      const sweep = sweepOfState(state);
      refreshEmptyGround(grids, context, orientation, lists, state,
        { left: left - 1, top: top - 1, right: rect.right + 1, bottom: rect.bottom + 1 });
      refreshSurroundingEmpty(grids, left, top, columns, context, orientation, lists, state);
      refreshMeadowImages(grids, context, rect);
      refreshFloodplainImages(grids, context, lists, sweep, rect);
      refreshWaterShoreImages(grids, context, orientation, lists, rect, sweep);
      refreshMarshImages(grids, context, orientation, rect, sweep);
      refreshRubbleImages(grids, context, rect);
    },
    failed: () => { state.placementFailed = 1; },
  };
}

/**
 * Removes the tiles still owned by a building record from the grids (native MapClearBuildingTiles): each owned tile
 * loses its building id and building flag, keeps the top footprint bits, loses its edge flags; open water keeps its
 * water bit and takes its water image, any other tile takes the land image by its random byte. The ground passes of the
 * surface then draw the block and the tiles around it again, from the given point, so cleared land ends as empty ground.
 * A point outside the map and a block whose first tile is bare rock end before those passes, as natively.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} id building record index owning the tiles
 * @param {Object} record building record with x, y and size
 * @param {ClearedSurface} ground the cleared-tile surface (clearedSurfaceOf)
 * @param {number} [gridStart] grid index of the scenario's first tile (state.gridStart)
 * @returns {void}
 */
export function clearOwnedTiles(grids, id, record, ground, gridStart = 0, at = null, rubbleTypes = null) {
  const type = record.buildingType;
  const x = at ? at.x : record.x;
  const y = at ? at.y : record.y;
  if (x < 0 || y < 0 || x >= ground.width || y >= ground.height) {
    ground.failed();
    return;
  }
  let origin;
  let size;
  if (type === BuildingType.Pyramid) {
    // Native MapClearBuildingTiles: a pyramid part clears the 2x2 square at its grid offset.
    origin = record.gridOffset;
    size = 2;
  } else {
    ({ origin, size } = buildingTilesTopLeft(grids, mapTileGridIndex(x, y, gridStart)));
  }
  if (grids.terrain[origin] === TERRAIN_ROCK) return;
  if (FARM_TYPES.has(type)) size = 3;
  else if (type === BuildingType.SunTemple) size = SUN_TEMPLE_PARTS[record.subtype ?? 0]?.size ?? size;
  let kept = TERRAIN_KEPT_ON_CLEAR | TERRAIN_WATER;
  if (type === BuildingType.Roadblock) kept |= grids.terrain[origin] & (TERRAIN_ROAD | TERRAIN_CANAL);
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = origin + row * MAP_SIDE + col;
      if (id && grids.buildingIds[index] !== id) continue;
      if (rubbleTypes && id && type !== BuildingType.BurningRuin) rubbleTypes.set(index, type);
      grids.buildingIds[index] = 0;
      grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
      if (grids.heat) grids.heat[index] = 0;
      if (grids.canalWater) grids.canalWater[index] = 0;
      grids.edges[index] = ((grids.edges[index] & EDGE_KEPT_BITS) | DRAW_TILE_FLAG) & 255;
      if (grids.tileDirection) grids.tileDirection[index] = 0;
      const terrain = grids.terrain[index];
      if ((terrain & TERRAIN_WATER) !== 0 && (terrain & TERRAIN_FLOODPLAIN) === 0) {
        grids.terrain[index] = (terrain & TERRAIN_WATER) >>> 0;
        // Native quirk: the water image is set at the given point plus the column and row, not at the cleared tile.
        ground.water(x + col, y + row);
      } else {
        grids.images[index] = ground.land(index);
        grids.terrain[index] = (terrain & kept) >>> 0;
      }
    }
  }
  ground.redraw(x, y, size, size);
}

/**
 * Finds the top-left tile of the building drawn on a tile (native MapBuildingTilesTopLeft): the footprint byte gives the
 * size, and the edge byte's column and row bits walk back to the first column and row.
 * @param {Object} grids city grids with footprints and edges
 * @param {number} cell grid index of the tile
 * @returns {{origin: number, size: number}} grid index of the top-left tile and the square size
 */
export function buildingTilesTopLeft(grids, cell) {
  const access = grids.footprints[cell] & FOOTPRINT_SIZE_BITS;
  const size = access >= 1 && access <= 5 ? access + 1 : 1;
  let tile = cell;
  for (let i = 0; i < size; i++) {
    if ((grids.edges[tile] & EDGE_COLUMN_BITS) === 0) break;
    tile -= 1;
  }
  for (let i = 0; i < size; i++) {
    if ((grids.edges[tile] & EDGE_ROW_BITS) === 0) break;
    tile -= MAP_SIDE;
  }
  return { origin: tile, size };
}

/**
 * Clears the four parts of a gatehouse (native CityUndoGatehouseRemove): angle 0 adds each part's (dx, dy) to the
 * record point, angle 1 adds (dy, dx), any other angle keeps the record point.
 * @param {Object} state city state with grids
 * @param {number} id record id
 * @param {Object} record the gatehouse record
 * @param {ClearedSurface} ground the cleared-tile surface (clearedSurfaceOf)
 * @param {Map<number, number>} rubbleTypes building types of cleared tiles
 * @returns {void}
 */
export function gatehouseClearParts(state, id, record, ground, rubbleTypes) {
  const grids = state.grids;
  for (const part of GATE_PARTS) {
    // Native CityUndoGatehouseRemove: angle 0 adds (dx, dy), angle 1 adds (dy, dx), any other angle keeps the record point.
    const angle = record.industryOrientation ?? 0;
    const at = angle === 0 ? { x: record.x + part.dx, y: record.y + part.dy }
      : angle === 1 ? { x: record.x + part.dy, y: record.y + part.dx } : { x: record.x, y: record.y };
    clearOwnedTiles(grids, id, record, ground, state.gridStart, at, rubbleTypes);
  }
}

/**
 * Clears the tiles of a gatehouse for the fire and collapse paths (native CityUndoGatehouseRemove with the live surface).
 * @param {Object} state city state with grids, buildings and rubbleTypes
 * @param {number} id gatehouse record id
 * @returns {void}
 */
export function gatehouseRemoveTiles(state, id) {
  const ground = clearedSurfaceOf(state, state.evolveContext?.imageContext ?? null);
  gatehouseClearParts(state, id, state.buildings[id], ground, (state.rubbleTypes ??= new Map()));
}
