/**
 * Yearly kingdom group step (DayStepKingdomGroup, native BuildingUpdateKingdomGroup in game/building/RecordLeafQueries.c).
 * A city whose temple complex belongs to the Ra group gains one kingdom rating point each year.
 */
import { BuildingType } from "./buildMenu.js";
import { changeKingdomRating } from "./debtSteps.js";

/**
 * Applies the yearly Ra temple complex kingdom bonus.
 * @param {Object} state city state with city (templeComplexPlaced, templeComplexBuildingId, kingdomRating) and buildings
 * @returns {void}
 */
export function updateKingdomGroup(state) {
  const city = state.city;
  if (!city || !city.templeComplexPlaced) return;
  const type = state.buildings?.[city.templeComplexBuildingId]?.buildingType;
  if (type === BuildingType.TempleRa || type === BuildingType.TempleComplexRa) changeKingdomRating(city, 1);
}
