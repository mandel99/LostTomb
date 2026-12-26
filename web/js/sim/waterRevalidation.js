/**
 * Water revalidation after a pyramid part is removed (native MapRevalidateWaterImages of game/map/MoistureRebuild.c): the
 * floodplain is normalized over the whole map (MapNormalizeFloodplainAll, game/map/FloodplainNormalize.c), the fertility
 * and groundwater flags are rebuilt (MapRebuildFertility with MapNearestTerrainRing, MapFertilityAtDistance and
 * MapAdjustMoistureNeighbors) and the deep water flags are updated (MapUpdateDeepwater, deepWater.js).
 * The native normalization redraws a small region around each tile it changes (MapRefreshPaintedRegion); the port records
 * that a tile changed and redraws the surface once through state.surfaceRefresh after the normalization.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { updateDeepWater } from "./deepWater.js";
import { scenarioClimate } from "./animalTerrain.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { mapImageSelection, matchRecords } from "./imageContextMatch.js";
import { FLOODPLAIN_EDGE_MATCH } from "./surfaceMatchTables.js";
import { ringTerrainScore } from "./desirability.js";
import { x87TruncatedProduct } from "./x87Product.js";

/** Fertility region scales of MapFertilityRefreshRegion (native floodScale, scoreScale, imageScale and finalScale). */
const FLOOD_SCALE = 0.03333333333333333;
const SCORE_SCALE = 0.11;
const IMAGE_SCALE = 0.08333333333333333;
const FINAL_SCALE = 99;
/** Outer ring of the meadow score of a meadow tile that has no flood tile (native MapRingMeadowScore with 4 rings). */
const MEADOW_SCORE_RINGS = 4;

/** Terrain bits (native TerrainFlagWater, Groundwater, Meadow, Floodplain, Marshland, OutsideMap, MonumentFloor). */
const TERRAIN_WATER = 4;
const TERRAIN_GROUNDWATER = 128;
const TERRAIN_MEADOW = 2048;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_MARSHLAND = 262144;
const TERRAIN_OUTSIDE_MAP = 524288;
const TERRAIN_MONUMENT_FLOOR = 1073741824;
/** Surface kind bits and the floodplain obstacle bits (native TerrainMaskSurfaceKinds, TerrainMaskFloodplainObstacle). */
const TERRAIN_MASK_SURFACE_KINDS = 1714751871;
const TERRAIN_MASK_FLOODPLAIN_OBSTACLE = 573839923;
/** Water or marshland (native TerrainMaskWaterMarshland). */
const TERRAIN_WATER_MARSHLAND = TERRAIN_WATER | TERRAIN_MARSHLAND;
/** Fertility scale of MapFertilityAtDistance (native 96.0) and the full fertility value. */
const FERTILITY_SCALE = 96;
const FULL_FERTILITY = 100;
/** Water search limits by climate (native 46 for climate 0, 8 for climate 2, else 16) and the floodplain search limit. */
const FLOODPLAIN_SEARCH = 8;
/** Moisture neighbour offsets (native delta table of MapAdjustMoistureNeighbors). */
const MOISTURE_DELTAS = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Least-connected neighbour offsets (native MapTerrainLeastConnectedNeighbor delta table). */
const LEAST_DELTAS = Object.freeze([-228, 1, 228, -1, -227, 229, 227, -229]);
/** All eight neighbour offsets of MapTerrainCountNeighboursWith. */
const ALL_DELTAS = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** The orientation the floodplain edge table is matched at (native floodplainEdges, OrientationTop) and its full value. */
const ORIENTATION_TOP = 0;
const FULL_EDGE_VARIANT = 14;
const WET_VARIANT_FLAG = 128;

/**
 * Map geometry of the state: grid index of map tile (0, 0) and the map size.
 * @param {Object} state city state with gridStart, mapWidth and mapHeight
 * @returns {{origin: number, width: number, height: number}} the geometry
 */
export function geometryOf(state) {
  return { origin: state.gridStart ?? 0, width: state.mapWidth ?? MAP_SIDE, height: state.mapHeight ?? MAP_SIDE };
}

/**
 * Runs the water revalidation (native MapRevalidateWaterImages).
 * @param {Object} state city state with grids, gridStart, mapWidth, mapHeight, scenarioMetadata and the flood lists
 * @returns {void}
 */
export function revalidateWaterImages(state) {
  const grids = state.grids;
  if (!grids?.terrain) return;
  const map = geometryOf(state);
  if (normalizeFloodplainAll(grids.terrain, map)) state.surfaceRefresh?.(state);
  grids.fertility ??= new Uint8Array(grids.terrain.length);
  rebuildFertility(state, 0, 0, map.width - 1, map.height - 1);
  updateDeepWater(grids.terrain, map, 0, 0, map.width - 1, map.height - 1);
}

/**
 * Whether one of the four corners of a tile has no masked tile among its three neighbours (native
 * MapTerrainMaskHasOpenCorner); with checkOpposite a masked opposite diagonal pair answers no first.
 * @param {Uint32Array} terrain the terrain grid
 * @param {number} tile grid index
 * @param {number} mask terrain bits
 * @param {boolean} checkOpposite whether the opposite diagonals are tested
 * @returns {boolean} true when a corner is open
 */
function hasOpenCorner(terrain, tile, mask, checkOpposite) {
  const nw = terrain[tile - 229];
  const n = terrain[tile - 228];
  const ne = terrain[tile - 227];
  const w = terrain[tile - 1];
  const e = terrain[tile + 1];
  const sw = terrain[tile + 227];
  const s = terrain[tile + 228];
  const se = terrain[tile + 229];
  if (checkOpposite) {
    if ((mask & nw & se) !== 0) return false;
    if ((mask & ne & sw) !== 0) return false;
  }
  if ((mask & (nw | w | n)) === 0) return true;
  if ((mask & (ne | e | n)) === 0) return true;
  if ((mask & (sw | s | w)) === 0) return true;
  return (mask & (se | s | e)) === 0;
}

/**
 * Offset of the masked neighbour with the fewest masked neighbours of its own (native MapTerrainLeastConnectedNeighbor);
 * 0 when the tile has an open corner or no masked neighbour.
 * @param {Uint32Array} terrain the terrain grid
 * @param {number} tile grid index
 * @param {number} mask terrain bits
 * @returns {number} the neighbour offset, or 0
 */
function leastConnectedNeighbour(terrain, tile, mask) {
  if (hasOpenCorner(terrain, tile, mask, true)) return 0;
  let best = 0;
  let result = 0;
  for (const delta of LEAST_DELTAS) {
    const at = tile + delta;
    let count = 0;
    for (const around of ALL_DELTAS) if ((terrain[at + around] & mask) !== 0) count += 1;
    const score = 8 - count;
    if ((terrain[at] & mask) !== 0 && score > best) {
      best = score;
      result = delta;
    }
  }
  return result;
}

/**
 * Clamped corners of the 3x3 block around a map tile (the bounds of MapExtendFloodplain and MapRemoveBlockedFloodplain:
 * the right and bottom clamp against the width and height themselves).
 * @param {{width: number, height: number}} map the map size
 * @param {number} x map column
 * @param {number} y map row
 * @returns {{left: number, top: number, right: number, bottom: number}} the corners, inclusive
 */
function blockAround(map, x, y) {
  return {
    left: Math.max(x - 1, 0), top: Math.max(y - 1, 0),
    right: Math.min(map.width, x + 1), bottom: Math.min(map.height, y + 1),
  };
}

/**
 * Spreads the floodplain over the tiles around a floodplain tile that have no open floodplain or water corner (native
 * MapExtendFloodplain).
 * @param {Uint32Array} terrain the terrain grid
 * @param {{origin: number, width: number, height: number, changed?: (x: number, y: number, radius: number) => void}} map the
 *   map geometry; `changed` is told each region that the native function redraws (MapRefreshPaintedRegion)
 * @param {number} x map column
 * @param {number} y map row
 * @returns {boolean} true when a tile changed
 */
export function extendFloodplain(terrain, map, x, y) {
  const b = blockAround(map, x, y);
  let changed = false;
  for (let row = b.top; row <= b.bottom; row++) {
    for (let col = b.left; col <= b.right; col++) {
      const cell = map.origin + row * MAP_SIDE + col;
      const flags = terrain[cell];
      if ((flags & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) !== 0) continue;
      if (hasOpenCorner(terrain, cell, TERRAIN_WATER | TERRAIN_FLOODPLAIN, true)) continue;
      terrain[cell] = ((flags & (~TERRAIN_MASK_SURFACE_KINDS | TERRAIN_FLOODPLAIN | TERRAIN_MONUMENT_FLOOR)) | TERRAIN_FLOODPLAIN) >>> 0;
      changed = true;
      map.changed?.(col, row, 2);
      extendFloodplain(terrain, map, col, row);
    }
  }
  return changed;
}

/**
 * Removes the floodplain around an obstacle tile, spreading through the floodplain obstacles (native
 * MapRemoveBlockedFloodplain).
 * @param {Uint32Array} terrain the terrain grid
 * @param {Object} map the map geometry
 * @param {number} x map column
 * @param {number} y map row
 * @returns {boolean} true when a tile changed
 */
export function removeBlockedFloodplain(terrain, map, x, y) {
  const b = blockAround(map, x, y);
  let changed = false;
  for (let row = b.top; row <= b.bottom; row++) {
    for (let col = b.left; col <= b.right; col++) {
      const cell = map.origin + row * MAP_SIDE + col;
      const flags = terrain[cell];
      if ((flags & TERRAIN_FLOODPLAIN) === 0) continue;
      terrain[cell] = (flags & ~TERRAIN_FLOODPLAIN) >>> 0;
      changed = true;
      map.changed?.(col, row, 1);
      if ((terrain[cell] & TERRAIN_MASK_FLOODPLAIN_OBSTACLE) !== 0) removeBlockedFloodplain(terrain, map, col, row);
    }
  }
  return changed;
}

/**
 * Trims floodplain spurs around a tile without floodplain that is enclosed by floodplain (native MapTrimFloodplainSpurs):
 * the least connected floodplain neighbour becomes groundwater until no such neighbour is left.
 * @param {Uint32Array} terrain the terrain grid
 * @param {Object} map the map geometry
 * @param {number} x map column
 * @param {number} y map row
 * @returns {boolean} true when a tile changed
 */
export function trimFloodplainSpurs(terrain, map, x, y) {
  const cell = map.origin + y * MAP_SIDE + x;
  if ((terrain[cell] & TERRAIN_FLOODPLAIN) !== 0) return false;
  let direction = leastConnectedNeighbour(terrain, cell, TERRAIN_FLOODPLAIN);
  if (!direction) return false;
  do {
    const next = cell + direction;
    terrain[next] = ((terrain[next] & ~TERRAIN_FLOODPLAIN) | TERRAIN_GROUNDWATER) >>> 0;
    const relative = next - map.origin;
    const column = relative % MAP_SIDE;
    const row = Math.trunc(relative / MAP_SIDE);
    trimFloodplainSpurs(terrain, map, column, row);
    map.changed?.(column, row, 1);
    direction = leastConnectedNeighbour(terrain, cell, TERRAIN_FLOODPLAIN);
  } while (direction);
  return true;
}

/**
 * Normalizes the floodplain of the whole map (native MapNormalizeFloodplainAll and MapNormalizeFloodplainRegion).
 * @param {Uint32Array} terrain the terrain grid
 * @param {Object} map the map geometry
 * @returns {boolean} true when a tile changed
 */
export function normalizeFloodplainAll(terrain, map) {
  let changed = false;
  for (let row = 0; row <= map.height - 1; row++) {
    for (let col = 0; col <= map.width - 1; col++) {
      const flags = terrain[map.origin + row * MAP_SIDE + col];
      if ((flags & TERRAIN_WATER) !== 0) continue;
      if ((flags & TERRAIN_FLOODPLAIN) !== 0) changed = extendFloodplain(terrain, map, col, row) || changed;
      else if ((flags & TERRAIN_MASK_FLOODPLAIN_OBSTACLE) !== 0) changed = removeBlockedFloodplain(terrain, map, col, row) || changed;
      else changed = trimFloodplainSpurs(terrain, map, col, row) || changed;
    }
  }
  return changed;
}

/**
 * Distance to the nearest ring tile with a masked terrain bit (native MapNearestTerrainRing): rings grow clockwise from
 * radius 1; the map bounds are inclusive and tiles outside the map are skipped.
 * @param {Uint32Array} terrain the terrain grid
 * @param {Object} map the map geometry
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} mask terrain bits
 * @param {number} radiusLimit first radius not searched
 * @returns {number} the radius found, or -1
 */
function nearestTerrainRing(terrain, map, x, y, mask, radiusLimit) {
  let radius = 1;
  let steps = 8;
  let top = y - 1;
  let result = -1;
  if (radiusLimit <= 1) return -1;
  let row = map.origin + y * MAP_SIDE - MAP_SIDE;
  const dx = x - y;
  do {
    if (result >= 0) return result;
    let cx = dx + top;
    let cy = top;
    let offset = row;
    const side = steps / 4;
    for (let i = 0; i < steps; i++) {
      switch (Math.trunc(i / side)) {
        case 0: cx += 1; break;
        case 1: offset += MAP_SIDE; cy += 1; break;
        case 2: cx -= 1; break;
        default: offset -= MAP_SIDE; cy -= 1; break;
      }
      if (cx >= 0 && cx <= map.width && cy >= 0 && cy <= map.height) {
        const flags = terrain[offset + cx];
        if ((flags & mask) !== 0 && (flags & TERRAIN_OUTSIDE_MAP) === 0) {
          result = radius;
          break;
        }
      }
    }
    row -= MAP_SIDE;
    top -= 1;
    steps += 8;
    radius += 1;
  } while (radius < radiusLimit);
  return result;
}

/**
 * Fertility at a distance from water or floodplain (native MapFertilityAtDistance): (limit - distance) clamped to
 * 0..limit, over the limit raised to at least 12, times 96, truncated, minus one. Integer division gives the native
 * extended-precision result for every argument the rebuild passes.
 * @param {number} distance the distance
 * @param {number} limit the search limit
 * @returns {number} the fertility
 */
function fertilityAtDistance(distance, limit) {
  const positive = Math.max(limit - distance, 0);
  const numerator = Math.min(limit, positive);
  const denominator = Math.max(limit, 12);
  return Math.trunc((numerator * FERTILITY_SCALE) / denominator) - 1;
}

/**
 * Rebuilds the fertility and groundwater flags of a map rectangle (native MapRebuildFertility): water, floodplain and
 * marshland tiles have none; other tiles take the fertility of the nearest water (within the climate limit) or
 * floodplain and marshland (within 8); then each groundwater tile whose moisture neighbours agree loses its meadow and
 * takes the floodplain edge variant of its moisture pattern.
 * @param {Object} state city state with grids, scenarioMetadata and the flood lists
 * @param {number} leftIn left map column
 * @param {number} topIn top map row
 * @param {number} rightIn right map column
 * @param {number} bottomIn bottom map row
 * @returns {void}
 */
export function rebuildFertility(state, leftIn, topIn, rightIn, bottomIn) {
  const grids = state.grids;
  const terrain = grids.terrain;
  const fertility = grids.fertility;
  const map = geometryOf(state);
  const left = Math.max(leftIn, 0);
  const top = Math.max(topIn, 0);
  const right = Math.min(rightIn, map.width - 1);
  const bottom = Math.min(bottomIn, map.height - 1);
  const climate = scenarioClimate(state);
  const limit = climate === 0 ? 46 : climate === 2 ? 8 : 16;
  for (let row = top; row <= bottom; row++) {
    for (let col = left; col <= right; col++) {
      const cell = map.origin + row * MAP_SIDE + col;
      const flags = terrain[cell];
      if ((flags & (TERRAIN_WATER | TERRAIN_FLOODPLAIN | TERRAIN_MARSHLAND)) !== 0) {
        fertility[cell] = 0;
        terrain[cell] = (flags & ~TERRAIN_GROUNDWATER) >>> 0;
        continue;
      }
      let water = nearestTerrainRing(terrain, map, col, row, TERRAIN_WATER, limit);
      const high = nearestTerrainRing(terrain, map, col, row, TERRAIN_FLOODPLAIN | TERRAIN_MARSHLAND, FLOODPLAIN_SEARCH);
      if (water < 0 && high < 0) {
        terrain[cell] = (terrain[cell] & ~TERRAIN_GROUNDWATER) >>> 0;
        fertility[cell] = 0;
        continue;
      }
      let a = 0;
      if (water >= 0) {
        const threshold = limit - 12;
        const v = water - threshold + 1;
        let denominator = limit;
        if (water < threshold) water = 0;
        else if (v >= 0) {
          water = v;
          denominator = 12;
        }
        a = fertilityAtDistance(Math.max(water - 1, 0), denominator);
      }
      let b = high < 0 ? 0 : fertilityAtDistance(Math.max(high - 1, 0), FLOODPLAIN_SEARCH);
      if (a > b) b = a;
      if (b < 1) b = 1;
      terrain[cell] = (terrain[cell] | TERRAIN_GROUNDWATER) >>> 0;
      fertility[cell] = b & 255;
    }
  }
  const objects = inactiveFloodTiles(state);
  const adjacent = [0, 0, 0, 0, 0, 0, 0, 0];
  // A tile that matches no record takes the offset the program's selection holds from the match before it.
  const selection = mapImageSelection;
  for (let row = top; row <= bottom; row++) {
    for (let col = left; col <= right; col++) {
      const cell = map.origin + row * MAP_SIDE + col;
      if ((terrain[cell] & TERRAIN_GROUNDWATER) === 0) continue;
      if (adjustMoistureNeighbours(terrain, fertility, objects, cell, adjacent) === 0) continue;
      terrain[cell] = (terrain[cell] & ~TERRAIN_MEADOW) >>> 0;
      matchRecords(adjacent, ORIENTATION_TOP, FLOODPLAIN_EDGE_MATCH, -1, false, selection);
      const variant = selection.orientationOffset;
      fertility[cell] = variant === FULL_EDGE_VARIANT ? FULL_FERTILITY : (variant | WET_VARIANT_FLAG) & 255;
    }
  }
}

/**
 * Flood tiles of the state keyed by grid index (the native floodTiles grid of MapFertilityRefreshRegion).
 * @param {Object} state city state with the flood lists
 * @returns {Map<number, Object>} the flood tile at each grid index
 */
function floodTilesByOffset(state) {
  const tiles = new Map();
  const lists = state.flood?.lists ?? state.floodLists;
  if (!lists) return tiles;
  for (const list of lists) for (const tile of list?.tiles ?? []) tiles.set(tile.gridOffset, tile);
  return tiles;
}

/**
 * Redraws the fertility of a map rectangle (native MapFertilityRefreshRegion, also the callback of
 * MapFertilityRefreshRegionCallback). A floodplain tile takes its depth times the flood scale; another flood tile takes
 * none; a meadow tile without a flood tile takes a meadow image from its ring score (written to grids.images from the
 * image base) and the fertility of that image. The native cursor word is a debugging aid and is not kept. Then the
 * surface passes of the rectangle run, meadow only when asked (native MapRefreshMeadow, MapRefreshFloodplain,
 * MapRefreshRoadRegion and MapRefreshWater), through options.refreshSurface.
 * The products are the truncated double products of x87Product.js; the meadow score sums use binary64 (see
 * ringTerrainScore).
 * @param {Object} state city state with grids, mapWidth, mapHeight, gridStart and the flood lists
 * @param {number} x0In left column
 * @param {number} y0In top row
 * @param {number} x1In right column
 * @param {number} y1In bottom row
 * @param {boolean} meadow whether the meadow pass runs
 * @param {{imageBase?: number, refreshSurface?: (state: Object, rect: Object, meadow: boolean) => void}} [options]
 *   imageBase: native *imageBase, the runtime image id the meadow image index is added to; refreshSurface: the surface
 *   passes of the rectangle
 * @returns {void}
 */
export function refreshFertilityRegion(state, x0In, y0In, x1In, y1In, meadow, options = {}) {
  const grids = state.grids;
  const map = geometryOf(state);
  const x0 = Math.max(x0In, 0);
  const y0 = Math.max(y0In, 0);
  const x1 = Math.min(x1In, map.width - 1);
  const y1 = Math.min(y1In, map.height - 1);
  const floods = floodTilesByOffset(state);
  grids.meadow ??= new Uint8Array(grids.terrain.length);
  for (let y = y0; y <= y1; y++) {
    for (let x = x0; x <= x1; x++) {
      const tile = map.origin + y * MAP_SIDE + x;
      const flood = floods.get(tile);
      let value = 0;
      if (flood) {
        if (flood.isFloodplain) value = x87TruncatedProduct(flood.depth, FLOOD_SCALE, FINAL_SCALE);
      } else if ((grids.terrain[tile] & TERRAIN_MEADOW) !== 0) {
        const score = ringTerrainScore(grids.terrain, map, x, y, MEADOW_SCORE_RINGS, TERRAIN_MEADOW);
        const image = x87TruncatedProduct(score, SCORE_SCALE, 1);
        grids.images[tile] = ((options.imageBase ?? 0) + image) >>> 0;
        value = x87TruncatedProduct(image + 1, IMAGE_SCALE, FINAL_SCALE);
      }
      grids.meadow[tile] = value & 255;
    }
  }
  options.refreshSurface?.(state, { left: x0, top: y0, right: x1, bottom: y1 }, meadow);
}

/**
 * Redraws the fertility of the whole map (native MapFertilityRefreshAll): the region refresh over every tile with the
 * meadow pass on.
 * @param {Object} state city state with grids, mapWidth, mapHeight, gridStart and the flood lists
 * @param {{imageBase?: number, refreshSurface?: (state: Object, rect: Object, meadow: boolean) => void}} [options] as for
 *   refreshFertilityRegion
 * @returns {void}
 */
export function refreshFertilityAll(state, options = {}) {
  const map = geometryOf(state);
  refreshFertilityRegion(state, 0, 0, map.width - 1, map.height - 1, true, options);
}

/**
 * Whether a flood object that is not floodplain stands on a tile (native MapObjectBlocks).
 * @param {Set<number>} objects grid indexes of the flood objects that are not floodplain
 * @param {number} tile grid index
 * @returns {boolean} true when it does
 */
function objectBlocks(objects, tile) {
  return objects.has(tile);
}

/**
 * Whether opposite neighbours of a tile both hold such a flood object (native MapMoistureFloodObjectsAround).
 * @param {Set<number>} objects grid indexes of the flood objects that are not floodplain
 * @param {number} tile grid index
 * @returns {boolean} true when they do
 */
function floodObjectsAround(objects, tile) {
  if (objectBlocks(objects, tile - MAP_SIDE) && objectBlocks(objects, tile + MAP_SIDE)) return true;
  return objectBlocks(objects, tile - 1) && objectBlocks(objects, tile + 1);
}

/**
 * Whether opposite neighbours of a tile both carry a terrain bit (native MapOppositePairHasMask).
 * @param {Uint32Array} terrain the terrain grid
 * @param {number} offset grid index
 * @param {number} mask terrain bits
 * @returns {boolean} true when they do
 */
function oppositePairHasMask(terrain, offset, mask) {
  if ((terrain[offset - MAP_SIDE] & mask) !== 0 && (terrain[offset + MAP_SIDE] & mask) !== 0) return true;
  return (terrain[offset - 1] & mask) !== 0 && (terrain[offset + 1] & mask) !== 0;
}

/**
 * Moisture of a tile, or 100 between water or flood objects (native MapMoistureOrWet).
 * @param {Uint32Array} terrain the terrain grid
 * @param {Set<number>} objects grid indexes of the flood objects that are not floodplain
 * @param {Uint8Array} moisture the fertility grid
 * @param {number} tile grid index
 * @returns {number} the moisture
 */
function moistureOrWet(terrain, objects, moisture, tile) {
  if (oppositePairHasMask(terrain, tile, TERRAIN_WATER) || floodObjectsAround(objects, tile)) return FULL_FERTILITY;
  return moisture[tile];
}

/**
 * Moisture of a neighbour bounded for the moisture pattern (native BoundedGrowth): a flood object, water or marshland
 * counts as full; a wet variant (128 and above) counts as none.
 * @param {Uint32Array} terrain the terrain grid
 * @param {Set<number>} objects grid indexes of the flood objects that are not floodplain
 * @param {number} cell grid index
 * @param {number} value the moisture
 * @returns {number} the bounded moisture
 */
function boundedGrowth(terrain, objects, cell, value) {
  if (objects.has(cell)) return FULL_FERTILITY;
  if ((terrain[cell] & TERRAIN_WATER_MARSHLAND) !== 0) return FULL_FERTILITY;
  return value < 128 ? value : 0;
}

/**
 * Moisture of a neighbour as the moisture pattern sees it (native MapMoistureNeighbourShade): a flood object or a water
 * or marshland tile is full, otherwise the moisture of the tile (MapMoistureOrWet) when below 128, else none.
 * @param {Uint32Array} terrain the terrain grid
 * @param {Set<number>} objects grid indexes of the flood objects that are not floodplain
 * @param {Uint8Array} fertility the fertility grid
 * @param {number} target grid index of the neighbour
 * @returns {number} the shade from 0 to 100
 */
function moistureNeighbourShade(terrain, objects, fertility, target) {
  const shade = moistureOrWet(terrain, objects, fertility, target);
  if (objectBlocks(objects, target) || (terrain[target] & TERRAIN_WATER_MARSHLAND) !== 0) return FULL_FERTILITY;
  return shade < 128 ? shade : 0;
}

/**
 * Fills the moisture pattern of a groundwater tile and counts its full neighbours (native MapAdjustMoistureNeighbors):
 * a tile between water or flood objects, or with a fertility of 100, is full and counts none; a fertility above 90 or
 * at most 40 counts none either.
 * @param {Uint32Array} terrain the terrain grid
 * @param {Uint8Array} fertility the fertility grid
 * @param {Set<number>} objects grid indexes of the flood objects that are not floodplain
 * @param {number} cell grid index
 * @param {number[]} adjacent the eight-slot pattern, written
 * @returns {number} the count of full neighbours
 */
function adjustMoistureNeighbours(terrain, fertility, objects, cell, adjacent) {
  if (((terrain[cell - MAP_SIDE] & 255) & TERRAIN_WATER) !== 0 && ((terrain[cell + MAP_SIDE] & 255) & TERRAIN_WATER) !== 0) {
    fertility[cell] = FULL_FERTILITY;
    return 0;
  }
  if (((terrain[cell - 1] & 255) & TERRAIN_WATER) !== 0 && ((terrain[cell + 1] & 255) & TERRAIN_WATER) !== 0) {
    fertility[cell] = FULL_FERTILITY;
    return 0;
  }
  if (floodObjectsAround(objects, cell)) {
    fertility[cell] = FULL_FERTILITY;
    return 0;
  }
  const level = fertility[cell];
  if (level > 90 || level <= 40) {
    if (level === FULL_FERTILITY) fertility[cell] = FULL_FERTILITY;
    return 0;
  }
  for (let i = 0; i < 4; i++) {
    const n = cell + MOISTURE_DELTAS[i];
    let value = oppositePairHasMask(terrain, n, TERRAIN_WATER) || floodObjectsAround(objects, n) ? FULL_FERTILITY : fertility[n];
    value = boundedGrowth(terrain, objects, n, value);
    adjacent[i] = value === FULL_FERTILITY ? 1 : 0;
  }
  for (let i = 4; i < 7; i++) {
    const n = cell + MOISTURE_DELTAS[i];
    const value = boundedGrowth(terrain, objects, n, moistureOrWet(terrain, objects, fertility, n));
    adjacent[i] = value === FULL_FERTILITY ? 1 : 0;
  }
  // Native MapMoistureNeighbourShade on the north-west neighbour.
  const value = moistureNeighbourShade(terrain, objects, fertility, cell - 229);
  adjacent[7] = value === FULL_FERTILITY ? 1 : 0;
  let count = 0;
  for (const flag of adjacent) if (flag !== 0) count += 1;
  return count;
}
