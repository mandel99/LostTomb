/**
 * Building destruction hooks of the fire port (state.fireHooks): the building tiles are cleared, rubble is placed
 * on them and the empty ground images of the cleared tiles are refreshed. Used by fire.js (destroyByFire) and the
 * curses of godCurses.js. Original owners: game/building/fire.c (MapClearBuildingRect, AddRubbleTile,
 * BuildingDestroyByFire), game/building/LifecycleData.c (the square fill order), game/map (surface refresh).
 * Map coordinates are converted to grid tiles with state.gridStart: grid index = gridStart + y * 228 + x.
 */
import { BuildingType } from "./buildMenu.js";
import { rubbleImage } from "./groundImages.js";
import { placeSurfaceSquare, refreshWaterShoreImages } from "./surfaceImages.js";
import { DRAW_TILE_FLAG, TERRAIN_KEPT_ON_CLEAR, clearOwnedTiles, clearedSurfaceOf, gatehouseRemoveTiles } from "./buildingTiles.js";
import { MAP_RUBBLE_GROUP } from "./surfaceLoadPasses.js";
import { groupRuntimeId } from "./buildingImages.js";
import { sweepOfState } from "./mapSweep.js";
import { allocateBuildingRecord } from "./buildingAllocator.js";
import { undoRecordOf } from "./undoArming.js";
import { refreshCitizenRouting } from "./routingGrids.js";
import { removePeopleFromCensus } from "./migration.js";
import { setTutorialFlag } from "./tutorialFlags.js";

/** Terrain flags of a building, water and rubble tile (map/TerrainFlags.h: Building, Water, Rubble). */
const TERRAIN_BUILDING = 8;
const TERRAIN_WATER = 4;
const TERRAIN_RUBBLE = 4096;
/** Footprint byte bits kept when a building's tiles are cleared (native footprint & 224). */
const FOOTPRINT_KEPT_BITS = 224;
/** Row stride of the grids. */
const GRID_STRIDE = 228;
/** Side of the largest square of the fill order (the native lifecycleSquareOffsets table covers a 6 x 6 square). */
const SQUARE_SIDE = 6;

/**
 * Builds the fill order of a square: the origin, then each ring of growing size, filled along its right column
 * and then back along its top row (the native lifecycleSquareOffsets order). A prefix of n*n cells is an n x n square.
 * @param {number} side side length of the largest square
 * @returns {number[][]} (dx, dy) pairs in fill order
 */
function buildSquareCells(side) {
  const cells = [[0, 0]];
  for (let k = 1; k < side; k += 1) {
    for (let j = 0; j <= k; j += 1) cells.push([k, j]);
    for (let j = k - 1; j >= 0; j -= 1) cells.push([j, k]);
  }
  return cells;
}

/** Fill order of the square offsets (LifecycleData.c lifecycleSquareOffsets). */
const SQUARE_CELLS = Object.freeze(buildSquareCells(SQUARE_SIDE));

/**
 * Grid index of a map tile: grid start + y * 228 + x (the native gridStart; test states without it give mapOrigin).
 * @param {Object} state city state with gridStart or mapOrigin
 * @param {number} x map column
 * @param {number} y map row
 * @returns {number} the grid index
 */
function gridIndexOf(state, x, y) {
  return (state.gridStart ?? state.mapOrigin ?? 0) + y * GRID_STRIDE + x;
}

/**
 * Returns the game image context kept by the UI (state.evolveContext.imageContext), or null before the game images
 * are loaded.
 * @param {Object} state city state
 * @returns {object|null} game image context
 */
function imageContextOf(state) {
  return state.evolveContext?.imageContext ?? null;
}

/**
 * Clears the tiles of a rectangle that still belong to a building (native MapClearBuildingRect). A rectangle that leaves
 * the map sets state.tilesOutOfRange and clears nothing. Each owned tile records the building type for the rubble info
 * (burning ruins are not recorded), loses its canal water, footprint size, building id, heat, tile direction and edges
 * (the draw flag stays); a land tile keeps the kept-on-clear terrain bits, becomes rubble and takes a cleared image by its
 * random byte, a water tile keeps only its water bit and takes its water image (MapSetWaterImage).
 * @param {Object} state city state with grids, buildings, gridStart, mapWidth and mapHeight
 * @param {number} id building id owning the tiles
 * @param {number} x rectangle map column
 * @param {number} y rectangle map row
 * @param {number} width rectangle width in tiles
 * @param {number} height rectangle height in tiles
 * @returns {void}
 */
export function clearBuildingRect(state, id, x, y, width, height) {
  const mapWidth = state.mapWidth ?? GRID_STRIDE;
  const mapHeight = state.mapHeight ?? GRID_STRIDE;
  if (x < 0 || y < 0 || mapWidth <= x - 1 + width || y - 1 + height >= mapHeight) {
    state.tilesOutOfRange = 1;
    return;
  }
  const grids = state.grids;
  const context = imageContextOf(state);
  const clearedBase = groupRuntimeId(context, MAP_RUBBLE_GROUP) ?? 0;
  const owner = state.buildings?.[id];
  for (let row = 0; row < height; row += 1) {
    for (let column = 0; column < width; column += 1) {
      const index = gridIndexOf(state, x + column, y + row);
      if (grids.buildingIds[index] !== id) continue;
      if (id !== 0 && owner && owner.buildingType !== BuildingType.BurningRuin) {
        (state.rubbleTypes ??= new Map()).set(index, owner.buildingType);
      }
      if (grids.canalWater) grids.canalWater[index] = 0;
      if (grids.footprints) grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
      const terrain = grids.terrain[index];
      grids.buildingIds[index] = 0;
      if (grids.heat) grids.heat[index] = 0;
      if (grids.tileDirection) grids.tileDirection[index] = 0;
      if (grids.edges) grids.edges[index] = DRAW_TILE_FLAG;
      if ((terrain & TERRAIN_WATER) === 0) {
        grids.terrain[index] = ((terrain & TERRAIN_KEPT_ON_CLEAR) | TERRAIN_RUBBLE) >>> 0;
        grids.images[index] = ((grids.random?.[index] ?? 0) & 7) + clearedBase;
      } else {
        grids.terrain[index] = (terrain & TERRAIN_WATER) >>> 0;
        setWaterImage(state, index);
      }
    }
  }
  markRoutingDirty(state, x, y, x + width - 1, y + height - 1);
}

/**
 * Sets the water bit of a tile and redraws the water images of its 3x3 block (native MapSetWaterImage with set 1).
 * @param {Object} state city state with grids and the flood lists
 * @param {number} index grid index of the tile
 * @returns {void}
 */
function setWaterImage(state, index) {
  const grids = state.grids;
  grids.terrain[index] = (grids.terrain[index] | TERRAIN_WATER) >>> 0;
  const gx = index % GRID_STRIDE;
  const gy = Math.trunc(index / GRID_STRIDE);
  refreshWaterShoreImages(grids, imageContextOf(state), grids.orientation ?? 0, state.flood?.lists,
    { left: gx, top: gy, right: gx, bottom: gy }, sweepOfState(state));
}

/**
 * Places the one-tile rubble square of a building (native MapPlaceSurfaceSquare with the building flag): the tile is owned
 * by the building and shows its rubble image (native RubbleImage, by the random byte of the record's grid offset).
 * @param {Object} state city state with grids
 * @param {number} id owning building id
 * @param {number} x map column
 * @param {number} y map row
 * @returns {void}
 */
function paintRubbleTile(state, id, x, y) {
  const grids = state.grids;
  const context = imageContextOf(state);
  const offset = state.buildings[id]?.gridOffset ?? gridIndexOf(state, x, y);
  const image = rubbleImage(grids, offset % GRID_STRIDE, Math.trunc(offset / GRID_STRIDE), context);
  const index = gridIndexOf(state, x, y);
  placeSurfaceSquare(grids, index % GRID_STRIDE, Math.trunc(index / GRID_STRIDE), 1, 1, image, TERRAIN_BUILDING,
    grids.orientation ?? 0, id, { context, lists: state.flood?.lists });
  markRoutingDirty(state, x, y, x, y);
}

/**
 * Creates a burning ruin record at a tile (native AddRubbleTile): a record is allocated for the current city like any
 * building and its rubble tile is placed.
 * @param {Object} state city state with buildings
 * @param {number} x map column
 * @param {number} y map row
 * @returns {number} the new building id, or 0 when the table is full
 */
function addRubbleBuilding(state, x, y) {
  const id = allocateBuildingRecord(state, state.currentCity ?? 0, BuildingType.BurningRuin, x, y, 0, 0);
  if (!id) return 0;
  paintRubbleTile(state, id, x, y);
  return id;
}

/** Parts of a four-part complex by view orientation (native lifecycleComplexParts). */
const COMPLEX_PARTS = Object.freeze([
  [0, 1, 2, 3], [0, 1, 2, 3], [0, 2, 1, 3], [3, 1, 2, 0], [3, 2, 1, 0], [3, 2, 1, 0], [3, 1, 2, 0], [0, 2, 1, 3],
]);
/** Size and origin offsets of each complex part (native lifecyclePartRects: size, offsetA, offsetB). */
const PART_RECTS = Object.freeze([
  { size: 2, offsetA: 0, offsetB: 0 }, { size: 1, offsetA: 2, offsetB: 0 },
  { size: 1, offsetA: 2, offsetB: 1 }, { size: 2, offsetA: 3, offsetB: 0 },
]);

/**
 * Origin of a complex part (native ComplexPartOrigin): selector 0 adds (offsetB, offsetA), selector 1 adds
 * (offsetA, offsetB), any other selector keeps the record point.
 * @param {Object} b the complex record
 * @param {number} selector the orientation selector
 * @param {number} part part index
 * @returns {{x: number, y: number}} the part origin
 */
function complexPartOrigin(b, selector, part) {
  const rect = PART_RECTS[part];
  if (selector === 0) return { x: b.x + rect.offsetB, y: b.y + rect.offsetA };
  if (selector === 1) return { x: b.x + rect.offsetA, y: b.y + rect.offsetB };
  return { x: b.x, y: b.y };
}

/**
 * View orientation of a record (native ViewOrientationOf): its orientation byte plus the surface orientation, wrapped
 * below 8.
 * @param {Object} state city state with grids.orientation
 * @param {Object} b the record
 * @returns {number} the orientation 0 to 7
 */
function viewOrientationOf(state, b) {
  const o = (b.orientation ?? 0) + (state.grids.orientation ?? 0);
  return o > 7 ? o - 8 : o;
}

/**
 * Clears the four parts of a complex (native BuildingComplexClearParts): the parts follow the view orientation, their
 * origins the raw orientation byte.
 * @param {Object} state city state
 * @param {number} id complex record id
 * @returns {void}
 */
export function complexClearParts(state, id) {
  const b = state.buildings[id];
  const o = viewOrientationOf(state, b);
  for (let k = 0; k < 4; k += 1) {
    const part = COMPLEX_PARTS[o][k];
    const at = complexPartOrigin(b, b.orientation ?? 0, part);
    clearBuildingRect(state, id, at.x, at.y, PART_RECTS[part].size, PART_RECTS[part].size);
  }
}

/**
 * Turns a four-part complex into rubble (native BuildingComplexToRubble): the undo is dropped, the links are released,
 * the gatehouse tiles are cleared and the record becomes a one-tile burning ruin; each part then gets as many rubble
 * records as its size (the native loop runs over the size, not its square).
 * @param {Object} state city state
 * @param {number} id complex record id
 * @returns {void}
 */
export function complexToRubble(state, id) {
  const b = state.buildings[id];
  undoRecordOf(state).mode = 0;
  b.fireRisk = 0;
  b.damageRisk = 0;
  b.resourceId = 0;
  b.distanceFromEntry = 0;
  // Native BuildingReleaseLinks (buildingLinks.js), bound by the host as fireHooks.releaseLinks.
  state.fireHooks?.releaseLinks?.(state, id);
  gatehouseRemoveTiles(state, id);
  b.buildingType = BuildingType.BurningRuin;
  b.walkerId4 = 0;
  b.ruinTimer = ((b.spawnWaitRandom ?? 0) & 7) + 1;
  const o = viewOrientationOf(state, b);
  b.isFireProof = 1;
  b.size = 1;
  for (let k = 0; k < 4; k += 1) {
    const part = COMPLEX_PARTS[o][k];
    const at = complexPartOrigin(b, o, part);
    for (let i = 0; i < PART_RECTS[part].size; i += 1) {
      const rubbleId = addRubbleBuilding(state, SQUARE_CELLS[i][0] + at.x, at.y + SQUARE_CELLS[i][1]);
      const rubble = state.buildings[rubbleId];
      rubble.ruinTimer = ((rubble.spawnWaitRandom ?? 0) & 7) + 1;
      rubble.walkerId4 = 0;
      rubble.isFireProof = 1;
    }
  }
}

/**
 * Records the map rectangle of a destroyed or cleared tile area in state.routingDirty (the union of the rectangles
 * since the last routing refresh). Coordinates are map tiles, as the building records hold them.
 * @param {Object} state city state; routingDirty is created or widened
 * @param {number} x1 left column
 * @param {number} y1 top row
 * @param {number} x2 right column
 * @param {number} y2 bottom row
 * @returns {void}
 */
function markRoutingDirty(state, x1, y1, x2, y2) {
  const d = state.routingDirty;
  if (!d) {
    state.routingDirty = { x1, y1, x2, y2 };
    return;
  }
  d.x1 = Math.min(d.x1, x1);
  d.y1 = Math.min(d.y1, y1);
  d.x2 = Math.max(d.x2, x2);
  d.y2 = Math.max(d.y2, y2);
}

/**
 * Rebuilds the citizen routing grid around the tiles destroyed since the last refresh (native routing refresh after a
 * fire or a curse): the recorded rectangle grows by one tile, because a tile's cost depends on its neighbours. Does
 * nothing when no tile was destroyed or the routing grid is not built.
 * @param {Object} state city state with routingDirty and grids
 * @returns {void}
 */
export function refreshDirtyRouting(state) {
  const d = state.routingDirty;
  if (!d) return;
  state.routingDirty = null;
  refreshCitizenRouting(state, d.x1 - 1, d.y1 - 1, d.x2 + 1, d.y2 + 1, 1);
}

/**
 * Creates the fire hooks of a city state (state.fireHooks). Each hook is a function of the state and the arguments
 * that fire.js and godCurses.js pass. Hooks without a native counterpart in this port are left out, and the callers
 * skip them.
 * @returns {Object} hooks: clearBuildingTiles, clearBuildingRect, complexToRubble, clearComplexParts, placeRubble,
 *   squareOffset, removePeople, refreshRouting and setTutorialFlag; the host adds releaseLinks (buildingLinks.js)
 */
export function createFireHooks() {
  return {
    /**
     * Clears the tiles of a burnt building to plain ground (native MapClearBuildingTiles; the rubble is placed next).
     * @returns {void}
     */
    clearBuildingTiles(state, id, x, y) {
      const record = state.buildings[id];
      clearOwnedTiles(state.grids, id, record, clearedSurfaceOf(state, imageContextOf(state)),
        state.gridStart ?? state.mapOrigin ?? 0, { x, y }, (state.rubbleTypes ??= new Map()));
      markRoutingDirty(state, x, y, x + (record.size || 1) - 1, y + (record.size || 1) - 1);
    },
    clearBuildingRect,
    complexToRubble,
    clearComplexParts: complexClearParts,
    /**
     * Places rubble: with an id of an existing building it paints that building's tile, with id 0 it creates a ruin.
     * @returns {number} the new building id when one was created, else 0
     */
    placeRubble(state, id, x, y) {
      if (id) {
        paintRubbleTile(state, id, x, y);
        return 0;
      }
      return addRubbleBuilding(state, x, y);
    },
    /**
     * Offset of the i-th tile of a square building in fill order (fire.js calls it for i from 1 up to size squared).
     * @returns {number[]} [dx, dy] in tiles
     */
    squareOffset(state, i) {
      return SQUARE_CELLS[i] ?? [0, 0];
    },
    /**
     * Removes the people of a destroyed house from the census of the current city (CityPopulationRemovePeople).
     * @returns {void}
     */
    removePeople(state, count) {
      removePeopleFromCensus(state, state.currentCity ?? 0, count);
    },
    /**
     * Refreshes the citizen routing grid around the tiles destroyed since the last call (routingGrids.js).
     * @returns {void}
     */
    refreshRouting(state) {
      refreshDirtyRouting(state);
    },
    /**
     * Sets a tutorial flag of the city (TutorialSetFlag): the rule's message pops up and the build menu items it
     * controls follow the flag.
     * @returns {void}
     */
    setTutorialFlag(state, index) {
      setTutorialFlag(state, index);
    },
  };
}
