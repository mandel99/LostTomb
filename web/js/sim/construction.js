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
import { DRAW_TILE_FLAG, TERRAIN_KEPT_ON_CLEAR } from "./buildingTiles.js";
import { BuildingState } from "./cityState.js";
import { allocateBuildingRecord } from "./buildingAllocator.js";
import { captureUndoBuilding, finishConstruction } from "./undoArming.js";
import { buildCitizenRouting, buildNoncitizenRouting, buildWallRouting, refreshCitizenRoutingOfGrid } from "./routingGrids.js";
import { buildFloodDepth } from "./floodDepth.js";
import { recordPlacedBuilding } from "./buildingLinks.js";
import { refreshEmptyGround, refreshGardenImages, refreshMarshImages, refreshMeadowImages, refreshWaterShoreImages } from "./surfaceImages.js";
import { refreshFloodplainImages } from "./floodplainImages.js";
import { refreshPavedImages, refreshRubbleImages } from "./surfaceLoadPasses.js";
import { BuildingType, BuildMenuRow } from "./buildMenu.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { MAP_SIDE, gridIndex, mapTileGridIndex, mapTileOfGrid } from "../render/cityGeometry.js";
import { createFortLegion, fortGroundOffset, isFortKind } from "./fortLegion.js";
import { mausoleumRecordIds, writeMausoleumRecords } from "./mausoleumRecords.js";
import { sunTempleRecordIds, writeSunTempleRecords } from "./sunTempleRecords.js";
import { resetSunTempleSpots } from "./sunTempleWorkers.js";
import { resetMonumentSpots } from "./monumentStageWork.js";
import { royalTombPartTotal, royalTombRecordIds, writeRoyalTombRecords } from "./royalTombRecords.js";
import { royalTombUpdateMap } from "./royalTombImages.js";
import { markPyramidCorners, refreshPyramidPartImages } from "./pyramidImages.js";
import { isRoyalTombType } from "./royalTombProgress.js";
import { roadImage } from "./buildingImages.js";
import { bridgeImageAt, roadUnderCanal } from "./canalRouting.js";
import {
  floodLookup, updateWaterLiftImage, waterLiftImageBases, waterLiftOrientation, waterOrientationSize2, waterOrientationSize3,
} from "./waterLifts.js";
import { waterBuildingUpdateMap } from "./rotatedBuildings.js";
import { buildingSize } from "./buildingSizes.js";
import { areaHasEntryPoint } from "./entryPoints.js";
import { gatehouseSiteFits, gatehouseSiteTiles, gatehouseUpdateMap, isGatehouseStripType } from "./gatehousePlacement.js";
import { allocateStorageRecord } from "./storage.js";
import { checkPlacement, SITE_WARNING_IDS } from "./constructionRequirements.js";
import { sweepOfState } from "./mapSweep.js";
import { postCityWarning } from "./cityWarnings.js";
import { constructionWarnings } from "./constructionWarnings.js";
import { enemyNearBuildingSite } from "./enemyNearSite.js";
import { spawnDisplacedWalker } from "./migration.js";
import {
  bridgeCountOccupants, bridgeMarkOrRemove, dropUndo, isMonumentType, needsComplexConfirmation, pyramidClearComplexTemple,
  pyramidDeleteEntryTile,
} from "./demolitionParts.js";
import { PERCENTAGE_SCALE_OK } from "./percentage.js";
import { buildVenue, isVenueType, venueEntryGuardSize, postVenueSchoolWarnings } from "./venues.js";
import { refreshChannelRegion, refreshWallRegion } from "./imageRefresh.js";
import { linkFerryLanding } from "./ferry.js";
import { shorePattern } from "./ferryLanding.js";
import { WalkerDirection } from "./walkers.js";
import {
  isMonumentPlacementType, checkMonumentSite, monumentFootprint, registerMonumentSite, monumentStockCovers,
  withdrawMonumentStone, oneObeliskAtATimeBlocks,
} from "./monumentPlacement.js";
import { obeliskCreate } from "./obeliskWork.js";
import {
  TempleSite, isTempleComplexType, isTempleUpgradeType, loadTempleComplexLibrary, templeComplexCanPlace, templeComplexCreate,
  templeComplexSiteTiles, templeUpgradeAdd, templeUpgradeWarning,
} from "./templeComplexPlacement.js";
import {
  SPHINX_PART_COUNT, SPHINX_PART_SIDE, sphinxFootprint, sphinxGroupLookup, sphinxPartImages, sphinxRegister,
  sphinxSiteCheck, writeSphinxRecords,
} from "./sphinxPlacement.js";
import { loadSphinxStageLibraries, sphinxResetWorkSpots } from "./sphinxWork.js";
import { SEEDED_MONUMENT_PART_COUNT, seededMonumentRecordIds, writeSeededMonumentRecords } from "./seededMonumentRecords.js";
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
export { buildingSize };

/** Tiles kept clear at each map edge; native MapEmptyRectangleFits and MapGridSizeReachesOutside use 3. */
export const MAP_MARGIN = 3;
/** Side of the parade ground that comes with a fort. */
const FORT_GROUND_SIZE = 4;

/** Work spot group of the monument types whose spots restart at placement (native Library, Caesareum, Lighthouse and AbuSimbel ResetWorkSpots). */
const SPOT_GROUPS = Object.freeze({
  [BuildingType.AlexandriaLibrary]: "library", [BuildingType.Caesareum]: "caesareum",
  [BuildingType.Lighthouse]: "lighthouse", [BuildingType.AbuSimbel]: "abuSimbel",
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

/** Largest footprint side stored in the low bits of the footprints grid (native propertyFlags, 2 to 6). */
const MAX_FOOTPRINT_SIDE = 6;

/** Footprint byte bits kept when a tile is republished (the native keeps the top three bits). */
export const FOOTPRINT_KEPT_BITS = 224;

/** Edge flag on the corner tile from which a building's image is drawn (native edge flag 64, buildingTiles.js). */
export { DRAW_TILE_FLAG };

/** Warning ids of the venue commit (game/ui/WarningIds.h): one building of the type, protected ground, venue over a crossing. */
const WARNING_ONLY_ONE_BUILDING_TYPE = 4;
const WARNING_MUST_BUILD_ON_CLEARED_LAND = 2;
const WARNING_TAXES_WITHOUT_PALACE = 89;
const WARNING_BREEDING_GROUNDS_PROTECTED = 61;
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
const TERRAIN_SUBMERGED_ROAD = 134217728;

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

/** Floodplain terrain bit (TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;

/** Building types that own a storage record when created (ConstructionLoad: bazaar, granary and storage yard). */
const STORAGE_OWNERS = new Set([BuildingType.Bazaar, BuildingType.BazaarUp, BuildingType.Granary, BuildingType.GranaryUp, BuildingType.StorageYard]);

/** Tools and building types that may stand on the floodplain (BuildingTypeAllowedOnFloodplain in TypeQueries.c). */
export const BUILDING_ON_FLOODPLAIN = new Set([
  BuildingType.IrrigationDitch, BuildingType.WaterLift, BuildingType.BarleyFarm, BuildingType.FlaxFarm,
  BuildingType.GrainFarm, BuildingType.LettuceFarm, BuildingType.PomegranatesFarm, BuildingType.ChickpeasFarm,
  BuildingType.FigFarm, BuildingType.HennaFarm,
]);

/** Terrain bits that block a road tile: trees, rocks, water, buildings, walls and canals. */
/** Footprint byte bits a road tile keeps (native propertyFlags &= 239). */
const ROAD_CLEARED_FOOTPRINT_BITS = 239;
export const ROAD_BLOCKING_TERRAIN = 1 | 2 | 4 | 8 | 256 | 16384 | 4194304 | 8388608;

/** Warning ids of the commit opening (WarningIds.h): out of credit and too close to enemy troops. */
const WARNING_OUT_OF_CREDIT = 3;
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
  let seenFlood = false;
  let seenDry = false;
  const last = MAP_SIDE - MAP_MARGIN;
  if (x < MAP_MARGIN || y < MAP_MARGIN || x + size - 1 >= last || y + size - 1 >= last) {
    return { ok: false, reason: PlacementReason.outsideMap };
  }
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = gridIndex(x + col, y + row);
      // MapEmptyRectangleFits: a water tile of the flood lists blocks, and the footprint is all floodplain or all dry.
      if (inactive?.has(index)) return { ok: false, reason: PlacementReason.terrain };
      if ((grids.terrain[index] & TERRAIN_FLOODPLAIN) !== 0) {
        if (seenDry) return { ok: false, reason: PlacementReason.terrain };
        seenFlood = true;
      } else {
        if (seenFlood) return { ok: false, reason: PlacementReason.terrain };
        seenDry = true;
      }
      const blocking = allowFloodplain ? mask & ~TERRAIN_FLOODPLAIN : mask;
      if ((grids.terrain[index] & blocking) !== 0) return { ok: false, reason: PlacementReason.terrain };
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
    if (oneObeliskAtATimeBlocks(state, type)) return { ok: false, reason: PlacementReason.oneObelisk, warning: null };
    const site = checkMonumentSite(grids, type, x, y, state?.cityOrientation ?? 0);
    if (!site.ok) return { ok: false, reason: site.reason, warning: null };
    if (!monumentStockCovers(state, type)) return { ok: false, reason: PlacementReason.stone, warning: null };
    return { ok: true, reason: null, warning: null };
  }
  if (type === BuildingType.Pyramid) {
    const spec = pyramidSpecOf(state);
    if (!spec) return { ok: false, reason: PlacementReason.unsupported, warning: null };
    const preview = pyramidPreviewIsAllowed(grids, x, y, spec);
    if (!preview.ok) {
      return { ok: false, reason: preview.outside ? PlacementReason.outsideMap : PlacementReason.terrain, warning: null };
    }
    return { ok: true, reason: null, warning: null };
  }
  if (isVenueType(type) && state) {
    // Native EntertainmentBuild* in preview mode: the site and the slots are checked, nothing is placed.
    const at = mapTileOfGrid(x, y, state.gridStart);
    return buildVenue(state, venueImageContext(state), type, at.x, at.y, true) !== 0
      ? { ok: true, reason: null, warning: null } : { ok: false, reason: PlacementReason.requirement, warning: null };
  }
  const size = buildingSize(type);
  if (size === 0) return { ok: false, reason: PlacementReason.unsupported, warning: null };
  if (isGatehouseStripType(type)) return gatehouseCanPlace(grids, state, type, x, y);
  // Native ConstructionPreview and ConstructionCommit test a landing by its 2x2 water search, not the land footprint.
  const ferry = type === BuildingType.FerryLanding;
  if (!ferry) {
    const footprint = checkFootprint(grids, size, x, y, { allowFloodplain: BUILDING_ON_FLOODPLAIN.has(type), state, mask: isTowerType(type) ? TOWER_BLOCKING_TERRAIN : BUILDING_BLOCKING_TERRAIN });
    if (!footprint.ok) return { ok: false, reason: footprint.reason, warning: null };
  }
  const requirement = checkPlacement(grids, state, type, x, y, models, 0, ferry ? waterPlacementSearch(grids, state, type, x, y).cost : 0);
  if (!requirement.ok) return { ok: false, reason: PlacementReason.requirement, warning: requirement.warning };
  return { ok: true, reason: null, warning: null };
}

/**
 * Chooses the record ids of a pyramid's parts and its entry tile without writing them (native PyramidCreateParts:
 * part k takes the record after part k-1; the entry tile takes the first free record that is not a part).
 * @param {Object} state city state with buildings
 * @param {number} rootId record id of the root part
 * @param {{parts: Array<unknown>, entry: {x: number, y: number} | null}} plan pyramid part plan
 * @returns {{partIds: number[], entryId: number} | null} the ids (entryId 0 when there is no entry), or null when a
 *   record is taken
 */
function pyramidRecordIds(state, rootId, plan) {
  const partIds = [rootId];
  for (let k = 1; k < plan.parts.length; k++) {
    const id = rootId + k;
    if (state.buildings[id]?.state !== BuildingState.Unused) return null;
    partIds.push(id);
  }
  let entryId = 0;
  if (plan.entry) {
    entryId = state.buildings.findIndex((b, i) => i > 0 && b.state === BuildingState.Unused && !partIds.includes(i));
    if (entryId < 0) return null;
  }
  return { partIds, entryId };
}

/**
 * Writes the records of a placed pyramid: each part with its anchor, footprint size, chain links, size variant and
 * layout (native InitPyramidPart), the root with the stone total (native monumentRemainingBlocks), and the entry tile
 * record with its root in subtype (native PyramidCreateEntryTile).
 * @param {Object} state city state with buildings
 * @param {{partIds: number[], entryId: number}} ids record ids from pyramidRecordIds
 * @param {{style: number, size: number, sampleCount: number}} spec placement spec
 * @param {{parts: Array<{x: number, y: number, layers: number}>, entry: {x: number, y: number} | null}} plan part plan
 * @returns {void}
 */
function writePyramidRecords(state, ids, spec, plan) {
  const count = ids.partIds.length;
  plan.parts.forEach((part, k) => {
    const record = state.buildings[ids.partIds[k]];
    const tile = mapTileOfGrid(part.x, part.y, state.gridStart);
    Object.assign(record, {
      state: BuildingState.InUse,
      player: state.currentCity,
      size: 2,
      houseSize: 0,
      x: tile.x,
      y: tile.y,
      gridOffset: mapTileGridIndex(tile.x, tile.y, state.gridStart),
      buildingType: BuildingType.Pyramid,
      subtype: k,
      prevPartBuildingId: k === 0 ? 0 : ids.partIds[k - 1],
      nextPartBuildingId: k + 1 < count ? ids.partIds[k + 1] : 0,
      housePopulation: 0,
      pyramidSizeVariant: spec.size,
      pyramidWorkPhase: 2,
      pyramidTargetLayers: part.layers,
      pyramidPrepMask: 15,
    });
  });
  state.buildings[ids.partIds[0]].monumentRemainingBlocks = pyramidBlockTotal(spec.style, spec.size);
  if (ids.entryId !== 0 && plan.entry) {
    Object.assign(state.buildings[ids.entryId], {
      state: BuildingState.InUse,
      player: state.currentCity,
      size: 1,
      houseSize: 0,
      x: mapTileOfGrid(plan.entry.x, plan.entry.y, state.gridStart).x,
      y: mapTileOfGrid(plan.entry.x, plan.entry.y, state.gridStart).y,
      gridOffset: gridIndex(plan.entry.x, plan.entry.y),
      buildingType: BuildingType.PyramidEntryTile,
      subtype: ids.partIds[0],
      housePopulation: 0,
    });
  }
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
  state.city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
  state.city.sphinxStage = 1;
  const view = Math.trunc((grids.orientation ?? 0) / 2);
  writeSphinxRecords(state, ids, x, y, view, state.currentCity);
  sphinxResetWorkSpots(state);
  sphinxRegister(state, ids[0]);
  const context = state.spriteSlotContext ?? state.lifecycleContext ?? null;
  const images = context ? sphinxPartImages(view, sphinxGroupLookup(context)) : [0, 0, 0];
  const tiles = [];
  sphinxFootprint(x, y).forEach((part, partIndex) => {
    const sideCode = SPHINX_PART_SIDE - 1;
    const corner = part.tiles[(SPHINX_PART_SIDE - 1) * SPHINX_PART_SIDE];
    const cornerIndex = gridIndex(corner.x, corner.y);
    for (const cell of part.tiles) {
      const index = gridIndex(cell.x, cell.y);
      grids.terrain[index] = ((grids.terrain[index] & TERRAIN_KEPT_ON_BUILD) | TERRAIN_BUILDING) >>> 0;
      grids.buildingIds[index] = ids[partIndex];
      grids.footprints[index] = (grids.footprints[index] & FOOTPRINT_KEPT_BITS) | sideCode;
      grids.images[index] = images[partIndex];
      grids.edges[index] = index === cornerIndex ? DRAW_TILE_FLAG : 0;
      tiles.push(cell);
    }
  });
  refreshCitizenRoutingOfGrid(state, Math.min(...tiles.map((t) => t.x)) - 1, Math.min(...tiles.map((t) => t.y)) - 1,
    Math.max(...tiles.map((t) => t.x)) + 1, Math.max(...tiles.map((t) => t.y)) + 1);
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
    Math.max(...tiles.map((t) => t.x)) + 1, Math.max(...tiles.map((t) => t.y)) + 1);
  const cost = models?.[type]?.cost ?? 0;
  state.city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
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
  state.city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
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
 * @returns {{ok: boolean, reason: string | null, id: number, cost: number}} result; id is the record index
 */
export function placeBuilding(grids, state, type, x, y, models) {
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
  if (enemyNearBuildingSite(state, site.x, site.y, site.x, site.y)) {
    postCityWarning(state, WARNING_TOO_CLOSE_ENEMY);
    return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
  }
  // Native commit default path: no scenario entry point under the footprint from the pressed tile (the storage yard
  // tests three tiles); the venues guard their own plaza below.
  if (!isVenueType(type)) {
    const side = type === BuildingType.StorageYard ? 3 : buildingSize(type);
    if (areaHasEntryPoint(state.scenarioEntries, site.x, site.y, site.x + side - 1, site.y + side - 1)) {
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
    const warning = templeUpgradeWarning(state, grids, type, gridIndex(x, y));
    if (warning !== 0) {
      postCityWarning(state, warning);
      return { ok: false, reason: PlacementReason.requirement, id: 0, cost: 0 };
    }
    return placeTempleUpgrade(grids, state, type, x, y, models);
  }
  const check = canPlace(grids, type, x, y, state, models);
  if (!check.ok) {
    // Native ConstructionCommit posts the warning of a refused site (the tool cases of the commit switch).
    if (check.warning) postCityWarning(state, SITE_WARNING_IDS[check.warning]);
    return { ok: false, reason: check.reason, id: 0, cost: 0 };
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
  if (type === BuildingType.Recruiter) (state.totalBuildings ??= [])[BuildingType.Recruiter] = 1;
  if (!isVenueType(type)) {
    // Native ConstructionCommit allocate label: the commit warnings run before the record is allocated, at the
    // building's map tile with its footprint; a food supply fault ends the commit.
    const at = mapTileOfGrid(x, y, state.gridStart);
    if (constructionWarnings(state, type, at.x, at.y, buildingSize(type)) !== PERCENTAGE_SCALE_OK) {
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
    city.treasury -= venueCost;
    state.onEvent?.("treasuryChanged", { treasury: city.treasury });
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
  const ids = plan ? pyramidRecordIds(state, id, plan)
    : type === BuildingType.Mausoleum ? { partIds: mausoleumRecordIds(state, id) ?? [], entryId: 0 }
    : type === BuildingType.SunTemple ? { partIds: sunTempleRecordIds(state, id) ?? [], entryId: 0 }
    : isRoyalTombType(type) ? { partIds: royalTombRecordIds(state, id, royalTombPartTotal(type)) ?? [], entryId: 0 }
    : SEEDED_MONUMENT_PART_COUNT[type] !== undefined ? { partIds: seededMonumentRecordIds(state, id, type) ?? [], entryId: 0 } : null;
  const seeded = SEEDED_MONUMENT_PART_COUNT[type] !== undefined;
  if ((plan || type === BuildingType.Mausoleum || type === BuildingType.SunTemple || isRoyalTombType(type) || seeded)
    && (!ids || ids.partIds.length === 0)) {
    record.state = BuildingState.Unused;
    return { ok: false, reason: PlacementReason.noFreeRecord, id: 0, cost: 0 };
  }

  const parts = isMonumentPlacementType(type)
    ? monumentFootprint(type, x, y, state.cityOrientation ?? 0)
    : plan
      ? plan.parts.map((part) => ({ size: 2, tiles: part.tiles }))
      : [{ size: buildingSize(type), tiles: constructionTiles(type, x, y) }];
  const size = parts[0].size;
  const cost = models?.[type]?.cost ?? 0;
  const image = models?.[type]?.image ?? 0;

  city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: city.treasury });
  withdrawMonumentStone(state, type);

  Object.assign(record, {
    state: BuildingState.InUse,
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
  if (ids && plan) writePyramidRecords(state, ids, pyramid, plan);
  if (ids && type === BuildingType.Mausoleum) writeMausoleumRecords(state, ids.partIds, parts, state.currentCity, state.cityOrientation ?? 0);
  if (ids && type === BuildingType.SunTemple) writeSunTempleRecords(state, ids.partIds, parts, state.currentCity);
  if (ids && isRoyalTombType(type)) writeRoyalTombRecords(state, type, ids.partIds, parts, state.currentCity);
  if (ids && seeded) writeSeededMonumentRecords(state, type, ids.partIds, parts, state.currentCity);
  // Each part is a square (or a monument part list); the draw corner is the first part's bottom-left tile. A pyramid
  // stamps each part with its own record id, then its entry tile with the entry record. A mausoleum draws every part
  // at its own corner (its stage images are drawn there), and only the root keeps the building top image.
  // A gatehouse draws its four parts itself (gatehouseUpdateMap, native GatehouseUpdateMap).
  const gateStrip = isGatehouseStripType(type);
  const stamps = gateStrip || waterSide ? [] : parts.map((part, partIndex) => ({
    ...part, id: ids ? ids.partIds[partIndex] : id, image: type === BuildingType.Mausoleum && partIndex > 0 ? 0 : image,
  }));
  if (ids && ids.entryId !== 0) {
    stamps.push({
      size: 1, tiles: [plan.entry], id: ids.entryId, image: models?.[BuildingType.PyramidEntryTile]?.image ?? 0,
    });
  }
  // A new fort makes its legion and its parade ground (ConstructionPlaceFort, creating branch).
  if (isFortKind(type) && state.formations) {
    const ground = fortGroundOffset();
    const groundId = createFortLegion(state, id, (tile) => allocateBuildingRecord(state, state.currentCity, BuildingType.FortGround, tile.x, tile.y, 0, 0, null, grids));
    if (groundId > 0) {
      const at = { x: x + ground.dx, y: y + ground.dy };
      const mapAt = mapTileOfGrid(at.x, at.y, state.gridStart);
      Object.assign(state.buildings[groundId], {
        state: BuildingState.InUse, player: state.currentCity, size: FORT_GROUND_SIZE, x: mapAt.x, y: mapAt.y,
        gridOffset: gridIndex(at.x, at.y), buildingType: BuildingType.FortGround,
      });
      stamps.push({ size: FORT_GROUND_SIZE, tiles: constructionTiles(BuildingType.FortGround, at.x, at.y), id: groundId, image: image + 1 });
    }
  }
  for (const [partIndex, part] of stamps.entries()) {
    const sideCode = part.size >= 2 && part.size <= MAX_FOOTPRINT_SIDE ? part.size - 1 : 0;
    const corner = part.tiles[(part.size - 1) * part.size];
    const cornerIndex = partIndex === 0 || type === BuildingType.Mausoleum ? gridIndex(corner.x, corner.y) : -1;
    for (const tile of part.tiles) {
      const index = gridIndex(tile.x, tile.y);
      grids.terrain[index] = ((grids.terrain[index] & TERRAIN_KEPT_ON_BUILD) | TERRAIN_BUILDING) >>> 0;
      // A pyramid part also marks its tiles as a monument site (native PyramidStampFootprint: Building|MonumentSite);
      // the entry record is published as Building|Road (native ConstructionLoad PyramidEntryTile).
      if (type === BuildingType.Pyramid && ids) {
        const extra = part.id === ids.entryId ? TERRAIN_ROAD : TERRAIN_MONUMENT_SITE;
        grids.terrain[index] = (grids.terrain[index] | extra) >>> 0;
      }
      grids.buildingIds[index] = part.id;
      grids.footprints[index] = (grids.footprints[index] & FOOTPRINT_KEPT_BITS) | sideCode;
      // A pyramid part keeps the ground picture until its own map update (native PyramidStampFootprint writes no picture).
      if (!(type === BuildingType.Pyramid && ids && part.id !== ids.entryId)) grids.images[index] = part.image;
      grids.edges[index] = index === cornerIndex ? DRAW_TILE_FLAG : 0;
    }
  }
  // Native BuildingConstructionAddToMap (Pyramid): the corner parts enter stage 3, then every part draws its picture.
  if (ids && plan && state && type === BuildingType.Pyramid) {
    markPyramidCorners(state, ids.partIds[0]);
    refreshPyramidPartImages(state, ids.partIds[0]);
  }
  // A tower tile is also a gatehouse tile (native ConstructionLoad Tower: Building|Gatehouse), and the walls around it are redrawn.
  if (isTowerType(type) && state) {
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
  }
  // Native MapBuildingTilesAddWaterSize3 and Size2: the waterside footprint takes the picture turned to the shore.
  if (waterSide) waterBuildingUpdateMap(state.spriteSlotContext ?? state.lifecycleContext ?? null, state, grids, record, grids.orientation ?? 0);
  if (gateStrip) gatehouseUpdateMap(state.spriteSlotContext ?? state.lifecycleContext ?? null, state, grids, id, state.godConfig?.godStatus ?? state.godStatus ?? null);
  if (state) {
    const tiles = gateStrip ? gatehouseSiteTiles(grids, state, x, y, state.buildRotation ?? 0)
      : waterSide ? constructionTiles(type, x, y) : stamps.flatMap((part) => part.tiles);
    refreshCitizenRoutingOfGrid(state, Math.min(...tiles.map((t) => t.x)) - 1, Math.min(...tiles.map((t) => t.y)) - 1,
      Math.max(...tiles.map((t) => t.x)) + 1, Math.max(...tiles.map((t) => t.y)) + 1);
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
  if (type === BuildingType.FerryLanding) linkFerryLanding(state, grids, id);
  registerMonumentSite(state, type, id, models);
  if (type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk) obeliskCreate(state, id);
  if (type === BuildingType.SunTemple) resetSunTempleSpots(state);
  if (spotGroupOf(type)) resetMonumentSpots(state, spotGroupOf(type));
  if (pyramid) registerPyramidSite(state, id, pyramid);
  if (type !== BuildingType.TriumphalArch) finishConstruction(state, cost);
  return { ok: true, reason: null, id, cost };
}

/**
 * Checks one road tile: it must be inside the margin, hold no building and have no blocking terrain.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when a road may be laid on the tile
 */
export function canPlaceRoadTile(grids, x, y) {
  const last = MAP_SIDE - MAP_MARGIN;
  if (x < MAP_MARGIN || y < MAP_MARGIN || x >= last || y >= last) return false;
  const index = gridIndex(x, y);
  if (grids.buildingIds[index] !== 0) return false;
  const blocking = grids.terrain[index] & ROAD_BLOCKING_TERRAIN;
  if ((blocking & TERRAIN_CANAL) !== 0) return (blocking & ~TERRAIN_CANAL) === 0 && roadUnderCanal(grids, index);
  return blocking === 0;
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
 * Recomputes the road images of the road tiles in a rectangle (native MapRefreshRoadRegion): each road tile
 * gets its neighbour-based image and the draw flag. Tiles with a building or no road are left alone.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {object | null} context game context for the road image groups
 * @param {number} left first column
 * @param {number} top first row
 * @param {number} right last column
 * @param {number} bottom last row
 * @returns {void}
 */
export function refreshRoadRegion(grids, context, left, top, right, bottom, state = null) {
  for (let y = Math.max(0, top); y <= Math.min(MAP_SIDE - 1, bottom); y++) {
    for (let x = Math.max(0, left); x <= Math.min(MAP_SIDE - 1, right); x++) {
      const index = gridIndex(x, y);
      if ((grids.terrain[index] & (TERRAIN_ROAD | TERRAIN_SUBMERGED_ROAD)) === 0) continue;
      if (grids.buildingIds[index] !== 0) continue;
      const image = (grids.terrain[index] & TERRAIN_CANAL) !== 0
        ? bridgeImageAt(grids, state, context, index)
        : roadImage(context, grids, x, y);
      if (image !== 0) grids.images[index] = image;
      grids.edges[index] |= DRAW_TILE_FLAG;
    }
  }
}

/**
 * Lays a road from (x0, y0) to (x1, y1) along an L-shaped route: first along the row to the end
 * column, then along that column to the end row. Tiles that cannot take a road are skipped, and the cost
 * is charged per laid tile. The city screen does not use it: its taps and drags lay the native route of
 * constructionDrag.js (plannedRoute) through placeRoadTiles.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state from createCityState (city, onEvent)
 * @param {number} x0 start column
 * @param {number} y0 start row
 * @param {number} x1 end column
 * @param {number} y1 end row
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @param {object | null} [context] game context with imageTags and runtimeImages; without it the road images stay 0
 * @returns {{laid: number, skipped: number, cost: number}} counts of laid and skipped tiles and the charge
 */
export function placeRoadLine(grids, state, x0, y0, x1, y1, models, context = null) {
  const route = [];
  const step = x1 >= x0 ? 1 : -1;
  for (let x = x0; x !== x1 + step; x += step) route.push({ x, y: y0 });
  const vstep = y1 >= y0 ? 1 : -1;
  for (let y = y0 + vstep; y !== y1 + vstep; y += vstep) route.push({ x: x1, y });
  return placeRoadTiles(grids, state, route, models, context);
}

/**
 * Lays a road on the given tiles in order (the route of a drag, or the L route of placeRoadLine). Tiles that
 * cannot take a road are skipped. Like the native MapSetRoadTile, a tile counts only when it had no road yet, and its
 * footprint byte loses bit 16; the cost is the native count times the road cost, the road images around the tiles
 * are refreshed, and the undo is armed even when nothing was laid (native GameUndoFinishBuild after the commit).
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state from createCityState (city, onEvent)
 * @param {Array<{x: number, y: number}>} route tiles to lay, in order
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @param {object | null} [context] game context with imageTags and runtimeImages; without it the road images stay 0
 * @returns {{laid: number, skipped: number, cost: number}} counts of laid and skipped tiles and the charge
 */
export function placeRoadTiles(grids, state, route, models, context = null) {
  const unit = models?.[BuildingType.Road]?.cost ?? 0;
  let laid = 0;
  let touched = 0;
  let skipped = 0;
  let left = MAP_SIDE;
  let top = MAP_SIDE;
  let right = -1;
  let bottom = -1;
  for (const { x, y } of route) {
    if (!canPlaceRoadTile(grids, x, y)) {
      skipped++;
      continue;
    }
    const index = gridIndex(x, y);
    if ((grids.terrain[index] & TERRAIN_ROAD) === 0) laid++;
    grids.terrain[index] = (grids.terrain[index] | TERRAIN_ROAD) >>> 0;
    if (grids.footprints) grids.footprints[index] &= ROAD_CLEARED_FOOTPRINT_BITS;
    touched++;
    left = Math.min(left, x);
    top = Math.min(top, y);
    right = Math.max(right, x);
    bottom = Math.max(bottom, y);
  }
  if (touched > 0) refreshRoadRegion(grids, context, left - 1, top - 1, right + 1, bottom + 1, state);
  const cost = laid * unit;
  state.city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
  // Native GameUndoFinishBuild after the commit: the road can be undone for 500 ticks.
  finishConstruction(state, cost);
  return { laid, skipped, cost };
}

/**
 * Commits a road drag (native ConstructionCommit for the road tool): out of credit and an enemy near the pressed or the
 * pointer cell stop it with their warnings, a scenario entry point inside the rectangle protects it, else the route
 * tiles are laid (placeRoadTiles).
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state with city, walkers, scenarioEntries and gridStart
 * @param {{x: number, y: number}} pressed pressed cell in grid tiles
 * @param {{x: number, y: number}} pointer cell under the pointer in grid tiles
 * @param {Array<{x: number, y: number}>} route route tiles to lay
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @param {object | null} [context] game context for the road images
 * @returns {{laid: number, skipped: number, cost: number} | null} the placement, or null when the commit was refused
 */
export function commitRoad(grids, state, pressed, pointer, route, models, context = null) {
  if (state.city.treasury <= CREDIT_LIMIT) {
    postCityWarning(state, WARNING_OUT_OF_CREDIT);
    return null;
  }
  const first = mapTileOfGrid(pressed.x, pressed.y, state.gridStart);
  const last = mapTileOfGrid(pointer.x, pointer.y, state.gridStart);
  if (enemyNearBuildingSite(state, first.x, first.y, last.x, last.y)) {
    postCityWarning(state, WARNING_TOO_CLOSE_ENEMY);
    return null;
  }
  if (areaHasEntryPoint(state.scenarioEntries, first.x, first.y, last.x, last.y)) {
    postCityWarning(state, WARNING_BREEDING_GROUNDS_PROTECTED);
    return null;
  }
  return placeRoadTiles(grids, state, route, models, context);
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

/**
 * Clears the land of a rectangle like the native ClearLand tool (ConstructionDemolish): trees, rubble, roads,
 * gardens, walls and similar tiles lose their content; a building is demolished whole with its multi-part chain,
 * its footprint emptied and its record marked deleted by the player; rock, elevation, marshland, dunes, water,
 * monuments and protected buildings are left alone. Each cleared tile or demolished building counts once, and
 * the cost is that count times the ClearLand model cost, charged to the treasury.
 * Cleared tiles take the ground image from context.groundImage(grids, x, y) when given, else 0; the surface passes of
 * the native tail then draw the rectangle again (empty ground, meadow, marsh, floodplain, channels, roads, rubble,
 * gardens, paved squares, venues, walls and the water shore). A demolished record releases its storage slot, its repair
 * slot and its ferry queue, a pyramid its complex temple and entry tile. The drag preview is counted apart
 * (demolitionPreviewCount) without marking records, so the reservation release and the terrain restore that open the
 * native call have nothing to undo here.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state from createCityState (buildings, city, onEvent)
 * @param {number} x1 first corner column
 * @param {number} y1 first corner row
 * @param {number} x2 second corner column
 * @param {number} y2 second corner row
 * @param {{models?: Object, roadContext?: object | null, groundImage?: (grids: Object, x: number, y: number) => number}} [context]
 *   building models for the clear cost, the game context for road images and the ground image restore
 * @returns {number} the cost charged for the cleared tiles and demolished buildings
 */
export function clearLandArea(grids, state, x1, y1, x2, y2, context = {}) {
  const left = Math.max(0, Math.min(x1, x2));
  const right = Math.min(MAP_SIDE - 1, Math.max(x1, x2));
  const top = Math.max(0, Math.min(y1, y2));
  const bottom = Math.min(MAP_SIDE - 1, Math.max(y1, y2));
  const groundImage = context?.groundImage ?? null;
  const answers = context?.answers ?? {};
  let count = 0;
  // Native radius: a cleared building, road or canal tile also redraws the groundwater around the rectangle.
  let radius = 0;
  for (let y = top; y <= bottom; y++) {
    for (let x = left; x <= right; x++) {
      const index = gridIndex(x, y);
      const flags = grids.terrain[index];
      const masked = (flags & ~TERRAIN_NOT_CLEAR_BITS) >>> 0;
      if ((masked & (TERRAIN_ROCK | TERRAIN_ELEVATION | TERRAIN_MARSHLAND | TERRAIN_DUNE)) !== 0) continue;
      const id = grids.buildingIds[index];
      const siteBuilding = id && (flags & TERRAIN_MONUMENT_SITE) !== 0 &&
        (state.buildings[id]?.buildingType === BuildingType.AlexandriaLibrary || state.buildings[id]?.buildingType === BuildingType.SunTemple);
      const widens = (masked & (TERRAIN_BUILDING | TERRAIN_ROAD | TERRAIN_CANAL)) !== 0;
      if ((masked & (TERRAIN_BUILDING | TERRAIN_MONUMENT_FLOOR)) !== 0 || siteBuilding) {
        const demolished = demolishBuildingAt(state, id, answers);
        if (widens && (!id || demolished > 0)) radius = DEMOLITION_RADIUS;
        count += demolished;
        continue;
      }
      if ((masked & TERRAIN_CANAL) === 0 && (masked & TERRAIN_WATER) !== 0) {
        // Native water branch: a bridge with walkers on it stays, and a confirmed bridge is removed whole.
        if (bridgeCountOccupants(grids, index) >= 1) {
          postCityWarning(state, WARNING_BRIDGE_WITH_PEOPLE);
          continue;
        }
        if (answers.line === 1) {
          bridgeMarkOrRemove(grids, index, false);
          count++;
        }
        if (widens) radius = DEMOLITION_RADIUS;
        continue;
      }
      if (masked === 0) continue;
      if (widens) radius = DEMOLITION_RADIUS;
      grids.terrain[index] = (flags & TERRAIN_KEPT_ON_CLEAR) >>> 0;
      if ((masked & TERRAIN_CANAL) !== 0 && grids.canalWater) {
        // Native canal branch: the water byte is cleared and the neighbours that ran into this tile turn back.
        const water = grids.canalWater;
        water[index] = 0;
        if (water[index - MAP_SIDE] === 5) water[index - MAP_SIDE] = 1;
        if (water[index + 1] === 6) water[index + 1] = 2;
        if (water[index + MAP_SIDE] === 5) water[index + MAP_SIDE] = 3;
        if (water[index - 1] === 6) water[index - 1] = 4;
      }
      if ((masked & TERRAIN_CANAL) === 0) {
        grids.footprints[index] &= FOOTPRINT_KEPT_ON_CLEAR;
        grids.edges[index] |= DRAW_TILE_FLAG;
        grids.images[index] = groundImage ? groundImage(grids, x, y) : 0;
      }
      count++;
    }
  }
  // Native ConstructionDemolish refresh order: the empty ground of the rectangle, the groundwater around it, meadow,
  // marshland and floodplain, then channels and roads, rubble, gardens and paved squares, venues, walls and the shore.
  const rect = { left, top, right, bottom };
  const surface = context?.roadContext ?? null;
  const orientation = grids.orientation ?? 0;
  const sweep = sweepOfState(state);
  const lists = state.flood?.lists ?? state.floodLists;
  refreshEmptyGround(grids, surface, orientation, lists, state, rect);
  if (radius !== 0) {
    // MapRefreshEmptyRegion without the exact rectangle widens the region by one tile more.
    const outer = { left: left - radius - 1, top: top - radius - 1, right: right + radius + 1, bottom: bottom + radius + 1 };
    refreshEmptyGround(grids, surface, orientation, lists, state, outer, true);
  }
  refreshMeadowImages(grids, surface, rect);
  refreshMarshImages(grids, surface, orientation, rect, sweep);
  refreshFloodplainImages(grids, surface, lists, sweep, rect);
  const origin = state.mapOrigin ?? 0;
  const topLeft = mapTileOfGrid(left, top, state.gridStart ?? origin);
  const bottomRight = mapTileOfGrid(right, bottom, state.gridStart ?? origin);
  refreshChannelRegion(state, topLeft.x, topLeft.y, bottomRight.x, bottomRight.y, grids);
  refreshRoadRegion(grids, surface, left - 1, top - 1, right + 1, bottom + 1, state);
  refreshRubbleImages(grids, surface, rect);
  refreshGardenImages(grids, surface, orientation);
  refreshPavedImages(grids, surface, orientation, state.buildings, BuildingType.Roadblock);
  // Native venue loop between the paved and the wall refresh: the venues lay their stage and plaza tiles again.
  context?.republishVenues?.(state);
  refreshWallRegion(state, topLeft.x, topLeft.y, Math.max(bottomRight.x - topLeft.x + 1, bottomRight.y - topLeft.y + 1) + 2, grids);
  refreshWaterShoreImages(grids, surface, orientation, state.flood?.lists, rect, sweep);
  // Native ConstructionDemolish tail: the water, citizen, noncitizen and wall routing are built again over the map.
  if (grids.floodDepth) buildFloodDepth(state);
  if (grids.citizenRouting) buildCitizenRouting(state);
  else refreshCitizenRoutingOfGrid(state, left - 1, top - 1, right + 1, bottom + 1);
  if (grids.noncitizenRouting) buildNoncitizenRouting(state);
  if (grids.wallRouting) buildWallRouting(state);
  // A demolition run after a question is not charged (native DemolitionConfirm* call ConstructionDemolish alone).
  if (context?.charge === false) return 0;
  const unit = context?.models?.[BuildingType.ClearLand]?.cost ?? 0;
  const cost = count * unit;
  state.placementCost = cost;
  state.city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
  return cost;
}

/**
 * Count of a demolition preview (native ConstructionDemolish with preview set): each building that clear land may take
 * counts once, the monuments, forts and temple complexes included, and each canal or other clearable tile counts; water
 * does not count. Not ported: the complex temple segment and entry tile that a native pyramid preview adds.
 * @param {Object} grids grid object { buildingIds, terrain }
 * @param {Object} state city state with buildings
 * @param {number} x1 first corner column
 * @param {number} y1 first corner row
 * @param {number} x2 second corner column
 * @param {number} y2 second corner row
 * @returns {number} the native placed count of the preview
 */
export function demolitionPreviewCount(grids, state, x1, y1, x2, y2) {
  const left = Math.max(0, Math.min(x1, x2));
  const right = Math.min(MAP_SIDE - 1, Math.max(x1, x2));
  const top = Math.max(0, Math.min(y1, y2));
  const bottom = Math.min(MAP_SIDE - 1, Math.max(y1, y2));
  const seen = new Set();
  let count = 0;
  for (let y = top; y <= bottom; y++) {
    for (let x = left; x <= right; x++) {
      const index = gridIndex(x, y);
      const flags = grids.terrain[index];
      const masked = (flags & ~TERRAIN_NOT_CLEAR_BITS) >>> 0;
      if ((masked & (TERRAIN_ROCK | TERRAIN_ELEVATION | TERRAIN_MARSHLAND | TERRAIN_DUNE)) !== 0) continue;
      const id = grids.buildingIds[index];
      const type = state?.buildings?.[id]?.buildingType;
      const siteBuilding = id && (flags & TERRAIN_MONUMENT_SITE) !== 0 &&
        (type === BuildingType.AlexandriaLibrary || type === BuildingType.SunTemple);
      if ((masked & (TERRAIN_BUILDING | TERRAIN_MONUMENT_FLOOR)) !== 0 || siteBuilding) {
        const record = state?.buildings?.[id];
        if (!id || !record || PRESERVED_DEMOLITION_TYPES.has(type) || record.state === BuildingState.DeletedByPlayer || seen.has(id)) continue;
        seen.add(id);
        // The native preview marks the part chain deleted too, so its other parts do not count again.
        for (const link of ["prevPartBuildingId", "nextPartBuildingId"]) {
          let node = id;
          for (let step = 0; step < MAX_PART_CHAIN; step++) {
            node = state.buildings[node]?.[link] ?? 0;
            if (node <= 0) break;
            seen.add(node);
          }
        }
        count++;
        continue;
      }
      if ((masked & TERRAIN_CANAL) !== 0) count++;
      else if ((masked & TERRAIN_WATER) === 0 && masked !== 0) count++;
    }
  }
  return count;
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
 * Demolishes the building of one grid id for clear land (the building branch of native ConstructionDemolish): its storage
 * record and its shipyard repair slot are released, the people of a house leave as a displaced group, a gatherer's walker
 * count is cleared, the record and its part chain are marked deleted by the player and the demolition sound is asked
 * for. The tiles stay until the lifecycle tick frees the record (stepLifecycle). Protected types, monuments, forts and
 * temple complexes are demolished only when their question was answered (answers.sensitive, classes and pair); a confirmed
 * fort takes the undo away and a pyramid also clears its complex temple segment and its entry tile.
 * @param {Object} state city state with the buildings, storages, repairQueue, cities, currentCity and soundEffect (optional)
 * @param {number} id building record index from the buildingIds grid (0 for none)
 * @param {{sensitive?: number, classes?: number, pair?: number}} [answers] answers of the demolition questions (1 for yes)
 * @returns {number} the native placed count the demolition adds
 */
function demolishBuildingAt(state, id, answers = {}) {
  if (!id) return 0;
  const record = state.buildings[id];
  if (!record || PRESERVED_DEMOLITION_TYPES.has(record.buildingType) || record.state === BuildingState.DeletedByPlayer) return 0;
  const fort = record.buildingType === BuildingType.Fort || record.buildingType === BuildingType.FortGround;
  if (fort && answers.pair !== 1) return 0;
  if (isMonumentType(record.buildingType) && answers.sensitive !== 1) return 0;
  if (needsComplexConfirmation(record.buildingType) && answers.classes !== 1) return 0;
  if (fort) dropUndo(state);
  let count = 0;
  if (record.buildingType === BuildingType.Pyramid) {
    count += pyramidClearComplexTemple(state, id);
    count += pyramidDeleteEntryTile(state, id);
  }
  const storage = record.storageId ?? 0;
  if (storage && state.storages?.[storage]) state.storages[storage].inUse = 0;
  const repair = record.repairQueueId ?? 0;
  if (repair && state.repairQueue?.[repair - 1]) state.repairQueue[repair - 1].active = 0;
  // Native: the landing's queue stops at once; the partner loses its link when the record is removed (releaseBuildingLinks).
  const ferryQueue = record.ferryQueueId ?? 0;
  if (ferryQueue && state.ferryQueues?.[ferryQueue]) state.ferryQueues[ferryQueue].state = 0;
  if ((record.houseSize ?? 0) !== 0 && (record.housePopulation ?? 0) !== 0) {
    spawnDisplacedWalker(state, state.currentCity ?? 0, record.x, record.y, record.housePopulation);
    record.housePopulation = 0;
  }
  if (GATHERER_TYPES.has(record.buildingType)) record.assignedWalkerCount = 0;
  if (record.state !== BuildingState.DeletedByPlayer) {
    count++;
    captureUndoBuilding(state, id);
  }
  record.state = BuildingState.DeletedByPlayer;
  state.soundEffect?.(state, DEMOLITION_SOUND);
  record.demolitionMarked = true;
  markPartChain(state, id, "prevPartBuildingId");
  markPartChain(state, id, "nextPartBuildingId");
  return count;
}
