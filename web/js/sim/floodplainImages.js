/**
 * Floodplain surface images of the web port: the native MapRefreshFloodplain pass of game/map/FloodplainImages.c,
 * run by MapRefreshAllTiles twice (after the empty ground and again after the dunes).
 *
 * A floodplain tile without a road, a canal or a building takes an image of the floodplain edge group (native
 * ImageGroupFloodplainEdge, 528). A tile that belongs to a flood list (the native FloodTile instance) adds the
 * list's receded-pass count and a variant: the meadow value scaled by 0.01 and then by 8 (truncated), with its low
 * bit replaced by the low bit of the random byte, times six sprites.
 *
 * The native bank table match gives the frame of the picture and leaves its result in the selection of the program
 * (imageContextMatch.js); the pass clears the orientation offset of the selection after every tile. A floodplain tile
 * matches with its diagonal neighbours cleared, which always finds a record, and every bank record has one frame, so
 * its frame is 0. The tile of a flood object that is no floodplain matches with all eight neighbours, searching the
 * table from its end, and may find no record: it then takes the frame the selection holds from the match before it.
 *
 * Blood variant: a tile that the map sweep has passed (mapSweep.js) takes the floodplain edge blood group in place of
 * the offsets 60 to 83 of the edge group. The native pass rewrites a tile once for each floodplain centre of its 3x3
 * block, and the last centre in scan order decides, by the left column of its block; the pass here runs the same loops.
 */
import { adjacentTerrainAny, CYCLE_FRAME, invertAdjacentFlags, mapImageSelection, matchRecords } from "./imageContextMatch.js";
import { BANK_MATCH } from "./surfaceMatchTables.js";
import { forEachAroundCentre, forEachClippedRectTile } from "./surfaceBounds.js";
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

/** Neighbour slots of the diagonal tiles, which the bank match of a floodplain tile clears. */
const DIAGONAL_SLOTS = Object.freeze([1, 3, 5, 7]);
/** Animation value of the reversed bank match that cycles the frame of its record (the native passes 0). */
const REVERSED_CYCLE_FRAME = 0;

/**
 * Matches a floodplain tile against the bank table and publishes the match to the selection of the program (native
 * MapSetFloodplainImage, the match part). The neighbours count when they are no floodplain. The tile of a flood object
 * that is no floodplain searches the table from its end with all eight neighbours; any other tile clears its diagonal
 * neighbours first. The native adds the water neighbours there only to pick one of the eight groups of the table, which
 * hold the same neighbour requirements, so the records of one group serve.
 * @param {{terrain: Uint32Array, orientation?: number}} grids the city grids
 * @param {number} index grid index of the tile
 * @param {{isFloodplain: boolean} | undefined} floodTile the flood tile of the grid index, when it has one
 * @param {number[]} adjacent eight-slot scratch array of the neighbours
 * @returns {void}
 */
function matchBank(grids, index, floodTile, adjacent) {
  const orientation = grids.orientation ?? 0;
  adjacentTerrainAny(adjacent, grids.terrain, index, TERRAIN_FLOODPLAIN);
  invertAdjacentFlags(adjacent);
  if (floodTile && !floodTile.isFloodplain) {
    matchRecords(adjacent, orientation, BANK_MATCH, REVERSED_CYCLE_FRAME, true, mapImageSelection);
    return;
  }
  for (const slot of DIAGONAL_SLOTS) adjacent[slot] = 0;
  matchRecords(adjacent, orientation, BANK_MATCH, CYCLE_FRAME, false, mapImageSelection);
}

/**
 * Runtime image id of the first image of a native sprite group, or 0 when no loaded library holds it.
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} group native sprite group number
 * @returns {number} runtime image id or 0
 */
function groupBase(context, group) {
  return groupRuntimeId(context, group) ?? 0;
}

/** Lookup without flood lists. */
const NO_FLOOD_TILES = Object.freeze({ tiles: new Map(), lists: new Map(), source: Object.freeze([]) });

/** Lookups of the flood lists, kept with the array that holds the lists. */
const lookupsByLists = new WeakMap();

/**
 * Maps each tile of the flood lists to its flood tile and to its list (the native floodTiles lookup and the list link of
 * a FloodTile). The lists are filled once when a map loads or turns, so the lookup is kept with them and built again only
 * when a list holds another tile array or another tile count. The flood step redraws around one tile at a time, which
 * asks for the lookup for every tile it changes.
 * @param {Array<{recedePasses: number, tiles: Array<{gridOffset: number}>}> | undefined} lists the flood lists (state.flood.lists)
 * @returns {{tiles: Map<number, object>, lists: Map<number, object>}} flood tile and flood list by grid index; read only
 */
export function floodTileLookup(lists) {
  if (!lists) return NO_FLOOD_TILES;
  const kept = lookupsByLists.get(lists);
  if (kept && kept.source.length === lists.length
    && kept.source.every((entry, i) => entry.tiles === lists[i]?.tiles && entry.count === (lists[i]?.tiles?.length ?? 0))) {
    return kept;
  }
  const tiles = new Map();
  const listOf = new Map();
  for (const list of lists) {
    for (const tile of list?.tiles ?? []) {
      tiles.set(tile.gridOffset, tile);
      listOf.set(tile.gridOffset, list);
    }
  }
  const built = { tiles, lists: listOf, source: lists.map((list) => ({ tiles: list?.tiles, count: list?.tiles?.length ?? 0 })) };
  lookupsByLists.set(lists, built);
  return built;
}

/**
 * Rewrites the images, the edge flags and the kept footprint bits of the floodplain tiles without a road, canal or
 * building, the native MapRefreshFloodplain: every floodplain tile without a building in the rectangle is a centre, and
 * a centre inside the diamond rewrites the tiles of its 3x3 block (MapSetFloodplainImage), tiles outside the diamond
 * included. A tile reached by several centres is written by each of them; the last one decides its blood variant.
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
  const bloodBase = groupBase(context, FLOODPLAIN_EDGE_BLOOD_GROUP);
  const { tiles: tileOf, lists: listOf } = floodTileLookup(lists);
  const selection = mapImageSelection;
  const adjacent = [0, 0, 0, 0, 0, 0, 0, 0];
  const sweeping = !!sweep && sweep.countdown > 0;
  forEachClippedRectTile(grids, rect, (centre, x, y) => {
    const flags = grids.terrain[centre];
    if ((flags & TERRAIN_FLOODPLAIN) === 0 || (flags & TERRAIN_BUILDING) !== 0) return;
    // The left column of the centre's block decides the blood of every tile the centre rewrites.
    const blood = sweeping && sweepHasPassed(sweep, blockLeftColumn(grids, x));
    forEachAroundCentre(grids, x, y, (index) => {
      const terrain = grids.terrain[index];
      if ((terrain & TERRAIN_FLOODPLAIN) === 0 || (terrain & (TERRAIN_BUILDING | TERRAIN_ROAD | TERRAIN_CANAL)) !== 0) return;
      matchBank(grids, index, tileOf.get(index), adjacent);
      let sprite = edgeBase + selection.frame;
      selection.orientationOffset = 0;
      const list = listOf.get(index);
      if (list && edgeBase !== 0) {
        const scaled = Math.trunc(grids.meadow[index] * BANK_FIRST_SCALE * BANK_SECOND_SCALE);
        const variant = (scaled & ~1) | (grids.random[index] & 1);
        sprite += list.recedePasses + variant * VARIANT_STRIDE;
      }
      if (blood && edgeBase !== 0) {
        const offset = sprite - edgeBase;
        if (offset >= BLOOD_OFFSET_FIRST && offset <= BLOOD_OFFSET_LAST && bloodBase !== 0) sprite = bloodBase + offset - BLOOD_OFFSET_FIRST;
      }
      grids.images[index] = edgeBase === 0 ? 0 : sprite;
      grids.edges[index] |= EDGE_FLAG_DRAWN;
      grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
      if (grids.canalWater) grids.canalWater[index] = 0;
    });
  });
}
