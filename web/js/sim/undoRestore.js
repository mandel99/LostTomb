/**
 * Undo of the last construction (native CityUndoPerform and CitySidebarUndo, the sidebar undo button): the cost is
 * refunded and what the construction changed comes back. Roads, ditches and walls restore the terrain and canal water,
 * bridges the terrain and bridge pieces, plazas and gardens the terrain, canal water, footprint and edge bytes, and the
 * free tiles take their saved image; a building construction removes the tiles of each created building
 * (RemoveCreatedTiles) and marks it for the lifecycle; then the routing grids, the monument slots and the surface
 * images are rebuilt.
 * Original owner: game/ui/CityUndoLive.c (CityUndoPerform, RemoveCreatedTiles, CitySidebarUndo),
 * game/building/ConstructionCommitSupport.c (MapRestoreFreeTileImages).
 * Clear land puts the saved records back (CityUndoRestoreBuilding), restores every saved grid and turns empty houses into
 * vacant lots.
 * The storage and repair slot links are rebuilt afterwards (CityUndoStorageResetLinks, CityUndoRepairResetLinks).
 * The ferry queue links are rebuilt too (CityUndoFerryResetLinks).
 * The native also counts the highest storage slot in use to shorten its searches; the web searches all slots.
 */
import { monumentRegister, rebuildMonumentSlots } from "./monumentSlots.js";
import { BuildingType, BuildMenuRow } from "./buildMenu.js";
import { BuildingField, BuildingState, copyRecord, linkRecordAliases } from "./cityState.js";
import { undoRemoveCreatedTiles } from "./lifecycle.js";
import { pyramidClearComplexTemple } from "./demolitionParts.js";
import { ferryQueueAllocate, ferryQueuesRelease } from "./ferry.js";
import { storeAnywhere } from "./giftStorage.js";
import { changeHouseToVacantLots } from "./houseEvolve.js";
import { mausoleumUpdateMap } from "./monumentImages.js";
import { placeFarmGround } from "./farmOperations.js";
import { gatehouseUpdateMap } from "./gatehousePlacement.js";
import { refreshWallRegion } from "./imageRefresh.js";
import { allocateStorageRecord } from "./storage.js";
import { enqueueRepair, ensureRepairQueue } from "./shipyardQueue.js";
import { MAP_SIDE, mapTileGridIndex } from "../render/cityGeometry.js";
import { buildingSize } from "./buildingSizes.js";
import { followLink } from "./fire.js";
import { templeComplexStampDecoration } from "./templeComplexImages.js";
import { buildCitizenRouting, buildNoncitizenRouting, buildWallRouting } from "./routingGrids.js";
import { forEachDiamondTile } from "./surfaceBounds.js";

/** Tools whose undo restores the terrain and canal water (native IrrigationDitch, Road, MudWall, BrickWall, Wall). */
const WALL_TOOLS = new Set([
  BuildingType.IrrigationDitch, BuildingType.MudWall, BuildingType.BrickWall, BuildingType.Wall, BuildingType.Road,
]);
/** Tools whose undo restores the terrain and the bridge pieces (native SmallBridge, LargeBridge). */
const BRIDGE_TOOLS = new Set([BuildingType.SmallBridge, BuildingType.LargeBridge]);
/** Tools whose undo restores the terrain, canal water, footprint and edge bytes (native Plaza, Gardens). */
const SURFACE_TOOLS = new Set([BuildingType.Plaza, BuildingType.Gardens]);
/** Footprint bits kept after a clear land undo (native bitfields & 175). */
const CLEAR_UNDO_FOOTPRINT_BITS = 175;
/** Parts of a mausoleum redrawn after the undo (native 116). */
const MAUSOLEUM_PARTS = 116;
/** Temple complex part offsets by facing (native templePartOffsets, CityUndoLive.c). */
const TEMPLE_PART_OFFSETS = Object.freeze([[3, 0], [3, 0], [0, -3], [3, 0], [-3, 0], [3, 0], [0, 3], [3, 0]]);
/** Temple complex part side and the god bonus of the Bast complex (native 3 and 10). */
const TEMPLE_PART_SIDE = 3;
const BAST_COMPLEX_BONUS = 10;
/** Wharf kinds whose boat link is cleared (native FishingWharf, TransportWharf, WarshipWharf). */
const WHARF_TYPES = new Set([BuildingType.FishingWharf, BuildingType.TransportWharf, BuildingType.WarshipWharf]);
/** Palace kinds the city record places again (native VillagePalaceUp, TownPalaceUp, CityPalace). */
const PALACE_TYPES = new Set([BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace]);
/** Mansion kinds (native PersonalMansion, FamilyMansion, DynastyMansion). */
const MANSION_TYPES = new Set([BuildingType.PersonalMansion, BuildingType.FamilyMansion, BuildingType.DynastyMansion]);
/** Monuments registered again in the goal slots (native Pyramid, SunTemple, Mausoleum, SmallObelisk, LargeObelisk). */
const REGISTER_TYPES = new Set([
  BuildingType.Pyramid, BuildingType.SunTemple, BuildingType.Mausoleum, BuildingType.SmallObelisk, BuildingType.LargeObelisk,
]);
/** Farm kinds drawn by the farm image (native BuildingTypeIsFarm). */
const FARM_TYPES = new Set([100, 101, 102, 103, 104, 105, 196, 224]);

/** Storage kinds whose slot the restore takes again (native StorageKind of CityUndoLive.c). */
const STORAGE_OWNERS = new Set([
  BuildingType.Granary, BuildingType.StorageYard, BuildingType.Bazaar, BuildingType.GranaryUp, BuildingType.StorageYardUp,
  BuildingType.BazaarUp,
]);

/** Formation slots (native 50) and the mission record kind of each fort walker type (native Charioteer 13 to record 2,
 * Infantry 12 to 0, Archer 11 to 1). */
const FORMATION_SLOTS = 50;
const FORT_LEGION_KIND = new Map([[13, 2], [12, 0], [11, 1]]);

/** Storage slots (native 200) and ferry queue slots (native 50). */
const STORAGE_SLOTS = 200;
const FERRY_SLOTS = 50;

/** Resources the undo gives back to the storage (native ResourceStorableEnd). */
const RESOURCE_STORABLE_END = 36;

/**
 * Tells whether the undo button is enabled: an armed undo of a construction this port can restore.
 * @param {Object} state city state with undoTimer
 * @returns {boolean} true when the undo is ready and available
 */
export function canUndo(state) {
  const undo = state.undoTimer;
  if (!undo || undo.ready !== 1 || undo.mode !== 1 || !undo.saved) return false;
  return true;
}

/**
 * Copies a saved grid back over the live one.
 * @param {Object} grids city grids
 * @param {Object} saved saved grids of the backup
 * @param {string} name grid name
 * @returns {void}
 */
function restoreGrid(grids, saved, name) {
  if (saved[name] && grids[name]) grids[name].set(saved[name]);
}

/**
 * Gives every free tile of the diamond its saved image (native MapRestoreFreeTileImages): a tile that holds a building
 * keeps its image.
 * @param {Object} grids city grids with images and buildingIds
 * @param {Uint32Array} savedImages the images saved at the start of the construction
 * @returns {void}
 */
export function restoreFreeTileImages(grids, savedImages) {
  forEachDiamondTile(grids, (index) => {
    if (!grids.buildingIds[index]) grids.images[index] = savedImages[index];
  });
}

/**
 * Undoes the last construction (native CityUndoPerform): refunds the cost, restores the grids of the construction tool
 * and rebuilds the routing and the surface images. Does nothing unless the undo is armed for a supported tool.
 * @param {Object} state city state with undoTimer, grids, city and surfaceRefresh (optional)
 * @returns {boolean} true when a construction was undone
 */
export function performUndo(state) {
  if (!canUndo(state)) return false;
  const undo = state.undoTimer;
  const grids = state.grids;
  const saved = undo.saved;
  const city = state.city;
  const cost = undo.cursor >>> 0;
  city.treasury = (city.treasury + (cost | 0)) | 0;
  undo.mode = 0;
  city.constructionCurrentYear = ((city.constructionCurrentYear ?? 0) - cost) >>> 0;
  for (let resource = 0; resource < RESOURCE_STORABLE_END; resource++) {
    if (undo.costs?.[resource]) storeAnywhere(state, resource, undo.costs[resource] | 0, false);
  }
  const tool = undo.kind;
  if (tool === BuildingType.ClearLand) {
    let mausoleum = 0;
    for (let i = 0; i < undo.count; i++) {
      const id = undo.ids[i];
      if (!id || !undo.snapshot[i]) continue;
      state.buildings[id] = linkRecordAliases(copyRecord(undo.snapshot[i]), BuildingField);
      restoreBuilding(state, id);
      if (state.buildings[id].buildingType === BuildingType.Mausoleum) mausoleum = id;
    }
    for (const name of ["terrain", "canalWater", "tileDirection", "images", "footprints", "edges"]) restoreGrid(grids, saved, name);
    for (let i = 0; i < grids.footprints.length; i++) grids.footprints[i] &= CLEAR_UNDO_FOOTPRINT_BITS;
    for (let id = 1; id < state.buildings.length; id++) {
      const b = state.buildings[id];
      if (b && b.state !== BuildingState.Unused && b.buildingType >= BuildingType.HouseCrudeHut
        && b.buildingType <= BuildingType.HousePalatialEstate && (b.housePopulation ?? 0) === 0) changeHouseToVacantLots(state, id);
    }
    if (mausoleum) {
      const root = mausoleum - (state.buildings[mausoleum].subtype ?? 0);
      const context = state.spriteSlotContext ?? state.lifecycleContext ?? null;
      for (let part = 0; part < MAUSOLEUM_PARTS; part++) {
        mausoleumUpdateMap(state, grids, context, root + part, state.cityOrientation ?? 0);
      }
    }
  } else if (WALL_TOOLS.has(tool) || BRIDGE_TOOLS.has(tool) || SURFACE_TOOLS.has(tool)) {
    restoreGrid(grids, saved, "terrain");
    if (BRIDGE_TOOLS.has(tool)) restoreGrid(grids, saved, "tileDirection");
    else restoreGrid(grids, saved, "canalWater");
    if (SURFACE_TOOLS.has(tool)) {
      restoreGrid(grids, saved, "footprints");
      restoreGrid(grids, saved, "edges");
    }
    if (saved.images) restoreFreeTileImages(grids, saved.images);
  } else if (undo.count !== 0) {
    if (tool === BuildMenuRow.WaterLiftTool) {
      restoreGrid(grids, saved, "terrain");
      restoreGrid(grids, saved, "canalWater");
      if (saved.images) restoreFreeTileImages(grids, saved.images);
    }
    for (let i = 0; i < undo.count; i++) {
      const id = undo.ids[i];
      if (!id) continue;
      removeCreatedTiles(state, id);
      state.buildings[id].state = BuildingState.Undo;
    }
  }
  if (grids.citizenRouting) {
    buildCitizenRouting(state);
    buildNoncitizenRouting(state);
  }
  if (grids.wallRouting) buildWallRouting(state);
  undo.count = 0;
  resetSlotLinks(state);
  // Native CityUndoLive: the monument slots are rebuilt before the tiles are refreshed.
  rebuildMonumentSlots(state);
  state.surfaceRefresh?.(state);
  state.onEvent?.("treasuryChanged", { treasury: city.treasury });
  return true;
}

/**
 * Writes a building id over a square of tiles (the building id store of native MapPlaceSurfaceSquare; the other grids of
 * the square are restored from the backup afterwards). A square that leaves the map writes nothing, as the native block.
 * @param {Object} state city state with grids, gridStart, mapWidth and mapHeight
 * @param {number} id building id
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} side square side
 * @returns {void}
 */
function stampBuildingId(state, id, x, y, side) {
  if (x < 0 || y < 0 || x + side - 1 >= (state.mapWidth ?? MAP_SIDE) || y + side - 1 >= (state.mapHeight ?? MAP_SIDE)) return;
  for (let row = 0; row < side; row++) {
    for (let col = 0; col < side; col++) {
      state.grids.buildingIds[mapTileGridIndex(x + col, y + row, state.gridStart)] = id;
    }
  }
}

/**
 * Puts a saved record back on the map and in the city (native CityUndoRestoreBuilding): the farm, temple complex,
 * upgraded gatehouse or plain square, the boat and house resets, the storage, ferry and repair slots, the city-wide
 * places of palaces, mansions, the recruiter, academy and distribution center, the ferry link, the sphinx stage, the
 * warship wharf count, the monument goal slots and the temple complex flags; the record is in use again.
 * @param {Object} state city state
 * @param {number} id building record id
 * @returns {void}
 */
function restoreBuilding(state, id) {
  if (id <= 0) return;
  const b = state.buildings[id];
  const type = b.buildingType;
  // Native CityUndoRestoreBuilding takes the side of the type, not of the record: a part of a merged house or of a sun
  // temple gets its id back on that square only.
  const size = buildingSize(type);
  const city = state.cities?.[state.currentCity ?? 0] ?? state.city;
  const isComplex = type >= BuildingType.TempleComplexOsiris && type <= BuildingType.TempleComplexBast;
  if (FARM_TYPES.has(type)) {
    placeFarmGround(state, id);
  } else if (isComplex) {
    if ((b.prevPartBuildingId ?? 0) === 0) {
      const direction = b.industryOrientation ?? 0;
      // Native CityUndoTempleComplexCreate without initializing keeps the first part's id on all three squares.
      for (let part = 0; part < 3; part++) {
        stampBuildingId(state, id, b.x + TEMPLE_PART_OFFSETS[direction][0] * part,
          b.y + TEMPLE_PART_OFFSETS[direction][1] * part, TEMPLE_PART_SIDE);
      }
      // Native TempleComplexUpdateDecoration ends the creation: the decoration tiles take the complex id the city holds
      // now, which is 0 once the lifecycle has unlinked the demolished complex.
      templeComplexStampDecoration(state, state.grids, followLink(state.buildings, id));
      city.templeGodBonus = type === BuildingType.TempleComplexBast ? BAST_COMPLEX_BONUS : 0;
    }
  } else if (type === BuildingType.GatehouseUp) {
    gatehouseUpdateMap(state.evolveContext?.imageContext ?? null, state, state.grids, id, refreshWallRegion);
  } else {
    stampBuildingId(state, id, b.x, b.y, size);
  }
  if (WHARF_TYPES.has(type)) b.boatWalkerId = 0;
  if (b.houseSize) b.housePopulation = 0;
  if (STORAGE_OWNERS.has(type)) {
    const slot = b.storageId ?? 0;
    if (slot === 0 || state.storages?.[slot]?.inUse) b.storageId = allocateStorageRecord(state, id);
    else state.storages[slot].inUse = 1;
  }
  if (type === BuildingType.FerryLanding && state.ferryQueues) {
    const slot = b.ferryQueueId ?? 0;
    if (slot === 0 || (state.ferryQueues[slot]?.state ?? 0) !== 0) b.ferryQueueId = ferryQueueAllocate(state, id);
    else state.ferryQueues[slot].state = 1;
  }
  if (type === BuildingType.Shipwright) {
    ensureRepairQueue(state);
    const slot = b.repairQueueId ?? 0;
    if (slot === 0 || state.repairQueue?.[slot - 1]?.active) enqueueRepair(state, id);
    else state.repairQueue[slot - 1].active = 1;
  }
  b.state = BuildingState.InUse;
  if (type === BuildingType.FestivalSquare) {
    Object.assign(city, { festivalSquareX: b.x, festivalSquareY: b.y, festivalSquarePlaced: 1 });
  } else if (PALACE_TYPES.has(type)) {
    Object.assign(city, { palaceGridOffset: b.gridOffset, palaceX: b.x, palaceY: b.y, palacePlaced: 1 });
  } else if (MANSION_TYPES.has(type)) {
    city.mansionPlaced = 1;
  } else if (type === BuildingType.Recruiter) {
    Object.assign(city, { recruiterGridOffset: b.gridOffset, recruiterX: b.x, recruiterY: b.y, recruiterPlaced: 1 });
  } else if (type === BuildingType.MilitaryAcademy) {
    city.militaryAcademyPlaced = 1;
  } else if (type === BuildingType.DistributionCenter) {
    Object.assign(city, { distributionCenterGridOffset: b.gridOffset, distributionCenterX: b.x, distributionCenterY: b.y, distributionCenterPlaced: 1 });
  } else if (type === BuildingType.FerryLanding) {
    if ((b.linkedFerryBuildingId ?? 0) > 0 && state.buildings[b.linkedFerryBuildingId]) {
      state.buildings[b.linkedFerryBuildingId].linkedFerryBuildingId = id;
    }
  } else if (type === BuildingType.Sphinx) {
    city.sphinxStage = city.sphinxStageBeforeDelete ?? 0;
    monumentRegister(state, id);
  } else if (type === BuildingType.WarshipWharf) {
    if (state.warshipWharfCount !== undefined) state.warshipWharfCount += 1;
  } else if (REGISTER_TYPES.has(type)) {
    monumentRegister(state, id);
  } else if (isComplex) {
    city.templeComplexPlaced = 1;
    city.templeComplexUpgrades = 2;
    city.templeComplexBuildingId = id;
  }
}

/**
 * Relinks the storage, ferry queue and repair slots to their buildings, in the native order (the three link resets that end
 * an undo and a load).
 * @param {Object} state city state with storages, ferryQueues, repairQueue and buildings
 * @returns {void}
 */
export function resetSlotLinks(state) {
  storageResetLinks(state);
  ferryResetLinks(state);
  repairResetLinks(state);
}

/**
 * Relinks the storage slots to their buildings (native CityUndoStorageResetLinks): every slot loses its building, the slot
 * of each storage building is marked in use, then each storage building takes its slot back, or a new one when it has
 * none or another building already took it.
 * @param {Object} state city state with storages and buildings
 * @returns {void}
 */
function storageResetLinks(state) {
  if (!state.storages) return;
  for (let slot = 1; slot < STORAGE_SLOTS; slot++) if (state.storages[slot]) state.storages[slot].buildingId = 0;
  const bound = state.buildings.length;
  for (let id = 1; id < bound; id++) {
    const b = state.buildings[id];
    if (b && b.state !== BuildingState.Unused && STORAGE_OWNERS.has(b.buildingType) && b.storageId && state.storages[b.storageId]) {
      state.storages[b.storageId].inUse = 1;
    }
  }
  for (let id = 1; id < state.buildings.length; id++) {
    const b = state.buildings[id];
    if (!b || b.state === BuildingState.Unused || !STORAGE_OWNERS.has(b.buildingType)) continue;
    const slot = b.storageId ?? 0;
    if (slot === 0) b.storageId = allocateStorageRecord(state, id);
    else if (state.storages[slot] && state.storages[slot].buildingId === 0) state.storages[slot].buildingId = id;
    else b.storageId = allocateStorageRecord(state, id);
  }
}

/**
 * Relinks the ferry queue slots to their landings (native CityUndoFerryResetLinks): every slot loses its landing, the
 * queue of each landing is marked in use, then each landing takes its slot back, or a new one when it has none or another
 * landing already took it.
 * @param {Object} state city state with ferryQueues and buildings
 * @returns {void}
 */
function ferryResetLinks(state) {
  if (!state.ferryQueues) return;
  for (let slot = 1; slot < FERRY_SLOTS; slot++) if (state.ferryQueues[slot]) state.ferryQueues[slot].buildingId = 0;
  const bound = state.buildings.length;
  for (let id = 1; id < bound; id++) {
    const b = state.buildings[id];
    if (b && b.state !== BuildingState.Unused && b.buildingType === BuildingType.FerryLanding && b.ferryQueueId
      && state.ferryQueues[b.ferryQueueId]) state.ferryQueues[b.ferryQueueId].state = 1;
  }
  for (let id = 1; id < state.buildings.length; id++) {
    const b = state.buildings[id];
    if (!b || b.state === BuildingState.Unused || b.buildingType !== BuildingType.FerryLanding) continue;
    const slot = b.ferryQueueId ?? 0;
    if (slot === 0) b.ferryQueueId = ferryQueueAllocate(state, id);
    else if (state.ferryQueues[slot] && state.ferryQueues[slot].buildingId === 0) state.ferryQueues[slot].buildingId = id;
    else b.ferryQueueId = ferryQueueAllocate(state, id);
  }
}

/**
 * Relinks the shipwright repair slots (native CityUndoRepairResetLinks): every slot loses its building, the slot of each
 * shipwright is marked active, then each shipwright takes its slot back, or joins the queue again when it has none or
 * another shipwright already took it.
 * @param {Object} state city state with repairQueue and buildings
 * @returns {void}
 */
function repairResetLinks(state) {
  ensureRepairQueue(state);
  for (const slot of state.repairQueue) slot.buildingId = 0;
  const bound = state.buildings.length;
  for (let id = 1; id < bound; id++) {
    const b = state.buildings[id];
    if (b && b.state !== BuildingState.Unused && b.buildingType === BuildingType.Shipwright && b.repairQueueId
      && state.repairQueue[b.repairQueueId - 1]) state.repairQueue[b.repairQueueId - 1].active = 1;
  }
  for (let id = 1; id < state.buildings.length; id++) {
    const b = state.buildings[id];
    if (!b || b.state === BuildingState.Unused || b.buildingType !== BuildingType.Shipwright) continue;
    const slot = b.repairQueueId ?? 0;
    if (slot === 0) enqueueRepair(state, id);
    else if (state.repairQueue[slot - 1] && state.repairQueue[slot - 1].buildingId === 0) state.repairQueue[slot - 1].buildingId = id;
    else enqueueRepair(state, id);
  }
}

/**
 * Takes back the map changes of one created building (native RemoveCreatedTiles): a first pyramid part clears its
 * complex temple, a ferry landing unlinks its partner and frees its queues, and the venue, gatehouse and monument tiles
 * are removed.
 * @param {Object} state city state
 * @param {number} id building record id
 * @returns {void}
 */
function removeCreatedTiles(state, id) {
  const b = state.buildings[id];
  if (b.buildingType === BuildingType.Pyramid && (b.subtype ?? 0) === 0) pyramidClearComplexTemple(state, id);
  if (b.buildingType === BuildingType.FerryLanding) {
    const linked = b.linkedFerryBuildingId ?? 0;
    if (linked > 0 && state.buildings[linked]) state.buildings[linked].linkedFerryBuildingId = -1;
    ferryQueuesRelease(state, id);
  }
  undoRemoveCreatedTiles(state, id);
  if (b.buildingType === BuildingType.Fort) undoFort(state, id);
}

/**
 * Gives a fort's carried legion back to the mission records (native UndoFort): the first legion formation of the fort
 * whose legion id is the finished record of its kind restores the started record of that kind.
 * @param {Object} state city state with formations, carriedLegions (started) and finishedLegions
 * @param {number} id fort record id
 * @returns {void}
 */
function undoFort(state, id) {
  const fort = state.buildings[id];
  for (let formationId = 1; formationId < FORMATION_SLOTS; formationId++) {
    const formation = state.formations?.[formationId];
    if (!formation || formation.state === 0 || formation.isLegion !== 1 || formation.buildingId !== id) continue;
    const kind = FORT_LEGION_KIND.get(fort.subtype);
    if (kind === undefined) return;
    const finished = state.finishedLegions?.[kind];
    if (finished && state.carriedLegions && formation.legionId === finished.legionId) Object.assign(state.carriedLegions[kind], finished);
    return;
  }
}

/**
 * Sidebar undo (native CitySidebarUndo): undoes the construction and requests a redraw.
 * @param {Object} state city state with undoTimer
 * @returns {boolean} true when a construction was undone
 */
export function sidebarUndo(state) {
  const done = performUndo(state);
  if (state.undoTimer) state.undoTimer.redraw = 1;
  return done;
}
