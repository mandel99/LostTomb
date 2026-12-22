/**
 * Building lifecycle step of the web port (native BuildingUpdateLifecycle, TickStepLifecycle at phase 40):
 * records that the player deleted or that became rubble lose their tiles on the city grids and their record is
 * freed for reuse. Created records become in use first, as the native loop does.
 *
 * A record in the undo state (a house the city displaced, or one the undo tool took back) is removed like a player-deleted
 * one (native RemoveBuilding), and the citizen and noncitizen routing is refreshed around each removed building.
 * Not ported yet: the undo tool's gatehouse and venue removal, the monument tile removal, the flood and canal
 * refreshes and the undo tool's finish-build callback.
 */
import { BuildingState } from "./cityState.js";
import { MAP_SIDE, gridTileOfMap, mapTileGridIndex } from "../render/cityGeometry.js";
import { groundImage } from "./groundImages.js";
import { refreshCitizenRouting } from "./routingGrids.js";
import { releaseBuildingLinks } from "./buildingLinks.js";

/** Terrain flag bit that marks a tile as holding a building (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;

/** Footprint byte bits kept when a building's tiles are cleared (the top three bits, as in construction.js). */
const FOOTPRINT_KEPT_BITS = 224;

/**
 * Removes the tiles still owned by a building record from the grids: each owned tile loses its building id and
 * building flag, keeps the top footprint bits, loses its edge flags and takes the ground image.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} id building record index owning the tiles
 * @param {Object} record building record with x, y and size
 * @param {(grids: Object, x: number, y: number) => number} ground ground image provider for the cleared tiles (grid tile)
 * @param {number} [gridStart] grid index of the scenario's first tile (state.gridStart)
 * @returns {void}
 */
function clearOwnedTiles(grids, id, record, ground, gridStart = 0) {
  const size = Math.max(1, record.size ?? 1);
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const mx = record.x + col;
      const my = record.y + row;
      if (mx < 0 || my < 0 || mx >= MAP_SIDE || my >= MAP_SIDE) continue;
      const index = mapTileGridIndex(mx, my, gridStart);
      if (grids.buildingIds[index] !== id) continue;
      const tile = gridTileOfMap(mx, my, gridStart);
      grids.buildingIds[index] = 0;
      grids.terrain[index] = (grids.terrain[index] & ~TERRAIN_BUILDING) >>> 0;
      grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
      grids.edges[index] = 0;
      grids.images[index] = ground(grids, tile.x, tile.y);
    }
  }
}

/**
 * Unlinks a record from its neighbouring parts of a multi-part building, so the chain no longer points at it
 * (native BuildingReleaseLinks, as far as the part links are concerned).
 * @param {Object} state city state with the buildings records
 * @param {number} id record index being freed
 * @returns {void}
 */
function unlinkParts(state, id) {
  const record = state.buildings[id];
  const prev = record.prevPartBuildingId ?? 0;
  const next = record.nextPartBuildingId ?? 0;
  const before = prev > 0 ? state.buildings[prev] : null;
  const after = next > 0 ? state.buildings[next] : null;
  if (before && before.nextPartBuildingId === id) before.nextPartBuildingId = 0;
  if (after && after.prevPartBuildingId === id) after.prevPartBuildingId = 0;
}

/**
 * Frees a building record for reuse: unlinks its parts and resets every field to zero (native BuildingDelete
 * fills the record with zeros). The record index itself is kept.
 * @param {Object} state city state with the buildings records
 * @param {number} id record index to free
 * @returns {void}
 */
function freeRecord(state, id) {
  // Native BuildingDelete: BuildingReleaseLinks detaches the city-wide references first.
  releaseBuildingLinks(state, id);
  unlinkParts(state, id);
  const record = state.buildings[id];
  for (const key of Object.keys(record)) {
    if (key === "id") continue;
    if (typeof record[key] === "number") record[key] = 0;
    else if (typeof record[key] === "boolean") record[key] = false;
  }
  record.state = BuildingState.Unused;
}

/**
 * Runs one lifecycle step over every building record in index order. A created record becomes in use. A record
 * in use with a house population is skipped. Player-deleted and rubble records lose their remaining tiles to the
 * ground image; a rubble house first removes its people through state.fireHooks.removePeople. Game-deleted records
 * are freed without touching the grids. Each freed record is reset to the unused state.
 * @param {Object} state city state with grids, buildings and optional fireHooks
 * @param {{groundImage?: (grids: Object, x: number, y: number) => number, imageTags?: Array, runtimeImages?: Array} | null} [context]
 *   game context for the ground image; a context.groundImage callback overrides the default provider
 * @returns {number} the count of freed records
 */
export function stepLifecycle(state, context = null) {
  const grids = state.grids;
  const ground = context?.groundImage ?? ((g, x, y) => groundImage(g, x, y, context));
  let freed = 0;
  for (let id = 1; id < state.buildings.length; id++) {
    const record = state.buildings[id];
    if (!record) continue;
    if (record.state === BuildingState.Created) record.state = BuildingState.InUse;
    if (record.state === BuildingState.InUse && record.houseSize !== 0) continue;
    if (record.state === BuildingState.DeletedByPlayer || record.state === BuildingState.Undo) {
      clearOwnedTiles(grids, id, record, ground, state.gridStart);
      const size = Math.max(1, record.size ?? 1);
      refreshCitizenRouting(state, record.x - 1, record.y - 1, record.x + size, record.y + size);
      freeRecord(state, id);
      freed++;
    } else if (record.state === BuildingState.Rubble) {
      if (record.houseSize !== 0 && record.housePopulation !== 0) {
        state.fireHooks?.removePeople?.(state, record.housePopulation);
      }
      clearOwnedTiles(grids, id, record, ground, state.gridStart);
      freeRecord(state, id);
      freed++;
    } else if (record.state === BuildingState.DeletedByGame) {
      freeRecord(state, id);
      freed++;
    }
  }
  return freed;
}
