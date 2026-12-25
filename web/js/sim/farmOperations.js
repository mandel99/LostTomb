/**
 * Farm operations of the host (`state.farmHooks`): the farm growth, the harvest, the flood and the food storage warning
 * of farms.js and flood.js call them. Original owners: game/platform/WindowsSimulation.c (GenFarmGrowth, GenPlaceFarm,
 * GenFarmWater, GenReduceFertility, GenLaborerFindWork, FarmWarning*), game/map/FarmTiles.c (MapDrawFarm, the part that
 * places the ground image of a farm), game/building/OccupancyQuery.c (FarmReduceFertility, BuildingRegionHasWater) and
 * game/population/FoodSupplyQuery.c (FoodSupplyFarmCapacity).
 *
 * The crop and laborer sprites that MapDrawFarm draws every frame (extra flag set) are render/farmCrops.js.
 */
import { gridTileOfMap } from "../render/cityGeometry.js";
import { farmCapacity } from "./foodSupply.js";
import { isFarmType, onFloodplain } from "./farmTypes.js";
import { BuildingType } from "./buildMenu.js";
import { scaleValueToPercent } from "./percentage.js";
import { groupRuntimeId } from "./buildingImages.js";
import { placeSurfaceSquare, surroundOf } from "./surfaceImages.js";
import { findLaborerWork } from "./laborerWalkers.js";
import { postCityWarning } from "./cityWarnings.js";

/** Farm progress maximum (FarmInitialization.c). */
const FARM_MAX_PROGRESS = 2000;
/** Image groups of the farm ground (game/assets/ImageGroups.h: MeadowFarm, FloodplainFarm, ReedGatherer, CattleRanch). */
const GROUP_MEADOW_FARM = 494;
const GROUP_FLOODPLAIN_FARM = 306;
const GROUP_REED_GATHERER = 293;
const GROUP_CATTLE_RANCH = 374;
/** Terrain flag of a building tile (TerrainFlagBuilding) and of water (TerrainFlagWater). */
const TERRAIN_BUILDING = 8;
const TERRAIN_WATER = 4;
/** Farm side, the reed gatherer side, the map row stride and the fertility image step. */
const FARM_SIDE = 3;
const REED_SIDE = 2;
const ROW_STRIDE = 228;
const FERTILITY_IMAGE_STEP = 14;
/** Fertility bounds of a harvest (FarmReduceFertility). */
const FERTILITY_MIN = 1;
const PERCENT = 100;

/**
 * Grid index of a tile of a building footprint.
 * @param {Object} state city state with gridStart or mapOrigin
 * @param {Object} building building record with x and y
 * @returns {number} grid index of the first tile
 */
function firstTile(state, building) {
  return (state.gridStart ?? state.mapOrigin ?? 0) + building.y * ROW_STRIDE + building.x;
}

/**
 * Whether a tile of the 3 by 3 region of a building holds water (BuildingRegionHasWater).
 * @param {Object} state city state with grids.terrain
 * @param {number} id building id
 * @returns {boolean} true when any tile is water
 */
export function buildingRegionHasWater(state, id) {
  const base = firstTile(state, state.buildings[id]);
  for (let row = 0; row < FARM_SIDE; row += 1) {
    for (let column = 0; column < FARM_SIDE; column += 1) {
      if ((state.grids.terrain[base + row * ROW_STRIDE + column] & TERRAIN_WATER) !== 0) return true;
    }
  }
  return false;
}

/**
 * Reduces the fertility of the 3 by 3 tiles of a floodplain farm after a harvest (FarmReduceFertility): each tile keeps
 * (100 - percent) percent, at least 1. Nothing happens when the farm is not on floodplain.
 * @param {Object} state city state with grids.meadow
 * @param {number} id building id
 * @param {number} percent percent of the fertility taken
 * @returns {void}
 */
export function reduceFarmFertility(state, id, percent) {
  const fertility = state.grids?.meadow; // The soil value of a tile is the native meadow grid.
  if (!fertility || !onFloodplain(state, id)) return;
  const base = firstTile(state, state.buildings[id]);
  for (let row = 0; row < FARM_SIDE; row += 1) {
    for (let column = 0; column < FARM_SIDE; column += 1) {
      const tile = base + row * ROW_STRIDE + column;
      const value = Math.trunc((fertility[tile] * (PERCENT - percent)) / PERCENT);
      fertility[tile] = value < FERTILITY_MIN ? FERTILITY_MIN : value;
    }
  }
}

/**
 * Average fertility of the 3 by 3 tiles of a farm plus one (FarmFertilityAverage in MapFarmTilesFloodplain).
 * @param {Object} state city state with grids.meadow
 * @param {Object} building farm record
 * @returns {number} the average
 */
function fertilityAverage(state, building) {
  const base = firstTile(state, building);
  let sum = 0;
  for (let row = 0; row < FARM_SIDE; row += 1) {
    for (let column = 0; column < FARM_SIDE; column += 1) sum += (state.grids.meadow?.[base + row * ROW_STRIDE + column] ?? 0) + 1;
  }
  return Math.trunc(sum / (FARM_SIDE * FARM_SIDE)) + 1;
}

/**
 * Places the ground image of a farm (MapDrawFarm with the extra flag clear): the reed gatherer square, the meadow farm
 * image (dry or watered), the cattle ranch square or, on floodplain without water in its region, the floodplain farm image by fertility. A
 * floodplain farm with water in its region keeps its tiles.
 * @param {Object} state city state with grids, evolveContext.imageContext and buildings
 * @param {number} id building id
 * @returns {void}
 */
export function placeFarmGround(state, id) {
  const building = state.buildings[id];
  const context = state.evolveContext?.imageContext;
  if (!building || !state.grids?.terrain || !context) return;
  const orientation = state.grids.orientation ?? 0;
  const tile = gridTileOfMap(building.x, building.y, state.mapOrigin ?? 0);
  const place = (side, group, offset) => {
    const first = groupRuntimeId(context, group);
    if (first !== null) {
      placeSurfaceSquare(state.grids, tile.x, tile.y, side, side, first + offset, TERRAIN_BUILDING, orientation, id,
        surroundOf(state, context));
    }
  };
  if (building.buildingType === BuildingType.ReedGatherer) {
    place(REED_SIDE, GROUP_REED_GATHERER, 0);
  } else if (building.buildingType === BuildingType.CattleRanch) {
    place(FARM_SIDE, GROUP_CATTLE_RANCH, 0);
  } else if (!isFarmType(building.buildingType)) {
    return;
  } else if (!onFloodplain(state, id)) {
    place(FARM_SIDE, GROUP_MEADOW_FARM, building.waterAccessState ? 0 : 1);
  } else if (!buildingRegionHasWater(state, id)) {
    place(FARM_SIDE, GROUP_FLOODPLAIN_FARM, Math.trunc(fertilityAverage(state, building) / FERTILITY_IMAGE_STEP));
  }
}

/**
 * Creates the farm operations of the host.
 * @returns {Object} the farm hooks (state.farmHooks)
 */
export function createFarmHooks() {
  return {
    farmCapacity: (state, id, configured) => farmCapacity(state, state.buildings[id], configured !== 0),
    growthPercentage: (state, id) => scaleValueToPercent(state.buildings[id].farmProgress, state.farmMaxProgress ?? FARM_MAX_PROGRESS).value,
    expectedProduce: (state, id, configured) => farmCapacity(state, state.buildings[id], configured !== 0),
    placeFarm: (state, id) => placeFarmGround(state, id),
    hasWaterAccess: (state, id) => state.buildings[id].waterAccessState !== 0,
    reduceFertility: (state, id, percent) => reduceFarmFertility(state, id, percent),
    laborerFindWork: (state, walkerId) => { findLaborerWork(state, state.walkers[walkerId]); },
    showWarning: (state, warning) => postCityWarning(state, warning),
  };
}
