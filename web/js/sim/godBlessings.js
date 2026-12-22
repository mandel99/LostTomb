/**
 * God blessings that change the houses, bazaars and workshops: the Bast major blessing that fills the house stocks
 * and the bazaar food goods, and the Ptah minor blessing that fills the input stock of a weaver, jeweler or shipwright.
 * Original owners: game/religion/BastBlessing.c (BastMajorBlessing, BazaarSlot, HouseGoodRequirement),
 * game/religion/BuildingTypes.c (PtahMinorBlessing, PtahBlessingCapacity, PtahBlessingResource).
 *
 * Inputs: state.buildings (houseInventory, housePopulation, subtype, size, buildingType, state) and state.houseModels
 * (beer, pottery, linen and jewelry requirements per house level). Bazaar goods use the food resources 1 to 8.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { addWorkshopInput } from "./workshopInput.js";

/** Inventory slots of a house: the first eight are foods, then beer, pottery, linen and jewelry (native order). */
const FOOD_SLOTS = 8;
const INVENTORY_SLOTS = 12;
/** Food stock of a house slot per resident (native BastMajorBlessing). */
const FOOD_PER_PERSON = 6;
/** Requirement multiplier of a large house and a small house (native BastMajorBlessing). */
const LARGE_HOUSE_FACTOR = 8;
const SMALL_HOUSE_FACTOR = 2;
/** Bazaar stock of the first food and of the other foods, and the bazaar cap (native BastMajorBlessing). */
const BAZAAR_GRAIN_STOCK = 800;
const BAZAAR_FOOD_STOCK = 600;
const BAZAAR_CAP = 20000;
/** Resource id of grain (native Grain); the food resources run from grain to game meat. */
const GRAIN = 1;
const FOOD_RESOURCE_LAST = 8;
/** Inventory slot offset of the bazaar goods (native goods pointer is the inventory from slot 1). */
const BAZAAR_GOODS_BASE = 1;
/** Bazaar goods slots of the food resources, in resource order (native BazaarSlot). */
const BAZAAR_SLOT = Object.freeze([0, 1, 2, 3, 4, 5, 6, 7]);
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
 * Raises the food goods of a bazaar to at least 600 (grain 800), at least twice the stock, capped at 20000
 * (native BastMajorBlessing, bazaar branch). Only the goods that the bazaar holds change.
 * @param {Object} b bazaar building record
 * @returns {void}
 */
function blessBazaar(b) {
  // The native goods pointer (inventory from slot 1) is the bazaar's resourceStock array, which the bazaar code reads.
  const inventory = b.houseInventory ?? [];
  const stock = b.resourceStock ?? [];
  for (let resource = GRAIN; resource <= FOOD_RESOURCE_LAST; resource += 1) {
    const slot = BAZAAR_SLOT[resource - GRAIN];
    const index = BAZAAR_GOODS_BASE + slot;
    const have = stock[slot] ?? inventory[index] ?? 0;
    if (!have) continue;
    let amount = resource === GRAIN ? BAZAAR_GRAIN_STOCK : BAZAAR_FOOD_STOCK;
    const doubled = have * 2;
    if (doubled > amount) amount = doubled;
    if (amount >= BAZAAR_CAP) amount = BAZAAR_CAP;
    stock[slot] = int16(amount);
    inventory[index] = stock[slot];
  }
  b.houseInventory = inventory;
  b.resourceStock = stock;
}

/**
 * Bast major blessing (native BastMajorBlessing): every house in use gets its food and goods stocks filled, and
 * every bazaar in use gets its food goods raised.
 * @param {Object} state city state with buildings and houseModels
 * @returns {void}
 */
export function bastMajorBlessing(state) {
  for (const b of state.buildings) {
    if (!b || b.state !== BuildingState.InUse) continue;
    if (isHouseType(b)) {
      blessHouse(state, b);
    } else if (b.buildingType === BuildingType.Bazaar) {
      blessBazaar(b);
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
 * Counts the buildings in use of a type (native buildingCountTotal).
 * @param {Array<Object>} buildings building records by id
 * @param {number} type building type
 * @returns {number} the count
 */
function countInUseType(buildings, type) {
  let count = 0;
  for (const b of buildings) if (b && b.state === BuildingState.InUse && b.buildingType === type) count += 1;
  return count;
}

/**
 * Counts the buildings in use that produce a resource (native buildingCountIndustryActive).
 * @param {Array<Object>} buildings building records by id
 * @param {number} resource resource id
 * @returns {number} the count
 */
function countInUseProducing(buildings, resource) {
  let count = 0;
  for (const b of buildings) if (b && b.state === BuildingState.InUse && b.resourceId === resource) count += 1;
  return count;
}

/**
 * Ptah minor blessing (native PtahMinorBlessing): one of the weaver, jeweler and shipwright (each only when the city
 * has one, or a linen or luxury goods producer for the weaver and jeweler) is picked at random, and every building of
 * that type in use gets its input stock filled to its capacity. Does nothing when no type qualifies.
 * @param {Object} state city state with buildings and rng (advance() gives random1_15Bit)
 * @returns {number} 1 when a type was blessed, 0 when none qualified
 */
export function ptahMinorBlessing(state) {
  const buildings = state.buildings;
  const candidates = [
    { type: BuildingType.Shipwright, resource: ResourceId.ResourceNone },
    { type: BuildingType.Weaver, resource: ResourceId.Linen },
    { type: BuildingType.Jeweler, resource: ResourceId.LuxuryGoods },
  ].filter((c) => countInUseType(buildings, c.type) > 0 ||
    (c.resource !== ResourceId.ResourceNone && countInUseProducing(buildings, c.resource) > 0));
  if (candidates.length === 0) return 0;
  const choice = state.rng.advance().random1_15Bit % candidates.length;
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
