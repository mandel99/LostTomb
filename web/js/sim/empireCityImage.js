/**
 * The map image of an empire city (native EmpireObjectCityImage, game/commerce/EmpireQueries.c): the first image of the
 * city group of its type, with the fixed offsets of the Egyptian cities and the culture offset of the foreign ones.
 */
import { EmpireCityType, EmpireObjectKind } from "./empire.js";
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

/**
 * Refreshes the image ids of the empire objects after a load (native EmpireRefreshObjectImages): a city takes its city
 * image, and an ornament takes its offset from the default image base, clamped to the default image limit. Unused
 * objects keep their id.
 * @param {Array<{inUse: number, kind: number, imageOffset: number, imageId: number, cityType: number, nameId: number}>} objects
 *   empire object records, updated in place
 * @param {{context: Object | null, scenarioRank: number, defaultImageBase: number, defaultImageLimit: number}} options
 *   game context, scenario rank, first image of the ornament group and its last image
 * @returns {void}
 */
export function refreshEmpireObjectImages(objects, { context, scenarioRank, defaultImageBase, defaultImageLimit }) {
  for (const object of objects) {
    if (object.inUse === 0) continue;
    if (object.kind === EmpireObjectKind.City) {
      object.imageId = empireCityImage(context, object, scenarioRank) & 65535;
    } else if (object.kind === EmpireObjectKind.Ornament) {
      const image = (object.imageOffset + (defaultImageBase & 65535)) & 65535;
      object.imageId = image > defaultImageLimit ? defaultImageLimit & 65535 : image;
    }
  }
}

/**
 * Refreshes the image ids and sizes of the empire cities after a load (native EmpireRefreshCityImageDimensions). The
 * city image is used when it is inside the image count; otherwise the first image gives the size.
 * @param {Array<{inUse: number, kind: number, cityType: number, nameId: number, imageId: number, imageWidth: number, imageHeight: number}>} objects
 *   empire object records, updated in place
 * @param {{context: Object | null, scenarioRank: number, images: Array<{width: number, height: number}>, imageCount: number}} options
 *   game context, scenario rank, the image table by image id and its count
 * @returns {void}
 */
export function refreshEmpireCityDimensions(objects, { context, scenarioRank, images, imageCount }) {
  for (const object of objects) {
    if (object.inUse === 0 || object.kind !== EmpireObjectKind.City) continue;
    const image = empireCityImage(context, object, scenarioRank) & 65535;
    object.imageId = image;
    const selected = image < imageCount ? image : 0;
    object.imageWidth = images[selected]?.width ?? 0;
    object.imageHeight = images[selected]?.height ?? 0;
  }
}
