/**
 * Floodplain surface images of the web port: the native MapRefreshFloodplain pass of game/map/FloodplainImages.c,
 * run by MapRefreshAllTiles twice (after the empty ground and again after the dunes).
 *
 * A floodplain tile without a road, a canal or a building takes an image of the floodplain edge group (native
 * ImageGroupFloodplainEdge, 528). A tile that belongs to a flood list (the native FloodTile instance) adds the
 * list's receded-pass count and a variant: the meadow value scaled by 0.01 and then by 8 (truncated), with its low
 * bit replaced by the low bit of the random byte, times six sprites.
 *
 * The native bank table match (the neighbour pattern of the water and floodplain flags) only sets the animation
 * frame, which is always zero for the bank records, and an orientation offset, which the pass zeroes before use.
 * The image therefore does not depend on the neighbours or on the view orientation, so the match is skipped (it has no effect).
 *
 * Blood variant: a tile that the map sweep has passed (mapSweep.js) takes the floodplain edge blood group in place of
 * the offsets 60 to 83 of the edge group. The native pass rewrites a tile once for each floodplain centre of its 3x3
 * block, and the last centre in scan order decides, by the left column of its block.
 */
import { forEachAroundCentre, forEachClippedRectTile, forEachRectTile, neighbourhoodMask } from "./surfaceBounds.js";
import { blockLeftColumn, sweepHasPassed } from "./mapSweep.js";
import { groupRuntimeId } from "./buildingImages.js";

/** Native sprite group of the floodplain edge images (ImageGroupFloodplainEdge). */
export const FLOODPLAIN_EDGE_GROUP = 528;

/** Native sprite group of the floodplain edge images on blood water (ImageGroupFloodplainEdgeBlood). */
export const FLOODPLAIN_EDGE_BLOOD_GROUP = 720;
/** Offsets of the floodplain edge group that the blood group replaces (native range 60 to 83). */
const BLOOD_OFFSET_FIRST = 60;
const BLOOD_OFFSET_LAST = 83;

/** Terrain bits that take no floodplain image: a building, a road, a canal (native TerrainFlagBuilding, Road, Canal). */
const TERRAIN_BUILDING = 8;
const TERRAIN_ROAD = 64;
const TERRAIN_CANAL = 256;

/** Terrain bit of a floodplain tile (native TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;

/** Footprint bits that the pass keeps (native propertyFlags & 240). */
const FOOTPRINT_KEPT_BITS = 240;

/** Edge flag that marks a tile as drawn (native edgeFlags | 64). */
const EDGE_FLAG_DRAWN = 64;

/** Scale of the meadow value to the variant, applied as value * first * second (native bankFirstScale, bankSecondScale). */
const BANK_FIRST_SCALE = 0.01;
const BANK_SECOND_SCALE = 8;

/** Sprites per variant step of the floodplain edge group (native variant * 6). */
const VARIANT_STRIDE = 6;

/**
 * Runtime image id of the first image of a native sprite group, or 0 when no loaded library holds it.
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} group native sprite group number
 * @returns {number} runtime image id or 0
 */
function groupBase(context, group) {
  return groupRuntimeId(context, group) ?? 0;
}

/**
 * Maps each tile of the flood lists to its list, the native floodTiles lookup.
 * @param {Array<{recedePasses: number, tiles: Array<{gridOffset: number}>}> | undefined} lists the 30 flood lists
 * @returns {Map<number, {recedePasses: number}>} list by grid offset of its tiles
 */
function floodListByTile(lists) {
  const byTile = new Map();
  for (const list of lists ?? []) {
    for (const tile of list?.tiles ?? []) byTile.set(tile.gridOffset, list);
  }
  return byTile;
}

/**
 * Rewrites the images, the edge flags and the kept footprint bits of every floodplain tile without a road,
 * canal or building, the native MapRefreshFloodplain. Each tile is computed once; the native pass recomputes a
 * tile for each neighbour that is a floodplain tile, with the same result.
 * @param {{images: Uint32Array, terrain: Uint32Array, footprints: Uint8Array, edges: Uint8Array, random: Uint8Array, meadow: Uint8Array}} grids the city grids
 * @param {object | null} context game context with imageTags and runtimeImages; without it the images are 0
 * @param {Array<{recedePasses: number, tiles: Array<{gridOffset: number}>}> | undefined} lists the flood lists (state.flood.lists)
 * @param {{countdown: number, start: number} | null} [sweep] map sweep; behind its front the edge blood group is used
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] grid corners of the centres (native
 *   MapRefreshFloodplain over a rectangle, clamped to the map); the whole map when null
 * @returns {void}
 */
export function refreshFloodplainImages(grids, context = null, lists = undefined, sweep = null, rect = null) {
  const edgeBase = groupBase(context, FLOODPLAIN_EDGE_GROUP);
  const byTile = floodListByTile(lists);
  // MapRefreshFloodplain starts at each floodplain tile without a building; MapSetFloodplainImage rewrites the 3x3 block
  // of a centre inside the diamond (floodplain tiles without building, road or canal), outside tiles of the block included.
  const isCentre = (index) => (grids.terrain[index] & TERRAIN_FLOODPLAIN) !== 0 && (grids.terrain[index] & TERRAIN_BUILDING) === 0;
  const reached = neighbourhoodMask(grids, isCentre, rect);
  // The block left column of the last centre that rewrites each tile (only needed while the sweep runs).
  let blockLeft = null;
  if (sweep && sweep.countdown > 0) {
    blockLeft = new Int16Array(reached.length);
    forEachClippedRectTile(grids, rect, (index, x, y) => {
      if (!isCentre(index)) return;
      const left = blockLeftColumn(grids, x);
      forEachAroundCentre(grids, x, y, (at) => {
        blockLeft[at] = left;
      });
    });
  }
  forEachRectTile(grids, (index) => {
    const terrain = grids.terrain[index];
    if (reached[index] === 0) return;
    if ((terrain & TERRAIN_FLOODPLAIN) === 0 || (terrain & (TERRAIN_BUILDING | TERRAIN_ROAD | TERRAIN_CANAL)) !== 0) return;
    let sprite = edgeBase;
    const list = byTile.get(index);
    if (list && edgeBase !== 0) {
      const scaled = Math.trunc(grids.meadow[index] * BANK_FIRST_SCALE * BANK_SECOND_SCALE);
      const variant = (scaled & ~1) | (grids.random[index] & 1);
      sprite += list.recedePasses + variant * VARIANT_STRIDE;
    }
    if (blockLeft !== null && edgeBase !== 0 && sweepHasPassed(sweep, blockLeft[index])) {
      const offset = sprite - edgeBase;
      const bloodBase = groupBase(context, FLOODPLAIN_EDGE_BLOOD_GROUP);
      if (offset >= BLOOD_OFFSET_FIRST && offset <= BLOOD_OFFSET_LAST && bloodBase !== 0) sprite = bloodBase + offset - BLOOD_OFFSET_FIRST;
    }
    grids.images[index] = edgeBase === 0 ? 0 : sprite;
    grids.edges[index] |= EDGE_FLAG_DRAWN;
    grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
    if (grids.canalWater) grids.canalWater[index] = 0;
  });
}
