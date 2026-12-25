/**
 * Desirability grid of the city: the ring values of the buildings and the terrain (native
 * map/DesirabilityRebuild.c MapDesirabilityRebuildBuildings and MapDesirabilityAddTerrain, and the ring adds of
 * map/DesirabilityRings.c MapDesirabilityAddAtDistance). The grid is an int8 per tile with the row stride of the
 * native 228-wide grid; a house reads it through BuildingsUpdateDesirability (houseEvolve.js updateBuildingDesirability).
 * The out-of-map ring quirk of the native add (it clamps the footprint origin instead of the ring tile) is kept in addRing.
 */
import { BuildingState } from "./cityState.js";
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Row stride of the desirability grid (native 228-wide map grid). */
const GRID_STRIDE = 228;
/** Largest ring range a building model may use (native MapDesirabilityAddBuilding caps the range at 6). */
const MAX_RING_RANGE = 6;
/** Largest footprint size the ring adds support (native MapDesirabilityAddAtDistance accepts sizes 1 to 6). */
const MAX_RING_SIZE = 6;
/** Desirability clamp of every cell (native ClampCell: -100 to 100). */
const DESIRABILITY_LOW = -100;
const DESIRABILITY_HIGH = 100;
/** Building type ids that the terrain pass places (BuildingTypeIds.h). */
const PLAZA_TYPE = 38;
const GARDENS_TYPE = 39;
const CRUDE_HUT_TYPE = 10;
/** Terrain flag bits of the terrain grid (map/TerrainFlags.h): road, rock, garden and rubble. */
const TERRAIN_ROAD = 64;
const TERRAIN_ROCK = 2;
const TERRAIN_GARDEN = 32;
const TERRAIN_RUBBLE = 4096;
/** Footprint bit that marks a tile for a plaza, crude hut or nothing (native footprint flag, 128) and its clear mask. */
const FOOTPRINT_MARK = 128;
const FOOTPRINT_MARK_CLEAR = 127;
/** Value and step rules of the rubble ring (native MapDesirabilityAddBuilding call for rubble tiles). */
const RUBBLE_VALUE = -2;
const RUBBLE_RANGE = 2;

/**
 * Wraps a number to a signed byte, as the native int8 store does.
 * @param {number} value any integer
 * @returns {number} the value in -128..127
 */
function toInt8(value) {
  return (value << 24) >> 24;
}

/**
 * Clamps a desirability cell to the native range.
 * @param {number} value a cell value
 * @returns {number} the value in DESIRABILITY_LOW..DESIRABILITY_HIGH
 */
function clampCell(value) {
  return Math.min(DESIRABILITY_HIGH, Math.max(DESIRABILITY_LOW, value));
}

/**
 * Adds one value to the tiles at one Chebyshev distance around a footprint (native MapDesirabilityAddAtDistance).
 * A ring that lies within one tile of the map adds and clamps every tile. A ring that leaves that margin adds only the
 * tiles inside the margin, without clamping them, and clamps the cell of the footprint origin instead (the native quirk
 * of 481A41..481A63: it adds at the ring tile but clamps the cell at the cursor). Each cell wraps as a byte.
 * @param {Int8Array} grid desirability grid
 * @param {Object} geometry {origin, width, height} of the map
 * @param {{x: number, y: number, size: number}} footprint the building's top-left tile and size
 * @param {number} distance ring distance from the footprint, 1 or more
 * @param {number} value the desirability added to each ring tile
 * @returns {void}
 */
function addRing(grid, geometry, footprint, distance, value) {
  const { origin, width, height } = geometry;
  const left = footprint.x - distance;
  const top = footprint.y - distance;
  const right = footprint.x + footprint.size - 1 + distance;
  const bottom = footprint.y + footprint.size - 1 + distance;
  const outside = left < -1 || top < -1 || right > width || bottom > height;
  const cursor = origin + footprint.y * GRID_STRIDE + footprint.x;
  for (let row = top; row <= bottom; row += 1) {
    for (let column = left; column <= right; column += 1) {
      if (row !== top && row !== bottom && column !== left && column !== right) continue;
      const index = origin + row * GRID_STRIDE + column;
      if (!outside) {
        grid[index] = clampCell(toInt8(grid[index] + toInt8(value)));
      } else if (column >= -1 && row >= -1 && column <= width && row <= height) {
        grid[index] = toInt8(grid[index] + toInt8(value));
        grid[cursor] = clampCell(grid[cursor]);
      }
    }
  }
}

/**
 * Adds a building's desirability rings: the value starts at the model value and rises by the step size after every
 * `step` distances, over `range` distances (native MapDesirabilityAddBuilding).
 * @param {Int8Array} grid desirability grid
 * @param {Object} geometry {origin, width, height} of the map
 * @param {{x: number, y: number, size: number}} footprint the building's top-left tile and size
 * @param {{value: number, step: number, stepSize: number, range: number}} model the ring model of the type
 * @returns {void}
 */
export function addBuildingRings(grid, geometry, footprint, model) {
  if (footprint.size <= 0 || footprint.size > MAX_RING_SIZE) return;
  let value = model.value;
  let inStep = 0;
  let distance = 1;
  for (let remaining = Math.min(model.range, MAX_RING_RANGE); remaining > 0; remaining -= 1) {
    addRing(grid, geometry, footprint, distance, value);
    distance += 1;
    inStep += 1;
    if (inStep >= model.step) {
      value += model.stepSize;
      inStep = 0;
    }
  }
}

/**
 * Rebuilds the desirability grid from the buildings in use (native MapDesirabilityRebuildBuildings): the grid is
 * cleared, then every building in use adds the rings of its type.
 * @param {Object} state city state with buildings, highestBuildingId, desirabilityModels and the map size
 * @param {Int8Array} grid desirability grid to rebuild
 * @returns {void}
 */
export function rebuildBuildingDesirability(state, grid) {
  grid.fill(0);
  const geometry = mapGeometry(state);
  const highest = Math.min(state.highestBuildingId ?? state.buildings.length - 1, state.buildings.length - 1);
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    const model = state.desirabilityModels?.[b.buildingType];
    if (model) addBuildingRings(grid, geometry, { x: b.x, y: b.y, size: b.size }, model);
  }
}

/**
 * Adds the desirability of the terrain (native MapDesirabilityAddTerrain): a marked road tile gets the plaza rings,
 * a marked rock tile the crude hut rings, a garden the garden rings and a rubble tile a small negative ring. The
 * mark is cleared on tiles that are neither.
 * @param {Object} state city state with grids (terrain, footprints) and the desirability models
 * @param {Int8Array} grid desirability grid to add to
 * @returns {void}
 */
export function addTerrainDesirability(state, grid) {
  const { terrain, footprints } = state.grids;
  const geometry = mapGeometry(state);
  const models = state.desirabilityModels ?? [];
  for (let y = 0; y < geometry.height; y += 1) {
    for (let x = 0; x < geometry.width; x += 1) {
      const index = geometry.origin + y * GRID_STRIDE + x;
      const flags = terrain[index] ?? 0;
      const tile = { x, y, size: 1 };
      if (footprints[index] & FOOTPRINT_MARK) {
        if (flags & TERRAIN_ROAD) addBuildingRings(grid, geometry, tile, models[PLAZA_TYPE] ?? NO_RINGS);
        else if (flags & TERRAIN_ROCK) addBuildingRings(grid, geometry, tile, models[CRUDE_HUT_TYPE] ?? NO_RINGS);
        else footprints[index] &= FOOTPRINT_MARK_CLEAR;
      } else if (flags & TERRAIN_GARDEN) {
        addBuildingRings(grid, geometry, tile, models[GARDENS_TYPE] ?? NO_RINGS);
      } else if (flags & TERRAIN_RUBBLE) {
        addBuildingRings(grid, geometry, tile, { value: RUBBLE_VALUE, step: 1, stepSize: 1, range: RUBBLE_RANGE });
      }
    }
  }
}

/** Ring model that adds nothing (a type without a model). */
const NO_RINGS = Object.freeze({ value: 0, step: 1, stepSize: 0, range: 0 });

/**
 * The map rectangle of the grids: the grid origin and the map width and height (defaults to the full grid).
 * @param {Object} state city state with mapOrigin, mapWidth and mapHeight
 * @returns {{origin: number, width: number, height: number}} the map rectangle
 */
function mapGeometry(state) {
  return {
    origin: state.mapOrigin ?? 0,
    width: state.mapWidth ?? GRID_STRIDE,
    height: state.mapHeight ?? GRID_STRIDE,
  };
}

/**
 * Full desirability step of a tick (native TickStepDesirabilityBuildings then TickStepDesirabilityTerrain): the grid
 * is rebuilt from the buildings and then gets the terrain rings. The native game has one desirability grid, which the
 * paved road, plaza and canal pictures and the saved game read as well: state.desirabilityGrid is the desirability grid
 * of state.grids, and a separate grid only when the map has none.
 * @param {Object} state city state with grids, buildings and desirabilityModels
 * @returns {void}
 */
export function updateDesirabilityGrid(state) {
  if (!state.grids?.terrain || !state.grids?.footprints) return;
  state.desirabilityGrid = state.grids.desirability ?? state.desirabilityGrid ?? new Int8Array(GRID_STRIDE * GRID_STRIDE);
  rebuildBuildingDesirability(state, state.desirabilityGrid);
  addTerrainDesirability(state, state.desirabilityGrid);
}

/**
 * Offsets of the points of one ring around a tile, in the raster order of the native distance tables (rows from the
 * top, the border points of each row). Ring 1 is the eight neighbours, ring r has 8 * r points.
 * @param {number} ring Chebyshev distance of the ring, 1 or more
 * @returns {Array<[number, number]>} the (dx, dy) offsets in native order
 */
function ringPointOffsets(ring) {
  const offsets = [];
  for (let dy = -ring; dy <= ring; dy++) {
    for (let dx = -ring; dx <= ring; dx++) {
      if (dx === -ring || dx === ring || dy === -ring || dy === ring) offsets.push([dx, dy]);
    }
  }
  return offsets;
}

/**
 * Weighted share, 0 to 100 and truncated, of the ring tiles around a tile whose terrain matches a mask (native
 * MapRingTerrainScore). Ring r weighs 100 / r; a point past the outside margin of the map is skipped (native
 * MapRingPointIsOutside, the family 1 tables up to ring 6). A matching tile adds its weight to the score, any other
 * tile takes it away, and a negative score is raised to zero. The native sums and the final division run in the float
 * unit of the process, whose precision control of 53 bits rounds every step as binary64 does (see x87Product.js).
 * @param {Uint32Array} terrain the terrain grid
 * @param {{origin: number, width: number, height: number}} map map geometry: grid index of tile (0, 0) and the size
 * @param {number} x map column of the centre
 * @param {number} y map row of the centre
 * @param {number} rings outer ring of the search, 1 to 6 (0 gives 0)
 * @param {number} mask terrain bits that count as matching
 * @returns {number} the share from 0 to 100
 */
export function ringTerrainScore(terrain, map, x, y, rings, mask) {
  let total = 0;
  let score = 0;
  if (rings !== 0) {
    for (let ring = rings; ring >= 1; ring--) {
      const weight = (1 / ring) * 100;
      for (const [dx, dy] of ringPointOffsets(ring)) {
        const px = x + dx;
        const py = y + dy;
        if (px < -1 || py < -1 || px > map.width || py > map.height) continue;
        total = weight + total;
        if ((mask & terrain[map.origin + py * MAP_SIDE + px]) !== 0) score = weight + score;
        else score -= weight;
      }
    }
    if (score < 0) score = 0;
  }
  const share = (score / total) * 100;
  return Number.isFinite(share) ? Math.trunc(share) : 0;
}
