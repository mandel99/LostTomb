/**
 * Water lift propagation and canal water of the web port, ported from WaterLiftPropagationRebuild
 * (game/map/WaterLiftPropagation.c, tick phase 27), MapWaterLiftHasIntake (game/map/WaterBuildingImages.c),
 * MapWaterSupplyClearCanals (game/map/TerrainQueries.c) and MapWaterDetermineOrientationSize2
 * (game/map/ConstructionFootprint.c, placement only). Grid indices are gridStart + y * 228 + x; the water lift
 * records keep the grid index in gridOffset and the map coordinates in x and y. The canal water byte (grids.canalWater)
 * is set by the canal walk and cleared on dry canals; the lift image update (MapUpdateWaterLiftImage) writes the full or
 * empty lift images over the 2x2 footprint. The water supply image update is waterSupplyImage.js (walker generation).
 * The flood list refresh (native FloodsFillCanals) runs between the lift intakes and the irrigation.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { irrigateCanalsFrom } from "./canalIrrigation.js";
import { canalImageBases } from "./canalRouting.js";
import { groupRuntimeId } from "./buildingImages.js";
import { MAP_SIDE } from "../render/cityGeometry.js";
import { sweepHasPassed, sweepOfState } from "./mapSweep.js";
import { placeWaterServiceImage } from "./waterSupplyImage.js";
import { clearBuildingList, listBuildings } from "./buildingList.js";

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

/** Terrain bit of a tree tile (native TerrainFlagTree). */
const TERRAIN_TREE = 1;
/** Terrain bits of an obstacle (native TerrainMaskObstacle: trees, rocks, water, shrubs and the other blockers). */
const TERRAIN_OBSTACLE = 640946743;
/** Result of a water placement search that found no orientation (native 999). */
export const WATER_ORIENTATION_REFUSED = 999;
/** Grid index deltas of the 3x3 footprint of a waterside building (native waterSize3FootprintOffsets). */
const SIZE3_OFFSETS = Object.freeze([0, 1, 2, MAP_SIDE, MAP_SIDE + 1, MAP_SIDE + 2, 2 * MAP_SIDE, 2 * MAP_SIDE + 1, 2 * MAP_SIDE + 2]);
/** Water pattern per candidate orientation over the 3x3 footprint, the shore edge (native waterSize3OrientationMasks). */
const SIZE3_WATER = Object.freeze([
  Object.freeze([1, 1, 1, 0, 0, 0, 0, 0, 0]),
  Object.freeze([0, 0, 1, 0, 0, 1, 0, 0, 1]),
  Object.freeze([0, 0, 0, 0, 0, 0, 1, 1, 1]),
  Object.freeze([1, 0, 0, 1, 0, 0, 1, 0, 0]),
]);
/** The two tiles beyond the shore edge of each candidate that must be water too (native waterSize3AccessOffsets). */
const SIZE3_ACCESS = Object.freeze([
  Object.freeze([-1, 3]), Object.freeze([-MAP_SIDE + 2, 3 * MAP_SIDE + 2]),
  Object.freeze([2 * MAP_SIDE + 3, 2 * MAP_SIDE - 1]), Object.freeze([-MAP_SIDE, 3 * MAP_SIDE]),
]);

/**
 * Searches the orientation of a water placement on the 2x2 footprint at a grid index (native
 * MapWaterDetermineOrientationSize2, called with the footprint's top-left tile). Flood state persists across the
 * candidate orientations, as in the native loop. With allow set (the water lift) a flood tile that is not floodplain
 * counts as water. The cost counts the roads, trees, obstacles and buildings under the footprint; the native callers
 * accept a placement only at cost 0.
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {number} base grid index of the footprint's top-left tile
 * @param {{x: number, y: number, width: number, height: number}} bounds map coordinates of the footprint and the map size
 * @param {(index: number) => ({isFloodplain: boolean} | null)} floodAt flood tile at a grid index, or null
 * @param {number} viewOrientation view orientation 0..7 (the native surface orientation)
 * @param {boolean} allow true for the water lift search
 * @returns {{cost: number, raw: number, adjusted: number}} the cost (WATER_ORIENTATION_REFUSED when no candidate
 *   fits), the map orientation (native rawOrientation) and the orientation in the view (native adjustedOrientation)
 */
export function waterOrientationSize2(terrain, base, bounds, floodAt, viewOrientation, allow) {
  const { x, y, width, height } = bounds;
  const refused = { cost: WATER_ORIENTATION_REFUSED, raw: 0, adjusted: 0 };
  if (x < 0 || y < 0 || x + 1 >= width || y + 1 >= height) return refused;
  const borderMask = allow ? TERRAIN_WATER | TERRAIN_FLOODPLAIN : TERRAIN_WATER;
  let state = 0;
  for (let orient = 0; orient < 4; orient++) {
    let cost = 0;
    let matched = 0;
    for (let i = 0; i < 4; i++) {
      const tile = base + SIZE2_OFFSETS[i];
      const flags = terrain[tile] ?? 0;
      if (SIZE2_WATER[orient][i]) {
        const flood = floodAt(tile);
        let retain = false;
        if (flood && !flood.isFloodplain && state !== 2) {
          state = 1;
          if (allow) retain = true;
        }
        if ((flags & TERRAIN_WATER) !== 0 && state !== 1) state = 2;
        else if (!retain) break;
        matched++;
        if ((flags & TERRAIN_ROAD) !== 0) cost++;
        if ((flags & TERRAIN_TREE) !== 0) cost++;
      } else {
        if ((flags & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) !== 0) {
          if (!allow) break;
          const flood = floodAt(tile);
          if (!flood || flood.isFloodplain) break;
        }
        matched++;
        if ((flags & (TERRAIN_ROAD | TERRAIN_OBSTACLE | TERRAIN_BUILDING)) !== 0) cost++;
      }
    }
    for (let i = 0; i < 2; i++) {
      for (let j = 0; j < 3; j++) {
        const tile = base + SIZE2_BORDERS[j][orient][i];
        if (((terrain[tile] ?? 0) & borderMask) === 0) {
          if (!allow) matched = 0;
          else {
            const flood = floodAt(tile);
            if (!flood || flood.isFloodplain) matched = 0;
          }
        }
      }
    }
    if (matched === 4) return { cost, raw: orient, adjusted: (orient - (Math.floor(viewOrientation / 2) & 3) + 4) & 3 };
  }
  return refused;
}

/**
 * Searches the orientation of a waterside building on the 3x3 footprint at a grid index (native
 * MapWaterDetermineOrientationSize3, called with the footprint's top-left tile): the shore edge of the candidate is
 * water and so are the two tiles beyond it, the other six tiles are dry land outside the flood.
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {number} base grid index of the footprint's top-left tile
 * @param {{x: number, y: number, width: number, height: number}} bounds map coordinates of the footprint and the map size
 * @param {(index: number) => ({isFloodplain: boolean} | null)} floodAt flood tile at a grid index, or null
 * @param {number} viewOrientation view orientation 0..7 (the native surface orientation)
 * @returns {{cost: number, raw: number, adjusted: number}} the cost of the roads, trees, obstacles and buildings
 *   (WATER_ORIENTATION_REFUSED when no candidate fits), the map orientation and the orientation in the view
 */
export function waterOrientationSize3(terrain, base, bounds, floodAt, viewOrientation) {
  const { x, y, width, height } = bounds;
  const refused = { cost: WATER_ORIENTATION_REFUSED, raw: 0, adjusted: 0 };
  if (x < 0 || y < 0 || x + 2 >= width || y + 2 >= height) return refused;
  for (let candidate = 0; candidate < 4; candidate++) {
    let valid = 0;
    let cost = 0;
    for (let index = 0; index < 9; index++) {
      const tile = base + SIZE3_OFFSETS[index];
      const flags = terrain[tile] ?? 0;
      if (SIZE3_WATER[candidate][index] === 0) {
        if ((flags & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) !== 0) break;
        const flood = floodAt(tile);
        if (flood && !flood.isFloodplain) break;
        if ((flags & (TERRAIN_ROAD | TERRAIN_OBSTACLE | TERRAIN_BUILDING)) !== 0) cost++;
      } else {
        if ((flags & TERRAIN_WATER) === 0) break;
        if ((flags & TERRAIN_ROAD) !== 0) cost++;
        if ((flags & TERRAIN_TREE) !== 0) cost++;
      }
      valid++;
    }
    const [first, second] = SIZE3_ACCESS[candidate];
    if (((terrain[base + first] ?? 0) & TERRAIN_WATER) === 0 || ((terrain[base + second] ?? 0) & TERRAIN_WATER) === 0) valid = 0;
    if (valid === 9) return { cost, raw: candidate, adjusted: (candidate - (Math.floor(viewOrientation / 2) & 3) + 4) & 3 };
  }
  return refused;
}

/**
 * Finds the orientation of a water lift on the 2x2 footprint at a grid index (waterOrientationSize2 with allow set,
 * the cost ignored). The result is the orientation in the view of the city, 0..3.
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {number} base grid index of the footprint's top-left tile
 * @param {{x: number, y: number, width: number, height: number}} bounds map coordinates of the footprint and the map size
 * @param {(index: number) => ({isFloodplain: boolean} | null)} floodAt flood tile at a grid index, or null
 * @param {number} [viewOrientation] view orientation 0..7 (the native surface orientation)
 * @returns {number} the orientation 0..3, or -1 when no orientation fits
 */
export function determineWaterOrientation(terrain, base, bounds, floodAt, viewOrientation = 0) {
  const found = waterOrientationSize2(terrain, base, bounds, floodAt, viewOrientation, true);
  return found.cost === WATER_ORIENTATION_REFUSED ? -1 : found.adjusted;
}

/**
 * Builds the flood lookup of the city: the flood tile record of every grid index of the flood lists.
 * @param {Object | null} state city state with the flood lists under flood.lists
 * @returns {(index: number) => ({isFloodplain: boolean} | null)} lookup by grid index
 */
export function floodLookup(state) {
  const byTile = new Map();
  for (const list of state?.flood?.lists ?? []) {
    for (const tile of list?.tiles ?? []) byTile.set(tile.gridOffset, tile);
  }
  return (index) => byTile.get(index) ?? null;
}

/**
 * Map orientation of a water lift placed on a grid index (native placement through the water footprint search).
 * Returns 0 when the search finds no orientation.
 * @param {Object} grids grid object with terrain and imageBases
 * @param {Object} state city state with the flood lists, mapWidth, mapHeight and grids
 * @param {number} index grid index of the lift's top-left tile
 * @param {number} mapX map x of the tile
 * @param {number} mapY map y of the tile
 * @returns {number} the orientation 0..3
 */
export function waterLiftOrientation(grids, state, index, mapX, mapY) {
  // Native ConstructionLoad keeps the map orientation of the search (rawOrientation) in the record.
  const found = waterOrientationSize2(
    grids.terrain,
    index,
    { x: mapX, y: mapY, width: state.mapWidth, height: state.mapHeight },
    floodLookup(state),
    grids.orientation ?? 0,
    true,
  );
  return found.cost === WATER_ORIENTATION_REFUSED ? 0 : found.raw;
}

/** Number of flood lists the canal refresh reads (native FloodLists). */
const FLOOD_LIST_COUNT = 30;

/**
 * Marks a water lift reached by a canal walk as having water access, the first time only (native CanalFloodFill
 * sets the access byte to 2 and then redraws the lift image).
 * @param {Object} grids grid object with the lift image bases (waterLiftBases) and the footprint grids
 * @param {Object} state city state with the building records
 * @param {number} id building id of the lift
 * @returns {void}
 */
function markLiftWaterAccess(grids, state, id) {
  const lift = state.buildings[id];
  if (!lift || lift.waterAccessState) return;
  lift.waterAccessState = 2;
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
    variant = lift.waterAccessState ? LIFT_VARIANT_HIGH_ACCESS : LIFT_VARIANT_WATER;
  }
  const direction = ((lift.orientation ?? 0) - Math.floor((grids.orientation ?? 0) / 2)) & DIRECTION_MASK;
  const alternate = sweepHasPassed(sweepOfState(state), lift.x);
  const base = (alternate ? bases.alternate : bases.primary)[direction];
  const image = base + variant;
  // Native WaterLiftImageState keeps the picture sets and the access flag of the last update; the lift ghost reads them.
  grids.waterLiftImageState = { primary: bases.primary, alternate: bases.alternate, variantHigh: lift.waterAccessState ? 1 : 0 };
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
  // Outside the flood the current list is one past the end; the native then reads the last list, the bank of the river.
  const indexes = [Math.min(current, FLOOD_LIST_COUNT - 1)];
  if (current + 1 < FLOOD_LIST_COUNT) indexes.push(current + 1);
  if (current + 2 < FLOOD_LIST_COUNT) indexes.push(current + 2);
  for (const listIndex of indexes) {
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
 * an adjacent water tile (none while the river of blood sweeps the map); a lift with an intake and workers irrigates
 * the canals at its front and back and marks its irrigated square. The canal walk gives the next lifts on the canal a
 * source, so the pass over the lifts repeats until no lift starts. Wells and water supplies get their water access and
 * their plain or fancy image, and wells mark their well access square. The canal images follow the water: the dry
 * images return on the tiles that the reset clears, and the wet images on the canals the walk reaches.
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
  const services = [];
  for (let id = 1; id < state.buildings.length; id++) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    if (b.buildingType === BuildingType.WaterLift) lifts.push(id);
    else if (b.buildingType === BuildingType.Well || b.buildingType === BuildingType.WaterSupply) services.push(id);
  }
  resetWaterTiles(grids, state);
  // The lifts are listed in the building list of the city, which the house list of the population steps shares: until
  // the next house rebuild the list holds the lifts.
  clearBuildingList(state);
  listBuildings(state, lifts);
  const liftsDisabled = (state.sweepCountdown ?? 0) !== 0;
  for (const id of lifts) {
    const b = state.buildings[id];
    const before = b.waterAccessState;
    b.waterAccessState = !liftsDisabled && liftHasIntake(terrain, b) ? 2 : 0;
    // Only a lift whose access moved is redrawn (native LiftChanged): a dry lift keeps its picture under a flood.
    if (b.waterAccessState !== before) updateWaterLiftImage(grids, state, id);
  }
  // The visited flags of the canal walk are the canal water bytes themselves (native FloodCanalContext visited): the reset
  // cleared them on the dry canal tiles only, so a canal tile under the flood keeps its byte and is not walked or marked.
  const visited = grids.canalWater ?? new Uint8Array(terrain.length);
  fillCanalsFromFloods(grids, state, visited);
  const onWaterLift = (id) => markLiftWaterAccess(grids, state, id);
  let changed;
  do {
    changed = false;
    for (const id of lifts) {
      const b = state.buildings[id];
      if (b.waterAccessState !== 2 || !(b.numWorkers > 0)) continue;
      b.waterAccessState = 1;
      changed = true;
      const orientation = (b.orientation ?? 0) & 3;
      irrigateCanalsFrom(grids, state, b.gridOffset + LIFT_OFFSETS[orientation ^ 2], visited, onWaterLift);
      irrigateCanalsFrom(grids, state, b.gridOffset + LIFT_OFFSETS[(orientation ^ 2) + 4], visited, onWaterLift);
    }
  } while (changed);
  for (const id of lifts) {
    const b = state.buildings[id];
    if (b.numWorkers > 0 && b.waterAccessState !== 0) {
      markTerrainArea(terrain, b, state, 2, LIFT_IRRIGATION_RADIUS, TERRAIN_IRRIGATED);
    }
  }
  for (const id of services) {
    const b = state.buildings[id];
    placeWaterServiceImage(state, b);
    if (b.buildingType === BuildingType.Well) markTerrainArea(terrain, b, state, 1, WELL_ACCESS_RADIUS, TERRAIN_WELL_ACCESS);
    b.waterAccessState = 1;
  }
}
