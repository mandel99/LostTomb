/**
 * Water lift propagation and canal water of the web port, ported from WaterLiftPropagationRebuild
 * (game/map/WaterLiftPropagation.c, tick phase 27), MapWaterLiftHasIntake (game/map/WaterBuildingImages.c),
 * MapWaterSupplyClearCanals (game/map/TerrainQueries.c) and MapWaterDetermineOrientationSize2
 * (game/map/ConstructionFootprint.c, placement only). Grid indices are gridStart + y * 228 + x; the water lift
 * records keep the grid index in gridOffset and the map coordinates in x and y. The canal water byte (grids.canalWater)
 * is set by the canal walk and cleared on dry canals; the lift image update (MapUpdateWaterLiftImage) writes the full or
 * empty lift images over the 2x2 footprint. Not ported: the water supply image update (its sprites are drawn elsewhere).
 * The flood list refresh (native FloodsFillCanals) runs between the lift intakes and the irrigation.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { irrigateCanalsFrom } from "./canalIrrigation.js";
import { canalImageBases } from "./canalRouting.js";
import { groupRuntimeId } from "./buildingImages.js";
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Terrain bit of a water tile (native TerrainFlagWater). */
const TERRAIN_WATER = 4;
/** Terrain bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;
/** Terrain bit of a canal tile (native TerrainFlagCanal). */
const TERRAIN_CANAL = 256;
/** Terrain bit of a floodplain tile (native TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** Terrain bit of well access (native TerrainFlagWellAccess). */
const TERRAIN_WELL_ACCESS = 8192;
/** Terrain bit of irrigated land (native TerrainFlagIrrigated). */
const TERRAIN_IRRIGATED = 2 ** 24;
/** Footprint bit of a plaza road tile (native propertyFlags 128). */
const FOOTPRINT_PLAZA = 128;
/** Image offset between the dry and the wet canal variant (native 48). */
const CANAL_DRY_SHIFT = 48;
/** Radius of the irrigated area of a lift with workers (native markTerrain size 2, radius 2). */
const LIFT_IRRIGATION_RADIUS = 2;
/** Radius of the well access area (native markTerrain size 1, radius 2). */
const WELL_ACCESS_RADIUS = 2;
/** Image groups of the lift images: the primary set for the four directions (native 547, 537, 536, 535). */
const LIFT_PRIMARY_GROUPS = Object.freeze([547, 537, 536, 535]);
/** First group of the alternate lift set (native 730..733), used while a sweep has passed the lift. */
const LIFT_ALTERNATE_FIRST_GROUP = 730;
/** Offset of a full-water lift image above the empty one (native variant 4 and 8). */
const LIFT_VARIANT_WATER = 4;
/** Offset of the high-access lift image above the empty one (native variant 8). */
const LIFT_VARIANT_HIGH_ACCESS = 8;
/** Mask of the facing field of an orientation (four facings). */
const DIRECTION_MASK = 3;
/** Grid index deltas of a lift's intake and irrigation tiles by orientation; the first four are the front (native liftOffsets). */
const LIFT_OFFSETS = Object.freeze([-MAP_SIDE, 2, 2 * MAP_SIDE, -1, -MAP_SIDE + 1, MAP_SIDE + 2, 2 * MAP_SIDE + 1, MAP_SIDE - 1]);
/** Grid index deltas of the 2x2 footprint of a water placement (native offsetsSize2). */
const SIZE2_OFFSETS = Object.freeze([0, 1, MAP_SIDE, MAP_SIDE + 1]);
/** Water pattern per candidate orientation over the 2x2 footprint (native waterSize2). */
const SIZE2_WATER = Object.freeze([
  Object.freeze([1, 1, 0, 0]),
  Object.freeze([0, 1, 0, 1]),
  Object.freeze([0, 0, 1, 1]),
  Object.freeze([1, 0, 1, 0]),
]);
/** Border tiles of each candidate orientation as grid index deltas (native waterBorders, indexed [group][orientation][pair]). */
const SIZE2_BORDERS = Object.freeze([
  Object.freeze([
    Object.freeze([-1, 2]), Object.freeze([-MAP_SIDE + 1, 2 * MAP_SIDE + 1]),
    Object.freeze([MAP_SIDE + 2, MAP_SIDE - 1]), Object.freeze([-MAP_SIDE, 2 * MAP_SIDE]),
  ]),
  Object.freeze([
    Object.freeze([-MAP_SIDE - 1, -MAP_SIDE + 2]), Object.freeze([-MAP_SIDE + 2, 2 * MAP_SIDE + 2]),
    Object.freeze([2 * MAP_SIDE - 1, 2 * MAP_SIDE + 2]), Object.freeze([-MAP_SIDE - 1, 2 * MAP_SIDE - 1]),
  ]),
  Object.freeze([
    Object.freeze([-MAP_SIDE, -MAP_SIDE + 1]), Object.freeze([2, MAP_SIDE + 2]),
    Object.freeze([2 * MAP_SIDE, 2 * MAP_SIDE + 1]), Object.freeze([-1, MAP_SIDE - 1]),
  ]),
]);

/**
 * Tells whether a water lift draws water: one of its two intake tiles is water (native MapWaterLiftHasIntake).
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {{gridOffset: number, orientation?: number}} record water lift record
 * @returns {boolean} true when the lift has an intake
 */
export function liftHasIntake(terrain, record) {
  const orientation = (record.orientation ?? 0) & 3;
  const tile = record.gridOffset;
  const first = terrain[tile + LIFT_OFFSETS[orientation]] ?? 0;
  if ((first & TERRAIN_WATER) !== 0) return true;
  return ((terrain[tile + LIFT_OFFSETS[orientation + 4]] ?? 0) & TERRAIN_WATER) !== 0;
}

/**
 * Finds the orientation of a water placement on the 2x2 footprint at a grid index (native
 * MapWaterDetermineOrientationSize2 with allow set, rotation 0). Flood state persists across the candidate
 * orientations, as in the native loop. The result is the orientation in the view of the city, 0..3.
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {number} base grid index of the footprint's top-left tile
 * @param {{x: number, y: number, width: number, height: number}} bounds map coordinates of the footprint and the map size
 * @param {(index: number) => ({isFloodplain: boolean} | null)} floodAt flood tile at a grid index, or null
 * @param {number} [viewOrientation] view orientation 0..7 (the native surface orientation)
 * @returns {number} the orientation 0..3, or -1 when no orientation fits
 */
export function determineWaterOrientation(terrain, base, bounds, floodAt, viewOrientation = 0) {
  const { x, y, width, height } = bounds;
  if (x < 0 || y < 0 || x + 1 >= width || y + 1 >= height) return -1;
  let state = 0;
  for (let orient = 0; orient < 4; orient++) {
    let matched = 0;
    for (let i = 0; i < 4; i++) {
      const tile = base + SIZE2_OFFSETS[i];
      const flags = terrain[tile] ?? 0;
      if (SIZE2_WATER[orient][i]) {
        const flood = floodAt(tile);
        let retain = 0;
        if (flood && !flood.isFloodplain && state !== 2) {
          state = 1;
          retain = 1;
        }
        if ((flags & TERRAIN_WATER) !== 0 && state !== 1) state = 2;
        else if (retain === 0) break;
      } else if ((flags & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) !== 0) {
        const flood = floodAt(tile);
        if (!flood || flood.isFloodplain) break;
      }
      matched++;
    }
    for (let i = 0; i < 2; i++) {
      for (let j = 0; j < 3; j++) {
        const tile = base + SIZE2_BORDERS[j][orient][i];
        if (((terrain[tile] ?? 0) & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) === 0) {
          const flood = floodAt(tile);
          if (!flood || flood.isFloodplain) matched = 0;
        }
      }
    }
    if (matched === 4) {
      const half = Math.floor(viewOrientation / 2) & 3;
      return (orient - half + 4) & 3;
    }
  }
  return -1;
}

/**
 * Builds the flood lookup of the city: the flood tile record of every grid index of the flood lists.
 * @param {Object | null} state city state with the flood lists under flood.lists
 * @returns {(index: number) => ({isFloodplain: boolean} | null)} lookup by grid index
 */
function floodLookup(state) {
  const byTile = new Map();
  for (const list of state?.flood?.lists ?? []) {
    for (const tile of list?.tiles ?? []) byTile.set(tile.gridOffset, tile);
  }
  return (index) => byTile.get(index) ?? null;
}

/**
 * Orientation of a water lift placed on a grid index (native placement through the water footprint search).
 * Returns 0 when the search finds no orientation.
 * @param {Object} grids grid object with terrain and imageBases
 * @param {Object} state city state with the flood lists, mapWidth, mapHeight and grids
 * @param {number} index grid index of the lift's top-left tile
 * @param {number} mapX map x of the tile
 * @param {number} mapY map y of the tile
 * @returns {number} the orientation 0..3
 */
export function waterLiftOrientation(grids, state, index, mapX, mapY) {
  const orientation = determineWaterOrientation(
    grids.terrain,
    index,
    { x: mapX, y: mapY, width: state.mapWidth, height: state.mapHeight },
    floodLookup(state),
    grids.orientation ?? 0,
  );
  return orientation < 0 ? 0 : orientation;
}

/** Number of flood lists the canal refresh reads (native FloodLists). */
const FLOOD_LIST_COUNT = 30;

/**
 * Marks a water lift reached by a canal walk as having water access, the first time only (native CanalFloodFill
 * sets farmWaterAccess to 2 and then redraws the lift image).
 * @param {Object} grids grid object with the lift image bases (waterLiftBases) and the footprint grids
 * @param {Object} state city state with the building records
 * @param {number} id building id of the lift
 * @returns {void}
 */
function markLiftWaterAccess(grids, state, id) {
  const lift = state.buildings[id];
  if (!lift || lift.farmWaterAccess) return;
  lift.farmWaterAccess = 2;
  updateWaterLiftImage(grids, state, id);
}

/**
 * Returns the first runtime image ids of the lift image groups (native primaryImages and alternateImages), or null
 * when a group is not loaded.
 * @param {Object | null} context game context with imageTags and runtimeImages
 * @returns {{primary: number[], alternate: number[]} | null} the bases per direction slot, or null
 */
export function waterLiftImageBases(context) {
  if (!context) return null;
  const primary = LIFT_PRIMARY_GROUPS.map((group) => groupRuntimeId(context, group));
  const alternate = [0, 1, 2, 3].map((slot) => groupRuntimeId(context, LIFT_ALTERNATE_FIRST_GROUP + slot));
  const all = [...primary, ...alternate];
  if (all.some((image) => !Number.isFinite(image))) return null;
  return { primary, alternate };
}

/**
 * Tests whether a 2x2 square at a grid index lies on flooded tiles: any tile of the square that a flood list holds
 * as a flood object (not a floodplain tile) floods the square (native MapTerrain2x2IsFlooded).
 * @param {Object} state city state with flood.lists
 * @param {number} origin grid index of the square's top-left tile
 * @returns {boolean} true when the square is flooded
 */
function squareIsFlooded(state, origin) {
  const lists = state.flood?.lists;
  if (!lists) return false;
  const cells = new Set(SIZE2_OFFSETS.map((delta) => origin + delta));
  for (const list of lists) {
    for (const tile of list?.tiles ?? []) {
      if (!tile.isFloodplain && cells.has(tile.gridOffset)) return true;
    }
  }
  return false;
}

/**
 * Tests whether a sweep has passed a column (native MapSweepHasPassed): the sweep countdown must be running and
 * the column must be behind the sweep front.
 * @param {Object} state city state with sweepCountdown and sweepStart (0 when absent)
 * @param {number} column map x of the lift
 * @returns {boolean} true when the alternate lift images apply
 */
function sweepHasPassed(state, column) {
  const countdown = state.sweepCountdown ?? 0;
  if (countdown <= 0) return false;
  const start = state.sweepStart ?? 0;
  return MAP_SIDE - column < Math.trunc((start - countdown) / 2);
}

/**
 * Redraws the image of a water lift over its 2x2 footprint (native MapUpdateWaterLiftImage). The image is the full or
 * empty variant of the facing toward the view; a flooded lift takes the flood variant, and a lift with water access
 * the high-access variant. The image is written to the four tiles of the footprint.
 * @param {Object} grids grid object with images, orientation and waterLiftBases (see waterLiftImageBases)
 * @param {Object} state city state with the building records, flood lists and sweep countdown
 * @param {number} id building id of the lift
 * @returns {boolean} true when the image was written
 */
export function updateWaterLiftImage(grids, state, id) {
  const bases = grids.waterLiftBases;
  const lift = state.buildings?.[id];
  if (!bases || !lift || !grids.images) return false;
  let variant = 0;
  if (squareIsFlooded(state, lift.gridOffset)) {
    variant = lift.farmWaterAccess ? LIFT_VARIANT_HIGH_ACCESS : LIFT_VARIANT_WATER;
  }
  const direction = ((lift.orientation ?? 0) - Math.floor((grids.orientation ?? 0) / 2)) & DIRECTION_MASK;
  const alternate = sweepHasPassed(state, lift.x);
  const base = (alternate ? bases.alternate : bases.primary)[direction];
  const image = base + variant;
  for (const delta of SIZE2_OFFSETS) grids.images[lift.gridOffset + delta] = image;
  return true;
}

/**
 * Fills the canals from the flood lists (native FloodsFillCanals): the tiles of the current flood list and of the
 * next two lists are walked as canal starts, skipping tiles that a previous walk visited.
 * @param {Object} grids grid object with terrain, images, buildingIds, footprints and imageBases
 * @param {Object} state city state with flood.lists and flood.currentList
 * @param {Uint8Array} visited visited flag per grid index, changed in place
 * @returns {void}
 */
export function fillCanalsFromFloods(grids, state, visited) {
  const lists = state.flood?.lists;
  if (!lists) return;
  const current = state.flood.currentList ?? 0;
  const onWaterLift = (id) => markLiftWaterAccess(grids, state, id);
  for (const listIndex of [current, current + 1, current + 2]) {
    if (listIndex >= FLOOD_LIST_COUNT) continue;
    for (const tile of lists[listIndex]?.tiles ?? []) {
      const start = tile.gridOffset;
      if (visited[start] === 0) irrigateCanalsFrom(grids, state, start, visited, onWaterLift);
    }
  }
}

/**
 * Clears the irrigated and well access bits of the grid and dries the canal images without water (native
 * LiftResetTiles and MapWaterSupplyClearCanals). A canal tile without water or a building, or with a building
 * other than a roadblock, loses its water; a dry canal tile with no building and no plaza takes the dry image.
 * @param {Object} grids grid object with terrain, images, buildingIds, footprints and imageBases
 * @param {Object | null} state city state with the building records
 * @returns {void}
 */
export function resetWaterTiles(grids, state) {
  const { terrain, images, buildingIds, footprints } = grids;
  const clearMask = ~(TERRAIN_IRRIGATED | TERRAIN_WELL_ACCESS);
  for (let i = 0; i < terrain.length; i++) terrain[i] &= clearMask;
  const canalBase = grids.imageBases?.canal;
  const hasCanalImages = Number.isFinite(canalBase) && images;
  const firstDry = canalBase + CANAL_DRY_SHIFT;
  const canalWater = grids.canalWater;
  for (let i = 0; i < terrain.length; i++) {
    const flags = terrain[i];
    if ((flags & TERRAIN_WATER) !== 0 || (flags & TERRAIN_CANAL) === 0) continue;
    const id = buildingIds[i];
    if (id !== 0 && state?.buildings?.[id]?.buildingType !== BuildingType.Roadblock) continue;
    if (canalWater) canalWater[i] = 0;
    if (hasCanalImages && id === 0 && (footprints[i] & FOOTPRINT_PLAZA) === 0 && images[i] < firstDry) images[i] += CANAL_DRY_SHIFT;
  }
}

/**
 * Marks the terrain bit over the square of a map tile, clipped to the map (native MapTerrainOrArea with a size and a radius).
 * @param {Uint32Array} terrain terrain flags of the grid, changed in place
 * @param {{x: number, y: number}} record building record with map coordinates
 * @param {Object} state city state with mapOrigin, mapWidth and mapHeight
 * @param {number} size side of the square in tiles
 * @param {number} radius extra tiles around the square
 * @param {number} bit terrain bit to set
 * @returns {void}
 */
function markTerrainArea(terrain, record, state, size, radius, bit) {
  const origin = state.mapOrigin ?? 0;
  const left = Math.max(0, record.x - radius);
  const top = Math.max(0, record.y - radius);
  const right = Math.min(state.mapWidth - 1, record.x + size - 1 + radius);
  const bottom = Math.min(state.mapHeight - 1, record.y + size - 1 + radius);
  for (let y = top; y <= bottom; y++) {
    for (let x = left; x <= right; x++) terrain[origin + y * MAP_SIDE + x] |= bit;
  }
}

/**
 * Water lift propagation of one tick (native WaterLiftPropagationRebuild): each water lift takes an intake from
 * an adjacent water tile; a lift with an intake and workers irrigates the canals at its front and back and marks
 * its irrigated square; wells mark their well access square. The canal images follow the water: the dry images
 * return on the tiles that the reset clears, and the wet images on the canals the walk reaches.
 * @param {Object} state city state with grids, buildings, mapOrigin, mapWidth and mapHeight
 * @returns {void}
 */
export function stepWaterLifts(state) {
  const grids = state.grids;
  if (!grids?.terrain || !grids.buildingIds || !state.buildings) return;
  const { terrain } = grids;
  // The image bases come from the game context once (native canal and lift group firsts).
  const context = state.lifecycleContext;
  if (context) {
    grids.imageBases ??= canalImageBases(context);
    grids.waterLiftBases ??= waterLiftImageBases(context);
  }
  const lifts = [];
  const wells = [];
  for (let id = 1; id < state.buildings.length; id++) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    if (b.buildingType === BuildingType.WaterLift) lifts.push(id);
    else if (b.buildingType === BuildingType.Well) wells.push(id);
  }
  resetWaterTiles(grids, state);
  for (const id of lifts) {
    const b = state.buildings[id];
    b.waterAccessState = liftHasIntake(terrain, b) ? 2 : 0;
  }
  const visited = new Uint8Array(terrain.length);
  fillCanalsFromFloods(grids, state, visited);
  const onWaterLift = (id) => markLiftWaterAccess(grids, state, id);
  for (const id of lifts) {
    const b = state.buildings[id];
    if (b.waterAccessState !== 2 || !(b.numWorkers > 0)) continue;
    b.waterAccessState = 1;
    const orientation = (b.orientation ?? 0) & 3;
    irrigateCanalsFrom(grids, state, b.gridOffset + LIFT_OFFSETS[orientation ^ 2], visited, onWaterLift);
    irrigateCanalsFrom(grids, state, b.gridOffset + LIFT_OFFSETS[(orientation ^ 2) + 4], visited, onWaterLift);
  }
  for (const id of lifts) {
    const b = state.buildings[id];
    if (b.numWorkers > 0 && b.waterAccessState !== 0) {
      markTerrainArea(terrain, b, state, 2, LIFT_IRRIGATION_RADIUS, TERRAIN_IRRIGATED);
    }
  }
  for (const id of wells) {
    markTerrainArea(terrain, state.buildings[id], state, 1, WELL_ACCESS_RADIUS, TERRAIN_WELL_ACCESS);
  }
  // Native LiftChanged redraws a lift whose access moved; the redraw is idempotent, so every lift is redrawn here.
  for (const id of lifts) updateWaterLiftImage(grids, state, id);
}
