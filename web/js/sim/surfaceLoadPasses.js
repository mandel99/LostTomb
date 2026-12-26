/**
 * Surface passes of the native MapRefreshAllTiles that the web port did not run yet: the entry and exit marker flags
 * (MapUpdateEntryExitFlags), the rubble tiles (MapRefreshRubble) and the plaza tiles (MapRefreshPavedRegion). The other
 * passes live in surfaceImages.js, floodplainImages.js and irrigationDitchImages.js. All of them walk the map rectangle
 * of surfaceBounds.js, as the native passes clip to the map width and height.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { groupRuntimeId } from "./buildingImages.js";
import { forEachClippedRectTile, inSurfaceDiamond, surfaceBoundsOf } from "./surfaceBounds.js";
import { placeSurfaceSquare } from "./surfaceImages.js";

/** Native sprite group of the map rubble images (ImageGroupRubble) and its variant count mask (random & 7). */
export const MAP_RUBBLE_GROUP = 531;

/** Native sprite group of the plaza tiles (ImageGroupPlazaTiles). */
export const PLAZA_TILES_GROUP = 437;

/** Native sprite group of the entry and exit flags (ImageGroupEntryExitFlags). */
export const ENTRY_EXIT_FLAGS_GROUP = 521;

/** Terrain bits read by the passes (native TerrainFlag values). */
const TERRAIN_ROCK = 2;
const TERRAIN_WATER = 4;
const TERRAIN_BUILDING = 8;
const TERRAIN_GARDEN = 32;
const TERRAIN_ROAD = 64;
const TERRAIN_CANAL = 256;
const TERRAIN_ELEVATION = 512;
const TERRAIN_ACCESS_RAMP = 1024;
const TERRAIN_RUBBLE = 4096;

/** Footprint (property) byte bits: the fixed-image flag that marks a plaza tile, and the low nibble the passes keep. */
const PROPERTY_FIXED_IMAGE = 128;
const PROPERTY_KEPT_ON_REDRAW = 240;

/** Edge flag of a tile whose image is drawn (native edgeFlags bit 6). */
const DRAW_TILE_FLAG = 64;

/** Offsets of the three tiles beside a tile that the plaza square test reads (native MapPlazaSquareFits). */
const PLAZA_SQUARE_DELTAS = Object.freeze([1, MAP_SIDE, MAP_SIDE + 1]);

/**
 * Returns the runtime id of the first image of a native sprite group, or 0 when no loaded library holds it.
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} group native sprite group number
 * @returns {number} runtime image id or 0
 */
function groupBase(context, group) {
  const base = groupRuntimeId(context, group);
  return base === null ? 0 : base;
}

/**
 * Turns one tile into rubble (native MapSetRubbleImage): a tile inside the map diamond takes the rubble group image of
 * its random low three bits, keeps the high half of its footprint byte, loses its canal water, gets the draw flag and
 * gains the rubble terrain bit. A tile outside the diamond is left alone.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, random: Uint8Array, canalWater?: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the image is 0
 * @param {number} x grid column of the tile
 * @param {number} y grid row of the tile
 * @returns {void}
 */
export function setRubbleImage(grids, context, x, y) {
  if (!inSurfaceDiamond(grids, x, y)) return;
  const index = y * MAP_SIDE + x;
  const base = groupBase(context, MAP_RUBBLE_GROUP);
  grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
  if (grids.canalWater) grids.canalWater[index] = 0;
  grids.images[index] = base === 0 ? 0 : base + (grids.random[index] & 7);
  grids.edges[index] |= DRAW_TILE_FLAG;
  grids.terrain[index] = (grids.terrain[index] | TERRAIN_RUBBLE) >>> 0;
}

/**
 * Rewrites the rubble tiles, the native MapRefreshRubble with MapSetRubbleImage: a rubble tile without canal,
 * elevation, ramp, building, garden or road takes the rubble group image of its random low three bits, keeps the high
 * half of its footprint byte and gets the draw flag. The native writes only the tile itself, and only when it lies in the diamond.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, random: Uint8Array, canalWater?: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the images are 0
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] grid corners of a region pass (native
 *   MapRefreshRubble over a rectangle, clamped to the map); the whole map when null
 * @returns {void}
 */
export function refreshRubbleImages(grids, context = null, rect = null) {
  forEachClippedRectTile(grids, rect, (index, x, y) => {
    const flags = grids.terrain[index];
    if ((flags & TERRAIN_RUBBLE) === 0) return;
    if ((flags & (TERRAIN_CANAL | TERRAIN_ELEVATION | TERRAIN_ACCESS_RAMP)) !== 0) return;
    if ((flags & (TERRAIN_BUILDING | TERRAIN_GARDEN | TERRAIN_ROAD)) !== 0) return;
    setRubbleImage(grids, context, x, y);
  });
}

/**
 * Tells whether the 2x2 square at a plaza tile can take one image (native MapPlazaSquareFits): the three tiles to the
 * east, south and south-east each score for a road and lose for a missing fixed-image flag, water, a building, a canal
 * or an image; the square fits when all three score fully.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array}} grids the city grids
 * @param {number} index grid index of the plaza tile
 * @returns {boolean} true when the square fits
 */
export function plazaSquareFits(grids, index) {
  let score = 0;
  for (const delta of PLAZA_SQUARE_DELTAS) {
    const at = index + delta;
    const flags = grids.terrain[at];
    if ((flags & TERRAIN_ROAD) !== 0) score++;
    if ((grids.footprints[at] & PROPERTY_FIXED_IMAGE) === 0) score--;
    if ((flags & TERRAIN_WATER) !== 0) score--;
    if ((flags & TERRAIN_BUILDING) !== 0) score--;
    if ((flags & TERRAIN_CANAL) !== 0) score--;
    if (grids.images[at] !== 0) score--;
  }
  return score === 3;
}

/**
 * Rewrites the plaza tiles of the map or of a rectangle, the native MapRefreshPavedRegion with the clear flag. First
 * every road tile with the fixed-image flag loses its image (a roadblock tile keeps it); then each bare plaza tile takes
 * a 2x2 square image when the square fits, else a single tile image chosen by the parity of its map-relative column and
 * row. A pass over a rectangle leaves the plaza tiles outside it as they are, so a square never forms across its edge.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, buildingIds: Uint16Array, random: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the images are 0
 * @param {number} orientation surface orientation (0, 2, 4 or 6), the corner flag of the squares
 * @param {Array<{buildingType: number}> | null} buildings building records by id, to spot a roadblock tile
 * @param {number} roadblockType the roadblock building type
 * @param {{context: object | null, lists?: Array<object>, state?: Object | null} | null} [surround] surround of the
 *   placed squares (surroundOf); null leaves the refresh around them out
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] grid corners of a region pass,
 *   clipped to the map; the whole map when null
 * @returns {void}
 */
export function refreshPavedImages(grids, context, orientation, buildings = null, roadblockType = -1, surround = null,
  rect = null) {
  const base = groupBase(context, PLAZA_TILES_GROUP);
  const bounds = surfaceBoundsOf(grids);
  const left = bounds.whole ? 0 : bounds.left;
  const top = bounds.whole ? 0 : bounds.top;
  forEachClippedRectTile(grids, rect, (index) => {
    if ((grids.terrain[index] & TERRAIN_ROAD) === 0 || (grids.footprints[index] & PROPERTY_FIXED_IMAGE) === 0) return;
    const id = grids.buildingIds[index];
    if (id !== 0 && buildings?.[id]?.buildingType === roadblockType) return;
    grids.images[index] = 0;
    grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
    grids.edges[index] |= DRAW_TILE_FLAG;
  });
  forEachClippedRectTile(grids, rect, (index, x, y) => {
    if ((grids.terrain[index] & TERRAIN_ROAD) === 0 || grids.images[index] !== 0) return;
    if ((grids.footprints[index] & PROPERTY_FIXED_IMAGE) === 0) return;
    const variation = grids.random[index] & 1;
    if (plazaSquareFits(grids, index)) {
      placeSurfaceSquare(grids, x, y, 2, 2, base === 0 ? 0 : base + 6 + variation, TERRAIN_ROAD, orientation, 0, surround);
      return;
    }
    const relativeX = x - left;
    const relativeY = y - top;
    let image = base;
    if ((relativeX & 1) !== 0 && (relativeY & 1) !== 0) image += 1;
    else if ((relativeX & 1) !== (relativeY & 1)) image += 2;
    grids.images[index] = base === 0 ? 0 : image;
    grids.edges[index] |= DRAW_TILE_FLAG;
  });
}

/**
 * Returns the facing of an entry or exit marker from the map edge it lies on (native MarkerFacing): the west edge 2,
 * the east edge 6, the north edge 0, the south edge 4, otherwise -1 (no marker).
 * @param {number} x map column of the entry or exit
 * @param {number} y map row of the entry or exit
 * @param {number} width map width in tiles
 * @param {number} height map height in tiles
 * @returns {number} facing, or -1
 */
export function markerFacing(x, y, width, height) {
  if (x === 0) return 2;
  if (x === width - 1) return 6;
  if (y === 0) return 0;
  return y === height - 1 ? 4 : -1;
}

/**
 * Places one entry or exit marker (native PlaceMarker): the first tile with no terrain flags at all, searched in the
 * square of radius 1 to 9 around the entry (the entry tile itself excluded), takes the rock flag and the marker image of
 * its facing and the surface orientation. When no radius finds a tile, the native keeps the scan coordinates that the
 * last search ended on, one past the last column and row, and writes there.
 * @param {object} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {{x: number, y: number}} point entry or exit in map coordinates
 * @param {number} imageOffset 0 for the entry, 4 for the exit
 * @param {number} orientation surface orientation (0, 2, 4 or 6)
 * @returns {{x: number, y: number, index: number} | null} the marker tile in map coordinates, or null without a marker
 */
function placeMarker(grids, context, point, imageOffset, orientation) {
  const bounds = surfaceBoundsOf(grids);
  const facing = markerFacing(point.x, point.y, bounds.width, bounds.height);
  if (facing < 0) return null;
  const excluded = bounds.origin + point.y * MAP_SIDE + point.x;
  let foundX = 0;
  let foundY = 0;
  for (let radius = 1; radius < 10; radius++) {
    const areaLeft = Math.max(0, point.x - radius);
    const areaTop = Math.max(0, point.y - radius);
    const areaRight = Math.min(bounds.width - 1, point.x + radius);
    const areaBottom = Math.min(bounds.height - 1, point.y + radius);
    let found = false;
    let y = areaTop;
    for (; y <= areaBottom && !found; y++) {
      let x = areaLeft;
      for (; x <= areaRight; x++) {
        const index = bounds.origin + y * MAP_SIDE + x;
        if (index !== excluded && grids.terrain[index] === 0) {
          found = true;
          foundX = x;
          foundY = y;
          break;
        }
      }
      if (found) break;
    }
    if (found) break;
    foundX = areaRight + 1;
    foundY = areaBottom + 1;
  }
  const index = bounds.origin + foundY * MAP_SIDE + foundX;
  grids.terrain[index] |= TERRAIN_ROCK;
  let direction = orientation + facing;
  if (direction > 7) direction -= 8;
  const base = groupBase(context, ENTRY_EXIT_FLAGS_GROUP);
  grids.images[index] = base === 0 ? 0 : base + imageOffset + (direction >> 1);
  return { x: foundX, y: foundY, index };
}

/**
 * Places the entry and exit marker flags, the native MapUpdateEntryExitFlags without the remove flag. The native pass
 * runs inside MapRefreshAllTiles after the tree and garden passes, only outside the map editor.
 * @param {object} grids the city grids with attached surface bounds
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {{entry: {x: number, y: number}, exit: {x: number, y: number}}} markers land entry and land exit of the scenario
 * @param {number} orientation surface orientation (0, 2, 4 or 6)
 * @returns {{entry: object | null, exit: object | null}} the marker tiles
 */
export function placeEntryExitFlags(grids, context, markers, orientation) {
  if (surfaceBoundsOf(grids).whole) return { entry: null, exit: null };
  const entry = placeMarker(grids, context, markers.entry, 0, orientation);
  const exit = placeMarker(grids, context, markers.exit, 4, orientation);
  return { entry, exit };
}
