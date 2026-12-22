/**
 * The map image of an empire city (native EmpireObjectCityImage, game/commerce/EmpireQueries.c): the first image of the
 * city group of its type, with the fixed offsets of the Egyptian cities and the culture offset of the foreign ones.
 */
import { EmpireCityType } from "./empire.js";
import { EMPIRE_CULTURE_TABLE } from "./empireCulture.js";
import { groupRuntimeId } from "./buildingImages.js";

/** Image groups of the empire cities (native ImageGroupEmpireCityDefault, Pharaoh, Egyptian and Foreign). */
const CityGroup = Object.freeze({ default: 274, pharaoh: 436, egyptian: 433, foreign: 438 });
/** Rank whose own city takes the Pharaoh city image. */
const PHARAOH_RANK = 10;
/** Offset of the Egyptian trade city in the default group. */
const EGYPTIAN_TRADE_OFFSET = 6;
/** Offset of the Egyptian city in the foreign group. */
const EGYPTIAN_OFFSET = 7;

/**
 * Image id of an empire city object.
 * @param {Object|null} context game context with imageTags and runtimeImages
 * @param {{cityType: number, nameId: number}} object the empire city object
 * @param {number} scenarioRank the scenario's initial rank
 * @returns {number} the runtime image id, 0 for an unknown type or a missing group
 */
export function empireCityImage(context, object, scenarioRank) {
  const first = (group) => groupRuntimeId(context, group) ?? 0;
  const cultureOffset = () => EMPIRE_CULTURE_TABLE[object.nameId]?.[0] ?? 0;
  switch (object.cityType) {
    case EmpireCityType.Ours:
      return scenarioRank === PHARAOH_RANK ? first(CityGroup.pharaoh) : first(CityGroup.default);
    case EmpireCityType.PharaohTrade:
      return first(CityGroup.pharaoh);
    case EmpireCityType.Pharaoh:
      return first(CityGroup.egyptian);
    case EmpireCityType.EgyptianTrade:
      return first(CityGroup.default) + EGYPTIAN_TRADE_OFFSET;
    case EmpireCityType.Egyptian:
      return first(CityGroup.foreign) + EGYPTIAN_OFFSET;
    case EmpireCityType.ForeignTrade:
      return first(CityGroup.default) + cultureOffset();
    case EmpireCityType.Foreign:
      return first(CityGroup.foreign) + cultureOffset();
    default:
      return 0;
  }
}
