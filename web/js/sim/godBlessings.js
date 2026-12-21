/**
 * God blessings that change the houses and bazaars: the Bast major blessing that fills the house stocks and the
 * bazaar food goods. Original owner: game/religion/BastBlessing.c (BastMajorBlessing, BazaarSlot,
 * HouseGoodRequirement).
 *
 * Inputs: state.buildings (houseInventory, housePopulation, subtype, size, buildingType, state) and state.houseModels
 * (beer, pottery, linen and jewelry requirements per house level). Bazaar goods use the food resources 1 to 8.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";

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
  const inventory = b.houseInventory ?? [];
  for (let resource = GRAIN; resource <= FOOD_RESOURCE_LAST; resource += 1) {
    const slot = BAZAAR_SLOT[resource - GRAIN];
    const index = BAZAAR_GOODS_BASE + slot;
    if (!inventory[index]) continue;
    let amount = resource === GRAIN ? BAZAAR_GRAIN_STOCK : BAZAAR_FOOD_STOCK;
    const doubled = inventory[index] * 2;
    if (doubled > amount) amount = doubled;
    if (amount >= BAZAAR_CAP) amount = BAZAAR_CAP;
    inventory[index] = int16(amount);
  }
  b.houseInventory = inventory;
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
