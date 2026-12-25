/**
 * The ground breaking of an earthquake (native EarthquakeBreakTile of game/events/EarthquakeTile.c with the host
 * callbacks of QuakeBreakTile, and ScenarioEarthquakeTileFree of game/events/EventQueries.c). A broken tile burns its
 * building, clears its terrain, becomes an open fault and raises dust; the gardens, roads and plazas are redrawn and the
 * routing around the tile is updated. Coordinates are map-relative: grid index = mapOrigin + y * 228 + x.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { destroyByFire, destroyLinkedParts } from "./fire.js";
import { refreshGardenImages, setFaultImage, surroundOf } from "./surfaceImages.js";
import { refreshRoadImages } from "./rotationImages.js";
import { refreshPavedImages } from "./surfaceLoadPasses.js";
import { buildWallRouting, updateCitizenRect, updateNoncitizenRect } from "./routingGrids.js";
import { spawnDust, COLLAPSE_SOUND } from "./collapseDust.js";
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Terrain that stops a crack (native TerrainFlagRock, TerrainFlagWater and TerrainFlagElevation). */
const CRACK_BLOCKING_TERRAIN = 2 | 4 | 512;
/** Fault mode of a broken tile (native MapSetFaultImage mode 1). */
const OPEN_FAULT = 1;

/**
 * Whether a crack can run into a tile (native ScenarioEarthquakeTileFree): it is no rock, water or raised ground.
 * @param {Object} state city state with grids.terrain and mapOrigin
 * @param {number} x map column
 * @param {number} y map row
 * @returns {boolean} true when the tile can break
 */
export function earthquakeTileFree(state, x, y) {
  const index = (state.mapOrigin ?? 0) + y * MAP_SIDE + x;
  return (state.grids.terrain[index] & CRACK_BLOCKING_TERRAIN) === 0;
}

/**
 * Breaks one tile (native EarthquakeBreakTile).
 * @param {Object} state city state with grids, buildings, mapOrigin, mapWidth, mapHeight, lifecycleContext (the image
 *   context), cityOrientation and the optional soundEffect host hook
 * @param {number} x map column
 * @param {number} y map row
 * @returns {void}
 */
export function earthquakeBreakTile(state, x, y) {
  const grids = state.grids;
  const origin = state.mapOrigin ?? 0;
  const tile = origin + y * MAP_SIDE + x;
  const building = grids.buildingIds[tile];
  if (building !== 0) {
    destroyByFire(state, building, 0);
    destroyLinkedParts(state, building, 1);
    state.soundEffect?.(state, COLLAPSE_SOUND);
  }
  if (grids.buildingIds[tile] !== 0) state.buildings[grids.buildingIds[tile]].state = BuildingState.DeletedByGame;
  grids.terrain[tile] = 0;
  const context = state.lifecycleContext ?? null;
  const orientation = state.cityOrientation ?? 0;
  setFaultImage(grids, context, orientation, tile % MAP_SIDE, Math.floor(tile / MAP_SIDE), OPEN_FAULT);
  refreshGardenImages(grids, context, orientation, surroundOf(state, context));
  refreshRoadImages(context, grids, orientation, state);
  refreshPavedImages(grids, context, orientation, state.buildings, BuildingType.Roadblock, surroundOf(state, context));
  updateCitizenRect(state, x - 1, y - 1, x + 1, y + 1, 1);
  updateNoncitizenRect(state, x - 1, y - 1, x + 1, y + 1);
  buildWallRouting(state);
  spawnDust(state, x, y, 1, true);
}
