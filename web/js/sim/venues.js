/**
 * Venue construction of booths, bandstands, pavilions and the festival square: the site check on a road crossing, the
 * choice of the building slots inside the plaza, the plaza tiles under the venue, and the removal of a venue.
 * Original owners: game/building/EntertainmentConstruction.c (EntertainmentSiteValid, EntertainmentSelectSlot and the
 * four Build functions), game/building/VenueGeometry.c (ConstructionVenueIsCrossing, ConstructionVenueFreeSpots,
 * ConstructionVenueFillRoadGrid), game/building/VenueImages.c (VenueOrientationImages), game/map/VenueTiles.c
 * (MapAddVenuePlazaTiles), game/ui/CityUndoLive.c (CityUndoVenueRemove).
 *
 * Positions in the builders are map tiles (as the building records hold them); the grid index of a tile is
 * state.mapOrigin plus the row stride. A venue keeps its plaza anchor in venueGridOffset.
 * The native site check reads the shared cursor anchor (set by CityViewMouseSelect to the tile under the cursor unless the
 * selection is locked) while the commit passes the drag end; the web has no locked selection, so both are the placed tile.
 * The preview ghost (VenueGhostDraw) is render/venueGhost.js. The preview backup restore (RestorePreview) has no web
 * counterpart: the web draws the ghost without writing the grids.
 */
import { BuildingType } from "./buildMenu.js";
import { groupRuntimeId } from "./buildingImages.js";
import { allocateBuildingRecord } from "./buildingAllocator.js";
import { captureUndoBuilding } from "./undoArming.js";
import {
  placeSurfaceSquare, refreshEmptyGround, refreshMarshImages, refreshMeadowImages, refreshSurroundingEmpty, refreshWaterShoreImages, surroundOf,
} from "./surfaceImages.js";
import { refreshFloodplainImages } from "./floodplainImages.js";
import { sweepOfState } from "./mapSweep.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { floodListsOf } from "./floodBuild.js";
import { refreshPavedImages, refreshRubbleImages, setRubbleImage } from "./surfaceLoadPasses.js";
import { setRouteTile } from "./routeTiles.js";
import { updateCitizenRect } from "./routingGrids.js";
import { followLink } from "./fire.js";
import { postCityWarning } from "./cityWarnings.js";
import { TERRAIN_NOT_CLEAR_BITS, TERRAIN_KEPT_ON_CLEAR } from "./construction.js";
import { TERRAIN_FLOODPLAIN } from "./constructionRequirements.js";

/** Row stride and the side of the occupancy grid of a venue (native ConstructionVenueGridCells is five by five). */
const GRID_STRIDE = 228;
const OCCUPANCY_SIDE = 5;
/** Terrain bits (native TerrainFlag values). */
const TERRAIN_WATER = 4;
const TERRAIN_BUILDING = 8;
const TERRAIN_GARDEN = 32;
const TERRAIN_ROAD = 64;
/** Property byte bits kept on a plaza tile and on a cleared venue tile (native values 96 and 224), and the edge draw flag. */
const PROPERTY_KEPT_ON_PLAZA = 96;
const PROPERTY_KEPT_ON_CLEAR = 224;
const EDGE_DRAW_FLAG = 64;
const EDGE_KEPT_ON_CLEAR = 192;
/** Image groups of the venue images (game/assets/ImageGroups.h). */
export const VenueImageGroup = Object.freeze({
  pavilion: 317, festivalSquare: 318, pavilionStages: 319, bandstand: 327, garden: 328, venueRoad: 361,
  boothStages: 381, booth: 383,
});
/** Kinds of the entertainment builders (native EntertainmentKind). */
export const VenueKind = Object.freeze({ booth: BuildingType.Booth, bandstand: BuildingType.Bandstand, pavilion: BuildingType.Pavilion, festivalSquare: BuildingType.FestivalSquare });

/** Venue image offsets, four orientations per venue (native table at the venue offsets, 216 values). */
const VENUE_OFFSETS = Object.freeze([
  0, 1, 2, 3, 2, 0, 3, 1, 3, 2, 1, 0, 1, 3, 0, 2, 0, 1, 2, 3, 4, 5, 6, 7,
  8, 6, 3, 0, 7, 4, 1, 8, 5, 2, 8, 7, 6, 5, 4, 3, 2, 1, 0, 2, 5, 8, 1, 4,
  7, 0, 3, 6, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 12, 8, 4, 0,
  13, 9, 5, 1, 14, 10, 6, 2, 15, 11, 7, 3, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4,
  3, 2, 1, 0, 3, 7, 11, 15, 2, 6, 10, 14, 1, 5, 9, 13, 0, 4, 8, 12, 0, 1, 2, 3,
  4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 20, 15, 10,
  5, 0, 21, 16, 11, 6, 1, 22, 17, 12, 7, 2, 23, 18, 13, 8, 3, 24, 19, 14, 9, 4, 24, 23,
  22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 4,
  9, 14, 19, 24, 3, 8, 13, 18, 23, 2, 7, 12, 17, 22, 1, 6, 11, 16, 21, 0, 5, 10, 15, 20,
]);
/** First table entry of each venue (booth, bandstand, pavilion, festival square). */
const VENUE_STARTS = Object.freeze([0, 16, 52, 116]);
/** Preference ranks of the free slots of the bandstand and the pavilion (native entertainmentBandstandRanks, PavilionRanks). */
const BANDSTAND_RANKS = Object.freeze([0, 1, 0, 1, 2, 1, 0, 1, 0]);
const PAVILION_RANKS = Object.freeze([0, 1, 1, 0, 1, 2, 2, 1, 1, 2, 2, 1, 0, 1, 1, 0]);
/** Site patterns of the 2x2 to 5x5 venues, indexed column * size + row (native entertainmentPattern2 to 5). */
const PATTERNS = Object.freeze([
  Object.freeze([1, 1, 1, 1]),
  Object.freeze([0, 1, 0, 1, 0, 1, 0, 1, 0]),
  Object.freeze([0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 0]),
  Object.freeze([0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]),
]);
/** Image offsets of the two stage tiles by view side and rotation (native VenueOrientationImages offsets). */
const STAGE_OFFSETS = Object.freeze([
  [[1, 0], [2, 3]], [[2, 3], [0, 1]], [[0, 1], [3, 2]], [[3, 2], [1, 0]],
]);

/**
 * Side of the venue footprint of a kind (native VenueExtent): booth 2, bandstand 3, pavilion 4, festival square 5.
 * @param {number} kind building type of the venue
 * @returns {number} side in tiles
 */
export function venueExtent(kind) {
  return kind === VenueKind.booth ? 2 : kind === VenueKind.bandstand ? 3 : kind === VenueKind.pavilion ? 4 : 5;
}

/**
 * Pattern value of a site tile (native ConstructionVenuePattern): sizes outside 2 to 5 count as one.
 * @param {number} column column inside the site
 * @param {number} row row inside the site
 * @param {number} size site side
 * @returns {number} the pattern value
 */
function sitePattern(column, row, size) {
  if (size < 2 || size > 5) return 1;
  return PATTERNS[size - 2][column * size + row];
}

/**
 * Images of the two stage tiles of a bandstand pair (native VenueOrientationImages); the view orientation must be even and
 * at most six, and the rotation 0 or 1.
 * @param {number} viewOrientation view orientation 0, 2, 4 or 6
 * @param {number} base first runtime image of the venue road group
 * @param {number} rotation 0 for stages one below the other, 1 for side by side
 * @returns {{main: number, next: number} | null} the images, or null for an unsupported input
 */
export function venueOrientationImages(viewOrientation, base, rotation) {
  if (rotation < 0 || rotation > 1 || viewOrientation < 0 || viewOrientation > 6 || (viewOrientation & 1) !== 0) return null;
  const pair = STAGE_OFFSETS[viewOrientation / 2][rotation];
  return { main: base + pair[0], next: base + pair[1] };
}

/**
 * Fills the occupancy grid with the road tiles of the site (native ConstructionVenueFillRoadGrid): column * 5 + row is one
 * where the tile is a road.
 * @param {Uint8Array | number[]} occupancy the 25-cell grid, cleared and filled
 * @param {Uint32Array} terrain terrain flags by grid index
 * @param {number} origin grid index of map tile (0, 0)
 * @param {number} x site column in map tiles
 * @param {number} y site row in map tiles
 * @param {number} kind venue building type
 * @returns {void}
 */
export function fillRoadGrid(occupancy, terrain, origin, x, y, kind) {
  const size = kind === VenueKind.booth || kind === VenueKind.bandstand || kind === VenueKind.pavilion || kind === VenueKind.festivalSquare
    ? venueExtent(kind) : 1;
  occupancy.fill(0);
  for (let row = 0; row < size; row += 1) {
    for (let column = 0; column < size; column += 1) {
      occupancy[column * OCCUPANCY_SIDE + row] = (terrain[origin + (y + row) * GRID_STRIDE + x + column] & TERRAIN_ROAD) !== 0 ? 1 : 0;
    }
  }
}

/**
 * Tells whether a site tile is a crossing of roads on all sides that matter (native ConstructionVenueIsCrossing): a road tile
 * whose four sides (up, right, down, left, to the site edge) are roads on enough sides.
 * @param {Uint32Array} terrain terrain flags by grid index
 * @param {number} origin grid index of map tile (0, 0)
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {number} originX site column
 * @param {number} originY site row
 * @param {number} size site side
 * @returns {boolean} true for a crossing
 */
export function isCrossing(terrain, origin, x, y, originX, originY, size) {
  const steps = [-GRID_STRIDE, 1, GRID_STRIDE, -1];
  const lengths = [y - originY, size - 1 + originX - x, originY - y - 1 + size, x - originX];
  let roadSides = 0;
  let nonzeroSides = 0;
  let lastOther = 0;
  const at = origin + y * GRID_STRIDE + x;
  if ((terrain[at] & TERRAIN_ROAD) === 0) return false;
  for (let side = 0; side < 4; side += 1) {
    const step = steps[side];
    let allRoad = terrain[at + step] & TERRAIN_ROAD;
    let remaining = lengths[side] - 1;
    let scan = at + step * 2;
    while (remaining > 0) {
      allRoad &= terrain[scan] & TERRAIN_ROAD;
      scan += step;
      remaining -= 1;
    }
    if (allRoad !== 0) {
      roadSides += 1;
      if (lengths[side] !== 0) nonzeroSides += 1;
    } else {
      lastOther = side;
    }
  }
  if (size === 2 && roadSides > 2 && nonzeroSides > 1 && (lengths[lastOther] === 0 || roadSides === 4)) return true;
  if (roadSides > 3 && nonzeroSides > 2) return true;
  return size !== 5 && roadSides === 3 && nonzeroSides === 3 && lengths[lastOther] === 0;
}

/**
 * Checks the site of a venue (native EntertainmentSiteValid): a crossing tile inside the pattern, no blocked terrain
 * (a flood object that is not floodplain blocks, any terrain but a road with the not-clear bits blocks) and no building.
 * @param {Object} grids city grids with terrain and buildingIds
 * @param {Object | null} state city state with the flood lists and mapOrigin
 * @param {number} kind venue building type
 * @param {number} x site column in map tiles
 * @param {number} y site row in map tiles
 * @returns {boolean} true when the site is valid
 */
export function venueSiteValid(grids, state, kind, x, y) {
  const origin = state?.mapOrigin ?? 0;
  const size = venueExtent(kind);
  const inactive = state ? inactiveFloodTiles(state) : null;
  // Native TerrainMaskNotClearOrFloodplain: every bit that is not a clear-ground bit, and the floodplain bit.
  const blocking = (~TERRAIN_NOT_CLEAR_BITS | TERRAIN_FLOODPLAIN) >>> 0;
  let access = false;
  let clear = true;
  let free = true;
  for (let row = 0; row < size; row += 1) {
    for (let column = 0; column < size; column += 1) {
      if (sitePattern(column, row, size) !== 0 && isCrossing(grids.terrain, origin, x + column, y + row, x, y, size)) access = true;
      const index = origin + (y + row) * GRID_STRIDE + x + column;
      const terrain = grids.terrain[index];
      if (inactive?.has(index)) clear = false;
      if ((terrain & blocking) !== 0 && (terrain & TERRAIN_ROAD) === 0) clear = false;
      if (grids.buildingIds[index] > 0) free = false;
    }
  }
  return access && clear && free;
}

/**
 * Finds the free spots of a part inside the occupancy grid (native ConstructionVenueFreeSpots).
 * @param {Uint8Array | number[]} occupancy the 25-cell grid
 * @param {number} extent site side
 * @param {number} rows rows of the part
 * @param {number} columns columns of the part
 * @returns {number[][]} [x, y] spots in the native scan order
 */
export function freeSpots(occupancy, extent, rows, columns) {
  const availableRows = rows > 1 ? extent - rows + 1 : extent;
  const availableColumns = columns > 1 ? extent - columns + 1 : extent;
  const spots = [];
  for (let y = 0; y < availableColumns; y += 1) {
    for (let x = 0; x < availableRows; x += 1) {
      let empty = true;
      for (let dy = 0; dy < columns && empty; dy += 1) {
        for (let dx = 0; dx < rows; dx += 1) {
          if (occupancy[(x + dx) * OCCUPANCY_SIDE + y + dy] !== 0) {
            empty = false;
            break;
          }
        }
      }
      if (empty) spots.push([x, y]);
    }
  }
  return spots;
}

/**
 * Chooses a slot for one part of a venue and marks it taken (native EntertainmentSelectSlot): the booth takes the first
 * free spot, the bandstand and pavilion the free spot of the lowest rank; a bandstand part that does not fit upright is
 * tried rotated.
 * @param {Uint8Array | number[]} occupancy the 25-cell grid, updated
 * @param {number} x site column in map tiles
 * @param {number} y site row in map tiles
 * @param {number} primary venue kind of the site
 * @param {number} secondary kind of the part to place
 * @returns {{x: number, y: number, rotated: number} | null} the slot position and rotation, or null when none is free
 */
export function selectSlot(occupancy, x, y, primary, secondary) {
  const extent = venueExtent(primary);
  let rows = 1;
  let columns = 1;
  let rotated = 0;
  if (secondary === VenueKind.bandstand) columns = 2;
  else if (secondary === VenueKind.pavilion) {
    rows = 2;
    columns = 2;
  }
  let spots = freeSpots(occupancy, extent, rows, columns);
  if (spots.length === 0) {
    if (secondary === VenueKind.bandstand) {
      rotated = 1;
      spots = freeSpots(occupancy, extent, columns, rows);
    }
    if (spots.length === 0) return null;
  }
  let score = 5;
  let chosen = 0;
  for (let index = 0; index < spots.length; index += 1) {
    if (extent === 2) break;
    const [dx, dy] = spots[index];
    const rank = extent === 3 ? BANDSTAND_RANKS[dx * 3 + dy] : extent === 4 ? PAVILION_RANKS[dx * 4 + dy] : 0;
    if (rank < score) {
      score = rank;
      chosen = index;
    }
  }
  const [dx, dy] = spots[chosen];
  const cell = dx * OCCUPANCY_SIDE + dy;
  occupancy[cell] = 1;
  if (secondary === VenueKind.bandstand) occupancy[cell + (rotated !== 0 ? OCCUPANCY_SIDE : 1)] = 1;
  else if (secondary === VenueKind.pavilion) {
    occupancy[cell + OCCUPANCY_SIDE] = 1;
    occupancy[cell + 1] = 1;
    occupancy[cell + OCCUPANCY_SIDE + 1] = 1;
  }
  return { x: x + dx, y: y + dy, rotated };
}

/**
 * Returns the runtime id of the first image of a venue group, 0 when no library holds it.
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} group native image group
 * @returns {number} the runtime id or 0
 */
function groupFirst(context, group) {
  const base = groupRuntimeId(context, group);
  return base === null ? 0 : base;
}

/**
 * Lays the plaza tiles of a venue (native MapAddVenuePlazaTiles): every site tile joins the building; a tile that is not a
 * road becomes a garden plaza tile (except under the festival square) and a road tile takes the stage or plaza image of the
 * view orientation. Tiles that already show a venue image (booth, plaza or pavilion) are skipped, except for the festival square.
 * @param {Object} grids city grids with terrain, buildingIds, images, footprints, edges and random
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} orientation view orientation 0, 2, 4 or 6
 * @param {number} gridOffset grid index of the site's first tile (venueGridOffset)
 * @param {number} kind venue building type
 * @param {number} id building id of the venue
 * @returns {void}
 */
export function addVenuePlazaTiles(grids, context, orientation, gridOffset, kind, id) {
  const venue = kind === VenueKind.booth ? 0 : kind === VenueKind.bandstand ? 1 : kind === VenueKind.pavilion ? 2 : kind === VenueKind.festivalSquare ? 3 : -1;
  const size = venue >= 0 ? venueExtent(kind) : 1;
  const view = orientation === 0 ? 0 : orientation === 2 ? 1 : orientation === 4 ? 2 : 3;
  const skipBooth = groupFirst(context, VenueImageGroup.booth);
  const plazaBase = groupFirst(context, VenueImageGroup.venueRoad);
  const skipPavilion = groupFirst(context, VenueImageGroup.pavilion);
  const gardenBase = groupFirst(context, VenueImageGroup.garden);
  const defaultImage = groupFirst(context, 437);
  const stageBases = [VenueImageGroup.boothStages, VenueImageGroup.bandstand, VenueImageGroup.pavilionStages, VenueImageGroup.festivalSquare]
    .map((group) => groupFirst(context, group));
  for (let row = 0; row < size; row += 1) {
    for (let column = 0; column < size; column += 1) {
      const offset = gridOffset + row * GRID_STRIDE + column;
      const oldImage = grids.images[offset];
      if (kind !== VenueKind.festivalSquare && (oldImage === skipBooth || (oldImage >= plazaBase && oldImage <= plazaBase + 3) || oldImage === skipPavilion)) continue;
      const oldTerrain = grids.terrain[offset];
      const terrain = (((oldTerrain & (TERRAIN_KEPT_ON_CLEAR | TERRAIN_ROAD)) | TERRAIN_BUILDING) >>> 0);
      grids.buildingIds[offset] = id;
      grids.terrain[offset] = terrain;
      grids.footprints[offset] &= PROPERTY_KEPT_ON_PLAZA;
      if ((oldTerrain & TERRAIN_ROAD) === 0 && kind !== VenueKind.festivalSquare) {
        grids.terrain[offset] = (terrain | TERRAIN_GARDEN) >>> 0;
        grids.images[offset] = gardenBase + (grids.random[offset] & 3);
      } else {
        grids.images[offset] = venue >= 0
          ? stageBases[venue] + VENUE_OFFSETS[VENUE_STARTS[venue] + view * size * size + row * size + column]
          : defaultImage;
        if (grids.citizenRouting) grids.citizenRouting[offset] = 0;
      }
      grids.edges[offset] |= EDGE_DRAW_FLAG;
    }
  }
}

/**
 * Splits a grid index into the grid tile column and row.
 * @param {number} index grid index
 * @returns {{x: number, y: number}} the tile
 */
function gridTileOf(index) {
  return { x: index % GRID_STRIDE, y: Math.floor(index / GRID_STRIDE) };
}

/**
 * Places the single-tile building of a venue part (native MapPlaceSurfaceSquare, 1 x 1) and captures it for the undo.
 * @param {Object} state city state with grids and mapOrigin
 * @param {object | null} context game context for the images of the ground around the tile
 * @param {number} id building id
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} image runtime image of the tile
 * @returns {void}
 */
function placePart(state, context, id, x, y, image) {
  const tile = gridTileOf((state.mapOrigin ?? 0) + y * GRID_STRIDE + x);
  placeSurfaceSquare(state.grids, tile.x, tile.y, 1, 1, image, TERRAIN_BUILDING, state.grids.orientation ?? state.orientation ?? 0, id,
    surroundOf(state, context));
  captureUndoBuilding(state, id);
}

/**
 * Allocates one venue part (native BuildingAllocate) for the current player.
 * @param {Object} state city state
 * @param {number} kind building type
 * @param {number} x map column
 * @param {number} y map row
 * @returns {Object | null} the record, or null when no record is free
 */
function allocatePart(state, kind, x, y) {
  const id = allocateBuildingRecord(state, state.currentCity ?? 0, kind, x, y, 0, 0, null, state.grids);
  return id > 0 ? state.buildings[id] : null;
}

/**
 * Builds a venue (native EntertainmentBuildBooth, Bandstand, Pavilion and FestivalSquare). With preview the site and the
 * slots are checked and nothing changes. Otherwise the records are allocated, the venue tiles are placed, the parts are
 * linked (pavilion, booth, bandstand pair) and the plaza tiles are laid under the whole site.
 * @param {Object} state city state with grids, buildings, city and mapOrigin
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} kind venue building type
 * @param {number} x site column in map tiles (the clicked tile)
 * @param {number} y site row in map tiles
 * @param {boolean} [preview=false] check only
 * @returns {number} the id of the first record, 1 for a successful preview, or 0 when the venue cannot be built
 */
export function buildVenue(state, context, kind, x, y, preview = false) {
  const grids = state.grids;
  const origin = state.mapOrigin ?? 0;
  const orientation = grids.orientation ?? state.orientation ?? 0;
  const width = state.mapWidth ?? GRID_STRIDE;
  const height = state.mapHeight ?? GRID_STRIDE;
  const city = state.city;
  const occupancy = new Array(OCCUPANCY_SIDE * OCCUPANCY_SIDE).fill(0);
  if (kind === VenueKind.festivalSquare) return buildFestivalSquare(state, context, x, y, preview);
  const cx = Math.min(x, width - 1);
  const cy = Math.min(y, height - 1);
  const tile = origin + cy * GRID_STRIDE + cx;
  const venueX = kind === VenueKind.bandstand ? x : cx;
  const venueY = kind === VenueKind.bandstand ? y : cy;
  const siteTile = kind === VenueKind.bandstand ? origin + y * GRID_STRIDE + x : tile;
  if (kind !== VenueKind.bandstand && !venueSiteValid(grids, state, kind, x, y)) return 0;
  fillRoadGrid(occupancy, grids.terrain, origin, venueX, venueY, kind);
  if (kind === VenueKind.bandstand && !venueSiteValid(grids, state, kind, x, y)) return 0;
  const main = selectSlot(occupancy, venueX, venueY, kind, kind);
  if (!main) return 0;
  let stage = null;
  let booth = null;
  if (kind === VenueKind.bandstand) {
    booth = selectSlot(occupancy, venueX, venueY, kind, VenueKind.booth);
    if (!booth) return 0;
    stage = main;
  } else if (kind === VenueKind.pavilion) {
    stage = selectSlot(occupancy, venueX, venueY, kind, VenueKind.bandstand);
    if (!stage) return 0;
    booth = selectSlot(occupancy, venueX, venueY, kind, VenueKind.booth);
    if (!booth) return 0;
  }
  if (preview) return 1;
  const rotation = stage ? stage.rotated : 0;
  const roadBase = groupFirst(context, VenueImageGroup.venueRoad);
  const boothImage = groupFirst(context, VenueImageGroup.booth);
  const stageImages = stage ? venueOrientationImages(orientation, roadBase, rotation) : null;
  let first;
  if (kind === VenueKind.booth) {
    first = allocatePart(state, kind, main.x, main.y);
    if (!first) return 0;
    first.venueHasPlaza = 1;
    first.venueGridOffset = siteTile;
    placePart(state, context, first.id, main.x, main.y, boothImage);
  } else if (kind === VenueKind.bandstand) {
    const a = allocatePart(state, kind, main.x, main.y);
    if (!a) return 0;
    first = a;
    a.venueHasPlaza = 1;
    a.venueOrientation = rotation;
    a.venueGridOffset = siteTile;
    placePart(state, context, a.id, main.x, main.y, stageImages?.main ?? 0);
    const sx = main.x + (rotation !== 0 ? 1 : 0);
    const sy = main.y + (rotation !== 0 ? 0 : 1);
    const b = allocatePart(state, kind, sx, sy);
    if (!b) return 0;
    // The fields are written before the undo capture inside placePart, so the undo record holds them.
    b.venueGridOffset = siteTile;
    a.venueOrientation = rotation;
    b.venueHasPlaza = 0;
    placePart(state, context, b.id, sx, sy, stageImages?.next ?? 0);
    const c = allocatePart(state, VenueKind.booth, booth.x, booth.y);
    if (!c) return 0;
    c.venueHasPlaza = 0;
    c.venueGridOffset = siteTile;
    placePart(state, context, c.id, booth.x, booth.y, boothImage);
    a.nextPartBuildingId = b.id;
    b.prevPartBuildingId = a.id;
    b.nextPartBuildingId = c.id;
    c.prevPartBuildingId = b.id;
  } else {
    const pavilion = allocatePart(state, kind, main.x, main.y);
    if (!pavilion) return 0;
    first = pavilion;
    pavilion.venueHasPlaza = 1;
    pavilion.venueGridOffset = siteTile;
    const tilePavilion = gridTileOf(origin + main.y * GRID_STRIDE + main.x);
    placeSurfaceSquare(grids, tilePavilion.x, tilePavilion.y, 2, 2, groupFirst(context, VenueImageGroup.pavilion), TERRAIN_BUILDING, orientation, pavilion.id,
      surroundOf(state, context));
    captureUndoBuilding(state, pavilion.id);
    const c = allocatePart(state, VenueKind.booth, booth.x, booth.y);
    if (!c) return 0;
    c.venueHasPlaza = 0;
    c.venueGridOffset = siteTile;
    placePart(state, context, c.id, booth.x, booth.y, boothImage);
    const a = allocatePart(state, VenueKind.bandstand, stage.x, stage.y);
    if (!a) return 0;
    a.venueHasPlaza = 0;
    a.venueOrientation = rotation;
    a.venueGridOffset = siteTile;
    placePart(state, context, a.id, stage.x, stage.y, stageImages?.main ?? 0);
    const sx = stage.x + (rotation !== 0 ? 1 : 0);
    const sy = stage.y + (rotation !== 0 ? 0 : 1);
    const b = allocatePart(state, VenueKind.bandstand, sx, sy);
    if (!b) return 0;
    b.venueHasPlaza = 0;
    b.venueGridOffset = siteTile;
    placePart(state, context, b.id, sx, sy, stageImages?.next ?? 0);
    a.venueOrientation = rotation;
    c.venueOrientation = rotation;
    pavilion.venueOrientation = rotation;
    pavilion.nextPartBuildingId = c.id;
    c.prevPartBuildingId = pavilion.id;
    c.nextPartBuildingId = a.id;
    a.prevPartBuildingId = c.id;
    a.nextPartBuildingId = b.id;
    b.prevPartBuildingId = a.id;
  }
  addVenuePlazaTiles(grids, context, orientation, siteTile, kind, first.id);
  return first.id;
}

/**
 * Builds the festival square (native EntertainmentBuildFestivalSquare): refused when the city has one; the square record
 * covers the five by five site, and its plaza is laid under the whole site.
 * @param {Object} state city state with grids, city and mapOrigin
 * @param {object | null} context game context
 * @param {number} x site column in map tiles
 * @param {number} y site row in map tiles
 * @param {boolean} preview check only
 * @returns {number} the record id, 1 for a successful preview, or 0
 */
function buildFestivalSquare(state, context, x, y, preview) {
  const city = state.city;
  const grids = state.grids;
  const origin = state.mapOrigin ?? 0;
  if ((city.festivalSquareX ?? -1) !== -1 && (city.festivalSquareY ?? -1) !== -1) return 0;
  if (!venueSiteValid(grids, state, VenueKind.festivalSquare, x, y)) return 0;
  if (preview) return 1;
  const cx = Math.min(x, (state.mapWidth ?? GRID_STRIDE) - 1);
  const cy = Math.min(y, (state.mapHeight ?? GRID_STRIDE) - 1);
  const tile = origin + cy * GRID_STRIDE + cx;
  city.festivalSquareX = cx;
  city.festivalSquareY = cy;
  const record = allocatePart(state, VenueKind.festivalSquare, cx, cy);
  if (!record) return 0;
  captureUndoBuilding(state, record.id);
  record.venueGridOffset = tile;
  record.venueHasPlaza = 1;
  addVenuePlazaTiles(grids, context, grids.orientation ?? state.orientation ?? 0, tile, VenueKind.festivalSquare, record.id);
  city.festivalSquarePlaced = 1;
  return record.id;
}

/**
 * Removes a venue (native CityUndoVenueRemove). Every tile of the square of the venue is cleared and keeps only its kept
 * terrain, its water and its road, and remembers the removed kind for the rubble information. A road tile is laid again
 * as a road tile (MapSetRoadTile), which draws the roads of its block and the ground around it; any other tile turns into
 * rubble when a collapse removes the venue (MapSetRubbleImage). Then the passes of the original run in its order: the
 * empty ground of the square and of the tile ring around it, the groundwater around, and over the square and one tile
 * past its far edges the meadow, the floodplain, the water, the marsh, the rubble, the plazas and the citizen routing.
 * @param {Object} state city state with grids, buildings, city, mapOrigin and rubbleTypes
 * @param {number} main building id of the main part of the venue
 * @param {number} kind venue building type
 * @param {{pavedRefreshPending?: boolean}} [options] pavedRefreshPending is the native flag a collapse sets before the
 *   call and the removal clears: it turns the tiles without a road into rubble
 * @returns {void}
 */
export function undoVenueRemove(state, main, kind, options = {}) {
  const grids = state.grids;
  const record = state.buildings[main];
  const context = state.evolveContext?.imageContext ?? null;
  if (record.buildingType === BuildingType.FestivalSquare) {
    state.city.festivalSquarePlaced = 0;
  }
  const size = kind === VenueKind.bandstand ? 3 : kind === VenueKind.booth ? 2 : kind === VenueKind.pavilion ? 4 : kind === VenueKind.festivalSquare ? 5 : 0;
  const orientation = grids.orientation ?? state.orientation ?? 0;
  const rubbleTypes = (state.rubbleTypes ??= new Map());
  const start = gridTileOf(record.venueGridOffset);
  for (let row = 0; row < size; row += 1) {
    for (let column = 0; column < size; column += 1) {
      const cell = record.venueGridOffset + row * GRID_STRIDE + column;
      if (grids.tileDirection) grids.tileDirection[cell] = 0;
      if (grids.canalWater) grids.canalWater[cell] = 0;
      grids.footprints[cell] &= PROPERTY_KEPT_ON_CLEAR;
      grids.buildingIds[cell] = 0;
      if (grids.heat) grids.heat[cell] = 0;
      grids.edges[cell] = ((grids.edges[cell] & EDGE_KEPT_ON_CLEAR) | EDGE_DRAW_FLAG) & 255;
      const flags = (grids.terrain[cell] & (TERRAIN_KEPT_ON_CLEAR | TERRAIN_WATER | TERRAIN_ROAD)) >>> 0;
      grids.images[cell] = 0;
      grids.terrain[cell] = flags;
      rubbleTypes.set(cell, kind);
      if ((flags & TERRAIN_ROAD) !== 0) setRouteTile(grids, state, start.x + column, start.y + row, TERRAIN_ROAD, context);
      else if (options.pavedRefreshPending) setRubbleImage(grids, context, start.x + column, start.y + row);
    }
  }
  // The native passes the far corner one tile past the square, and its empty-ground pass adds one more tile all around.
  const end = { x: start.x + size, y: start.y + size };
  const lists = floodListsOf(state);
  const ring = { left: start.x - 1, top: start.y - 1, right: end.x + 1, bottom: end.y + 1 };
  refreshEmptyGround(grids, context, orientation, lists, state, ring);
  refreshSurroundingEmpty(grids, start.x, start.y, size, context, orientation, lists, state);
  const rect = { left: start.x, top: start.y, right: end.x, bottom: end.y };
  const sweep = sweepOfState(state);
  refreshMeadowImages(grids, context, rect);
  refreshFloodplainImages(grids, context, lists, sweep, rect);
  refreshWaterShoreImages(grids, context, orientation, lists, rect, sweep);
  refreshMarshImages(grids, context, orientation, rect, sweep);
  refreshRubbleImages(grids, context, rect);
  refreshPavedImages(grids, context, orientation, state.buildings, BuildingType.Roadblock, surroundOf(state, context), rect);
  if (grids.citizenRouting) {
    const mapStart = gridTileOf(record.venueGridOffset - (state.mapOrigin ?? 0));
    updateCitizenRect(state, mapStart.x, mapStart.y, mapStart.x + size, mapStart.y + size, 1);
  }
}

/**
 * Tells whether the first record of a venue chain is the main part of a venue and removes the venue when so (the
 * CellCollapse branch: the collapsed tile belongs to a venue, its main part is the head of the chain).
 * @param {Object} state city state
 * @param {number} id building id of a venue part
 * @returns {boolean} true when a venue was removed
 */
export function removeVenueOfPart(state, id) {
  const main = followLink(state.buildings, id);
  if (main <= 0) return false;
  undoVenueRemove(state, main, state.buildings[main].buildingType, { pavedRefreshPending: true });
  return true;
}

/**
 * Tells whether a building type is one of the venues built with a plaza (booth, bandstand, pavilion, festival square).
 * @param {number} type building type
 * @returns {boolean} true for a venue tool
 */
export function isVenueType(type) {
  return type === VenueKind.booth || type === VenueKind.bandstand || type === VenueKind.pavilion || type === VenueKind.festivalSquare;
}

/**
 * Side added to the clicked tile for the entry point guard of a venue commit (native footprint 1 booth, 2 bandstand,
 * 3 pavilion, 4 festival square in ConstructionCommit).
 * @param {number} kind venue building type
 * @returns {number} the added side
 */
export function venueEntryGuardSize(kind) {
  return venueExtent(kind) - 1;
}

/** Warning ids of the venue school hints (game/ui/WarningIds.h). */
const WARNING_JUGGLER_SCHOOL = 208;
const WARNING_CONSERVATORY = 209;
const WARNING_DANCE_SCHOOL = 210;
/** Building counts slots of the schools (native buildingTotals 34, 35 and 36). */
const CONSERVATORY_SLOT = 34;
const DANCE_SCHOOL_SLOT = 35;
const JUGGLER_SCHOOL_SLOT = 36;

/**
 * Posts the hints for a missing school after a venue is placed (native ConstructionWarningVenueSchools): the juggler
 * school for any venue, the conservatory for the bandstand and pavilion, the dance school for the pavilion. The three tests
 * are independent and use the live counts.
 * @param {Object} state city state with totalBuildings, editorActive and the warnings strip
 * @param {number} kind venue building type
 * @returns {void}
 */
export function postVenueSchoolWarnings(state, kind) {
  if ((state.editorActive ?? 0) === 1) return;
  if (kind !== VenueKind.booth && kind !== VenueKind.bandstand && kind !== VenueKind.pavilion) return;
  const totals = state.totalBuildings ?? [];
  if ((totals[JUGGLER_SCHOOL_SLOT] ?? 0) < 1) postCityWarning(state, WARNING_JUGGLER_SCHOOL);
  if (kind !== VenueKind.booth && (totals[CONSERVATORY_SLOT] ?? 0) < 1) postCityWarning(state, WARNING_CONSERVATORY);
  if (kind === VenueKind.pavilion && (totals[DANCE_SCHOOL_SLOT] ?? 0) < 1) postCityWarning(state, WARNING_DANCE_SCHOOL);
}
