/**
 * Which resources a mission can have (native ResourceAvailable, EmpireAnyCitySellsResource and
 * EmpireOurCityCanGetResource over the editor's empire).
 */
import { EmpireObjectKind } from "../../empire.js";
import { AllowedBuilding, ResourceId } from "../../buildMenu.js";
import { ourCityCanGetResource } from "../../empireTrade.js";

/** Raw material whose supply makes a product available. */
const RAW_MATERIAL = new Map([
  [ResourceId.Meat, ResourceId.Straw], [ResourceId.Straw, ResourceId.Grain], [ResourceId.Weapons, ResourceId.Copper],
  [ResourceId.Pottery, ResourceId.Clay], [ResourceId.Beer, ResourceId.Barley], [ResourceId.Linen, ResourceId.Flax],
  [ResourceId.LuxuryGoods, ResourceId.Gems], [ResourceId.Papyrus, ResourceId.Reeds], [ResourceId.Chariots, ResourceId.Wood],
  [ResourceId.Paint, ResourceId.Henna],
]);

/**
 * Whether an object slot holds a city.
 * @param {Object} object empire object record
 * @returns {boolean} true for a city in use
 */
export function isCity(object) {
  return object.inUse !== 0 && object.kind === EmpireObjectKind.City;
}

/**
 * Whether any city sells a resource (EmpireAnyCitySellsResource).
 * @param {Object} scenario editor scenario
 * @param {number} resource resource id
 * @returns {boolean} true when one lists it
 */
export function anyCitySells(scenario, resource) {
  return scenario.empire.objects.some((object) => isCity(object) && object.sold.includes(resource));
}

/**
 * Whether any city buys a resource (EmpireAnyCityBuysResource).
 * @param {Object} scenario editor scenario
 * @param {number} resource resource id
 * @returns {boolean} true when one lists it
 */
export function anyCityBuys(scenario, resource) {
  return scenario.empire.objects.some((object) => isCity(object) && object.bought.includes(resource));
}

/**
 * Whether the mission can have a resource (ResourceAvailable).
 * @param {Object} scenario editor scenario
 * @param {number} resource resource id
 * @returns {boolean} true when it can be bought, gathered or made
 */
export function resourceAvailable(scenario, resource) {
  const cities = scenario.empire.objects.filter(isCity);
  const allowed = scenario.metadata.allowedBuildings;
  const sells = (id) => anyCitySells(scenario, id);
  const canGet = (id) => ourCityCanGetResource(cities, id);
  if (sells(resource)) return true;
  if (resource === ResourceId.Bricks) return resourceAvailable(scenario, ResourceId.Straw) && resourceAvailable(scenario, ResourceId.Clay);
  const raw = RAW_MATERIAL.get(resource) ?? resource;
  if (resource === ResourceId.Weapons) return (sells(raw) || canGet(raw)) && allowed[AllowedBuilding.AllowedWeaponsmith] !== 0;
  if (resource === ResourceId.Chariots) return (sells(raw) || canGet(raw)) && allowed[AllowedBuilding.AllowedChariotMaker] !== 0;
  if (resource === ResourceId.Lamps) return resourceAvailable(scenario, ResourceId.Oil) && resourceAvailable(scenario, ResourceId.Pottery);
  return (resource !== ResourceId.Straw && sells(raw)) || canGet(raw);
}
