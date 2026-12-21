/**
 * Image refresh after the city view turns (native CityRotationRebuild: MapRefreshAllTiles for the road
 * images, MapRefreshRotatedBuildingImages for the buildings whose sprite depends on the surface orientation).
 *
 * The images grid stores one runtime image id per tile, chosen for the orientation that was current when the
 * tile was placed. Turning the view changes the variant of roads and of the half-turn buildings, so the grid
 * is rewritten for the new orientation here. Houses keep their evolved images (houseEvolve owns them).
 * The surface passes run first, in the native MapRefreshAllTiles order: rocks, trees, gardens, empty ground,
 * floodplain, meadow, dunes and floodplain again (surfaceImages.js, floodplainImages.js), so no rock, tree, garden,
 * floodplain or dune tile keeps an image from the previous orientation.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { MAP_SIDE, gridIndex, gridTileOfMap, mapTileGridIndex } from "../render/cityGeometry.js";
import { buildingImage, roadImage } from "./buildingImages.js";
import {
  refreshDuneImages, refreshEmptyGround, refreshFaultImages, refreshGardenImages, refreshMarshImages, refreshMeadowImages,
  refreshRockImages, refreshTreeImages, refreshWaterShoreImages,
} from "./surfaceImages.js";
import { refreshFloodplainImages } from "./floodplainImages.js";
import { sweepOfState } from "./mapSweep.js";
import { updateDeepWater } from "./deepWater.js";
import { floodListsOf } from "./floodBuild.js";
import { attachSurfaceBounds, forEachRectTile } from "./surfaceBounds.js";
import { placeEntryExitFlags, refreshPavedImages, refreshRubbleImages } from "./surfaceLoadPasses.js";
import { refreshIrrigationDitches } from "./irrigationDitchImages.js";
import { gatehouseUpdateMap, isGatehouseStripType } from "./gatehousePlacement.js";
import { refreshPyramidPartImages } from "./pyramidImages.js";

/** Terrain bits of a road and of a submerged road (the native road flags; see construction.js). */
const TERRAIN_ROAD = 64;
const TERRAIN_SUBMERGED_ROAD = 134217728;

/**
 * Returns true when a building type is one of the house types, whose images houseEvolve manages.
 * @param {number} type BuildingType value
 * @returns {boolean} whether the type is a house
 */
function isHouseType(type) {
  return type >= BuildingType.HouseCrudeHut && type <= BuildingType.HousePalatialEstate;
}

/**
 * Runs the surface image passes in the native MapRefreshAllTiles order (fault, rock, tree, garden, empty ground,
 * floodplain, meadow, marsh, dune, floodplain, water shore, rubble, roads, plazas, irrigation ditches). The flood lists
 * come from floodListsOf(state). The entry and exit flags (native MapUpdateEntryExitFlags) run only when options.markers is given.
 * A scenario file stores road images of its editor, so the road pass (MapRefreshRoads) rewrites every road tile.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {object} state city state holding the flood lists
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @param {{markers?: {entry: {x: number, y: number}, exit: {x: number, y: number}}}} [options] optional entry and exit markers
 * @returns {void}
 */
export function refreshSurfaceImages(context, state, grids, orientation, options = {}) {
  const lists = floodListsOf(state);
  attachSurfaceBounds(grids, state);
  refreshFaultImages(grids, context, orientation);
  refreshRockImages(grids, context, orientation);
  refreshTreeImages(grids, context);
  refreshGardenImages(grids, context, orientation);
  if (options.markers) placeEntryExitFlags(grids, context, options.markers, orientation);
  refreshEmptyGround(grids, context, orientation, lists, state);
  const sweep = sweepOfState(state);
  refreshFloodplainImages(grids, context, lists, sweep);
  refreshMeadowImages(grids, context);
  refreshMarshImages(grids, context, orientation, null, sweep);
  refreshDuneImages(grids, context, orientation);
  refreshFloodplainImages(grids, context, lists, sweep);
  refreshWaterShoreImages(grids, context, orientation, lists, null, sweep);
  refreshRubbleImages(grids, context);
  refreshRoadImages(context, grids, orientation);
  refreshPavedImages(grids, context, orientation, state.buildings, BuildingType.Roadblock);
  refreshIrrigationDitches(grids, context);
}

/**
 * Rewrites the image of every road tile without a building from its neighbours (native MapRefreshRoads).
 * @param {object} context game context with imageTags and runtimeImages
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @returns {void}
 */
export function refreshRoadImages(context, grids, orientation) {
  forEachRectTile(grids, (index, x, y) => {
    if ((grids.terrain[index] & (TERRAIN_ROAD | TERRAIN_SUBMERGED_ROAD)) === 0) return;
    if (grids.buildingIds[index] !== 0) return;
    const image = roadImage(context, grids, x, y, { orientation });
    if (image !== 0) grids.images[index] = image;
  });
}

/**
 * Rewrites the images grid of the roads and the non-house buildings for a surface orientation, so that the
 * sprites follow the turned view. Building images are written on every footprint tile, as placeBuilding does.
 * Surface passes are redrawn first, so no tile keeps an image from the previous orientation.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {{buildings: Array}} state city state holding the building records
 * @param {{images: Uint8Array | Uint32Array, buildingIds: Uint16Array, terrain: Uint32Array, footprints: Uint8Array, random: Uint8Array}} grids the city grids (the map renderer)
 * @param {number} orientation the new native city orientation (0, 2, 4 or 6)
 * @returns {void}
 */
export function refreshRotatedImages(context, state, grids, orientation) {
  refreshSurfaceImages(context, state, grids, orientation);
  refreshRotatedBuildingImages(context, state, grids, orientation);
}

/** Margin of the deep water update around the refreshed rectangle (native MapRefreshWater: x0 - 5 to x1 + 5). */
const DEEP_WATER_MARGIN = 5;

/**
 * Rewrites the images of the map sweep of the river of blood (native CityTickPhase sweep branch): the water images
 * (MapRefreshWater, which first updates the deep water flags five tiles around the rectangle since the native call
 * sets its flags argument), the marsh images (MapRefreshMarshland), then the view-dependent building images. The whole
 * map pass keeps the native corner order (0, 0, map height - 1, map width - 1).
 * @param {object} context game context with imageTags and runtimeImages
 * @param {Object} state city state with the sweep, the flood lists, gridStart and buildings
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @param {{left: number, top: number, right: number, bottom: number} | null} rect map-tile rectangle, null for the whole map
 * @returns {void}
 */
export function refreshSweepImages(context, state, grids, orientation, rect) {
  const bounds = attachSurfaceBounds(grids, state);
  if (!bounds.whole) {
    const area = rect ?? { left: 0, top: 0, right: bounds.height - 1, bottom: bounds.width - 1 };
    updateDeepWater(grids.terrain, bounds, area.left - DEEP_WATER_MARGIN, area.top - DEEP_WATER_MARGIN,
      area.right + DEEP_WATER_MARGIN, area.bottom + DEEP_WATER_MARGIN);
  }
  let gridRect = null;
  if (rect) {
    const first = gridTileOfMap(Math.max(rect.left, 0), Math.max(rect.top, 0), state.gridStart ?? 0);
    const last = gridTileOfMap(Math.min(rect.right, (state.mapWidth ?? MAP_SIDE) - 1),
      Math.min(rect.bottom, (state.mapHeight ?? MAP_SIDE) - 1), state.gridStart ?? 0);
    gridRect = { left: first.x, top: first.y, right: last.x, bottom: last.y };
    if (gridRect.right < gridRect.left || gridRect.bottom < gridRect.top) gridRect = null;
    if (!gridRect) return refreshRotatedBuildingImages(context, state, grids, orientation);
  }
  const sweep = sweepOfState(state);
  attachSurfaceBounds(grids, state);
  refreshWaterShoreImages(grids, context, orientation, floodListsOf(state), gridRect, sweep);
  refreshMarshImages(grids, context, orientation, gridRect, sweep);
  refreshRotatedBuildingImages(context, state, grids, orientation);
}

/**
 * Rewrites the building images that depend on the view (native MapRefreshRotatedBuildingImages, the saved-game step
 * InitRotatedBuildings that the map sweep also runs): gatehouses, pyramids from their roots and the other buildings.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {{buildings: Array}} state city state holding the building records
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @returns {void}
 */
export function refreshRotatedBuildingImages(context, state, grids, orientation) {
  for (const building of state.buildings) {
    if (!building || building.state !== BuildingState.InUse || isHouseType(building.buildingType)) continue;
    // Native MapRefreshRotatedBuildingImages: a gatehouse redraws its four parts for the new view.
    if (isGatehouseStripType(building.buildingType)) {
      gatehouseUpdateMap(context, state, grids, building.id, state.godConfig?.godStatus ?? state.godStatus ?? null, Math.trunc(orientation / 2));
      continue;
    }
    // Native MapRefreshRotatedBuildingImages: a pyramid redraws its parts from its root, every other part is skipped.
    if (building.buildingType === BuildingType.Pyramid) {
      if (building.subtype === 0) refreshPyramidPartImages(state, building.id, { context, rotation: Math.trunc(orientation / 2) });
      continue;
    }
    const anchor = mapTileGridIndex(building.x, building.y, state.gridStart);
    const image = buildingImage(context, building.buildingType, { orientation, random: grids.random?.[anchor] ?? 0 });
    if (image === 0) continue;
    const size = building.size || 1;
    for (let row = 0; row < size; row++) {
      for (let col = 0; col < size; col++) {
        const tile = gridTileOfMap(building.x + col, building.y + row, state.gridStart);
        if (tile.x >= MAP_SIDE || tile.y >= MAP_SIDE) continue;
        const index = gridIndex(tile.x, tile.y);
        if (grids.buildingIds[index] === building.id) grids.images[index] = image;
      }
    }
  }
}
