/**
 * Workshop raw-material input: which workshops take a resource from a cart pusher, the stock they keep for it, and
 * the nearest workshop with room for a load.
 * Original owners: game/building/TypeQueries.c (WorkshopTypeAcceptsInput, WorkshopResourceModel, AddWorkshopStock,
 * BuildingWorkshopAddInput), game/commerce/WorkshopInputIds.h (the input model ids), game/walker/CartPusherLive.c
 * (the workshop branch of ChooseDestination and the AtWorkshop unload).
 * A workshop keeps its primary input in `subtype` (the input model id) and its secondary input in
 * `secondaryResourceModel`; the stocks are `storedAmount` and `secondaryInputStock`.
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { workshopCapacity } from "./cityPhasesB.js";
import { TUTORIAL_GODS, setTutorialFlag, tutorialIsDue } from "./tutorialFlags.js";

/** Building types that store the treasury funds (native BuildingStoresTreasuryFunds). */
const TREASURY_TYPES = new Set([
  BuildingType.VillagePalace, BuildingType.TownPalace, BuildingType.TaxCollector, BuildingType.TaxCollectorUp,
  BuildingType.Courthouse, BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace,
]);
/** Gold the city must have received for the gods tutorial. */
const TUTORIAL_GOLD_AMOUNT = 500;

/** Input model ids per resource (WorkshopResourceModel). Resources without a model are absent. */
export const WORKSHOP_INPUT_MODEL = Object.freeze({
  2: 21, 8: 22, 9: 13, 10: 8, 11: 5, 12: 7, 13: 24, 14: 9, 15: 19, 16: 1, 17: 16, 18: 10,
  20: 4, 21: 15, 22: 11, 23: 12, 24: 3, 25: 6, 28: 14, 29: 17, 30: 18, 31: 23, 32: 20, 33: 25, 34: 26,
});

/**
 * Input model id of a resource (native WorkshopResourceModel).
 * @param {number} resource resource id
 * @returns {number} the model id, or -1 when the resource has none
 */
export function workshopInputModel(resource) {
  const model = WORKSHOP_INPUT_MODEL[resource];
  return model === undefined ? -1 : model;
}

/**
 * Whether a building type takes raw-material input (native WorkshopTypeAcceptsInput).
 * @param {number} type building type
 * @returns {boolean} true for the workshop types
 */
export function workshopTypeAcceptsInput(type) {
  if (type >= BuildingType.Brewery && type <= BuildingType.Potter) return true;
  switch (type) {
    case BuildingType.SenetHouse: case BuildingType.Mortuary: case BuildingType.ScribalSchool:
    case BuildingType.Library: case BuildingType.Shipwright: case BuildingType.Jeweler:
    case BuildingType.CarpentersGuild: case BuildingType.BricklayersGuild: case BuildingType.VillagePalaceUp:
    case BuildingType.TownPalaceUp: case BuildingType.CityPalace: case BuildingType.CattleRanch:
    case BuildingType.PapyrusMaker: case BuildingType.Brickworks: case BuildingType.ChariotMaker:
    case BuildingType.Zoo: case BuildingType.ArtisansGuild: case BuildingType.LampMaker:
    case BuildingType.PaintMaker:
      return true;
    default:
      return false;
  }
}

/**
 * Adds a load to a stock with the workshop capacity (native AddWorkshopStock). A full stock takes nothing; a load
 * that passes the capacity is cut to the room left.
 * @param {Object} building workshop record; the stock field is updated in place
 * @param {'storedAmount'|'secondaryInputStock'} field stock field to fill
 * @param {number} amount load to add
 * @param {number} capacity stock capacity
 * @returns {number} the amount that was taken
 */
function addStock(building, field, amount, capacity) {
  const current = building[field];
  if (current >= capacity) return 0;
  let overflow = 0;
  if (capacity <= current + amount) overflow = current - capacity + amount;
  building[field] = current - overflow + amount;
  return amount - overflow;
}

/**
 * Whether a workshop takes a resource as one of its inputs. The workshop must be in use and of a type that takes
 * input, and the resource's model must be its primary or secondary input.
 * @param {Object} building workshop record
 * @param {number} resource resource id
 * @returns {boolean} true when the workshop has an input for the resource
 */
export function workshopHasInput(building, resource) {
  if (!building || building.state !== BuildingState.InUse || !workshopTypeAcceptsInput(building.buildingType)) {
    return false;
  }
  const model = workshopInputModel(resource);
  return model > 0 && (building.subtype === model || building.secondaryResourceModel === model);
}

/**
 * Pays delivered gold into the treasury (the gold branch of native BuildingWorkshopAddInput): the treasury, the gold
 * delivered so far and the gold income of the year grow by the load, and 500 gold set the gods tutorial of its mission.
 * @param {Object} state city state with city, missionId, scenarioMode and tutorialFlags
 * @param {Object} building receiving building record
 * @param {number} amount gold delivered
 * @returns {number} the amount taken, 0 when the building stores no treasury funds
 */
function deliverGold(state, building, amount) {
  if (!TREASURY_TYPES.has(building.buildingType)) return 0;
  const city = state.city;
  city.treasury = (city.treasury + amount) | 0;
  city.goldDelivered = ((city.goldDelivered ?? 0) + amount) | 0;
  city.goldIncomeCurrentYear = ((city.goldIncomeCurrentYear ?? 0) + amount) >>> 0;
  if (tutorialIsDue(state, TUTORIAL_GODS) && city.goldDelivered >= TUTORIAL_GOLD_AMOUNT) setTutorialFlag(state, TUTORIAL_GODS);
  return amount;
}

/**
 * Delivers a load into a workshop input (native BuildingWorkshopAddInput). Gold goes to the treasury.
 * @param {Object} state city state with buildings
 * @param {number} buildingId workshop building id
 * @param {number} amount load to deliver
 * @param {number} resource resource id
 * @returns {number} the amount the workshop took (0 when it has no matching input)
 */
export function addWorkshopInput(state, buildingId, amount, resource) {
  const building = state.buildings[buildingId];
  if (!building || buildingId <= 0 || !workshopTypeAcceptsInput(building.buildingType)) return 0;
  if (resource === ResourceId.Gold) return deliverGold(state, building, amount);
  const model = workshopInputModel(resource);
  const capacity = workshopCapacity(building.buildingType);
  if (building.subtype === model) return addStock(building, "storedAmount", amount, capacity);
  if (building.secondaryResourceModel === model) return addStock(building, "secondaryInputStock", amount, capacity);
  return 0;
}

/**
 * Finds the nearest workshop with road access that takes a resource and has room for it (the workshop branch of
 * the cart pusher's destination choice).
 * @param {Object} state city state with buildings
 * @param {{x: number, y: number}} walker walker whose position the distance is measured from
 * @param {number} resource resource id
 * @returns {number} the workshop building id, or 0 when none has room
 */
export function findWorkshopDestination(state, walker, resource) {
  let best = 0;
  let bestDistance = Infinity;
  for (let id = 1; state.buildings && id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!workshopHasInput(building, resource) || !building.hasRoadAccess) continue;
    const model = workshopInputModel(resource);
    const capacity = workshopCapacity(building.buildingType);
    const room = building.subtype === model ? building.storedAmount < capacity : building.secondaryInputStock < capacity;
    if (!room) continue;
    const distance = Math.abs(building.x - walker.x) + Math.abs(building.y - walker.y);
    if (distance < bestDistance) {
      best = id;
      bestDistance = distance;
    }
  }
  return best;
}
