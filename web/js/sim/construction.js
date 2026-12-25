/**
 * Building placement for the web port: the terrain and occupancy checks of the native construction commit,
 * and the writes that publish a building on the city grids (ConstructionCommit, BuildingConstructionAddToMap
 * and MapPlaceSurfaceSquare in the C reconstruction).
 *
 * Grids are a plain object { images, buildingIds, footprints, edges, terrain } of typed arrays, each
 * MAP_SIDE x MAP_SIDE, indexed by y * MAP_SIDE + x. The per-type site requirements (farms, wells, quarries, docks,
 * towers, roadblocks) are in constructionRequirements.js and run from canPlace. Clear land is clearLandArea.
 * Walls are laid by wallPlacement.js (placeWallStrip). Road images on floodplain tiles come from buildingImages.js.
 * The gatehouse strip is gatehousePlacement.js (site test and picture); the venues and their plazas are venues.js.
 */
import { processConstruction } from "./finance.js";
import { pavedTileAllowed } from "./surfacePaint.js";
import { DRAW_TILE_FLAG, TERRAIN_KEPT_ON_CLEAR } from "./buildingTiles.js";
import { BuildingState } from "./cityState.js";
import { allocateBuildingRecord } from "./buildingAllocator.js";
import { captureUndoBuilding, finishConstruction, releaseUndoReservations } from "./undoArming.js";
import { buildCitizenRouting, buildNoncitizenRouting, buildWallRouting, refreshCitizenRoutingOfGrid } from "./routingGrids.js";
import { buildFloodDepth } from "./floodDepth.js";
import { recordPlacedBuilding } from "./buildingLinks.js";
import { refreshEmptyGround, refreshGardenImages, refreshMarshImages, refreshMeadowImages, refreshSurroundingEmpty, refreshWaterShoreImages, placeSurfaceSquare, surroundOf } from "./surfaceImages.js";
import { refreshFloodplainImages } from "./floodplainImages.js";
import { refreshPavedImages, refreshRubbleImages } from "./surfaceLoadPasses.js";
import { BuildingType, BuildMenuRow } from "./buildMenu.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { MAP_SIDE, gridIndex, mapTileOfGrid } from "../render/cityGeometry.js";
import { createFortLegion, fortGroundOffset, isFortKind } from "./fortLegion.js";
import { writeMausoleumPart } from "./mausoleumRecords.js";
import { writeSunTemplePart } from "./sunTempleRecords.js";
import { resetSunTempleSpots } from "./sunTempleWorkers.js";
import { resetMonumentSpots } from "./monumentStageWork.js";
import { writeRoyalTombPart } from "./royalTombRecords.js";
import { royalTombUpdateMap } from "./royalTombImages.js";
import { markPyramidCorners, refreshPyramidPartImages } from "./pyramidImages.js";
import { isRoyalTombType } from "./royalTombProgress.js";
import { refreshRoadImages, refreshRoadSquare } from "./roadImages.js";
import {
  floodLookup, updateWaterLiftImage, waterLiftImageBases, waterLiftOrientation, waterOrientationSize2, waterOrientationSize3,
} from "./waterLifts.js";
import { newMonumentPieceImage, waterBuildingUpdateMap } from "./rotatedBuildings.js";
import { groupRuntimeId } from "./buildingImages.js";
import { placeFarmGround } from "./farmOperations.js";
import { ensureTileChain } from "./tileChain.js";
import { surfaceBoundsOf } from "./surfaceBounds.js";
import { gridSizeReachesOutside } from "./mapGeometry.js";
import { buildingSize } from "./buildingSizes.js";
import { areaHasEntryPoint } from "./entryPoints.js";
import { gatehouseSiteFits, gatehouseSiteTiles, gatehouseUpdateMap, isGatehouseStripType } from "./gatehousePlacement.js";
import { allocateStorageRecord } from "./storage.js";
import { checkPlacement, SiteWarning, SITE_WARNING_IDS } from "./constructionRequirements.js";
import { cityHasTreasury } from "./cellHeat.js";
import { legionCount } from "./warehousemanDeliveries.js";
import { sweepOfState } from "./mapSweep.js";
import { postCityWarning } from "./cityWarnings.js";
import { constructionWarnings } from "./constructionWarnings.js";
import { enemyNearBuildingSite } from "./enemyNearSite.js";
import { spawnDisplacedWalker } from "./migration.js";
import {
  bridgeCountOccupants, bridgeMarkOrRemove, demolitionRect, dropUndo, isMonumentType, needsComplexConfirmation,
  clearComplexTempleStrip, pyramidEntryTile,
} from "./demolitionParts.js";
import { PERCENTAGE_SCALE_OK } from "./percentage.js";
import { buildVenue, isVenueType, venueEntryGuardSize, postVenueSchoolWarnings } from "./venues.js";
import { refreshChannelRegion, refreshWallRegion, updateChannelImages } from "./imageRefresh.js";
import { republishVenueTiles } from "./savedGameImages.js";
import { floodListsOf } from "./floodBuild.js";
import { FerryLink, linkFerryLanding } from "./ferry.js";
import { shorePattern } from "./ferryLanding.js";
import { WalkerDirection } from "./walkers.js";
import {
  isMonumentPlacementType, checkMonumentSite, monumentSiteGeometry, monumentFootprint, registerMonumentSite, monumentStockCovers,
  withdrawMonumentStone, oneObeliskAtATimeBlocks, LIBRARY_PART_WIDTHS,
} from "./monumentPlacement.js";
import { obeliskCreate } from "./obeliskWork.js";
import { MonumentWarning, existingMonumentWarning, missingGoodsWarning, refusedSiteWarnings } from "./monumentCommit.js";
import { monumentRegister } from "./monumentSlots.js";
import { monumentAccessPosition } from "./buildingAccess.js";
import {
  TempleSite, isTempleComplexType, isTempleUpgradeType, loadTempleComplexLibrary, templeComplexCanPlace, templeComplexCreate,
  templeComplexSiteTiles, templeUpgradeAdd, templeUpgradeWarning,
} from "./templeComplexPlacement.js";
import {
  SPHINX_PART_COUNT, SPHINX_PART_SIDE, sphinxFootprint, sphinxGroupLookup, sphinxPartImages, sphinxRegister,
  sphinxSiteCheck, writeSphinxRecords,
} from "./sphinxPlacement.js";
import { loadSphinxStageLibraries, sphinxResetWorkSpots } from "./sphinxWork.js";
import { SEEDED_MONUMENT_PART_COUNT, writeSeededMonumentPart } from "./seededMonumentRecords.js";
import { abuSimbelUpdateMap, caesareumUpdateMap, libraryUpdateMap, lighthouseUpdateMap, mausoleumUpdateMap, sunTempleUpdateMap } from "./monumentImages.js";
import {
  pyramidSpecOf, pyramidPreviewIsAllowed, registerPyramidSite, pyramidPartPlan, pyramidBlockTotal,
} from "./pyramidPlacement.js";

/** Part map updates of the monument constructors by building type (native *UpdateMap and MonumentUpdateImageParts). */
const MONUMENT_PART_UPDATES = Object.freeze({
  [BuildingType.SunTemple]: sunTempleUpdateMap,
  [BuildingType.Mausoleum]: mausoleumUpdateMap,
  [BuildingType.AlexandriaLibrary]: libraryUpdateMap,
  [BuildingType.Caesareum]: caesareumUpdateMap,
  [BuildingType.Lighthouse]: lighthouseUpdateMap,
  [BuildingType.AbuSimbel]: abuSimbelUpdateMap,
});
/**
 * Monuments of the table above whose constructor draws the whole map again after its parts: native LighthouseConstructLive
 * and the Abu Simbel placement end with MapRefreshAllTiles, as the royal tombs do. Every other constructor leaves the rest
 * of the map alone, so a new site keeps the ground between its corner tiles.
 */
const FULL_REFRESH_MONUMENTS = new Set([BuildingType.Lighthouse, BuildingType.AbuSimbel]);
export { buildingSize };

/** Tiles kept clear at each map edge; native MapEmptyRectangleFits and MapGridSizeReachesOutside use 3. */
export const MAP_MARGIN = 3;
/** Side of the parade ground that comes with a fort. */
const FORT_GROUND_SIZE = 4;

/** Work spot group of the monument types whose spots restart at placement (native Library, Caesareum, Lighthouse and AbuSimbel ResetWorkSpots). */
const SPOT_GROUPS = Object.freeze({
  [BuildingType.AlexandriaLibrary]: "library", [BuildingType.Caesareum]: "caesareum",
  [BuildingType.Lighthouse]: "lighthouse", [BuildingType.AbuSimbel]: "abuSimbel",
  [BuildingType.SmallRoyalTomb]: "royalTombBindings", [BuildingType.MediumRoyalTomb]: "royalTombBindings",
  [BuildingType.LargeRoyalTomb]: "royalTombBindings", [BuildingType.GrandRoyalTomb]: "royalTombBindings",
});

/**
 * Spot group a placed monument type restarts.
 * @param {number} type BuildingType value
 * @returns {string | undefined} the monument registry group name, or undefined
 */
function spotGroupOf(type) {
  return SPOT_GROUPS[type];
}

/** Record run each monument commit asks the allocator for (native ConstructionCommit switch); other types take one. */
const CONTIGUOUS_RUN = Object.freeze({
  [BuildingType.Pyramid]: 144, [BuildingType.SunTemple]: 100, [BuildingType.AbuSimbel]: 16,
  [BuildingType.AlexandriaLibrary]: 25, [BuildingType.Caesareum]: 9, [BuildingType.SmallRoyalTomb]: 167,
  [BuildingType.MediumRoyalTomb]: 158, [BuildingType.LargeRoyalTomb]: 437, [BuildingType.GrandRoyalTomb]: 513,
  [BuildingType.Lighthouse]: 2, [BuildingType.Mausoleum]: 116,
});

/** Types whose first record is not captured in the undo list (native skipInitialization: the monuments with a run). */
const UNDO_SKIP_TYPES = new Set([
  BuildingType.SunTemple, BuildingType.AbuSimbel, BuildingType.AlexandriaLibrary, BuildingType.Caesareum,
  BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb,
  BuildingType.Lighthouse, BuildingType.Mausoleum,
]);

/** Footprint byte bits kept when a tile is republished (the native keeps the top three bits). */
export const FOOTPRINT_KEPT_BITS = 224;

/** Edge flag on the corner tile from which a building's image is drawn (native edge flag 64, buildingTiles.js). */
export { DRAW_TILE_FLAG };

/** Warning ids of the venue commit (game/ui/WarningIds.h): one building of the type, protected ground, venue over a crossing. */
const WARNING_ONLY_ONE_BUILDING_TYPE = 4;
const WARNING_MUST_BUILD_ON_CLEARED_LAND = 2;
const WARNING_PALACE_CONVERTS_GOLD = 60;
/** Number of legions that closes the fort tools. */
const MAX_LEGIONS = 6;
const WARNING_TAXES_WITHOUT_PALACE = 89;
export const WARNING_BREEDING_GROUNDS_PROTECTED = 61;
const WARNING_VENUE_OVER_INTERSECTION = 77;
const WARNING_FESTIVAL_SQUARE_OVER_INTERSECTION = 215;
/** Terrain bit of a gatehouse tile and the wall region radius around a new tower (native ConstructionTowerWallRadius). */
const TERRAIN_GATEHOUSE_FLAG = 32768;
const TOWER_WALL_RADIUS = 10;
/** Terrain bits kept when a building is placed (native TerrainMaskKeptOnClear). */
export const TERRAIN_KEPT_ON_BUILD = 50671232;

/** Terrain flag bit that marks a tile as holding a building (native TerrainFlagBuilding). */
export const TERRAIN_BUILDING = 8;

/** Terrain flag bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;

/** Terrain flag bit of a submerged road tile (native TerrainFlagSubmergedRoad). */

/** Terrain flag bit of a canal tile (native TerrainFlagCanal). */
const TERRAIN_CANAL = 256;

/** Terrain flag bit of a water tile (native TerrainFlagWater); bridges on it are laid by waterBridges.js, so roads and clear land leave it alone. */
const TERRAIN_WATER = 4;

/** Terrain flag bit of a rock tile (native TerrainFlagRock); clear land leaves these alone. */
const TERRAIN_ROCK = 2;

/** Terrain flag bit of an elevation tile (native TerrainFlagElevation); clear land leaves these alone. */
const TERRAIN_ELEVATION = 512;

/** Terrain flag bit of a marshland tile (native TerrainFlagMarshland); clear land leaves these alone. */
const TERRAIN_MARSHLAND = 262144;

/** Terrain flag bit of a dune tile (native TerrainFlagDune); clear land leaves these alone. */
const TERRAIN_DUNE = 33554432;

/** Terrain flag bit of a monument floor (native TerrainFlagMonumentFloor); demolished as a building. */
const TERRAIN_MONUMENT_FLOOR = 1073741824;

/** Terrain bits that clear land does not remove: groundwater, meadow, well access, floodplain, irrigation, monument site. */
export const TERRAIN_NOT_CLEAR_BITS = 128 | 2048 | 8192 | 65536 | 16777216 | 268435456;

/** Terrain bits kept when clear land removes a tile's content (native TerrainMaskKeptOnClear, buildingTiles.js). */
export { TERRAIN_KEPT_ON_CLEAR };

/** Footprint byte bits kept when a cleared tile is republished (native propertyFlags bits 4 to 6). */
const FOOTPRINT_KEPT_ON_CLEAR = 112;
/** Footprint byte bits kept on a tile the clear land preview clears (native mask of the preview, with the plaza bit). */
const FOOTPRINT_KEPT_ON_CLEAR_PREVIEW = 240;

/** Footprint byte bits kept when a demolished building's tiles are cleared (the top three bits). */
const FOOTPRINT_KEPT_ON_DEMOLISH = 224;

/** Building types that clear land never demolishes (native PreservedKind). */
const PRESERVED_DEMOLITION_TYPES = new Set([
  BuildingType.BurningRuin, BuildingType.NativeHut, BuildingType.NativeMeeting, BuildingType.NativeCrops,
  BuildingType.MortuaryTemple, BuildingType.Causeway, BuildingType.ValleyTemple, BuildingType.PyramidEntryTile,
]);

/**
 * Terrain bits that block an ordinary building (native MapEmptyRectangleFits with mask all bits). The
 * floodplain bit is included; the per-type allowance is BUILDING_ON_FLOODPLAIN, applied by canPlace.
 */
export const BUILDING_BLOCKING_TERRAIN = 4278179711;

/**
 * Tells whether a building type is one of the tower tools.
 * @param {number} type building type
 * @returns {boolean} true for the mud, brick and stone tower
 */
function isTowerType(type) {
  return type === BuildingType.MudTower || type === BuildingType.BrickTower || type === BuildingType.Tower;
}

/** Blocking terrain of the tower tools, which stand on walls (native commit terrain mask of MudTower, BrickTower and Tower). */
const TOWER_BLOCKING_TERRAIN = 4282367999;
/** Terrain the ordinary gatehouses and the triumphal arch test: every bit but the road (native commit terrain mask). */
const GATE_BLOCKING_TERRAIN = 4294967231;
/** Site bit that every footprint test looks at whatever its mask (native TerrainFlagMonumentSite). */
const TERRAIN_SITE_BIT = 268435456;
/** Tools that stand across a road. */
const ROAD_SPANNING_TYPES = new Set([BuildingType.MudGatehouse, BuildingType.BrickGatehouse, BuildingType.MudGatehouseUp,
  BuildingType.BrickGatehouseUp, BuildingType.TriumphalArch]);
/**
 * Building kinds whose record the commit makes and charges without touching the map: the native map update of a new
 * building (BuildingConstructionAddToMap) has no case for them, so their tiles keep the wall or the road they stand on.
 */
const RECORD_ONLY_TYPES = new Set([...ROAD_SPANNING_TYPES, BuildingType.MudTower, BuildingType.BrickTower,
  BuildingType.TaxCollectorUp, BuildingType.Oracle]);

/**
 * Terrain bits that refuse a tool's footprint (the terrainMask cases of native ConstructionCommit).
 * @param {number} type building type
 * @returns {number} the mask
 */
function blockingTerrainOf(type) {
  if (isTowerType(type)) return TOWER_BLOCKING_TERRAIN;
  if (type === BuildingType.Roadblock) return TERRAIN_BUILDING;
  return ROAD_SPANNING_TYPES.has(type) ? GATE_BLOCKING_TERRAIN : BUILDING_BLOCKING_TERRAIN;
}

/** Floodplain terrain bit (TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;

/** Building types that own a storage record when created (ConstructionLoad: bazaar, granary and storage yard). */
const STORAGE_OWNERS = new Set([BuildingType.Bazaar, BuildingType.BazaarUp, BuildingType.Granary, BuildingType.GranaryUp, BuildingType.StorageYard,
  BuildingType.StorageYardUp]);
/** The yard and its eight bays in the native order: column and row from the yard tile, three by three tiles in all. */
const YARD_SIDE = 3;
const YARD_CELLS = Object.freeze([[0, 0], [1, 0], [2, 0], [0, 1], [1, 1], [2, 1], [0, 2], [1, 2], [2, 2]]);
/** Image group of an empty storage bay (native ImageGroupStorageYardSpace). */
const GROUP_YARD_SPACE = 352;
/** Image group of the pyramid entry tile (native ImageGroupPyramidEntryTile in ConstructionLoad). */
const GROUP_PYRAMID_ENTRY = 497;
/**
 * Tools whose site stays on the pointer tile in every view: the native commit skips the turn of the footprint for the two
 * stone gatehouses, and it finishes the venues and the painted tools before the turn.
 */
const UNTURNED_TYPES = new Set([BuildingType.Gatehouse, BuildingType.GatehouseUp, BuildingType.Booth, BuildingType.Bandstand,
  BuildingType.Pavilion, BuildingType.FestivalSquare, BuildingType.ClearLand, BuildingType.Road, BuildingType.MudWall,
  BuildingType.BrickWall, BuildingType.Wall, BuildingType.Plaza, BuildingType.Gardens, BuildingType.SmallBridge,
  BuildingType.LargeBridge, BuildingType.IrrigationDitch, BuildingType.HouseCrudeHut]);

/**
 * Side of the footprint the commit tests for a tool (native definitions size; a storage yard tests its nine tiles).
 * @param {number} type building type
 * @returns {number} side in tiles
 */
function siteSide(type) {
  return type === BuildingType.StorageYard ? YARD_SIDE : buildingSize(type);
}

/**
 * Top-left tile of the footprint of a tool whose pointer is on a tile: in a turned view the pointer holds another corner
 * (native ConstructionCommit, the orientation cases before the site checks). The shift is one minus the size of the size
 * table, so a tool with size 0 (the larger royal tombs, the oracle and the altar) moves one tile the other way.
 * @param {number} type building type
 * @param {{x: number, y: number}} tile tile under the pointer
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @returns {{x: number, y: number}} the top-left tile
 */
export function footprintCornerOf(type, tile, viewTurn) {
  if (UNTURNED_TYPES.has(type)) return tile;
  const step = siteSide(type === BuildMenuRow.WaterLiftTool ? BuildingType.WaterLift : type) - 1;
  return {
    x: viewTurn === 1 || viewTurn === 2 ? tile.x - step : tile.x,
    y: viewTurn === 2 || viewTurn === 3 ? tile.y - step : tile.y,
  };
}

/** Tools and building types that may stand on the floodplain (BuildingTypeAllowedOnFloodplain in TypeQueries.c). */
export const BUILDING_ON_FLOODPLAIN = new Set([
  BuildingType.IrrigationDitch, BuildingType.WaterLift, BuildingType.BarleyFarm, BuildingType.FlaxFarm,
  BuildingType.GrainFarm, BuildingType.LettuceFarm, BuildingType.PomegranatesFarm, BuildingType.ChickpeasFarm,
  BuildingType.FigFarm, BuildingType.HennaFarm,
]);

/** Warning ids of the commit opening (WarningIds.h): out of credit and too close to enemy troops. */
export const WARNING_OUT_OF_CREDIT = 3;
const WARNING_TOO_CLOSE_ENEMY = 50;
/** Native WarningNoValidSpotFerryLanding: the commit of a landing whose preview found no route. */
const WARNING_NO_VALID_SPOT_FERRY_LANDING = 68;
/** Treasury at or below which the city refuses construction (native WarningOutCredit, -5000). */
export const CREDIT_LIMIT = -5000;

/** Reasons returned by canPlace and placeBuilding when a placement is refused. */
export const PlacementReason = Object.freeze({
  unsupported: "unsupported",
  outsideMap: "outside-map",
  terrain: "terrain",
  occupied: "occupied",
  outOfCredit: "out-of-credit",
  noFreeRecord: "no-free-record",
  requirement: "requirement",
  oneObelisk: "one-obelisk",
  onlySphinx: "only-one",
  stone: "stone",
  protectedArea: "protected-area",
  clearedLand: "must-build-on-cleared-land",
});
/** Refusals of the land itself, which post the site warning of the building. */
const SITE_REFUSALS = new Set([PlacementReason.terrain, PlacementReason.occupied, PlacementReason.outsideMap]);


/**
 * Returns the map tiles a building of this type covers when placed at (x, y), in row-major order, starting
 * from the placement tile; the drawn corner is the tile at row size-1, column 0.
 * @param {number} type BuildingType value
 * @param {number} x placement column
 * @param {number} y placement row
 * @returns {Array<{x: number, y: number}>} covered tiles, empty for types without a square footprint
 */
export function constructionTiles(type, x, y) {
  if (type === BuildingType.Sphinx) return sphinxFootprint(x, y).flatMap((part) => part.tiles);
  const size = buildingSize(type);
  const tiles = [];
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) tiles.push({ x: x + col, y: y + row });
  }
  return tiles;
}

/** Waterside buildings on a 3x3 shore footprint (native MapWaterDetermineOrientationSize3 callers). */
const WATER_SIZE3_TYPES = new Set([BuildingType.Shipwright, BuildingType.Dock, BuildingType.DockUp, BuildingType.WarshipWharf]);
/** Waterside buildings whose placement is the water search (the 3x3 kinds, the wharves and the water lift). */
const WATER_SEARCH_TYPES = new Set([...WATER_SIZE3_TYPES, BuildingType.FishingWharf, BuildingType.TransportWharf,
  BuildingType.WaterLift]);
/** Buildings whose record and footprint follow their water search (the waterside kinds and the ferry landing). */
const WATER_RECORD_TYPES = new Set([...WATER_SEARCH_TYPES, BuildingType.FerryLanding]);

/**
 * Runs the water search of a waterside building with its footprint's top-left tile at (x, y): the 3x3 search for the
 * shipwright, docks and warship wharf, the 2x2 search for the wharves, and the 2x2 search with flood water allowed for
 * the water lift (native MapWaterDetermineOrientationSize3 and MapWaterDetermineOrientationSize2).
 * @param {Object} grids grid object with terrain and the view orientation
 * @param {Object | null} state city state with gridStart, the map size and the flood lists
 * @param {number} type BuildingType value
 * @param {number} x grid column of the top-left tile
 * @param {number} y grid row of the top-left tile
 * @returns {{cost: number, raw: number, adjusted: number}} the search result (cost 999 when nothing fits)
 */
export function waterPlacementSearch(grids, state, type, x, y) {
  const at = mapTileOfGrid(x, y, state?.gridStart ?? 0);
  const bounds = { x: at.x, y: at.y, width: state?.mapWidth ?? MAP_SIDE, height: state?.mapHeight ?? MAP_SIDE };
  const view = grids.orientation ?? 0;
  if (WATER_SIZE3_TYPES.has(type)) return waterOrientationSize3(grids.terrain, gridIndex(x, y), bounds, floodLookup(state), view);
  return waterOrientationSize2(grids.terrain, gridIndex(x, y), bounds, floodLookup(state), view, type === BuildingType.WaterLift);
}

/**
 * Checks that a square footprint of the given side lies inside the buildable map and clear of the
 * terrain and buildings that block construction.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} size footprint side in tiles
 * @param {number} x placement column
 * @param {number} y placement row
 * @param {{allowFloodplain?: boolean, state?: Object | null}} [options] allowFloodplain lets the floodplain bit pass
 *   (BuildingTypeAllowedOnFloodplain); state supplies the flood lists whose water tiles block
 * @returns {{ok: boolean, reason: string | null}} the result and the refusal reason
 */
function checkFootprint(grids, size, x, y, options = {}) {
  const { allowFloodplain = false, state = null, mask = BUILDING_BLOCKING_TERRAIN } = options;
  const inactive = state ? inactiveFloodTiles(state) : null;
  const walkers = state ? ensureTileChain(state)?.gridHeads ?? null : null;
  let seenFlood = false;
  let seenDry = false;
  const bounds = surfaceBoundsOf(grids);
  const left = x - (bounds.whole ? 0 : bounds.left);
  const top = y - (bounds.whole ? 0 : bounds.top);
  const width = bounds.whole ? MAP_SIDE : bounds.width;
  const height = bounds.whole ? MAP_SIDE : bounds.height;
  if (left < MAP_MARGIN || top < MAP_MARGIN || left + size - 1 >= width - MAP_MARGIN || top + size - 1 >= height - MAP_MARGIN) {
    return { ok: false, reason: PlacementReason.outsideMap };
  }
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = gridIndex(x + col, y + row);
      if (bounds.geometry && gridSizeReachesOutside(bounds.geometry, x + col, y + row, MAP_MARGIN)) {
        return { ok: false, reason: PlacementReason.outsideMap };
      }
      // MapEmptyRectangleFits: a water tile of the flood lists blocks, and the footprint is all floodplain or all dry.
      if (inactive?.has(index)) return { ok: false, reason: PlacementReason.terrain };
      if ((grids.terrain[index] & TERRAIN_FLOODPLAIN) !== 0) {
        if (seenDry) return { ok: false, reason: PlacementReason.terrain };
        seenFlood = true;
      } else {
        if (seenFlood) return { ok: false, reason: PlacementReason.terrain };
        seenDry = true;
      }
      const wanted = (mask | TERRAIN_FLOODPLAIN | TERRAIN_SITE_BIT) & BUILDING_BLOCKING_TERRAIN;
      const blocking = allowFloodplain ? wanted & ~TERRAIN_FLOODPLAIN : wanted;
      if ((grids.terrain[index] & blocking) !== 0 || (walkers?.[index] ?? 0) !== 0) return { ok: false, reason: PlacementReason.terrain };
      if (grids.buildingIds[index] !== 0) return { ok: false, reason: PlacementReason.occupied };
    }
  }
  return { ok: true, reason: null };
}

/**
 * Decides whether a gatehouse strip can be placed (native ConstructionCommit: the entry point guard over the footprint of
 * the tool, then GatehouseSiteFits with the build rotation).
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object | null} state city state with the scenario entry points and the build rotation
 * @param {number} type BuildingType of the gate tool
 * @param {number} x placement column
 * @param {number} y placement row
 * @returns {{ok: boolean, reason: string | null, warning: null}} the result and the refusal reason
 */
function gatehouseCanPlace(grids, state, type, x, y) {
  const size = buildingSize(type);
  const tile = mapTileOfGrid(x, y, state?.gridStart ?? 0);
  if (areaHasEntryPoint(state?.scenarioEntries, tile.x, tile.y, tile.x + size - 1, tile.y + size - 1)) {
    return { ok: false, reason: PlacementReason.protectedArea, warning: null };
  }
  if (!gatehouseSiteFits(grids, state, x, y, state?.buildRotation ?? 0)) {
    return { ok: false, reason: PlacementReason.clearedLand, warning: null };
  }
  return { ok: true, reason: null, warning: null };
}

/**
 * Decides whether a building of the given type can be placed with its placement tile at (x, y), following
 * the native commit: the footprint must be inside the margin, free of buildings and free of blocking terrain,
 * then the type's site requirements (constructionRequirements.js) must hold.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} type BuildingType value
 * @param {number} x placement column
 * @param {number} y placement row
 * @param {Object | null} [state] city state for the dock limit; null skips that limit
 * @param {Object | null} [models] building models by BuildingType
 * @returns {{ok: boolean, reason: string | null, warning: string | null}} ok when placeable; reason names the
 *   first failed check, and warning carries the requirement warning key when reason is requirement
 */
export function canPlace(grids, type, x, y, state = null, models = null) {
  // Native ConstructionCommit turns the water lift tool into the water lift before its checks.
  if (type === BuildMenuRow.WaterLiftTool) type = BuildingType.WaterLift;
  if (WATER_SEARCH_TYPES.has(type)) {
    // Native ConstructionPreview and ConstructionCommit test the waterside buildings by their water search alone.
    const water = waterPlacementSearch(grids, state, type, x, y);
    const requirement = checkPlacement(grids, state, type, x, y, models, 0, water.cost);
    if (!requirement.ok) return { ok: false, reason: PlacementReason.requirement, warning: requirement.warning };
    return { ok: true, reason: null, warning: null };
  }
  if (type === BuildingType.Sphinx) {
    const site = sphinxSiteCheck((sx, sy) => checkFootprint(grids, SPHINX_PART_SIDE, sx, sy), state, x, y);
    if (site.onlyOne) return { ok: false, reason: PlacementReason.onlySphinx, warning: null };
    return { ok: site.ok, reason: site.reason, warning: null };
  }
  if (isMonumentPlacementType(type)) {
    const site = checkMonumentSite(grids, type, x, y, state?.cityOrientation ?? 0, monumentSiteGeometry(state));
    if (!site.ok) return { ok: false, reason: site.reason, warning: null };
    return { ok: true, reason: null, warning: null };
  }
  if (type === BuildingType.Pyramid) {
    const spec = pyramidSpecOf(state);
    if (!spec) return { ok: false, reason: PlacementReason.unsupported, warning: null };
    const preview = pyramidPreviewIsAllowed(grids, x, y, spec);
    if (!preview.ok) {
      return { ok: false, reason: preview.outside ? PlacementReason.outsideMap : PlacementReason.terrain, warning: null, failure: preview.failureFlags };
    }
    return { ok: true, reason: null, warning: null };
  }
  if (isVenueType(type) && state) {
    // Native EntertainmentBuild* in preview mode: the site and the slots are checked, nothing is placed.
    const at = mapTileOfGrid(x, y, state.gridStart);
    return buildVenue(state, venueImageContext(state), type, at.x, at.y, true) !== 0
      ? { ok: true, reason: null, warning: null } : { ok: false, reason: PlacementReason.requirement, warning: null };
  }
  if (type === BuildingType.Plaza) {
    // A plaza paints road tiles (surfacePaint.js), so the road is what it needs instead of what blocks it.
    const inside = x >= 0 && y >= 0 && x < MAP_SIDE && y < MAP_SIDE;
    if (inside && pavedTileAllowed(grids, gridIndex(x, y))) return { ok: true, reason: null, warning: null };
    return { ok: false, reason: PlacementReason.terrain, warning: null };
  }
  const size = siteSide(type);
  if (size === 0) return { ok: false, reason: PlacementReason.unsupported, warning: null };
  if (isGatehouseStripType(type)) return gatehouseCanPlace(grids, state, type, x, y);
  // Native ConstructionPreview and ConstructionCommit test a landing by its 2x2 water search, not the land footprint.
  const ferry = type === BuildingType.FerryLanding;
  if (!ferry) {
    const footprint = checkFootprint(grids, size, x, y, { allowFloodplain: BUILDING_ON_FLOODPLAIN.has(type), state, mask: blockingTerrainOf(type) });
    if (!footprint.ok) return { ok: false, reason: footprint.reason, warning: null };
  }
  const requirement = checkPlacement(grids, state, type, x, y, models, 0, ferry ? waterPlacementSearch(grids, state, type, x, y).cost : 0);
  if (!requirement.ok) return { ok: false, reason: PlacementReason.requirement, warning: requirement.warning };
  if (isFortKind(type)) {
    // Native ConstructionCommit fort checks: the parade ground needs a clear square, and the army has six legions at most.
    const offset = fortGroundOffset();
    const ground = checkFootprint(grids, FORT_GROUND_SIZE, x + offset.dx, y + offset.dy, { state });
    if (!ground.ok) return { ok: false, reason: ground.reason, warning: null };
    if (state && legionCount(state) >= MAX_LEGIONS) return { ok: false, reason: PlacementReason.requirement, warning: SiteWarning.fullForts };
  }
  return { ok: true, reason: null, warning: null };
}

/** Work phase a new pyramid part starts in, and its preparation mask with one bit per corner (native InitPyramidPart). */
const NEW_PYRAMID_PART_PHASE = 2;
const PREP_ALL_CORNERS = 15;
/** Footprint side of a pyramid part (native PyramidCreateParts). */
const PYRAMID_PART_SIZE = 2;

/**
 * Work fields of a new pyramid part (native InitPyramidPart): the size variant, the starting phase with every corner
 * still to prepare, the layer target of its layout, and cleared work, ramp and worker fields.
 * @param {Object} record building record of the part
 * @param {number} variant size variant of the pyramid
 * @param {number} layers layer target of the part
 * @returns {void}
 */
function initPyramidPart(record, variant, layers) {
  Object.assign(record, {
    pyramidSizeVariant: variant, pyramidWorkPhase: NEW_PYRAMID_PART_PHASE, pyramidWorkColumn: 0, pyramidWorkerId: 0,
    pyramidWorkRow: 0, pyramidTargetLayers: layers, pyramidRamp1Height: 0, pyramidRamp2Height: 0,
    pyramidPrepMask: PREP_ALL_CORNERS, pyramidWorkerXA: 0, pyramidWorkerYA: 0, pyramidWorkerXB: 0, pyramidWorkerYB: 0,
    pyramidWorkerImage: 0,
  });
}

/**
 * Makes the parts of a new pyramid after its root record (native PyramidCreateParts): the root takes its work fields
 * and the stone total (native monumentRemainingBlocks); every further part is allocated in the record after the
 * previous one, joins the undo list and the part chain and takes its work fields. The run of free records was found
 * by the allocation of the root, so every part gets its record.
 * @param {Object} state city state with buildings, gridStart and currentCity
 * @param {Object} grids city grids of the allocator (terrain and random)
 * @param {number} rootId record id of the root part
 * @param {{style: number, size: number}} spec placement spec
 * @param {{parts: Array<{x: number, y: number, layers: number}>}} plan part plan, root first
 * @returns {{partIds: number[], entryId: number}} record ids of the parts, root first; the entry tile is made later
 */
function createPyramidParts(state, grids, rootId, spec, plan) {
  const root = state.buildings[rootId];
  root.prevPartBuildingId = 0;
  initPyramidPart(root, spec.size, plan.parts[0].layers);
  root.monumentRemainingBlocks = pyramidBlockTotal(spec.style, spec.size);
  root.subtype = 0;
  root.size = PYRAMID_PART_SIZE;
  const partIds = [rootId];
  let previous = rootId;
  for (let part = 1; part < plan.parts.length; part++) {
    const tile = mapTileOfGrid(plan.parts[part].x, plan.parts[part].y, state.gridStart);
    const id = allocateBuildingRecord(state, state.currentCity, BuildingType.Pyramid, tile.x, tile.y, 0, previous + 1, null, grids);
    // The record after a part is free: the root asked the allocator for the whole run.
    if (id <= 0) break;
    captureUndoBuilding(state, id);
    const record = state.buildings[id];
    record.prevPartBuildingId = previous;
    state.buildings[previous].nextPartBuildingId = id;
    record.nextPartBuildingId = 0;
    record.subtype = part;
    record.size = PYRAMID_PART_SIZE;
    initPyramidPart(record, spec.size, plan.parts[part].layers);
    partIds.push(id);
    previous = id;
  }
  return { partIds, entryId: 0 };
}

/**
 * Writes the part fields of one record of a new monument of several records, as its native constructor does before the
 * record joins the undo list: the fields of its kind, the monument slot (Abu Simbel keeps none, native
 * InitMonumentFields) and, for Abu Simbel and the library, the tile its workers walk to (native FinishPart).
 * @param {Object} state city state with buildings, gridStart and currentCity
 * @param {number} type BuildingType of the monument
 * @param {number} id record id of the part
 * @param {number} index part index, 0 for the root
 * @param {{size: number, tiles: Array<{x: number, y: number}>}} part part footprint from monumentFootprint
 * @param {number} slot monument slot of the registry
 * @param {{x: number, y: number}} origin map tile of the placement anchor
 * @returns {void}
 */
function writeMonumentPart(state, type, id, index, part, slot, origin) {
  const player = state.currentCity;
  if (type === BuildingType.Mausoleum) writeMausoleumPart(state, id, index, part, player, state.cityOrientation ?? 0, origin);
  else if (type === BuildingType.SunTemple) writeSunTemplePart(state, id, index, part, player);
  else if (isRoyalTombType(type)) writeRoyalTombPart(state, type, id, index, part, player);
  else writeSeededMonumentPart(state, type, id, index, part, player);
  state.buildings[id].sunTempleVariant = type === BuildingType.AbuSimbel ? 0 : slot;
  if (type === BuildingType.AbuSimbel || type === BuildingType.AlexandriaLibrary) {
    const access = monumentAccessPosition(state, id);
    if (access) Object.assign(state.buildings[id], { roadAccessX: access.x, roadAccessY: access.y });
  }
}

/**
 * Makes the part records of a new monument of several records after its root (native SunTempleConstructLive,
 * MausoleumPlace, the royal tomb ConstructParts, PlaceParts and LighthouseConstructLive): the root takes its part fields
 * and joins the undo list; every further part is allocated in the record after the previous one at its own tile, joins
 * the part chain, takes its part fields and joins the undo list. The run of free records was found by the allocation of
 * the root, so every part gets its record.
 * @param {Object} state city state with buildings, gridStart and currentCity
 * @param {Object} grids city grids of the allocator (terrain and random)
 * @param {number} rootId record id of the root part
 * @param {number} type BuildingType of the monument; every part is a record of this type
 * @param {Array<{size: number, tiles: Array<{x: number, y: number}>}>} parts part footprints from monumentFootprint, root first
 * @param {number} slot monument slot of the registry
 * @param {{x: number, y: number}} origin map tile of the placement anchor
 * @returns {{partIds: number[], entryId: number}} record ids of the parts, root first
 */
function createMonumentParts(state, grids, rootId, type, parts, slot, origin) {
  state.buildings[rootId].prevPartBuildingId = 0;
  writeMonumentPart(state, type, rootId, 0, parts[0], slot, origin);
  captureUndoBuilding(state, rootId);
  const partIds = [rootId];
  let previous = rootId;
  for (let index = 1; index < parts.length; index++) {
    const corner = parts[index].tiles[0];
    const tile = mapTileOfGrid(corner.x, corner.y, state.gridStart);
    const id = allocateBuildingRecord(state, state.currentCity, type, tile.x, tile.y, 0, previous + 1, null, grids);
    // The record after a part is free: the root asked the allocator for the whole run.
    if (id <= 0) break;
    const record = state.buildings[id];
    record.prevPartBuildingId = previous;
    state.buildings[previous].nextPartBuildingId = id;
    record.nextPartBuildingId = 0;
    writeMonumentPart(state, type, id, index, parts[index], slot, origin);
    captureUndoBuilding(state, id);
    partIds.push(id);
    previous = id;
  }
  return { partIds, entryId: 0 };
}

/**
 * Makes the entry tile of a new pyramid (native PyramidCreateEntryTile): a record of its own is allocated at the entry
 * tile and joins the undo list, the tile is published as a building on a road with the entry picture, and the record
 * keeps the root in its subtype. A full record table leaves record 0, as the native does.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, orientation }
 * @param {Object} state city state with buildings, gridStart and currentCity
 * @param {number} rootId record id of the root part
 * @param {{x: number, y: number}} entry entry tile of the part plan
 * @param {number} image picture of the entry tile
 * @param {Object | null} surround ground redraw of placeSurfaceSquare
 * @returns {number} record id of the entry tile
 */
function createPyramidEntry(grids, state, rootId, entry, image, surround) {
  const tile = mapTileOfGrid(entry.x, entry.y, state.gridStart);
  const id = allocateBuildingRecord(state, state.currentCity, BuildingType.PyramidEntryTile, tile.x, tile.y, 0, 0, null, grids);
  captureUndoBuilding(state, id);
  placeSurfaceSquare(grids, entry.x, entry.y, 1, 1, image, TERRAIN_BUILDING | TERRAIN_ROAD, grids.orientation ?? 0, id, surround);
  if (state.buildings[id]) state.buildings[id].subtype = rootId;
  return id;
}

/**
 * Places the sphinx (native ConstructionCommit allocate step and ConstructionPlaceSphinx with creating set): the root
 * record at the anchor and two more 6 and 12 columns on take a square of 6 tiles each, with the picture of their part for
 * the view orientation; the sphinx starts at stage 1 with its work spots reset, takes a monument slot and loads its stage
 * libraries. The first record is captured for undo as every non-monument-run building is.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, orientation }
 * @param {Object} state city state from createCityState (buildings, city, onEvent)
 * @param {number} x anchor column
 * @param {number} y anchor row
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{ok: boolean, reason: string | null, id: number, cost: number}} result; id is the root record
 */
function placeSphinx(grids, state, x, y, models) {
  const tile = mapTileOfGrid(x, y, state.gridStart);
  const ids = [];
  for (let part = 0; part < SPHINX_PART_COUNT; part++) {
    const id = allocateBuildingRecord(state, state.currentCity, BuildingType.Sphinx, tile.x + part * SPHINX_PART_SIDE, tile.y, 0, 0, null, grids);
    if (id <= 0) {
      for (const taken of ids) state.buildings[taken].state = BuildingState.Unused;
      return { ok: false, reason: PlacementReason.noFreeRecord, id: 0, cost: 0 };
    }
    // The second and third record are allocated in turn, so the first is Created when the next search runs.
    ids.push(id);
    captureUndoBuilding(state, id);
  }
  const cost = models?.[BuildingType.Sphinx]?.cost ?? 0;
  processConstruction(state, cost);
  state.city.sphinxStage = 1;
  const view = Math.trunc((grids.orientation ?? 0) / 2);
  writeSphinxRecords(state, ids, x, y, view, state.currentCity);
  sphinxResetWorkSpots(state);
  sphinxRegister(state, ids[0]);
  const context = state.spriteSlotContext ?? state.lifecycleContext ?? null;
  const images = context ? sphinxPartImages(view, sphinxGroupLookup(context)) : [0, 0, 0];
  const tiles = [];
  sphinxFootprint(x, y).forEach((part, partIndex) => {
    placeSurfaceSquare(grids, part.tiles[0].x, part.tiles[0].y, SPHINX_PART_SIDE, SPHINX_PART_SIDE, images[partIndex],
      TERRAIN_BUILDING, grids.orientation ?? 0, ids[partIndex], surroundOf(state, context));
    tiles.push(...part.tiles);
  });
  refreshCitizenRoutingOfGrid(state, Math.min(...tiles.map((t) => t.x)) - 1, Math.min(...tiles.map((t) => t.y)) - 1,
    Math.max(...tiles.map((t) => t.x)) + 1, Math.max(...tiles.map((t) => t.y)) + 1, 1);
  if (context) loadSphinxStageLibraries(context, 1);
  finishConstruction(state, cost);
  return { ok: true, reason: null, id: ids[0], cost };
}

/**
 * Places a temple complex (native ConstructionCommit allocate label, then BuildingConstructionAddToMap): the root record
 * is allocated at the pressed tile and captured for undo, the god's temple library is loaded into its slot, and the
 * complex creator writes the three parts and the decoration; the routing is rebuilt and the city is charged.
 * @param {Object} grids city grids
 * @param {Object} state city state
 * @param {number} type complex building type
 * @param {number} x placement column
 * @param {number} y placement row
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{ok: boolean, reason: string | null, id: number, cost: number}} result; id is the root record
 */
function placeTempleComplex(grids, state, type, x, y, models) {
  const tile = mapTileOfGrid(x, y, state.gridStart);
  const id = allocateBuildingRecord(state, state.currentCity, type, tile.x, tile.y, 0, 0, null, grids);
  if (id <= 0) return { ok: false, reason: PlacementReason.noFreeRecord, id: 0, cost: 0 };
  captureUndoBuilding(state, id);
  const context = state.spriteSlotContext ?? state.lifecycleContext ?? null;
  if (context) loadTempleComplexLibrary(context, type);
  templeComplexCreate(state, grids, context, id, tile.x, tile.y, type);
  const tiles = templeComplexSiteTiles(state.cityOrientation ?? 0, state.buildRotation ?? 0, x, y);
  refreshCitizenRoutingOfGrid(state, Math.min(...tiles.map((t) => t.x)) - 1, Math.min(...tiles.map((t) => t.y)) - 1,
    Math.max(...tiles.map((t) => t.x)) + 1, Math.max(...tiles.map((t) => t.y)) + 1, 1);
  const cost = models?.[type]?.cost ?? 0;
  processConstruction(state, cost);
  finishConstruction(state, cost);
  return { ok: true, reason: null, id, cost };
}

/**
 * Places an oracle or altar (native ConstructionCommit allocate label with a zero footprint): the commit warnings run,
 * a record of the upgrade type is allocated and captured for undo, the complex takes the upgrade and is redrawn, and
 * the city is charged.
 * @param {Object} grids city grids
 * @param {Object} state city state
 * @param {number} type TempleComplexAltar or TempleComplexOracle
 * @param {number} x placement column
 * @param {number} y placement row
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{ok: boolean, reason: string | null, id: number, cost: number}} result; id is the upgrade record
 */
function placeTempleUpgrade(grids, state, type, x, y, models) {
  const tile = mapTileOfGrid(x, y, state.gridStart);
  if (constructionWarnings(state, type, tile.x, tile.y, buildingSize(type)) !== PERCENTAGE_SCALE_OK) {
    return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
  }
  const id = allocateBuildingRecord(state, state.currentCity, type, tile.x, tile.y, 0, 0, null, grids);
  if (id <= 0) return { ok: false, reason: PlacementReason.noFreeRecord, id: 0, cost: 0 };
  captureUndoBuilding(state, id);
  templeUpgradeAdd(state, grids, state.spriteSlotContext ?? state.lifecycleContext ?? null, type);
  const cost = models?.[type]?.cost ?? 0;
  processConstruction(state, cost);
  finishConstruction(state, cost);
  return { ok: true, reason: null, id, cost };
}

/**
 * Image context of the venue builders (the UI keeps it in state.evolveContext.imageContext).
 * @param {Object} state city state
 * @returns {object | null} the game context with imageTags and runtimeImages
 */
function venueImageContext(state) {
  return state.evolveContext?.imageContext ?? state.spriteSlotContext ?? state.lifecycleContext ?? null;
}

/**
 * Places a building: checks the site, charges the treasury the model cost, takes the first free building
 * record and writes the building id, image, footprint, edges and terrain flag of every covered tile.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state from createCityState (buildings, city, onEvent)
 * @param {number} type BuildingType value
 * @param {number} x placement column
 * @param {number} y placement row
 * @param {{[type: number]: {cost?: number, image?: number}}} models building models by BuildingType
 * @param {{x: number, y: number}} [pressed] tile where the pointer went down, for the enemy and the protected ground tests
 *   and the mausoleum site; the placement tile by default
 * @param {{x: number, y: number}} [selected] tile under the pointer before the turn of the footprint (native selectedCell),
 *   for the enemy test and the sites of the other monuments and the temple upgrades; the placement tile by default
 * @returns {{ok: boolean, reason: string | null, id: number, cost: number}} result; id is the record index
 */
export function placeBuilding(grids, state, type, x, y, models, pressed = { x, y }, selected = { x, y }) {
  if (type === BuildMenuRow.WaterLiftTool) {
    type = BuildingType.WaterLift;
    // The commit charges the cost of the selected tool.
    if (models?.[BuildMenuRow.WaterLiftTool]) models = { ...models, [type]: models[BuildMenuRow.WaterLiftTool] };
  }
  // The existing-landing preview does not place a record: a landing on an occupied cell stays refused here.
  if (type === BuildingType.FerryLanding && grids.buildingIds[gridIndex(x, y)] !== 0) {
    return { ok: false, reason: PlacementReason.occupied, id: 0, cost: 0 };
  }
  // Native ConstructionCommit opening: out of credit, then an enemy near the site, before the site checks.
  const city = state.city;
  if (city.treasury <= CREDIT_LIMIT) {
    postCityWarning(state, WARNING_OUT_OF_CREDIT);
    return { ok: false, reason: PlacementReason.outOfCredit, id: 0, cost: 0 };
  }
  const site = mapTileOfGrid(x, y, state.gridStart);
  const press = mapTileOfGrid(pressed.x, pressed.y, state.gridStart);
  const last = mapTileOfGrid(selected.x, selected.y, state.gridStart);
  if (enemyNearBuildingSite(state, press.x, press.y, last.x, last.y)) {
    postCityWarning(state, WARNING_TOO_CLOSE_ENEMY);
    return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
  }
  // Native ConstructionCommit: an unfinished obelisk refuses the next one before the site is looked at.
  if (oneObeliskAtATimeBlocks(state, type)) {
    postCityWarning(state, MonumentWarning.oneObelisk);
    return { ok: false, reason: PlacementReason.oneObelisk, id: 0, cost: 0 };
  }
  // Native commit default path: no scenario entry point under the footprint from the pressed tile (the storage yard
  // tests three tiles); the venues guard their own plaza below.
  if (!isVenueType(type)) {
    const side = siteSide(type);
    if (areaHasEntryPoint(state.scenarioEntries, press.x, press.y, press.x + side - 1, press.y + side - 1)) {
      postCityWarning(state, WARNING_BREEDING_GROUNDS_PROTECTED);
      return { ok: false, reason: PlacementReason.protectedArea, id: 0, cost: 0 };
    }
  }
  // Native ConstructionCommit FerryLanding case: the landing needs the route the drawn preview accepted; without it the
  // "no valid spot" warning is posted unless the preview took a waiting landing under the cursor.
  if (type === BuildingType.FerryLanding && !state.ferryLandingOk) {
    if (!state.ferryLinkAccepted) postCityWarning(state, WARNING_NO_VALID_SPOT_FERRY_LANDING);
    return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
  }
  // Native ConstructionCommit upgrade branch: an oracle or altar has no footprint and is checked against the complex.
  if (isTempleUpgradeType(type)) {
    const warning = templeUpgradeWarning(state, grids, type, gridIndex(selected.x, selected.y));
    if (warning !== 0) {
      postCityWarning(state, warning);
      return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
    }
    return placeTempleUpgrade(grids, state, type, x, y, models);
  }
  // Native monument cases test the selected cell (the mausoleum the pressed one), not the turned placement tile.
  const siteTile = type === BuildingType.Mausoleum ? pressed : isMonumentPlacementType(type) ? selected : { x, y };
  // Native ConstructionCommit has no site test of its own for a venue: the venue case below refuses a second festival
  // square first, then its builder refuses the site, each with its own warning.
  let check = isVenueType(type) ? { ok: true, reason: null, warning: null } : canPlace(grids, type, siteTile.x, siteTile.y, state, models);
  // The commit tests the placement tile of the mausoleum too: a drag may end away from the pressed tile.
  if (check.ok && type === BuildingType.Mausoleum) check = checkFootprint(grids, buildingSize(type), x, y, { state });
  if (!check.ok) {
    // Native ConstructionCommit posts the warning of a refused site (the tool cases of the commit switch).
    if (check.warning) postCityWarning(state, SITE_WARNING_IDS[check.warning]);
    else if (check.reason === PlacementReason.onlySphinx) postCityWarning(state, MonumentWarning.onlyOneOfType);
    // Native Gatehouse case: a strip that does not fit (GatehouseSiteFits) posts the cleared land warning.
    else if (check.reason === PlacementReason.clearedLand) postCityWarning(state, WARNING_MUST_BUILD_ON_CLEARED_LAND);
    else if (SITE_REFUSALS.has(check.reason) && !isGatehouseStripType(type)) {
      for (const warning of refusedSiteWarnings(type, check.failure)) postCityWarning(state, warning);
    }
    return { ok: false, reason: check.reason, id: 0, cost: 0 };
  }
  // Native monument cases: an earlier monument of the type refuses the new one, then the goods it takes must be stored.
  const existing = existingMonumentWarning(state, type);
  if (existing !== 0) {
    postCityWarning(state, existing);
    return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
  }
  if (!monumentStockCovers(state, type)) {
    postCityWarning(state, missingGoodsWarning(type));
    return { ok: false, reason: PlacementReason.stone, id: 0, cost: 0 };
  }
  // Native ConstructionCommit complex branch: one complex per city, then the 13 by 7 site at the pressed tile.
  if (isTempleComplexType(type)) {
    if (city.templeComplexPlaced) {
      postCityWarning(state, WARNING_ONLY_ONE_BUILDING_TYPE);
      return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
    }
    const templeSite = templeComplexCanPlace(state, grids, site.x, site.y);
    if (templeSite === TempleSite.Blocked) {
      postCityWarning(state, WARNING_MUST_BUILD_ON_CLEARED_LAND);
      return { ok: false, reason: PlacementReason.terrain, id: 0, cost: 0 };
    }
    if (templeSite === TempleSite.Protected) {
      postCityWarning(state, WARNING_BREEDING_GROUNDS_PROTECTED);
      return { ok: false, reason: PlacementReason.protectedArea, id: 0, cost: 0 };
    }
  }
  // Native ConstructionCommit unique checks: the palaces of the Up types and the city palace, the mansions and the
  // academy stand once; a tax collector needs a palace; the first recruiter raises the recruiter total to one.
  const uniqueTaken = ((type === BuildingType.CityPalace || type === BuildingType.TownPalaceUp
    || type === BuildingType.VillagePalaceUp) && city.palacePlaced)
    || ((type === BuildingType.DynastyMansion || type === BuildingType.FamilyMansion
      || type === BuildingType.PersonalMansion) && city.mansionPlaced)
    || (type === BuildingType.Recruiter && ((state.totalBuildings?.[BuildingType.Recruiter] ?? 0) | 0) > 0)
    || (type === BuildingType.MilitaryAcademy && city.militaryAcademyPlaced);
  if (uniqueTaken) {
    postCityWarning(state, WARNING_ONLY_ONE_BUILDING_TYPE);
    return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
  }
  if (type === BuildingType.TaxCollector && !city.palacePlaced) {
    postCityWarning(state, WARNING_TAXES_WITHOUT_PALACE);
    return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
  }
  // Native gold mine case: the mine is built, but without a palace nothing turns its gold into money.
  if (type === BuildingType.GoldMine && !cityHasTreasury(state)) postCityWarning(state, WARNING_PALACE_CONVERTS_GOLD);
  if (type === BuildingType.Recruiter) (state.totalBuildings ??= [])[BuildingType.Recruiter] = 1;
  if (!isVenueType(type)) {
    // Native ConstructionCommit allocate label: the commit warnings run before the record is allocated, at the
    // building's map tile with its footprint; a food supply fault ends the commit.
    const at = mapTileOfGrid(x, y, state.gridStart);
    if (constructionWarnings(state, type, at.x, at.y, siteSide(type)) !== PERCENTAGE_SCALE_OK) {
      return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
    }
  }
  if (type === BuildingType.Sphinx) return placeSphinx(grids, state, x, y, models);
  if (isTempleComplexType(type)) return placeTempleComplex(grids, state, type, x, y, models);
  if (isVenueType(type)) {
    // Native ConstructionCommit venue branch: the builder allocates the parts and lays the plaza.
    const at = mapTileOfGrid(x, y, state.gridStart);
    if (type === BuildingType.FestivalSquare && (city.festivalSquarePlaced ?? 0) !== 0) {
      postCityWarning(state, WARNING_ONLY_ONE_BUILDING_TYPE);
      return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
    }
    const venueFootprint = venueEntryGuardSize(type);
    if (areaHasEntryPoint(state.scenarioEntries, at.x, at.y, at.x + venueFootprint, at.y + venueFootprint)) {
      postCityWarning(state, WARNING_BREEDING_GROUNDS_PROTECTED);
      return { ok: false, reason: PlacementReason.protectedArea, id: 0, cost: 0 };
    }
    const venueId = buildVenue(state, venueImageContext(state), type, at.x, at.y);
    if (venueId === 0) {
      postCityWarning(state, type === BuildingType.FestivalSquare ? WARNING_FESTIVAL_SQUARE_OVER_INTERSECTION : WARNING_VENUE_OVER_INTERSECTION);
      return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
    }
    if (type !== BuildingType.FestivalSquare) postVenueSchoolWarnings(state, type);
    const venueCost = models?.[type]?.cost ?? 0;
    processConstruction(state, venueCost);
    finishConstruction(state, venueCost);
    return { ok: true, reason: null, id: venueId, cost: venueCost };
  }
  const pyramid = type === BuildingType.Pyramid ? pyramidSpecOf(state) : null;
  const plan = pyramid ? pyramidPartPlan(x, y, pyramid) : null;
  if (plan && plan.parts.length === 0) return { ok: false, reason: PlacementReason.unsupported, id: 0, cost: 0 };
  // The record run of the commit (native ConstructionCommit switch) and the allocator write of the starting fields
  // (BuildingAllocate). The monument kinds skip the undo capture of the first record.
  const contiguous = CONTIGUOUS_RUN[type] ?? 0;
  const waterSide = WATER_RECORD_TYPES.has(type) && type !== BuildingType.WaterLift;
  const tile = mapTileOfGrid(x, y, state.gridStart);
  const allocated = allocateBuildingRecord(state, state.currentCity, type, tile.x, tile.y, contiguous, 0, null, grids);
  const record = allocated > 0 ? state.buildings[allocated] : undefined;
  if (!record) return { ok: false, reason: PlacementReason.noFreeRecord, id: 0, cost: 0 };
  if (!UNDO_SKIP_TYPES.has(type)) captureUndoBuilding(state, allocated);
  const id = record.id;
  const pyramidIds = plan ? createPyramidParts(state, grids, id, pyramid, plan) : null;
  // The monuments whose constructor makes a run of part records (the pyramid makes its own above).
  const partRun = type === BuildingType.Mausoleum || type === BuildingType.SunTemple || isRoyalTombType(type)
    || SEEDED_MONUMENT_PART_COUNT[type] !== undefined;

  const parts = isMonumentPlacementType(type)
    ? monumentFootprint(type, x, y, state.cityOrientation ?? 0)
    : plan
      ? plan.parts.map((part) => ({ size: 2, tiles: part.tiles }))
      : [{ size: buildingSize(type), tiles: constructionTiles(type, x, y) }];
  const size = parts[0].size;
  // The landing that completes a ferry pair is free (native commit finish: the link state is none again).
  const completesFerry = type === BuildingType.FerryLanding && (state.ferryLink?.ferryState ?? FerryLink.none) !== FerryLink.none;
  const cost = completesFerry ? 0 : models?.[type]?.cost ?? 0;
  const drawContext = state.spriteSlotContext ?? state.lifecycleContext ?? null;
  const viewOrientation = grids.orientation ?? 0;
  const image = (drawContext ? newMonumentPieceImage(drawContext, record, viewOrientation) : null) ?? models?.[type]?.image ?? 0;

  processConstruction(state, cost);
  withdrawMonumentStone(state, type);

  // The record keeps the created state of the allocator until the next lifecycle step (native BuildingUpdateLifecycle).
  Object.assign(record, {
    player: state.currentCity,
    size,
    x: mapTileOfGrid(x, y, state.gridStart).x,
    y: mapTileOfGrid(x, y, state.gridStart).y,
    gridOffset: gridIndex(x, y),
    buildingType: type,
    housePopulation: 0,
    ...(type === BuildingType.WaterLift
      ? { orientation: waterLiftOrientation(grids, state, gridIndex(x, y), mapTileOfGrid(x, y, state.gridStart).x, mapTileOfGrid(x, y, state.gridStart).y) }
      : {}),
    ...(type === BuildingType.FerryLanding
      ? { industryOrientation: shorePattern(grids, WalkerDirection.top, x, y) }
      : {}),
    // Native ConstructionLoad keeps the map orientation of the water search in a waterside record.
    ...(waterSide ? { orientation: waterPlacementSearch(grids, state, type, x, y).raw } : {}),
  });

  if (STORAGE_OWNERS.has(type)) record.storageId = allocateStorageRecord(state, id);
  // Native BuildingConstructionAddToMap (creating): the city record keeps the palace, mansion, academy and similar places.
  recordPlacedBuilding(state, id);
  // Native ConstructionMonumentRegister: the slot is taken before the records, and every part keeps it (not Abu Simbel).
  const slot = pyramidIds || partRun ? monumentRegister(state, id) : -1;
  // Native FinishPart: Abu Simbel and the library keep the tile their workers walk to in every part.
  if (type === BuildingType.AbuSimbel || type === BuildingType.AlexandriaLibrary) state.libraryWidths ??= LIBRARY_PART_WIDTHS;
  const ids = pyramidIds
    ?? (partRun ? createMonumentParts(state, grids, id, type, parts, slot, mapTileOfGrid(x, y, state.gridStart)) : null);
  // Each part is a square (or a monument part list); the draw corner is the first part's bottom-left tile. A pyramid
  // stamps each part with its own record id; its entry tile is made after the corner parts are marked. A mausoleum draws
  // every part at its own corner (its stage images are drawn there), and only the root keeps the building top image.
  // A gatehouse draws its four parts itself (gatehouseUpdateMap, native GatehouseUpdateMap).
  const gateStrip = isGatehouseStripType(type);
  const stamps = gateStrip || waterSide || RECORD_ONLY_TYPES.has(type) ? [] : parts.map((part, partIndex) => ({
    ...part, id: ids ? ids.partIds[partIndex] : id, image: type === BuildingType.Mausoleum && partIndex > 0 ? 0 : image,
  }));
  if (type === BuildingType.StorageYard || type === BuildingType.StorageYardUp) {
    // Native ConstructionPlaceStorageYard: the yard tile and eight linked bay records.
    const space = groupRuntimeId(drawContext, GROUP_YARD_SPACE) ?? 0;
    record.prevPartBuildingId = 0;
    let previous = id;
    for (const [dx, dy] of YARD_CELLS.slice(1)) {
      const bay = allocateBuildingRecord(state, state.currentCity, BuildingType.StorageRoom, tile.x + dx, tile.y + dy, 0, 0, null, grids);
      if (bay <= 0) break;
      captureUndoBuilding(state, bay);
      state.buildings[bay].prevPartBuildingId = previous;
      state.buildings[previous].nextPartBuildingId = bay;
      stamps.push({ size: 1, tiles: [{ x: x + dx, y: y + dy }], id: bay, image: space });
      previous = bay;
    }
  }
  // A new fort makes its legion and its parade ground (ConstructionPlaceFort, creating branch).
  if (isFortKind(type) && state.formations) {
    const ground = fortGroundOffset();
    const groundId = createFortLegion(state, id, (tile) => allocateBuildingRecord(state, state.currentCity, BuildingType.FortGround, tile.x, tile.y, 0, 0, null, grids));
    if (groundId > 0) {
      const at = { x: x + ground.dx, y: y + ground.dy };
      const mapAt = mapTileOfGrid(at.x, at.y, state.gridStart);
      Object.assign(state.buildings[groundId], {
        player: state.currentCity, size: FORT_GROUND_SIZE, x: mapAt.x, y: mapAt.y,
        gridOffset: gridIndex(at.x, at.y), buildingType: BuildingType.FortGround,
      });
      stamps.push({ size: FORT_GROUND_SIZE, tiles: constructionTiles(BuildingType.FortGround, at.x, at.y), id: groundId, image: image + 1 });
    }
  }
  // Native ConstructionPublish is MapPlaceSurfaceSquare, which ends with the redraw of the ground around the part.
  const surround = state ? surroundOf(state, venueImageContext(state)) : null;
  for (const part of stamps) {
    // The other monuments only write the tiles their own part updates below give them.
    if (ids && (MONUMENT_PART_UPDATES[type] || isRoyalTombType(type))) break;
    // A pyramid part only adds its two flags and its id (native PyramidStampFootprint): the other flags, the footprint, the
    // edge and the ground picture stay until the part draws itself.
    if (type === BuildingType.Pyramid && ids) {
      for (const tile of part.tiles) {
        const index = gridIndex(tile.x, tile.y);
        grids.terrain[index] = (grids.terrain[index] | TERRAIN_BUILDING | TERRAIN_MONUMENT_SITE) >>> 0;
        grids.buildingIds[index] = part.id;
      }
      continue;
    }
    // A roadblock stays a road and keeps the canal under it (native ConstructionLoad).
    const [corner] = part.tiles;
    let flags = TERRAIN_BUILDING;
    if (type === BuildingType.Roadblock) flags |= TERRAIN_ROAD | (grids.terrain[gridIndex(corner.x, corner.y)] & TERRAIN_CANAL);
    placeSurfaceSquare(grids, corner.x, corner.y, part.size, part.size, part.image, flags, viewOrientation, part.id, surround);
  }
  // Native farm cases of BuildingConstructionAddToMap: the farm or reed gatherer draws its ground.
  placeFarmGround(state, id);
  // Native BuildingConstructionAddToMap (Pyramid): PyramidCreateParts ends with the corner parts in stage 3 and the entry
  // tile, then every part draws its picture.
  if (ids && plan && state && type === BuildingType.Pyramid) {
    markPyramidCorners(state, ids.partIds[0]);
    if (plan.entry) {
      ids.entryId = createPyramidEntry(grids, state, ids.partIds[0], plan.entry, groupRuntimeId(drawContext, GROUP_PYRAMID_ENTRY) ?? 0, surround);
      stamps.push({ size: 1, tiles: [plan.entry], id: ids.entryId, image: 0 });
    }
    refreshPyramidPartImages(state, ids.partIds[0]);
  }
  // A tower tile is also a gatehouse tile (native ConstructionLoad Tower: Building|Gatehouse), and the walls around it are
  // redrawn. Only the stone tower has this case; the mud and brick towers leave their walls as they are.
  if (type === BuildingType.Tower && state) {
    for (const part of stamps) for (const tile of part.tiles) grids.terrain[gridIndex(tile.x, tile.y)] |= TERRAIN_GATEHOUSE_FLAG;
    const at = mapTileOfGrid(x, y, state.gridStart);
    refreshWallRegion(state, at.x, at.y, TOWER_WALL_RADIUS, grids);
  }
  // The native tomb constructor redraws every part after writing the records (updateMap of each part), then refreshes all tiles.
  if (ids && isRoyalTombType(type)) {
    for (const partId of ids.partIds) royalTombUpdateMap(state, partId, { grids });
    state?.surfaceRefresh?.(state);
  }
  // The monument constructors draw each part after its record (native SunTempleConstructLive, MausoleumPlace,
  // LibraryPlace, CaesareumPlace, LighthouseConstructLive and AbuSimbelPlace call the part's map update).
  const updatePart = MONUMENT_PART_UPDATES[type];
  if (ids && updatePart && state) {
    const context = state.spriteSlotContext ?? state.lifecycleContext ?? null;
    for (const partId of ids.partIds) updatePart(state, grids, context, partId, state.cityOrientation ?? 0);
    if (FULL_REFRESH_MONUMENTS.has(type)) state.surfaceRefresh?.(state);
  }
  // Native MapBuildingTilesAddWaterSize3 and Size2: the waterside footprint takes the picture turned to the shore.
  if (waterSide) waterBuildingUpdateMap(state.spriteSlotContext ?? state.lifecycleContext ?? null, state, grids, record, grids.orientation ?? 0, true);
  if (gateStrip) gatehouseUpdateMap(state.spriteSlotContext ?? state.lifecycleContext ?? null, state, grids, id, refreshWallRegion, state.godConfig?.godStatus ?? state.godStatus ?? null);
  if (state) {
    const tiles = gateStrip ? gatehouseSiteTiles(grids, state, x, y, state.buildRotation ?? 0)
      : waterSide ? constructionTiles(type, x, y) : stamps.flatMap((part) => part.tiles);
    if (tiles.length > 0) {
      refreshCitizenRoutingOfGrid(state, Math.min(...tiles.map((t) => t.x)) - 1, Math.min(...tiles.map((t) => t.y)) - 1,
        Math.max(...tiles.map((t) => t.x)) + 1, Math.max(...tiles.map((t) => t.y)) + 1, 1);
    }
  }
  // A new water lift takes its full or empty footprint image at once (native ConstructionLoad lift branch).
  if (type === BuildingType.WaterLift && state) {
    grids.waterLiftBases ??= waterLiftImageBases(state.lifecycleContext ?? null);
    updateWaterLiftImage(grids, state, id);
    // Native WaterLiftTool commit: the canal water byte of the lift's tile is cleared and the channel images of the whole
    // map are refreshed (MapRefreshChannelRegion).
    const lift = state.buildings[id];
    if (grids.canalWater && lift) grids.canalWater[(state.mapOrigin ?? 0) + lift.y * MAP_SIDE + lift.x] = 0;
    refreshChannelRegion(state, 0, 0, (state.mapWidth ?? MAP_SIDE) - 1, (state.mapHeight ?? MAP_SIDE) - 1, grids);
  }
  if (type === BuildingType.FerryLanding) linkFerryLanding(state, id);
  registerMonumentSite(state, type, id, models);
  if (type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk) obeliskCreate(state, id);
  if (type === BuildingType.SunTemple) resetSunTempleSpots(state);
  if (spotGroupOf(type)) resetMonumentSpots(state, spotGroupOf(type));
  if (pyramid) registerPyramidSite(state, id, pyramid);
  if (type !== BuildingType.TriumphalArch) finishConstruction(state, cost);
  return { ok: true, reason: null, id, cost };
}

/**
 * Checks whether clearLandArea would clear a tile: rock, elevation, marshland and dunes are kept, a building or
 * monument floor is demolished, and water or bare ground without content is skipped.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when the tile would count as cleared
 */
export function canClearTile(grids, x, y) {
  if (x < 0 || y < 0 || x >= MAP_SIDE || y >= MAP_SIDE) return false;
  const index = gridIndex(x, y);
  const masked = (grids.terrain[index] & ~TERRAIN_NOT_CLEAR_BITS) >>> 0;
  if ((masked & (TERRAIN_ROCK | TERRAIN_ELEVATION | TERRAIN_MARSHLAND | TERRAIN_DUNE)) !== 0) return false;
  if ((masked & (TERRAIN_BUILDING | TERRAIN_MONUMENT_FLOOR)) !== 0) return grids.buildingIds[index] !== 0;
  return masked !== 0 && (masked & TERRAIN_WATER) === 0;
}

/**
 * Recomputes the road images of the road tiles in a rectangle clipped to the map (native MapRefreshRoadRegion). The
 * commit of a road drag is roadPlacement.js commitRoad.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {object | null} context game context for the road image groups
 * @param {number} left first column
 * @param {number} top first row
 * @param {number} right last column
 * @param {number} bottom last row
 * @param {Object | null} [state] city state
 * @returns {void}
 */
export function refreshRoadRegion(grids, context, left, top, right, bottom, state = null) {
  refreshRoadImages(context, grids, grids.orientation ?? 0, state, { left, top, right, bottom });
}

/** Terrain bit of a monument site tile (native TerrainFlagMonumentSite). */
const TERRAIN_MONUMENT_SITE = 268435456;
/** Warning of a bridge that walkers stand on (native WarningCannotDemolishBridgeWithPeopleOn). */
const WARNING_BRIDGE_WITH_PEOPLE = 55;
/** Gatherer types whose walker count a demolition clears (native WoodCutter, ReedGatherer, HuntingLodge). */
const GATHERER_TYPES = new Set([BuildingType.WoodCutter, BuildingType.ReedGatherer, BuildingType.HuntingLodge]);
/** Sound effect asked for by a demolition (native SoundEffectRequestPlay 2). */
const DEMOLITION_SOUND = 2;
/** Tiles around a demolished rectangle whose groundwater is drawn again (native ConstructionDemolish radius 5). */
const DEMOLITION_RADIUS = 5;
/** Native bound on the part chain walk (MarkChain runs at most 525 links). */
const MAX_PART_CHAIN = 525;
/** Tiles around a demolished rectangle whose channel and road images a real demolition draws again (native rectangle grown by one). */
const DEMOLITION_RING = 1;
/** Tiles added to the longer side of a demolished rectangle for its road and wall squares (native span). */
const DEMOLITION_SPAN_MARGIN = 2;

/**
 * Demolishes the content of a rectangle or previews the demolition (native ConstructionDemolish, the function behind the
 * ClearLand tool). The buildings that the last pass marked are released first (MapUndoReleaseReservations); the terrain,
 * the canal water and the free tile images that the native call then copies back from the construction backup are put
 * back by the caller (constructionPreview.js restorePreview). Each tile of the rectangle, clipped to the map: rock,
 * elevation, marshland and dunes stay; a building, a monument floor, or a library or sun temple site goes through
 * demolishBuildingAt; a canal tile loses its content and its water; a water tile ends its turn when walkers stand on its
 * bridge, and loses the bridge when the bridge question was answered yes; any other content is cleared. A cleared
 * building, road or canal tile widens the ground pass of the tail by five tiles. A preview skips the questions, the
 * displaced people, the bridge check and the widening, and keeps the paved bit of a cleared tile.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, canalWater, tileDirection }
 * @param {Object} state city state with buildings, city and the undo record
 * @param {boolean} preview true for the pass of a drag under way
 * @param {number} x1 first corner column in grid tiles
 * @param {number} y1 first corner row
 * @param {number} x2 second corner column
 * @param {number} y2 second corner row
 * @param {{roadContext?: object | null, answers?: {sensitive?: number, classes?: number, pair?: number, line?: number}}} [context]
 *   the game context for the images, and the answers of the demolition questions (1 for yes)
 * @returns {number} the native placed count: the cleared tiles and the demolished records
 */
export function demolishLand(grids, state, preview, x1, y1, x2, y2, context = {}) {
  const rect = demolitionRect(grids, x1, y1, x2, y2);
  const answers = context?.answers ?? {};
  let count = 0;
  let radius = 0;
  releaseUndoReservations(state);
  for (let y = rect.top; y <= rect.bottom; y++) {
    for (let x = rect.left; x <= rect.right; x++) {
      const index = gridIndex(x, y);
      const flags = grids.terrain[index];
      const masked = (flags & ~TERRAIN_NOT_CLEAR_BITS) >>> 0;
      if ((masked & (TERRAIN_ROCK | TERRAIN_ELEVATION | TERRAIN_MARSHLAND | TERRAIN_DUNE)) !== 0) continue;
      const id = grids.buildingIds[index];
      const siteBuilding = id && (flags & TERRAIN_MONUMENT_SITE) !== 0 &&
        (state.buildings[id]?.buildingType === BuildingType.AlexandriaLibrary || state.buildings[id]?.buildingType === BuildingType.SunTemple);
      if ((masked & (TERRAIN_BUILDING | TERRAIN_MONUMENT_FLOOR)) !== 0 || siteBuilding) {
        if (id) {
          const demolished = demolishBuildingAt(grids, state, id, preview, answers, context);
          if (demolished === null) continue;
          count += demolished;
        }
      } else if ((masked & TERRAIN_CANAL) !== 0) {
        grids.terrain[index] = (flags & TERRAIN_KEPT_ON_CLEAR) >>> 0;
        clearCanalWater(grids, index);
        count++;
      } else if ((masked & TERRAIN_WATER) !== 0) {
        if (!preview && bridgeCountOccupants(grids, index) >= 1) {
          postCityWarning(state, WARNING_BRIDGE_WITH_PEOPLE);
          continue;
        }
        if (answers.line === 1) {
          bridgeMarkOrRemove(grids, index, preview);
          count++;
        }
      } else if (masked !== 0) {
        grids.terrain[index] = (flags & TERRAIN_KEPT_ON_CLEAR) >>> 0;
        grids.footprints[index] &= preview ? FOOTPRINT_KEPT_ON_CLEAR_PREVIEW : FOOTPRINT_KEPT_ON_CLEAR;
        grids.edges[index] |= DRAW_TILE_FLAG;
        count++;
      }
      if (!preview && (masked & (TERRAIN_BUILDING | TERRAIN_ROAD | TERRAIN_CANAL)) !== 0) radius = DEMOLITION_RADIUS;
    }
  }
  refreshDemolishedArea(grids, state, rect, radius, preview, context);
  return count;
}

/**
 * Clears the land of a rectangle and charges it (native ConstructionDemolish without a preview, then the count times the
 * ClearLand cost of ConstructionCommit). A demolition that follows a question is not charged: the commit charged the
 * count of the preview before the question was asked (clearLandCommit.js).
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state from createCityState (buildings, city, onEvent)
 * @param {number} x1 first corner column
 * @param {number} y1 first corner row
 * @param {number} x2 second corner column
 * @param {number} y2 second corner row
 * @param {{models?: Object, roadContext?: object | null, charge?: boolean, answers?: Object}} [context] building models
 *   for the clear cost, the game context for the images, false to skip the charge, and the answers of the questions
 * @returns {number} the cost charged for the cleared tiles and demolished buildings
 */
export function clearLandArea(grids, state, x1, y1, x2, y2, context = {}) {
  const count = demolishLand(grids, state, false, x1, y1, x2, y2, context);
  if (context?.charge === false) return 0;
  const cost = count * (context?.models?.[BuildingType.ClearLand]?.cost ?? 0);
  state.placementCost = cost;
  processConstruction(state, cost);
  return cost;
}

/**
 * Draws a demolished rectangle again and, after a real demolition, rebuilds the routing (the tail of native
 * ConstructionDemolish in its order): the empty ground of the rectangle, the groundwater around it, meadow, marshland
 * and floodplain, the channels, the roads of the square around it, rubble, gardens and paved squares, the venues, the
 * walls of the square and the shore; then, unless this is a preview, the channels with their water and the roads one
 * tile around the rectangle, and the water, citizen, noncitizen and wall routing of the whole map.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state
 * @param {{left: number, top: number, right: number, bottom: number}} rect demolished rectangle in grid tiles
 * @param {number} radius tiles around the rectangle whose groundwater is drawn again, 0 for none
 * @param {boolean} preview true for the pass of a drag under way
 * @param {{roadContext?: object | null}} [context] game context for the images
 * @returns {void}
 */
function refreshDemolishedArea(grids, state, rect, radius, preview, context = {}) {
  const { left, top, right, bottom } = rect;
  const surface = context?.roadContext ?? null;
  const orientation = grids.orientation ?? 0;
  const sweep = sweepOfState(state);
  const lists = floodListsOf(state);
  const span = Math.max(right - left + 1, bottom - top + 1) + DEMOLITION_SPAN_MARGIN;
  refreshEmptyGround(grids, surface, orientation, lists, state, rect);
  if (radius !== 0) {
    // MapRefreshEmptyRegion without the exact rectangle widens the region by one tile more.
    const outer = { left: left - radius - 1, top: top - radius - 1, right: right + radius + 1, bottom: bottom + radius + 1 };
    refreshEmptyGround(grids, surface, orientation, lists, state, outer, true);
  }
  refreshMeadowImages(grids, surface, rect);
  refreshMarshImages(grids, surface, orientation, rect, sweep);
  refreshFloodplainImages(grids, surface, lists, sweep, rect);
  const origin = state.gridStart ?? state.mapOrigin ?? 0;
  const first = mapTileOfGrid(left, top, origin);
  const last = mapTileOfGrid(right, bottom, origin);
  refreshChannelRegion(state, first.x, first.y, last.x, last.y, grids);
  refreshRoadSquare(surface, grids, state, left, top, span);
  refreshRubbleImages(grids, surface, rect);
  refreshGardenImages(grids, surface, orientation, surroundOf(state, surface));
  refreshPavedImages(grids, surface, orientation, state.buildings, BuildingType.Roadblock, surroundOf(state, surface));
  republishVenueTiles(surface, state, grids, orientation);
  refreshWallRegion(state, first.x, first.y, span, grids);
  refreshWaterShoreImages(grids, surface, orientation, lists, rect, sweep);
  if (preview) return;
  updateChannelImages(state, first.x - DEMOLITION_RING, first.y - DEMOLITION_RING, last.x + DEMOLITION_RING, last.y + DEMOLITION_RING, grids);
  refreshRoadImages(surface, grids, orientation, state,
    { left: left - DEMOLITION_RING, top: top - DEMOLITION_RING, right: right + DEMOLITION_RING, bottom: bottom + DEMOLITION_RING });
  if (grids.floodDepth) buildFloodDepth(state);
  if (grids.citizenRouting) buildCitizenRouting(state);
  if (grids.noncitizenRouting) buildNoncitizenRouting(state);
  if (grids.wallRouting) buildWallRouting(state);
}

/**
 * Paints the preview of a clear land drag on the grids (native ConstructionDemolish with preview set): each clearable
 * tile loses its content and the rectangle is drawn again; each building the tool may take, the monuments, forts and
 * temple complexes included, is marked deleted with its part chain, which draws it red.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, canalWater }
 * @param {Object} state city state with buildings
 * @param {{x: number, y: number}} from first corner in grid tiles
 * @param {{x: number, y: number}} to second corner in grid tiles
 * @param {{roadContext?: object | null}} [context] game context for the images
 * @returns {number} the native placed count of the preview
 */
export function paintClearLand(grids, state, from, to, context = {}) {
  return demolishLand(grids, state, true, from.x, from.y, to.x, to.y, context);
}

/**
 * Clears the parts beside a demolished pyramid (native PyramidClearComplexTemple, then PyramidUpdateAuxiliaryReservation
 * with reserve set): the buildings of its complex temple strip are deleted, the rest of the strip drops to plain ground
 * and is drawn again, and the entry tile is deleted.
 * @param {Object} grids grid object of the demolition
 * @param {Object} state city state
 * @param {number} id pyramid part under the rectangle
 * @param {{roadContext?: object | null}} context game context for the images
 * @returns {number} the records deleted (added to the native placed count)
 */
function clearPyramidParts(grids, state, id, context) {
  let count = 0;
  /** Deletes one record of the strip or the entry tile and keeps it for the undo. */
  const remove = (buildingId) => {
    captureUndoBuilding(state, buildingId);
    count++;
    state.buildings[buildingId].state = BuildingState.DeletedByPlayer;
  };
  const strip = clearComplexTempleStrip(state, id, grids, remove);
  if (strip && strip.terminal !== 0) {
    const surface = context?.roadContext ?? null;
    const orientation = grids.orientation ?? 0;
    const lists = floodListsOf(state);
    const sweep = sweepOfState(state);
    const endX = strip.terminal % MAP_SIDE;
    const rect = { left: strip.x, top: strip.y, right: endX + 2, bottom: Math.trunc(strip.terminal / MAP_SIDE) + 2 };
    refreshEmptyGround(grids, surface, orientation, lists, state,
      { left: rect.left - 1, top: rect.top - 1, right: rect.right + 1, bottom: rect.bottom + 1 });
    refreshSurroundingEmpty(grids, strip.x, strip.y, endX - strip.x + 2, surface, orientation, lists, state);
    refreshMeadowImages(grids, surface, rect);
    refreshFloodplainImages(grids, surface, lists, sweep, rect);
    refreshWaterShoreImages(grids, surface, orientation, lists, rect, sweep);
    refreshMarshImages(grids, surface, orientation, rect, sweep);
    refreshRubbleImages(grids, surface, rect);
  }
  const entry = pyramidEntryTile(state, id, grids);
  if (entry !== 0) remove(entry);
  return count;
}

/**
 * Takes the water of a cleared canal tile: its water byte is cleared and the neighbours that ran into it turn back
 * (native canal branch of ConstructionDemolish).
 * @param {Object} grids grid object with canalWater
 * @param {number} index grid index of the tile
 * @returns {void}
 */
function clearCanalWater(grids, index) {
  const water = grids.canalWater;
  if (!water) return;
  water[index] = 0;
  if (water[index - MAP_SIDE] === 5) water[index - MAP_SIDE] = 1;
  if (water[index + 1] === 6) water[index + 1] = 2;
  if (water[index + MAP_SIDE] === 5) water[index + MAP_SIDE] = 3;
  if (water[index - 1] === 6) water[index - 1] = 4;
}

/**
 * Clears land with the same rules as clearLandArea and the older positional signature: the models and the road
 * context are read from the optional arguments.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state from createCityState (buildings, city, onEvent)
 * @param {number} x0 first corner column
 * @param {number} y0 first corner row
 * @param {number} x1 second corner column
 * @param {number} y1 second corner row
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @param {object | null} [context] game context with imageTags and runtimeImages for the road images
 * @returns {number} the cost charged
 */
export function clearLand(grids, state, x0, y0, x1, y1, models, context = null) {
  return clearLandArea(grids, state, x0, y0, x1, y1, { models, roadContext: context });
}

/**
 * Marks every part of a multi-part building as deleted by the player, walking one chain direction (native MarkChain).
 * @param {Object} state city state with the buildings records
 * @param {number} id first record of the chain
 * @param {"prevPartBuildingId" | "nextPartBuildingId"} link record field that holds the next part id
 * @returns {void}
 */
function markPartChain(state, id, link) {
  let node = id;
  for (let step = 0; step < MAX_PART_CHAIN; step++) {
    node = state.buildings[node]?.[link] ?? 0;
    if (node <= 0) break;
    const part = state.buildings[node];
    if (!part) break;
    captureUndoBuilding(state, node);
    part.state = BuildingState.DeletedByPlayer;
    part.demolitionMarked = true;
  }
}

/**
 * Demolishes the building of one grid id, or marks it for the preview (the building branch of native
 * ConstructionDemolish): a pyramid clears its complex temple and entry tile; the storage record, the shipyard repair
 * slot and the ferry queue of the record are released; the people of a house leave as a displaced group; a gatherer's
 * walker count is cleared; the record and its part chain are captured for the undo and marked deleted by the player. The
 * tiles stay until the lifecycle tick frees the record (stepLifecycle). Protected types and records that are already
 * deleted are passed over, and outside a preview a monument, a fort and a temple complex need the yes of their question
 * (answers.sensitive, pair and classes); a confirmed fort takes the undo away.
 * The exe releases the storage, repair and ferry slots and clears the gatherer count in a preview too, and nothing puts
 * them back when the rectangle leaves the building: the logic is kept as it is.
 * @param {Object} grids grid object of the demolition
 * @param {Object} state city state with the buildings, storages, repairQueue, ferryQueues, currentCity and soundEffect
 * @param {number} id building record index from the buildingIds grid
 * @param {boolean} preview true for the pass of a drag under way
 * @param {{sensitive?: number, classes?: number, pair?: number}} answers answers of the demolition questions (1 for yes)
 * @param {{roadContext?: object | null}} context game context for the images
 * @returns {number | null} the native placed count the demolition adds, or null when the tile is passed over
 */
function demolishBuildingAt(grids, state, id, preview, answers, context) {
  const record = state.buildings[id];
  if (!record || PRESERVED_DEMOLITION_TYPES.has(record.buildingType) || record.state === BuildingState.DeletedByPlayer) return null;
  const type = record.buildingType;
  const fort = type === BuildingType.Fort || type === BuildingType.FortGround;
  if (!preview) {
    if (fort && answers.pair !== 1) return null;
    if (isMonumentType(type) && answers.sensitive !== 1) return null;
    if (needsComplexConfirmation(type) && answers.classes !== 1) return null;
    if (fort) dropUndo(state);
  }
  let count = 0;
  if (type === BuildingType.Pyramid) count += clearPyramidParts(grids, state, id, context);
  const storage = record.storageId ?? 0;
  if (storage && state.storages?.[storage]) state.storages[storage].inUse = 0;
  const repair = record.repairQueueId ?? 0;
  if (repair && state.repairQueue?.[repair - 1]) state.repairQueue[repair - 1].active = 0;
  // Native: the landing's queue stops at once; the partner loses its link when the record is removed (releaseBuildingLinks).
  const ferryQueue = record.ferryQueueId ?? 0;
  if (ferryQueue && state.ferryQueues?.[ferryQueue]) state.ferryQueues[ferryQueue].state = 0;
  if (!preview && (record.houseSize ?? 0) !== 0 && (record.housePopulation ?? 0) !== 0) {
    spawnDisplacedWalker(state, state.currentCity ?? 0, record.x, record.y, record.housePopulation);
    record.housePopulation = 0;
  }
  if (GATHERER_TYPES.has(type)) record.assignedWalkerCount = 0;
  if (record.state !== BuildingState.DeletedByPlayer) {
    count++;
    captureUndoBuilding(state, id);
  }
  record.state = BuildingState.DeletedByPlayer;
  // The native request of a preview pass is made once a frame by the screen (constructionPreview.js requestPreviewSound).
  if (!preview) state.soundEffect?.(state, DEMOLITION_SOUND);
  record.demolitionMarked = true;
  markPartChain(state, id, "prevPartBuildingId");
  markPartChain(state, id, "nextPartBuildingId");
  return count;
}
