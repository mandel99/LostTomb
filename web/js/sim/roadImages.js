/**
 * Road images of the map tiles (native MapSetRoadImage, MapRefreshRoadRegion and MapRefreshRoads, game/map/RoadImages.c,
 * and MapRefreshRoadSquare, game/map/ConstructionRegionImages.c). One writer serves every pass, so that a road tile
 * takes the same picture and the same tile flags whichever pass reaches it: the whole map, a rectangle, the square
 * around a demolition or the block around a newly laid tile.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { roadImage } from "./buildingImages.js";
import { bridgeImageAt } from "./canalRouting.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { forEachClippedRectTile } from "./surfaceBounds.js";

/** Terrain bit of a water tile (native TerrainFlagWater). */
const TERRAIN_WATER = 4;
/** Terrain bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;
/** Terrain bit of a canal tile (native TerrainFlagCanal). */
const TERRAIN_CANAL = 256;
/** Footprint bit of a plaza tile, which keeps its picture (native FootprintPavedRoad). */
const FOOTPRINT_PAVED_ROAD = 128;
/** Footprint bits a road picture keeps: the size code of the tile is cleared (native FootprintSizeMask). */
const FOOTPRINT_WITHOUT_SIZE = 240;
/** Edge bit that draws the tile (native EdgeDrawTile). */
const DRAW_TILE_FLAG = 64;

/**
 * Tells whether a road pass visits a tile: a road without water and without the building flag.
 * @param {number} flags terrain flags of the tile
 * @returns {boolean} true when the pass sets the road picture of the tile
 */
export function isRoadPassTile(flags) {
  return (flags & TERRAIN_ROAD) !== 0 && (flags & (TERRAIN_WATER | TERRAIN_BUILDING)) === 0;
}

/**
 * Writes the road picture of one tile from its neighbours (native MapSetRoadImage). A tile that holds a building id or a
 * plaza keeps everything. A road on a canal takes the crossing picture of the canal group and keeps the wet or dry state
 * of its old picture, unless the roads are forced paved; every other road takes the paved, dirt or floodplain picture.
 * The tile then loses its size code and takes the draw flag.
 * @param {object | null} context game context with imageTags and runtimeImages (and optional heights, forcePavedRoads)
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, imageBases, orientation }
 * @param {Object | null} state city state with the building records, which let a gatehouse continue the road
 * @param {number} x grid column of the tile
 * @param {number} y grid row of the tile
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @param {Set<number> | undefined} floodObjects grid indexes of the flood objects that are no floodplain
 * @returns {void}
 */
export function setRoadImage(context, grids, state, x, y, orientation, floodObjects) {
  const index = y * MAP_SIDE + x;
  if (grids.buildingIds[index] !== 0) return;
  if ((grids.footprints[index] & FOOTPRINT_PAVED_ROAD) !== 0) return;
  const crossing = context?.forcePavedRoads !== true && (grids.terrain[index] & TERRAIN_CANAL) !== 0;
  const image = crossing
    ? bridgeImageAt(grids, state, context, index)
    : roadImage(context, grids, x, y, { orientation, floodObjects, buildings: state?.buildings });
  // Every native branch gives a picture; 0 stands for an image group that is not loaded, which leaves the old picture.
  if (image !== 0) grids.images[index] = image;
  grids.footprints[index] &= FOOTPRINT_WITHOUT_SIZE;
  grids.edges[index] |= DRAW_TILE_FLAG;
}

/**
 * Rewrites the picture of every road tile without water and building from its neighbours (native MapRefreshRoads), or
 * of the road tiles of a rectangle clipped to the map (native MapRefreshRoadRegion).
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @param {Object | null} [state] city state whose flood objects that are no floodplain take the floodplain pictures
 * @param {Object | Object[] | null} [rect] grid corners of a region pass, a list of them, or the whole map when null
 * @returns {void}
 */
export function refreshRoadImages(context, grids, orientation, state = null, rect = null) {
  const floodObjects = state ? inactiveFloodTiles(state) : undefined;
  forEachClippedRectTile(grids, rect, (index, x, y) => {
    if (isRoadPassTile(grids.terrain[index])) setRoadImage(context, grids, state, x, y, orientation, floodObjects);
  });
}

/**
 * Rewrites the road pictures of the square around a demolished rectangle (native MapRefreshRoadSquare): a square of
 * `size` tiles a side whose first tile lies one column left of and one row above the given tile, clipped to the map.
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {object} grids the city grids (the map renderer)
 * @param {Object | null} state city state
 * @param {number} x grid column of the rectangle's first tile
 * @param {number} y grid row of the rectangle's first tile
 * @param {number} size side of the square in tiles
 * @returns {void}
 */
export function refreshRoadSquare(context, grids, state, x, y, size) {
  const rect = { left: x - 1, top: y - 1, right: x + size - 2, bottom: y + size - 2 };
  refreshRoadImages(context, grids, grids.orientation ?? 0, state, rect);
}
