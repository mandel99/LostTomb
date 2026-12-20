/**
 * Canal routing predicates of the web port, ported from the native road and canal checks: MapCanPlaceRoadUnderCanal
 * (game/map/TerrainQueries.c), MapCanPlaceRoadOnCanalObject and MapCanPlaceCanalOnRoad (game/map/ConstructionRoutes.c).
 * A road may cross a canal tile (a bridge) only where the canal image runs along the crossing axis and no road lies on
 * either side of it. A canal may cross a road only where the road image runs along the canal axis. The predicates
 * read the image ids of the grid (grids.images), the group bases (grids.imageBases, see canalImageBases) and the
 * view orientation (grids.orientation). Without the bases every predicate answers no, so routes stay blocked.
 * Not ported: the plaza road test (no plaza flag in the web grids) and the floodplain flood-object lookup, which
 * is answered as unknown (no canal object is then placeable over a road).
 */
import { BuildingType } from "./buildMenu.js";
import { Orientation, MAP_SIDE } from "../render/cityGeometry.js";
import { groupRuntimeId } from "./buildingImages.js";
import { FLOODPLAIN_EDGE_GROUP } from "./floodplainImages.js";

/** Terrain bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;
/** Terrain bit of a canal tile (native TerrainFlagCanal). */
const TERRAIN_CANAL = 256;
/** Terrain bit of a floodplain tile (native TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** Number of canal images per canal group; the offsets from this span up wrap (native imageOffset > 47). */
const CANAL_IMAGE_SPAN = 48;
/** Canal image offsets that run east to west (native eastWest 1 when the view is not turned). */
const CANAL_EAST_WEST = new Set([0, 7, 9, 15, 17, 19, 21, 28, 30, 36, 38, 40, 42, 44, 46]);
/** Canal image offsets that run north to south (native eastWest 0 when the view is not turned). */
const CANAL_NORTH_SOUTH = new Set([1, 6, 8, 16, 18, 20, 22, 27, 29, 37, 39, 41, 43, 45, 47]);
/** Road image offsets of the north-south axis per tile step (native side 1 for offsets 0, 2, 8, 10). */
const ROAD_SIDE_ONE = new Set([0, 2, 8, 10]);
/** Road image offsets of the east-west axis (native side 0 for offsets 1, 3, 9, 11). */
const ROAD_SIDE_ZERO = new Set([1, 3, 9, 11]);
/** Canal object image offsets from the floodplain edge group that take a road on the east-west side (native 52, 48). */
const OBJECT_SIDE_ZERO = new Set([52, 48]);
/** Canal object image offsets from the floodplain edge group that take a road on the north-south side (native 54, 50). */
const OBJECT_SIDE_ONE = new Set([54, 50]);
/** Terrain bits of a road that blocks a canal crossing: a road tile or a submerged road. */
const TERRAIN_ROAD_ANY = 64 | 134217728;

/**
 * Reads the terrain flags of a grid index, 0 outside the grid.
 * @param {Object} grids grid object with terrain
 * @param {number} index grid index
 * @returns {number} the terrain flags of the tile
 */
function terrainAt(grids, index) {
  return index >= 0 && index < grids.terrain.length ? grids.terrain[index] : 0;
}

/**
 * Turns a side of the native table into the view side: a turned view (right or left) swaps the axes.
 * @param {number} eastWest 1 for an east-west side, 0 for a north-south side
 * @param {number} orientation view orientation (Orientation value)
 * @returns {number} the side after the view turn, 1 or 0
 */
function turnedSide(eastWest, orientation) {
  return orientation === Orientation.right || orientation === Orientation.left ? eastWest ^ 1 : eastWest;
}

/**
 * Tells whether the canal image of a tile runs east to west (1) or north to south (0), or -1 when the tile holds
 * no canal image of the group.
 * @param {Object} grids grid object with images and imageBases
 * @param {number} index grid index of a canal tile
 * @returns {number} 1 or 0 by axis, -1 for an unknown image
 */
function canalAxisOf(grids, index) {
  const base = grids.imageBases?.canal;
  if (!Number.isFinite(base)) return -1;
  let offset = grids.images[index] - base;
  if (offset > CANAL_IMAGE_SPAN - 1) offset -= CANAL_IMAGE_SPAN;
  if (CANAL_EAST_WEST.has(offset)) return 1;
  if (CANAL_NORTH_SOUTH.has(offset)) return 0;
  return -1;
}

/**
 * Tells whether a road may cross a canal tile (native MapCanPlaceRoadUnderCanal): the canal image must run along the
 * crossing axis, and no road may stand on the two neighbours along that axis.
 * @param {Object} grids grid object with terrain, images, imageBases and orientation
 * @param {number} index grid index of the canal tile
 * @returns {boolean} true when a bridge may stand on the tile
 */
export function roadUnderCanal(grids, index) {
  const axis = canalAxisOf(grids, index);
  if (axis < 0) return false;
  const eastWest = turnedSide(axis, grids.orientation ?? Orientation.top);
  const first = eastWest !== 0 ? terrainAt(grids, index + 1) : terrainAt(grids, index - MAP_SIDE);
  const second = eastWest !== 0 ? terrainAt(grids, index - 1) : terrainAt(grids, index + MAP_SIDE);
  return (first & TERRAIN_ROAD) === 0 && (second & TERRAIN_ROAD) === 0;
}

/**
 * Tells whether a road may be laid on a canal object tile (native MapCanPlaceRoadOnCanalObject). A canal tile answers
 * with roadUnderCanal. A canal object without a floodplain flag needs a floodplain edge image on the axis, and the
 * grid must report it through grids.canalObjectIsFloodplain (unknown objects answer no).
 * @param {Object} grids grid object with terrain, images and the optional canalObjectIsFloodplain(index) lookup
 * @param {number} index grid index of the tile
 * @returns {boolean} true when a road may be placed on the object
 */
export function canPlaceRoadOnCanalObject(grids, index) {
  if ((terrainAt(grids, index) & TERRAIN_CANAL) !== 0) return roadUnderCanal(grids, index);
  const floodplain = grids.canalObjectIsFloodplain?.(index);
  if (floodplain === undefined || floodplain === null) return false;
  if (floodplain) return true;
  const base = grids.imageBases?.floodplainEdge;
  if (!Number.isFinite(base)) return false;
  const offset = grids.images[index] - base;
  let side;
  if (OBJECT_SIDE_ZERO.has(offset)) side = 0;
  else if (OBJECT_SIDE_ONE.has(offset)) side = 1;
  else return false;
  side = turnedSide(side, grids.orientation ?? Orientation.top);
  if (side !== 0) {
    if ((terrainAt(grids, index - MAP_SIDE) & TERRAIN_ROAD_ANY) !== 0) return false;
    if ((terrainAt(grids, index + MAP_SIDE) & TERRAIN_ROAD_ANY) !== 0) return false;
    return true;
  }
  if ((terrainAt(grids, index + 1) & TERRAIN_ROAD_ANY) !== 0) return false;
  return (terrainAt(grids, index - 1) & TERRAIN_ROAD_ANY) === 0;
}

/**
 * Tells whether a canal may cross a road tile (native MapCanPlaceCanalOnRoad): a roadblock always allows it; otherwise
 * the road image must run along the canal axis (the floodplain road group on floodplain, the paved group on buildable
 * ground, the dirt group elsewhere) and no canal may border the road on that axis.
 * @param {Object} grids grid object with terrain, images, buildingIds, imageBases, orientation and the optional buildableAt(index)
 * @param {Object | null} state city state with the building records
 * @param {number} index grid index of the road tile
 * @returns {boolean} true when a canal may be laid over the road
 */
export function canPlaceCanalOnRoad(grids, state, index) {
  const id = grids.buildingIds[index];
  if (id !== 0 && state?.buildings?.[id]?.buildingType === BuildingType.Roadblock) return true;
  const flags = terrainAt(grids, index);
  const bases = grids.imageBases ?? {};
  let base;
  if ((flags & TERRAIN_FLOODPLAIN) !== 0) base = bases.floodplainRoad;
  else base = grids.buildableAt?.(index) === false ? bases.dirtRoad : bases.pavedRoad;
  if (!Number.isFinite(base)) return false;
  let offset = grids.images[index] - base;
  let side;
  if (ROAD_SIDE_ONE.has(offset)) side = 1;
  else if (ROAD_SIDE_ZERO.has(offset)) side = 0;
  else return false;
  side = turnedSide(side, grids.orientation ?? Orientation.top);
  if (side !== 0) {
    if ((terrainAt(grids, index - MAP_SIDE) & TERRAIN_CANAL) !== 0) return false;
    return (terrainAt(grids, index + MAP_SIDE) & TERRAIN_CANAL) === 0;
  }
  if ((terrainAt(grids, index + 1) & TERRAIN_CANAL) !== 0) return false;
  return (terrainAt(grids, index - 1) & TERRAIN_CANAL) === 0;
}

/**
 * Reads the runtime image bases of the canal, road and floodplain groups from the image context, for the grids
 * imageBases field read by the predicates above.
 * @param {Object | null} context game context with imageTags and runtimeImages
 * @returns {{canal: number|null, floodplainEdge: number|null, floodplainRoad: number|null, pavedRoad: number|null, dirtRoad: number|null}}
 *   the first runtime image of each group, null when the group is unknown
 */
export function canalImageBases(context) {
  const first = (group) => groupRuntimeId(context, group);
  return {
    canal: first(506),
    floodplainEdge: first(FLOODPLAIN_EDGE_GROUP),
    floodplainRoad: first(548),
    pavedRoad: first(530),
    dirtRoad: first(540),
  };
}
