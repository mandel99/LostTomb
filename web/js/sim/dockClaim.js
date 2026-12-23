/**
 * Dock queries of the trade ships: the dock a ship claims, the water tile beside a dock where a ship waits and the slot
 * of a dock in the city's dock list (city.dockBuildingIds, filled by countActiveBuildings).
 *
 * Original owners: game/map/WaterTargets.c (DockClaimPosition, DockFindWaitingPosition), game/building/TypeQueries.c
 * (DockRegistryIndex). The native tests of the dock count are left out: a city without docks has an empty list.
 * A ship keeps the list slot it searches from in carrierStockIndex (native searchIndex shares that byte).
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { ensureTileChain } from "./tileChain.js";

/** Docks in the city's dock list (native DockRegistryCapacity). */
export const DOCK_SLOTS = 10;
/** Distances of the two waiting tiles of a dock: tiles before the corner and tiles past the corner on the far sides. */
const WAITING_TILES = Object.freeze([[2, 4], [3, 5]]);

/**
 * The dock list of the city.
 * @param {Object} state city state with city.dockBuildingIds
 * @returns {ArrayLike<number>} the ten building ids, 0 for an empty slot
 */
function dockList(state) {
  return state.city?.dockBuildingIds ?? [];
}

/**
 * Water tile in front of a dock on the side its orientation names (native PublishPoint).
 * @param {{x: number, y: number, industryOrientation?: number}} dock dock building record
 * @param {number} before tiles before the corner for the top (0) and left (3) sides
 * @param {number} past tiles past the corner for the right (1) and bottom (2) sides
 * @returns {{x: number, y: number}} the map tile
 */
function dockFrontTile(dock, before, past) {
  const side = dock.industryOrientation ?? 0;
  return {
    x: dock.x + (side === 1 ? past : side === 0 || side === 2 ? 1 : -before),
    y: dock.y + (side === 0 ? -before : side === 2 ? past : 1),
  };
}

/**
 * Claims a dock for a ship (native DockClaimPosition): the first dock from the ship's list slot on that no boat or the
 * ship itself holds. When every dock is held, the dock in the last list slot is taken from its boat, as in the original.
 * @param {Object} state city state with buildings and city.dockBuildingIds
 * @param {Object} walker ship walker record (carrierStockIndex is the first slot)
 * @returns {{dock: number, x: number, y: number} | null} the dock and the tile in front of it, or null without a dock
 */
export function claimDockPosition(state, walker) {
  const list = dockList(state);
  let candidate = 0;
  for (let slot = walker.carrierStockIndex ?? 0; slot < DOCK_SLOTS; slot += 1) {
    candidate = list[slot] ?? 0;
    if (candidate > 0) {
      const owner = state.buildings[candidate].boatWalkerId ?? 0;
      if (owner === 0 || owner === walker.id) break;
    }
  }
  if (candidate <= 0) return null;
  const dock = state.buildings[candidate];
  dock.boatWalkerId = walker.id;
  return { dock: candidate, ...dockFrontTile(dock, 1, 3) };
}

/**
 * Finds a tile where a ship waits for a dock (native DockFindWaitingPosition): the tile two out from each dock, then the
 * tile three out, the first one that no walker stands on.
 * @param {Object} state city state with buildings, grids, walkers and city.dockBuildingIds
 * @param {Object} walker ship walker record (carrierStockIndex is the first slot)
 * @returns {{x: number, y: number} | null} the map tile, or null when no tile is free
 */
export function findDockWaitingPosition(state, walker) {
  const list = dockList(state);
  const heads = ensureTileChain(state)?.gridHeads;
  const origin = state.gridStart ?? state.mapOrigin ?? 0;
  for (const [before, past] of WAITING_TILES) {
    for (let slot = walker.carrierStockIndex ?? 0; slot < DOCK_SLOTS; slot += 1) {
      const id = list[slot] ?? 0;
      if (id <= 0) continue;
      const tile = dockFrontTile(state.buildings[id], before, past);
      if ((heads?.[origin + tile.y * MAP_SIDE + tile.x] ?? 0) === 0) return tile;
    }
  }
  return null;
}

/**
 * Slot of a dock in the city's dock list (native DockRegistryIndex).
 * @param {Object} state city state with city.dockBuildingIds
 * @param {number} buildingId dock building id
 * @returns {number} the slot, or -1 when the list does not hold the building
 */
export function dockRegistryIndex(state, buildingId) {
  return Array.prototype.indexOf.call(dockList(state), buildingId);
}
