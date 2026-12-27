/**
 * Image rebuild after a saved game or a scenario is loaded (native SavedGameInitialize and MapLoadResetLive). The native
 * code clears the whole map image grid, turns shrubs into trees, writes the building tile images (InitBuildingTiles),
 * runs MapRefreshAllTiles with no flood lists (the flood tile lists are cleared at load), builds the flood lists, marks
 * the garden tiles (InitGardens) and refreshes the rotated buildings (InitRotatedBuildings).
 *
 * Ported building tile images: the base-image types (buildingImage) and the house levels (houseLevelImage for a house
 * with population, houseMergedImage for a merged house, else the vacant lot). Venues lay their plaza and stage images
 * (addVenueTiles); a pyramid, a gatehouse, a royal tomb part, a water lift, a farm, an obelisk and the linked tiles of a
 * fort and a storage yard run their own map update. The kinds that turn with the view (temple complexes, the other
 * monuments, docks and wharves, shrines and statues) hold the image of the loaded grid until refreshRotatedBuildingImages,
 * the last step, draws them. The count of the held tiles is returned.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { crtRandomNext } from "./random.js";
import { clearBuildingRect } from "./destruction.js";
import { placeFarmGround } from "./farmOperations.js";
import { isFarmType } from "./farmTypes.js";
import { obeliskStageImage, obeliskUpdateImage } from "./obeliskWork.js";
import { YARD_BAY_LINKS, isStorageYard, loadedBayImage } from "./storage.js";
import { buildingImage, groupRuntimeId, houseLevelImage, houseMergedImage } from "./buildingImages.js";
import { buildFloodLists } from "./floodBuild.js";
import { mapTileGridIndex, gridTileOfMap, MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { refreshSurfaceImages } from "./rotationImages.js";
import { refreshRotatedBuildingImages } from "./rotatedBuildings.js";
import { revalidateWaterImages } from "./waterRevalidation.js";
import { refreshPyramidPartImages } from "./pyramidImages.js";
import { attachSurfaceBounds, forEachDiamondTile } from "./surfaceBounds.js";
import { gatehouseUpdateMap, isGatehouseStripType } from "./gatehousePlacement.js";
import { refreshWallRegion } from "./imageRefresh.js";
import { royalTombUpdateMap } from "./royalTombImages.js";
import { isRoyalTombType } from "./royalTombProgress.js";
import { updateWaterLiftImage, waterLiftImageBases } from "./waterLifts.js";
import { placeSurfaceSquare, surroundOf } from "./surfaceImages.js";
import { isVenueType, addVenuePlazaTiles, venueOrientationImages, VenueImageGroup } from "./venues.js";

/** Terrain bits used here (native TerrainFlag values). */
const TERRAIN_TREE = 1;
const TERRAIN_SHRUB = 16;
const TERRAIN_GARDEN = 32;
const TERRAIN_BUILDING = 8;

/** Footprint bit of a fixed-image tile, cleared on garden tiles by the native garden marking. */
const PROPERTY_FIXED_IMAGE = 128;

/** Native sprite group of the garden images, and the number of images the garden marking accepts. */
const GARDEN_GROUP = 328;
const GARDEN_IMAGE_COUNT = 8;

/** Image groups of a burning small house and of the other ruins (native ImageGroupRuinSmallHouse, ImageGroupRuins). */
const RUIN_SMALL_HOUSE_GROUP = 532;
const RUIN_GROUP = 533;
/** Random bits that choose a ruin, and the images of each ruin. */
const RUIN_RANDOM_MASK = 3;
const RUIN_IMAGES = 9;
/** Fort group, whose second image is the parade ground; its side and its place from the fort (ConstructionPlaceFort). */
const FORT_GROUP = 335;
const FORT_GROUND = Object.freeze({ side: 4, x: 3, y: -1 });
const FORTS = new Set([BuildingType.Fort, BuildingType.FortCharioteers, BuildingType.FortArchers, BuildingType.FortInfantry]);

/** Side of the pavilion stage in tiles (the Booth and Pavilion case of BuildingConstructionAddToMap). */
const PAVILION_SIDE = 2;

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
 * garden group gets the garden terrain flag, loses the fixed-image property bit and its canal water is cleared.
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
    if (grids.canalWater) grids.canalWater[index] = 0;
  });
}

/**
 * Lays the venue part of a record that the native BuildingConstructionAddToMap (not creating) writes beyond the footprint
 * image: a bandstand with a following bandstand part publishes both stage images (MapPublishVenueAdjacentImages), and
 * the first part of a booth, bandstand or pavilion with a plaza flag (and every festival square) lays the plaza tiles
 * (MapAddVenuePlazaTiles).
 * @param {object} context game context
 * @param {{buildings: Array, gridStart?: number}} state city state
 * @param {object} grids city grids
 * @param {object} building building record of a venue kind
 * @param {number} orientation surface orientation
 * @returns {void}
 */
export function addVenueTiles(context, state, grids, building, orientation) {
  const type = building.buildingType;
  publishBandstandStage(context, state, grids, building, orientation);
  if (type !== BuildingType.FestivalSquare) {
    if (building.prevPartBuildingId >= 1 || !building.venueHasPlaza) return;
  }
  addVenuePlazaTiles(grids, context, orientation, building.venueGridOffset, type, building.id);
}

/**
 * Lays the tiles of one venue record again (native Venue of the rotated building pass, and the venue loop of
 * ConstructionDemolish): a bandstand with a following bandstand part publishes both stage images, and a first part with
 * the plaza flag lays its plaza tiles. Unlike the load, a festival square needs the plaza flag too. With the citizen
 * routing grid in place the plaza pass opens the stage tiles and the whole festival square to the citizens.
 * @param {object} context game context
 * @param {{buildings: Array, gridStart?: number}} state city state
 * @param {object} grids city grids
 * @param {object} building building record of a venue kind
 * @param {number} orientation surface orientation
 * @returns {void}
 */
export function refreshVenueTiles(context, state, grids, building, orientation) {
  publishBandstandStage(context, state, grids, building, orientation);
  if ((building.prevPartBuildingId ?? 0) < 1 && building.venueHasPlaza) {
    addVenuePlazaTiles(grids, context, orientation, building.venueGridOffset, building.buildingType, building.id);
  }
}

/**
 * Lays the venue tiles again after a demolition (the venue loop of native ConstructionDemolish): every live booth,
 * bandstand, pavilion and festival square publishes its bandstand stage images, and a first part with the plaza flag lays
 * its plaza tiles.
 * @param {object} context game context
 * @param {{buildings: Array, gridStart?: number}} state city state
 * @param {object} grids city grids
 * @param {number} orientation surface orientation
 * @returns {void}
 */
export function republishVenueTiles(context, state, grids, orientation) {
  for (let id = 1; id < Math.min(state.buildings.length, 4000); id++) {
    const building = state.buildings[id];
    if (!building || !building.state || building.state === BuildingState.DeletedByPlayer || building.state === BuildingState.Rubble) continue;
    const type = building.buildingType;
    if (type !== BuildingType.Booth && type !== BuildingType.Bandstand && type !== BuildingType.Pavilion && type !== BuildingType.FestivalSquare) continue;
    refreshVenueTiles(context, state, grids, building, orientation);
  }
}

/**
 * Publishes both stage images of a bandstand whose next part is a bandstand (native MapPublishVenueAdjacentImages).
 * @param {object} context game context
 * @param {{buildings: Array, gridStart?: number}} state city state
 * @param {object} grids city grids
 * @param {object} building building record
 * @param {number} orientation surface orientation
 * @returns {void}
 */
function publishBandstandStage(context, state, grids, building, orientation) {
  const type = building.buildingType;
  if (type === BuildingType.Bandstand && state.buildings[building.nextPartBuildingId]?.buildingType === BuildingType.Bandstand) {
    const roadBase = groupRuntimeId(context, VenueImageGroup.venueRoad);
    const images = roadBase === null ? null : venueOrientationImages(orientation, roadBase, building.venueOrientation);
    if (images) {
      const side = building.venueOrientation === 0 ? { x: 0, y: 1 } : { x: 1, y: 0 };
      const parts = [
        { id: building.id, x: building.x, y: building.y, image: images.main },
        { id: building.nextPartBuildingId, x: building.x + side.x, y: building.y + side.y, image: images.next },
      ];
      for (const part of parts) {
        const tile = gridTileOfMap(part.x, part.y, state.gridStart ?? 0);
        placeSurfaceSquare(grids, tile.x, tile.y, 1, 1, part.image, TERRAIN_BUILDING, orientation, part.id, surroundOf(state, context));
      }
    }
  }
}

/**
 * Draws the kinds whose native AddToMap (not creating) calls their own map update: a gatehouse (GatehouseUpdateMap), a
 * royal tomb part (RoyalTombUpdateMap), a water lift (MapUpdateWaterLiftImage), a farm (MapDrawFarm), an obelisk
 * (ConstructionObeliskUpdateImage), the parade ground of a fort and the bays of a storage yard.
 * @param {object} context game context
 * @param {{buildings: Array, gridStart?: number}} state city state
 * @param {object} grids city grids
 * @param {object} building building record
 * @param {number} orientation surface orientation
 * @returns {void}
 */
function addOwnedTiles(context, state, grids, building, orientation) {
  const type = building.buildingType;
  if (isGatehouseStripType(type)) {
    gatehouseUpdateMap(context, state, grids, building.id, refreshWallRegion, state.godConfig?.godStatus ?? state.godStatus ?? null, Math.trunc(orientation / 2));
  } else if (isRoyalTombType(type)) {
    royalTombUpdateMap(state, building.id, { grids, context });
  } else if (type === BuildingType.WaterLift) {
    grids.waterLiftBases ??= waterLiftImageBases(context);
    updateWaterLiftImage(grids, state, building.id);
  } else if (isFarmType(type) || type === BuildingType.CattleRanch || type === BuildingType.ReedGatherer) {
    placeFarmGround(state, building.id);
  } else if (type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk) {
    obeliskUpdateImage(state, building.id);
    const { group } = obeliskStageImage(building);
    publish(context, state, grids, building.id, building.x, building.y, building.size, group ? groupRuntimeId(context, group) ?? 0 : 0, orientation);
  } else if (FORTS.has(type)) {
    const ground = groupRuntimeId(context, FORT_GROUP);
    if (ground !== null) {
      publish(context, state, grids, building.nextPartBuildingId, building.x + FORT_GROUND.x, building.y + FORT_GROUND.y, FORT_GROUND.side, ground + 1, orientation);
    }
  } else if (isStorageYard(building)) {
    let bay = state.buildings[building.nextPartBuildingId];
    for (let link = 0; link < YARD_BAY_LINKS && bay?.id; link += 1) {
      publish(context, state, grids, bay.id, bay.x, bay.y, 1, loadedBayImage(context, bay), orientation);
      bay = state.buildings[bay.nextPartBuildingId];
    }
  }
}

/**
 * Places a building square at a map tile (native ConstructionPublish).
 * @param {object} context game context
 * @param {{gridStart?: number, flood?: object}} state city state
 * @param {object} grids city grids
 * @param {number} id building id
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} side side of the square in tiles
 * @param {number} image runtime image id
 * @param {number} orientation surface orientation
 * @returns {void}
 */
function publish(context, state, grids, id, x, y, side, image, orientation) {
  const tile = gridTileOfMap(x, y, state.gridStart ?? 0);
  placeSurfaceSquare(grids, tile.x, tile.y, side, side, image, TERRAIN_BUILDING, orientation, id, surroundOf(state, context));
}

/**
 * Image of a burning ruin (the BurningRuin branch of native BuildingConstructionAddToMap).
 * @param {object} context game context
 * @param {object} building building record
 * @param {number} random grid random byte at the ruin's tile
 * @returns {number} runtime image id, or 0 when the group is not loaded
 */
export function ruinImage(context, building, random) {
  if (building.houseSize && building.subtype <= 1) return groupRuntimeId(context, RUIN_SMALL_HOUSE_GROUP) ?? 0;
  const base = groupRuntimeId(context, RUIN_GROUP);
  return base === null ? 0 : base + (random & RUIN_RANDOM_MASK) * RUIN_IMAGES;
}

/**
 * Image of a building footprint tile that the native BuildingConstructionAddToMap writes, for the ported kinds.
 * @param {object} context game context
 * @param {object} building building record
 * @param {number} random grid random byte at the anchor tile
 * @param {number} orientation surface orientation
 * @returns {number} runtime image id, or 0 when the kind has no base image here
 */
function portedBuildingImage(context, building, random, orientation) {
  const type = building.buildingType;
  if (type >= FIRST_HOUSE && type <= LAST_HOUSE) {
    if (building.houseIsMerged) return houseMergedImage(context, type);
    return building.housePopulation || building.houseDiseaseState ? houseLevelImage(context, type, random) : buildingImage(context, type, { orientation, random });
  }
  if (type === BuildingType.BurningRuin) return ruinImage(context, building, random);
  return buildingImage(context, type, { orientation, random });
}

/**
 * Writes the image of every footprint tile of every used building (native InitBuildingTiles). Kinds without a base image here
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
    if (building.buildingType === BuildingType.BurningRuin && building.state === BuildingState.Rubble) {
      clearBuildingRect(state, building.id, building.x, building.y, building.size, building.size);
      continue;
    }
    // The original put a collapsed building back on the map here, although the collapse had cleared its tiles. The record
    // was freed soon after, and its tiles stayed as a building that nobody could remove.
    if (building.state === BuildingState.Rubble) continue;
    const venue = isVenueType(building.buildingType);
    const anchor = mapTileGridIndex(building.x, building.y, state.gridStart ?? 0);
    // A native hut draws its picture from the C runtime random, the other kinds from the random byte of their tile.
    const random = building.buildingType === BuildingType.NativeHut && state.crtRandom ? crtRandomNext(state.crtRandom) : grids.random?.[anchor] ?? 0;
    const image = portedBuildingImage(context, building, random, orientation);
    const size = building.size || 1;
    // A venue part takes its tiles back from the plaza of its first part, which has written its own id there.
    if (building.buildingType === BuildingType.Booth || building.buildingType === BuildingType.Pavilion) {
      publish(context, state, grids, building.id, building.x, building.y, building.buildingType === BuildingType.Pavilion ? PAVILION_SIDE : size, image, orientation);
    }
    for (let row = 0; row < size; row++) {
      for (let col = 0; col < size; col++) {
        const tile = gridTileOfMap(building.x + col, building.y + row, state.gridStart ?? 0);
        if (tile.x >= MAP_SIDE || tile.y >= MAP_SIDE) continue;
        const index = gridIndex(tile.x, tile.y);
        if (grids.buildingIds[index] !== building.id) continue;
        if (image !== 0) {
          grids.images[index] = image;
          ported++;
        } else if (grids.images[index] === 0) {
          // The bays of a yard and the parade ground of a fort already hold the image their root gave them.
          grids.images[index] = saved[index];
          kept++;
        }
      }
    }
    if (venue) addVenueTiles(context, state, grids, building, orientation);
    addOwnedTiles(context, state, grids, building, orientation);
  }
  // Native BuildingConstructionAddToMap (Pyramid, not creating): the root part redraws every part of its monument.
  for (const building of state.buildings) {
    if (!building || building.state === BuildingState.Unused || building.buildingType !== BuildingType.Pyramid || building.subtype !== 0) continue;
    refreshPyramidPartImages(state, building.id, { context, rotation: Math.trunc(orientation / 2) });
  }
  // Tiles that carry a building id outside the footprint square and that no venue plaza wrote keep the loaded image.
  for (let index = 0; index < grids.buildingIds.length; index++) {
    if (grids.buildingIds[index] === 0 || grids.images[index] !== 0 || saved[index] === 0) continue;
    grids.images[index] = saved[index];
    kept++;
  }
  return { ported, kept };
}

/**
 * Rebuilds the map image grid after a load, in the native order: clear, shrubs to trees, building tiles, the surface
 * passes with no flood lists and the flood list build (native SavedGameInitialize up to the map tiles). The routing grids,
 * the road networks and the kingdom access follow; finishLoadedImages then closes the image part of the load.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {object} state city state (buildings, map size, grid start, grids)
 * @param {object} grids city grids (the map renderer)
 * @param {number} orientation surface orientation
 * @param {{markers?: object, revalidateWater?: boolean}} [options] entry and exit markers of the scenario (not given in the
 *   map editor), and whether the floodplain, the fertility and the deep water are computed again (a file of an older version)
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
    // Step InitFloodRevalidation of an older file: between the building tiles and the surface passes, before the flood lists.
    if (options.revalidateWater) revalidateWaterImages(state);
    refreshSurfaceImages(context, state, grids, orientation, options);
  } finally {
    state.floodLists = lists.floodLists;
    state.flood = lists.flood;
  }
  buildFloodLists(state);
  return counts;
}

/**
 * Closes the image part of a load (native SavedGameInitialize steps InitGardens and InitRotatedBuildings): the garden
 * marking and the rotated buildings. The native runs them after the routing grids, the road networks and the kingdom
 * access stand, so the plaza pass of the venues writes into the finished citizen grid: a festival square is open to the
 * citizens on all its tiles until the next whole rebuild of that grid.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {object} state city state (buildings, map size, grid start, grids)
 * @param {object} grids city grids (the map renderer)
 * @param {number} orientation surface orientation
 * @returns {void}
 */
export function finishLoadedImages(context, state, grids, orientation) {
  markGardens(grids, context);
  refreshRotatedBuildingImages(context, state, grids, orientation);
}
