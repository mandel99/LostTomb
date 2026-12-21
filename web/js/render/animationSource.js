/**
 * Owner hooks of the building animation gating (buildingAnimationOffset.js), built from the city state. Ports of the
 * map and building queries that BuildingAnimationOffset calls: MapHousesWaterInRadius (game/map/HouseWater.c),
 * BuildingStoresTreasuryFunds and BuildingMainPartId (game/building/TypeQueries.c), BuildingIsFarm (game/scenario/
 * SceneIndustry.c) and BuildingHasActiveOccupant (game/building/OccupancyQuery.c, terrain part).
 */
import { BuildingType } from "../sim/buildMenu.js";
import { followLink } from "../sim/fire.js";
import { floodListsOf } from "../sim/floodBuild.js";
import { determineAvailable, supplyFromState } from "../sim/resourceSupply.js";

/** Columns of the map grid (index = origin + row * GRID_STRIDE + column). */
const GRID_STRIDE = 228;
/** Terrain flag of a floodplain tile (TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** Side of the tile square that the occupancy query scans from a building's tile (BuildingHasActiveOccupant). */
const OCCUPANCY_SIDE = 3;

/** Farm building types of BuildingTypeIsFarm. */
const FARM_TYPES = new Set([
  BuildingType.BarleyFarm, BuildingType.FlaxFarm, BuildingType.GrainFarm, BuildingType.LettuceFarm,
  BuildingType.PomegranatesFarm, BuildingType.ChickpeasFarm, BuildingType.FigFarm, BuildingType.HennaFarm,
]);

/** Building types that store the city treasury funds (BuildingStoresTreasuryFunds). */
const TREASURY_TYPES = new Set([
  BuildingType.VillagePalace, BuildingType.TownPalace, BuildingType.TaxCollector, BuildingType.TaxCollectorUp,
  BuildingType.Courthouse, BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace,
]);

/**
 * Port of MapHousesWaterInRadius: scans the square of `radius` tiles around a building (clipped to the map). A house
 * without water service in it gives 0; otherwise 1 when a house was found and 2 when the square holds none.
 * @param {{buildings: Array<Object>, grids: {buildingIds: ArrayLike<number>}, mapOrigin?: number, mapWidth: number, mapHeight: number}} state city state
 * @param {number} buildingId building id
 * @param {number} radius radius in tiles
 * @returns {number} 0 (a house lacks water), 1 (all houses watered) or 2 (no house)
 */
export function housesWaterInRadius(state, buildingId, radius) {
  const b = state.buildings[buildingId];
  const origin = state.mapOrigin ?? 0;
  const left = Math.max(0, b.x - radius);
  const right = Math.min(state.mapWidth - 1, b.x + radius);
  const top = Math.max(0, b.y - radius);
  const bottom = Math.min(state.mapHeight - 1, b.y + radius);
  let occupied = 0;
  for (let y = top; y <= bottom; y++) {
    for (let x = left; x <= right; x++) {
      const id = state.grids.buildingIds[origin + y * GRID_STRIDE + x];
      const house = id > 0 ? state.buildings[id] : null;
      if (house && house.houseSize !== 0) {
        occupied++;
        if (house.houseWaterService === 0) return 0;
      }
    }
  }
  return occupied !== 0 ? 1 : 2;
}

/**
 * Whether a building is a farm with an occupied floodplain tile in its 3 by 3 square (BuildingIsFarm and
 * BuildingHasActiveOccupant, RegionHasBlockingTile with the floodplain mask): a tile blocks when a flood tile of the
 * map's flood lists lies there and is not a floodplain tile, or when its terrain has the floodplain flag.
 * @param {{buildings: Array<Object>, grids: {terrain: ArrayLike<number>}, mapOrigin?: number, flood?: Object, floodLists?: Array<Object>}} state city state
 * @param {number} buildingId building id
 * @returns {boolean} true for a floodplain farm
 */
export function isFloodplainFarmBuilding(state, buildingId) {
  const b = state.buildings[buildingId];
  if (!b || !FARM_TYPES.has(b.buildingType)) return false;
  const origin = state.mapOrigin ?? 0;
  const inactive = new Set();
  for (const list of floodListsOf(state) ?? []) {
    for (const tile of list?.tiles ?? []) if (!tile.isFloodplain) inactive.add(tile.gridOffset);
  }
  for (let row = 0; row < OCCUPANCY_SIDE; row++) {
    for (let column = 0; column < OCCUPANCY_SIDE; column++) {
      const index = origin + (b.y + row) * GRID_STRIDE + b.x + column;
      if (inactive.has(index) || (state.grids.terrain[index] & TERRAIN_FLOODPLAIN) !== 0) return true;
    }
  }
  return false;
}

/**
 * Builds the animation hooks of a city renderer from the city state.
 * @param {Object} state city state with buildings, grids, laborConfig, mapOrigin, mapWidth and mapHeight
 * @returns {{foods: Function, buildings: Array<Object>, walkers: Array<Object>, laborers: Function, isFloodplainFarm: Function, housesWaterInRadius: Function,
 *   isPalace: Function, mainBuilding: Function}} hooks for CityRenderer.animationSource
 */
export function createAnimationSource(state) {
  return {
    foods: () => {
      state.city ??= {};
      state.city.resourceKnown ??= [];
      state.city.foodKnown ??= [];
      return determineAvailable(supplyFromState(state), state.city).foods;
    },
    buildings: state.buildings,
    walkers: state.walkers,
    laborers: (type) => state.laborConfig?.laborersOf?.(type) ?? 0,
    isFloodplainFarm: (id) => isFloodplainFarmBuilding(state, id),
    housesWaterInRadius: (id, radius) => housesWaterInRadius(state, id, radius),
    isPalace: (id) => TREASURY_TYPES.has(state.buildings[id]?.buildingType),
    mainBuilding: (id) => followLink(state.buildings, id),
  };
}
