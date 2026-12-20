/**
 * Empty-ground surface images of the web port: the native MapRefreshEmptyRegion pass of game/map/SurfaceTiles.c
 * (the sand and dust tiles without content), run by SurfaceRefreshAll (MapRefreshAllTiles) after the city view
 * turns and used for the ground of cleared land.
 *
 * A tile is eligible when it holds no content: no rock, tree, building, road, water, elevation, dune or marsh bit,
 * and it is neither groundwater, floodplain nor a monument site (those passes are not ported here). Eligible tiles
 * take an image of the empty-ground group chosen by footprint bit 32: group 504 when set, 507 when clear.
 * Pass one gives a tile a single image when its random byte has no high bits. Pass two places a 4x4, 3x3 or 2x2
 * block, or a single image, on the tiles that pass one left empty.
 *
 * Also ported: the rock and dune passes (refreshRockImages, refreshDuneImages), which run around this one in the
 * native order of MapRefreshAllTiles.
 *
 * Not ported: the floodplain edge redraw, meadow, marshland, water edge, tree, garden and road passes of
 * SurfaceRefreshAll, the building parts of the royal tomb rock rule, and the flood tile check (the grids carry no flood records).
 */
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { groupRuntimeId } from "./buildingImages.js";

/** Native sprite group of empty ground whose footprint bit 32 is clear (native image group 507). */
export const EMPTY_GROUND_GROUP = 507;

/** Native sprite group of empty ground whose footprint bit 32 is set (native image group 504). */
export const EMPTY_GROUND_GROUP_FLAGGED = 504;

/** Footprint bit that selects the flagged empty-ground group (native propertyFlags bit 5). */
const FOOTPRINT_GROUP_BIT = 32;

/** Footprint bits kept when an empty tile is republished (native propertyFlags mask 224). */
const FOOTPRINT_KEPT_BITS = 224;

/** Edge flag of a tile whose image is drawn (native edgeFlags bit 6). */
const DRAW_TILE_FLAG = 64;

/** Terrain bits that empty ground ignores: groundwater, floodplain, meadow, well access, irrigation, monument site. */
const TERRAIN_GROUNDWATER = 128;
const TERRAIN_MEADOW = 2048;
const TERRAIN_WELL_ACCESS = 8192;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_IRRIGATED = 16777216;
const TERRAIN_MONUMENT_SITE = 268435456;

/** Terrain bits that keep a tile content, the native TerrainMaskNotClear: every bit except the ignored ones. */
const TERRAIN_NOT_CLEAR = (~(TERRAIN_GROUNDWATER | TERRAIN_MEADOW | TERRAIN_WELL_ACCESS | TERRAIN_FLOODPLAIN |
  TERRAIN_IRRIGATED | TERRAIN_MONUMENT_SITE)) >>> 0;

/** Bits that exclude a tile from the empty-ground pass: content, groundwater, floodplain and monument site. */
const TERRAIN_EXCLUDED = (TERRAIN_NOT_CLEAR | TERRAIN_GROUNDWATER | TERRAIN_FLOODPLAIN | TERRAIN_MONUMENT_SITE) >>> 0;

/** Low terrain bits, the native full low-word mask of the rectangle fit, plus floodplain and monument site. */
const TERRAIN_FIT_LOW = 65535;

/** Bits a rectangle fit keeps after the floodplain allowance (the native allowance mask): everything but the ignored bits. */
const TERRAIN_FIT_ALLOWED = (~(TERRAIN_GROUNDWATER | TERRAIN_MEADOW | TERRAIN_WELL_ACCESS | TERRAIN_FLOODPLAIN |
  TERRAIN_IRRIGATED)) >>> 0;

/** Terrain bits kept when an empty tile is placed (native TerrainMaskKeptOnClear). */
const TERRAIN_KEPT_ON_CLEAR = 512 | 1024 | 128 | 2048 | 8192 | 65536 | 262144 | 16777216 | 33554432;

/** Image offsets of the block sizes of pass two (native 42 for 4x4, 24 + 9 steps for 3x3, 8 + 4 steps for 2x2). */
const BLOCK_FOUR_IMAGE = 42;
const BLOCK_THREE_BASE = 24;
const BLOCK_THREE_STEP = 9;
const BLOCK_TWO_BASE = 8;
const BLOCK_TWO_STEP = 4;

/**
 * Returns the empty-ground group for a tile, from its footprint byte.
 * @param {Uint8Array} footprints footprint grid
 * @param {number} index grid index of the tile
 * @returns {number} native sprite group number
 */
function emptyGroup(footprints, index) {
  return (footprints[index] & FOOTPRINT_GROUP_BIT) !== 0 ? EMPTY_GROUND_GROUP_FLAGGED : EMPTY_GROUND_GROUP;
}

/**
 * Runtime image id of the first image of a sprite group, or 0 when no loaded library holds it.
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} group native sprite group number
 * @returns {number} runtime image id or 0
 */
function groupBase(context, group) {
  return groupRuntimeId(context, group) ?? 0;
}

/**
 * Returns the image of one empty tile as the single-tile choice of pass one: the group image picked by the
 * tile's random byte (its low three bits). Used for clear land, where the block pass is not run.
 * @param {{terrain: Uint32Array, footprints: Uint8Array, random: Uint8Array}} grids the city grids
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {object | null} context game context with imageTags and runtimeImages; without it the result is 0
 * @returns {number} runtime image id, or 0 when the group is not loaded
 */
export function emptyGroundImage(grids, x, y, context = null) {
  const index = gridIndex(x, y);
  const base = groupBase(context, emptyGroup(grids.footprints, index));
  return base === 0 ? 0 : base + ((grids.random?.[index] ?? 0) & 7);
}

/**
 * Tests whether a size x size block from (x, y) is empty and fits, the native MapEmptyRectangleFits with the
 * full low-bit mask and the floodplain allowance. Blocks stay at least three tiles inside the map.
 * @param {{terrain: Uint32Array}} grids the city grids
 * @param {Uint32Array} ids image ids of the pass (0 for an unplaced tile)
 * @param {number} x left column
 * @param {number} y top row
 * @param {number} size block side in tiles
 * @returns {boolean} whether the block can take one image
 */
function rectangleFits(grids, ids, x, y, size) {
  const limit = MAP_SIDE - 3;
  if (x < 3 || y < 3 || x + size - 1 >= limit || y + size - 1 >= limit) return false;
  let seenFlood = false;
  let seenDry = false;
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = gridIndex(x + col, y + row);
      let flags = (grids.terrain[index] & (TERRAIN_FIT_LOW | TERRAIN_FLOODPLAIN | TERRAIN_MONUMENT_SITE)) >>> 0;
      if ((flags & TERRAIN_FLOODPLAIN) !== 0) {
        if (seenDry) return false;
        seenFlood = true;
      } else {
        if (seenFlood) return false;
        seenDry = true;
      }
      flags = (flags & TERRAIN_FIT_ALLOWED) >>> 0;
      if (flags !== 0 || ids[index] !== 0) return false;
    }
  }
  return true;
}

/**
 * Rewrites the images of every empty tile of the city, the native MapRefreshEmptyRegion over the whole map.
 * Tiles with content keep their images. Each rewritten tile gets its image from the empty-ground group, and the
 * footprint bits below 32 and the building id are cleared as MapPlaceRegionImages does. Blocks of pass two write
 * the image of the block's top-left tile plus the frame of each tile in row-major order.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, buildingIds: Uint16Array, random: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it every image is 0
 * @returns {void}
 */
export function refreshEmptyGround(grids, context = null) {
  const total = MAP_SIDE * MAP_SIDE;
  const ids = new Uint32Array(total);
  const eligible = new Uint8Array(total);
  const done = new Uint8Array(total);
  for (let index = 0; index < total; index++) {
    if ((grids.terrain[index] & TERRAIN_EXCLUDED) !== 0) ids[index] = grids.images[index];
    else eligible[index] = 1;
  }
  for (let index = 0; index < total; index++) {
    if (eligible[index] === 0 || (grids.random[index] & 240) !== 0) continue;
    const base = groupBase(context, emptyGroup(grids.footprints, index));
    ids[index] = base === 0 ? 0 : base + (grids.random[index] & 7);
    done[index] = 1;
  }
  for (let y = 0; y < MAP_SIDE; y++) {
    for (let x = 0; x < MAP_SIDE; x++) {
      const index = gridIndex(x, y);
      if (eligible[index] === 0 || done[index] === 1) continue;
      const group = emptyGroup(grids.footprints, index);
      const base = groupBase(context, group);
      const random = grids.random[index];
      let size = 1;
      let image = random & 7;
      if (rectangleFits(grids, ids, x, y, 4)) {
        size = 4;
        image = BLOCK_FOUR_IMAGE;
      } else if (rectangleFits(grids, ids, x, y, 3)) {
        size = 3;
        image = BLOCK_THREE_BASE + (random & 1) * BLOCK_THREE_STEP;
      } else if (rectangleFits(grids, ids, x, y, 2)) {
        size = 2;
        image = BLOCK_TWO_BASE + (random & 3) * BLOCK_TWO_STEP;
      }
      let frame = 0;
      for (let row = 0; row < size; row++) {
        for (let col = 0; col < size; col++) {
          const tile = gridIndex(x + col, y + row);
          ids[tile] = base === 0 ? 0 : base + image + frame;
          done[tile] = 1;
          frame++;
        }
      }
    }
  }
  for (let index = 0; index < total; index++) {
    if (done[index] === 0) continue;
    grids.images[index] = ids[index];
    grids.terrain[index] = (grids.terrain[index] & TERRAIN_KEPT_ON_CLEAR) >>> 0;
    grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
    grids.edges[index] |= DRAW_TILE_FLAG;
    grids.buildingIds[index] = 0;
  }
}

/** Native sprite group of rock tiles (ImageGroupRock). */
export const ROCK_GROUP = 505;

/** Native sprite group of ore rock tiles (ImageGroupOreRock). */
export const ORE_ROCK_GROUP = 539;

/** Native sprite group of monument rock tiles (ImageGroupMonumentRock). */
export const MONUMENT_ROCK_GROUP = 743;

/** Native sprite group of dune tiles (ImageGroupDune). */
export const DUNE_GROUP = 510;

/** Terrain flag bits of the surface passes (native TerrainFlagRock, OreRock, MonumentRock, Dune, Elevation, AccessRamp, OutsideMap). */
const TERRAIN_ROCK = 2;
const TERRAIN_ORE_ROCK = 1048576;
const TERRAIN_MONUMENT_ROCK = 536870912;
const TERRAIN_DUNE = 33554432;
const TERRAIN_ELEVATION = 512;
const TERRAIN_ACCESS_RAMP = 1024;
const TERRAIN_OUTSIDE_MAP = 524288;

/** Terrain masks of the surface passes (native TerrainMaskOreRock and TerrainMaskMonumentRock). */
const TERRAIN_ORE_ROCK_MASK = TERRAIN_ROCK | TERRAIN_ORE_ROCK;
const TERRAIN_MONUMENT_ROCK_MASK = TERRAIN_ROCK | TERRAIN_MONUMENT_ROCK;
const TERRAIN_ELEVATED = TERRAIN_ELEVATION | TERRAIN_ACCESS_RAMP;

/** Property bit that fixes a tile's image (native propertyFlags bit 7) and the mask that keeps the low nibble on redraw. */
const PROPERTY_FIXED_IMAGE = 128;
const PROPERTY_KEPT_ON_REDRAW = 240;

/** Neighbour offsets in native order: north-west, north, north-east, east, south-east, south, south-west, west. */
const NEIGHBOUR_DELTAS = [-228, -227, 1, 229, 228, 227, -1, -229];

/** Royal tomb rock image offsets by row and half-turn (native royalTombRockOffsets). */
const ROYAL_TOMB_ROCK_OFFSETS = [
  [12, 15, 18, 21], [15, 18, 21, 12], [18, 21, 12, 15], [21, 12, 15, 18],
  [24, 30, 36, 42], [30, 36, 42, 24], [36, 42, 24, 30], [42, 24, 30, 36],
  [0, 3, 6, 9], [3, 6, 9, 0], [6, 9, 0, 3], [9, 0, 3, 6],
  [72, 75, 72, 75], [75, 72, 75, 72],
];

/**
 * Runtime image id of a sprite group member, or 0 when the group is not loaded.
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} group native sprite group number
 * @param {number} offset image offset inside the group
 * @returns {number} runtime image id or 0
 */
function groupImage(context, group, offset) {
  const base = groupBase(context, group);
  return base === 0 ? 0 : base + offset;
}

/**
 * Tests whether a width x height block from (x, y) has exactly the given terrain flags and no image, the native
 * SurfaceRectangleFits (MapTerrainRectangleFits with image one). Tiles outside the map carry the outside flag.
 * @param {{terrain: Uint32Array, images: Uint32Array | Uint8Array}} grids the city grids
 * @param {number} x left column
 * @param {number} y top row
 * @param {number} width block width in tiles
 * @param {number} height block height in tiles
 * @param {number} flags the exact terrain flags the block must hold after the not-clear mask
 * @returns {boolean} whether the block fits
 */
function surfaceRectangleFits(grids, x, y, width, height, flags) {
  if (x < 0 || y < 0 || x + width - 1 >= MAP_SIDE || y + height - 1 >= MAP_SIDE) return false;
  for (let row = 0; row < height; row++) {
    for (let col = 0; col < width; col++) {
      const index = gridIndex(x + col, y + row);
      if (((grids.terrain[index] & TERRAIN_NOT_CLEAR) >>> 0) !== flags) return false;
      if (grids.images[index] !== 0) return false;
    }
  }
  return true;
}

/**
 * Places one image over a width x height block, the native MapPlaceSurfaceSquare without its empty-ground
 * refresh of the surrounding tiles (that refresh only redraws floodplain on groundwater tiles, not ported).
 * Every tile takes the same image, the flags of the block, the footprint size code and the edge metadata of its
 * position; the corner tile of the orientation gets the draw flag.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, buildingIds: Uint16Array}} grids the city grids
 * @param {number} x left column
 * @param {number} y top row
 * @param {number} width block width in tiles
 * @param {number} height block height in tiles
 * @param {number} image runtime image id of the block
 * @param {number} flags terrain flags written over the kept bits
 * @param {number} orientation surface orientation (0, 2, 4 or 6)
 * @returns {void}
 */
function placeSurfaceSquare(grids, x, y, width, height, image, flags, orientation) {
  let cornerX = 0;
  let cornerY = 0;
  if (orientation === 0) cornerY = height - 1;
  else if (orientation === 4) cornerX = width - 1;
  else if (orientation !== 2) {
    cornerX = width - 1;
    cornerY = height - 1;
  }
  for (let row = 0; row < height; row++) {
    for (let col = 0; col < width; col++) {
      const index = gridIndex(x + col, y + row);
      grids.terrain[index] = ((grids.terrain[index] & TERRAIN_KEPT_ON_CLEAR) | flags) >>> 0;
      grids.buildingIds[index] = 0;
      grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
      if (width >= 2 && width <= 6) grids.footprints[index] |= width - 1;
      grids.images[index] = image;
      grids.edges[index] = row * 8 + col;
      if (col === cornerX && row === cornerY) grids.edges[index] |= DRAW_TILE_FLAG;
    }
  }
}

/**
 * Clears the images of the tiles of one surface kind that are redrawn by a pass (native first loop of the rock and
 * dune passes): tiles without a fixed image and without elevation lose their image and keep the low property nibble.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array}} grids the city grids
 * @param {number} flag terrain flag that selects the tiles
 * @returns {void}
 */
function clearSurfaceKind(grids, flag) {
  for (let index = 0; index < MAP_SIDE * MAP_SIDE; index++) {
    if ((grids.terrain[index] & flag) === 0) continue;
    if ((grids.footprints[index] & PROPERTY_FIXED_IMAGE) !== 0 || (grids.terrain[index] & TERRAIN_ELEVATED) !== 0) continue;
    grids.images[index] = 0;
    grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
    grids.edges[index] |= DRAW_TILE_FLAG;
  }
}

/**
 * Returns the royal tomb rock variant of a monument rock tile from its rock neighbours (native
 * MapRoyalTombRockVariant). Neighbours off the map do not count. The building neighbours of the tomb and abu
 * simbel rules are not ported (the building records carry no monument stage), so those rules do not apply here.
 * @param {{terrain: Uint32Array, random: Uint8Array}} grids the city grids
 * @param {number} index grid index of the tile
 * @param {number} orientation surface orientation (0, 2, 4 or 6)
 * @returns {number} image offset inside the monument rock group, or -1 when no rule matches
 */
function monumentRockVariant(grids, index, orientation) {
  const s = NEIGHBOUR_DELTAS.map((delta) => {
    const terrain = grids.terrain[index + delta];
    return (terrain & TERRAIN_MONUMENT_ROCK_MASK) === TERRAIN_MONUMENT_ROCK_MASK && (terrain & TERRAIN_OUTSIDE_MAP) === 0 ? 1 : 0;
  });
  const count = s.reduce((sum, value) => sum + value, 0);
  const half = Math.floor(orientation / 2);
  const variant = (row, modulus) => ROYAL_TOMB_ROCK_OFFSETS[row][half] + (grids.random[index] % modulus);
  if (count === 8) return (grids.random[index] % 24) + 48;
  if (count === 7) {
    if (!s[1]) return variant(0, 3);
    if (!s[7]) return variant(1, 3);
    if (!s[5]) return variant(2, 3);
    if (!s[3]) return variant(3, 3);
  } else if (count === 6) {
    if (!s[7] && !s[3]) return variant(12, 3);
    if (!s[1] && !s[5]) return variant(13, 3);
  }
  if (s[6] && s[7] && s[0] && s[1] && s[2] && count <= 7) return variant(4, 6);
  if (s[4] && s[5] && s[6] && s[7] && s[0] && count <= 7) return variant(5, 6);
  if (s[2] && s[3] && s[4] && s[5] && s[6] && count <= 7) return variant(6, 6);
  if (s[0] && s[1] && s[2] && s[3] && s[4] && count <= 7) return variant(7, 6);
  if (s[0] && s[1] && s[2]) return variant(8, 3);
  if (s[6] && s[7] && s[0]) return variant(9, 3);
  if (s[4] && s[5] && s[6]) return variant(10, 3);
  if (s[2] && s[3] && s[4]) return variant(11, 3);
  return -1;
}

/**
 * Rewrites the images of the rock tiles, the native MapRefreshRocks. Rock tiles without a fixed image and without
 * elevation are cleared, then each rock tile without an image takes an ore, monument or plain rock image: a 3x3 or
 * 2x2 block where the tiles around it are free, else a single image. Monument rock takes its royal tomb variant.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, buildingIds: Uint16Array, random: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the images are 0
 * @param {number} orientation surface orientation (0, 2, 4 or 6)
 * @returns {void}
 */
export function refreshRockImages(grids, context = null, orientation = 0) {
  clearSurfaceKind(grids, TERRAIN_ROCK);
  for (let y = 0; y < MAP_SIDE; y++) {
    for (let x = 0; x < MAP_SIDE; x++) {
      const index = gridIndex(x, y);
      const terrain = grids.terrain[index];
      if ((terrain & TERRAIN_ROCK) === 0 || (grids.footprints[index] & PROPERTY_FIXED_IMAGE) !== 0) continue;
      if ((terrain & TERRAIN_ELEVATED) !== 0 || grids.images[index] !== 0) continue;
      const random = grids.random[index];
      let mask = TERRAIN_ROCK;
      let group = ROCK_GROUP;
      if ((terrain & TERRAIN_ORE_ROCK_MASK) === TERRAIN_ORE_ROCK_MASK) {
        mask = TERRAIN_ORE_ROCK_MASK;
        group = ORE_ROCK_GROUP;
      } else if ((terrain & TERRAIN_MONUMENT_ROCK_MASK) === TERRAIN_MONUMENT_ROCK_MASK) {
        const variant = monumentRockVariant(grids, index, orientation);
        grids.images[index] = variant === -1 ? groupImage(context, ROCK_GROUP, random & 7)
          : groupImage(context, MONUMENT_ROCK_GROUP, variant);
        continue;
      }
      if (surfaceRectangleFits(grids, x, y, 3, 3, mask)) {
        placeSurfaceSquare(grids, x, y, 3, 3, groupImage(context, group, (random & 1) + 12), mask, orientation);
      } else if (surfaceRectangleFits(grids, x, y, 2, 2, mask)) {
        placeSurfaceSquare(grids, x, y, 2, 2, groupImage(context, group, (random & 3) + 8), mask, orientation);
      } else {
        grids.images[index] = groupImage(context, group, random & 7);
      }
    }
  }
}

/**
 * Rewrites the images of the dune tiles, the native MapRefreshDunes. Dune tiles without a fixed image and without
 * elevation are cleared, then each dune tile without an image takes a 3x3 or 2x2 block where the tiles around it
 * are free, else a single image. The native neighbour elevation query has no effect on the images and is omitted.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, buildingIds: Uint16Array, random: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the images are 0
 * @param {number} orientation surface orientation (0, 2, 4 or 6)
 * @returns {void}
 */
export function refreshDuneImages(grids, context = null, orientation = 0) {
  clearSurfaceKind(grids, TERRAIN_DUNE);
  for (let y = 0; y < MAP_SIDE; y++) {
    for (let x = 0; x < MAP_SIDE; x++) {
      const index = gridIndex(x, y);
      const terrain = grids.terrain[index];
      if ((terrain & TERRAIN_DUNE) === 0 || (grids.footprints[index] & PROPERTY_FIXED_IMAGE) !== 0) continue;
      if ((terrain & TERRAIN_ELEVATED) !== 0 || grids.images[index] !== 0) continue;
      const random = grids.random[index];
      if (surfaceRectangleFits(grids, x, y, 3, 3, TERRAIN_DUNE)) {
        placeSurfaceSquare(grids, x, y, 3, 3, groupImage(context, DUNE_GROUP, (random & 1) + 12), TERRAIN_DUNE, orientation);
      } else if (surfaceRectangleFits(grids, x, y, 2, 2, TERRAIN_DUNE)) {
        placeSurfaceSquare(grids, x, y, 2, 2, groupImage(context, DUNE_GROUP, (random & 3) + 8), TERRAIN_DUNE, orientation);
      } else {
        grids.images[index] = groupImage(context, DUNE_GROUP, random & 7);
      }
    }
  }
}
