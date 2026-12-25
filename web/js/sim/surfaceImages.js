/**
 * Empty-ground surface images of the web port: the native MapRefreshEmptyRegion pass of game/map/SurfaceTiles.c
 * (the sand and dust tiles without content), run by SurfaceRefreshAll (MapRefreshAllTiles) after the city view
 * turns and used for the ground of cleared land.
 *
 * The pass first clears the image of every tile without content (no rock, tree, building, road, water, elevation, dune
 * or marsh bit) that is neither groundwater nor floodplain; a groundwater tile without content takes the groundwater
 * image (native RedrawFloodplain) and a floodplain tile keeps the image that floodplainImages.js gave it. Then every tile
 * without content whose image is 0 takes an image of the empty-ground group chosen by footprint bit 32: group 504 when
 * set, 507 when clear. Phase one gives a tile a single image when its random byte has no high bits. Phase two places a
 * 4x4, 3x3 or 2x2 block, or a single image, on the tiles that phase one left empty.
 *
 * Also ported: the rock, meadow and dune passes (refreshRockImages, refreshMeadowImages, refreshDuneImages), which run
 * around this one in the native order of MapRefreshAllTiles.
 *
 * Also ported: the tree pass (refreshTreeImages) and the garden pass (refreshGardenImages), which run before the
 * empty ground in the native order.
 *
 * The floodplain pass is in floodplainImages.js. Also ported: the marsh pass (refreshMarshImages), the water shore pass
 * (refreshWaterShoreImages) and the fault and elevation pass (refreshFaultImages), which use the neighbour tables of
 * imageContextMatch.js. The marsh and water passes take the blood and sweep variants of the river of blood from an
 * optional sweep argument ({countdown, start}, mapSweep.js). The deep-water update of MapRefreshWater (its flags
 * argument) is deepWater.js, which the map sweep calls first (rotationImages.js), and the road pass of SurfaceRefreshAll is
 * refreshRoadImages (rotationImages.js).
 */
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { groupRuntimeId, roadCrossingOffset } from "./buildingImages.js";
import { FLOODPLAIN_EDGE_BLOOD_GROUP, FLOODPLAIN_EDGE_GROUP, floodTileLookup } from "./floodplainImages.js";
import { blockLeftColumn, sweepHasPassed, sweepMatchesColumn } from "./mapSweep.js";
import {
  NEIGHBOUR_DELTAS, adjacentTerrainAny, countAdjacentFlags, createMatchRecords, createSelection, invertAdjacentFlags,
  matchRecords, resetMatchRecords, wrapSlot,
} from "./imageContextMatch.js";
import { FAULT_RECORDS, FLOODPLAIN_EDGE_RECORDS, WATER_RECORDS } from "./surfaceMatchTables.js";
import { gridSizeReachesOutside } from "./mapGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { effectiveTileStage } from "./pyramidTileStage.js";
import { refreshComplexTempleSegment, setConstructionTileImage } from "./pyramidImages.js";
import {
  forEachAroundCentre, forEachClippedRectTile, forEachDiamondTile, forEachRectTile, inSurfaceDiamond, neighbourhoodMask,
  surfaceBoundsOf,
} from "./surfaceBounds.js";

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

/** Random byte bits of the empty-ground pass: a tile with a high bit waits for the block phase, the low bits pick a single image. */
const RANDOM_BLOCK_BITS = 240;
const RANDOM_SINGLE_IMAGE_BITS = 7;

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
export function groupBase(context, group) {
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
 * @param {{terrain: Uint32Array, images: Uint32Array | Uint8Array}} grids the city grids; every tile of the block must
 *   hold image 0 (the native required image)
 * @param {number} x left column
 * @param {number} y top row
 * @param {number} size block side in tiles
 * @param {Map<number, {isFloodplain: boolean}>} [floods] flood tile by grid index (a non-floodplain flood tile blocks)
 * @returns {boolean} whether the block can take one image
 */
function rectangleFits(grids, x, y, size, floods = undefined) {
  // Native MapEmptyRectangleFits: the block stays three tiles inside the map rectangle (map-relative coordinates), clear of
  // the diamond edge, off the non-floodplain flood tiles and off the tiles that hold a walker.
  const bounds = surfaceBoundsOf(grids);
  const left = bounds.whole ? 0 : bounds.left;
  const top = bounds.whole ? 0 : bounds.top;
  const width = bounds.whole ? MAP_SIDE : bounds.width;
  const height = bounds.whole ? MAP_SIDE : bounds.height;
  if (x - left < 3 || y - top < 3 || x - left + size - 1 >= width - 3 || y - top + size - 1 >= height - 3) return false;
  const walkers = grids.walkerIds ?? grids.loadWalkerIds ?? null;
  let seenFlood = false;
  let seenDry = false;
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = gridIndex(x + col, y + row);
      if (bounds.geometry !== null && gridSizeReachesOutside(bounds.geometry, x + col, y + row, 3)) return false;
      const flood = floods?.get(index);
      if (flood !== undefined && !flood.isFloodplain) return false;
      if (walkers !== null && walkers[index] !== 0) return false;
      let flags = (grids.terrain[index] & (TERRAIN_FIT_LOW | TERRAIN_FLOODPLAIN | TERRAIN_MONUMENT_SITE)) >>> 0;
      if ((flags & TERRAIN_FLOODPLAIN) !== 0) {
        if (seenDry) return false;
        seenFlood = true;
      } else {
        if (seenFlood) return false;
        seenDry = true;
      }
      flags = (flags & TERRAIN_FIT_ALLOWED) >>> 0;
      if (flags !== 0 || grids.images[index] !== 0) return false;
    }
  }
  return true;
}

/** Terrain bits of a tile of any rock kind (native TerrainMaskAnyRock: rock, ore, second ore and monument rock). */
const TERRAIN_ANY_ROCK = 2 + 1048576 + 2097152 + 536870912;

/** Native sprite groups of the groundwater images (RedrawFloodplain in game/map/SurfaceTiles.c). */
const GROUNDWATER_LOW_GROUP = 543;
const GROUNDWATER_EDGE_GROUP = 549;
const GROUNDWATER_PLAIN_GROUP = 550;
const GROUNDWATER_SHORE_GROUP = 553;
const GROUNDWATER_FULL_GROUP = 561;

/** Records of the floodplain edge table for the groundwater tiles beside floodplain (native floodplainEdges). */
const GROUNDWATER_EDGE_MATCH = createMatchRecords(FLOODPLAIN_EDGE_RECORDS);

/** Terrain bits that keep a neighbour from a groundwater image (native TerrainMaskNotClearOrFloodplain). */
const TERRAIN_NOT_CLEAR_OR_FLOOD = (TERRAIN_NOT_CLEAR | TERRAIN_FLOODPLAIN) >>> 0;

/**
 * Tells whether a tile is blocked for the groundwater image of a neighbour (native NeighborsBlocked): one of its eight
 * neighbours holds content or floodplain.
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {number} index grid index of the tile
 * @returns {boolean} true when a neighbour is blocked
 */
function neighboursBlocked(terrain, index) {
  for (let i = 0; i < NEIGHBOUR_DELTAS.length; i++) {
    if ((terrain[index + NEIGHBOUR_DELTAS[i]] & TERRAIN_NOT_CLEAR_OR_FLOOD) !== 0) return true;
  }
  return false;
}

/**
 * Chooses the image of a groundwater tile without content (native RedrawFloodplain): a tile beside floodplain takes the
 * floodplain edge table, otherwise the variant from the fertility, the random byte and the view orientation picks the
 * groundwater group. The blocked neighbours of a monument site tile do not count. A road on the tile turns its variant
 * into the crossing variant.
 * @param {{terrain: Uint32Array, fertility: Uint8Array, random: Uint8Array}} grids the city grids
 * @param {number} index grid index of the tile
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} orientation surface orientation (Orientation value)
 * @param {{adjacent: Uint8Array, selection: object}} scratch adjacency array and selection, reused between tiles
 * @returns {number} runtime image id, or 0 when the group is not loaded
 */
function redrawFloodplainImage(grids, index, context, orientation, scratch) {
  const { adjacent, selection } = scratch;
  const terrain = grids.terrain;
  adjacentTerrainAny(adjacent, terrain, index, TERRAIN_FLOODPLAIN);
  let group;
  let variant;
  if (countAdjacentFlags(adjacent) !== 0) {
    matchRecords(adjacent, orientation, GROUNDWATER_EDGE_MATCH, -1, false, selection);
    group = FLOODPLAIN_EDGE_GROUP;
    variant = selection.orientationOffset + 48;
  } else {
    const fertility = grids.fertility?.[index] ?? 0;
    variant = fertility > 100 ? fertility : Math.trunc(fertility / 8);
    if (fertility > 100) {
      variant = (variant & 8) !== 0 ? ((variant - (orientation >> 1)) & 3) + (variant & 8) : (variant - orientation) & 7;
      variant |= 128;
    }
    const random = grids.random[index];
    if (variant < 11) {
      group = GROUNDWATER_LOW_GROUP;
      variant += (random % 3) * 12;
    } else if (variant >= 128) {
      group = GROUNDWATER_FULL_GROUP;
      variant &= 127;
    } else if ((terrain[index] & TERRAIN_MONUMENT_SITE) === 0 && neighboursBlocked(terrain, index)) {
      group = GROUNDWATER_EDGE_GROUP;
      variant = random % 12;
    } else {
      group = GROUNDWATER_PLAIN_GROUP;
      variant = random % 12;
      for (let i = 0; i < NEIGHBOUR_DELTAS.length; i++) {
        const at = index + NEIGHBOUR_DELTAS[i];
        const fertilityN = Math.min(grids.fertility?.[at] ?? 0, 100);
        if (Math.trunc(fertilityN / 8) !== 11) {
          group = GROUNDWATER_SHORE_GROUP;
          break;
        }
        const flags = terrain[at];
        if ((flags & (TERRAIN_TREE | TERRAIN_MEADOW | TERRAIN_FLOODPLAIN)) !== 0
          || ((flags & TERRAIN_MONUMENT_SITE) === 0 && neighboursBlocked(terrain, at))) {
          group = GROUNDWATER_SHORE_GROUP;
          break;
        }
      }
    }
  }
  if ((terrain[index] & TERRAIN_ROAD) !== 0) variant = roadCrossingOffset(variant);
  const base = groupBase(context, group);
  return base === 0 ? 0 : base + variant;
}

/**
 * Returns the groundwater image of a tile, or null when the native pass leaves the tile alone: a tile with content,
 * floodplain, a rock, a tree, meadow or dune is skipped, and so is a tile of a flood object that holds a building.
 * A monument site tile is tested with its building and site bits removed (flags), as the native pass does after
 * RetainBuilding let it through; called with the raw terrain, a site tile is skipped.
 * @param {{terrain: Uint32Array, fertility: Uint8Array, random: Uint8Array}} grids the city grids
 * @param {number} index grid index of the tile
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} orientation surface orientation (Orientation value)
 * @param {Map<number, {isFloodplain: boolean}>} floods flood tile records by grid index
 * @param {{adjacent: Uint8Array, selection: object}} scratch reused adjacency array and selection
 * @param {number} [flags] terrain flags to test, default the tile's own
 * @returns {number | null} runtime image id, or null when the tile keeps its image
 */
function groundwaterImage(grids, index, context, orientation, floods, scratch, flags = grids.terrain[index]) {
  if ((flags & TERRAIN_MONUMENT_SITE) !== 0) return null;
  const flood = floods.get(index);
  if (flood !== undefined && !flood.isFloodplain) {
    if ((flags & TERRAIN_BUILDING) !== 0) return null;
  } else if ((flags & TERRAIN_NOT_CLEAR_OR_FLOOD) !== 0) {
    return null;
  }
  if ((flags & (TERRAIN_ANY_ROCK | TERRAIN_TREE | TERRAIN_MEADOW | TERRAIN_FLOODPLAIN | TERRAIN_DUNE)) !== 0) return null;
  return redrawFloodplainImage(grids, index, context, orientation, scratch);
}

/**
 * Rewrites the images of the empty tiles of the city, the native MapRefreshEmptyRegion over the map rectangle or over the
 * exact rectangle of a region pass.
 * The first loop walks the rectangle. A monument site tile that keeps its picture (retainMonumentTile) is left alone, and
 * so is a tile with content or floodplain; a tile of a flood object that is under water counts as clear unless it holds a
 * building. A groundwater tile without rock, tree, meadow, floodplain or dune takes its groundwater image (native
 * RedrawFloodplain); any other tile loses its image and its low footprint bits.
 * Two placement phases follow unless preserveClear is set: every tile without content whose image is 0 takes an image of
 * the empty-ground group. Phase one gives a single image to the tiles whose random byte has no high bits, phase two places
 * a 4x4, 3x3 or 2x2 block, or a single image, on the others; a block writes the image of its top-left tile plus the frame
 * of each tile in row-major order. Groundwater and floodplain are no content here, so such a tile takes an empty-ground
 * image too when its image is 0: a floodplain tile past the diamond edge that no floodplain pass reaches. Each placed tile
 * loses its footprint bits below 32 and its building id, as the native MapPlaceRegionImages does; a monument site tile
 * keeps its building id and its building and site bits.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, buildingIds: Uint16Array, random: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it every image is 0
 * @param {number} [orientation] surface orientation (Orientation value), default 0
 * @param {Array<{tiles: Array<{gridOffset: number, isFloodplain: boolean}>}> | undefined} [lists] flood lists (state.flood.lists)
 * @param {Object | null} [state] city state (buildings, pyramidStyle, gridStart); with it the monument site tiles go through
 *   the native RetainBuilding test (retainMonumentTile) and the queued pyramids get their complex temple refresh, without
 *   it every site tile keeps its picture
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] exact grid corners of a region pass
 *   (native MapRefreshEmptyRegion with exactRectangle); without it the whole map rectangle
 * @param {boolean} [preserveClear] native preserveClear: only the groundwater tiles are drawn again and the clear tiles keep
 *   their images (the outer pass of a demolition)
 * @returns {void}
 */
export function refreshEmptyGround(grids, context = null, orientation = 0, lists = undefined, state = null, rect = null,
  preserveClear = false) {
  const view = state === null || state.grids === grids ? state : { ...state, grids };
  const queue = [];
  const floods = floodTileByIndex(lists);
  const scratch = { adjacent: new Uint8Array(NEIGHBOUR_DELTAS.length), selection: createSelection() };
  forEachClippedRectTile(grids, rect, (index) => {
    let flags = grids.terrain[index];
    if ((flags & TERRAIN_MONUMENT_SITE) !== 0) {
      if (view === null) return;
      flags = (flags & ~(TERRAIN_BUILDING | TERRAIN_MONUMENT_SITE)) >>> 0;
      if (retainMonumentTile(view, index, context, queue)) return;
    }
    const flood = floods.get(index);
    if (flood !== undefined && !flood.isFloodplain) {
      if ((flags & TERRAIN_BUILDING) !== 0) return;
    } else if ((flags & TERRAIN_NOT_CLEAR_OR_FLOOD) !== 0) {
      return;
    }
    if ((flags & TERRAIN_GROUNDWATER) !== 0) {
      if ((flags & (TERRAIN_ANY_ROCK | TERRAIN_TREE | TERRAIN_MEADOW | TERRAIN_FLOODPLAIN | TERRAIN_DUNE)) === 0) {
        grids.images[index] = redrawFloodplainImage(grids, index, context, orientation, scratch);
      }
    } else if (!preserveClear) {
      grids.images[index] = 0;
      grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
      grids.edges[index] |= DRAW_TILE_FLAG;
    }
  });
  if (!preserveClear) {
    // Tiles this pass placed. A placed tile always holds an image in the game; the mark keeps a tile placed once when no
    // image library is loaded and every image is 0.
    const placed = new Uint8Array(MAP_SIDE * MAP_SIDE);
    for (let phase = 0; phase < 2; phase += 1) {
      forEachClippedRectTile(grids, rect, (index, x, y) => {
        let flags = grids.terrain[index];
        let building = 0;
        let objectFlags = 0;
        if ((flags & TERRAIN_MONUMENT_SITE) !== 0) {
          if (view === null) return;
          flags = (flags & ~(TERRAIN_BUILDING | TERRAIN_MONUMENT_SITE)) >>> 0;
          building = grids.buildingIds[index];
          objectFlags = TERRAIN_BUILDING | TERRAIN_MONUMENT_SITE;
        }
        if ((flags & TERRAIN_NOT_CLEAR) !== 0 || grids.images[index] !== 0 || placed[index] === 1) return;
        const random = grids.random[index];
        let size = 1;
        let image = random & RANDOM_SINGLE_IMAGE_BITS;
        if (phase === 0) {
          if ((random & RANDOM_BLOCK_BITS) !== 0) return;
        } else if (rectangleFits(grids, x, y, 4, floods)) {
          size = 4;
          image = BLOCK_FOUR_IMAGE;
        } else if (rectangleFits(grids, x, y, 3, floods)) {
          size = 3;
          image = BLOCK_THREE_BASE + (random & 1) * BLOCK_THREE_STEP;
        } else if (rectangleFits(grids, x, y, 2, floods)) {
          size = 2;
          image = BLOCK_TWO_BASE + (random & 3) * BLOCK_TWO_STEP;
        }
        const base = groupBase(context, emptyGroup(grids.footprints, index));
        let frame = 0;
        for (let row = 0; row < size; row++) {
          for (let col = 0; col < size; col++) {
            const tile = gridIndex(x + col, y + row);
            grids.footprints[tile] &= FOOTPRINT_KEPT_BITS;
            grids.edges[tile] |= DRAW_TILE_FLAG;
            grids.terrain[tile] = ((grids.terrain[tile] & TERRAIN_KEPT_ON_CLEAR) | objectFlags) >>> 0;
            grids.buildingIds[tile] = building;
            grids.images[tile] = base === 0 ? 0 : base + image + frame;
            placed[tile] = 1;
            frame++;
          }
        }
      });
    }
  }
  for (const root of queue) refreshComplexTempleSegment(view, view.buildings[root], context);
}

/** Monument kinds whose site keeps its picture while their own or their main part's stage is set (native RetainBuilding). */
const STAGED_MONUMENTS = new Set([BuildingType.SunTemple, BuildingType.Caesareum, BuildingType.SmallRoyalTomb,
  BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb, BuildingType.Lighthouse]);
/** Parts of the library and the lowest stage the first of them starts the minimum from (native RetainBuilding). */
const LIBRARY_PARTS = 25;
const LIBRARY_STAGE_START = 21;
/** Grid step of the walk back to the pyramid that owns a site tile (native RetainBuilding: 20 tiles). */
const SITE_WALK_STEP = 20;
/** Most pyramids queued for the complex temple refresh (native pyramid queue of four). */
const PYRAMID_QUEUE_SIZE = 4;
/** Pyramid levelling stages: from 11 a tile keeps its picture, 3 to 10 take the construction picture, 4 has none. */
const PYRAMID_KEPT_STAGE = 11;
const PYRAMID_FIRST_PICTURE_STAGE = 3;
const PYRAMID_CLEARED_STAGE = 4;

/**
 * Tells whether a monument site tile keeps its picture in the empty ground pass (native RetainBuilding in SurfaceTiles.c).
 * A pyramid tile keeps it from stage 11 and takes its construction picture from stage 3 (stage 4 has none, since the
 * native call passes no action); the staged monuments keep it while their stage or their main part's stage is set; Abu
 * Simbel while its main part's stage is above 0; the library while the lowest stage of its 25 parts is above 0. Any other
 * site tile walks back 20 tiles at a time to the first building or plain tile and queues that pyramid's complex temple
 * refresh.
 * @param {Object} state city state with grids, buildings and pyramidStyle
 * @param {number} tile grid index of the tile
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number[]} queue root ids of the queued pyramids
 * @returns {boolean} true when the tile keeps its picture
 */
function retainMonumentTile(state, tile, context, queue) {
  const grids = state.grids;
  const id = grids.buildingIds[tile];
  const building = state.buildings[id] ?? {};
  const type = building.buildingType;
  if (type === BuildingType.Pyramid) {
    const stage = effectiveTileStage(state, tile);
    if (stage >= PYRAMID_KEPT_STAGE) return true;
    return stage >= PYRAMID_FIRST_PICTURE_STAGE && stage !== PYRAMID_CLEARED_STAGE &&
      setConstructionTileImage(state, tile, stage, context);
  }
  const mainId = id - (building.subtype ?? 0);
  if (STAGED_MONUMENTS.has(type)) {
    if (building.monumentStage) return true;
    return (state.buildings[mainId]?.monumentStage ?? 0) !== 0;
  }
  if (type === BuildingType.AbuSimbel) return (state.buildings[mainId]?.abuSimbelStage ?? 0) > 0;
  if (type === BuildingType.AlexandriaLibrary) {
    let minimum = LIBRARY_STAGE_START;
    for (let i = 0; i < LIBRARY_PARTS; i++) minimum = Math.min(minimum, state.buildings[mainId + i]?.monumentStage ?? 0);
    return minimum > 0;
  }
  const origin = state.gridStart ?? state.mapOrigin ?? 0;
  let found = 0;
  for (let previous = tile - SITE_WALK_STEP; previous > origin; previous -= SITE_WALK_STEP) {
    found = grids.buildingIds[previous];
    if (found || (grids.terrain[previous] & TERRAIN_MONUMENT_SITE) === 0) break;
  }
  const owner = found ? state.buildings[found] : null;
  if (owner?.buildingType === BuildingType.Pyramid) {
    const root = found - (owner.subtype ?? 0);
    if (!queue.includes(root) && queue.length < PYRAMID_QUEUE_SIZE) queue.push(root);
  }
  return false;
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

/** Building types the monument rock rule reads (native AbuSimbel and the four royal tombs) and the chamber kind it skips. */
const ABU_SIMBEL_TYPE = 230;
const ROYAL_TOMB_TYPES = new Set([229, 234, 235, 236]);
const TOMB_KIND_ROOT_SKIP = 18;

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
 * Places one image over a width x height block (native MapPlaceSurfaceSquare). The native always ends with the
 * empty-ground refresh of the surrounding tiles (MapRefreshSurroundingEmpty, which only redraws floodplain on groundwater
 * tiles); here it runs when `surround` is given, which every caller with a city state does (surroundOf).
 * Every tile takes the same image, the flags of the block, the footprint size code and the edge metadata of its
 * position; the corner tile of the orientation gets the draw flag.
 * A block that leaves the map rectangle writes nothing and refreshes nothing: the native only raises a flag there, which
 * the original never reads.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, buildingIds: Uint16Array}} grids the city grids
 * @param {number} x left column
 * @param {number} y top row
 * @param {number} width block width in tiles
 * @param {number} height block height in tiles
 * @param {number} image runtime image id of the block
 * @param {number} flags terrain flags written over the kept bits
 * @param {number} orientation surface orientation (0, 2, 4 or 6)
 * @param {number} [buildingId] building id written to every tile (the native building argument); 0 for ground
 * @param {{context: object | null, lists?: Array<object>, state?: Object | null} | null} [surround] image context, flood lists
 *   and city state (for the monument site tiles in reach) of the refresh around the block
 * @returns {void}
 */
export function placeSurfaceSquare(grids, x, y, width, height, image, flags, orientation, buildingId = 0, surround = null) {
  let cornerX = 0;
  let cornerY = 0;
  if (orientation === 0) cornerY = height - 1;
  else if (orientation === 4) cornerX = width - 1;
  else if (orientation !== 2) {
    cornerX = width - 1;
    cornerY = height - 1;
  }
  const bounds = surfaceBoundsOf(grids);
  if (x < bounds.left || y < bounds.top || x + width - 1 > bounds.right || y + height - 1 > bounds.bottom) return;
  for (let row = 0; row < height; row++) {
    for (let col = 0; col < width; col++) {
      const index = gridIndex(x + col, y + row);
      grids.terrain[index] = ((grids.terrain[index] & TERRAIN_KEPT_ON_CLEAR) | flags) >>> 0;
      grids.buildingIds[index] = buildingId;
      grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
      if (width >= 2 && width <= 6) grids.footprints[index] |= width - 1;
      grids.images[index] = image;
      grids.edges[index] = row * 8 + col;
      if (col === cornerX && row === cornerY) grids.edges[index] |= DRAW_TILE_FLAG;
    }
  }
  if (surround) refreshSurroundingEmpty(grids, x, y, width, surround.context, orientation, surround.lists, surround.state ?? null);
}

/**
 * What the ground refresh around a placed block needs (native MapRefreshSurroundingEmpty): the image context, the flood
 * lists of the city (those of the running flood, else those built at map load) and the city state.
 * @param {Object} state city state
 * @param {object | null} context game context with imageTags and runtimeImages
 * @returns {{context: object | null, lists: Array<object> | undefined, state: Object}} the surround of placeSurfaceSquare
 */
export function surroundOf(state, context) {
  return { context, lists: state.flood?.lists ?? state.floodLists, state };
}

/** Tiles of the refresh around a placed block: five beyond the block (native MapRefreshSurroundingEmpty), plus one. */
const SURROUND_REACH = 6;

/**
 * Redraws the groundwater tiles around a placed block (native MapRefreshSurroundingEmpty with preserveClear: the first loop
 * of MapRefreshEmptyRegion over x - 5 to x + 5 + size, widened by one tile and clipped to the map). With the city state a
 * monument site tile in reach takes its construction picture or queues its pyramid, as in that loop.
 * @param {Object} grids city grids
 * @param {number} x block left column
 * @param {number} y block top row
 * @param {number} size block width (the native third argument)
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} orientation surface orientation
 * @param {Array<object> | undefined} lists flood lists (state.flood.lists)
 * @param {Object | null} [state] city state with buildings, for the monument site tiles
 * @returns {void}
 */
export function refreshSurroundingEmpty(grids, x, y, size, context, orientation, lists, state = null) {
  const view = state === null || state.grids === grids ? state : { ...state, grids };
  const bounds = surfaceBoundsOf(grids);
  const queue = [];
  const floods = floodTileByIndex(lists);
  const scratch = { adjacent: new Uint8Array(NEIGHBOUR_DELTAS.length), selection: createSelection() };
  const right = Math.min(bounds.right, x + size + SURROUND_REACH);
  const bottom = Math.min(bounds.bottom, y + size + SURROUND_REACH);
  for (let row = Math.max(bounds.top, y - SURROUND_REACH); row <= bottom; row += 1) {
    for (let column = Math.max(bounds.left, x - SURROUND_REACH); column <= right; column += 1) {
      const index = gridIndex(column, row);
      let flags = grids.terrain[index];
      if (view !== null && (flags & TERRAIN_MONUMENT_SITE) !== 0) {
        flags = (flags & ~(TERRAIN_BUILDING | TERRAIN_MONUMENT_SITE)) >>> 0;
        if (retainMonumentTile(view, index, context, queue)) flags = grids.terrain[index];
      }
      if ((flags & TERRAIN_GROUNDWATER) === 0) continue;
      const image = groundwaterImage(grids, index, context, orientation, floods, scratch, flags);
      if (image !== null) grids.images[index] = image;
    }
  }
  for (const root of queue) refreshComplexTempleSegment(view, view.buildings[root], context);
}

/**
 * Clears the images of the tiles of one surface kind that are redrawn by a pass (native first loop of the rock and
 * dune passes): tiles without a fixed image and without elevation lose their image and keep the low property nibble.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array}} grids the city grids
 * @param {number} flag terrain flag that selects the tiles
 * @returns {void}
 */
function clearSurfaceKind(grids, flag) {
  forEachDiamondTile(grids, (index) => {
    if ((grids.terrain[index] & flag) === 0) return;
    if ((grids.footprints[index] & PROPERTY_FIXED_IMAGE) !== 0 || (grids.terrain[index] & TERRAIN_ELEVATED) !== 0) return;
    grids.images[index] = 0;
    grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
    grids.edges[index] |= DRAW_TILE_FLAG;
  });
}

/**
 * Returns the royal tomb rock variant of a monument rock tile from its rock neighbours (native
 * MapRoyalTombRockVariant). Neighbours off the map do not count. With the building records, a neighbour tile holding
 * Abu Simbel counts, and so does one holding a royal tomb part (not of chamber kind 18) whose root is at stage one.
 * @param {{terrain: Uint32Array, random: Uint8Array, buildingIds?: Uint16Array}} grids the city grids
 * @param {number} index grid index of the tile
 * @param {number} orientation surface orientation (0, 2, 4 or 6)
 * @param {Array<Object> | null} [buildings] building records, or none to skip the building neighbour rules
 * @returns {number} image offset inside the monument rock group, or -1 when no rule matches
 */
export function monumentRockVariant(grids, index, orientation, buildings = null) {
  const s = NEIGHBOUR_DELTAS.map((delta) => {
    const terrain = grids.terrain[index + delta];
    let counts = (terrain & TERRAIN_MONUMENT_ROCK_MASK) === TERRAIN_MONUMENT_ROCK_MASK && (terrain & TERRAIN_OUTSIDE_MAP) === 0 ? 1 : 0;
    const id = buildings ? grids.buildingIds[index + delta] : 0;
    const record = id > 0 ? buildings[id] : null;
    if (record) {
      if (record.buildingType === ABU_SIMBEL_TYPE) counts = 1;
      else if (ROYAL_TOMB_TYPES.has(record.buildingType) && record.royalTombChamberKind !== TOMB_KIND_ROOT_SKIP
        && buildings[id - record.subtype]?.monumentStage === 1) counts = 1;
    }
    return counts;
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
 * @param {Array<Object> | null} [buildings] building records, for the tomb and Abu Simbel neighbours of monument rock
 * @param {{context: object | null, lists?: Array<object>, state?: Object | null} | null} [surround] surround of the
 *   placed blocks (surroundOf); null leaves the refresh around them out
 * @returns {void}
 */
export function refreshRockImages(grids, context = null, orientation = 0, buildings = null, surround = null) {
  clearSurfaceKind(grids, TERRAIN_ROCK);
  forEachDiamondTile(grids, (index, x, y) => {
    const terrain = grids.terrain[index];
    if ((terrain & TERRAIN_ROCK) === 0 || (grids.footprints[index] & PROPERTY_FIXED_IMAGE) !== 0) return;
    if ((terrain & TERRAIN_ELEVATED) !== 0 || grids.images[index] !== 0) return;
    const random = grids.random[index];
    let mask = TERRAIN_ROCK;
    let group = ROCK_GROUP;
    if ((terrain & TERRAIN_ORE_ROCK_MASK) === TERRAIN_ORE_ROCK_MASK) {
      mask = TERRAIN_ORE_ROCK_MASK;
      group = ORE_ROCK_GROUP;
    } else if ((terrain & TERRAIN_MONUMENT_ROCK_MASK) === TERRAIN_MONUMENT_ROCK_MASK) {
      const variant = monumentRockVariant(grids, index, orientation, buildings);
      grids.images[index] = variant === -1 ? groupImage(context, ROCK_GROUP, random & 7)
        : groupImage(context, MONUMENT_ROCK_GROUP, variant);
      return;
    }
    if (surfaceRectangleFits(grids, x, y, 3, 3, mask)) {
      placeSurfaceSquare(grids, x, y, 3, 3, groupImage(context, group, (random & 1) + 12), mask, orientation, 0, surround);
    } else if (surfaceRectangleFits(grids, x, y, 2, 2, mask)) {
      placeSurfaceSquare(grids, x, y, 2, 2, groupImage(context, group, (random & 3) + 8), mask, orientation, 0, surround);
    } else {
      grids.images[index] = groupImage(context, group, random & 7);
    }
  });
}

/**
 * Rewrites the images of the dune tiles, the native MapRefreshDunes. Dune tiles without a fixed image and without
 * elevation are cleared, then each dune tile without an image takes a 3x3 or 2x2 block where the tiles around it
 * are free, else a single image. The native neighbour elevation query has no effect on the images and is omitted.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, buildingIds: Uint16Array, random: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the images are 0
 * @param {number} orientation surface orientation (0, 2, 4 or 6)
 * @param {{context: object | null, lists?: Array<object>, state?: Object | null} | null} [surround] surround of the
 *   placed blocks (surroundOf); null leaves the refresh around them out
 * @returns {void}
 */
export function refreshDuneImages(grids, context = null, orientation = 0, surround = null) {
  clearSurfaceKind(grids, TERRAIN_DUNE);
  forEachDiamondTile(grids, (index, x, y) => {
    const terrain = grids.terrain[index];
    if ((terrain & TERRAIN_DUNE) === 0 || (grids.footprints[index] & PROPERTY_FIXED_IMAGE) !== 0) return;
    if ((terrain & TERRAIN_ELEVATED) !== 0 || grids.images[index] !== 0) return;
    const random = grids.random[index];
    if (surfaceRectangleFits(grids, x, y, 3, 3, TERRAIN_DUNE)) {
      placeSurfaceSquare(grids, x, y, 3, 3, groupImage(context, DUNE_GROUP, (random & 1) + 12), TERRAIN_DUNE, orientation, 0, surround);
    } else if (surfaceRectangleFits(grids, x, y, 2, 2, TERRAIN_DUNE)) {
      placeSurfaceSquare(grids, x, y, 2, 2, groupImage(context, DUNE_GROUP, (random & 3) + 8), TERRAIN_DUNE, orientation, 0, surround);
    } else {
      grids.images[index] = groupImage(context, DUNE_GROUP, random & 7);
    }
  });
}

/**
 * Sets the dune state of one tile (native MapSetDuneImage). Mode 1 adds the dune bit, gives the tile the dune image of
 * its random low bits, sets the edge draw flag and keeps only the high property nibble. Any other mode keeps only the
 * dune bit of the terrain, as the native code does (the intention of that branch is unresolved). A tile outside the
 * diamond is left alone.
 * @param {object} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} x grid column
 * @param {number} y grid row
 * @param {number} mode 1 to draw the dune, any other value to clear the non-dune terrain bits
 * @returns {void}
 */
export function setDuneImage(grids, context, x, y, mode) {
  if (!inSurfaceDiamond(grids, x, y)) return;
  const index = gridIndex(x, y);
  const flags = grids.terrain[index];
  if (mode !== 1) {
    grids.terrain[index] = (flags & TERRAIN_DUNE) >>> 0;
    return;
  }
  grids.terrain[index] = (flags | TERRAIN_DUNE) >>> 0;
  grids.images[index] = groupBase(context, DUNE_GROUP) + (grids.random[index] & 7);
  grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
  grids.edges[index] |= DRAW_TILE_FLAG;
}

/**
 * Redraws the dune tiles of a rectangle that are not elevated, one image each (native MapRefreshDuneRegion with mode 1).
 * The native code has no caller in the reconstruction; this port is kept for the region pass and is not wired.
 * @param {object} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {{left: number, top: number, right: number, bottom: number}} rect grid corners, inclusive
 * @returns {void}
 */
export function refreshDuneRegion(grids, context, rect) {
  forEachClippedRectTile(grids, rect, (index, x, y) => {
    const flags = grids.terrain[index];
    if ((flags & TERRAIN_DUNE) !== 0 && (flags & TERRAIN_ELEVATED) === 0) setDuneImage(grids, context, x, y, 1);
  });
}

/** Native sprite groups of the meadow pass (ImageGroup 534 meadow, 563 bare meadow, 552 edge, 551 corner). */
export const MEADOW_GROUP = 534;
export const MEADOW_BARE_GROUP = 563;
export const MEADOW_EDGE_GROUP = 552;
export const MEADOW_CORNER_GROUP = 551;

/** Terrain flag bits excluded from the meadow pass (native TerrainFlagCanal, Garden, Road, Building, Rubble). */
const TERRAIN_CANAL = 256;
const TERRAIN_GARDEN = 32;
const TERRAIN_ROAD = 64;
const TERRAIN_BUILDING = 8;
const TERRAIN_RUBBLE = 4096;
const MEADOW_EXCLUDED = TERRAIN_CANAL | TERRAIN_ELEVATED | TERRAIN_ROAD | TERRAIN_GARDEN | TERRAIN_RUBBLE;

/** Divisors of the meadow image: the native first step is (value - 1) / 33 and the second is (fertility - 1) / 8. */
const MEADOW_FIRST_DIVISOR = 33;
const MEADOW_SECOND_DIVISOR = 8;

/**
 * Tests whether a meadow tile is left to the empty-ground and other passes: canal, elevation, access ramp, road,
 * garden or rubble, or a building that is not a monument site (native MapRefreshMeadow).
 * @param {number} terrain the terrain flags of the tile
 * @returns {boolean} true when the tile gets no meadow image
 */
function meadowExcluded(terrain) {
  if ((terrain & MEADOW_EXCLUDED) !== 0) return true;
  return (terrain & TERRAIN_BUILDING) !== 0 && (terrain & TERRAIN_MONUMENT_SITE) === 0;
}

/**
 * Returns the meadow image of one tile from its meadow value and fertility (native MapSetMeadowImage). The first
 * step counts from the meadow value, the second from the fertility (clamped to 100). The bare, edge and corner
 * groups take the random low bits as their variant.
 * @param {{meadow?: Uint8Array, fertility?: Uint8Array, random: Uint8Array}} grids the city grids
 * @param {number} index grid index of the tile
 * @param {object | null} context game context with imageTags and runtimeImages; without it the image is 0
 * @returns {number} runtime image id, or 0 when the group is not loaded
 */
function meadowImage(grids, index, context) {
  const value = grids.meadow?.[index] ?? 0;
  const fertility = Math.min(grids.fertility?.[index] ?? 0, 100);
  let first = Math.trunc((value - 1) / MEADOW_FIRST_DIVISOR);
  let second = Math.trunc((fertility - 1) / MEADOW_SECOND_DIVISOR);
  let group = MEADOW_GROUP;
  const random = grids.random[index] & 7;
  if (first === 0 && second === 0) {
    group = MEADOW_BARE_GROUP;
    second = random;
  } else if (first === 2 && second === 0) {
    group = MEADOW_EDGE_GROUP;
    first = 0;
    second = random;
  } else if (first === 2 && second === 11) {
    group = MEADOW_CORNER_GROUP;
    first = 0;
    second = random;
  }
  const base = groupBase(context, group);
  return base === 0 ? 0 : base + first * 12 + second;
}

/**
 * Rewrites the images of the meadow tiles, the native MapRefreshMeadow. Every meadow tile outside the excluded
 * ground takes its meadow image, and its property nibble and draw flag are updated as the native pass does. The
 * native neighbourhood redraw writes the same tiles, so each eligible tile is computed once here.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, random: Uint8Array, meadow?: Uint8Array, fertility?: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the images are 0
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] grid corners of a region pass (native
 *   MapRefreshMeadow over a rectangle); without it the whole map
 * @returns {void}
 */
export function refreshMeadowImages(grids, context = null, rect = null) {
  const isMeadow = (index) => (grids.terrain[index] & TERRAIN_MEADOW) !== 0 && !meadowExcluded(grids.terrain[index]);
  // MapSetMeadowImage rewrites the 3x3 block of each meadow centre inside the diamond, outside tiles of the block included.
  const reached = neighbourhoodMask(grids, isMeadow, rect);
  forEachRectTile(grids, (index) => {
    if (reached[index] === 0 || !isMeadow(index)) return;
    grids.images[index] = meadowImage(grids, index, context);
    grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
    grids.edges[index] |= DRAW_TILE_FLAG;
    if (grids.canalWater) grids.canalWater[index] = 0;
  });
}

/** Terrain bit of a tree tile (native TerrainFlagTree). */
const TERRAIN_TREE = 1;

/** Terrain bits of a tree or rock tile, the native TerrainMaskTreeRock (tree and rock). */
const TERRAIN_TREE_ROCK = TERRAIN_TREE | TERRAIN_ROCK;

/** Native sprite group of trees with the tree variation tag (native group 509). */
export const TREE_VARIATION_GROUP = 509;

/** Native sprite group of trees placed by the wooded ring search (native group 501). */
export const TREE_GROUP = 501;

/** Native sprite group of garden tiles (ImageGroupGarden, native group 328). */
export const GARDEN_GROUP = 328;

/** Variation tag byte of a tile without a variation (native variationTag 255). */
const VARIATION_NONE = 255;

/** Fertility steps of the tree image bands: one band per 34 fertility points, capped at 100 (native band). */
const TREE_BAND_STEP = 34;

/** Fertility cap of the tree band and of the garden pass (native fertility clamp). */
const FERTILITY_CAP = 100;

/** Largest ring searched for wooded neighbours of a tree (native search from ring 3 down to 1). */
const TREE_RING_MAX = 3;

/** Image offsets of the tree bands and wooded rings (native band and ring offsets of group 501 and 509). */
const TREE_RING_STEP = 8;
const TREE_OPEN_BAND = 48;
const TREE_BAND_SHIFT = 4;

/** Image offsets inside the garden group: the 3x3 block, the 2x2 block variants and the single tile pattern. */
const GARDEN_BLOCK_THREE = 7;
const GARDEN_BLOCK_TWO_SMALL = 6;
const GARDEN_BLOCK_TWO_MID = 5;
const GARDEN_BLOCK_TWO_LARGE = 4;

/**
 * Tests whether a tree's ring of the given Chebyshev distance holds only trees or rocks, the native MapRingIsWooded
 * for one ring. Ring points more than one tile outside the map rectangle are skipped (native MapRingPointIsOutside);
 * any other point without tree or rock fails the ring. The tiles outside the map diamond carry the tree bit.
 * @param {{terrain: Uint32Array}} grids the city grids
 * @param {number} x column of the tree
 * @param {number} y row of the tree
 * @param {number} level Chebyshev distance of the ring (1 to 3)
 * @returns {boolean} whether every counted ring point is wooded
 */
function woodedRing(grids, x, y, level) {
  const { left, top, right, bottom } = surfaceBoundsOf(grids);
  const centre = gridIndex(x, y);
  for (let dy = -level; dy <= level; dy++) {
    for (let dx = -level; dx <= level; dx++) {
      if (Math.max(Math.abs(dx), Math.abs(dy)) !== level) continue;
      const px = x + dx;
      const py = y + dy;
      if (px < left - 1 || py < top - 1 || px > right + 1 || py > bottom + 1) continue;
      if ((grids.terrain[centre + dy * MAP_SIDE + dx] & TERRAIN_TREE_ROCK) === 0) return false;
    }
  }
  return true;
}

/**
 * Returns the image of one tree tile, the tree branch of the native MapSetVegetationImage. A tile with a variation
 * tag takes the tagged tree group by its random low bits and fertility band. Other trees search the wooded rings
 * 3, 2, 1 and 0, and take the band of the ring found (the bands shift by the ring for the lower two rings).
 * @param {{fertility?: Uint8Array, random?: Uint8Array, variation?: Uint8Array, terrain: Uint32Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} x column of the tree
 * @param {number} y row of the tree
 * @returns {number} runtime image id, or 0 when the group is not loaded
 */
function treeImage(grids, context, x, y) {
  const index = gridIndex(x, y);
  const fertility = Math.min(grids.fertility?.[index] ?? 0, FERTILITY_CAP);
  let band = Math.floor(fertility / TREE_BAND_STEP);
  const random = (grids.random?.[index] ?? 0) & 7;
  if ((grids.variation?.[index] ?? VARIATION_NONE) !== VARIATION_NONE) {
    return groupImage(context, TREE_VARIATION_GROUP, random + band * TREE_RING_STEP);
  }
  let ring = TREE_RING_MAX;
  while (ring > 0 && !woodedRing(grids, x, y, ring)) ring--;
  if (ring < 2) {
    band *= 1 << TREE_BAND_SHIFT;
  } else {
    band = TREE_OPEN_BAND;
    ring -= 2;
  }
  return groupImage(context, TREE_GROUP, random + ring * TREE_RING_STEP + band);
}

/**
 * Redraws the images of every tree tile that is not elevated, the native MapRefreshTrees over the whole map. Each
 * tree tile takes its image from treeImage, clears the low property nibble and gets the draw flag. The native
 * neighbourhood rewrite of MapSetTreeImage gives the same images, since it only repeats this per-tile step. The canal
 * water byte of the tile is cleared.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, random?: Uint8Array, fertility?: Uint8Array, variation?: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] grid corners of a region pass (native
 *   MapRefreshTrees over a rectangle); without it the whole map
 * @returns {void}
 */
export function refreshTreeImages(grids, context = null, rect = null) {
  const isTree = (index) => (grids.terrain[index] & TERRAIN_TREE) !== 0 && (grids.terrain[index] & TERRAIN_ELEVATED) === 0;
  // The native MapSetTreeImage rewrites the 3x3 block of each tree centre inside the diamond, and a block tile takes the
  // vegetation image only when it is a tree or marsh tile outside the outside-map flag (MapSetVegetationImage).
  const reached = neighbourhoodMask(grids, isTree, rect);
  forEachRectTile(grids, (index, x, y) => {
    if (reached[index] === 0 || !isTree(index)) return;
    // A tree tile with the outside-map flag takes no image: the marsh branch of MapSetVegetationImage needs a marsh tile.
    if ((grids.terrain[index] & TERRAIN_OUTSIDE_MAP) === 0) grids.images[index] = treeImage(grids, context, x, y);
    grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
    grids.edges[index] |= DRAW_TILE_FLAG;
    if (grids.canalWater) grids.canalWater[index] = 0;
  });
}

/**
 * Redraws the garden tiles, the native MapRefreshGardens. Every garden tile that is not elevated loses its image and
 * its low property nibble and gets the draw flag. Then, row by row, each bare garden tile takes the 3x3 block image
 * when a 3x3 block of bare garden fits, else the 2x2 block image chosen by its random low bits, else a single tile
 * image by the column and row parity.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, random?: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} orientation surface orientation (0, 2, 4 or 6), the corner flag of the blocks
 * @param {{context: object | null, lists?: Array<object>, state?: Object | null} | null} [surround] surround of the
 *   placed blocks (surroundOf); null leaves the refresh around them out
 * @returns {void}
 */
export function refreshGardenImages(grids, context = null, orientation = 0, surround = null) {
  // The native passes walk the diamond rows; the single-tile image follows the parity of the map-relative column and row.
  const bounds = surfaceBoundsOf(grids);
  forEachDiamondTile(grids, (index) => {
    if ((grids.terrain[index] & TERRAIN_GARDEN) === 0 || (grids.terrain[index] & TERRAIN_ELEVATED) !== 0) return;
    grids.images[index] = 0;
    grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
    grids.edges[index] |= DRAW_TILE_FLAG;
  });
  forEachDiamondTile(grids, (index, x, y) => {
    if ((grids.terrain[index] & TERRAIN_GARDEN) === 0 || (grids.terrain[index] & TERRAIN_ELEVATED) !== 0) return;
    if (grids.images[index] !== 0) return;
    if (surfaceRectangleFits(grids, x, y, 3, 3, TERRAIN_GARDEN)) {
      placeSurfaceSquare(grids, x, y, 3, 3, groupImage(context, GARDEN_GROUP, GARDEN_BLOCK_THREE), TERRAIN_GARDEN, orientation, 0, surround);
    } else if (surfaceRectangleFits(grids, x, y, 2, 2, TERRAIN_GARDEN)) {
      const variation = (grids.random?.[index] ?? 0) & 3;
      const offset = variation <= 1 ? GARDEN_BLOCK_TWO_SMALL : variation === 2 ? GARDEN_BLOCK_TWO_MID : GARDEN_BLOCK_TWO_LARGE;
      placeSurfaceSquare(grids, x, y, 2, 2, groupImage(context, GARDEN_GROUP, offset), TERRAIN_GARDEN, orientation, 0, surround);
    } else {
      const left = bounds.whole ? 0 : bounds.left;
      const top = bounds.whole ? 0 : bounds.top;
      grids.images[index] = groupImage(context, GARDEN_GROUP, ((x - left) & 1) + ((y - top) & 1) * 2);
    }
  });
}

/** Terrain bits of the marsh and water passes (native TerrainFlagWater, Marshland, DeepWater). */
const TERRAIN_WATER = 4;
const TERRAIN_MARSHLAND = 262144;
const TERRAIN_DEEP_WATER = 67108864;

/** Native sprite groups of the marsh pass: marsh (ImageGroupFloodplain), untagged marsh vegetation (native group 529). */
export const MARSH_GROUP = 508;
export const MARSH_VEGETATION_GROUP = 529;

/** Native sprite groups of the fault pass (ImageGroupEarthquakeFault). */
export const FAULT_GROUP = 503;

/** Native sprite groups of the water shore pass: water, riverbank, riverbank canal and deep water. */
export const WATER_GROUP = 502;
export const RIVERBANK_GROUP = 516;
export const RIVERBANK_CANAL_GROUP = 541;
export const DEEP_WATER_GROUP = 558;

/** Blood groups of the river of blood: water, deep water, riverbank, floodplain and riverbank canal (the edge blood group is in floodplainImages.js). */
export const WATER_BLOOD_GROUP = 717;
export const DEEP_WATER_BLOOD_GROUP = 718;
export const RIVERBANK_BLOOD_GROUP = 719;
export const FLOODPLAIN_BLOOD_GROUP = 721;
/** Blood group of the untagged marsh vegetation (native group of MapSetVegetationImage behind the sweep). */
export const MARSH_VEGETATION_BLOOD_GROUP = 722;
export const RIVERBANK_CANAL_BLOOD_GROUP = 726;
/** Deep water group that the map sweep draws on its front column (native ImageGroupDeepWaterSweep). */
export const DEEP_WATER_SWEEP_GROUP = 750;
/** Offsets of the floodplain edge images that the blood group replaces (native range 60 to 83). */
const EDGE_BLOOD_FIRST = 60;
const EDGE_BLOOD_LAST = 83;

/**
 * Maps a water sprite to its blood group (the water branches of native MapSetWaterImage when the sweep has passed).
 * @param {[number, number]} sprite sprite group and offset
 * @returns {[number, number]} the blood sprite, or the same sprite when the group has no blood variant
 */
function bloodSprite(sprite) {
  const [group, offset] = sprite;
  switch (group) {
    case WATER_GROUP: return [WATER_BLOOD_GROUP, offset];
    case DEEP_WATER_GROUP: return [DEEP_WATER_BLOOD_GROUP, offset];
    case RIVERBANK_GROUP: return [RIVERBANK_BLOOD_GROUP, offset];
    case RIVERBANK_CANAL_GROUP: return [RIVERBANK_CANAL_BLOOD_GROUP, offset];
    case FLOODPLAIN_EDGE_GROUP:
      return offset >= EDGE_BLOOD_FIRST && offset <= EDGE_BLOOD_LAST ? [FLOODPLAIN_EDGE_BLOOD_GROUP, offset - EDGE_BLOOD_FIRST] : sprite;
    default: return sprite;
  }
}

/** Property bit that fixes a fault tile's image is read from the property byte (native propertyFlags bit 7). */
const FAULT_PROPERTY_BIT = 128;

/** Neighbour-table records of the water shore and marsh passes (native waterContext) and of the deep-water edge. */
const WATER_MATCH = createMatchRecords(WATER_RECORDS);
const DEEP_EDGE_MATCH = createMatchRecords(FLOODPLAIN_EDGE_RECORDS);

/** Scale of a deep-water image frame in the sprite group (native frame * 15). */
const DEEP_WATER_FRAME_STRIDE = 15;

/** Sprite offsets of the floodplain edge images of the water shore (native 60 and the three-sprite step). */
const SHORE_EDGE_BASE = 60;
const SHORE_EDGE_STEP = 3;

/** Largest count of floodplain neighbours that picks an edge level (native min(count, 2) * 2). */
const SHORE_LEVEL_LIMIT = 2;

/** Edge level of a single floodplain neighbour, and of a lone neighbour that also meets another (native level 2 and 4). */
const SHORE_LEVEL_STEP = 2;
const SHORE_LEVEL_CORNER = 4;

/** Orientation offsets of the water shore records (native values 8 to 36 in steps of four) by rule: bank and edge. */
const SHORE_BANK_FIRST = 8;
const SHORE_BANK_SECOND = 12;
const SHORE_BANK_THIRD = 16;
const SHORE_BANK_FOURTH = 20;
const SHORE_EDGE_FIRST = 24;
const SHORE_EDGE_SECOND = 28;
const SHORE_EDGE_THIRD = 32;
const SHORE_EDGE_FOURTH = 36;
const SHORE_BANK_OFFSETS = [SHORE_BANK_FIRST, SHORE_BANK_SECOND, SHORE_BANK_THIRD, SHORE_BANK_FOURTH];
const SHORE_EDGE_OFFSETS = [SHORE_EDGE_FIRST, SHORE_EDGE_SECOND, SHORE_EDGE_THIRD, SHORE_EDGE_FOURTH];

/**
 * Calls a visitor for each tile of the 3x3 block around a centre tile, clipped to the map rectangle, row by row (native
 * order). A centre outside the diamond visits nothing, as the native Set*Image functions return first.
 * @param {object} grids the city grids
 * @param {number} x column of the centre tile
 * @param {number} y row of the centre tile
 * @param {(index: number, x: number, y: number) => void} visit called once per tile of the block
 * @returns {void}
 */
function forEachAround(grids, x, y, visit) {
  forEachAroundCentre(grids, x, y, visit);
}

/**
 * Counts the neighbours of a tile that carry a terrain bit (native MapTerrainCountNeighboursWith).
 * @param {Uint32Array} terrain the terrain flags of the grid
 * @param {number} index grid index of the tile
 * @param {number} mask the terrain bit counted
 * @returns {number} number of the eight neighbours with the bit
 */
function neighbourCount(terrain, index, mask) {
  let count = 0;
  for (let i = 0; i < NEIGHBOUR_DELTAS.length; i++) if ((terrain[index + NEIGHBOUR_DELTAS[i]] & mask) !== 0) count++;
  return count;
}

/**
 * Returns the runtime image id of a [group, offset] sprite, or 0 when the group is not loaded.
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {[number, number]} sprite the native group and the offset inside it
 * @returns {number} runtime image id or 0
 */
function spriteImage(context, sprite) {
  return groupImage(context, sprite[0], sprite[1]);
}

/**
 * Rewrites the marsh images, the native MapRefreshMarshland. Every marsh tile without a building takes an image of
 * the marsh group: the neighbour table (native waterContext) picks the frame and orientation offset from the marsh
 * neighbours, and the variation byte of the tile is the animation value. A marsh tile with eight marsh neighbours
 * then takes a vegetation image (native MapSetVegetationImage, the marsh branch). Tree tiles are owned by the tree pass.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, random: Uint8Array, variation?: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the images are 0
 * @param {number} [orientation] the surface orientation, a value from 0 to 7
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] centre rectangle (native
 *   MapRefreshMarshland corners, clamped to the map); the whole map when null
 * @param {{countdown: number, start: number} | null} [sweep] map sweep; behind its front the floodplain blood group is used
 * @returns {void}
 */
export function refreshMarshImages(grids, context = null, orientation = 0, rect = null, sweep = null) {
  const selection = createSelection();
  const adjacent = new Uint8Array(NEIGHBOUR_DELTAS.length);
  const terrain = grids.terrain;
  forEachClippedRectTile(grids, rect, (centreIndex, x, y) => {
    const centre = terrain[centreIndex];
    if ((centre & TERRAIN_MARSHLAND) === 0 || (centre & TERRAIN_BUILDING) !== 0) return;
    // The block's left column (native left = x - 1, clamped to 0) decides the blood group of the whole block.
    const group = sweepHasPassed(sweep, blockLeftColumn(grids, x)) ? FLOODPLAIN_BLOOD_GROUP : MARSH_GROUP;
    forEachAround(grids, x, y, (index) => {
      const flags = terrain[index];
      if ((flags & TERRAIN_MARSHLAND) === 0 || (flags & TERRAIN_BUILDING) !== 0) return;
      adjacentTerrainAny(adjacent, terrain, index, TERRAIN_MARSHLAND);
      invertAdjacentFlags(adjacent);
      matchRecords(adjacent, orientation, WATER_MATCH, grids.random[index], false, selection);
      grids.images[index] = groupImage(context, group, selection.frame + selection.orientationOffset);
      grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
      grids.edges[index] |= DRAW_TILE_FLAG;
      marshVegetation(grids, context, index, sweep);
    });
  });
}

/**
 * Sets the vegetation image of a marsh tile whose eight neighbours are all marsh (the marsh branch of native
 * MapSetVegetationImage). The group is the untagged vegetation group for a tile without a variation, and the marsh
 * group otherwise; a tile behind the sweep front takes the blood groups. The image adds the low three bits of the random
 * byte.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, random: Uint8Array, variation?: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} index grid index of the marsh tile
 * @param {{countdown: number, start: number} | null} [sweep] map sweep
 * @returns {void}
 */
function marshVegetation(grids, context, index, sweep = null) {
  const flags = grids.terrain[index];
  if ((flags & TERRAIN_TREE) !== 0 || (flags & TERRAIN_OUTSIDE_MAP) !== 0) return;
  if (neighbourCount(grids.terrain, index, TERRAIN_MARSHLAND) !== NEIGHBOUR_DELTAS.length) return;
  const variation = grids.variation?.[index] ?? VARIATION_NONE;
  const bounds = surfaceBoundsOf(grids);
  const blood = sweepHasPassed(sweep, (index % MAP_SIDE) - bounds.left);
  let group;
  if (variation === VARIATION_NONE) group = blood ? MARSH_VEGETATION_BLOOD_GROUP : MARSH_VEGETATION_GROUP;
  else group = blood ? FLOODPLAIN_BLOOD_GROUP : MARSH_GROUP;
  grids.images[index] = groupImage(context, group, (grids.random[index] & 7));
}

/**
 * Sets the vegetation image of one tile after its growth (native MapSetVegetationImage): a tree tile takes its tree
 * image, and a marsh tile with marsh on all eight sides takes its marsh vegetation image. Other tiles keep their image.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, random: Uint8Array, fertility?: Uint8Array, variation?: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} index grid index of the tile
 * @param {{countdown: number, start: number} | null} [sweep] map sweep; a marsh tile behind its front takes the blood group
 * @returns {void}
 */
export function setVegetationImage(grids, context, index, sweep = null) {
  const flags = grids.terrain[index];
  if ((flags & TERRAIN_TREE) !== 0 && (flags & TERRAIN_OUTSIDE_MAP) === 0) {
    grids.images[index] = treeImage(grids, context, index % MAP_SIDE, Math.floor(index / MAP_SIDE));
    return;
  }
  if ((flags & TERRAIN_MARSHLAND) === 0 || (flags & TERRAIN_OUTSIDE_MAP) !== 0) return;
  marshVegetation(grids, context, index, sweep);
}

/**
 * Rewrites the fault images, the native MapRefreshFaults with its MapSetFaultImage calls. Each fault tile (rock with
 * the fixed-image bit) is recomputed for itself and for each fault tile of its 3x3 block, in native order. The
 * neighbour table cycles its frame on every match, so the frame state lives on the grids and persists across calls.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, faultRecords?: object[]}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} [orientation] the surface orientation, a value from 0 to 7
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] grid corners of a region pass, or the whole map
 * @returns {void}
 */
export function refreshFaultImages(grids, context = null, orientation = 0, rect = null) {
  const redraw = faultRedrawer(grids, context, orientation);
  forEachClippedRectTile(grids, rect, (centreIndex, x, y) => {
    if (!isFaultTile(grids, centreIndex)) return;
    forEachAround(grids, x, y, redraw);
  });
}

/**
 * Whether a tile is a fault tile: rock with the fixed-image bit.
 * @param {{terrain: Uint32Array, footprints: Uint8Array}} grids the city grids
 * @param {number} index grid index
 * @returns {boolean} true for a fault tile
 */
function isFaultTile(grids, index) {
  return (grids.terrain[index] & TERRAIN_ROCK) !== 0 && (grids.footprints[index] & FAULT_PROPERTY_BIT) !== 0;
}

/**
 * Builds the fault image rewrite of one tile of a block (the inner loop of the native MapSetFaultImage): a fault tile
 * takes the fault image its fault neighbours match, loses its low property bits and is marked for drawing.
 * @param {object} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} orientation the surface orientation
 * @returns {(index: number) => void} the rewrite of a grid tile
 */
function faultRedrawer(grids, context, orientation) {
  const records = grids.faultRecords ?? (grids.faultRecords = createMatchRecords(FAULT_RECORDS));
  const selection = createSelection();
  const adjacent = new Uint8Array(NEIGHBOUR_DELTAS.length);
  return (index) => {
    if (!isFaultTile(grids, index)) return;
    for (let i = 0; i < NEIGHBOUR_DELTAS.length; i++) adjacent[i] = isFaultTile(grids, index + NEIGHBOUR_DELTAS[i]) ? 1 : 0;
    const matched = matchRecords(adjacent, orientation, records, -1, false, selection);
    grids.images[index] = matched !== 0 ? groupImage(context, FAULT_GROUP, selection.frame + selection.orientationOffset)
      : groupImage(context, FAULT_GROUP, 0);
    grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
    grids.edges[index] |= DRAW_TILE_FLAG;
  };
}

/**
 * Opens or closes a fault on one tile and redraws the faults of its 3x3 block (native MapSetFaultImage): mode 1 makes
 * the tile rock with the fixed-image bit, any other mode clears every rock bit and the fixed-image bit. A tile outside
 * the map diamond is left alone.
 * @param {object} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} orientation the surface orientation
 * @param {number} x grid column
 * @param {number} y grid row
 * @param {number} mode 1 to open the fault, 0 to close it
 * @returns {void}
 */
export function setFaultImage(grids, context, orientation, x, y, mode) {
  if (!inSurfaceDiamond(grids, x, y)) return;
  const index = y * MAP_SIDE + x;
  if (mode === 1) {
    grids.terrain[index] = (grids.terrain[index] | TERRAIN_ROCK) >>> 0;
    grids.footprints[index] |= FAULT_PROPERTY_BIT;
  } else {
    grids.terrain[index] = (grids.terrain[index] & ~TERRAIN_ANY_ROCK) >>> 0;
    grids.footprints[index] &= FAULT_PROPERTY_BIT - 1;
  }
  forEachAround(grids, x, y, faultRedrawer(grids, context, orientation));
}

/**
 * Maps each tile of the flood lists to its flood tile, the native floodTiles lookup used by the water shore (the lookup
 * kept with the lists, floodplainImages.js).
 * @param {Array<{tiles: Array<{gridOffset: number, isFloodplain: boolean}>}> | undefined} lists the flood lists (state.flood.lists)
 * @returns {Map<number, {isFloodplain: boolean}>} flood tile by grid index; read only
 */
function floodTileByIndex(lists) {
  return floodTileLookup(lists).tiles;
}

/**
 * Tests whether a neighbour slot of a tile is an inactive flood tile (native inactive[i]): a flood tile that is not
 * a floodplain tile.
 * @param {Map<number, {isFloodplain: boolean}>} floodTiles flood tile by grid index
 * @param {number} index grid index of the tile
 * @param {number} slot neighbour slot from 0 to 7
 * @returns {boolean} true for an inactive flood tile
 */
function inactiveNeighbour(floodTiles, index, slot) {
  const flood = floodTiles.get(index + NEIGHBOUR_DELTAS[slot]);
  return flood !== undefined && !flood.isFloodplain;
}

/**
 * Picks the shore edge sprite of a water tile outside floodplain, the non-floodplain branch of native MapSetWaterImage.
 * Returns null when the native code takes the fallback (no floodplain neighbour), a [group, offset] pair otherwise. The
 * bank and edge rules pick the edge sprite; a tile that meets neither rule takes the default road rule.
 * @param {{grids: object, context: object | null, orientation: number, selection: object, adjacent: Uint8Array, floodTiles: Map<number, {isFloodplain: boolean}>}} state the shore pass state
 * @param {number} index grid index of the water tile
 * @returns {[number, number] | null} the sprite group and offset, or null for the fallback
 */
function shoreEdgeSprite(state, index) {
  const { grids, orientation, selection, adjacent, floodTiles } = state;
  adjacentTerrainAny(adjacent, grids.terrain, index, TERRAIN_FLOODPLAIN);
  const count = countAdjacentFlags(adjacent);
  if (count === 0) return null;
  const inactive = (slot) => inactiveNeighbour(floodTiles, index, wrapSlot(slot));
  let level = Math.min(count, SHORE_LEVEL_LIMIT) * SHORE_LEVEL_STEP;
  const variant = selection.orientationOffset;
  let code = -1;
  const rot = orientation;
  if (SHORE_BANK_OFFSETS.includes(variant)) {
    const slot = variant === SHORE_BANK_FIRST ? rot - 4 : variant === SHORE_BANK_SECOND ? rot - 2 : variant === SHORE_BANK_THIRD ? rot : rot + 2;
    if (inactive(slot)) code = variant === SHORE_BANK_FIRST ? 4 : variant === SHORE_BANK_SECOND ? 6 : variant === SHORE_BANK_THIRD ? 0 : 2;
    level = 0;
    if (code < 0) return defaultRoadSprite(state, index);
  } else if (SHORE_EDGE_OFFSETS.includes(variant)) {
    const first = variant === SHORE_EDGE_FIRST || variant === SHORE_EDGE_SECOND ? rot - 2 : rot + 2;
    if (inactive(first)) {
      code = variant === SHORE_EDGE_FIRST || variant === SHORE_EDGE_SECOND ? 6 : 2;
    } else {
      const second = variant === SHORE_EDGE_FIRST || variant === SHORE_EDGE_FOURTH ? rot - 4 : rot;
      if (!inactive(second)) return defaultRoadSprite(state, index);
      code = variant === SHORE_EDGE_FIRST || variant === SHORE_EDGE_FOURTH ? 4 : 0;
    }
    if (level === SHORE_LEVEL_STEP) {
      const others = adjacent[6] | adjacent[4] | adjacent[2] | adjacent[0];
      if (others) level = SHORE_LEVEL_CORNER;
    }
  } else {
    return defaultRoadSprite(state, index);
  }
  let offset = SHORE_EDGE_STEP * wrapSlot(code - 4) + SHORE_EDGE_BASE + level;
  if (adjacent[wrapSlot(rot + code + 1)]) offset++;
  else if (adjacent[wrapSlot(rot + code + 2)]) offset++;
  return [FLOODPLAIN_EDGE_GROUP, offset];
}

/**
 * The default road rule of the water shore (native defaultRoad): the riverbank sprite, refined by the canal
 * neighbours (the canal side of the water) when the view and the neighbours give a canal rule.
 * @param {{grids: object, orientation: number, selection: object, adjacent: Uint8Array}} state the shore pass state
 * @param {number} index grid index of the water tile
 * @returns {[number, number]} the sprite group and offset
 */
function defaultRoadSprite(state, index) {
  const { grids, orientation, selection, adjacent } = state;
  const bank = [RIVERBANK_GROUP, selection.frame + selection.orientationOffset];
  for (let i = 0; i < NEIGHBOUR_DELTAS.length; i++) {
    const flags = grids.terrain[index + NEIGHBOUR_DELTAS[i]];
    adjacent[i] = (flags & TERRAIN_CANAL) !== 0 && (flags & TERRAIN_WATER) === 0 ? 1 : 0;
  }
  adjacent[7] = 0;
  adjacent[5] = 0;
  adjacent[3] = 0;
  adjacent[1] = 0;
  if (countAdjacentFlags(adjacent) === 0) return bank;
  const variant = selection.orientationOffset;
  const rot = orientation;
  let code = -1;
  if (SHORE_BANK_OFFSETS.includes(variant)) {
    const slot = variant === SHORE_BANK_FIRST ? rot - 4 : variant === SHORE_BANK_SECOND ? rot - 2 : variant === SHORE_BANK_THIRD ? rot : rot + 2;
    if (!adjacent[wrapSlot(slot)]) return bank;
    code = variant === SHORE_BANK_FIRST ? 3 : variant === SHORE_BANK_SECOND ? 0 : variant === SHORE_BANK_THIRD ? 1 : 2;
  } else {
    const other = adjacent[wrapSlot(rot - 2)];
    if (other && adjacent[wrapSlot(rot - 4)]) code = 7;
    else if (other && adjacent[wrapSlot(rot)]) code = 4;
    else if (adjacent[wrapSlot(rot + 2)]) {
      if (adjacent[wrapSlot(rot)]) code = 5;
      else if (adjacent[wrapSlot(rot - 4)]) code = 6;
    }
    if (variant === SHORE_EDGE_FIRST) {
      if (adjacent[wrapSlot(rot - 4)]) code = 11;
      else if (other) code = 8;
    } else if (variant === SHORE_EDGE_SECOND) {
      if (other) code = 13;
      else if (adjacent[wrapSlot(rot)]) code = 10;
    } else if (variant === SHORE_EDGE_THIRD) {
      if (adjacent[wrapSlot(rot + 2)]) code = 12;
      else if (adjacent[wrapSlot(rot)]) code = 15;
    } else if (variant === SHORE_EDGE_FOURTH) {
      if (adjacent[wrapSlot(rot + 2)]) code = 9;
      else if (adjacent[wrapSlot(rot - 4)]) code = 14;
    }
    if (code < 0) return bank;
  }
  return [RIVERBANK_CANAL_GROUP, code];
}

/**
 * Picks the sprite of one water tile, the native MapSetWaterImage for a tile without the blood and sweep variants.
 * A floodplain water tile takes the riverbank rule for the bank orientations; other water takes the shore edge rule,
 * then the fallback: a deep-water tile takes the deep-water edge table and its deep-water group, and a shallow tile
 * takes the water group when the match gives an orientation offset, and the riverbank group otherwise.
 * @param {{grids: object, context: object | null, orientation: number, selection: object, adjacent: Uint8Array, floodTiles: Map<number, {isFloodplain: boolean}>}} state the shore pass state
 * @param {number} index grid index of the water tile
 * @returns {void}
 */
function setShoreImage(state, index) {
  const { grids, context, orientation, selection, adjacent } = state;
  const terrain = grids.terrain;
  adjacentTerrainAny(adjacent, terrain, index, TERRAIN_WATER);
  invertAdjacentFlags(adjacent);
  matchRecords(adjacent, orientation, WATER_MATCH, grids.random[index], false, selection);
  let sprite = null;
  if ((terrain[index] & TERRAIN_FLOODPLAIN) !== 0 && selection.orientationOffset >= SHORE_BANK_OFFSETS[0]) {
    sprite = [RIVERBANK_GROUP, selection.frame + selection.orientationOffset];
  } else if ((terrain[index] & TERRAIN_FLOODPLAIN) === 0) {
    sprite = shoreEdgeSprite(state, index);
  }
  if (sprite === null) sprite = shoreFallbackSprite(state, index);
  if (state.blood) sprite = bloodSprite(sprite);
  grids.images[index] = spriteImage(context, sprite);
  grids.footprints[index] &= PROPERTY_KEPT_ON_REDRAW;
  grids.edges[index] |= DRAW_TILE_FLAG;
}

/**
 * The fallback of the water shore (native fallback label): the deep-water edge table for a deep tile, and the water
 * or riverbank group for a shallow one. The deep tile on the sweep front column takes the sweep group.
 * @param {{grids: object, orientation: number, selection: object, adjacent: Uint8Array}} state the shore pass state
 * @param {number} index grid index of the water tile
 * @returns {[number, number]} the sprite group and offset
 */
function shoreFallbackSprite(state, index) {
  const { grids, orientation, selection, adjacent } = state;
  if ((grids.terrain[index] & TERRAIN_DEEP_WATER) !== 0) {
    // Native: ahead of the sweep front column, the deep tile takes the sweep group by its random frame and the view.
    if (!state.blood && sweepMatchesColumn(state.sweep, state.left)) {
      return [DEEP_WATER_SWEEP_GROUP, (grids.random[index] & 3) + Math.trunc(orientation / 2) * 4];
    }
    resetMatchRecords(DEEP_EDGE_MATCH);
    adjacentTerrainAny(adjacent, grids.terrain, index, TERRAIN_DEEP_WATER);
    invertAdjacentFlags(adjacent);
    matchRecords(adjacent, orientation, DEEP_EDGE_MATCH, grids.random[index], true, selection);
    return [DEEP_WATER_GROUP, selection.frame * DEEP_WATER_FRAME_STRIDE + selection.orientationOffset];
  }
  const group = selection.orientationOffset ? WATER_GROUP : RIVERBANK_GROUP;
  return [group, selection.frame + selection.orientationOffset];
}

/**
 * Rewrites the water shore images, the native MapRefreshWater. Each water tile without a building is recomputed for
 * itself and for each water tile of its 3x3 block, in native order (MapSetWaterImage), so that the last computation
 * wins as in the native pass. The inactive flood tiles of the flood lists decide the bank edges.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, random: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the images are 0
 * @param {number} [orientation] the surface orientation, a value from 0 to 7
 * @param {Array<{tiles: Array<{gridOffset: number, isFloodplain: boolean}>}> | undefined} [lists] the flood lists (state.flood.lists)
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] centre rectangle (native MapRefreshWater
 *   corners, clamped to the map); the whole map when null
 * @param {{countdown: number, start: number} | null} [sweep] map sweep; behind its front the water takes the blood groups
 * @returns {void}
 */
export function refreshWaterShoreImages(grids, context = null, orientation = 0, lists = undefined, rect = null, sweep = null) {
  const state = {
    grids, context, orientation, selection: createSelection(), sweep, blood: false, left: 0,
    adjacent: new Uint8Array(NEIGHBOUR_DELTAS.length), floodTiles: floodTileByIndex(lists),
  };
  const terrain = grids.terrain;
  forEachClippedRectTile(grids, rect, (centreIndex, x, y) => {
    if (!isShoreTile(terrain[centreIndex])) return;
    // The block's left column (native left = x - 1, clamped to 0) decides the blood and the sweep front of the block.
    state.left = blockLeftColumn(grids, x);
    state.blood = sweepHasPassed(sweep, state.left);
    forEachAround(grids, x, y, (index) => {
      if (isShoreTile(terrain[index])) setShoreImage(state, index);
    });
  });
}

/**
 * Tests whether a tile takes a water shore image: water without a building. A canal on water takes the water image too,
 * since the channel pass leaves water tiles alone.
 * @param {number} flags the terrain flags of the tile
 * @returns {boolean} true when the water shore pass owns the tile
 */
function isShoreTile(flags) {
  return (flags & TERRAIN_WATER) !== 0 && (flags & TERRAIN_BUILDING) === 0;
}
