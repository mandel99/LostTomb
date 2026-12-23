/**
 * Static detail sprites of a building tile that DrawDetail (game/rendering/CityTop.c) draws besides the animation:
 * fort banners, granary food piles (GranaryDrawStores in game/rendering/GranaryDraw.c), the storage yard top image
 * and the goods stock of workshops (BuildingDrawStock in game/rendering/BuildingStockDraw.c). Each function returns
 * sprites as an image group, an index added to the group's first image and an offset from the tile's top-left corner.
 */
import { BuildingType } from "../sim/buildMenu.js";

/** Image group of the granary food piles (ImageGroupGranaryFood). */
const GROUP_GRANARY_FOOD = 283;
/** Image group of the fort banners. */
const GROUP_FORT_BANNER = 335;
/** Image group that holds the storage yard top image. */
const GROUP_STORAGE_YARD_TOP = 351;
/** Index of the storage yard top image in its group. */
const STORAGE_YARD_TOP_INDEX = 17;
/** Offset of the storage yard top image. */
const STORAGE_YARD_TOP_OFFSET = Object.freeze({ dx: -4, dy: -42 });
/** Offset of the fort banner. */
const FORT_BANNER_OFFSET = Object.freeze({ dx: 93, dy: -20 });
/** Fort banner image index by the walker type stored in the fort subtype. */
const FORT_BANNER_INDEX = Object.freeze({ 11: 2, 12: 4, 13: 3 });
/** Number of granary pile spots. */
const GRANARY_SPOTS = 8;
/** Pile spots of a granary (offsets from the tile's top-left corner). */
const GRANARY_POSITIONS = Object.freeze([
  [110, -73], [126, -64], [145, -55], [161, -47], [94, -66], [111, -57], [130, -47], [147, -38],
]);
/** First stock level limit of a granary pile, the step between piles and the last limit that counts. */
const GRANARY_FIRST_LIMIT = 600;
const GRANARY_LIMIT_STEP = 400;
const GRANARY_LIMIT_END = 3800;
const GRANARY_LIMIT_CAP = 3200;

/** Image groups of the workshop stock sprites. */
const STOCK = Object.freeze({
  School: 329, Senet: 467, Mortuary: 468, Potter: 469, Recruiter: 470, Wood: 471, Weapons: 472, Reeds: 473,
  Meat: 474, Papyrus: 475, Clay: 476, Barley: 477, Flax: 478, Linen: 479, LampsOil: 738, LampsClay: 739,
  Paint: 740, Artisans: 744,
});
/** Shipwright timber spots by the facing seen from the city view. */
const SHIPWRIGHT_PLACES = Object.freeze([[70, 25], [120, -25], [90, 10], [40, -5]]);
/** Number of facings of a shipwright. */
const SHIPWRIGHT_FACINGS = 4;

/**
 * Port of the Stock helper: one stock sprite whose index is the level capped at the maximum.
 * @param {Array<Object>} out sprites list to append to
 * @param {number} level stock level, negative for none
 * @param {number} maximum highest sprite index
 * @param {number} group image group
 * @param {number} dx offset x
 * @param {number} dy offset y
 * @returns {void}
 */
function stock(out, level, maximum, group, dx, dy) {
  if (level < 0) return;
  out.push({ group, index: Math.min(level, maximum), dx, dy });
}

/**
 * Food piles of a granary (GranaryDrawStores): per listed food one more pile per 400 above 600, none above 3200, drawn
 * on the eight spots in food order.
 * @param {{granaryResourceStored?: ArrayLike<number>}} building granary building
 * @param {number[]} foods listed food resources in native order
 * @returns {Array<{group: number, index: number, dx: number, dy: number}>} sprites
 */
export function granarySprites(building, foods) {
  const piles = new Map();
  for (const resource of foods) {
    const stored = building.granaryResourceStored?.[resource] ?? 0;
    if (stored === 0) continue;
    let count = 0;
    for (let limit = GRANARY_FIRST_LIMIT; limit < GRANARY_LIMIT_END; limit += GRANARY_LIMIT_STEP, count++) {
      if (stored <= Math.min(limit, GRANARY_LIMIT_CAP)) {
        if (count < GRANARY_SPOTS) piles.set(resource, count + 1);
        break;
      }
    }
  }
  const out = [];
  let spot = 0;
  for (const resource of foods) {
    for (let n = piles.get(resource) ?? 0; n > 0 && spot < GRANARY_SPOTS; n--, spot++) {
      out.push({ group: GROUP_GRANARY_FOOD, index: resource - 1, dx: GRANARY_POSITIONS[spot][0], dy: GRANARY_POSITIONS[spot][1] });
    }
  }
  return out;
}

/**
 * Sprites drawn before the animation of a building tile (the fort and storage yard parts of DrawDetail).
 * @param {number} type building type
 * @param {{subtype?: number}} building building record
 * @param {boolean} animated true when the tile's image has animation frames (the storage yard top needs them)
 * @returns {Array<{group: number, index: number, dx: number, dy: number}>} sprites
 */
export function topSprites(type, building, animated) {
  if (type === BuildingType.Fort) {
    if (animated) return [];
    const index = FORT_BANNER_INDEX[building.subtype];
    return index === undefined ? [] : [{ group: GROUP_FORT_BANNER, index, ...FORT_BANNER_OFFSET }];
  }
  return animated ? storageYardTopSprites(type) : [];
}

/**
 * Top image of a storage yard (drawn before and, while animating, again after its animation).
 * @param {number} type building type
 * @returns {Array<{group: number, index: number, dx: number, dy: number}>} the sprite, empty for other types
 */
export function storageYardTopSprites(type) {
  if (type !== BuildingType.StorageYard && type !== BuildingType.StorageYardUp) return [];
  return [{ group: GROUP_STORAGE_YARD_TOP, index: STORAGE_YARD_TOP_INDEX, ...STORAGE_YARD_TOP_OFFSET }];
}

/**
 * Goods stock sprites of a workshop-like building (BuildingDrawStock).
 * @param {number} type building type
 * @param {Object} building building record (storedAmount, secondaryInputStock, templeComplexOrientation)
 * @param {number} orientation city view orientation, 0 to 3
 * @returns {Array<{group: number, index: number, dx: number, dy: number}>} sprites
 */
export function stockSprites(type, building, orientation) {
  const first = Math.trunc(((building.storedAmount ?? 0) - 100) / 100);
  const second = Math.trunc(((building.secondaryInputStock ?? 0) - 100) / 100);
  const out = [];
  switch (type) {
    case BuildingType.SenetHouse: stock(out, first, 2, STOCK.Senet, 107, 5); break;
    case BuildingType.Mortuary: stock(out, first, 4, STOCK.Mortuary, 49, 16); break;
    case BuildingType.ScribalSchool: stock(out, first, 2, STOCK.School, 28, 15); break;
    case BuildingType.Library: stock(out, first, 2, STOCK.School, 61, -13); break;
    case BuildingType.Shipwright:
      if (first >= 0) {
        // The facing byte of the orientation union of the building record.
        let view = (building.templeComplexOrientation ?? 0) - orientation;
        if (view < 0) view += SHIPWRIGHT_FACINGS;
        const place = SHIPWRIGHT_PLACES[view];
        if (place) stock(out, first, 4, STOCK.Wood, place[0], place[1]);
      }
      break;
    case BuildingType.Recruiter:
      stock(out, first, 1, STOCK.Recruiter, 131, 2);
      stock(out, second, 1, STOCK.Flax, 74, 10);
      break;
    case BuildingType.WoodCutter: stock(out, first, 4, STOCK.Wood, 65, 3); break;
    case BuildingType.Brewery: stock(out, first, 2, STOCK.Barley, 43, -1); break;
    case BuildingType.Weaver: stock(out, first, 1, STOCK.Linen, 41, 1); break;
    case BuildingType.Weaponsmith: stock(out, first, 1, STOCK.Weapons, 69, 19); break;
    case BuildingType.Jeweler: stock(out, first, 1, STOCK.Potter, 63, -1); break;
    case BuildingType.Potter: stock(out, first, 1, STOCK.Clay, 65, 20); break;
    case BuildingType.HuntingLodge: stock(out, first, 4, STOCK.Meat, 61, 13); break;
    case BuildingType.CarpentersGuild: stock(out, first, 4, STOCK.Wood, 41, 8); break;
    case BuildingType.CattleRanch: stock(out, first, 1, STOCK.Reeds, 38, 7); break;
    case BuildingType.ReedGatherer: stock(out, first, 4, STOCK.Papyrus, 34, 17); break;
    case BuildingType.PapyrusMaker: stock(out, first, 4, STOCK.Papyrus, 35, 4); break;
    case BuildingType.Brickworks:
      stock(out, second, 1, STOCK.Reeds, 91, 2);
      stock(out, first, 1, STOCK.Clay, 52, -17);
      break;
    case BuildingType.ChariotMaker: stock(out, first, 4, STOCK.Wood, 166, -23); break;
    case BuildingType.Zoo:
      stock(out, first, 2, STOCK.Meat, 200, -10);
      stock(out, second, 2, STOCK.Reeds, 220, 10);
      break;
    case BuildingType.Caesareum:
      stock(out, second, 4, STOCK.Clay, 1, 7);
      stock(out, first, 4, STOCK.Artisans, 46, 12);
      break;
    case BuildingType.Lighthouse:
      stock(out, second, 1, STOCK.LampsOil, 50, 20);
      stock(out, first, 1, STOCK.LampsClay, 15, 8);
      break;
    case BuildingType.SmallRoyalTomb: stock(out, first, 1, STOCK.Paint, 45, 25); break;
    default: break;
  }
  return out;
}
