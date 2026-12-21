/**
 * Overlay value tooltips of the city map (TooltipHandleOverlayLive, game/ui/TooltipOverlayLive.c). With an overlay
 * on, resting the pointer on a map tile shows what the overlay's value is for the building (or ground) there, as a
 * sentence of text group 66. Pure: the caller supplies the tile, the building records and the text lookups.
 */
import { scaleValueToPercent } from "../../sim/percentage.js";

/** Text group of the overlay tooltips. */
export const OVERLAY_TEXT_GROUP = 66;

/** Overlay ids (OverlayIds.h). */
const Overlay = Object.freeze({
  None: 0, RisksMenu: 1, WaterMenu: 2, EntertainmentMenu: 3, Religion: 4, EducationMenu: 5, HealthMenu: 6,
  AdministrationMenu: 7, Fire: 8, Damage: 9, Crime: 10, Entertainment: 11, Juggler: 12, Musician: 13, Dancer: 14,
  SenetPlayers: 15, Zookeepers: 16, Education: 17, ScribalSchools: 18, Library: 19, Dentist: 21, Physician: 22,
  Apothecary: 23, Mortuary: 24, TaxIncome: 25, BazaarAccess: 26, Desirability: 27, Fertility: 28, Labor: 29,
  Native: 30, Problems: 31, Grain: 33, Chickpeas: 34, Pomegranates: 35, Figs: 36, Meat: 37, Pottery: 39,
  Jewelry: 40, Linen: 41, Beer: 42, Disease: 43, InfectedHousing: 44, Water: 45, EmptyHousing: 46, Malaria: 48,
  CityDefenses: 49, Magistrate: 50, HideCliffs: 51,
});

/** Terrain flags the tooltip reads (TerrainFlags.h). */
const TerrainFlag = Object.freeze({ Road: 64, Groundwater: 128, WellAccess: 8192 });
/** Building type whose tile has no overlay value of its own (BuildingTypeIds.h). */
const FESTIVAL_SQUARE = 209;
/** Building types that store goods (BuildingTypeIds.h). */
const StoreType = Object.freeze({ Bazaar: 70, Granary: 71, StorageYard: 72, StorageRoom: 73, BazaarUp: 190, GranaryUp: 191, StorageYardUp: 193 });
/** Resources of the goods overlays (ResourceIds.h). */
const Resource = Object.freeze({ Grain: 1, Meat: 2, Lettuce: 3, Chickpeas: 4, Figs: 6, Pottery: 13, Beer: 15, Linen: 17, LuxuryGoods: 19 });
/** Food resources the bazaar access overlay sums, resources 1 to 8 over the house food slots. */
const FOOD_RESOURCES = 8;

/**
 * Per overlay (indexed by overlay id): the house rule (0 any building, 1 houses only, 2 not houses), whether a
 * building is needed on the tile and whether the tile needs fertile ground (native table of
 * TooltipOverlayRule { houseMode, needsBuilding, needsFertility }).
 */
export const OVERLAY_RULES = Object.freeze([
  [1, 1, 0], [1, 1, 0], [0, 0, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0],
  [1, 1, 0], [1, 1, 0], [0, 1, 0], [0, 1, 0], [1, 1, 0], [1, 1, 0],
  [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0],
  [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0],
  [1, 1, 0], [1, 1, 0], [1, 1, 0], [0, 0, 0], [0, 0, 1], [2, 1, 0],
  [1, 1, 0], [0, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0],
  [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0], [1, 1, 0],
  [1, 1, 0], [1, 1, 0], [1, 1, 0], [0, 0, 0], [1, 1, 0], [0, 0, 0],
  [1, 1, 0], [0, 1, 0], [1, 1, 0], [0, 0, 0],
].map((rule) => Object.freeze({ houseMode: rule[0], needsBuilding: rule[1], needsFertility: rule[2] })));

/** Entry of a service access byte (Level): none, recently passed, has access, about to lose it. */
const level = (value, base) => base + (value === 0 ? 0 : value >= 80 ? 1 : value >= 20 ? 2 : 3);
/** Entry of a risk value in bands of 200 (Bands). */
const bands = (value, base) => base + (value <= 0 ? 0 : value <= 200 ? 1 : value <= 400 ? 2 : value <= 600 ? 3 : value <= 800 ? 4 : 5);

/** Text entry that names the stored goods of a resource (UiResourceQuantityText). */
function goodsEntry(resource) {
  switch (resource) {
    case Resource.Grain: return 0;
    case Resource.Meat: return 6;
    case Resource.Lettuce: return 4;
    case Resource.Figs: return 2;
    case Resource.Pottery: return 8;
    case Resource.Linen: return 12;
    case Resource.LuxuryGoods: return 10;
    default: return 14;
  }
}
/** Text entries of the stored goods sentence: plural, then singular (the native 110 and 111 added to the goods entry). */
const GOODS_PLURAL = 110;
const GOODS_SINGULAR = 111;
/** Entry of a building that stores no goods. */
const NO_STORAGE = 126;
/** Goods overlays: resource and the slot of that resource in a bazaar or house (the native goods callback arguments). */
const GOODS_OVERLAYS = new Map([
  [Overlay.Grain, [Resource.Grain, 0]], [Overlay.Chickpeas, [Resource.Lettuce, 2]], [Overlay.Pomegranates, [Resource.Figs, 5]],
  [Overlay.Figs, [Resource.Meat, 1]], [Overlay.Meat, [Resource.Chickpeas, 3]], [Overlay.Pottery, [Resource.Pottery, 9]],
  [Overlay.Jewelry, [Resource.LuxuryGoods, 11]], [Overlay.Linen, [Resource.Linen, 10]], [Overlay.Beer, [Resource.Beer, 8]],
]);

/**
 * Text of the stored goods of a building (UiResourceQuantityText): the amount, then the sentence naming the goods.
 * @returns {{prefix: string, entry: number}} number text put before the sentence, and the text entry
 */
function goodsText(input, id, resource, index) {
  const building = input.buildings[id];
  let amount;
  switch (building.buildingType) {
    case StoreType.Bazaar: case StoreType.BazaarUp: amount = building.resourceStock?.[index] ?? 0; break;
    case StoreType.Granary: case StoreType.GranaryUp: amount = building.granaryResourceStored?.[resource] ?? 0; break;
    case StoreType.StorageYard: case StoreType.StorageYardUp: amount = input.yardAmount(id, resource); break;
    case StoreType.StorageRoom: amount = input.yardAmount(input.followLink(id), resource); break;
    default:
      if (!building.houseSize) return { prefix: "", entry: NO_STORAGE };
      amount = building.houseInventory?.[index] ?? 0;
  }
  return { prefix: String(amount), entry: goodsEntry(resource) + (amount === 1 ? GOODS_SINGULAR : GOODS_PLURAL) };
}

/** Percentage of a value out of a denominator (ScaleValueToPercent). */
const percent = (value, denominator) => scaleValueToPercent(value, denominator).value;

/**
 * Text entry the bazaar access overlay shows for a house (the native switch at the resource cases).
 * @returns {number | null} text entry, or null when the house has no population (no tooltip)
 */
function bazaarEntry(input, building) {
  const population = building.housePopulation;
  if (population <= 0) return null;
  const need = input.houseModels[building.subtype]?.foodTypes ? population : 0;
  let amount = 0;
  for (let resource = 1; resource <= FOOD_RESOURCES; resource++) {
    if (input.canProduce(resource) || input.canImportPotentially(resource)) amount += building.houseFood[resource - 1];
  }
  if (!need) return 104;
  const value = percent(amount, need);
  return value > 1000 ? 7 : value >= 500 ? 6 : value > 0 ? 5 : 4;
}

/**
 * Resolves the overlay tooltip of the tile under the pointer.
 * @param {object} input
 *   mode (tooltips setting), rightDown, window ("city"), suppressFlood, tile (grid offset, 0 for none), overlay,
 *   rawBuildingId (building grid value of the tile), terrain (terrain flags of the tile), buildings (records by id),
 *   followLink(id) (first part of a multi-part building), fertility, desirability (values of the tile),
 *   houseModels, canProduce(resource), canImportPotentially(resource), yardAmount(id, resource), houseTax(id),
 *   text(group, entry), problems(id) (the problems sentence, or null)
 * @returns {{text: string} | null} the text of the panel, or null for no tooltip
 */
export function resolveOverlayTooltip(input) {
  if (!input.mode || input.rightDown || input.window !== "city" || input.suppressFlood === 1) return null;
  const tile = input.tile;
  if (!tile) return null;
  let overlay = input.overlay;
  const hidden = [Overlay.None, Overlay.RisksMenu, Overlay.WaterMenu, Overlay.EntertainmentMenu, Overlay.EducationMenu,
    Overlay.HealthMenu, Overlay.AdministrationMenu];
  if (hidden.includes(overlay)) return null;
  const raw = input.rawBuildingId;
  let id = 0;
  if (!(input.terrain & TerrainFlag.Road) && input.buildings[raw]?.buildingType !== FESTIVAL_SQUARE) id = input.followLink(raw);
  const rule = OVERLAY_RULES[overlay];
  const b = input.buildings[id] ?? {};
  if (rule.needsBuilding && !id) return null;
  if (rule.houseMode === 1 && !b.houseSize) return null;
  if (rule.houseMode === 2 && b.houseSize) return null;
  if (rule.needsFertility && !input.fertility) return null;
  const text = input.text;
  let prefix = "";
  let entry = -1;
  /** The selected text, when a callback chose it itself. */
  let chosen = null;
  let value;
  switch (overlay) {
    case Overlay.Water:
      if (id && b.houseSize) {
        value = b.houseWaterService;
        entry = value >= 80 ? 9 : value > 16 ? 10 : value > 0 ? 11 : (input.terrain & TerrainFlag.WellAccess) || b.hasWellAccess ? 3 : 2;
      } else if (input.terrain & TerrainFlag.WellAccess) entry = 3;
      else if (input.terrain & TerrainFlag.Groundwater) entry = 1;
      else return null;
      break;
    case Overlay.Religion: value = b.houseGodCount; entry = 12 + (value < 0 ? 0 : value > 6 ? 6 : value); break;
    case Overlay.Fire: entry = bands(b.fireRisk, 46); break;
    case Overlay.Damage: entry = bands(b.damageRisk, 52); break;
    case Overlay.Crime:
      value = b.houseCrimeRisk;
      entry = value <= 0 ? 58 : value <= 100 ? 59 : value <= 200 ? 60 : value <= 300 ? 61 : value < 500 ? 62 : 63;
      break;
    case Overlay.Entertainment:
      value = b.houseEntertainment;
      entry = 64 + (value <= 0 ? 0 : value >= 90 ? 10 : 1 + Math.trunc(value / 10));
      break;
    case Overlay.Juggler: entry = level(b.houseBoothAccess, 75); break;
    case Overlay.Musician: entry = level(b.houseBandstandAccess, 79); break;
    case Overlay.Dancer: entry = level(b.housePavilionAccess, 83); break;
    case Overlay.SenetPlayers: entry = level(b.houseSenetAccess, 87); break;
    case Overlay.Zookeepers: entry = level(b.houseZooAccess, 168); break;
    case Overlay.Education: if (b.houseEducationLevel <= 2) entry = 100 + b.houseEducationLevel; break;
    case Overlay.ScribalSchools: entry = level(b.houseSchoolAccess, 19); break;
    case Overlay.Library: entry = level(b.houseLibraryAccess, 23); break;
    case Overlay.Dentist: entry = level(b.houseDentistAccess, 31); break;
    case Overlay.Apothecary: entry = level(b.houseApothecaryAccess, 35); break;
    case Overlay.Physician: value = b.housePhysicianAccess; entry = value === 0 ? 132 : value < 20 ? 133 : value < 80 ? 134 : 135; break;
    case Overlay.Mortuary: entry = level(b.houseMortuaryAccess, 39); break;
    case Overlay.TaxIncome:
      value = input.houseTax(id);
      if (value <= 0) entry = b.taxCollectorService ? 44 : 43;
      else {
        prefix = String(value);
        entry = 45;
      }
      break;
    case Overlay.Disease: {
      let pick = 127;
      if (b.houseSize) {
        value = b.housePlagueRisk;
        pick = value >= 850 ? 131 : value >= 600 ? 130 : value >= 450 ? 129 : value >= 10 ? 128 : 127;
      }
      chosen = text(OVERLAY_TEXT_GROUP, pick);
      break;
    }
    case Overlay.Malaria: {
      let pick = 136;
      if (b.houseSize) {
        value = Math.trunc(b.houseMalariaRisk / 10);
        pick = value >= 85 ? 140 : value >= 60 ? 139 : value >= 45 ? 138 : value >= 1 ? 137 : 136;
      }
      chosen = text(OVERLAY_TEXT_GROUP, pick);
      break;
    }
    case Overlay.Grain: case Overlay.Chickpeas: case Overlay.Pomegranates: case Overlay.Figs: case Overlay.Meat:
    case Overlay.Pottery: case Overlay.Jewelry: case Overlay.Linen: case Overlay.Beer: {
      const [resource, index] = GOODS_OVERLAYS.get(overlay);
      const goods = goodsText(input, id, resource, index);
      prefix = goods.prefix;
      entry = goods.entry;
      break;
    }
    case Overlay.BazaarAccess: {
      const picked = bazaarEntry(input, b);
      if (picked === null) return null;
      entry = picked;
      break;
    }
    case Overlay.Desirability:
      value = input.desirability;
      entry = value < -10 ? 162 : value < 0 ? 163 : value <= 15 ? 164 : value <= 40 ? 165 : value <= 70 ? 166 : 167;
      break;
    case Overlay.Fertility:
      value = input.fertility;
      entry = value === 0 ? 109 : value < 25 ? 108 : value < 50 ? 107 : value < 75 ? 106 : 105;
      break;
    case Overlay.Labor:
      value = percent(b.housesCovered, 300);
      entry = b.housesCovered <= 0 ? 94 : value <= 20 ? 95 : value <= 40 ? 96 : value <= 60 ? 97 : value <= 80 ? 98 : 99;
      break;
    case Overlay.InfectedHousing:
      if (!b.houseSize) return null;
      if (b.houseDiseaseState === 1) entry = 131;
      else if (b.houseDiseaseState === 2) entry = 172;
      else return null;
      break;
    case Overlay.EmptyHousing:
      if (!b.houseSize || b.housePopulation !== 0) return null;
      entry = 156;
      break;
    case Overlay.Problems: {
      const message = input.problems?.(id) ?? null;
      return message === null ? null : { text: message };
    }
    case Overlay.Native: case Overlay.CityDefenses: case Overlay.HideCliffs: return null;
    case Overlay.Magistrate: entry = level(b.houseCourthouseAccess, 158); break;
    default: break;
  }
  // Without a chosen entry the selection stays on entry 0 of the group (TextSelect at the top of the handler).
  const selected = chosen ?? text(OVERLAY_TEXT_GROUP, entry >= 0 ? entry : 0);
  return { text: prefix + (selected ?? "") };
}
