/**
 * Overlay pictures of the minimap buildings (native MinimapDrawBuilding in game/rendering/MinimapBuilding.c and the metric
 * providers bound in MinimapMetricBindings.c). Under an overlay the minimap picks the picture level from a per-overlay
 * building metric, clamps it to ten and takes the overlay picture group at level times five.
 *
 * Ported metrics: every metric of MinimapMetricBindings.c, including the damaged-terrain metric of damage tiles that hold a road,
 * canal or wall (the heat grid). An overlay without a metric returns null and the caller draws the ordinary building picture.
 */
import { BuildingType, ResourceId } from "../sim/buildMenu.js";
import { scaleValueToPercent } from "../sim/percentage.js";
import { storageyardResourceAmount } from "../sim/storage.js";
import { followLink } from "../sim/fire.js";
import {
  OVERLAYS, crimeHeight, damageTerrainHeight, desirabilityHeight, diseaseHeight, entertainmentHeight, fertilityHeight, laborHeight, malariaHeight, religionHeight,
} from "./overlays.js";

/** Temple, temple complex and shrine types of the five gods (native ReligionBuildingTypeForGod). */
const RELIGION_TYPES = Object.freeze([
  BuildingType.TempleOsiris, BuildingType.TempleRa, BuildingType.TemplePtah, BuildingType.TempleSeth, BuildingType.TempleBast,
  BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah, BuildingType.TempleComplexSeth,
  BuildingType.TempleComplexBast, BuildingType.ShrineOsiris, BuildingType.ShrineRa, BuildingType.ShrinePtah, BuildingType.ShrineSeth,
  BuildingType.ShrineBast,
]);
/**
 * Service coverage rules of the minimap by overlay (native BuildingServiceNeed*): the house field, the building types that
 * show no need, and the building types whose active count enables the service (native serviceKinds table of the city UI).
 * A house shows ten minus its access divided by ten; without an enabled service, and for the excluded types, the level is 0.
 */
const SERVICE_RULES = new Map([
  [OVERLAYS.Juggler, { field: "houseBoothAccess", excluded: [BuildingType.Booth, BuildingType.JugglerSchool], enabled: [31, 36] }],
  [OVERLAYS.Musician, { field: "houseBandstandAccess", excluded: [BuildingType.Bandstand, BuildingType.Conservatory, BuildingType.JugglerSchool], enabled: [30, 34, 36] }],
  [OVERLAYS.Dancer, { field: "housePavilionAccess", excluded: [BuildingType.Pavilion, BuildingType.Conservatory, BuildingType.DanceSchool], enabled: [33, 34, 35] }],
  [OVERLAYS.SenetPlayers, { field: "houseSenetAccess", excluded: [BuildingType.SenetHouse, BuildingType.BullfightSchool], enabled: [32, 37] }],
  [OVERLAYS.Zookeepers, { field: "houseSenetAccess", excluded: [BuildingType.SenetHouse, BuildingType.BullfightSchool], enabled: [32, 37] }],
  [OVERLAYS.ScribalSchools, { field: "houseSchoolAccess", excluded: [51], enabled: [51] }],
  [OVERLAYS.Library, { field: "houseLibraryAccess", excluded: [53], enabled: [53] }],
  [OVERLAYS.Dentist, { field: "houseDentistAccess", excluded: [49], enabled: [49] }],
  [OVERLAYS.Physician, { field: "housePhysicianAccess", excluded: [49], enabled: [206] }],
  [OVERLAYS.Apothecary, { field: "houseApothecaryAccess", excluded: [46], enabled: [46] }],
  [OVERLAYS.Mortuary, { field: "houseMortuaryAccess", excluded: [47], enabled: [47] }],
  [OVERLAYS.Water, { field: "houseWaterService", excluded: [180], enabled: [180] }],
  [OVERLAYS.Magistrate, { field: "houseCourthouseAccess", excluded: [184], enabled: [184] }],
]);
/** Education overlay: building types that show no need, the enabling types (native serviceKinds mode 17) and the level by house education. */
const EDUCATION_EXCLUDED = Object.freeze([51, 53]);
const EDUCATION_LEVELS = Object.freeze({ 1: 8, 2: 5, 3: 2 });

/**
 * Picture level of a house under a service overlay (native BuildingServiceNeed*).
 * @param {number} overlay OVERLAYS value
 * @param {Object} record building record
 * @param {ArrayLike<number> | undefined} active active building counts by type
 * @returns {number | null} the level, or null when the overlay is not a service overlay
 */
function serviceLevel(overlay, record, active) {
  if (overlay === OVERLAYS.Education) {
    if (EDUCATION_EXCLUDED.includes(record.buildingType) || record.houseSize === 0 || ((active?.[51] ?? 0) + (active?.[53] ?? 0)) === 0) return 0;
    return EDUCATION_LEVELS[record.houseEducationLevel] ?? 0;
  }
  const rule = SERVICE_RULES.get(overlay);
  if (!rule) return null;
  if (rule.excluded.includes(record.buildingType) || record.houseSize === 0) return 0;
  if (rule.enabled.reduce((sum, type) => sum + (active?.[type] ?? 0), 0) === 0) return 0;
  return 10 - Math.trunc(record[rule.field] / 10);
}

/** Count slots of the tax buildings and of their upgraded kinds (native activeTaxBuildingCounts from 187, activeUpgradedTaxBuildingCounts from 86). */
const TAX_SLOTS = Object.freeze([187, 188, 189, 86, 87]);

/**
 * Picture level of a house under the tax income overlay (native MinimapTaxIncomeHeight): the house tax income in whole
 * units divided by 25; zero without an active tax building.
 * @param {Object} record building record
 * @param {ArrayLike<number> | undefined} active active building counts by type
 * @returns {number} the level
 */
function taxIncomeLevel(record, active) {
  if (record.houseSize === 0) return 0;
  if (TAX_SLOTS.reduce((sum, slot) => sum + (active?.[slot] ?? 0), 0) === 0) return 0;
  return Math.trunc(Math.trunc((record.houseTaxIncome + 5000) / 10000) / 25);
}

/** Count slot of the bazaars, whose active count is the food supply flag of the food overlay (native active[70]). */
const FOOD_SUPPLY_SLOT = 70;
/** Terrain flag of a building tile (native terrainBuildingFlag of the minimap tile metrics). */
const TERRAIN_BUILDING_FLAG = 8;
/** Walker type of the cart pusher and its waiting action (native DeliveryMan, CartPusherActionWaiting). */
const DELIVERY_MAN = 4;
const CART_PUSHER_WAITING = 8;
/** Building types the city defenses overlay lists (native minimapListedTypes). */
const DEFENSE_TYPES = new Set([
  BuildingType.FortCharioteers, BuildingType.FortArchers, BuildingType.FortInfantry, BuildingType.FortGround,
  BuildingType.PoliceStation, BuildingType.TriumphalArch, BuildingType.Fort, BuildingType.MudGatehouse, BuildingType.MudTower,
  BuildingType.BrickTower, BuildingType.Tower, BuildingType.BrickWall, BuildingType.Wall, BuildingType.BrickGatehouse,
  BuildingType.Gatehouse, BuildingType.MudGatehouseUp, BuildingType.BrickGatehouseUp, BuildingType.GatehouseUp,
  BuildingType.MilitaryAcademy, BuildingType.MilitaryAcademy2, BuildingType.MilitaryAcademy3, BuildingType.Recruiter,
  BuildingType.TransportWharf, BuildingType.WarshipWharf,
]);
/** Building types that use the idle delivery rule of the problems overlay (native TypeUsesIdleDeliveryRule), besides the brewery to potter range. */
const IDLE_DELIVERY_TYPES = new Set([
  BuildingType.SenetHouse, BuildingType.Mortuary, BuildingType.ScribalSchool, BuildingType.Library, BuildingType.Shipwright,
  BuildingType.Jeweler, BuildingType.CarpentersGuild, BuildingType.BricklayersGuild, BuildingType.VillagePalaceUp,
  BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.CattleRanch, BuildingType.PapyrusMaker, BuildingType.Brickworks,
  BuildingType.ChariotMaker, BuildingType.Zoo, BuildingType.ArtisansGuild, BuildingType.LampMaker, BuildingType.PaintMaker,
]);
/** Resource and bazaar stock slot of each goods overlay, grain to beer (native resource and slot tables of MinimapDrawBuilding). */
const GOODS_OVERLAYS = new Map([
  [OVERLAYS.Grain, [ResourceId.Grain, 0]], [OVERLAYS.Chickpeas, [ResourceId.Lettuce, 2]], [OVERLAYS.Pomegranates, [ResourceId.Figs, 5]],
  [OVERLAYS.Figs, [ResourceId.Meat, 1]], [OVERLAYS.Meat, [ResourceId.Chickpeas, 3]], [OVERLAYS.Game, [ResourceId.Pomegranates, 4]],
  [OVERLAYS.Pottery, [ResourceId.Pottery, 9]], [OVERLAYS.Jewelry, [ResourceId.LuxuryGoods, 11]], [OVERLAYS.Linen, [ResourceId.Linen, 10]],
  [OVERLAYS.Beer, [ResourceId.Beer, 8]],
]);

/**
 * Picture level of a house under the food overlay (native OverlayFoodStockHeight): 0 without a food supply or for the
 * food buildings, 10 for an empty store, 5 for a part-full one and 1 for a full one.
 * @param {Object} record building record
 * @param {Object} state city state with houseModels
 * @param {ArrayLike<number> | undefined} active active building counts by type
 * @returns {number} the level
 */
function foodStockLevel(record, state, active) {
  const type = record.buildingType;
  if (type === BuildingType.Bazaar || type === BuildingType.BazaarUp || type === BuildingType.FishingWharf ||
      type === BuildingType.Granary || type === BuildingType.GranaryUp || record.houseSize === 0 || (active?.[FOOD_SUPPLY_SLOT] ?? 0) === 0) return 0;
  const population = (state?.houseModels?.[record.subtype]?.foodTypes ?? 0) !== 0 ? record.housePopulation : 0;
  const stored = record.houseFood.slice(0, 8).reduce((sum, amount) => sum + amount, 0);
  if (population === 0) return 0;
  const percentage = scaleValueToPercent(stored, population).value;
  if (percentage > 200) return 0;
  if (percentage >= 100) return 1;
  return percentage <= 0 ? 10 : 5;
}

/**
 * Whether the cart pusher of a building waits with a reason (native DeliveryWalkerIsActive).
 * @param {Object} state city state with walkers
 * @param {number} walkerId walker id
 * @returns {boolean} true while it waits with a reason
 */
function deliveryWalkerIsActive(state, walkerId) {
  if (!walkerId) return false;
  const walker = state?.walkers?.[walkerId];
  return !!walker && walker.type === DELIVERY_MAN && walker.actionState === CART_PUSHER_WAITING && (walker.waitReason ?? 0) !== 0;
}

/**
 * Picture level of a building under the problems overlay (native MinimapStorageDeliveryMissing): marks the building's
 * problem flag when its water, delivery or stock is missing and tells whether the flag is set.
 * @param {Object} record building record (problemFlag is updated)
 * @param {Object} state city state with walkers
 * @returns {number} 1 when the building has a problem, else 0
 */
function problemLevel(record, state) {
  if (record.houseSize !== 0) return 0;
  const type = record.buildingType;
  let missing = false;
  if (type === BuildingType.Well || type === BuildingType.WaterSupply) {
    missing = record.farmWaterAccess === 0;
  } else if (FARM_TYPES.has(type) || (type >= BuildingType.StoneQuarry && type <= BuildingType.ClayPit)) {
    missing = deliveryWalkerIsActive(state, record.walkerId);
  } else if (IDLE_DELIVERY_TYPES.has(type) || (type >= BuildingType.Brewery && type <= BuildingType.Potter)) {
    missing = deliveryWalkerIsActive(state, record.walkerId) || record.storedAmount <= 0;
  }
  if (missing) record.problemFlag = 1;
  return record.problemFlag !== 0 ? 1 : 0;
}

/**
 * Picture level of a building under a goods overlay (native MinimapResourceHeight): the stock of the resource scaled to
 * a level, from the bazaar slot, the granary, the storage yard chain, or the house inventory.
 * @param {Object} record building record
 * @param {number} id building id
 * @param {Object} state city state with buildings
 * @param {number[]} goods resource id and bazaar stock slot of the overlay
 * @returns {number} the level
 */
function goodsLevel(record, id, state, goods) {
  const [resource, slot] = goods;
  let amount;
  switch (record.buildingType) {
    case BuildingType.Bazaar: case BuildingType.BazaarUp: amount = record.resourceStock[slot]; break;
    case BuildingType.Granary: case BuildingType.GranaryUp: amount = record.resourceStock[resource]; break;
    case BuildingType.StorageYard: case BuildingType.StorageYardUp: amount = storageyardResourceAmount(state, id, resource); break;
    case BuildingType.StorageRoom: amount = storageyardResourceAmount(state, followLink(state.buildings, id), resource); break;
    default:
      if (record.houseSize === 0) return 0;
      amount = record.houseInventory[slot] * 4;
  }
  /* The native code scales by the single 0.0003125 and -9 in binary64, truncates, and subtracts from 4. */
  const scaled = amount * Math.fround(0.0003125) * -9;
  const level = (4 - (Math.trunc(scaled) | 0)) | 0;
  return level < 10 ? level : 9;
}

/** Venue count slots of the entertainment metric: bandstand to bullfight school (30 to 37) and the zoo (native activeCounts). */
const VENUE_SLOTS = Object.freeze([30, 31, 32, 33, 34, 35, 36, 37, 226]);

/** Building types that are farms (native BuildingTypeIsFarm: the six field farms, the fig farm and the henna farm). */
const FARM_TYPES = new Set([
  BuildingType.BarleyFarm, BuildingType.FlaxFarm, BuildingType.GrainFarm, BuildingType.LettuceFarm,
  BuildingType.PomegranatesFarm, BuildingType.ChickpeasFarm, BuildingType.FigFarm, BuildingType.HennaFarm,
]);
/** Risk points per picture level (native fire and damage risk divisor). */
const RISK_PER_LEVEL = 100;
/** Terrain bits of a road, canal and wall (native TerrainMaskRoadCanalWall). */
const ROAD_CANAL_WALL = 64 | 256 | 16384;
/** Highest picture level of an overlay (native clamp before the group offset). */
const MAX_LEVEL = 10;
/** Pictures per level in the overlay group (native level times five). */
export const PICTURES_PER_LEVEL = 5;
/** Edge byte of the drawn tile of a farm by city orientation (native FarmFaceIsVisible: top, right, bottom, left). */
const FARM_FACE_EDGE = Object.freeze({ 0: 80, 2: 64, 4: 66, 6: 82 });

/**
 * Tells whether the tile is the one that shows a farm (native FarmFaceIsVisible); other buildings always show.
 * @param {Object} record building record
 * @param {number} edge edge byte of the tile
 * @param {number} orientation city orientation (0, 2, 4 or 6)
 * @returns {boolean} true when the tile shows the building
 */
function farmFaceIsVisible(record, edge, orientation) {
  if (!FARM_TYPES.has(record.buildingType)) return true;
  const expected = FARM_FACE_EDGE[orientation];
  return expected === undefined ? true : edge === expected;
}

/**
 * Picture level of a building under an overlay (the metric of native height[mode]).
 * @param {number} overlay OVERLAYS value
 * @param {Object} record building record
 * @param {{edge: number, orientation: number, terrain: number, active?: ArrayLike<number>, state?: Object, id?: number, gridOffset?: number}} tile
 *   edge byte, city orientation, terrain flags of the tile, the active building counts by type (state.activeBuildings), the city
 *   state, the building id and the grid index of the tile
 * @returns {number | null} the unclamped level, or null for an overlay the native MinimapDrawBuilding draws as the plain picture (its default branch: the menu ids, infected housing, empty housing, irrigation)
 */
export function minimapOverlayLevel(overlay, record, tile) {
  switch (overlay) {
    case OVERLAYS.Fire:
      if (record.buildingType === BuildingType.Firehouse || record.buildingType === BuildingType.BurningRuin || !farmFaceIsVisible(record, tile.edge, tile.orientation)) return 0;
      return Math.trunc(record.fireRisk / RISK_PER_LEVEL);
    case OVERLAYS.Damage:
      if ((tile.terrain & ROAD_CANAL_WALL) !== 0) return damageTerrainHeight({ [tile.gridOffset]: tile.state?.grids?.heat?.[tile.gridOffset] ?? 0 }, tile.gridOffset);
      if (record.buildingType === BuildingType.ArchitectPost || !farmFaceIsVisible(record, tile.edge, tile.orientation)) return 0;
      return Math.trunc(record.damageRisk / RISK_PER_LEVEL);
    case OVERLAYS.Religion: {
      /* The native oracle total is never written, so only the temples, complexes and shrines count. */
      const total = RELIGION_TYPES.reduce((sum, type) => sum + (tile.active?.[type] ?? 0), 0);
      return religionHeight({ buildingType: record.buildingType, houseSize: record.houseSize, numGods: record.houseGodCount }, total);
    }
    case OVERLAYS.Entertainment:
      return entertainmentHeight({ buildingType: record.buildingType, houseSize: record.houseSize, entertainment: record.houseEntertainment },
        VENUE_SLOTS.map((slot) => tile.active?.[slot] ?? 0));
    case OVERLAYS.TaxIncome: return taxIncomeLevel(record, tile.active);
    case OVERLAYS.BazaarAccess: return foodStockLevel(record, tile.state, tile.active);
    /* The native binding gives the fertility metric to overlay 27 and the desirability metric to overlay 28. */
    case OVERLAYS.Desirability: return fertilityHeight(tile.state?.grids?.fertility?.[tile.gridOffset] ?? 0);
    case OVERLAYS.Fertility:
      return desirabilityHeight(tile.state?.grids?.desirability?.[tile.gridOffset] ?? 0, (tile.terrain & TERRAIN_BUILDING_FLAG) !== 0);
    case OVERLAYS.Problems: return problemLevel(record, tile.state);
    case OVERLAYS.CityDefenses: return DEFENSE_TYPES.has(record.buildingType) ? 1 : 0;
    case OVERLAYS.Crime: return crimeHeight(record);
    case OVERLAYS.Labor: return laborHeight(record);
    case OVERLAYS.Native: return 1;
    case OVERLAYS.Disease: return diseaseHeight(record);
    case OVERLAYS.Malaria: return malariaHeight(record);
    case OVERLAYS.WaterCrossings: return 0;
    default: {
      const goods = GOODS_OVERLAYS.get(overlay);
      return goods ? goodsLevel(record, tile.id, tile.state, goods) : serviceLevel(overlay, record, tile.active);
    }
  }
}

/**
 * Offset into the overlay picture group of a building under an overlay: the level clamped to ten, times five.
 * @param {number} level metric level
 * @returns {number} picture offset
 */
export function overlayPictureOffset(level) {
  return Math.min(level, MAX_LEVEL) * PICTURES_PER_LEVEL;
}
