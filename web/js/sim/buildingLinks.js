/**
 * City-wide links of a building record: the flags and places the city record keeps when certain buildings are placed (the
 * creating branches of native BuildingConstructionAddToMap, game/building/ConstructionLoad.c) and their release when the
 * record is freed (native BuildingReleaseLinks, game/building/Lifecycle.c). Places are map tiles; the grid offset is the
 * record's own gridOffset.
 * The 13 by 7 area clear of a temple complex (MonumentAreaClear) is templeComplexClear.js.
 * A roadblock or a pyramid entry tile redraws the road and the canal of its tile (MapRefreshRoadRegion, MapUpdateChannelImages),
 * and the last part of a lighthouse, royal tomb or Abu Simbel refreshes the whole map (RefreshAfterMonument through
 * state.surfaceRefresh). A removed obelisk loads the first stage of its goal again. The dock count is counted live by the
 * placement checks, and the festival cost step of the festival window is a UI cell the web does not keep.
 */

import { BuildingType } from "./buildMenu.js";
import { reloadObeliskLibrary } from "./monumentLibraries.js";
import { deleteWalker } from "./walkerDelete.js";
import { updateLegionPlaces } from "./fortLegion.js";
import { ferryQueuesRelease } from "./ferry.js";
import { followLink } from "./fire.js";
import { templeComplexAreaClear } from "./templeComplexClear.js";
import { refreshRoadRegion } from "./construction.js";
import { CanalRefresh, refreshCanalImage } from "./canalRouting.js";
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Palace kinds (native VillagePalace to CityPalace). */
const PALACE_TYPES = new Set([
  BuildingType.VillagePalace, BuildingType.TownPalace, BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp,
  BuildingType.CityPalace,
]);
/** Palace kinds whose release clears the palace place (native VillagePalaceUp, TownPalaceUp, CityPalace). */
const PALACE_RELEASE_TYPES = new Set([BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace]);
/** Mansion kinds (native PersonalMansion, FamilyMansion, DynastyMansion). */
const MANSION_TYPES = new Set([BuildingType.PersonalMansion, BuildingType.FamilyMansion, BuildingType.DynastyMansion]);
/** Monuments that MonumentUnlink frees directly (native Pyramid, SunTemple, Mausoleum, AlexandriaLibrary, Caesareum). */
const UNLINK_TYPES = new Set([
  BuildingType.Pyramid, BuildingType.SunTemple, BuildingType.Mausoleum, BuildingType.AlexandriaLibrary, BuildingType.Caesareum,
]);
/** Monuments that MonumentUnlink frees from the part of the given subtype (native expected part). */
const UNLINK_PART = new Map([
  [BuildingType.Lighthouse, 1], [BuildingType.SmallRoyalTomb, 166], [BuildingType.AbuSimbel, 15],
  [BuildingType.MediumRoyalTomb, 157], [BuildingType.LargeRoyalTomb, 436], [BuildingType.GrandRoyalTomb, 512],
]);
/** Temple complex kinds whose release clears the complex (native TempleComplexOsiris to TempleComplexBast). */
const COMPLEX_RELEASE_TYPES = new Set([
  BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah,
  BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast,
]);
/** Formation slots (native 50 formations). */
const FORMATION_SLOTS = 50;

/**
 * City record of the player that owns the state (native CurrentCity).
 * @param {Object} state city state
 * @returns {Object} the city record
 */
function currentCity(state) {
  return state.cities?.[state.currentCity ?? 0] ?? state.city;
}

/**
 * Records a new building in the city record (the creating branches of native BuildingConstructionAddToMap): the
 * distribution center, mansion, palace, military academy and recruiter flags and places. A new dock also raises the dock
 * count of the building counts at once, so the limit of ten docks holds before the next count step, and a new warship
 * wharf raises the warship wharf count of the loaded city.
 * @param {Object} state city state with buildings, the city record and the optional totalBuildings and warshipWharfCount
 * @param {number} id building record id
 * @returns {void}
 */
export function recordPlacedBuilding(state, id) {
  const b = state.buildings[id];
  const city = currentCity(state);
  if (!b || !city) return;
  const type = b.buildingType;
  if (type === BuildingType.DistributionCenter) {
    city.distributionCenterPlaced = 1;
    if (city.distributionCenterGridOffset) return;
    Object.assign(city, { distributionCenterBuildingId: id, distributionCenterX: b.x, distributionCenterY: b.y, distributionCenterGridOffset: b.gridOffset });
  } else if (MANSION_TYPES.has(type)) {
    city.mansionPlaced = 1;
  } else if (PALACE_TYPES.has(type)) {
    city.palacePlaced = 1;
    if (city.palaceGridOffset) return;
    Object.assign(city, { palaceBuildingId: id, palaceX: b.x, palaceY: b.y, palaceGridOffset: b.gridOffset });
  } else if (type === BuildingType.MilitaryAcademy) {
    city.militaryAcademyPlaced = 1;
  } else if (type === BuildingType.Recruiter) {
    if (city.recruiterGridOffset) return;
    Object.assign(city, { recruiterBuildingId: id, recruiterX: b.x, recruiterY: b.y, recruiterGridOffset: b.gridOffset });
  } else if (type === BuildingType.Dock || type === BuildingType.DockUp) {
    if (state.totalBuildings) state.totalBuildings[BuildingType.Dock] = (state.totalBuildings[BuildingType.Dock] ?? 0) + 1;
  } else if (type === BuildingType.WarshipWharf) {
    if (state.warshipWharfCount !== undefined) state.warshipWharfCount += 1;
  }
}

/**
 * Frees a monument's goal slot (native MonumentUnlink): only the first part counts, and the slot holding the building
 * loses its definition and its building.
 * @param {Object} state city state
 * @param {number} id building record id
 * @returns {void}
 */
function monumentUnlink(state, id) {
  if ((state.buildings[id].prevPartBuildingId ?? 0) !== 0) return;
  const city = currentCity(state);
  const slot = Array.from(city.monumentBuildingIds ?? []).indexOf(id);
  if (slot < 0 || slot > 2) return;
  city.monumentDefinitionIds[slot] = 0;
  const type = state.buildings[id].buildingType;
  if (type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk) reloadObeliskLibrary(state, slot);
  city.monumentBuildingIds[slot] = 0;
}

/**
 * Clears a formation and deletes its standard bearer, then places the remaining legions again (native FormationClear).
 * @param {Object} state city state with formations and walkers
 * @param {number} formationId formation id
 * @returns {void}
 */
function formationClear(state, formationId) {
  if (formationId <= 0 || formationId >= FORMATION_SLOTS) return;
  const formation = state.formations?.[formationId];
  if (!formation || formation.state === 0) return;
  if (formation.standardWalkerId) deleteWalker(state, formation.standardWalkerId);
  for (const key of Object.keys(formation)) {
    if (typeof formation[key] === "number") formation[key] = 0;
    else if (Array.isArray(formation[key])) formation[key].fill(0);
  }
  // Native FormationCalculateLegionTotals: the other legions take the place of their first soldier on the map.
  if (state.walkers) updateLegionPlaces(state);
}

/**
 * Detaches every city-wide reference to a building before its record is wiped (native BuildingReleaseLinks).
 * @param {Object} state city state with buildings, storages, ferryQueues, repairQueue, formations and the city record
 * @param {number} id building record id
 * @returns {void}
 */
export function releaseBuildingLinks(state, id) {
  const b = state.buildings[id];
  if (!b) return;
  if (b.storageId) {
    const slot = b.storageId;
    b.storageId = 0;
    // A demolished store gives its orders free at once, and a store built before the record is cleared may have them by
    // now. The original freed them a second time here, so a third store came to share the orders of the second.
    const orders = state.storages?.[slot];
    if (orders && (!orders.buildingId || orders.buildingId === id)) orders.inUse = 0;
  }
  if (b.ferryQueueId) {
    const slot = b.ferryQueueId;
    b.ferryQueueId = 0;
    if (state.ferryQueues?.[slot]) state.ferryQueues[slot].state = 0;
  }
  if (b.repairQueueId) {
    repairQueueRemove(state, b);
    b.repairQueueId = 0;
  }
  const city = currentCity(state);
  if (!city) return;
  const type = b.buildingType;
  if (type === BuildingType.DistributionCenter) {
    if (b.gridOffset === city.distributionCenterGridOffset) {
      Object.assign(city, { distributionCenterGridOffset: 0, distributionCenterX: 0, distributionCenterY: 0, distributionCenterPlaced: 0 });
    }
  } else if (type === BuildingType.Fort) {
    formationClear(state, b.formationId ?? 0);
  } else if (type === BuildingType.Shipwright) {
    repairQueueRemove(state, b);
  } else if (MANSION_TYPES.has(type)) {
    city.mansionPlaced = 0;
  } else if (type === BuildingType.MilitaryAcademy) {
    city.militaryAcademyPlaced = 0;
  } else if (type === BuildingType.Recruiter) {
    if (b.gridOffset === city.recruiterGridOffset) {
      Object.assign(city, { recruiterGridOffset: 0, recruiterX: 0, recruiterY: 0, recruiterPlaced: 0 });
    }
  } else if (type === BuildingType.FerryLanding) {
    const linked = b.linkedFerryBuildingId ?? 0;
    if (linked > 0) {
      if (state.buildings[linked]) state.buildings[linked].linkedFerryBuildingId = -1;
      ferryQueuesRelease(state, id);
    }
  } else if (PALACE_RELEASE_TYPES.has(type)) {
    if (b.gridOffset === city.palaceGridOffset) {
      Object.assign(city, { palaceGridOffset: 0, palaceX: 0, palaceY: 0, palacePlaced: 0 });
    }
  } else if (type === BuildingType.FestivalSquare) {
    Object.assign(city, { festivalSquareX: -1, festivalSquareY: -1, festivalSquarePlaced: 0 });
  } else if (type === BuildingType.Sphinx) {
    city.sphinxStageBeforeDelete = city.sphinxStage ?? 0;
    city.sphinxStage = 0;
    monumentUnlink(state, id);
  } else if (UNLINK_TYPES.has(type) || type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk) {
    monumentUnlink(state, id);
  } else if (UNLINK_PART.has(type)) {
    monumentUnlink(state, id);
    // Native RefreshAfterMonument: the part of the expected subtype ends with MapRefreshAllTiles.
    if ((b.subtype ?? 0) === UNLINK_PART.get(type)) state.surfaceRefresh?.(state);
  } else if (type === BuildingType.Roadblock || type === BuildingType.PyramidEntryTile) {
    refreshRoadblockTile(state, b);
  } else if (type === BuildingType.WarshipWharf) {
    if (state.warshipWharfCount !== undefined) state.warshipWharfCount -= 1;
  } else if (COMPLEX_RELEASE_TYPES.has(type)) {
    city.templeComplexPlaced = 0;
    city.templeComplexUpgrades = 0;
    templeComplexAreaClear(state, followLink(state.buildings, id));
    city.templeComplexBuildingId = 0;
  }
}

/** Terrain bits and the fixed-image property bit read by the channel update (native TerrainFlag values). */
const TERRAIN_BUILDING = 8;
const TERRAIN_CANAL = 256;
const TERRAIN_WATER = 65536;
const PROPERTY_FIXED_IMAGE = 128;

/**
 * Redraws the road and the canal of a freed roadblock or pyramid entry tile (native MapRefreshRoadRegion and
 * MapUpdateChannelImages over the record's own tile): a canal tile without water, building or fixed image takes its
 * channel image again.
 * @param {Object} state city state with grids, gridStart and evolveContext.imageContext
 * @param {Object} b building record (map x and y)
 * @returns {void}
 */
function refreshRoadblockTile(state, b) {
  const grids = state.grids;
  if (!grids?.terrain) return;
  const context = state.evolveContext?.imageContext ?? null;
  const origin = state.gridStart ?? state.mapOrigin ?? 0;
  const x = b.x + (origin % MAP_SIDE);
  const y = b.y + Math.floor(origin / MAP_SIDE);
  refreshRoadRegion(grids, context, x, y, x, y, state);
  const index = y * MAP_SIDE + x;
  const flags = grids.terrain[index];
  if ((flags & TERRAIN_CANAL) === 0 || (flags & (TERRAIN_WATER | TERRAIN_BUILDING)) !== 0) return;
  if ((grids.footprints?.[index] ?? 0) & PROPERTY_FIXED_IMAGE) return;
  refreshCanalImage(grids, state, context, index, CanalRefresh.set);
}

/**
 * Frees the shipyard repair slot of a building (native BuildingRepairQueueRemove).
 * @param {Object} state city state with repairQueue
 * @param {Object} b building record
 * @returns {void}
 */
function repairQueueRemove(state, b) {
  const index = (b.repairQueueId ?? 0) - 1;
  const slot = state.repairQueue?.[index];
  if (index < 0 || index >= 10 || !slot) return;
  slot.active = 0;
  slot.buildingId = 0;
}
