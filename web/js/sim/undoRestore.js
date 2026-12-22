/**
 * Undo of the last construction (native CityUndoPerform and CitySidebarUndo, the sidebar undo button): the cost is
 * refunded and what the construction changed comes back. Roads, ditches and walls restore the terrain and canal water,
 * bridges the terrain and bridge pieces, plazas and gardens the terrain, canal water, footprint and edge bytes, and the
 * free tiles take their saved image; a building construction removes the tiles of each created building
 * (RemoveCreatedTiles) and marks it for the lifecycle; then the routing grids, the monument slots and the surface
 * images are rebuilt.
 * Original owner: game/ui/CityUndoLive.c (CityUndoPerform, RemoveCreatedTiles, CitySidebarUndo),
 * game/building/ConstructionCommitSupport.c (MapRestoreFreeTileImages).
 * Not ported: the clear land branch (restore of the saved building records, CityUndoRestoreBuilding, houses and the
 * mausoleum images), so clear land is not undone; the fort's saved legion (UndoFort: the web keeps no started and
 * finished legion copies); the storage, ferry and repair link resets, which only relink restored records.
 */
import { rebuildMonumentSlots } from "./monumentSlots.js";
import { BuildingType, BuildMenuRow } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { undoRemoveCreatedTiles } from "./lifecycle.js";
import { pyramidClearComplexTemple } from "./demolitionParts.js";
import { ferryQueuesRelease } from "./ferry.js";
import { storeAnywhere } from "./giftStorage.js";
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
/** Resources the undo gives back to the storage (native ResourceStorableEnd). */
const RESOURCE_STORABLE_END = 36;

/**
 * Tells whether the undo button is enabled: an armed undo of a construction this port can restore.
 * @param {Object} state city state with undoTimer
 * @returns {boolean} true when the undo is ready and available for a construction other than clear land
 */
export function canUndo(state) {
  const undo = state.undoTimer;
  if (!undo || undo.ready !== 1 || undo.mode !== 1 || !undo.saved) return false;
  return undo.kind !== BuildingType.ClearLand;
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
  if (WALL_TOOLS.has(tool) || BRIDGE_TOOLS.has(tool) || SURFACE_TOOLS.has(tool)) {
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
  // Native CityUndoLive: the monument slots are rebuilt before the tiles are refreshed.
  rebuildMonumentSlots(state);
  state.surfaceRefresh?.(state);
  state.onEvent?.("treasuryChanged", { treasury: city.treasury });
  return true;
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
