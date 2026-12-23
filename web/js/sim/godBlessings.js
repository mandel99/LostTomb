/**
 * God blessings that change the houses, bazaars and workshops: the Bast major blessing that fills the house stocks
 * and the bazaar food goods, and the Ptah minor blessing that fills the input stock of a weaver, jeweler or shipwright.
 * Original owners: game/religion/BastBlessing.c (BastMajorBlessing, BazaarSlot, HouseGoodRequirement),
 * game/religion/BuildingTypes.c (PtahMinorBlessing, PtahBlessingCapacity, PtahBlessingResource).
 *
 * Inputs: state.buildings (houseInventory, housePopulation, subtype, size, buildingType, state) and state.houseModels
 * (beer, pottery, linen and jewelry requirements per house level). The bazaar goods are the resources the city can get
 * (resourceSupply.js) that a bazaar sells.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { addWorkshopInput } from "./workshopInput.js";
import { determineAvailable, supplyFromState } from "./resourceSupply.js";
import { crtRandom } from "./gods.js";
import { industryPresent } from "./godCurses.js";

/** Inventory slots of a house: the first eight are foods, then beer, pottery, linen and jewelry (native order). */
const FOOD_SLOTS = 8;
const INVENTORY_SLOTS = 12;
/** Food stock of a house slot per resident (native BastMajorBlessing). */
const FOOD_PER_PERSON = 6;
/** Requirement multiplier of a large house and a small house (native BastMajorBlessing). */
const LARGE_HOUSE_FACTOR = 8;
const SMALL_HOUSE_FACTOR = 2;
/** Bazaar stock of grain, of the other foods and of the luxury goods, and the bazaar cap (native BastMajorBlessing). */
const BAZAAR_GRAIN_STOCK = 800;
const BAZAAR_FOOD_STOCK = 600;
const BAZAAR_GOODS_STOCK = 400;
const BAZAAR_CAP = 20000;
/** Bazaar goods slot of each resource a bazaar sells (native BazaarSlot): the foods from slot 0, then the goods. */
const BAZAAR_SLOT = new Map([
  ...Array.from({ length: ResourceId.GameMeat }, (_, slot) => [ResourceId.Grain + slot, slot]),
  [ResourceId.Beer, 8], [ResourceId.Pottery, 9], [ResourceId.Linen, 10], [ResourceId.LuxuryGoods, 11],
]);
/** Slots of the house goods that come from the house model (beer, pottery, linen and jewelry). */
const SLOT_BEER = 8;
/** House record fields that alias the goods slots 8 to 11 (beer, pottery, linen, jewelry). */
const HOUSE_GOOD_FIELDS = Object.freeze(["houseBeer", "housePottery", "houseLinen", "houseJewelry"]);
const SLOT_POTTERY = 9;
const SLOT_LINEN = 10;

/**
 * Wraps a value into a signed 16-bit store (the native int16 cast).
 * @param {number} value value to wrap
 * @returns {number} value in -32768..32767
 */
function int16(value) {
  return (value << 16) >> 16;
}

/**
 * Tells whether a building is a house type (native HouseCrudeHut to HousePalatialEstate).
 * @param {Object} b building record
 * @returns {boolean} true for a house
 */
function isHouseType(b) {
  return b.buildingType > BuildingType.ClearLand && b.buildingType < BuildingType.Bandstand;
}

/**
 * Requirement of a house good slot from the house model (native HouseGoodRequirement): beer, pottery and linen,
 * the jewelry for every other slot.
 * @param {Object} model house model of the building level
 * @param {number} slot inventory slot
 * @returns {number} the requirement of the slot
 */
function houseGoodRequirement(model, slot) {
  switch (slot) {
    case SLOT_BEER: return model.beer ?? 0;
    case SLOT_POTTERY: return model.pottery ?? 0;
    case SLOT_LINEN: return model.linen ?? 0;
    default: return model.jewelry ?? 0;
  }
}

/**
 * Fills the stocks of a house: the food slots hold six per resident, the house goods hold the model requirement
 * times the house factor (native BastMajorBlessing, house branch). Slots with no stock stay empty.
 * @param {Object} state city state with houseModels
 * @param {Object} b house building record
 * @returns {void}
 */
function blessHouse(state, b) {
  const inventory = b.houseInventory ?? [];
  const model = state.houseModels?.[b.subtype] ?? {};
  for (let slot = 0; slot < INVENTORY_SLOTS; slot += 1) {
    if (!inventory[slot]) continue;
    if (slot < FOOD_SLOTS) {
      inventory[slot] = int16((b.housePopulation ?? 0) * FOOD_PER_PERSON);
      continue;
    }
    const factor = b.size > 1 ? LARGE_HOUSE_FACTOR : SMALL_HOUSE_FACTOR;
    inventory[slot] = int16(houseGoodRequirement(model, slot) * factor);
    // The named goods (houseBeer ...) alias inventory slots 8 to 11 of the native record.
    b[HOUSE_GOOD_FIELDS[slot - FOOD_SLOTS]] = inventory[slot];
  }
  b.houseInventory = inventory;
}

/**
 * Raises the goods of a bazaar to at least 600 (grain 800, luxury goods 400), at least twice the stock, capped at 20000
 * (native BastMajorBlessing, bazaar branch). Only the goods that the bazaar holds change.
 * @param {Object} b bazaar building record
 * @param {number[]} resources resources available to the city
 * @returns {void}
 */
function blessBazaar(b, resources) {
  // The native goods pointer (inventory from slot 1) is the bazaar's resourceStock array.
  const stock = b.resourceStock ?? [];
  for (const resource of resources) {
    const slot = BAZAAR_SLOT.get(resource);
    if (slot === undefined || !stock[slot]) continue;
    let amount = BAZAAR_GOODS_STOCK;
    if (resource <= ResourceId.GameMeat) amount = resource === ResourceId.Grain ? BAZAAR_GRAIN_STOCK : BAZAAR_FOOD_STOCK;
    amount = Math.min(BAZAAR_CAP, Math.max(amount, stock[slot] * 2));
    stock[slot] = int16(amount);
  }
}

/**
 * Resources the city can get now (native ResourceAvailabilityContext list); the known flags of the city are kept up to date.
 * @param {Object} state city state with the empire data
 * @returns {number[]} resource ids in native order
 */
function availableResources(state) {
  state.city.resourceKnown ??= [];
  state.city.foodKnown ??= [];
  return determineAvailable(supplyFromState(state), state.city).resources;
}

/**
 * Bast major blessing (native BastMajorBlessing): every house in use gets its food and goods stocks filled, and
 * every bazaar in use gets its goods raised.
 * @param {Object} state city state with buildings, houseModels, city and the empire data
 * @returns {void}
 */
export function bastMajorBlessing(state) {
  const resources = availableResources(state);
  for (const b of state.buildings) {
    if (!b || b.state !== BuildingState.InUse) continue;
    if (isHouseType(b)) {
      blessHouse(state, b);
    } else if (b.buildingType === BuildingType.Bazaar) {
      blessBazaar(b, resources);
    }
  }
}

/** Stock a Ptah blessing fills a workshop to, by building type (PtahBlessingCapacity); other types use 200. */
const PTAH_SENET_CAPACITY = 300;
const PTAH_LIBRARY_CAPACITY = 500;
const PTAH_PALACE_CAPACITY = 100000;
const PTAH_DEFAULT_CAPACITY = 200;
/** Resource of each workshop input model, indexed by the model id (PtahBlessingResource; -1 is none). */
const PTAH_RESOURCE_BY_MODEL = Object.freeze([
  ResourceId.ResourceNone, ResourceId.Flax, ResourceId.ResourceNone, ResourceId.PlainStone, ResourceId.Wood,
  ResourceId.Clay, ResourceId.Limestone, ResourceId.Bricks, ResourceId.Weapons, ResourceId.Barley,
  ResourceId.Gems, ResourceId.Reeds, ResourceId.Papyrus, ResourceId.Straw, ResourceId.Chariots,
  ResourceId.Gold, ResourceId.Linen, ResourceId.Copper, ResourceId.Sandstone, ResourceId.ResourceNone,
  ResourceId.Henna, ResourceId.Meat, ResourceId.GameMeat, ResourceId.Oil, ResourceId.Pottery,
  ResourceId.Paint, ResourceId.Lamps,
]);

/**
 * Stock a Ptah blessing fills a workshop of a type to (native PtahBlessingCapacity).
 * @param {number} type building type
 * @returns {number} the target stock
 */
function ptahBlessingCapacity(type) {
  switch (type) {
    case BuildingType.SenetHouse: case BuildingType.ScribalSchool: return PTAH_SENET_CAPACITY;
    case BuildingType.Mortuary: case BuildingType.Library: return PTAH_LIBRARY_CAPACITY;
    case BuildingType.VillagePalace: case BuildingType.TownPalace: case BuildingType.TaxCollector:
    case BuildingType.TaxCollectorUp: case BuildingType.Courthouse: case BuildingType.VillagePalaceUp:
    case BuildingType.TownPalaceUp: case BuildingType.CityPalace:
      return PTAH_PALACE_CAPACITY;
    default: return PTAH_DEFAULT_CAPACITY;
  }
}

/**
 * Ptah minor blessing (native PtahMinorBlessing): one of the weaver, jeweler and shipwright (each only when the city
 * has one, by the building counts) is picked at random, and every building of
 * that type in use gets its input stock filled to its capacity. Does nothing when no type qualifies.
 * @param {Object} state city state with buildings and the building counts
 * @returns {number} 1 when a type was blessed, 0 when none qualified
 */
export function ptahMinorBlessing(state) {
  const buildings = state.buildings;
  const candidates = [
    { type: BuildingType.Shipwright, resource: ResourceId.ResourceNone },
    { type: BuildingType.Weaver, resource: ResourceId.Linen },
    { type: BuildingType.Jeweler, resource: ResourceId.LuxuryGoods },
  ].filter((industry) => industryPresent(state, industry));
  if (candidates.length === 0) return 0;
  const choice = crtRandom(state) % candidates.length;
  const type = candidates[choice].type;
  for (let id = 1; id < buildings.length; id += 1) {
    const b = buildings[id];
    if (!b || b.state !== BuildingState.InUse || b.buildingType !== type) continue;
    const amount = Math.max(0, ptahBlessingCapacity(type) - (b.storedAmount ?? 0));
    const resource = PTAH_RESOURCE_BY_MODEL[b.subtype] ?? ResourceId.ResourceNone;
    addWorkshopInput(state, id, amount, resource);
  }
  return 1;
}
