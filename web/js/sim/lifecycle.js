/**
 * Building lifecycle step of the web port (native BuildingUpdateLifecycle, TickStepLifecycle at phase 40):
 * records that the player deleted or that became rubble lose their tiles on the city grids and their record is
 * freed for reuse. Created records become in use first, as the native loop does.
 *
 * A record in the undo state (a house the city displaced, or one the undo tool took back) is removed like a player-deleted
 * one (native RemoveBuilding), and the citizen and noncitizen routing is refreshed around each removed building.
 * Not ported yet: the monument tile removal of the library, Abu Simbel, Caesareum, lighthouse and royal tombs, the water
 * revalidation after a pyramid part and the undo tool's finish-build callback.
 */
import { BuildingState } from "./cityState.js";
import { MAP_SIDE, gridTileOfMap, mapTileGridIndex } from "../render/cityGeometry.js";
import { groundImage } from "./groundImages.js";
import { buildCitizenRouting, buildNoncitizenRouting } from "./routingGrids.js";
import { refreshIrrigationDitches } from "./irrigationDitchImages.js";
import { releaseBuildingLinks } from "./buildingLinks.js";
import { BuildingType } from "./buildMenu.js";
import { GATE_PARTS } from "./gatehousePlacement.js";
import { undoVenueRemove } from "./venues.js";
import { followLink } from "./fire.js";
import { SUN_TEMPLE_PARTS } from "./monumentPlacement.js";
import { TERRAIN_KEPT_ON_CLEAR } from "./construction.js";

/** Terrain flag bit that marks a tile as holding a building (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;

/** Terrain bits of rock, water, road, canal and floodplain (native TerrainFlagRock, Water, Road, Canal, Floodplain). */
const TERRAIN_ROCK = 2;
const TERRAIN_WATER = 4;
const TERRAIN_ROAD = 64;
const TERRAIN_CANAL = 256;
const TERRAIN_FLOODPLAIN = 65536;
/** Edge byte bits a cleared tile keeps, and the draw flag it takes (native (edge & 192) | 64). */
const EDGE_KEPT_BITS = 192;
const DRAW_TILE_FLAG = 64;
/** Farm types whose clear covers 3x3 (native BuildingTypeIsFarm). */
const FARM_TYPES = new Set([100, 101, 102, 103, 104, 105, 196, 224]);
/** Towers and wall gatehouses whose removal refreshes the ditch images (native MudTower to BrickGatehouseUp). */
const WALL_PIECE_TYPES = new Set([
  BuildingType.MudTower, BuildingType.BrickTower, BuildingType.Tower, BuildingType.MudGatehouse,
  BuildingType.BrickGatehouse, BuildingType.MudGatehouseUp, BuildingType.BrickGatehouseUp,
]);
/** Venue types (native FestivalSquare, Bandstand, Booth, Pavilion). */
const VENUE_TYPES = new Set([BuildingType.FestivalSquare, BuildingType.Bandstand, BuildingType.Booth, BuildingType.Pavilion]);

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
function clearOwnedTiles(grids, id, record, ground, gridStart = 0, at = null, side = null, rubbleTypes = null) {
  const type = record.buildingType;
  let x0 = at ? at.x : record.x;
  let y0 = at ? at.y : record.y;
  let size = side ?? Math.max(1, record.size ?? 1);
  if (type === BuildingType.Pyramid) {
    // Native MapClearBuildingTiles: a pyramid part clears the 2x2 square at its grid offset.
    const tile = gridTileOfMap(0, 0, gridStart);
    x0 = (record.gridOffset % MAP_SIDE) - tile.x;
    y0 = Math.trunc(record.gridOffset / MAP_SIDE) - tile.y;
    size = 2;
  } else if (FARM_TYPES.has(type)) {
    size = 3;
  } else if (type === BuildingType.SunTemple) {
    size = SUN_TEMPLE_PARTS[record.subtype ?? 0]?.size ?? size;
  }
  const originIndex = mapTileGridIndex(x0, y0, gridStart);
  if (grids.terrain[originIndex] === TERRAIN_ROCK) return;
  let kept = TERRAIN_KEPT_ON_CLEAR | TERRAIN_WATER;
  if (type === BuildingType.Roadblock) kept |= grids.terrain[originIndex] & (TERRAIN_ROAD | TERRAIN_CANAL);
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const mx = x0 + col;
      const my = y0 + row;
      if (mx < 0 || my < 0 || mx >= MAP_SIDE || my >= MAP_SIDE) continue;
      const index = mapTileGridIndex(mx, my, gridStart);
      if (grids.buildingIds[index] !== id) continue;
      if (rubbleTypes && type !== BuildingType.BurningRuin) rubbleTypes.set(index, type);
      const tile = gridTileOfMap(mx, my, gridStart);
      grids.buildingIds[index] = 0;
      grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
      if (grids.canalWater) grids.canalWater[index] = 0;
      grids.edges[index] = ((grids.edges[index] & EDGE_KEPT_BITS) | DRAW_TILE_FLAG) & 255;
      const terrain = grids.terrain[index];
      grids.terrain[index] = ((terrain & TERRAIN_WATER) !== 0 && (terrain & TERRAIN_FLOODPLAIN) === 0
        ? terrain & TERRAIN_WATER : terrain & kept) >>> 0;
      grids.images[index] = ground(grids, tile.x, tile.y);
    }
  }
}

/**
 * Removes the map tiles of a record the lifecycle frees (native RemoveBuilding of BuildingUpdateLifecycle): a gatehouse
 * clears its four parts (CityUndoGatehouseRemove), the first part of a venue removes the venue square (CityUndoVenueRemove)
 * and its other parts clear nothing, and the other buildings clear their footprint (MapClearBuildingTiles).
 * @param {Object} state city state with grids, buildings and rubbleTypes
 * @param {number} id record id
 * @param {(grids: Object, x: number, y: number) => number} ground ground image provider
 * @returns {void}
 */
function removeBuildingTiles(state, id, ground) {
  const grids = state.grids;
  const record = state.buildings[id];
  const type = record.buildingType;
  const rubbleTypes = (state.rubbleTypes ??= new Map());
  if (type === BuildingType.Gatehouse || type === BuildingType.GatehouseUp) {
    for (const part of GATE_PARTS) {
      const at = record.industryOrientation === 1
        ? { x: record.x + part.dy, y: record.y + part.dx }
        : { x: record.x + part.dx, y: record.y + part.dy };
      clearOwnedTiles(grids, id, record, ground, state.gridStart, at, part.size, rubbleTypes);
    }
    return;
  }
  if (VENUE_TYPES.has(type)) {
    if (followLink(state.buildings, id) === id) undoVenueRemove(state, id, type);
    return;
  }
  clearOwnedTiles(grids, id, record, ground, state.gridStart, null, null, rubbleTypes);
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
  let canals = false;
  let routing = false;
  for (let id = 1; id < state.buildings.length; id++) {
    const record = state.buildings[id];
    if (!record) continue;
    if (record.state === BuildingState.Created) record.state = BuildingState.InUse;
    if (record.state === BuildingState.InUse && record.houseSize !== 0) continue;
    if (record.state === BuildingState.DeletedByPlayer || record.state === BuildingState.Undo) {
      const type = record.buildingType;
      if (WALL_PIECE_TYPES.has(type) || type === BuildingType.Gatehouse || type === BuildingType.GatehouseUp) canals = true;
      // Native RemoveBuilding: a venue part other than the first one leaves the routing alone.
      if (!VENUE_TYPES.has(type) || followLink(state.buildings, id) === id) routing = true;
      removeBuildingTiles(state, id, ground);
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
  // Native BuildingUpdateLifecycle tail: the ditch images after a wall piece and the full routing after a removal. The
  // water revalidation after a pyramid part (MapRevalidateWaterImages) is not ported.
  if (canals && grids.terrain) refreshIrrigationDitches(grids, context);
  if (routing && grids.citizenRouting) {
    buildCitizenRouting(state);
    buildNoncitizenRouting(state);
  }
  return freed;
}
