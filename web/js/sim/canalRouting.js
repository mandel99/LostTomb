/**
 * Canal routing predicates of the web port, ported from the native road and canal checks: MapCanPlaceRoadUnderCanal
 * (game/map/TerrainQueries.c), MapCanPlaceRoadOnCanalObject and MapCanPlaceCanalOnRoad (game/map/ConstructionRoutes.c).
 * A road may cross a canal tile (a bridge) only where the canal image runs along the crossing axis and no road lies on
 * either side of it. A canal may cross a road only where the road image runs along the canal axis. The predicates
 * read the image ids of the grid (grids.images), the group bases (grids.imageBases, see canalImageBases) and the
 * view orientation (grids.orientation). Without the bases every predicate answers no, so routes stay blocked.
 * Plaza roads are tested through the footprint plaza flag. The flood-object lookup of a canal object tile is
 * nonFloodplainObjects. Canal and bridge images: canalImageAt,
 * refreshCanalImage and bridgeImageAt. They match the channel table through matchChannel, which publishes the match to
 * the selection of the program (imageContextMatch.js) as the native does.
 */
import { BuildingType } from "./buildMenu.js";
import { CYCLE_FRAME, mapImageSelection, matchRecords } from "./imageContextMatch.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { Orientation, MAP_SIDE } from "../render/cityGeometry.js";
import { groupRuntimeId, isBuildableTile } from "./buildingImages.js";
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
/** Footprint bit of a plaza road tile (native propertyFlags 128). */
const FOOTPRINT_PLAZA = 128;
/** Image offset added to a canal or bridge image on floodplain tiles (native MapRoadCanalFloodplainImage). */
const FLOODPLAIN_CANAL_SHIFT = 21;
/** Image offset of the dry canal variant: an image at or above this offset of the canal group is dry (native shift of 48). */
const CANAL_DRY_SHIFT = 48;
/** Draw flag of a re-imaged tile (native edge flag of 64). */
const DRAW_TILE_FLAG = 64;
/** Terrain bit of a water tile (native TerrainFlagWater). */
const TERRAIN_WATER = 4;
/** Grid offsets of the four cardinal neighbours: north, east, south, west (native delta table). */
const SIDE_DELTA = Object.freeze([-MAP_SIDE, 1, MAP_SIDE, -1]);
/** Grid offset of the opposite cardinal neighbour of each side (native opposite table). */
const SIDE_OPPOSITE = Object.freeze([MAP_SIDE, -1, -MAP_SIDE, 1]);
/**
 * Neighbour offsets of the channel side test per cardinal side (native MapAdjacentAddChannelSide table): the side
 * itself, the two tiles along the side, then the two diagonal tiles beyond it.
 */
const CHANNEL_SIDE_OFFSETS = Object.freeze([
  Object.freeze([-MAP_SIDE, -1, 1, -MAP_SIDE - 1, -MAP_SIDE + 1]),
  Object.freeze([1, -MAP_SIDE, MAP_SIDE, -MAP_SIDE + 1, MAP_SIDE + 1]),
  Object.freeze([MAP_SIDE, -1, 1, MAP_SIDE - 1, MAP_SIDE + 1]),
  Object.freeze([-1, -MAP_SIDE, MAP_SIDE, -MAP_SIDE - 1, MAP_SIDE - 1]),
]);
/**
 * Canal image rows of the native channel table (SurfaceImageTables.c .channel), first match wins: the eight neighbour
 * requirements (0 no canal, 1 canal, 2 either), the four orientation offsets and the value kept as the canal water byte.
 */
const CANAL_IMAGE_ROWS = Object.freeze([
  { neighbours: [1, 2, 1, 2, 0, 2, 0, 2], offsets: [2, 5, 4, 3], value: 7 },
  { neighbours: [0, 2, 1, 2, 1, 2, 0, 2], offsets: [3, 2, 5, 4], value: 8 },
  { neighbours: [0, 2, 0, 2, 1, 2, 1, 2], offsets: [4, 3, 2, 5], value: 9 },
  { neighbours: [1, 2, 0, 2, 0, 2, 1, 2], offsets: [5, 4, 3, 2], value: 10 },
  { neighbours: [1, 2, 0, 2, 1, 2, 0, 2], offsets: [1, 0, 1, 0], value: 5 },
  { neighbours: [0, 2, 1, 2, 0, 2, 1, 2], offsets: [0, 1, 0, 1], value: 6 },
  { neighbours: [1, 2, 0, 2, 0, 2, 0, 2], offsets: [1, 0, 1, 0], value: 1 },
  { neighbours: [0, 2, 1, 2, 0, 2, 0, 2], offsets: [0, 1, 0, 1], value: 2 },
  { neighbours: [0, 2, 0, 2, 1, 2, 0, 2], offsets: [1, 0, 1, 0], value: 3 },
  { neighbours: [0, 2, 0, 2, 0, 2, 1, 2], offsets: [0, 1, 0, 1], value: 4 },
  { neighbours: [1, 2, 1, 2, 1, 2, 0, 2], offsets: [10, 13, 12, 11], value: 11 },
  { neighbours: [0, 2, 1, 2, 1, 2, 1, 2], offsets: [11, 10, 13, 12], value: 12 },
  { neighbours: [1, 2, 0, 2, 1, 2, 1, 2], offsets: [12, 11, 10, 13], value: 13 },
  { neighbours: [1, 2, 1, 2, 0, 2, 1, 2], offsets: [13, 12, 11, 10], value: 14 },
  { neighbours: [1, 2, 1, 2, 1, 2, 1, 2], offsets: [14, 14, 14, 14], value: 15 },
  { neighbours: [2, 2, 2, 2, 2, 2, 2, 2], offsets: [1, 1, 1, 1], value: 0 },
]);
/** Frames of every record of the channel table (native frameCount). */
const CHANNEL_FRAME_COUNT = 1;
/** The records of the channel table with their frame state (native channelContext). */
const CHANNEL_MATCH = CANAL_IMAGE_ROWS.map((row) => ({ ...row, frameCount: CHANNEL_FRAME_COUNT, currentFrame: 0 }));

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
 * Quarter turn of the view (Orientation value) from the native city orientation the grids carry (0, 2, 4 or 6).
 * @param {{orientation?: number}} grids city grids
 * @returns {number} 0 to 3
 */
function viewTurnOf(grids) {
  return Math.trunc((grids.orientation ?? 0) / 2);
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
  const eastWest = turnedSide(axis, viewTurnOf(grids));
  const first = eastWest !== 0 ? terrainAt(grids, index + 1) : terrainAt(grids, index - MAP_SIDE);
  const second = eastWest !== 0 ? terrainAt(grids, index - 1) : terrainAt(grids, index + MAP_SIDE);
  return (first & TERRAIN_ROAD) === 0 && (second & TERRAIN_ROAD) === 0;
}

/**
 * Grid indexes of the flood tile objects that are not floodplain (FloodTile with isFloodplain 0), over every flood list
 * of the city (farmTypes.js inactiveFloodTiles). Every other tile has no such object, which the native road test answers
 * like a floodplain object.
 * @param {Object | null} state city state with the optional flood lists
 * @returns {Set<number>} grid indexes of the non-floodplain flood objects
 */
export function nonFloodplainObjects(state) {
  return state ? inactiveFloodTiles(state) : new Set();
}

/**
 * Tells whether a road may be laid on a canal object tile (native MapCanPlaceRoadOnCanalObject). A canal tile answers
 * with roadUnderCanal. A tile with no flood object, or a floodplain one, answers yes. Another object needs a floodplain
 * edge image on the axis, and the two tiles beside it on the other axis must hold neither a road nor a route distance.
 * @param {Object} grids grid object with terrain, images, imageBases and orientation
 * @param {number} index grid index of the tile
 * @param {Set<number>} [objects] grid indexes of the non-floodplain flood objects (nonFloodplainObjects); empty when omitted
 * @param {Int32Array | null} [distances] route distance field in progress (positive where reached), or null
 * @returns {boolean} true when a road may be placed on the object
 */
export function canPlaceRoadOnCanalObject(grids, index, objects = new Set(), distances = null) {
  if ((terrainAt(grids, index) & TERRAIN_CANAL) !== 0) return roadUnderCanal(grids, index);
  if (!objects.has(index)) return true;
  const reached = (at) => (distances?.[at] ?? 0) > 0;
  const base = grids.imageBases?.floodplainEdge;
  if (!Number.isFinite(base)) return false;
  const offset = grids.images[index] - base;
  let side;
  if (OBJECT_SIDE_ZERO.has(offset)) side = 0;
  else if (OBJECT_SIDE_ONE.has(offset)) side = 1;
  else return false;
  side = turnedSide(side, viewTurnOf(grids));
  if (side !== 0) {
    if ((terrainAt(grids, index - MAP_SIDE) & TERRAIN_ROAD) !== 0 || reached(index - MAP_SIDE)) return false;
    if ((terrainAt(grids, index + MAP_SIDE) & TERRAIN_ROAD) !== 0) return false;
    return !reached(index + MAP_SIDE);
  }
  if ((terrainAt(grids, index + 1) & TERRAIN_ROAD) !== 0 || reached(index + 1)) return false;
  if ((terrainAt(grids, index - 1) & TERRAIN_ROAD) !== 0) return false;
  return !reached(index - 1);
}

/**
 * Tells whether a canal may cross a road tile (native MapCanPlaceCanalOnRoad): a roadblock always allows it; otherwise
 * the road image must run along the canal axis (the floodplain road group on floodplain, the paved group on buildable
 * ground, the dirt group elsewhere) and no canal may border the road on that axis.
 * @param {Object} grids grid object with terrain, images, buildingIds, imageBases, orientation and the desirability (height) grid
 * @param {Object | null} state city state with the building records
 * @param {number} index grid index of the road tile
 * @returns {boolean} true when a canal may be laid over the road
 */
export function canPlaceCanalOnRoad(grids, state, index) {
  const id = grids.buildingIds[index];
  if (id !== 0 && state?.buildings?.[id]?.buildingType === BuildingType.Roadblock) return true;
  const flags = terrainAt(grids, index);
  const bases = grids.imageBases ?? {};
  if ((flags & TERRAIN_FLOODPLAIN) === 0 && ((grids.footprints?.[index] ?? 0) & FOOTPRINT_PLAZA) !== 0) {
    return canPlaceCanalOnPlazaRoad(grids, state, index, bases.plazaRoad);
  }
  let base;
  if ((flags & TERRAIN_FLOODPLAIN) !== 0) base = bases.floodplainRoad;
  else base = isBuildableTile(null, grids, index) ? bases.pavedRoad : bases.dirtRoad;
  if (!Number.isFinite(base)) return false;
  let offset = grids.images[index] - base;
  let side;
  if (ROAD_SIDE_ONE.has(offset)) side = 1;
  else if (ROAD_SIDE_ZERO.has(offset)) side = 0;
  else return false;
  side = turnedSide(side, viewTurnOf(grids));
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
    plazaRoad: first(437),
    pavedRoad: first(530),
    dirtRoad: first(540),
  };
}

/**
 * Counts the cardinal neighbours that take a road connection (native MapAdjacentRoadCount): a road or submerged road,
 * or a roadblock or ferry landing building.
 * @param {Object} grids grid object with terrain and buildingIds
 * @param {Object | null} state city state with the building records
 * @param {number} index grid index of the tile
 * @returns {number} the number of connected cardinal neighbours, 0 to 4
 */
function roadConnectionCount(grids, state, index) {
  let count = 0;
  for (const delta of SIDE_DELTA) {
    const neighbour = index + delta;
    const flags = terrainAt(grids, neighbour);
    if ((flags & TERRAIN_ROAD_ANY) !== 0) {
      count++;
      continue;
    }
    if ((flags & TERRAIN_BUILDING) === 0) continue;
    const type = state?.buildings?.[grids.buildingIds[neighbour]]?.buildingType;
    if (type === BuildingType.Roadblock || type === BuildingType.FerryLanding) count++;
  }
  return count;
}

/**
 * Tells whether a canal may cross a plaza road tile (native MapCanPlaceCanalOnRoad, plaza branch): the plaza image must
 * be one of the first three of its group, at most two cardinal roads may join the tile, and no diagonal road pair may
 * cross it.
 * @param {Object} grids grid object with terrain, images, buildingIds
 * @param {Object | null} state city state with the building records
 * @param {number} index grid index of the plaza road tile
 * @param {number | null | undefined} plazaBase runtime image of the plaza road group
 * @returns {boolean} true when a canal may be laid over the plaza road
 */
function canPlaceCanalOnPlazaRoad(grids, state, index, plazaBase) {
  if (!Number.isFinite(plazaBase)) return false;
  if (grids.images[index] - plazaBase >= 3) return false;
  if (roadConnectionCount(grids, state, index) > 2) return false;
  const onRoad = (offset) => (terrainAt(grids, offset) & TERRAIN_ROAD_ANY) !== 0;
  const vertical = onRoad(index - MAP_SIDE) || onRoad(index + MAP_SIDE);
  const horizontal = onRoad(index + 1) || onRoad(index - 1);
  return !(vertical && horizontal);
}

/**
 * Tells whether a canal tile is connected to one cardinal side (native MapAdjacentAddChannelSide). A canal beside the
 * tile connects, except that a road tile joins only a canal side without a road on the two tiles beside it.
 * @param {Object} grids grid object with terrain
 * @param {number} index grid index of the canal tile
 * @param {number} side cardinal side: 0 north, 1 east, 2 south, 3 west
 * @returns {boolean} true when the canal side connects
 */
function channelSideConnected(grids, index, side) {
  const offsets = CHANNEL_SIDE_OFFSETS[side];
  const neighbour = terrainAt(grids, index + offsets[0]);
  if ((neighbour & TERRAIN_CANAL) === 0) return false;
  const roadAt = (offset) => (terrainAt(grids, index + offset) & TERRAIN_ROAD_ANY) !== 0;
  if ((terrainAt(grids, index) & TERRAIN_ROAD) !== 0) {
    if ((neighbour & TERRAIN_ROAD_ANY) !== 0) return false;
    return roadAt(offsets[1]) || roadAt(offsets[2]);
  }
  return (neighbour & TERRAIN_ROAD_ANY) === 0 || roadAt(offsets[3]) || roadAt(offsets[4]);
}

/**
 * Lists the neighbour flags of a canal tile for the channel table (native MapAdjacentChannelFlags): the floodplain
 * water edges, the connected canal sides and the water lift sides. A water lift takes a side when its orientation
 * axis faces the tile; a lift record without an orientation takes none.
 * @param {Object} grids grid object with terrain and buildingIds
 * @param {Object | null} state city state with the building records
 * @param {number} index grid index of the canal tile
 * @returns {Uint8Array} eight flags in the native order, only the cardinal entries 0, 2, 4 and 6 can be set
 */
export function canalNeighbourFlags(grids, state, index) {
  const adjacent = new Uint8Array(8);
  const current = terrainAt(grids, index);
  if ((current & TERRAIN_FLOODPLAIN) !== 0) {
    for (let side = 0; side < 4; side++) {
      if ((terrainAt(grids, index + SIDE_DELTA[side]) & TERRAIN_WATER) !== 0) adjacent[side * 2] = 1;
    }
  }
  for (let side = 0; side < 4; side++) {
    if (channelSideConnected(grids, index, side)) adjacent[side * 2] = 1;
  }
  for (let side = 0; side < 4; side++) {
    const neighbour = index + SIDE_DELTA[side];
    if ((terrainAt(grids, neighbour) & TERRAIN_BUILDING) === 0) continue;
    const record = state?.buildings?.[grids.buildingIds[neighbour]];
    if (record?.buildingType !== BuildingType.WaterLift || record.orientation === undefined) continue;
    if ((terrainAt(grids, index + SIDE_OPPOSITE[side]) & current & TERRAIN_ROAD) !== 0) continue;
    const axis = record.orientation & 1;
    if ((side & 1) !== 0 ? axis !== 0 : axis === 0) adjacent[side * 2] = 1;
  }
  return adjacent;
}

/**
 * Matches the neighbours of a canal tile against the channel table and publishes the match to the selection of the
 * program (native MapAdjacentChannelFlags, then MapImageContextMatch with the channel table): the orientation offset of
 * the view, the value of the record and its frame. The last record accepts every tile, so a record always matches.
 * @param {Object} grids grid object with terrain, buildingIds and orientation
 * @param {Object | null} state city state with the building records
 * @param {number} index grid index of the canal tile
 * @returns {{frame: number, recordValue: number, orientationOffset: number}} the selection of the program
 */
export function matchChannel(grids, state, index) {
  matchRecords(canalNeighbourFlags(grids, state, index), grids.orientation ?? 0, CHANNEL_MATCH, CYCLE_FRAME, false, mapImageSelection);
  return mapImageSelection;
}

/**
 * Chooses the image of a canal tile by its neighbours (native MapRefreshChannelRegion, image part). The image is the
 * canal group base plus the frame and the orientation offset of the match and the wet or dry alternate. A road on the
 * tile (a bridge) adds 42 on buildable ground or 15 otherwise, to the offset the selection keeps; a floodplain tile adds
 * the floodplain shift.
 * @param {Object} grids grid object with terrain, images, buildingIds, imageBases and orientation
 * @param {Object | null} state city state with the building records
 * @param {{heights?: Uint8Array | number[]} | null} context image context with the tile heights for the buildable test
 * @param {number} index grid index of the canal tile
 * @param {number} alternate 0 for the wet variant, the dry shift for the dry variant
 * @param {number} [northRoad] road bits of the north tile that turn a bridge without a canal row (native: the road bit in
 *   MapRefreshChannelRegion, the road and submerged road bits in MapSetChannelImage)
 * @returns {number | null} the runtime image id, or null without a canal group base
 */
export function canalImageAt(grids, state, context, index, alternate, northRoad = TERRAIN_ROAD) {
  const base = grids.imageBases?.canal;
  if (!Number.isFinite(base)) return null;
  const selection = matchChannel(grids, state, index);
  const flags = terrainAt(grids, index);
  if ((flags & TERRAIN_ROAD) !== 0) {
    if (selection.recordValue === 0) selection.orientationOffset = (terrainAt(grids, index - MAP_SIDE) & northRoad) === 0 ? 1 : 0;
    selection.orientationOffset += isBuildableTile(context, grids, index) ? 42 : 15;
  }
  let image = base + selection.frame + selection.orientationOffset + alternate;
  if ((flags & TERRAIN_FLOODPLAIN) !== 0) image += FLOODPLAIN_CANAL_SHIFT;
  return image;
}

/** How a canal re-image picks the wet or dry variant: region keeps the variant of the current image (native
 * MapRefreshChannelRegion), set always gives the wet variant (native MapSetChannelImage, whose dry test can never hold),
 * dry always gives the dry variant (native MapSetChannelImage with its full flag, a newly laid canal). */
export const CanalRefresh = Object.freeze({ region: 0, set: 1, dry: 2 });
/** Property bits kept by a channel re-image, and the plaza bit a bridge clears first (native 240 and 127 masks). */
const FOOTPRINT_KEPT_ON_CHANNEL = 240;
const FOOTPRINT_WITHOUT_PLAZA = 127;

/**
 * Re-images a canal tile by its neighbours (native MapRefreshChannelRegion, or MapSetChannelImage with mode set): a canal
 * tile without water or a building takes the image of canalImageAt. In the region mode the variant is kept from the
 * current image: an image below the canal group or at or above its dry shift is dry. A bridge loses the plaza bit, the
 * low property bits are cleared, and the canal water byte takes the record value of the match from the selection, as
 * the native passes store it there.
 * @param {Object} grids grid object with terrain, images, edges, footprints, buildingIds, imageBases and orientation
 * @param {Object | null} state city state with the building records
 * @param {{heights?: Uint8Array | number[]} | null} context image context with the tile heights
 * @param {number} index grid index of the tile
 * @param {number} [mode] CanalRefresh value, default region
 * @returns {boolean} true when the tile was re-imaged
 */
export function refreshCanalImage(grids, state, context, index, mode = CanalRefresh.region) {
  const flags = terrainAt(grids, index);
  if ((flags & TERRAIN_CANAL) === 0 || (flags & (TERRAIN_WATER | TERRAIN_BUILDING)) !== 0) return false;
  // Native MapSetChannelImage leaves a tile that holds a building id; the region pass has no such test.
  if (mode !== CanalRefresh.region && (grids.buildingIds?.[index] ?? 0) !== 0) return false;
  const base = grids.imageBases?.canal;
  if (!Number.isFinite(base)) return false;
  let alternate = mode === CanalRefresh.dry ? CANAL_DRY_SHIFT : 0;
  if (mode === CanalRefresh.region) {
    const difference = grids.images[index] - base;
    alternate = difference < 0 || difference >= CANAL_DRY_SHIFT ? CANAL_DRY_SHIFT : 0;
  }
  const image = canalImageAt(grids, state, context, index, alternate, mode === CanalRefresh.region ? TERRAIN_ROAD : TERRAIN_ROAD_ANY);
  if (image === null) return false;
  if (grids.footprints) {
    if ((flags & TERRAIN_ROAD) !== 0) grids.footprints[index] &= FOOTPRINT_WITHOUT_PLAZA;
    grids.footprints[index] &= FOOTPRINT_KEPT_ON_CHANNEL;
  }
  grids.images[index] = image;
  grids.edges[index] |= DRAW_TILE_FLAG;
  if (grids.canalWater) grids.canalWater[index] = mapImageSelection.recordValue;
  return true;
}

/**
 * Image of a road laid on a canal tile, a bridge (native MapSetRoadImage, canal branch). The wet or dry state is kept
 * from the old image. The channel match is published to the selection of the program; a bridge whose match holds no
 * record value takes the orientation from the canal beside it on the west or east side, and the selection keeps it.
 * Buildable ground adds 42 and other ground adds 15, plus the floodplain shift on dry ground only.
 * @param {Object} grids grid object with terrain, images, buildingIds, footprints, imageBases and orientation
 * @param {Object | null} state city state with the building records
 * @param {{heights?: Uint8Array | number[]} | null} context image context with the tile heights
 * @param {number} index grid index of the canal tile
 * @returns {number} the runtime image id, or 0 when the tile takes no bridge image
 */
export function bridgeImageAt(grids, state, context, index) {
  const base = grids.imageBases?.canal;
  if (!Number.isFinite(base) || grids.buildingIds[index] !== 0) return 0;
  if ((grids.footprints[index] & FOOTPRINT_PLAZA) !== 0) return 0;
  const saved = grids.images[index] - base >= CANAL_DRY_SHIFT ? CANAL_DRY_SHIFT : 0;
  const selection = matchChannel(grids, state, index);
  if (selection.recordValue === 0) {
    const canalBeside = ((terrainAt(grids, index - 1) | terrainAt(grids, index + 1)) & TERRAIN_CANAL) !== 0;
    selection.orientationOffset = canalBeside ? 0 : 1;
  }
  const offset = selection.orientationOffset;
  if (isBuildableTile(context, grids, index)) return base + offset + saved + 42;
  let image = base + offset + saved + 15;
  if ((terrainAt(grids, index) & TERRAIN_FLOODPLAIN) !== 0) image += FLOODPLAIN_CANAL_SHIFT;
  return image;
}
