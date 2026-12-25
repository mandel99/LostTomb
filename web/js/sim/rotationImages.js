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
import { MAP_SIDE, gridTileOfMap } from "../render/cityGeometry.js";
import { roadImage } from "./buildingImages.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import {
  refreshDuneImages, refreshEmptyGround, refreshFaultImages, refreshGardenImages, refreshMarshImages, refreshMeadowImages,
  refreshRockImages, refreshTreeImages, refreshWaterShoreImages,
} from "./surfaceImages.js";
import { refreshFloodplainImages } from "./floodplainImages.js";
import { sweepOfState } from "./mapSweep.js";
import { updateDeepWater } from "./deepWater.js";
import { floodListsOf } from "./floodBuild.js";
import {
  attachSurfaceBounds, ensureSurfaceBounds, forEachClippedRectTile, forEachDiamondTile, surfaceBoundsOf,
} from "./surfaceBounds.js";
import { placeEntryExitFlags, refreshPavedImages, refreshRubbleImages } from "./surfaceLoadPasses.js";
import { refreshIrrigationDitches } from "./irrigationDitchImages.js";
import { refreshChannelRegion, updateChannelImages } from "./imageRefresh.js";
import { refreshRotatedBuildingImages } from "./rotatedBuildings.js";

/** Terrain bit of a road (TerrainFlagRoad). */
const TERRAIN_ROAD = 64;
/** Terrain bit of a building tile (TerrainFlagBuilding), which the road pass skips. */
const TERRAIN_BUILDING = 8;

/**
 * Runs the surface image passes in the native MapRefreshAllTiles order (fault, rock, tree, garden, empty ground,
 * floodplain, meadow, marsh, dune, floodplain, water shore, rubble, roads, plazas, irrigation ditches). The flood lists
 * come from floodListsOf(state). The entry and exit flags (native MapUpdateEntryExitFlags) run with
 * options.markers or the city's state.landMarkers.
 * A scenario file stores road images of its editor, so the road pass (MapRefreshRoads) rewrites every road tile.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {object} state city state holding the flood lists
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @param {{markers?: {entry: {x: number, y: number}, exit: {x: number, y: number}}, keepFlags?: boolean}} [options] optional
 *   entry and exit markers; keepFlags leaves the standing entry and exit flags alone, for a refresh after a construction,
 *   which the native commit does by regions without MapRefreshAllTiles (each native full pass sets new flags)
 * @returns {void}
 */
export function refreshSurfaceImages(context, state, grids, orientation, options = {}) {
  const lists = floodListsOf(state);
  const markers = options.keepFlags ? null : options.markers ?? state.landMarkers ?? null;
  attachSurfaceBounds(grids, state);
  refreshFaultImages(grids, context, orientation);
  const refreshRocks = () => refreshRockImages(grids, context, orientation, state.buildings ?? null);
  if (options.keepFlags) withoutFlagTiles(state, grids, refreshRocks);
  else refreshRocks();
  refreshTreeImages(grids, context);
  refreshGardenImages(grids, context, orientation);
  if (markers) {
    const placed = placeEntryExitFlags(grids, context, markers, orientation);
    // Native PlaceMarker keeps the flag tiles (entryX, entryY, exitX, exitY) for the removal before a turn.
    if (placed.entry) state.entryFlag = placed.entry;
    if (placed.exit) state.exitFlag = placed.exit;
  }
  refreshEmptyGround(grids, context, orientation, lists, state);
  const sweep = sweepOfState(state);
  refreshFloodplainImages(grids, context, lists, sweep);
  refreshMeadowImages(grids, context);
  refreshMarshImages(grids, context, orientation, null, sweep);
  refreshDuneImages(grids, context, orientation);
  refreshFloodplainImages(grids, context, lists, sweep);
  refreshWaterShoreImages(grids, context, orientation, lists, null, sweep);
  refreshRubbleImages(grids, context);
  refreshRoadImages(context, grids, orientation, state);
  refreshPavedImages(grids, context, orientation, state.buildings, BuildingType.Roadblock);
  refreshIrrigationDitches(grids, context);
  // MapRefreshAllTiles ends with the channel pass over the whole map (MapRefreshChannelRegion).
  refreshChannelRegion(state, 0, 0, (state.mapWidth ?? MAP_SIDE) - 1, (state.mapHeight ?? MAP_SIDE) - 1, grids);
}

/**
 * Runs a pass while the standing entry and exit flag tiles are no rock, so that the rock pass keeps their pictures.
 * @param {Object} state city state with entryFlag and exitFlag (the last placement's or the save's x and y)
 * @param {object} grids the city grids with attached surface bounds
 * @param {() => void} pass the pass to run
 * @returns {void}
 */
function withoutFlagTiles(state, grids, pass) {
  const bounds = surfaceBoundsOf(grids);
  const flags = bounds.whole ? [] : [state.entryFlag, state.exitFlag].filter((flag) => flag);
  const kept = flags.map((flag) => bounds.origin + flag.y * MAP_SIDE + flag.x).map((index) => ({ index, terrain: grids.terrain[index] }));
  for (const { index } of kept) grids.terrain[index] = (grids.terrain[index] & ~TERRAIN_ANY_ROCK) >>> 0;
  pass();
  for (const { index, terrain } of kept) grids.terrain[index] = terrain;
}

/**
 * Rewrites the image of every road tile without water and building from its neighbours (native MapRefreshRoads).
 * @param {object} context game context with imageTags and runtimeImages
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @param {Object | null} [state] city state whose flood objects that are no floodplain take the floodplain pictures
 * @param {Object | Object[] | null} [rect] grid corners of a region pass (native MapRefreshRoadRegion), or the whole map
 * @returns {void}
 */
export function refreshRoadImages(context, grids, orientation, state = null, rect = null) {
  const floodObjects = state ? inactiveFloodTiles(state) : undefined;
  forEachClippedRectTile(grids, rect, (index, x, y) => {
    if ((grids.terrain[index] & TERRAIN_ROAD) === 0 || (grids.terrain[index] & (TERRAIN_WATER | TERRAIN_BUILDING)) !== 0) return;
    if (grids.buildingIds[index] !== 0) return;
    const image = roadImage(context, grids, x, y, { orientation, floodObjects, buildings: state?.buildings });
    if (image !== 0) grids.images[index] = image;
  });
}

/**
 * Refreshes the images around changed flood tiles (the region passes of native FloodTileUpdateLive): the canals around a
 * tile the water left take their image with water first, then floodplain, water, roads and canals follow, each over its
 * own margin around each tile. The rest of the map keeps its images. The flood step calls this for one tile at a time,
 * before the next tile changes, as the native update does: an image at the edge of a step keeps what the tiles around
 * it were when it was last drawn.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {object} state city state holding the flood lists and the map sweep
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @param {Array<{x: number, y: number, margins: {floodplain: number[], water: number, road: number, channelSet?: number}}>} tiles
 *   changed flood tiles in map coordinates; the floodplain margin has a value before and one after the tile
 * @returns {void}
 */
export function refreshFloodTiles(context, state, grids, orientation, tiles) {
  const lists = floodListsOf(state);
  const sweep = sweepOfState(state);
  const { left, top } = ensureSurfaceBounds(grids, state);
  const around = (tile, before, after = before) => ({
    left: left + tile.x - before, top: top + tile.y - before, right: left + tile.x + after, bottom: top + tile.y + after,
  });
  for (const { x, y, margins } of tiles) {
    const reach = margins.channelSet ?? 0;
    if (reach > 0) updateChannelImages(state, x - reach, y - reach, x + reach, y + reach, grids);
  }
  refreshFloodplainImages(grids, context, lists, sweep, tiles.map((tile) => around(tile, ...tile.margins.floodplain)));
  refreshWaterShoreImages(grids, context, orientation, lists, tiles.map((tile) => around(tile, tile.margins.water)), sweep);
  // An emptied farm field (road margin 0) runs neither the road nor the canal pass.
  const roadTiles = tiles.filter((tile) => tile.margins.road > 0);
  refreshRoadImages(context, grids, orientation, state, roadTiles.map((tile) => around(tile, tile.margins.road)));
  for (const { x, y, margins } of roadTiles) {
    refreshChannelRegion(state, x - margins.road, y - margins.road, x + margins.road, y + margins.road, grids);
  }
}

/**
 * Rewrites the water images of the whole map (native MapRefreshWater of the month end, without the deep water pass).
 * @param {object} context game context with imageTags and runtimeImages
 * @param {object} state city state holding the flood lists and the map sweep
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @returns {void}
 */
export function refreshWaterImages(context, state, grids, orientation) {
  attachSurfaceBounds(grids, state);
  refreshWaterShoreImages(grids, context, orientation, floodListsOf(state), null, sweepOfState(state));
}

/** Footprint byte bits of the building size less one (native low nibble of propertyFlags). */
const FOOTPRINT_SIZE_MASK = 15;
/** Edge byte bits of the tile position in its footprint (row * 8 + column) and the draw flag. */
const EDGE_POSITION_MASK = 63;
const DRAW_TILE_FLAG = 64;
/** Largest footprint size less one whose draw corner the pass moves (native kind <= 5). */
const LARGEST_CORNER_KIND = 5;
/** Footprint row stride of the edge position (native row * 8). */
const EDGE_ROW = 8;
/** Terrain bit of water (native TerrainFlagWater), the tiles whose bridge piece turns. */
const TERRAIN_WATER = 4;
/** Bridge piece directions (native WalkerDirection) and the turn of a right compass turn (native bridgeTurn 1). */
const Direction = Object.freeze({ topRight: 1, right: 2, bottomRight: 3, bottom: 4, bottomLeft: 5, left: 6 });
const RIGHT_TURN = 1;

/** Terrain bits of any rock (native TerrainMaskAnyRock: rock, ore rock, second ore rock and monument rock). */
const TERRAIN_ANY_ROCK = 2 | 1048576 | 2097152 | 536870912;

/**
 * Removes the entry and exit flags of the old view (native MapUpdateEntryExitFlags with remove set): the flag tiles lose
 * every rock bit. Like the native pass the tile is the map origin plus the saved flag row and column, not the saved tile.
 * @param {Object} state city state with entryFlag and exitFlag (the last placement's or the save's x and y)
 * @param {object} grids the city grids with attached surface bounds
 * @returns {void}
 */
export function removeEntryExitFlags(state, grids) {
  const bounds = surfaceBoundsOf(grids);
  // Without a loaded map (the placement's whole-grid case) there are no flags.
  if (bounds.whole) return;
  const origin = bounds.origin;
  for (const flag of [state.entryFlag, state.exitFlag]) {
    if (!flag) continue;
    const index = origin + flag.y * MAP_SIDE + flag.x;
    grids.terrain[index] = (grids.terrain[index] & ~TERRAIN_ANY_ROCK) >>> 0;
  }
}

/**
 * Moves the draw flag of every footprint to the corner of the new view (native MapUpdateOrientationCorners): single
 * tiles keep it, and a tile of a footprint of size 2 to 6 gets it when its position is the bottom-left (view 0),
 * bottom-right (6), top-right (4) or top-left (2) corner.
 * @param {object} grids the city grids with footprints and edges
 * @param {number} orientation the new native city orientation (0, 2, 4 or 6)
 * @returns {void}
 */
export function updateOrientationCorners(grids, orientation) {
  forEachDiamondTile(grids, (index) => {
    const kind = grids.footprints[index] & FOOTPRINT_SIZE_MASK;
    let marker = grids.edges[index];
    const position = marker & EDGE_POSITION_MASK;
    if (kind === 0) {
      grids.edges[index] = marker | DRAW_TILE_FLAG;
      return;
    }
    marker &= ~DRAW_TILE_FLAG & 255;
    grids.edges[index] = marker;
    if (kind > LARGEST_CORNER_KIND) return;
    const match = (orientation === 0 && position === kind * EDGE_ROW) || (orientation === 6 && position === kind * (EDGE_ROW + 1)) ||
      (orientation === 4 && position === kind) || (orientation === 2 && position === 0);
    if (match) grids.edges[index] = marker | DRAW_TILE_FLAG;
  });
}

/**
 * Turns the bridge pieces on water tiles with the view (native MapRotateBridgeSprites).
 * @param {object} grids the city grids with terrain and tileDirection (the bridge piece bytes)
 * @param {number} turn native bridgeTurn: 1 for a right compass turn, else the left mapping
 * @returns {void}
 */
export function rotateBridgeSprites(grids, turn) {
  if (!grids.tileDirection) return;
  const right = turn === RIGHT_TURN;
  forEachDiamondTile(grids, (index) => {
    if ((grids.terrain[index] & TERRAIN_WATER) === 0) return;
    const direction = grids.tileDirection[index];
    let turned;
    switch (direction) {
      case Direction.topRight: turned = right ? Direction.left : Direction.bottom; break;
      case Direction.right: turned = Direction.bottomLeft; break;
      case Direction.bottomRight: turned = right ? Direction.bottom : Direction.left; break;
      case Direction.bottom: turned = right ? Direction.topRight : Direction.bottomRight; break;
      case Direction.bottomLeft: turned = Direction.right; break;
      case Direction.left: turned = right ? Direction.bottomRight : Direction.topRight; break;
      default: return;
    }
    grids.tileDirection[index] = turned;
  });
}

/**
 * Rebuilds the map for a turned view (native CityRotationRebuild, its map part): the draw corners, the surface passes
 * (MapRefreshAllTiles, which places the entry and exit flags again), the view-dependent buildings and the bridge pieces.
 * The flags of the old view are removed first (MapUpdateEntryExitFlags with its remove flag).
 * @param {object} context game context with imageTags and runtimeImages
 * @param {{buildings: Array}} state city state holding the building records
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the new native city orientation (0, 2, 4 or 6)
 * @param {number} [bridgeTurn] native bridgeTurn of the compass command
 * @returns {void}
 */
export function refreshRotatedImages(context, state, grids, orientation, bridgeTurn = 0) {
  attachSurfaceBounds(grids, state);
  removeEntryExitFlags(state, grids);
  updateOrientationCorners(grids, orientation);
  refreshSurfaceImages(context, state, grids, orientation);
  refreshRotatedBuildingImages(context, state, grids, orientation);
  rotateBridgeSprites(grids, bridgeTurn);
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

export { refreshRotatedBuildingImages };
