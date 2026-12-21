/**
 * Building destruction hooks of the fire port (state.fireHooks): the building tiles are cleared, rubble is placed
 * on them and the empty ground images of the cleared tiles are refreshed. Used by fire.js (destroyByFire) and the
 * curses of godCurses.js. Original owners: game/building/fire.c (MapClearBuildingRect, AddRubbleTile,
 * BuildingDestroyByFire), game/building/LifecycleData.c (the square fill order), game/map (surface refresh).
 * Map coordinates are converted to grid tiles with state.mapOrigin: grid index = mapOrigin + y * 228 + x.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { rubbleImage } from "./groundImages.js";
import { emptyGroundImage } from "./surfaceImages.js";
import { refreshCitizenRouting } from "./routingGrids.js";

/** Terrain flag of a building tile (map/TerrainFlags.h: Building). */
const TERRAIN_BUILDING = 8;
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
 * Converts a map tile to its grid index and grid x/y (grids use grid tile x/y; index = y * 228 + x).
 * @param {Object} state city state with mapOrigin
 * @param {number} x map column
 * @param {number} y map row
 * @returns {{index:number, gx:number, gy:number}} the grid index and the grid tile coordinates
 */
function gridTile(state, x, y) {
  const index = (state.mapOrigin ?? 0) + y * GRID_STRIDE + x;
  return { index, gx: index % GRID_STRIDE, gy: Math.floor(index / GRID_STRIDE) };
}

/**
 * Returns the empty ground or rubble image context kept by the UI (state.evolveContext.imageContext), or null
 * before the game images are loaded.
 * @param {Object} state city state
 * @returns {object|null} game image context
 */
function imageContextOf(state) {
  return state.evolveContext?.imageContext ?? null;
}

/**
 * Clears the tiles of a rectangle that still belong to a building: the building flag and id are removed and the
 * tile takes its empty ground image (MapClearBuildingRect); the building type is kept in state.rubbleTypes by tile index.
 * @param {Object} state city state with grids and mapOrigin
 * @param {number} id building id owning the tiles
 * @param {number} x rectangle map column
 * @param {number} y rectangle map row
 * @param {number} width rectangle width in tiles
 * @param {number} height rectangle height in tiles
 * @returns {void}
 */
export function clearBuildingRect(state, id, x, y, width, height) {
  const grids = state.grids;
  const context = imageContextOf(state);
  for (let py = y; py < y + height; py += 1) {
    for (let px = x; px < x + width; px += 1) {
      const { index, gx, gy } = gridTile(state, px, py);
      if (grids.buildingIds[index] !== id) continue;
      // The cleared tile remembers the type of its building for the rubble info (ChunkBuildingTypes; burning ruins are not recorded).
      const owner = state.buildings?.[id];
      if (id && owner && owner.buildingType !== BuildingType.BurningRuin) (state.rubbleTypes ??= new Map()).set(index, owner.buildingType);
      grids.terrain[index] = (grids.terrain[index] & ~TERRAIN_BUILDING) >>> 0;
      grids.buildingIds[index] = 0;
      grids.images[index] = emptyGroundImage(grids, gx, gy, context);
    }
  }
  markRoutingDirty(state, x, y, x + width - 1, y + height - 1);
}

/**
 * Paints one rubble tile for a building id: the tile is owned by the building and shows a rubble image.
 * @param {Object} state city state with grids
 * @param {number} id owning building id
 * @param {number} x map column
 * @param {number} y map row
 * @returns {void}
 */
function paintRubbleTile(state, id, x, y) {
  const grids = state.grids;
  const { index, gx, gy } = gridTile(state, x, y);
  grids.terrain[index] = (grids.terrain[index] | TERRAIN_BUILDING) >>> 0;
  grids.buildingIds[index] = id;
  grids.images[index] = rubbleImage(grids, gx, gy, imageContextOf(state));
  markRoutingDirty(state, x, y, x, y);
}

/**
 * Creates a burning ruin record at a tile (AddRubbleTile): the next free building id is used and the tile is painted.
 * @param {Object} state city state with buildings
 * @param {number} x map column
 * @param {number} y map row
 * @returns {number} the new building id
 */
function addRubbleBuilding(state, x, y) {
  const id = (state.highestBuildingId ?? state.buildings.length - 1) + 1;
  state.buildings[id] = {
    id, state: BuildingState.InUse, buildingType: BuildingType.BurningRuin, x, y,
    gridOffset: (state.mapOrigin ?? 0) + y * GRID_STRIDE + x, size: 1, houseSize: 0, housePopulation: 0,
    subtype: 0, prevPartBuildingId: 0, nextPartBuildingId: 0, fireRisk: 0, damageRisk: 0, ruinTimer: 0,
    isFireProof: 1, spawnWaitRandom: 0, ruinHasPlague: 0, resourceId: 0, distanceFromEntry: 0,
  };
  state.highestBuildingId = id;
  paintRubbleTile(state, id, x, y);
  return id;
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
  refreshCitizenRouting(state, d.x1 - 1, d.y1 - 1, d.x2 + 1, d.y2 + 1);
}

/**
 * Creates the fire hooks of a city state (state.fireHooks). Each hook is a function of the state and the arguments
 * that fire.js and godCurses.js pass. Hooks without a native counterpart in this port are left out, and the callers
 * skip them.
 * @returns {Object} hooks: clearBuildingTiles, clearBuildingRect, placeRubble, squareOffset, removePeople, releaseLinks,
 *   refreshRouting and setTutorialFlag
 */
export function createFireHooks() {
  return {
    clearBuildingTiles(state, id, x, y) {
      const size = state.buildings[id]?.size ?? 1;
      clearBuildingRect(state, id, x, y, size, size);
    },
    clearBuildingRect,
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
     * Removes the people of a destroyed house from the city population.
     * @returns {void}
     */
    removePeople(state, count) {
      state.city.population = Math.max(0, (state.city.population ?? 0) - count);
    },
    /**
     * Unlinks the multi-part links of a destroyed building from its neighbours.
     * @returns {void}
     */
    releaseLinks(state, id) {
      const b = state.buildings[id];
      if (!b) return;
      const prev = state.buildings[b.prevPartBuildingId];
      const next = state.buildings[b.nextPartBuildingId];
      if (prev && prev.nextPartBuildingId === id) prev.nextPartBuildingId = 0;
      if (next && next.prevPartBuildingId === id) next.prevPartBuildingId = 0;
      b.prevPartBuildingId = 0;
      b.nextPartBuildingId = 0;
    },
    /**
     * Refreshes the citizen routing grid around the tiles destroyed since the last call (routingGrids.js).
     * @returns {void}
     */
    refreshRouting(state) {
      refreshDirtyRouting(state);
    },
    /**
     * Sets a tutorial flag of the city.
     * @returns {void}
     */
    setTutorialFlag(state, index) {
      if (Array.isArray(state.tutorialFlags)) state.tutorialFlags[index] = 1;
    },
  };
}
