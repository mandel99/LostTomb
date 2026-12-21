/**
 * Image rebuild after a saved game or a scenario is loaded (native SavedGameInitialize and MapLoadResetLive). The native
 * code clears the whole map image grid, turns shrubs into trees, writes the building tile images (InitBuildingTiles),
 * runs MapRefreshAllTiles with no flood lists (the flood tile lists are cleared at load), builds the flood lists, marks
 * the garden tiles (InitGardens) and refreshes the rotated buildings (InitRotatedBuildings).
 *
 * Ported building tile images: the base-image types (buildingImage) and the house levels (houseLevelImage for a house
 * with population, houseMergedImage for a merged house, else the vacant lot). The other building kinds (venues with
 * plazas, temple complexes, monuments, docks and wharves, gatehouses, farms, forts, the storage yard, the native hut)
 * keep the image of the loaded grid on their footprint tiles; their native constructors are not ported here, and the
 * count of those tiles is returned so the caller can report it.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { buildingImage, groupRuntimeId, houseLevelImage, houseMergedImage } from "./buildingImages.js";
import { buildFloodLists } from "./floodBuild.js";
import { mapTileGridIndex, gridTileOfMap, MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { refreshSurfaceImages } from "./rotationImages.js";
import { attachSurfaceBounds, forEachDiamondTile } from "./surfaceBounds.js";

/** Terrain bits used here (native TerrainFlag values). */
const TERRAIN_TREE = 1;
const TERRAIN_SHRUB = 16;
const TERRAIN_GARDEN = 32;

/** Footprint bit of a fixed-image tile, cleared on garden tiles by the native garden marking. */
const PROPERTY_FIXED_IMAGE = 128;

/** Native sprite group of the garden images, and the number of images the garden marking accepts. */
const GARDEN_GROUP = 328;
const GARDEN_IMAGE_COUNT = 8;

/** Lowest and highest house BuildingType values. */
const FIRST_HOUSE = BuildingType.HouseCrudeHut;
const LAST_HOUSE = BuildingType.HousePalatialEstate;

/**
 * Turns every shrub tile of the map diamond into a tree tile (native MapTerrainShrubToTree).
 * @param {{terrain: Uint32Array}} grids city grids with attached surface bounds
 * @returns {void}
 */
export function shrubsToTrees(grids) {
  forEachDiamondTile(grids, (index) => {
    if ((grids.terrain[index] & TERRAIN_SHRUB) !== 0) grids.terrain[index] = ((grids.terrain[index] & ~TERRAIN_SHRUB) | TERRAIN_TREE) >>> 0;
  });
}

/**
 * Marks the garden tiles (native MapTerrainMarkGardens): a diamond tile whose image lies in the first eight images of the
 * garden group gets the garden terrain flag and loses the fixed-image property bit.
 * @param {{images: Uint32Array | Uint8Array, terrain: Uint32Array, footprints: Uint8Array}} grids city grids with surface bounds
 * @param {object | null} context game context with imageTags and runtimeImages
 * @returns {void}
 */
export function markGardens(grids, context) {
  const first = groupRuntimeId(context, GARDEN_GROUP);
  if (first === null) return;
  forEachDiamondTile(grids, (index) => {
    const image = grids.images[index];
    if (image < first || image >= first + GARDEN_IMAGE_COUNT) return;
    grids.terrain[index] = (grids.terrain[index] | TERRAIN_GARDEN) >>> 0;
    grids.footprints[index] &= ~PROPERTY_FIXED_IMAGE;
  });
}

/**
 * Image of a building footprint tile that the native BuildingConstructionAddToMap writes, for the ported kinds.
 * @param {object} context game context
 * @param {object} building building record
 * @param {number} random grid random byte at the anchor tile
 * @param {number} orientation surface orientation
 * @returns {number} runtime image id, or 0 when this kind is not ported
 */
function portedBuildingImage(context, building, random, orientation) {
  const type = building.buildingType;
  if (type >= FIRST_HOUSE && type <= LAST_HOUSE) {
    if (building.houseIsMerged) return houseMergedImage(context, type);
    return building.housePopulation > 0 ? houseLevelImage(context, type, random) : buildingImage(context, type, { orientation, random });
  }
  return buildingImage(context, type, { orientation, random });
}

/**
 * Writes the image of every footprint tile of every used building (native InitBuildingTiles). Kinds that are not ported
 * keep the image the grid held before the clear.
 * @param {object} context game context
 * @param {{buildings: Array, gridStart?: number}} state city state
 * @param {object} grids city grids
 * @param {Uint32Array | Uint8Array} saved the images before the clear
 * @param {number} orientation surface orientation
 * @returns {{ported: number, kept: number}} tile counts written from the port and kept from the loaded grid
 */
function writeBuildingTiles(context, state, grids, saved, orientation) {
  let ported = 0;
  let kept = 0;
  for (const building of state.buildings) {
    if (!building || building.state === BuildingState.Unused) continue;
    const anchor = mapTileGridIndex(building.x, building.y, state.gridStart ?? 0);
    const image = portedBuildingImage(context, building, grids.random?.[anchor] ?? 0, orientation);
    const size = building.size || 1;
    for (let row = 0; row < size; row++) {
      for (let col = 0; col < size; col++) {
        const tile = gridTileOfMap(building.x + col, building.y + row, state.gridStart ?? 0);
        if (tile.x >= MAP_SIDE || tile.y >= MAP_SIDE) continue;
        const index = gridIndex(tile.x, tile.y);
        if (grids.buildingIds[index] !== building.id) continue;
        if (image !== 0) {
          grids.images[index] = image;
          ported++;
        } else {
          grids.images[index] = saved[index];
          kept++;
        }
      }
    }
  }
  // Tiles that carry a building id outside the footprint square (the venue plaza tiles, native MapAddVenuePlazaTiles,
  // which is not ported) keep the loaded image.
  for (let index = 0; index < grids.buildingIds.length; index++) {
    if (grids.buildingIds[index] === 0 || grids.images[index] !== 0 || saved[index] === 0) continue;
    grids.images[index] = saved[index];
    kept++;
  }
  return { ported, kept };
}

/**
 * Rebuilds the map image grid after a load, in the native order: clear, shrubs to trees, building tiles, the surface
 * passes with no flood lists, flood list build, garden marking and the rotated buildings.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {object} state city state (buildings, map size, grid start, grids)
 * @param {object} grids city grids (the map renderer)
 * @param {number} orientation surface orientation
 * @param {{markers?: object}} [options] entry and exit markers of the scenario (not given in the map editor)
 * @returns {{ported: number, kept: number}} building tile counts, see writeBuildingTiles
 */
export function rebuildMapImages(context, state, grids, orientation, options = {}) {
  attachSurfaceBounds(grids, state);
  const saved = grids.images.slice();
  grids.images.fill(0);
  shrubsToTrees(grids);
  const counts = writeBuildingTiles(context, state, grids, saved, orientation);
  const lists = { floodLists: state.floodLists, flood: state.flood };
  state.floodLists = undefined;
  state.flood = undefined;
  try {
    refreshSurfaceImages(context, state, grids, orientation, options);
  } finally {
    state.floodLists = lists.floodLists;
    state.flood = lists.flood;
  }
  buildFloodLists(state);
  markGardens(grids, context);
  return counts;
}
