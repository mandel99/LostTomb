/**
 * Native routing terrain grids of the city: the citizen routing class per tile (state.grids.citizenRouting, an Int8Array
 * with the native byte values; -1 is blocked, 0 a road, 1 and above the costs of open ground).
 *
 * Original owners: game/scenario/SceneRouting.c (MapRoutingUpdateCitizenRect, MapRoutingInitializeCitizen).
 *
 * Done: the full citizen cost table of MapRoutingUpdateCitizenRect for each tile, the whole-map initialisation and the
 * rectangle refresh that construction and clearing call.
 * The wall routing grid (state.grids.wallRouting, MapRoutingInitializeWalls) is built at attach time and not refreshed,
 * as the native init step is not repeated.
 * A flood tile that is not floodplain (a flood list tile, farmTypes.js inactiveFloodTiles) takes its cost from its
 * floodplain edge image; a building tile without a building record is cleared to plain ground and keeps its previous
 * citizen cost, as the native does. The noncitizen grid (state.grids.noncitizenRouting) is in this file too. The water
 * routing grid is floodDepth.js.
 * The water-lift cost tells the axis of the lift in the view: only a canal that comes from that axis crosses it (constructionDrag.js).
 */
import { MAP_SIDE, mapTileOfGrid } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { buildFloodDepth } from "./floodDepth.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { groupRuntimeId } from "./buildingImages.js";

/** Terrain flags used by the citizen cost table (native TerrainFlags.h, decimal values). */
const FLAG_TREE = 1;
const FLAG_ROCK = 2;
const FLAG_WATER = 4;
const FLAG_BUILDING = 8;
const FLAG_SHRUB = 16;
const FLAG_GARDEN = 32;
const FLAG_ROAD = 64;
const FLAG_CANAL = 256;
const FLAG_ACCESS_RAMP = 1024;
const FLAG_MEADOW = 2048;
const FLAG_RUBBLE = 4096;
const FLAG_GATEHOUSE = 32768;
const FLAG_FLOODPLAIN = 65536;
const FLAG_MARSHLAND = 262144;
const FLAG_OUTSIDE_MAP = 524288;
const FLAG_DUNE = 33554432;
const FLAG_MONUMENT_SITE = 268435456;
const FLAG_MONUMENT_FLOOR = 1073741824;
/** Native TerrainMaskNotClearOrFloodplain: the flags that make a clear tile unroutable, with the floodplain flag. */
const MASK_NOT_CLEAR_OR_FLOODPLAIN = 4009744255;

/** Terrain flag of a wall tile (TerrainFlagWall) and of a gatehouse tile (TerrainFlagGatehouse). */
const FLAG_WALL = 16384;
const FLAG_GATE = 32768;
/** Native wall neighbour mask (49152): a neighbour that is a wall or a gatehouse. */
const WALL_NEIGHBOUR_MASK = 49152;
/** Wall neighbour offsets per city orientation / 2: three grid steps each (native MapRoutingInitializeWalls). */
const WALL_NEIGHBOURS = Object.freeze([
  Object.freeze([228, 229, 1]), Object.freeze([228, 227, -1]),
  Object.freeze([-228, -229, -1]), Object.freeze([-228, -227, 1]),
]);
/** Wall routing value of a passable wall tile (the wall grid holds 0 there and -1 elsewhere). */
const WALL_PASSABLE = 0;

/** Citizen costs (native byte values as signed bytes). */
const COST_BLOCKED = -1;
const COST_ROAD = 0;
const COST_RAMP = 2;
const COST_RUBBLE = 2;
const COST_OPEN = 4;
const COST_MONUMENT_SITE = 5;
const COST_FORT_GROUND = 6;
const COST_FESTIVAL = 4;
const COST_WATER_LIFT_EVEN = -6;
const COST_WATER_LIFT_ODD = -4;
/** Citizen cost of a flood tile whose edge image is a crossing piece (native 251 as a signed byte). */
const COST_FLOOD_CROSSING = -5;
/** Floodplain edge image offsets below which a flood tile is open ground (native image < 48). */
const FLOOD_OPEN_IMAGES = 48;
/** Floodplain edge image offsets of the crossing pieces (native 48, 50, 52 and 54). */
const FLOOD_CROSSING_IMAGES = new Set([48, 50, 52, 54]);
/** Noncitizen cost of a cleared building tile (native 4). */
const NONCITIZEN_CLEARED = 4;
/** Edge byte of a cleared building tile (native 64, the draw-tile flag). */
const CLEARED_EDGE = 64;
/** Footprint bits a cleared building tile keeps (native & 240). */
const CLEARED_FOOTPRINT_BITS = 240;
/** Image group of the plain ground a cleared building tile takes (native ImageGroupNone). */
const PLAIN_GROUND_GROUP = 0;

/**
 * Converts a byte to its signed value.
 * @param {number} value byte value
 * @returns {number} the value in -128 to 127
 */
function signedByte(value) {
  return ((value & 255) << 24) >> 24;
}

/**
 * Citizen cost of a building tile (the switch of MapRoutingUpdateCitizenRect).
 * @param {Object} state city state with buildings
 * @param {number} id building id stored in the grid
 * @param {number} index grid index (unused by the table, kept for the caller's clarity)
 * @returns {number} the signed cost byte
 */
function buildingCost(state, id, index) {
  void index;
  const b = state.buildings?.[id];
  if (!b) return COST_BLOCKED;
  switch (b.buildingType) {
    case BuildingType.Roadblock:
    case BuildingType.PyramidEntryTile:
    case BuildingType.FerryLanding:
      return COST_ROAD;
    case BuildingType.FortGround:
      return COST_FORT_GROUND;
    case BuildingType.FestivalSquare:
      return COST_FESTIVAL;
    case BuildingType.WaterLift:
      return (((b.orientation ?? 0) - Math.floor((state.mapOrientation ?? 0) / 2)) & 1) !== 0
        ? COST_WATER_LIFT_ODD : COST_WATER_LIFT_EVEN;
    default:
      return COST_BLOCKED;
  }
}

/**
 * Citizen routing cost of one tile (the per-tile branch order of MapRoutingUpdateCitizenRect).
 * @param {Object} state city state with grids (terrain, buildingIds, images, imageBases) and buildings
 * @param {number} index grid index
 * @param {Set<number>} [floodObjects] grid indexes of the non-floodplain flood tiles (inactiveFloodTiles)
 * @returns {number|null} the signed cost, or null when the tile keeps its previous cost (a building tile without a record)
 */
export function citizenCostAt(state, index, floodObjects = inactiveFloodTiles(state)) {
  const grids = state.grids;
  const flags = grids.terrain[index];
  if ((flags & FLAG_OUTSIDE_MAP) !== 0 || (flags & (FLAG_WATER | FLAG_FLOODPLAIN)) === (FLAG_WATER | FLAG_FLOODPLAIN)) {
    return COST_BLOCKED;
  }
  if ((flags & (FLAG_ROAD | FLAG_MONUMENT_FLOOR)) !== 0) return COST_ROAD;
  if ((flags & FLAG_ACCESS_RAMP) !== 0) return COST_RAMP;
  if ((flags & FLAG_MONUMENT_SITE) !== 0) return COST_MONUMENT_SITE;
  if ((flags & (FLAG_BUILDING | FLAG_GATEHOUSE)) !== 0) {
    const id = grids.buildingIds[index];
    if (id === 0) return null;
    return buildingCost(state, id, index);
  }
  if ((flags & FLAG_CANAL) !== 0) return COST_OPEN;
  if (floodObjects.has(index)) {
    const image = grids.images[index] - (grids.imageBases?.floodplainEdge ?? Number.NaN);
    if (image < FLOOD_OPEN_IMAGES) return COST_OPEN;
    return FLOOD_CROSSING_IMAGES.has(image) ? COST_FLOOD_CROSSING : COST_BLOCKED;
  }
  if ((flags & (FLAG_TREE | FLAG_SHRUB | FLAG_FLOODPLAIN | FLAG_MARSHLAND | FLAG_DUNE)) !== 0) return COST_OPEN;
  if ((flags & FLAG_RUBBLE) !== 0) return COST_RUBBLE;
  return (flags & MASK_NOT_CLEAR_OR_FLOODPLAIN) !== 0 ? COST_BLOCKED : COST_OPEN;
}

/**
 * Whether a tile is a water road without a bridge piece (native updateLinks test: water and road flags, no floodplain,
 * and tileDirection 0). The bridge piece is grids.tileDirection, which the renderer holds; a missing grid counts as 0.
 * @param {Object} grids city grids with terrain and the optional tileDirection
 * @param {number} index grid index of the tile
 * @returns {boolean} true when the road flag of the tile is cleared by the link update
 */
function waterRoadWithoutBridge(grids, index) {
  const flags = grids.terrain[index];
  if ((flags & (FLAG_WATER | FLAG_ROAD | FLAG_FLOODPLAIN)) !== (FLAG_WATER | FLAG_ROAD)) return false;
  return (grids.tileDirection?.[index] ?? 0) === 0;
}

/** Ferry link update that ferry.js registers (it cannot be imported here: ferry.js reaches this module through walkers.js). */
let ferryLinkUpdate = null;

/**
 * Registers the ferry link step that the updateLinks refresh runs after the cost pass (native SceneRouting ferry loop).
 * @param {(state: Object, grids: Object) => void} update the step
 * @returns {void}
 */
export function registerFerryLinkUpdate(update) {
  ferryLinkUpdate = update;
}

/**
 * Clears a building tile that has no building record (the native branch of MapRoutingUpdateCitizenRect): the building
 * flag goes, the tile is plain ground for the noncitizens, takes a plain ground picture and an empty footprint, and
 * the cleared count grows. The citizen cost of the tile is left as it was.
 * @param {Object} state city state with grids and the image context (evolveContext.imageContext)
 * @param {number} index grid index of the tile
 * @returns {void}
 */
function clearBuildingWithoutRecord(state, index) {
  const grids = state.grids;
  grids.terrain[index] &= ~FLAG_BUILDING;
  if (grids.noncitizenRouting) grids.noncitizenRouting[index] = NONCITIZEN_CLEARED;
  const base = groupRuntimeId(state.evolveContext?.imageContext ?? null, PLAIN_GROUND_GROUP) ?? 0;
  if (grids.images) grids.images[index] = ((grids.random?.[index] ?? 0) & 7) + base;
  if (grids.edges) grids.edges[index] = CLEARED_EDGE;
  if (grids.footprints) grids.footprints[index] &= CLEARED_FOOTPRINT_BITS;
  state.buildingsWithoutIdCleared = (state.buildingsWithoutIdCleared ?? 0) + 1;
}

/**
 * Refreshes the citizen routing cost of a rectangle of the map (native MapRoutingUpdateCitizenRect). With updateLinks
 * 1, a water tile with a road flag and no bridge piece (grids.tileDirection 0, native tileDirection) loses its road
 * flag before its cost is taken, and the registered ferry step updates the landing crossings afterwards (ferry.js updateFerryLinks). The rectangle is clipped to the map; the grid is created on first use.
 * @param {Object} state city state with grids (terrain, buildingIds), buildings, mapOrigin, mapWidth, mapHeight
 * @param {number} x1 left column
 * @param {number} y1 top row
 * @param {number} x2 right column
 * @param {number} y2 bottom row
 * @param {number} [updateLinks=0] 1 to clear the road flag of bridge-less water roads (native updateLinks)
 * @returns {void}
 */
export function updateCitizenRect(state, x1, y1, x2, y2, updateLinks = 0) {
  const grids = state.grids;
  if (!grids?.terrain || !grids.buildingIds) return;
  if (!grids.citizenRouting || grids.citizenRouting.length !== grids.terrain.length) {
    grids.citizenRouting = new Int8Array(grids.terrain.length).fill(COST_BLOCKED);
  }
  const origin = state.mapOrigin ?? 0;
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const left = Math.max(0, x1);
  const top = Math.max(0, y1);
  const right = Math.min(width - 1, x2);
  const bottom = Math.min(height - 1, y2);
  const floodObjects = inactiveFloodTiles(state);
  for (let y = top; y <= bottom; y += 1) {
    for (let x = left; x <= right; x += 1) {
      const index = origin + y * MAP_SIDE + x;
      if (updateLinks !== 0 && waterRoadWithoutBridge(grids, index)) {
        grids.terrain[index] &= ~FLAG_ROAD;
      }
      const cost = citizenCostAt(state, index, floodObjects);
      if (cost !== null) grids.citizenRouting[index] = signedByte(cost);
      else clearBuildingWithoutRecord(state, index);
    }
  }
  if (updateLinks !== 0 && ferryLinkUpdate) ferryLinkUpdate(state, grids);
}

/**
 * Whether a citizen routing value lets a walker step onto the tile (native RoutingTileIsEnterable): costs 0 to 4,
 * the -3 class, and a rubble tile of class -1.
 * @param {number} value signed citizen routing byte
 * @param {number} flags terrain flags of the tile
 * @returns {boolean} true when the walker may enter the tile
 */
export function citizenRouteEnterable(value, flags) {
  if (value >= 5) return false;
  return value >= 0 || value === -3 || (value === -1 && (flags & FLAG_RUBBLE) !== 0);
}

/**
 * Builds the wall routing grid (native MapRoutingInitializeWalls): a wall tile whose three inner neighbours on the city
 * orientation's side are walls or gatehouses is passable (0), a gatehouse tile is passable, all else is -1. Stored as
 * state.grids.wallRouting.
 * @param {Object} state city state with grids (terrain), mapOrientation, mapOrigin, mapWidth, mapHeight
 * @returns {Int8Array} the wall routing grid
 */
export function buildWallRouting(state) {
  const grids = state.grids;
  const terrain = grids.terrain;
  const walls = new Int8Array(terrain.length).fill(-1);
  const origin = state.mapOrigin ?? 0;
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const orientation = state.mapOrientation ?? 0;
  const sides = orientation % 2 === 0 && orientation >= 0 && orientation <= 6 ? WALL_NEIGHBOURS[orientation / 2] : null;
  for (let y = 0; y < height; y += 1) {
    for (let x = 0; x < width; x += 1) {
      const tile = origin + y * MAP_SIDE + x;
      const flags = terrain[tile];
      if ((flags & FLAG_WALL) !== 0) {
        if (!sides) continue;
        let count = 0;
        for (let n = 0; n < 3; n += 1) {
          if ((terrain[tile + sides[n]] & WALL_NEIGHBOUR_MASK) !== 0) count += 1;
        }
        if (count === 3) walls[tile] = WALL_PASSABLE;
      } else if ((flags & FLAG_GATE) !== 0) {
        walls[tile] = WALL_PASSABLE;
      }
    }
  }
  grids.wallRouting = walls;
  return walls;
}

/** Noncitizen routing values (native NoncitizenRoutingValue); 4 is the gatehouse and 5 the fort cost. */
const NONCITIZEN_BLOCKED = -1;
const NONCITIZEN_GATEHOUSE = 4;
const NONCITIZEN_RAMP = 2;
const NONCITIZEN_WALL = 3;
const NONCITIZEN_FORT = 5;
/** Native noncitizen mask 33816593: dune, marshland, shrub and tree tiles cost 0. */
const NONCITIZEN_OPEN_MASK = 33816593;
/** Native TerrainMaskNotClear: the flags that make a tile unroutable for the noncitizens. The floodplain flag is not one of
 * them, so a dry floodplain tile is open ground for animals and enemies. */
const MASK_NOT_CLEAR = 4009678719;
/** Building types that block a noncitizen walker (native NoncitizenBlockedBuildingType). */
const NONCITIZEN_BLOCKED_TYPES = new Set([
  "NativeHut", "NativeMeeting", "NativeCrops", "BurningRuin", "FerryLanding", "Pyramid", "SmallObelisk",
  "LargeObelisk", "Sphinx", "SunTemple", "PyramidEntryTile", "Mausoleum", "AlexandriaLibrary", "Caesareum",
  "Lighthouse", "SmallRoyalTomb", "AbuSimbel", "MediumRoyalTomb", "LargeRoyalTomb", "GrandRoyalTomb",
].map((name) => BuildingType[name]).filter((type) => type !== undefined));

/**
 * Noncitizen cost of a building tile (the building branch of NoncitizenRoutingValue).
 * @param {Object} state city state with buildings
 * @param {number} id building id stored in the grid (0 when the tile has no record)
 * @returns {number} the signed cost byte
 */
function noncitizenBuildingCost(state, id) {
  const type = state.buildings?.[id]?.buildingType ?? 0;
  if (type === BuildingType.StorageYard) return 1;
  if (type === BuildingType.GatehouseUp) return NONCITIZEN_GATEHOUSE;
  if (NONCITIZEN_BLOCKED_TYPES.has(type)) return NONCITIZEN_BLOCKED;
  if (type === BuildingType.Fort) return NONCITIZEN_FORT;
  if (type === BuildingType.FortGround) return 0;
  return 1;
}

/**
 * Noncitizen routing value of one tile (the branch order of NoncitizenRoutingValue: enemies and animals).
 * @param {Object} state city state with grids (terrain, buildingIds) and buildings
 * @param {number} index grid index
 * @returns {number} the signed cost byte
 */
export function noncitizenCostAt(state, index) {
  const grids = state.grids;
  const flags = grids.terrain[index];
  if ((flags & FLAG_OUTSIDE_MAP) !== 0 || (flags & (FLAG_WATER | FLAG_FLOODPLAIN)) === (FLAG_WATER | FLAG_FLOODPLAIN)) {
    return NONCITIZEN_BLOCKED;
  }
  if ((flags & FLAG_GATEHOUSE) !== 0) return NONCITIZEN_GATEHOUSE;
  if ((flags & (FLAG_ROAD | FLAG_MONUMENT_FLOOR)) !== 0) return 0;
  if ((flags & FLAG_GARDEN) !== 0) return 0;
  if ((flags & FLAG_ACCESS_RAMP) !== 0) return NONCITIZEN_RAMP;
  if ((flags & FLAG_BUILDING) !== 0) return noncitizenBuildingCost(state, grids.buildingIds[index] ?? 0);
  if ((flags & FLAG_CANAL) !== 0) return 0;
  if ((flags & FLAG_WALL) !== 0) return NONCITIZEN_WALL;
  if ((flags & NONCITIZEN_OPEN_MASK) !== 0) return 0;
  if ((flags & FLAG_RUBBLE) !== 0) return 0;
  return (flags & MASK_NOT_CLEAR) !== 0 ? NONCITIZEN_BLOCKED : 0;
}

/**
 * Refreshes the noncitizen routing grid over a rectangle of the map (native MapRoutingUpdateLandNoncitizenRect).
 * The rectangle is clipped to the map; the grid is created on first use.
 * @param {Object} state city state with grids (terrain, buildingIds), buildings, mapOrigin, mapWidth, mapHeight
 * @param {number} x1 left column
 * @param {number} y1 top row
 * @param {number} x2 right column
 * @param {number} y2 bottom row
 * @returns {void}
 */
export function updateNoncitizenRect(state, x1, y1, x2, y2) {
  const grids = state.grids;
  if (!grids?.terrain || !grids.buildingIds) return;
  if (!grids.noncitizenRouting || grids.noncitizenRouting.length !== grids.terrain.length) {
    grids.noncitizenRouting = new Int8Array(grids.terrain.length).fill(NONCITIZEN_BLOCKED);
  }
  const origin = state.mapOrigin ?? 0;
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const left = Math.max(0, x1);
  const top = Math.max(0, y1);
  const right = Math.min(width - 1, x2);
  const bottom = Math.min(height - 1, y2);
  for (let y = top; y <= bottom; y += 1) {
    for (let x = left; x <= right; x += 1) {
      const index = origin + y * MAP_SIDE + x;
      grids.noncitizenRouting[index] = signedByte(noncitizenCostAt(state, index));
    }
  }
}

/**
 * Builds the whole noncitizen routing grid (native MapRoutingInitializeNoncitizen). Stored as
 * state.grids.noncitizenRouting.
 * @param {Object} state city state with grids, buildings
 * @returns {Int8Array} the noncitizen routing grid
 */
export function buildNoncitizenRouting(state) {
  const grids = state.grids;
  grids.noncitizenRouting = new Int8Array(grids.terrain.length).fill(NONCITIZEN_BLOCKED);
  updateNoncitizenRect(state, 0, 0, (state.mapWidth ?? MAP_SIDE) - 1, (state.mapHeight ?? MAP_SIDE) - 1);
  return grids.noncitizenRouting;
}

/**
 * Builds the whole citizen routing grid (native MapRoutingInitializeCitizen): every cell starts blocked, then the map is
 * refreshed. Stored as state.grids.citizenRouting.
 * @param {Object} state city state with grids, buildings
 * @returns {Int8Array} the citizen routing grid
 */
export function buildCitizenRouting(state) {
  const grids = state.grids;
  grids.citizenRouting = new Int8Array(grids.terrain.length).fill(COST_BLOCKED);
  updateCitizenRect(state, 0, 0, (state.mapWidth ?? MAP_SIDE) - 1, (state.mapHeight ?? MAP_SIDE) - 1, 1);
  return grids.citizenRouting;
}

/**
 * Builds the citizen routing grid when the city grids are present and it is not built yet. Called at attach time and
 * by the road step, because the screen assigns state.grids after the host configuration is attached.
 * @param {Object} state city state
 * @returns {boolean} true when the grid exists after the call
 */
export function ensureRoutingGrids(state) {
  const grids = state.grids;
  if (!grids?.terrain || !grids.buildingIds) return false;
  // The native order (SavedGameInitialize: water, citizen, noncitizen, walls): the ferry crossings that the citizen pass
  // lays are searched on the finished water grid.
  if (!grids.floodDepth) buildFloodDepth(state);
  if (!grids.citizenRouting) buildCitizenRouting(state);
  if (!grids.noncitizenRouting) buildNoncitizenRouting(state);
  if (!grids.wallRouting) buildWallRouting(state);
  return true;
}

/**
 * Refreshes the citizen routing grid over the rectangle around a building or a cleared area; does nothing until the
 * grid is built.
 * @param {Object} state city state
 * @param {number} x1 left column
 * @param {number} y1 top row
 * @param {number} x2 right column
 * @param {number} y2 bottom row
 * @returns {void}
 */
export function refreshCitizenRouting(state, x1, y1, x2, y2, updateLinks = 0) {
  if (state.grids?.citizenRouting) updateCitizenRect(state, x1, y1, x2, y2, updateLinks);
  if (state.grids?.noncitizenRouting) updateNoncitizenRect(state, x1, y1, x2, y2);
  // Native commit tail and demolition: MapRoutingInitializeWalls follows every citizen and noncitizen routing update.
  if (state.grids?.wallRouting) buildWallRouting(state);
}

/**
 * Refreshes the routing grids over a rectangle given in grid tiles (the columns and rows the construction code and the
 * map view use). The native rectangle refresh takes map tiles, which start at the scenario's first tile (gridStart), so
 * the corners are shifted into map tiles first; building records already hold map tiles and use refreshCitizenRouting.
 * @param {Object} state city state with gridStart
 * @param {number} x1 left grid column
 * @param {number} y1 top grid row
 * @param {number} x2 right grid column
 * @param {number} y2 bottom grid row
 * @param {number} [updateLinks=0] the native updateLinks flag
 * @returns {void}
 */
export function refreshCitizenRoutingOfGrid(state, x1, y1, x2, y2, updateLinks = 0) {
  const first = mapTileOfGrid(x1, y1, state.gridStart ?? 0);
  const last = mapTileOfGrid(x2, y2, state.gridStart ?? 0);
  refreshCitizenRouting(state, first.x, first.y, last.x, last.y, updateLinks);
}
