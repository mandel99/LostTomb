/**
 * The flood world of the city (state.flood) and the host operations its season update calls. The native flood world is
 * one global object: FloodWorldConstruct sets the settings defaults and constructs the 30 lists once; FloodsReset and
 * FloodsBuild (floodBuild.js) refill the lists, the list count and the floodplain flag whenever a map loads or rotates;
 * the calendar state and the recede counters live on.
 * Original owners: game/simulation/FloodSeasonUpdates.c (FloodWorldConstruct), FloodLists.c (FloodsReset),
 * FloodTileLive.c (the tile refreshes and MoveStranded) and game/platform/WindowsSimulation.c (the season hooks).
 *
 * Surface refresh: the native flood tile update redraws the floodplain, water, road and canal images around the tile
 * at once, before the next tile of the step changes. The tile hook does the same through state.floodRefresh, with the
 * native margins of the change; the rest of the map keeps its images. The order matters: a water tile past the edge of
 * the map and the water byte of a canal keep what the last pass over them saw, and a later tile of the same step does
 * not always reach them again.
 */
import { createFloodWorld } from "./flood.js";
import { updateCitizenRect, updateNoncitizenRect } from "./routingGrids.js";
import { WalkerState } from "./cityState.js";
import { attachToTile, detachFromTile, ensureTileChain } from "./tileChain.js";
import { buildingRegionHasWater, placeFarmGround } from "./farmOperations.js";
import { warnFoodStorage } from "./farms.js";
import { BuildingType } from "./buildMenu.js";
import { floodMoveWalkerToDryTile } from "./floodWalkers.js";

/** Map row stride of the grids. */
const ROW_STRIDE = 228;
/** Terrain flag of water (TerrainFlagWater). */
const TERRAIN_WATER = 4;
/**
 * Margins of the image passes around a changed flood tile (the rectangles of native FloodTileUpdateLive): the floodplain
 * pass before and after the tile, the water pass, and the road and canal passes. `farm` is the emptied field of a flooded
 * farm, which only runs the floodplain and water passes. A tile the water left first gives the canals around it their
 * image with water (`channelSet`, native MapUpdateChannelImages).
 * @type {Readonly<Record<string, {floodplain: number[], water: number, road: number, channelSet?: number}>>}
 */
export const FloodTileMargins = Object.freeze({
  flooded: Object.freeze({ floodplain: [1, 1], water: 2, road: 2 }),
  receded: Object.freeze({ floodplain: [2, 2], water: 2, road: 3, channelSet: 3 }),
  dry: Object.freeze({ floodplain: [0, 1], water: 1, road: 2 }),
  farm: Object.freeze({ floodplain: [2, 2], water: 2, road: 0 }),
});
/** Number of flood lists, the list count a world with no map starts at. */
const LIST_COUNT = 30;
/** The eight directions of the stranded-walker move, as steps in x and y (FloodTileLive.c MoveStranded). */
const STEP_X = Object.freeze([0, 1, 1, 1, 0, -1, -1, -1]);
const STEP_Y = Object.freeze([-1, -1, 0, 1, 1, 1, 0, -1]);
/** Neighbour offsets clockwise from north (TileAdjacency.c). */
const NEIGHBOURS = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Sub-tile units per tile of a stranded walker move (cross-country 32 per step, position 2 per step). */
const CROSS_COUNTRY_STEP = 32;
const POSITION_STEP = 2;
/** Osiris god index (religion/GodIds.h). */
const OSIRIS = 0;
/** Walker types moved off a drained tile (FloodTileLive.c StrandedType). */
const WalkerType = Object.freeze({
  TradeShip: 20, FishingBoat: 25, Transport: 77, Warship: 78, EgyptianWarship: 100, EgyptianTransport: 101,
});
const STRANDED_TYPES = new Set(Object.values(WalkerType));

/**
 * God of a temple building (BuildingGroupIndex, game/building/TypeQueries.c).
 * @param {Object} state city state with buildings
 * @param {number} id building id
 * @returns {number} god index 0..4, or -1
 */
function buildingGroupIndex(state, id) {
  switch (state.buildings[id]?.buildingType) {
    case BuildingType.TempleOsiris: case BuildingType.TempleComplexOsiris: return OSIRIS;
    case BuildingType.TempleRa: case BuildingType.TempleComplexRa: return 1;
    case BuildingType.TemplePtah: case BuildingType.TempleComplexPtah: return 2;
    case BuildingType.TempleSeth: case BuildingType.TempleComplexSeth: return 3;
    case BuildingType.TempleBast: case BuildingType.TempleComplexBast: return 4;
    default: return -1;
  }
}

/**
 * Direction of the longest run of water around a tile (FloodTileLive.c DryDirection): the eight neighbours are walked
 * twice around; the native resets the run only when it sets a new record.
 * @param {Array<number>} water eight water flags, clockwise from north
 * @returns {number} direction 0..7
 */
function dryDirection(water) {
  let best = 0;
  let bestStart = -1;
  let start = -1;
  let length = 0;
  for (let index = 0; index < 16; index += 1) {
    if (water[index & 7] !== 0) {
      if (start < 0) start = index;
      length += 1;
      if (index !== 15) continue;
    }
    if (length > best) {
      best = length;
      bestStart = start;
      start = -1;
      length = 0;
    }
  }
  return (Math.trunc(best / 2) + bestStart) & 7;
}

/**
 * Moves the ships and military walkers standing on a tile that just drained one or two tiles toward the water
 * (FloodTileLive.c MoveStranded). The next link is read after the move, as the native does.
 * @param {Object} state city state with grids.terrain, walkers and the tile chain
 * @param {number} offset grid offset of the drained tile
 * @returns {void}
 */
export function moveStrandedWalkers(state, offset) {
  const chain = ensureTileChain(state);
  if (!chain) return;
  const terrain = state.grids.terrain;
  let id = chain.gridHeads[offset];
  while (id !== 0 && chain.walkers[id].nextWalkerIdOnSameTile !== id) {
    const walker = chain.walkers[id];
    if (STRANDED_TYPES.has(walker.type)) {
      const water = NEIGHBOURS.map((step) => ((terrain[offset + step] & TERRAIN_WATER) !== 0 ? 1 : 0));
      const direction = dryDirection(water);
      detachFromTile(chain, walker);
      walker.crossCountryX = (walker.crossCountryX + CROSS_COUNTRY_STEP * STEP_X[direction]) << 16 >> 16;
      walker.x = (walker.x + POSITION_STEP * STEP_X[direction]) << 16 >> 16;
      walker.crossCountryY = (walker.crossCountryY + CROSS_COUNTRY_STEP * STEP_Y[direction]) << 16 >> 16;
      walker.y = (walker.y + POSITION_STEP * STEP_Y[direction]) << 16 >> 16;
      walker.gridOffset += POSITION_STEP * (STEP_X[direction] + ROW_STRIDE * STEP_Y[direction]);
      attachToTile(chain, walker);
    }
    id = walker.nextWalkerIdOnSameTile ?? 0;
  }
}

/**
 * Creates the host operations the flood season calls.
 * @returns {Object} the hooks of state.flood.hooks
 */
export function createFloodHooks() {
  return {
    buildingGroupIndex,
    /*
     * RefreshRoutes of FloodTileLive.c over the tile and its eight neighbours (the citizen and the noncitizen grid; the
     * caller has refreshed the water grid, and the wall grid is left alone, as in the native), then the image passes
     * around the tile. The native update of a tile the water left gives the canals their image with water before the
     * routes; the routes read no canal image and the canal images read no route, so the routes come first here for
     * every change.
     */
    refreshTile: (state, tile, change = "flooded") => {
      // Only a tile whose water changed updates its routes; a dry tile and a farm placed again redraw images only.
      if (change === "flooded" || change === "receded") {
        if (state.grids?.citizenRouting) updateCitizenRect(state, tile.x - 1, tile.y - 1, tile.x + 1, tile.y + 1, 0);
        if (state.grids?.noncitizenRouting) updateNoncitizenRect(state, tile.x - 1, tile.y - 1, tile.x + 1, tile.y + 1);
      }
      state.floodRefresh?.(state, [{ x: tile.x, y: tile.y, margins: FloodTileMargins[change] }]);
    },
    killWalker: (state, id) => { state.walkers[id].state = WalkerState.Dead; },
    moveStrandedWalkers,
    moveWalkerToDryTile: floodMoveWalkerToDryTile,
    regionHasWater: (state, id) => buildingRegionHasWater(state, id),
    placeFarm: (state, id) => placeFarmGround(state, id),
    farmWarning: (state) => warnFoodStorage(state),
  };
}

/**
 * Installs the flood world after a map's flood lists are built (the end of FloodsBuild). The first call constructs the
 * world with the saved settings (state.floodSettings, else the defaults); later calls keep the calendar and refill the
 * lists, the way FloodsReset does.
 * @param {Object} state city state
 * @param {{lists: Array<Object>, hasFloodplain: boolean, progress: number}} built result of buildFloodLists
 * @returns {Object} the flood world
 */
export function installFloodWorld(state, built) {
  let world = state.flood;
  if (!world) {
    world = createFloodWorld();
    if (state.floodSettings) world.settings = state.floodSettings;
    world.hooks = createFloodHooks();
    state.flood = world;
  }
  world.lists = built.lists;
  world.hasFloodplain = built.hasFloodplain;
  world.progress = built.progress;
  world.currentList = LIST_COUNT;
  world.seasonMonth = 0;
  return world;
}
