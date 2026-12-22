/**
 * Undo of the last construction (native CityUndoPerform and CitySidebarUndo, the sidebar undo button): the cost is
 * refunded and the grids saved at the start of the construction come back. The roads, walls (mud, brick and stone) and
 * bridges are restored from the backup of undoArming.js: the terrain and canal water (roads and walls) or the bridge
 * pieces (bridges) are copied back, and every free tile (no building) takes its saved image; then the routing grids
 * are rebuilt and the surface images refreshed.
 * Original owner: game/ui/CityUndoLive.c (CityUndoPerform, CitySidebarUndo), game/building/ConstructionCommitSupport.c
 * (MapRestoreFreeTileImages).
 * Not ported, so the undo is offered only for the roads, walls and bridges: the clear land and building branches
 * (restore of the saved building records, removal of the created tiles and parts, houses, temples, monuments, farms),
 * the refund of resources (undo.costs, native CityUndoStoreAnywhere; the three tools put none in it), the storage, ferry
 * and repair link resets and the monument slot rebuild (no building is created or changed by these three tools).
 */
import { rebuildMonumentSlots } from "./monumentSlots.js";
import { BuildingType } from "./buildMenu.js";
import { refreshCitizenRouting } from "./routingGrids.js";
import { forEachDiamondTile } from "./surfaceBounds.js";
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Construction tools that the undo restore handles. */
const WALL_TOOLS = new Set([BuildingType.MudWall, BuildingType.BrickWall, BuildingType.Wall, BuildingType.Road]);
const BRIDGE_TOOLS = new Set([BuildingType.SmallBridge, BuildingType.LargeBridge]);

/**
 * Tells whether the undo button is enabled: an armed undo of a construction this port can restore.
 * @param {Object} state city state with undoTimer
 * @returns {boolean} true when the undo is ready and available for a road, wall or bridge
 */
export function canUndo(state) {
  const undo = state.undoTimer;
  if (!undo || undo.ready !== 1 || undo.mode !== 1 || !undo.saved) return false;
  return WALL_TOOLS.has(undo.kind) || BRIDGE_TOOLS.has(undo.kind);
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
  restoreGrid(grids, saved, "terrain");
  if (BRIDGE_TOOLS.has(undo.kind)) restoreGrid(grids, saved, "tileDirection");
  else restoreGrid(grids, saved, "canalWater");
  if (saved.images) restoreFreeTileImages(grids, saved.images);
  refreshCitizenRouting(state, 0, 0, MAP_SIDE - 1, MAP_SIDE - 1);
  undo.count = 0;
  // Native CityUndoLive: the monument slots are rebuilt before the tiles are refreshed.
  rebuildMonumentSlots(state);
  state.surfaceRefresh?.(state);
  state.onEvent?.("treasuryChanged", { treasury: city.treasury });
  return true;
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
