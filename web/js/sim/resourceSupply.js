/**
 * Resource availability of the player (native ResourceSupply): which goods and foods the empire can produce now,
 * potentially, or through an import, and the known flags that keep a resource listed once it was seen. Used by the
 * house info page (food row of HouseDraw) and the building menus.
 * Original owners: game/commerce/ResourceSupply.c (CityResourceDetermineAvailable, CityResourceAvailableFromEvents),
 * game/commerce/EmpireQueries.c (EmpireCanProduceResource and EmpireCanProduceResourcePotentially, the recipe
 * remapping of EconomySupply53), game/commerce/ResourceIds.h.
 *
 * The supply object: `cities` (empire objects, the array index is the native city index), `canImport(resource)` and
 * `canImportPotentially(resource)` (the import gates, see empireTrade.js), `allowedBuildings` (scenario permissions by
 * AllowedBuilding slot) and `giftResources` (resources given by an event, a Set of resource codes).
 */
import { EmpireCityType, EmpireObjectKind, raTradeValues } from "./empire.js";
import { ResourceId } from "./buildMenu.js";
import { canTradeResource } from "./empireTrade.js";

/** Scenario permission slots of the weaponsmith and chariot maker (AllowedBuilding ids). */
const ALLOWED_WEAPONSMITH = 41;
const ALLOWED_CHARIOT_MAKER = 42;
/** Resource lists end: the foods are below this id, the stored goods are below the next one (ResourceIds.h). */
const FOOD_END = 9;
const STORABLE_END = 36;

/**
 * Whether an empire city of ours sells a resource (the native EmpireCityOurs test, `sells[resource]`).
 * @param {{cities?: Array<object>}} supply supply with the empire objects
 * @param {number} resource resource code
 * @returns {boolean} true when one of our cities sells it
 */
function ownCitySells(supply, resource) {
  return (supply.cities ?? []).some((city) => city?.kind === EmpireObjectKind.City
    && city.cityType === EmpireCityType.Ours && (city.sold ?? []).includes(resource));
}

/**
 * Whether a resource is available from an event gift (CityResourceAvailableFromEvents without the recipes).
 * @param {{giftResources?: Set<number>}} supply supply
 * @param {number} resource resource code
 * @returns {boolean} true when an event gives the resource
 */
function giftAvailable(supply, resource) {
  return Boolean(supply.giftResources?.has(resource));
}

/**
 * Whether the empire can produce a resource now (EmpireCanProduceResource): a recipe whose inputs can be produced or
 * imported, a gift, or one of our cities that sells it. Goods without a recipe are only available from our cities.
 * @param {object} supply supply (see module comment)
 * @param {number} resource resource code
 * @returns {boolean} true when the resource is produced now
 */
export function canProduceResource(supply, resource) {
  let r = resource;
  if (r === ResourceId.Beer) { r = ResourceId.Barley; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Linen) { r = ResourceId.Flax; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Paint) { r = ResourceId.Henna; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Lamps) {
    if ((canProduceResource(supply, ResourceId.Pottery) || canProducePotentially(supply, ResourceId.Pottery))
      && supply.canImport(ResourceId.Oil)) return true;
    if (supply.canImportPotentially(ResourceId.Pottery) && supply.canImport(ResourceId.Oil)) return true;
  } else if (r === ResourceId.LuxuryGoods) { r = ResourceId.Gems; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Pottery) { r = ResourceId.Clay; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Weapons) {
    r = ResourceId.Copper;
    if (!supply.allowedBuildings?.[ALLOWED_WEAPONSMITH]) return false;
    if (supply.canImportPotentially(r)) return true;
  } else if (r === ResourceId.Chariots) {
    r = ResourceId.Wood;
    if (!supply.allowedBuildings?.[ALLOWED_CHARIOT_MAKER]) return false;
    if (supply.canImportPotentially(r)) return true;
  } else if (r === ResourceId.Bricks) {
    const clay = canProduceResource(supply, ResourceId.Clay) || canProducePotentially(supply, ResourceId.Clay);
    if (clay && canProduceResource(supply, ResourceId.Grain)) return true;
    if (clay && supply.canImportPotentially(ResourceId.Straw)) return true;
    if (canProduceResource(supply, ResourceId.Grain) && supply.canImportPotentially(ResourceId.Clay)) return true;
    if (supply.canImportPotentially(ResourceId.Straw) && supply.canImportPotentially(ResourceId.Clay)) return true;
  } else if (r === ResourceId.Papyrus) { r = ResourceId.Reeds; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Straw) { if (canProduceResource(supply, ResourceId.Grain)) return true; }
  return ownCitySells(supply, r);
}

/**
 * Whether the empire can produce a resource later (EmpireCanProduceResourcePotentially): the same recipes as
 * canProduceResource with potential inputs, and the potential imports of the last branch.
 * @param {object} supply supply (see module comment)
 * @param {number} resource resource code
 * @returns {boolean} true when the resource can be produced later
 */
export function canProducePotentially(supply, resource) {
  let r = resource;
  if (r === ResourceId.Beer) { r = ResourceId.Barley; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Linen) { r = ResourceId.Flax; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Paint) { r = ResourceId.Henna; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.LuxuryGoods) { r = ResourceId.Gems; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Pottery) { r = ResourceId.Clay; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Weapons) { r = ResourceId.Copper; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Chariots) { r = ResourceId.Wood; if (supply.canImportPotentially(r)) return true; }
  else if (r === ResourceId.Bricks) {
    if ((canProduceResource(supply, ResourceId.Grain) || canProducePotentially(supply, ResourceId.Straw))
      && (canProduceResource(supply, ResourceId.Clay) || canProducePotentially(supply, ResourceId.Clay))) return true;
  } else if (r === ResourceId.Lamps) {
    if (canProduceResource(supply, ResourceId.Pottery) && supply.canImportPotentially(ResourceId.Oil)) return true;
  } else {
    if (r === ResourceId.Papyrus) r = ResourceId.Reeds;
    if (supply.canImportPotentially(r)) return true;
  }
  return ownCitySells(supply, r);
}

/**
 * Whether an event or the known flags make a resource available (the event part of CityResourceAvailableFromEvents
 * and the known list of the player). Known flags are kept in `known`, indexed by resource.
 * @param {object} supply supply (see module comment)
 * @param {number} resource resource code
 * @param {number[]} known known flags of the player, indexed by resource (1 when seen)
 * @returns {boolean} true when the resource is listed
 */
function listed(supply, resource, known) {
  return canProduceResource(supply, resource) || supply.canImportPotentially(resource)
    || giftAvailable(supply, resource) || Boolean(known?.[resource]);
}

/**
 * Rebuilds the resource and food lists (CityResourceDetermineAvailable). The goods are the resources from Grain to
 * the last storable one; the foods are the ones below the food end. A listed resource is marked known for the
 * player, so it stays listed later (the native known flags are written back into `known`).
 * @param {object} supply supply (see module comment)
 * @param {{resourceKnown: number[], foodKnown: number[]}} known the player's known flags, updated in place
 * @returns {{resources: number[], foods: number[]}} resource codes in native order
 */
export function determineAvailable(supply, known) {
  const resources = [];
  const foods = [];
  for (let resource = ResourceId.Grain; resource < STORABLE_END; resource++) {
    if (listed(supply, resource, known.resourceKnown)) resources.push(resource);
  }
  for (let resource = ResourceId.Grain; resource < FOOD_END; resource++) {
    if (listed(supply, resource, known.foodKnown)) foods.push(resource);
  }
  for (const resource of resources) known.resourceKnown[resource] = 1;
  for (const resource of foods) known.foodKnown[resource] = 1;
  return { resources, foods };
}

/**
 * Supply view of the city state: the import gates of the trade rules (empireTrade.js) and the scenario permissions.
 * `state.empire` holds the empire objects, `state.allowedBuildings` the permissions and `state.giftResources` the
 * resources given by events (a Set of resource codes).
 * @param {{city: object, empire?: object, allowedBuildings?: number[], giftResources?: Set<number>}} state city state
 * @returns {object} supply (see the module comment)
 */
export function supplyFromState(state) {
  const ra = raTradeValues(state);
  const empire = state.empire ?? {};
  return {
    cities: empire.objects ?? [],
    allowedBuildings: state.allowedBuildings ?? [],
    giftResources: state.giftResources ?? new Set(),
    canImport: (resource) => canTradeResource(empire, resource, true, true, ra),
    canImportPotentially: (resource) => canTradeResource(empire, resource, true, false, ra),
  };
}
