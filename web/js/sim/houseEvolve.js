/**
 * House evolution for the daily tick: the per-level evolve and devolve rules (population/HouseEvolve.c), the
 * requirements and desirability checks of the house economy (population/HouseEconomy.c, building/TypeQueries.c),
 * the merge, expansion, split and shrink of house footprints (building/HouseMerge.c), and the image refresh of a
 * selected house (population/HouseImageRefresh.c). Also the culture, desirability and goods consumption steps of
 * population/HouseServices.c and population/HouseConsumption.c.
 *
 * House records are plain objects with named fields (the BuildingRecord fields of cityState.js). The house model
 * table is `state.houseModels` (or `context.houseModels`), one entry per house level with the named HouseModel
 * fields: devolveDesirability, evolveDesirability, entertainment, water, religion, education, dentist, courthouse,
 * health, foodTypes, pottery, linen, jewelry, beer. The grids are the construction grids of construction.js.
 *
 * The demand counters (state.city) follow the native requirement checks; the children of a split come from the
 * house allocator (buildingAllocator.js). The garden and routing refresh follows a shrink or an expansion; the
 * full routing rebuild runs at the end of the house tick when an expansion set it.
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { BuildingField, BuildingState, linkRecordAliases } from "./cityState.js";
import { MAP_SIDE, mapTileGridIndex } from "../render/cityGeometry.js";
import { buildingImage, houseLevelImage, houseMergedImage } from "./buildingImages.js";
import { TERRAIN_NOT_CLEAR_BITS } from "./construction.js";
import { clearOwnedTiles, clearedSurfaceOf } from "./buildingTiles.js";
import { allocateHouseRecord } from "./buildingAllocator.js";
import { placeSurfaceSquare, refreshGardenImages, surroundOf } from "./surfaceImages.js";
import {
  buildCitizenRouting, buildNoncitizenRouting, updateCitizenRect, updateNoncitizenRect,
} from "./routingGrids.js";
import { buildingTypesChanged } from "./recordIndex.js";

/**
 * Grid index of a map tile of a house record (native gridStart + y * 228 + x); record x and y are map coordinates.
 * @param {{state: Object}} ctx working context whose state carries gridStart
 * @param {number} x map column
 * @param {number} y map row
 * @returns {number} index into the grids
 */
function recordIndex(ctx, x, y) {
  return mapTileGridIndex(x, y, ctx.state.gridStart);
}

/** Terrain bit of a building tile (TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a garden tile (TerrainFlagGarden), set along a shrunken house. */
const TERRAIN_GARDEN = 32;
/** Tile variant bits used by the merge gate (native tileVariant & 7). */
const VARIANT_MASK = 7;
/** Tile variant at or above which a house does not merge (native check on tileVariant & 7). */
const VARIANT_NO_MERGE = 5;
/** Number of inventory slots of a house (native StockSlots). */
const STOCK_SLOTS = 12;
/** Number of culture gods (native CultureGodsCount). */
const CULTURE_GOD_COUNT = 5;
/** Number of venues in the culture coverage array (native five venue coverages). */
const VENUE_COUNT = 5;
/** Largest desirability level that the evolve rule treats without a model (native level > 18 gives 1000). */
const TOP_EVOLVE_LEVEL = 18;
/** Evolve threshold used above the top house level (native 1000). */
const UNREACHABLE_EVOLVE = 1000;
/** Culture decay floor (native decay stops at 1). */
const CULTURE_DECAY_FLOOR = 1;
/** Entertainment bonuses of the culture step, by venue access (native 10, 20, 30, 40). */
const BOOTH_BONUS = 10;
const BANDSTAND_BONUS = 20;
const PAVILION_BONUS = 30;
const SENET_BONUS = 40;
/** Zoo bonus and the entertainment value that the zoo forces to 100 (native zoo branch). */
const ZOO_BONUS = 40;
const ZOO_CEILING_TRIGGER = 60;
const ENTERTAINMENT_MAX = 100;
/** Desirability steps for water and elevation (native +10, +12, +14, +16, +18). */
const WATER_DESIRABILITY_STEP = 10;
const ELEVATION_STEPS = Object.freeze([10, 12, 14, 16, 18]);
/** Devolve delay counter threshold (native DevolveDue fires after the counter passes 1). */
const DEVOLVE_DELAY_LIMIT = 1;

/** Native house building types (BuildingTypeIds.h): the first and last levels, and the expansion types. */
const HOUSE_FIRST = BuildingType.HouseCrudeHut;
const HOUSE_LAST = BuildingType.HousePalatialEstate;
const HOUSE_STURDY_HUT = BuildingType.HouseSturdyHut;
const HOUSE_MODEST_ESTATE = BuildingType.HouseModestEstate;
const HOUSE_1X1 = BuildingType.HouseSpaciousApartment;
const HOUSE_COMMON_RESIDENCE = BuildingType.HouseCommonResidence;
const HOUSE_COMMON_MANOR = BuildingType.HouseCommonManor;
const HOUSE_FANCY_RESIDENCE = BuildingType.HouseFancyResidence;
const HOUSE_STATELY_MANOR = BuildingType.HouseStatelyManor;

/** Extra goods used on each day phase (native extraUse table of HouseConsumption.c). */
const EXTRA_GOOD_USE = Object.freeze([[1, 1, 0], [0, 0, 1], [0, 1, 1], [0, 0, 1]]);

/** Tile steps (dx, dy) of the square tiles of a 2x2, 3x3 or 4x4 house, in native order (expansionTiles). */
const SQUARE_TILE_STEPS = Object.freeze([
  [0, 0], [1, 0], [0, 1], [1, 1], [2, 0], [2, 1], [2, 2], [1, 2], [0, 2],
  [3, 0], [3, 1], [3, 2], [3, 3], [2, 3], [1, 3], [0, 3],
].map((step) => Object.freeze(step)));
/** Expansion directions (dx, dy) of the square origin relative to the house tile: top, right, bottom, left (native expansionDeltas). */
const EXPANSION_DIRECTIONS = Object.freeze([[0, 0], [-1, -1], [-1, 0], [0, -1]].map((d) => Object.freeze(d)));
/** Number of search passes of the expansion square test (native BuildingHouseCanExpand). */
const EXPANSION_PASSES = 3;
/** Last pass of the expansion square test, which also accepts garden tiles (native pass two). */
const EXPANSION_GARDEN_PASS = 2;
/** Tiles of the 2x2 merge square: the first four square tile steps (native HouseTryMerge). */
const MERGE_TILE_COUNT = 4;
/** Native state of a record deleted by the game (BuildingStateDeletedByGame). */
const DELETED_BY_GAME = BuildingState.DeletedByGame;
/** Inventory slots of the goods foods (native FoodIndex); grain and meat resources use resource minus one. */
const FOOD_SLOT_OF_GOODS = Object.freeze(new Map([
  [ResourceId.Pottery, 9], [ResourceId.Beer, 8], [ResourceId.Linen, 10], [ResourceId.LuxuryGoods, 11],
]));

/**
 * Converts a number to a signed 8-bit value, as the native int8 casts do.
 * @param {number} value any integer
 * @returns {number} the value wrapped to -128..127
 */
export function toInt8(value) {
  return ((value & 255) << 24) >> 24;
}

/**
 * Reads a numeric field of a record, with 0 for a missing field.
 * @param {Object} record building record
 * @param {string} name field name
 * @returns {number} the field value or 0
 */
function field(record, name) {
  return record[name] ?? 0;
}

/**
 * City state view that the routing functions read, with the grids of the working context (the grids the house
 * evolve pass writes).
 * @param {Object} ctx working context
 * @returns {Object} a shallow copy of the city state whose grids are ctx.grids
 */
function routingState(ctx) {
  return { ...ctx.state, grids: ctx.grids };
}

/**
 * Builds the working context of one evolve pass from the state and the host context.
 * @param {Object} state city state with buildings, grids and optional houseModels
 * @param {Object} context host context: grids, houseModels, imageContext, housesFrozen, variantAt (optional tile
 *   variant hook; the grid random byte otherwise), foodResources, luxuryKindsAvailable
 * @returns {Object} the working context
 */
function evolveContext(state, context) {
  return {
    state,
    grids: context.grids ?? state.grids,
    models: context.houseModels ?? state.houseModels ?? [],
    imageContext: context.imageContext ?? null,
    housesFrozen: context.housesFrozen === true,
    variantAt: context.variantAt ?? null,
    foods: context.foodResources ?? state.foodConfig?.foodResources ?? [],
    luxuryKinds: context.luxuryKindsAvailable ?? state.city?.luxuryKindsAvailable ?? 0,
    changes: 0,
    routingDirty: false,
  };
}

/**
 * Image id of a house level for a tile variant, or 0 without an image context (native HouseChangeTypeImage for an
 * unmerged house: the variant is masked by the variant count of the level).
 * @param {Object} ctx working context
 * @param {number} type house BuildingType
 * @param {number} variant tile variant byte
 * @returns {number} runtime image id
 */
function levelImage(ctx, type, variant) {
  return ctx.imageContext ? houseLevelImage(ctx.imageContext, type, variant) : 0;
}

/**
 * Tile variant byte of a grid index: the context hook when given, else the grid random byte (native tileVariant).
 * @param {Object} ctx working context
 * @param {number} index grid index
 * @returns {number} the variant byte
 */
function tileVariant(ctx, index) {
  if (ctx.variantAt) return ctx.variantAt(index);
  return ctx.grids.random?.[index] ?? 0;
}

/**
 * Grid index of a map tile, or -1 when it lies outside the grid arrays. Native code reads such tiles without a
 * check; the map border is blocked terrain, so an outside tile is treated as never clear.
 * @param {Object} ctx working context
 * @param {number} x map column
 * @param {number} y map row
 * @returns {number} grid index or -1
 */
function tileIndex(ctx, x, y) {
  const index = recordIndex(ctx, x, y);
  return index >= 0 && index < ctx.grids.terrain.length ? index : -1;
}

/**
 * Image of a house level without the tile parity: the level's image group plus its unmerged offset (native
 * LevelImage). Zero without an image context.
 * @param {Object} ctx working context
 * @param {number} type house BuildingType
 * @returns {number} runtime image id
 */
function baseLevelImage(ctx, type) {
  return ctx.imageContext ? houseLevelImage(ctx.imageContext, type, 0) : 0;
}

/**
 * Image of a house level plus the tile parity of a grid index, the parity not masked by the variant count (native
 * Parity + LevelImage). Zero without an image context.
 * @param {Object} ctx working context
 * @param {number} type house BuildingType
 * @param {number} index grid index whose variant gives the parity
 * @returns {number} runtime image id
 */
function parityLevelImage(ctx, type, index) {
  if (!ctx.imageContext) return 0;
  return houseLevelImage(ctx.imageContext, type, 0) + (tileVariant(ctx, index) & 1);
}

/**
 * Image id of a merged 2x2 house of a type (native HouseMergeTo2x2 image), or 0 without an image context.
 * @param {Object} ctx working context
 * @param {number} type house BuildingType
 * @returns {number} runtime image id
 */
function mergedImage(ctx, type) {
  return ctx.imageContext ? houseMergedImage(ctx.imageContext, type) : 0;
}

/**
 * Paints a square footprint of a building (native MapPlaceSurfaceSquare): the building id, terrain bit, image, footprint
 * side and the place inside the square on every tile, and the draw flag on the corner tile of the view.
 * @param {Object} ctx working context
 * @param {number} id building record index
 * @param {number} x corner column
 * @param {number} y corner row
 * @param {number} size side in tiles
 * @param {number} image runtime image id
 * @returns {void}
 */
function placeSquare(ctx, id, x, y, size, image) {
  const index = recordIndex(ctx, x, y);
  const { state, grids, imageContext } = ctx;
  placeSurfaceSquare(grids, index % MAP_SIDE, Math.trunc(index / MAP_SIDE), size, size, image, TERRAIN_BUILDING,
    state.cityOrientation ?? grids.orientation ?? 0, id, imageContext ? surroundOf(state, imageContext) : null);
}

/**
 * Redraws the garden tiles of the map (native MapRefreshGardens): the blocks take the draw corner of the city
 * orientation, and the ground around each block is redrawn.
 * @param {Object} ctx working context
 * @returns {void}
 */
function refreshGardens(ctx) {
  const { state, grids, imageContext } = ctx;
  refreshGardenImages(grids, imageContext, state.cityOrientation ?? grids.orientation ?? 0,
    imageContext ? surroundOf(state, imageContext) : null);
}

/**
 * Empties the footprint of a building record (the tile part of native MapClearBuildingTiles).
 * @param {Object} ctx working context
 * @param {number} id building record index
 * @param {Object} record the record whose footprint is cleared
 * @returns {void}
 */
function clearTiles(ctx, id, record) {
  const { state, grids } = ctx;
  clearOwnedTiles(grids, id, record, clearedSurfaceOf({ ...state, grids }, ctx.imageContext), state.gridStart, null,
    (state.rubbleTypes ??= new Map()));
}

/**
 * Changes the type of a house and its level (subtype = type - first house type) and repaints it, merged or not
 * (native HouseChangeTypeImage through EvolveChangeType).
 * @param {Object} ctx working context
 * @param {number} id house record index
 * @param {number} type new house BuildingType
 * @returns {void}
 */
function changeType(ctx, id, type) {
  const record = ctx.state.buildings[id];
  record.buildingType = type;
  buildingTypesChanged();
  record.subtype = type - HOUSE_FIRST;
  const image = record.houseIsMerged
    ? mergedImage(ctx, type)
    : levelImage(ctx, type, tileVariant(ctx, record.gridOffset));
  placeSquare(ctx, id, record.x, record.y, Math.max(1, field(record, "size")), image);
}

/**
 * Changes the type of a house outside the evolve pass (native MigrantHouseType through EvolveChange, which is
 * HouseChangeTypeImage): an immigrant moving into an empty vacant lot turns it into a crude hut.
 * @param {Object} state city state with buildings, grids and the evolve context (state.evolveContext)
 * @param {number} id house record index
 * @param {number} type new house BuildingType
 * @returns {void}
 */
export function changeHouseType(state, id, type) {
  changeType(evolveContext(state, state.evolveContext ?? {}), id, type);
}

/**
 * Turns an emptied house back into vacant lots (native HouseChangeToVacantLots): the record becomes a crude hut of level
 * 0 with the vacant lot image; a merged house is split into four one-tile lots, the three new ones allocated as houses
 * with no people.
 * @param {Object} state city state with buildings, grids, currentPlayer and the evolve context (state.evolveContext)
 * @param {number} id house record index
 * @returns {void}
 */
export function changeHouseToVacantLots(state, id) {
  const ctx = evolveContext(state, state.evolveContext ?? {});
  const record = state.buildings[id];
  const image = ctx.imageContext ? buildingImage(ctx.imageContext, BuildingType.HouseCrudeHut) : 0;
  record.buildingType = BuildingType.HouseCrudeHut;
  buildingTypesChanged();
  record.subtype = 0;
  if (!record.houseIsMerged) {
    ctx.grids.images[record.gridOffset] = image;
    return;
  }
  clearTiles(ctx, id, record);
  record.houseIsMerged = 0;
  record.size = 1;
  record.houseSize = 1;
  placeSquare(ctx, id, record.x, record.y, 1, image);
  const owner = state.currentPlayer ?? 0;
  for (const [dx, dy] of [[1, 0], [0, 1], [1, 1]]) {
    const child = allocateHouseRecord(state, owner, record.buildingType, record.x + dx, record.y + dy, 0, 0);
    // Native DrawNew also writes record 0 after a failed allocation; the port has no record 0 to write.
    const lot = state.buildings[child];
    if (!lot) continue;
    lot.housePopulation = 0;
    lot.distanceFromEntry = 0;
    placeSquare(ctx, child, lot.x, lot.y, 1, image);
  }
}

/**
 * Repaints the selected house while the houses are frozen, as native HouseRefreshSelectedImage: returns 1 (stop)
 * when frozen, else 0 (continue with the evolve rules).
 * @param {Object} ctx working context
 * @param {number} id house record index
 * @returns {number} 1 when the evolve rules must stop, 0 otherwise
 */
function refreshSelectedImage(ctx, id) {
  if (!ctx.housesFrozen) return 0;
  const record = ctx.state.buildings[id];
  if (!record.houseIsMerged) changeType(ctx, id, record.buildingType);
  return 1;
}

/**
 * Goods required at a level for a house of the given size (native GoodsRequired): a one-tile house needs a
 * quarter, rounded up and at least one, when the level asks for any.
 * @param {number} quantity model quantity of the level
 * @param {number} size house footprint side
 * @returns {number} the quantity the house must hold
 */
function goodsRequired(quantity, size) {
  if (size === 1 && quantity > 0) return Math.max(1, Math.trunc((quantity + 2) / 4));
  return quantity;
}

/**
 * Stock of a food in a house (native FoodStock): the inventory slot of the goods foods, or the word before the
 * inventory for any other resource.
 * @param {Object} record house record
 * @param {number} resource food resource id
 * @returns {number} stored amount
 */
function foodStock(record, resource) {
  const grain = resource >= ResourceId.Grain && resource <= ResourceId.GameMeat;
  const slot = grain ? resource - ResourceId.Grain : (FOOD_SLOT_OF_GOODS.get(resource) ?? -1);
  if (slot < 0) return record.houseStockBeforeInventory ?? 0;
  return record.houseInventory?.[slot] ?? 0;
}

/**
 * Number of the city's food resources a house holds right now (native FoodVarieties).
 * @param {Object} ctx working context with the food resource list
 * @param {Object} record house record
 * @returns {number} the count of foods in stock
 */
function foodVarieties(ctx, record) {
  let count = 0;
  for (const resource of ctx.foods ?? []) {
    if (resource && foodStock(record, resource) !== 0) count++;
  }
  return count;
}

/**
 * Checks the requirements of a house for its current level, or for the next level when `next` is true (native
 * HouseCheckRequirements). A missing model passes. Each unmet requirement and each requirement that the house
 * counts as needed adds one to the city demand counter of that requirement (state.city, DemandUnmet / DemandCount).
 * The goods checks (pottery, beer, linen, jewelry) fail without a counter, as native does.
 * @param {Object} ctx working context
 * @param {Object} record house record
 * @param {boolean} next whether to check the next level
 * @returns {boolean} true when the requirements are met
 */
export function houseRequirementsMet(ctx, record, next) {
  const level = field(record, "subtype") + (next ? 1 : 0);
  const model = ctx.models[level];
  if (!model) return true;
  const city = ctx.state?.city ?? null;
  const unmet = (key) => {
    countDemand(city, key);
    return false;
  };
  const size = field(record, "size");
  const pottery = goodsRequired(model.pottery ?? 0, size);
  const linen = goodsRequired(model.linen ?? 0, size);
  const jewelry = goodsRequired(model.jewelry ?? 0, size);
  const beer = goodsRequired(model.beer ?? 0, size);
  const water = model.water ?? 0;
  if (!record.waterAccessState) {
    if (water >= 2) return unmet("housesMissingWater");
    if (water === 1 && !record.hasWellAccess) return unmet("housesMissingWell");
  }
  const entertainment = model.entertainment ?? 0;
  const entertainmentHave = field(record, "houseEntertainment");
  if (entertainmentHave < entertainment) {
    return unmet(entertainmentHave ? "housesMissingMoreEntertainment" : "housesMissingEntertainment");
  }
  const education = model.education ?? 0;
  const educationHave = toInt8(field(record, "houseEducationLevel"));
  if (educationHave < education) {
    return unmet(educationHave ? "housesMissingMoreEducation" : "housesMissingEducation");
  }
  if (education === 2) {
    countDemand(city, "housesRequiringSchool");
    countDemand(city, "housesRequiringLibrary");
  } else if (education === 1) {
    countDemand(city, "housesRequiringSchool");
  }
  const religion = model.religion ?? 0;
  if (field(record, "houseGodCount") < religion) {
    if (religion === 1) return unmet("housesMissingReligion");
    if (religion === 2) return unmet("housesMissingSecondReligion");
    if (religion === 3) return unmet("housesMissingThirdReligion");
  } else if (religion > 0) {
    countDemand(city, "housesRequiringReligion");
  }
  const dentist = model.dentist ?? 0;
  if (field(record, "houseDentistAccess") < dentist) return unmet("housesMissingDentist");
  if (dentist === 1) countDemand(city, "housesRequiringDentist");
  const courthouse = model.courthouse ?? 0;
  const courthouseHave = field(record, "houseCourthouseAccess");
  if (courthouseHave < courthouse) {
    return unmet(courthouseHave ? "housesMissingCourthouse" : "housesMissingAnyCourthouse");
  }
  if (courthouse === 2) {
    countDemand(city, "housesRequiringCourthouse");
    countDemand(city, "housesRequiringMoreCourthouse");
  } else if (courthouse === 1) {
    countDemand(city, "housesRequiringCourthouse");
  }
  const health = model.health ?? 0;
  if (toInt8(field(record, "houseHealthLevel")) < health) {
    return unmet(health >= 2 ? "housesMissingMoreHealth" : "housesMissingHealth");
  }
  if (health > 0) countDemand(city, "housesRequiringHealth");
  if (foodVarieties(ctx, record) < (model.foodTypes ?? 0)) return unmet("housesMissingFood");
  if (field(record, "housePottery") < pottery) return false;
  if (beer && field(record, "houseBeer") <= 0) return false;
  if (field(record, "houseLinen") < linen) return false;
  if (field(record, "houseJewelry") < jewelry) return false;
  if (jewelry >= 2 && ctx.luxuryKinds < 2) return unmet("housesMissingSecondLuxury");
  return true;
}

/**
 * Adds one to a city demand counter (native DemandCount). Without a city record nothing is counted.
 * @param {Object | null} city city state record, or null
 * @param {string} key counter name on the city record
 * @returns {void}
 */
function countDemand(city, key) {
  if (city) city[key] = (city[key] ?? 0) + 1;
}

/** Pairs of unused demand cells whose first value the demand reset clears (native CityHousesResetDemands). */
const UNUSED_DEMAND_PAIRS = 4;
/** City demand counters that the house tick clears before the evolve pass (native CityHousesResetDemands). */
const HOUSE_DEMAND_COUNTERS = Object.freeze([
  "housesMissingWater", "housesMissingWell", "housesMissingMoreEntertainment", "housesMissingEntertainment",
  "housesMissingMoreEducation", "housesMissingEducation", "housesMissingReligion", "housesMissingSecondReligion",
  "housesMissingThirdReligion", "housesMissingDentist", "housesMissingCourthouse", "housesMissingHealth",
  "housesMissingMoreHealth", "housesMissingFood", "housesRequiringSchool", "housesRequiringLibrary",
  "housesRequiringDentist", "housesRequiringCourthouse", "housesRequiringHealth", "housesRequiringReligion",
  "housesMissingAnyCourthouse", "housesRequiringMoreCourthouse",
]);

/**
 * Clears the house demand counters of the city (native CityHousesResetDemands, the first step of the house tick).
 * housesMissingSecondLuxury is not in the native list and keeps its value.
 * @param {Object} state city state with the city record
 * @returns {void}
 */
export function resetHouseDemands(state) {
  const city = state.city;
  if (!city) return;
  for (const key of HOUSE_DEMAND_COUNTERS) city[key] = 0;
  // The native reset also clears a counter nothing counts and the first value of four unused pairs.
  city.unusedHouseDemand = 0;
  const spare = city.unusedDemandCounters;
  if (spare) for (let pair = 0; pair < UNUSED_DEMAND_PAIRS; pair += 1) spare[pair * 2] = 0;
}

/**
 * Desirability status of a house (native HouseCheckDesirability): -1 below the devolve threshold, else 1 when the
 * evolve threshold is reached and 0 when not.
 * @param {Object} ctx working context
 * @param {Object} record house record
 * @returns {number} -1, 0 or 1
 */
export function houseDesirabilityStatus(ctx, record) {
  const level = field(record, "subtype");
  const model = ctx.models[level] ?? {};
  const desirability = field(record, "houseDesirability");
  if (desirability <= (model.devolveDesirability ?? 0)) return -1;
  const evolve = level > TOP_EVOLVE_LEVEL ? UNREACHABLE_EVOLVE : (model.evolveDesirability ?? 0);
  return evolve <= desirability ? 1 : 0;
}

/**
 * Reason code of the first unmet requirement of a house level (native HouseUnmetReason); 0 when all are met. The
 * codes are entries of the house text group (1 to 29, with 30 added for the next level; 68 to 74 for goods).
 * @param {Object} ctx working context with models and luxuryKinds
 * @param {Object} record house record
 * @param {boolean} next whether the requirements of the next level are checked
 * @returns {number} reason code, 0 when the requirements are met
 */
export function houseUnmetReason(ctx, record, next) {
  const model = ctx.models[field(record, "subtype") + (next ? 1 : 0)];
  if (!model) return 0;
  const offset = next ? 30 : 0;
  const size = field(record, "size");
  const water = model.water ?? 0;
  if (water === 1 && !record.waterAccessState && !record.hasWellAccess) return 1 + offset;
  if (water === 2 && !record.waterAccessState) return 2 + offset;
  const entertainment = field(record, "houseEntertainment");
  const wantedEntertainment = model.entertainment ?? 0;
  if (entertainment < wantedEntertainment) {
    if (!entertainment) return 3 + offset;
    return (wantedEntertainment < 10 ? 4 : wantedEntertainment < 25 ? 5 : wantedEntertainment < 50 ? 6
      : wantedEntertainment < 80 ? 7 : 8) + offset;
  }
  const foodTypes = model.foodTypes ?? 0;
  if (foodVarieties(ctx, record) < foodTypes && foodTypes >= 1 && foodTypes <= 3) return foodTypes + 8 + offset;
  const education = model.education ?? 0;
  if (toInt8(field(record, "houseEducationLevel")) < education) {
    if (education === 1) return 14 + offset;
    if (education === 2) {
      if (field(record, "houseSchoolAccess")) return 15 + offset;
      if (field(record, "houseLibraryAccess")) return 16 + offset;
    } else if (education === 3 && !next) return 17;
  }
  if (field(record, "houseCourthouseAccess") < (model.courthouse ?? 0)) return 18 + offset;
  const pottery = goodsRequired(model.pottery ?? 0, size);
  if (field(record, "housePottery") < pottery) return 19 + offset;
  const religion = model.religion ?? 0;
  if (field(record, "houseGodCount") < religion && religion >= 1 && religion <= 3) return religion + 19 + offset;
  if (field(record, "houseDentistAccess") < (model.dentist ?? 0)) return 23 + offset;
  const health = model.health ?? 0;
  if (toInt8(field(record, "houseHealthLevel")) < health) {
    if (health === 1) return 24 + offset;
    return (field(record, "housePhysicianAccess") ? 25 : 26) + offset;
  }
  const beer = goodsRequired(model.beer ?? 0, size);
  if (field(record, "houseBeer") < beer) return 29 + offset;
  const linen = goodsRequired(model.linen ?? 0, size);
  if (field(record, "houseLinen") < linen) return 27 + offset;
  const jewelry = goodsRequired(model.jewelry ?? 0, size);
  if (field(record, "houseJewelry") < jewelry) return next ? 68 : 72;
  if (jewelry > 1 && ctx.luxuryKinds < 2) return next ? 74 : 70;
  return 0;
}

/**
 * Evolve text code of a house (native HouseUpdateEvolveText): the reason the house does not evolve, devolve or
 * is at its top level. 0 when the desirability is below the devolve threshold.
 * @param {Object} ctx working context with models and luxuryKinds
 * @param {Object} record house record
 * @param {boolean} negativeInfluence whether a nearby building lowers the desirability (the window's worst search)
 * @param {boolean} noSpaceToExpand whether the house has no space to expand
 * @returns {number} evolve text code (house text group entry)
 */
export function houseEvolveText(ctx, record, negativeInfluence, noSpaceToExpand) {
  const level = field(record, "subtype");
  const model = ctx.models[level] ?? {};
  const desirability = field(record, "houseDesirability");
  if (desirability <= (model.devolveDesirability ?? 0)) return 0;
  const mode = desirability >= (model.evolveDesirability ?? 0);
  const current = houseUnmetReason(ctx, record, false);
  if (current) return current;
  if (level >= TOP_EVOLVE_LEVEL + 1) return 60;
  if (!mode) return negativeInfluence ? 62 : 30;
  const next = houseUnmetReason(ctx, record, true);
  if (next) return next;
  return noSpaceToExpand ? 64 : 61;
}

/**
 * Evaluates the evolve status of a house (native Evaluate): the desirability, then the current requirements (a
 * failure gives -1), then with `recheck` the next level's requirements when the desirability passed.
 * @param {Object} ctx working context
 * @param {Object} record house record
 * @param {boolean} recheck whether to check the next level
 * @returns {number} -1, 0 or 1
 */
function evaluate(ctx, record, recheck) {
  let status = houseDesirabilityStatus(ctx, record);
  if (!houseRequirementsMet(ctx, record, false)) return -1;
  if (recheck && status === 1) status = houseRequirementsMet(ctx, record, true) ? 1 : 0;
  return status;
}

/**
 * Advances the devolve delay of a house and tells whether the devolve fires now (native DevolveDue).
 * @param {Object} record house record
 * @returns {boolean} true when the devolve fires
 */
function devolveDue(record) {
  const delay = field(record, "houseDevolveDelay");
  if (delay <= DEVOLVE_DELAY_LIMIT) {
    record.houseDevolveDelay = delay + 1;
    return false;
  }
  record.houseDevolveDelay = 0;
  return true;
}

/**
 * Tests whether a building is a house in the native sense (a house with a population record).
 * @param {Object | undefined} record building record
 * @returns {boolean} true for an in-use house
 */
function isHouse(record) {
  return !!record && record.state === BuildingState.InUse && field(record, "houseSize") !== 0;
}

/**
 * Whether a house is one of the neighbours an expansion may absorb or split (native HouseExpansionNeighbourMatches):
 * the house itself, or an in-use house of at most the same level.
 * @param {Object} ctx working context
 * @param {number} tileId building id on the tile
 * @param {number} id expanding house record index
 * @returns {boolean} true when the tile's house may be part of the square
 */
function houseExpansionNeighbourMatches(ctx, tileId, id) {
  if (tileId === id) return true;
  const other = ctx.state.buildings[tileId];
  return !!other && other.state === BuildingState.InUse && field(other, "houseSize") !== 0 &&
    other.subtype <= ctx.state.buildings[id].subtype;
}

/**
 * Finds the square of an expansion (native BuildingHouseCanExpand): the directions top, right, bottom and left are
 * tried in order over three passes. Pass one needs the tiles to be neighbour houses; pass two accepts clear tiles
 * and neighbour houses; pass three also accepts garden tiles. The first fitting origin is stored in ctx.expansion.
 * Sets houseNoSpaceToExpand only when no square fits (as native).
 * @param {Object} ctx working context
 * @param {number} id house record index
 * @param {number} tiles tiles of the square (4, 9 or 16)
 * @returns {boolean} true when an expansion square was found
 */
function canExpand(ctx, id, tiles) {
  const record = ctx.state.buildings[id];
  for (let pass = 0; pass < EXPANSION_PASSES; pass++) {
    for (const [dx, dy] of EXPANSION_DIRECTIONS) {
      let count = 0;
      for (let i = 0; i < tiles; i++) {
        const [sx, sy] = SQUARE_TILE_STEPS[i];
        const index = tileIndex(ctx, record.x + dx + sx, record.y + dy + sy);
        if (index < 0) continue;
        const houseOnTile = houseExpansionNeighbourMatches(ctx, ctx.grids.buildingIds[index], id);
        if (pass === 0) {
          if ((ctx.grids.terrain[index] & TERRAIN_BUILDING) !== 0 && houseOnTile) count++;
          continue;
        }
        const blocked = (ctx.grids.terrain[index] & ~TERRAIN_NOT_CLEAR_BITS) >>> 0;
        if (blocked === 0) count++;
        if ((blocked & TERRAIN_BUILDING) !== 0) {
          if (houseOnTile) count++;
        } else if (pass === EXPANSION_GARDEN_PASS && (blocked & TERRAIN_GARDEN) !== 0) {
          count++;
        }
      }
      if (count === tiles) {
        ctx.expansion = { x: record.x + dx, y: record.y + dy };
        return true;
      }
    }
  }
  record.houseNoSpaceToExpand = 1;
  return false;
}

/**
 * Splits the neighbour houses inside an expansion square (native HouseSplitNeighbours): merged houses split into
 * their parts, 2x2 and 3x3 houses split into single houses. The square is ctx.expansion.
 * @param {Object} ctx working context
 * @param {number} id expanding house record index
 * @param {number} tiles tiles of the square
 * @returns {void}
 */
function splitNeighbours(ctx, id, tiles) {
  for (let i = 0; i < tiles; i++) {
    const [sx, sy] = SQUARE_TILE_STEPS[i];
    const index = tileIndex(ctx, ctx.expansion.x + sx, ctx.expansion.y + sy);
    if (index < 0 || (ctx.grids.terrain[index] & TERRAIN_BUILDING) === 0) continue;
    const other = ctx.grids.buildingIds[index];
    const record = ctx.state.buildings[other];
    if (other === id || !record || field(record, "houseSize") === 0) continue;
    if (record.houseIsMerged === 1) splitHouse(ctx, other, 2, -1);
    else if (record.size === 2) splitHouse(ctx, other, 2, HOUSE_1X1);
    else if (record.size === 3) splitHouse(ctx, other, 3, HOUSE_1X1);
  }
}

/**
 * Splits a house into n x n single houses (native Split): the parent keeps the remainder and one share, and each
 * child gets one share, placed in row order. Every part is painted with its level image and tile parity.
 * @param {Object} ctx working context
 * @param {number} id house record index
 * @param {number} n side of the split
 * @param {number} newType BuildingType for the parts, or -1 to keep the type
 * @returns {void}
 */
function splitHouse(ctx, id, n, newType) {
  const record = ctx.state.buildings[id];
  const parts = n * n;
  const people = field(record, "housePopulation");
  const inventory = record.houseInventory ?? Array.from({ length: STOCK_SLOTS }, () => 0);
  const share = inventory.map((value) => Math.trunc(value / parts));
  const rest = inventory.map((value) => value % parts);
  clearTiles(ctx, id, record);
  if (newType >= 0) {
    record.buildingType = newType;
    buildingTypesChanged();
    record.subtype = newType - HOUSE_FIRST;
  }
  record.size = 1;
  record.houseSize = 1;
  record.houseIsMerged = 0;
  record.housePopulation = (people % parts) + Math.trunc(people / parts);
  record.houseInventory = rest.map((value, i) => value + share[i]);
  record.distanceFromEntry = 0;
  placeSquare(ctx, id, record.x, record.y, 1, parityLevelImage(ctx, record.buildingType, record.gridOffset));
  const owner = ctx.state.currentPlayer ?? 0;
  for (let row = 0; row < n; row++) {
    for (let col = row === 0 ? 1 : 0; col < n; col++) {
      const type = newType >= 0 ? newType : record.buildingType;
      const child = allocateHouseRecord(ctx.state, owner, type, record.x + col, record.y + row, 0, 0);
      const k = ctx.state.buildings[child] ?? (ctx.state.buildings[child] = linkRecordAliases({ id: child, state: BuildingState.Unused }, BuildingField));
      k.housePopulation = Math.trunc(people / parts);
      k.houseInventory = share.slice();
      k.distanceFromEntry = 0;
      placeSquare(ctx, child, k.x ?? 0, k.y ?? 0, 1, parityLevelImage(ctx, record.buildingType, k.gridOffset ?? 0));
    }
  }
}

/**
 * Shrinks an n x n house to (n - 1) x (n - 1) with the given type and level (native Shrink): the parts of the
 * removed row and column become garden tiles.
 * @param {Object} ctx working context
 * @param {number} id house record index
 * @param {number} n current side
 * @param {number} parts share divisor of the stock (6 or 8, native)
 * @param {number} type new house BuildingType
 * @param {boolean} withParity whether the tile parity adds to the image
 * @returns {void}
 */
function shrinkHouse(ctx, id, n, parts, type, withParity) {
  const record = ctx.state.buildings[id];
  const m = n - 1;
  const people = field(record, "housePopulation");
  const inventory = record.houseInventory ?? Array.from({ length: STOCK_SLOTS }, () => 0);
  const share = inventory.map((value) => Math.trunc(value / parts));
  const rest = inventory.map((value) => value % parts);
  clearTiles(ctx, id, record);
  record.buildingType = type;
  buildingTypesChanged();
  record.subtype = type - HOUSE_FIRST;
  record.size = m;
  record.houseSize = m;
  record.houseIsMerged = 0;
  record.housePopulation = Math.trunc(people / parts) + (people % parts);
  record.houseInventory = rest.map((value, i) => value + share[i]);
  record.distanceFromEntry = 0;
  const image = withParity ? parityLevelImage(ctx, type, record.gridOffset) : baseLevelImage(ctx, type);
  placeSquare(ctx, id, record.x, record.y, m, image);
  for (let i = 0; i < n; i++) {
    ctx.grids.terrain[recordIndex(ctx, record.x + m, record.y + i)] |= TERRAIN_GARDEN;
    ctx.grids.terrain[recordIndex(ctx, record.x + i, record.y + m)] |= TERRAIN_GARDEN;
  }
  refreshGardens(ctx);
  updateCitizenRect(routingState(ctx), record.x, record.y, record.x + m, record.y + m, 1);
  updateNoncitizenRect(routingState(ctx), record.x, record.y, record.x + m, record.y + m);
}

/**
 * Collects the people and stock of the other houses inside the expansion square (native EvolveCollectStock /
 * BuildingHouseCollectExpansionStock). A house is counted once per tile it covers, as native does; each counted
 * house loses its population and is marked deleted by the game. Its inventory and tiles stay as native leaves them.
 * @param {Object} ctx working context with ctx.expansion set
 * @param {number} id expanding house record index
 * @param {number} tiles tiles of the square
 * @returns {{people: number, stock: number[]}} the collected population and stock slots
 */
function collectStock(ctx, id, tiles) {
  const stock = Array.from({ length: STOCK_SLOTS }, () => 0);
  let people = 0;
  for (let i = 0; i < tiles; i++) {
    const [sx, sy] = SQUARE_TILE_STEPS[i];
    const index = tileIndex(ctx, ctx.expansion.x + sx, ctx.expansion.y + sy);
    if (index < 0 || (ctx.grids.terrain[index] & TERRAIN_BUILDING) === 0) continue;
    const donorId = ctx.grids.buildingIds[index];
    if (donorId === id) continue;
    const donor = ctx.state.buildings[donorId];
    if (!donor || field(donor, "houseSize") === 0) continue;
    people += field(donor, "housePopulation");
    (donor.houseInventory ?? []).forEach((value, slot) => { stock[slot] += value; });
    donor.housePopulation = 0;
    donor.state = DELETED_BY_GAME;
  }
  return { people, stock };
}

/**
 * Absorbs collected people and stock into a house (native Absorb).
 * @param {Object} record house record
 * @param {number} people collected population
 * @param {number[]} stock collected stock slots
 * @returns {void}
 */
function absorb(record, people, stock) {
  record.housePopulation = field(record, "housePopulation") + people;
  const inventory = record.houseInventory ?? Array.from({ length: STOCK_SLOTS }, () => 0);
  record.houseInventory = inventory.map((value, i) => value + (stock[i] ?? 0));
}

/**
 * Expands a house to a larger square with the given type and level (native Expand2x2, 3x3 and 4x4): the house
 * absorbs the collected people and stock, is painted with its level image (with the tile parity when asked) and
 * moves to the expansion origin.
 * @param {Object} ctx working context with ctx.expansion set
 * @param {number} id house record index
 * @param {number} type new house BuildingType
 * @param {number} size new side
 * @param {boolean} withParity whether the tile parity adds to the image
 * @param {{people: number, stock: number[]}} collected people and stock from collectStock
 * @returns {void}
 */
function expandHouse(ctx, id, type, size, withParity, collected) {
  const record = ctx.state.buildings[id];
  record.buildingType = type;
  buildingTypesChanged();
  record.subtype = type - HOUSE_FIRST;
  record.size = size;
  record.houseSize = size;
  absorb(record, collected.people, collected.stock);
  const image = withParity ? parityLevelImage(ctx, type, record.gridOffset) : baseLevelImage(ctx, type);
  clearTiles(ctx, id, record);
  record.x = ctx.expansion.x;
  record.y = ctx.expansion.y;
  record.gridOffset = recordIndex(ctx, record.x, record.y);
  placeSquare(ctx, id, record.x, record.y, size, image);
}

/**
 * Expands a house to 2x2, 3x3 or 4x4 (native Expand with the EvolveExpand guards). Returns without change when the
 * square does not fit.
 * @param {Object} ctx working context
 * @param {number} id house record index
 * @param {number} tiles 4, 9 or 16
 * @returns {void}
 */
function expandSquare(ctx, id, tiles) {
  if (!canExpand(ctx, id, tiles)) return;
  const record = ctx.state.buildings[id];
  if (tiles === 4) record.houseIsMerged = 0;
  splitNeighbours(ctx, id, tiles);
  const collected = collectStock(ctx, id, tiles);
  if (tiles === 4) expandHouse(ctx, id, HOUSE_COMMON_RESIDENCE, 2, true, collected);
  else if (tiles === 9) expandHouse(ctx, id, HOUSE_COMMON_MANOR, 3, false, collected);
  else expandHouse(ctx, id, HOUSE_MODEST_ESTATE, 4, false, collected);
  ctx.routingDirty = true;
  refreshGardens(ctx);
  ctx.changes++;
}

/**
 * Tries to merge a house with the three neighbours of its 2x2 square (native HouseTryMerge): the house must be
 * unmerged and in a permitted variant, and the other three tiles must hold unmerged houses of the same level. The
 * merged house keeps the square origin of its own tile and absorbs the people and stock of the square.
 * @param {Object} ctx working context
 * @param {number} id house record index
 * @returns {boolean} true when the house merged
 */
function tryMerge(ctx, id) {
  const record = ctx.state.buildings[id];
  if (record.houseIsMerged || (tileVariant(ctx, record.gridOffset) & VARIANT_MASK) >= VARIANT_NO_MERGE) return false;
  let matches = 0;
  for (let i = 0; i < MERGE_TILE_COUNT; i++) {
    const [sx, sy] = SQUARE_TILE_STEPS[i];
    const index = tileIndex(ctx, record.x + sx, record.y + sy);
    if (index < 0 || (ctx.grids.terrain[index] & TERRAIN_BUILDING) === 0) continue;
    const other = ctx.grids.buildingIds[index];
    const o = ctx.state.buildings[other];
    if (other === id || (o && o.state === BuildingState.InUse && field(o, "houseSize") !== 0 &&
        o.subtype === record.subtype && !o.houseIsMerged)) matches++;
  }
  if (matches !== MERGE_TILE_COUNT) return false;
  ctx.expansion = { x: record.x, y: record.y };
  const collected = collectStock(ctx, id, MERGE_TILE_COUNT);
  record.size = 2;
  record.houseSize = 2;
  absorb(record, collected.people, collected.stock);
  clearTiles(ctx, id, record);
  record.houseIsMerged = 1;
  placeSquare(ctx, id, record.x, record.y, 2, mergedImage(ctx, record.buildingType));
  ctx.changes++;
  return true;
}

/**
 * Runs the evolve rule of a house level (native LocalEvolve): an optional merge, the frozen-image stop, then the
 * evolve when the status passes, else the devolve when its delay fires.
 * @param {Object} ctx working context
 * @param {number} id house record index
 * @param {Object} rule level rule: merge, down, lower, up, higher
 * @returns {void}
 */
function localEvolve(ctx, id, rule) {
  const record = ctx.state.buildings[id];
  if (rule.merge) tryMerge(ctx, id);
  if (refreshSelectedImage(ctx, id)) return;
  const status = evaluate(ctx, record, true);
  if (status !== -1) {
    record.houseDevolveDelay = 0;
    if (status === 0) return;
    if (rule.up === "type") {
      changeType(ctx, id, rule.higher);
      ctx.changes++;
    } else {
      expandSquare(ctx, id, rule.up);
    }
    return;
  }
  if (!devolveDue(record)) return;
  if (rule.down === "split2") splitHouse(ctx, id, 2, HOUSE_1X1);
  else if (rule.down === "shrink3") shrinkHouse(ctx, id, 3, 6, HOUSE_FANCY_RESIDENCE, true);
  else if (rule.down === "shrink4") shrinkHouse(ctx, id, 4, 8, HOUSE_STATELY_MANOR, false);
  else changeType(ctx, id, rule.lower);
  ctx.changes++;
}

/**
 * Builds the evolve rule of a house type (native houseEvolveByType table, types 11 to 28). Type 10 and type 29
 * are handled by their own functions.
 * @param {number} type house BuildingType
 * @returns {Object} the level rule
 */
function levelRule(type) {
  const plain = (lower, higher) => ({ merge: true, down: "type", lower, up: "type", higher });
  const noMerge = (lower, higher) => ({ merge: false, down: "type", lower, up: "type", higher });
  switch (type) {
    case 11: return plain(10, 12);
    case 19: return { merge: true, down: "type", lower: 18, up: 4 };
    case 20: return { merge: false, down: "split2", lower: 0, up: "type", higher: 21 };
    case 23: return { merge: false, down: "type", lower: 22, up: 9 };
    case 24: return { merge: false, down: "shrink3", lower: 0, up: "type", higher: 25 };
    case 27: return { merge: false, down: "type", lower: 26, up: 16 };
    case 28: return { merge: false, down: "shrink4", lower: 0, up: "type", higher: 29 };
    default:
      if (type >= 12 && type <= 18) return plain(type - 1, type + 1);
      return noMerge(type - 1, type + 1);
  }
}

/**
 * Runs the evolve of one house by its type (native houseEvolveByType dispatch).
 * @param {Object} ctx working context
 * @param {number} id house record index
 * @returns {void}
 */
function evolveHouse(ctx, id) {
  const record = ctx.state.buildings[id];
  const type = record.buildingType;
  if (type === HOUSE_FIRST) {
    if (field(record, "housePopulation") <= 0) return;
    tryMerge(ctx, id);
    if (refreshSelectedImage(ctx, id)) return;
    if (evaluate(ctx, record, true) === 1) {
      changeType(ctx, id, HOUSE_STURDY_HUT);
      ctx.changes++;
    }
    return;
  }
  if (type === HOUSE_STURDY_HUT && field(record, "housePopulation") <= 0) return;
  if (type === HOUSE_LAST) {
    if (refreshSelectedImage(ctx, id)) return;
    const status = evaluate(ctx, record, false);
    if (status !== -1) {
      record.houseDevolveDelay = 0;
      if (status !== 0) { changeType(ctx, id, HOUSE_MODEST_ESTATE); ctx.changes++; }
      return;
    }
    if (devolveDue(record)) { changeType(ctx, id, HOUSE_MODEST_ESTATE); ctx.changes++; }
    return;
  }
  localEvolve(ctx, id, levelRule(type));
}

/**
 * Repairs the map position of a house at the start of its tick (BuildingHouseRepairMapPosition, TypeQueries.c): clears
 * the no-space flag; a house whose grid offset and tile no longer match its record is searched on the id grid, row by
 * row over the map (one attempt counted); a house that is not found becomes rubble (one failure counted).
 * @param {Object} state city state with buildings, gridStart, mapWidth, mapHeight and gridBorder
 * @param {number} id house building id
 * @param {{buildingIds: ArrayLike<number>}} grids the city grids holding the building id grid
 * @returns {void}
 */
export function repairHouseMapPosition(state, id, grids) {
  const house = state.buildings[id];
  const start = state.gridStart ?? state.mapOrigin ?? 0;
  const ids = grids.buildingIds;
  house.houseNoSpaceToExpand = 0;
  if (house.gridOffset === start + house.y * MAP_SIDE + house.x && ids[house.gridOffset] === id) return;
  state.repairAttempts = (state.repairAttempts ?? 0) + 1;
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const border = state.gridBorder ?? MAP_SIDE - width;
  let tile = start;
  for (let row = 0; row < height; row++) {
    for (let column = 0; column < width; column++, tile++) {
      if (ids[tile] === id) {
        const relative = tile - start;
        house.gridOffset = tile;
        house.x = relative % MAP_SIDE;
        house.y = Math.trunc(relative / MAP_SIDE);
        return;
      }
    }
    tile += border;
  }
  house.state = BuildingState.Rubble;
  state.repairFailures = (state.repairFailures ?? 0) + 1;
}

/** Days of the month on which the houses consume their goods (native HouseTickEvolve). */
const GOODS_CONSUMPTION_DAYS = Object.freeze([0, 7]);

/**
 * Runs the daily house evolution (HouseCheckEvolutions by type, in building id order). Frozen houses only refresh
 * their image; otherwise each house tries to merge, evolve, expand, split or shrink by its level. On days 0 and 7 of
 * the month each house then consumes its goods (native HouseTickEvolve).
 * @param {Object} state city state with buildings, grids, the highest building id and optional houseModels
 * @param {Object} context host context: grids, houseModels, imageContext (game context for house images), housesFrozen,
 *   variantAt(index) for the tile variant (optional), foodResources, luxuryKindsAvailable
 * @returns {{changes: number}} the number of evolutions, merges, splits and shrinks made
 */
export function evolveHouses(state, context = {}) {
  const ctx = evolveContext(state, context);
  resetHouseDemands(state);
  // The native loop visits every building record, so a house that a split or an expansion of this pass adds is seen too.
  for (let id = 1; id < state.buildings.length; id++) {
    const record = state.buildings[id];
    if (!record || record.state !== BuildingState.InUse) continue;
    if (record.buildingType < HOUSE_FIRST || record.buildingType > HOUSE_LAST) continue;
    repairHouseMapPosition(state, id, ctx.grids);
    evolveHouse(ctx, id);
    if (GOODS_CONSUMPTION_DAYS.includes(state.day)) consumeHouseGoods(state, id, state.day, ctx.models);
  }
  if (ctx.routingDirty) {
    buildCitizenRouting(routingState(ctx));
    buildNoncitizenRouting(routingState(ctx));
  }
  return { changes: ctx.changes };
}

/**
 * Decays the culture access of every house by one step, to a floor of 1 (native HouseDecayCulture).
 * @param {Object} state city state with buildings and highestBuildingId
 * @returns {void}
 */
export function decayHouseCulture(state) {
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id <= highest; id++) {
    const b = state.buildings[id];
    if (!isHouse(b)) continue;
    const cells = ["houseBoothAccess", "houseBandstandAccess", "housePavilionAccess", "houseSenetAccess",
      "houseZooAccess", "houseCourthouseAccess", "houseSchoolAccess", "houseLibraryAccess", "houseDentistAccess",
      "houseApothecaryAccess", "housePhysicianAccess", "houseWaterService", "houseMortuaryAccess"];
    for (const name of cells) b[name] = field(b, name) > CULTURE_DECAY_FLOOR ? b[name] - 1 : 0;
    const gods = b.houseGodAccess ?? [];
    for (let god = 0; god < gods.length; god++) gods[god] = gods[god] > CULTURE_DECAY_FLOOR ? gods[god] - 1 : 0;
  }
}

/**
 * Computes the entertainment, education, health and god counts of every house from its culture access and the
 * venue coverage (native HouseCalculateCulture). The entertainment is a signed byte wrapped as the native cast.
 * @param {Object} state city state with buildings and highestBuildingId
 * @param {number[]} venueCoverage five venue coverage values
 * @returns {void}
 */
export function calculateHouseCulture(state, venueCoverage) {
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  let sum = 0;
  for (let i = 0; i < VENUE_COUNT; i++) sum += venueCoverage[i] ?? 0;
  for (let id = 1; id <= highest; id++) {
    const b = state.buildings[id];
    if (!isHouse(b)) continue;
    b.houseEducationLevel = 0;
    b.houseHealthLevel = 0;
    b.houseGodCount = 0;
    let entertainment = toInt8(Math.trunc(Math.trunc(sum / VENUE_COUNT) / VENUE_COUNT));
    if (field(b, "houseBoothAccess") !== 0) entertainment = toInt8(entertainment + BOOTH_BONUS);
    if (field(b, "houseBandstandAccess") !== 0) entertainment = toInt8(entertainment + BANDSTAND_BONUS);
    if (field(b, "housePavilionAccess") !== 0) entertainment = toInt8(entertainment + PAVILION_BONUS);
    if (field(b, "houseSenetAccess") !== 0) entertainment = toInt8(entertainment + SENET_BONUS);
    if (field(b, "houseZooAccess") !== 0) {
      entertainment = entertainment > ZOO_CEILING_TRIGGER ? ENTERTAINMENT_MAX : toInt8(entertainment + ZOO_BONUS);
    }
    if (entertainment > ENTERTAINMENT_MAX) entertainment = ENTERTAINMENT_MAX;
    b.houseEntertainment = entertainment & 255;
    const school = field(b, "houseSchoolAccess") !== 0;
    const library = field(b, "houseLibraryAccess") !== 0;
    if (school || library) b.houseEducationLevel = school && library ? 2 : 1;
    const gods = b.houseGodAccess ?? [];
    for (let god = 0; god < CULTURE_GOD_COUNT; god++) if (gods[god]) b.houseGodCount++;
    if (field(b, "housePhysicianAccess") !== 0) b.houseHealthLevel++;
    if (field(b, "houseMortuaryAccess") !== 0) b.houseHealthLevel++;
  }
}

/**
 * Sets the desirability of every building from the desirability and elevation grids (native
 * BuildingsUpdateDesirability): a one-tile building reads its tile, a larger one the highest tile of its
 * footprint; water nearby and elevation then add their steps to the base byte.
 * @param {Object} state city state with buildings and highestBuildingId
 * @param {{desirability?: ArrayLike<number>, elevation?: ArrayLike<number>}} context grids of desirability and elevation
 * @returns {void}
 */
export function updateBuildingDesirability(state, context = {}) {
  const desirability = context.desirability ?? [];
  const elevation = context.elevation ?? [];
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id <= highest; id++) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    const offset = field(b, "gridOffset");
    const size = field(b, "size");
    if (size === 1) {
      b.houseDesirability = toInt8(desirability[offset] ?? 0);
    } else {
      let value = -9999;
      for (let row = 0; row < size; row++) {
        for (let col = 0; col < size; col++) {
          value = Math.max(value, desirability[offset + row * MAP_SIDE + col] ?? 0);
        }
      }
      b.houseDesirability = toInt8(value);
    }
    /* The native byte is one union with houseDesirability, so each step adds to the value just written. */
    if (b.hasWaterNearby) b.houseDesirability = toInt8(b.houseDesirability + WATER_DESIRABILITY_STEP);
    const level = elevation[offset] ?? 0;
    if (level >= 1) b.houseDesirability = toInt8(b.houseDesirability + ELEVATION_STEPS[Math.min(level, ELEVATION_STEPS.length) - 1]);
  }
}

/**
 * Consumes the daily goods of one house (native HouseConsumeGoods): the per-level model quantities are scaled by
 * the footprint, and each good is taken from the house stock by the day phase share.
 * @param {Object} state city state with buildings
 * @param {number} id house record index
 * @param {number} day the city day number
 * @param {Object[]} houseModels house model entries by level (pottery, linen, jewelry, beer)
 * @returns {void}
 */
export function consumeHouseGoods(state, id, day, houseModels) {
  const b = state.buildings[id];
  const model = houseModels[field(b, "subtype")] ?? {};
  const scale = (quantity) => (field(b, "size") > 1 ? (quantity * 4) | 0 : quantity);
  const beer = scale(model.beer ?? 0);
  const jewelry = scale(model.jewelry ?? 0);
  const pottery = scale(model.pottery ?? 0);
  const linen = scale(model.linen ?? 0);
  const extra = EXTRA_GOOD_USE[((day % 4) + 4) % 4];
  const use = (quantity) => {
    const remainder = quantity % 4;
    if (remainder === 0) return Math.trunc(quantity / 4);
    if (remainder > 0) return extra[remainder - 1];
    if (remainder === -1) return beer;
    if (remainder === -2) return jewelry;
    return 0;
  };
  // The named goods alias the house inventory slots 8 to 11 of the native record; both views are kept equal.
  const consume = (name, slot, amount) => {
    if (amount <= 0) return;
    const stock = field(b, name);
    b[name] = stock < amount ? 0 : stock - amount;
    if (b.houseInventory) b.houseInventory[slot] = b[name];
  };
  consume("houseBeer", 8, use(beer));
  consume("housePottery", 9, use(pottery));
  consume("houseLinen", 10, use(linen));
  consume("houseJewelry", 11, use(jewelry));
}
