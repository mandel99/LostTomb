/**
 * Building lifecycle step of the web port (native BuildingUpdateLifecycle, TickStepLifecycle at phase 40):
 * records that the player deleted or that became rubble lose their tiles on the city grids and their record is
 * freed for reuse. Created records become in use first, as the native loop does.
 *
 * A record in the undo state (a house the city displaced, or one the undo tool took back) is removed like a player-deleted
 * one (native RemoveBuilding), and the citizen and noncitizen routing is refreshed around each removed building.
 * A removed pyramid part runs the water revalidation (waterRevalidation.js).
 */
import { BuildingState } from "./cityState.js";
import { MAP_SIDE, mapTileGridIndex } from "../render/cityGeometry.js";
import { groundImage } from "./groundImages.js";
import { buildCitizenRouting, buildNoncitizenRouting } from "./routingGrids.js";
import { refreshIrrigationDitches } from "./irrigationDitchImages.js";
import { releaseBuildingLinks } from "./buildingLinks.js";
import { BuildingType } from "./buildMenu.js";
import { GATE_PARTS } from "./gatehousePlacement.js";
import { undoVenueRemove } from "./venues.js";
import { finishConstruction } from "./undoArming.js";
import { revalidateWaterImages } from "./waterRevalidation.js";
import { followLink } from "./fire.js";
import { LIBRARY_PARTS, LIGHTHOUSE_PARTS, SUN_TEMPLE_PARTS } from "./monumentPlacement.js";
import { ROYAL_TOMB_SPECIAL_PART, monumentPartTable, royalTombPartTable } from "./projectionRecords.js";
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
/** Footprint size bits and the edge column and row bits (native access & 15, edge & 7, edge & 56). */
const FOOTPRINT_SIZE_BITS = 15;
const EDGE_COLUMN_BITS = 7;
const EDGE_ROW_BITS = 56;
/** Groundwater bit, the rock bits and the surface kind bits (native TerrainFlagGroundwater, TerrainMaskMonumentRock,
 * TerrainMaskAnyRock, TerrainMaskSurfaceKinds). */
const TERRAIN_GROUNDWATER = 128;
const TERRAIN_MASK_MONUMENT_ROCK = 536870914;
const TERRAIN_MASK_ANY_ROCK = 540016642;
const TERRAIN_MASK_SURFACE_KINDS = 1714751871;
/** Abu Simbel part kind of open ground and lighthouse part kind of the tower (native AbuSimbelOpenGround, LighthouseTower). */
const ABU_SIMBEL_OPEN_GROUND = 9;
const LIGHTHOUSE_TOWER = 0;
/** Royal tomb types and their part table names. */
const ROYAL_TOMBS = new Map([
  [BuildingType.SmallRoyalTomb, "small"], [BuildingType.MediumRoyalTomb, "medium"],
  [BuildingType.LargeRoyalTomb, "large"], [BuildingType.GrandRoyalTomb, "grand"],
]);
/** Monuments with their own tile removal (native IsMonumentRemoval). */
const MONUMENT_REMOVAL_TYPES = new Set([
  BuildingType.AlexandriaLibrary, BuildingType.AbuSimbel, BuildingType.Caesareum, BuildingType.Lighthouse,
  BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb,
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
function clearOwnedTiles(grids, id, record, ground, gridStart = 0, at = null, rubbleTypes = null) {
  const type = record.buildingType;
  const x = at ? at.x : record.x;
  const y = at ? at.y : record.y;
  if (x < 0 || y < 0 || x >= MAP_SIDE || y >= MAP_SIDE) return;
  let origin;
  let size;
  if (type === BuildingType.Pyramid) {
    // Native MapClearBuildingTiles: a pyramid part clears the 2x2 square at its grid offset.
    origin = record.gridOffset;
    size = 2;
  } else {
    ({ origin, size } = buildingTilesTopLeft(grids, mapTileGridIndex(x, y, gridStart)));
  }
  if (grids.terrain[origin] === TERRAIN_ROCK) return;
  if (FARM_TYPES.has(type)) size = 3;
  else if (type === BuildingType.SunTemple) size = SUN_TEMPLE_PARTS[record.subtype ?? 0]?.size ?? size;
  let kept = TERRAIN_KEPT_ON_CLEAR | TERRAIN_WATER;
  if (type === BuildingType.Roadblock) kept |= grids.terrain[origin] & (TERRAIN_ROAD | TERRAIN_CANAL);
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = origin + row * MAP_SIDE + col;
      if (id && grids.buildingIds[index] !== id) continue;
      if (rubbleTypes && id && type !== BuildingType.BurningRuin) rubbleTypes.set(index, type);
      grids.buildingIds[index] = 0;
      grids.footprints[index] &= FOOTPRINT_KEPT_BITS;
      if (grids.heat) grids.heat[index] = 0;
      if (grids.canalWater) grids.canalWater[index] = 0;
      grids.edges[index] = ((grids.edges[index] & EDGE_KEPT_BITS) | DRAW_TILE_FLAG) & 255;
      if (grids.tileDirection) grids.tileDirection[index] = 0;
      const terrain = grids.terrain[index];
      grids.terrain[index] = ((terrain & TERRAIN_WATER) !== 0 && (terrain & TERRAIN_FLOODPLAIN) === 0
        ? terrain & TERRAIN_WATER : terrain & kept) >>> 0;
      grids.images[index] = ground(grids, index % MAP_SIDE, Math.trunc(index / MAP_SIDE));
    }
  }
}

/**
 * Finds the top-left tile of the building drawn on a tile (native MapBuildingTilesTopLeft): the footprint byte gives the
 * size, and the edge byte's column and row bits walk back to the first column and row.
 * @param {Object} grids city grids with footprints and edges
 * @param {number} cell grid index of the tile
 * @returns {{origin: number, size: number}} grid index of the top-left tile and the square size
 */
function buildingTilesTopLeft(grids, cell) {
  const access = grids.footprints[cell] & FOOTPRINT_SIZE_BITS;
  const size = access >= 1 && access <= 5 ? access + 1 : 1;
  let tile = cell;
  for (let i = 0; i < size; i++) {
    if ((grids.edges[tile] & EDGE_COLUMN_BITS) === 0) break;
    tile -= 1;
  }
  for (let i = 0; i < size; i++) {
    if ((grids.edges[tile] & EDGE_ROW_BITS) === 0) break;
    tile -= MAP_SIDE;
  }
  return { origin: tile, size };
}

/**
 * Sets the rock kind of a tile (native EditorTerrainSetRockKind): the rock bits are replaced and the other surface kinds
 * dropped.
 * @param {Object} grids city grids with terrain
 * @param {number} cell grid index
 * @param {number} kind rock bits to set
 * @returns {void}
 */
function setRockKind(grids, cell, kind) {
  const terrain = grids.terrain[cell];
  if ((terrain & TERRAIN_MASK_ANY_ROCK) === kind) return;
  grids.terrain[cell] = (((terrain & ~TERRAIN_MASK_ANY_ROCK) | kind) & (~TERRAIN_MASK_SURFACE_KINDS | TERRAIN_MASK_ANY_ROCK)) >>> 0;
}

/**
 * Clears a royal tomb part (native RoyalTombClearTiles): every tile of the part loses its building, footprint, canal,
 * heat, edge and damage values and keeps only monument rock, or groundwater under the last (shaft) part; the images stay.
 * @param {Object} state city state with grids and gridStart
 * @param {Object} record building record of the part
 * @param {"small" | "medium" | "large" | "grand"} tomb royal tomb name
 * @returns {void}
 */
function royalTombClearTiles(state, record, tomb) {
  const grids = state.grids;
  const part = record.subtype ?? 0;
  const size = royalTombPartTable(tomb)[part]?.size ?? 0;
  const terrain = part !== ROYAL_TOMB_SPECIAL_PART[tomb] ? TERRAIN_MASK_MONUMENT_ROCK : TERRAIN_GROUNDWATER;
  for (let i = 0; i < size; i++) {
    for (let j = 0; j < size; j++) {
      const cell = mapTileGridIndex(record.x + i, record.y + j, state.gridStart);
      grids.buildingIds[cell] = 0;
      grids.footprints[cell] &= FOOTPRINT_KEPT_BITS;
      if (grids.canalWater) grids.canalWater[cell] = 0;
      if (grids.heat) grids.heat[cell] = 0;
      grids.edges[cell] = ((grids.edges[cell] & EDGE_KEPT_BITS) | DRAW_TILE_FLAG) & 255;
      if (grids.tileDirection) grids.tileDirection[cell] = 0;
      grids.terrain[cell] = terrain;
    }
  }
}

/**
 * Clears the tiles of a monument part one by one (native AbuSimbelRemoveTiles, LighthouseRemoveTiles, LibraryRemoveTiles
 * and CaesareumRemoveTiles); Abu Simbel leaves monument rock under every part but the open ground, the lighthouse leaves
 * rock under its tower, and the library first clears from its anchor.
 * @param {Object} state city state
 * @param {number} id record id
 * @param {Object} record building record
 * @param {(grids: Object, x: number, y: number) => number} ground ground image provider
 * @param {Map} rubbleTypes rubble type per tile
 * @returns {void}
 */
function monumentRemoveTiles(state, id, record, ground, rubbleTypes) {
  const grids = state.grids;
  const type = record.buildingType;
  const table = type === BuildingType.AbuSimbel ? monumentPartTable("abuSimbel")
    : type === BuildingType.Caesareum ? monumentPartTable("caesareum")
      : type === BuildingType.Lighthouse ? LIGHTHOUSE_PARTS : LIBRARY_PARTS;
  const part = table[record.subtype ?? 0];
  if (!part) return;
  const clear = (x, y) => clearOwnedTiles(grids, id, record, ground, state.gridStart, { x, y }, rubbleTypes);
  if (type === BuildingType.AlexandriaLibrary) clear(record.x, record.y);
  for (let i = 0; i < part.size; i++) {
    for (let j = 0; j < part.size; j++) {
      const x = record.x + i;
      const y = record.y + j;
      clear(x, y);
      const cell = mapTileGridIndex(x, y, state.gridStart);
      if (type === BuildingType.AbuSimbel && part.kind !== ABU_SIMBEL_OPEN_GROUND) setRockKind(grids, cell, TERRAIN_MASK_MONUMENT_ROCK);
      if (type === BuildingType.Lighthouse && part.kind === LIGHTHOUSE_TOWER) setRockKind(grids, cell, TERRAIN_ROCK);
    }
  }
}

/**
 * Removes the tiles of a building the undo takes back (the tile branches of native RemoveCreatedTiles in
 * game/ui/CityUndoLive.c): a booth, bandstand or pavilion removes its venue square, a gatehouse clears its parts, the
 * library, Abu Simbel, Caesareum and lighthouse clear their part tile by tile and a royal tomb part leaves its rock.
 * @param {Object} state city state with grids, buildings and rubbleTypes
 * @param {number} id building record id
 * @returns {void}
 */
export function undoRemoveCreatedTiles(state, id) {
  const record = state.buildings[id];
  const type = record?.buildingType;
  const ground = (g, x, y) => groundImage(g, x, y, null);
  if (type === BuildingType.Booth || type === BuildingType.Bandstand || type === BuildingType.Pavilion) {
    undoVenueRemove(state, id, type);
  } else if (type === BuildingType.Gatehouse || type === BuildingType.GatehouseUp
    || ROYAL_TOMBS.has(type) || type === BuildingType.AlexandriaLibrary || type === BuildingType.AbuSimbel
    || type === BuildingType.Caesareum || type === BuildingType.Lighthouse) {
    removeBuildingTiles(state, id, ground);
  }
}

/**
 * Removes the map tiles of a record the lifecycle frees (native RemoveBuilding of BuildingUpdateLifecycle): a gatehouse
 * clears its four parts (CityUndoGatehouseRemove), the first part of a venue removes the venue square (CityUndoVenueRemove)
 * and its other parts clear nothing, the monuments clear their parts tile by tile, and the other buildings clear their
 * footprint (MapClearBuildingTiles).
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
      clearOwnedTiles(grids, id, record, ground, state.gridStart, at, rubbleTypes);
    }
    return;
  }
  if (VENUE_TYPES.has(type)) {
    if (followLink(state.buildings, id) === id) undoVenueRemove(state, id, type);
    return;
  }
  if (ROYAL_TOMBS.has(type)) {
    royalTombClearTiles(state, record, ROYAL_TOMBS.get(type));
    return;
  }
  if (type === BuildingType.AlexandriaLibrary || type === BuildingType.AbuSimbel || type === BuildingType.Caesareum
    || type === BuildingType.Lighthouse) {
    monumentRemoveTiles(state, id, record, ground, rubbleTypes);
    return;
  }
  clearOwnedTiles(grids, id, record, ground, state.gridStart, null, rubbleTypes);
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
  // Native BuildingDelete: with the clear land tool selected the undo of the demolition becomes ready.
  if (state.buildingTool === BuildingType.ClearLand) finishConstruction(state, state.placementCost ?? 0);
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
  let floods = false;
  for (let id = 1; id < state.buildings.length; id++) {
    const record = state.buildings[id];
    if (!record) continue;
    if (record.state === BuildingState.Created) record.state = BuildingState.InUse;
    if (record.state === BuildingState.InUse && record.houseSize !== 0) continue;
    if (record.state === BuildingState.DeletedByPlayer || record.state === BuildingState.Undo) {
      const type = record.buildingType;
      if (WALL_PIECE_TYPES.has(type) || type === BuildingType.Gatehouse || type === BuildingType.GatehouseUp) canals = true;
      if (type === BuildingType.Pyramid) floods = true;
      // Native RemoveBuilding: a venue part other than the first one leaves the routing alone.
      if (!VENUE_TYPES.has(type) || followLink(state.buildings, id) === id) routing = true;
      removeBuildingTiles(state, id, ground);
      // Native RemoveBuilding: a removed library, Caesareum, lighthouse or royal tomb (Abu Simbel only with the clear land
      // tool) makes the undo unavailable.
      if (state.undoTimer && ((state.buildingTool === BuildingType.ClearLand && type === BuildingType.AbuSimbel)
        || (type !== BuildingType.AbuSimbel && MONUMENT_REMOVAL_TYPES.has(type)))) state.undoTimer.mode = 0;
      freeRecord(state, id);
      freed++;
    } else if (record.state === BuildingState.Rubble) {
      if (record.houseSize !== 0 && record.housePopulation !== 0) {
        state.fireHooks?.removePeople?.(state, record.housePopulation);
      }
      clearOwnedTiles(grids, id, record, ground, state.gridStart, null, null);
      freeRecord(state, id);
      freed++;
    } else if (record.state === BuildingState.DeletedByGame) {
      freeRecord(state, id);
      freed++;
    }
  }
  // Native BuildingUpdateLifecycle tail: the water revalidation after a pyramid part, the ditch images after a wall piece
  // and the full routing after a removal.
  if (floods) revalidateWaterImages(state);
  if (canals && grids.terrain) refreshIrrigationDitches(grids, context);
  if (routing && grids.citizenRouting) {
    buildCitizenRouting(state);
    buildNoncitizenRouting(state);
  }
  return freed;
}
