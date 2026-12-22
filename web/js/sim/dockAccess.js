/**
 * Dock water access (TickStepDockWater, phase 19): every dock is marked when one of the tiles around its footprint
 * is on water that the river entry reaches by the water routing.
 * Original owners: game/building/DockAccess.c (DocksRefreshWaterAccess, DockIsConnectedToOpenWater) and
 * game/map/BuildingAccessQueries.c (BuildingHasAccessNeighbor), with the water distance field of
 * game/map/WaterRouting.c (WaterRoutingBuildDistance), which shipRouting.js ports as waterFieldFrom.
 * The dock flag shares byte 53 of the building record with the water access state (BuildingField.waterAccessState).
 */
import { waterFieldFrom, cellOf, pointOf } from "./shipRouting.js";
import { PERIMETER_TILE_DELTAS } from "./buildingAccess.js";
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { MAP_SIDE } from "../render/cityGeometry.js";
import { registerDockConnection } from "./constructionRequirements.js";

/** Footprint size of a dock for the access ring (BuildingHasAccessNeighbor(map, x, y, 3)). */
const DOCK_RING_SIZE = 3;
/** Number of ring slots that BuildingHasAccessNeighbor reads before it stops at a zero delta. */
const RING_SLOTS = 24;
/** Total number of grid tiles of the map grid. */
const TILE_COUNT = MAP_SIDE * MAP_SIDE;

/**
 * Tells whether a ring tile of the footprint is water that the river entry reaches (BuildingHasAccessNeighbor).
 * The ring stops at the first zero delta. A tile outside the grid is skipped, where the native code reads memory
 * outside the map.
 * @param {(x: number, y: number) => boolean} reach water reach test from the river entry (waterFieldFrom)
 * @param {number} x footprint map column
 * @param {number} y footprint map row
 * @param {{mapOrigin?: number}} [grids] city grids with the map origin of the map coordinates
 * @returns {boolean} true when a ring tile is reached water
 */
export function hasReachedWaterNeighbor(reach, x, y, grids = undefined) {
  const base = cellOf(grids, x, y);
  const deltas = PERIMETER_TILE_DELTAS[DOCK_RING_SIZE];
  for (let i = 0; i < RING_SLOTS; i += 1) {
    const delta = deltas[i];
    if (delta === 0) return false;
    const tile = base + delta;
    if (tile < 0 || tile >= TILE_COUNT) continue;
    const point = pointOf(grids, tile);
    if (reach(point.x, point.y)) return true;
  }
  return false;
}

/**
 * Dock water access of every dock (DocksRefreshWaterAccess): the water field is built from the river entry, then
 * each in-use dock without a house size gets 1 when its ring reaches that water, else 0. Skipped when the city has no
 * river entry (the native pointer is unset; -1 marks no entry here).
 * @param {Object} state city state with grids.terrain, buildings (indexed by id), city.riverEntryX and riverEntryY
 * @returns {void}
 */
export function refreshDockWaterAccess(state) {
  const entryX = state.city?.riverEntryX;
  const entryY = state.city?.riverEntryY;
  if (entryX === undefined || entryY === undefined || entryX < 0 || entryY < 0) return;
  const reach = waterFieldFrom(state.grids, entryX, entryY);
  const buildings = state.buildings;
  const highest = state.highestBuildingId ?? buildings.length - 1;
  for (let id = 1; id <= highest; id += 1) {
    const dock = buildings[id];
    if (!dock || dock.state !== BuildingState.InUse || dock.houseSize !== 0) continue;
    if (dock.buildingType !== BuildingType.Dock && dock.buildingType !== BuildingType.DockUp) continue;
    dock.waterAccessState = hasReachedWaterNeighbor(reach, dock.x, dock.y, state.grids) ? 1 : 0;
  }
}

/**
 * Tells whether a dock site reaches the open water (DockIsConnectedToOpenWater): the water field is built from the river
 * entry and the ring of the footprint must hold a reached water tile. Null when the city has no river entry.
 * @param {Object} state city state with grids and city.riverEntryX and riverEntryY
 * @param {number} x footprint grid column (the placement frame, without the map origin)
 * @param {number} y footprint grid row
 * @returns {boolean | null} the answer, or null when there is no river entry to build the field from
 */
export function dockConnectedToOpenWater(state, x, y) {
  const entryX = state.city?.riverEntryX;
  const entryY = state.city?.riverEntryY;
  if (entryX === undefined || entryY === undefined || entryX < 0 || entryY < 0 || !state.grids) return null;
  const origin = state.grids.mapOrigin ?? 0;
  const mapX = x - (origin % MAP_SIDE);
  const mapY = y - Math.trunc(origin / MAP_SIDE);
  return hasReachedWaterNeighbor(waterFieldFrom(state.grids, entryX, entryY), mapX, mapY, state.grids);
}

registerDockConnection(dockConnectedToOpenWater);
