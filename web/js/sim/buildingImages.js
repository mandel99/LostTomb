/**
 * Grid image of a newly placed building: the runtime image id that the original writes into the map's images
 * grid for each BuildingType (native BuildingConstructionAddToMap in game/building/ConstructionLoad.c, with the
 * vacant-lot and house-level tables of game/building/VacantLots.c and game/map/BuildingTiles.c).
 *
 * Image groups are native ImageGroup numbers (game/assets/ImageGroups.h). A group resolves to a runtime image
 * id through the sprite tags, as in cityRenderer.js, and the building image is that first image plus the
 * variant offset of the type.
 */
import { BuildingType } from "./buildMenu.js";
import { locateTagImage } from "../core/startup.js";

/** Native ImageGroup numbers used by the placement table (ImageGroups.h). */
export const ImageGroup = Object.freeze({
  GrainCrops: 325,
  PaintMaker: 737,
  SenetHouse: 286,
  Conservatory: 320,
  DanceSchool: 321,
  JugglerSchool: 315,
  Apothecary: 337,
  Mortuary: 444,
  Dentist: 336,
  ScribalSchool: 311,
  Library: 312,
  PoliceStation: 333,
  TempleOsiris: 294,
  TempleRa: 288,
  TemplePtah: 289,
  TempleSeth: 290,
  TempleBast: 345,
  MissionPost: 453,
  ArchitectPost: 350,
  TaxCollector: 332,
  Well: 292,
  MilitaryAcademy: 442,
  StoneQuarry: 456,
  WoodCutter: 334,
  ClayPit: 309,
  Brewery: 385,
  Weaver: 391,
  Weaponsmith: 392,
  Jeweler: 388,
  Potter: 394,
  HuntingLodge: 445,
  GoldMine: 454,
  GemstoneMine: 457,
  Firehouse: 347,
  CarpentersGuild: 360,
  BricklayersGuild: 326,
  StonemasonsGuild: 357,
  WaterSupply: 338,
  Courthouse: 331,
  WorkCamp: 346,
  PapyrusMaker: 313,
  Brickworks: 393,
  ChariotMaker: 389,
  Physician: 339,
  CopperMine: 465,
  SandstoneQuarry: 466,
  Zoo: 716,
  ArtisansGuild: 741,
  LampMaker: 736,
  Booth: 383,
  Pavilion: 317,
  Bazaar: 291,
  Granary: 368,
  PersonalMansion: 354,
  FamilyMansion: 355,
  DynastyMansion: 356,
  VillagePalace: 316,
  TownPalace: 308,
  CityPalace: 287,
  NativeHut: 452,
  Recruiter: 435,
  Roadblock: 367,
  Tower: 404,
  PyramidEntryTile: 497,
  MortuaryTemple: 760,
  Causeway: 761,
  ValleyTemple: 762,
  VacantLot: 305,
});

/** Image groups of the house levels, one per house type (native HouseImageData.imageGroups). */
const HOUSE_IMAGE_GROUPS = Object.freeze([
  295, 295, 296, 296, 297, 297, 298, 298, 299, 299, 300, 300, 301, 301, 302, 302, 303, 303, 304, 304,
]);
/** Variant count of an unmerged house, a power of two (native HouseImageData.normalVariants). */
const HOUSE_NORMAL_VARIANTS = Object.freeze([
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1,
]);
/** Offset of the variant of an unmerged house (native HouseImageData.mergedVariants, read as the unmerged offset). */
const HOUSE_UNMERGED_OFFSETS = Object.freeze([
  0, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0, 1, 0, 1, 0, 1,
]);
/** Number of house types; house types are BuildingType.HouseCrudeHut through BuildingType.HousePalatialEstate. */
const HOUSE_TYPE_COUNT = 20;
/** Native mask for the two native hut variants: random & (count - 1). */
const NATIVE_HUT_VARIANTS = 2;
/** Offset of the native meeting image from the native hut image group. */
const NATIVE_MEETING_OFFSET = 2;
/** Turns of the half-turn variants (mortuary temple, causeway): orientation / 2 masked to two variants. */
const HALF_TURN_VARIANTS = 2;

/** Building types that share one native image group with a different BuildingType name (ConstructionBaseImage and the placement switch). */
const GROUP_BY_TYPE_NAME = Object.freeze([
  ["NativeCrops", "GrainCrops"], ["PaintMaker", "PaintMaker"], ["SenetHouse", "SenetHouse"],
  ["BullfightSchool", "SenetHouse"], ["Conservatory", "Conservatory"], ["DanceSchool", "DanceSchool"],
  ["JugglerSchool", "JugglerSchool"], ["Apothecary", "Apothecary"], ["Mortuary", "Mortuary"],
  ["Dentist", "Dentist"], ["ScribalSchool", "ScribalSchool"], ["Library", "Library"],
  ["PoliceStation", "PoliceStation"], ["TempleOsiris", "TempleOsiris"], ["TempleGod5", "TempleOsiris"],
  ["TempleGod6", "TempleOsiris"], ["TempleGod7", "TempleOsiris"], ["TempleGod8", "TempleOsiris"],
  ["TempleGod9", "TempleOsiris"], ["TempleRa", "TempleRa"], ["TemplePtah", "TemplePtah"],
  ["TempleSeth", "TempleSeth"], ["TempleBast", "TempleBast"], ["MissionPost", "MissionPost"],
  ["ArchitectPost", "ArchitectPost"], ["TaxCollector", "TaxCollector"], ["Well", "Well"],
  ["MilitaryAcademy", "MilitaryAcademy"], ["MilitaryAcademy2", "MilitaryAcademy"],
  ["MilitaryAcademy3", "MilitaryAcademy"], ["StoneQuarry", "StoneQuarry"], ["WoodCutter", "WoodCutter"],
  ["ClayPit", "ClayPit"], ["Brewery", "Brewery"], ["Weaver", "Weaver"], ["Weaponsmith", "Weaponsmith"],
  ["Jeweler", "Jeweler"], ["Potter", "Potter"], ["HuntingLodge", "HuntingLodge"], ["GoldMine", "GoldMine"],
  ["GemstoneMine", "GemstoneMine"], ["Firehouse", "Firehouse"], ["CarpentersGuild", "CarpentersGuild"],
  ["BricklayersGuild", "BricklayersGuild"], ["StonemasonsGuild", "StonemasonsGuild"],
  ["WaterSupply", "WaterSupply"], ["Courthouse", "Courthouse"], ["WorkCamp", "WorkCamp"],
  ["PapyrusMaker", "PapyrusMaker"], ["Brickworks", "Brickworks"], ["ChariotMaker", "ChariotMaker"],
  ["Physician", "Physician"], ["CopperMine", "CopperMine"], ["SandstoneQuarry", "SandstoneQuarry"],
  ["Zoo", "Zoo"], ["ArtisansGuild", "ArtisansGuild"], ["LampMaker", "LampMaker"], ["Booth", "Booth"],
  ["Pavilion", "Pavilion"], ["Bazaar", "Bazaar"], ["BazaarUp", "Bazaar"], ["Granary", "Granary"],
  ["GranaryUp", "Granary"], ["PersonalMansion", "PersonalMansion"], ["FamilyMansion", "FamilyMansion"],
  ["DynastyMansion", "DynastyMansion"], ["VillagePalace", "VillagePalace"],
  ["VillagePalaceUp", "VillagePalace"], ["TownPalace", "VillagePalace"], ["TownPalaceUp", "TownPalace"],
  ["CityPalace", "CityPalace"], ["Recruiter", "Recruiter"], ["DistributionCenter", "Recruiter"],
  ["Roadblock", "Roadblock"], ["Tower", "Tower"], ["PyramidEntryTile", "PyramidEntryTile"],
]);

/** Image group by BuildingType value, built from the table above. */
const GROUP_BY_TYPE = new Map(GROUP_BY_TYPE_NAME.map(([typeName, groupName]) => [BuildingType[typeName], ImageGroup[groupName]]));

/** Lowest and highest BuildingType values of the house types (HouseCrudeHut and HousePalatialEstate). */
const FIRST_HOUSE_TYPE = BuildingType.HouseCrudeHut;
const LAST_HOUSE_TYPE = BuildingType.HousePalatialEstate;

/**
 * Returns the runtime image id of the first image of a native image group, or null when no loaded library holds it.
 * Same resolution as cityRenderer.js (tag lookup, then the library's runtime range).
 * @param {{imageTags?: Array, runtimeImages?: Array}} context game context
 * @param {number} group native ImageGroup number
 * @returns {number | null} runtime image id or null
 */
export function groupRuntimeId(context, group) {
  const tag = locateTagImage(context?.imageTags ?? [], group);
  if (!tag) return null;
  const runtimeId = tagToRuntime(context, tag);
  return runtimeId < 0 ? null : runtimeId;
}

/**
 * Converts a library image index (from a tag) to the runtime image id by searching the runtime table.
 * @param {{runtimeImages?: Array}} context game context
 * @param {{library: string, imageIndex: number}} tag library and image index of the tag
 * @returns {number} runtime image id, or -1 when no loaded library holds the index
 */
function tagToRuntime(context, tag) {
  const entry = (context?.runtimeImages ?? []).find(
    (item) => item.name === tag.library && item.count > 0 && tag.imageIndex >= item.skip && tag.imageIndex < item.skip + item.count,
  );
  return entry ? entry.first + tag.imageIndex - entry.skip : -1;
}

/**
 * Runtime image id of a native image group plus an offset; 0 when the group is not loaded.
 * @param {object} context game context
 * @param {number} group native ImageGroup number
 * @param {number} offset images after the first image of the group
 * @returns {number} runtime image id or 0
 */
function groupImage(context, group, offset = 0) {
  const base = groupRuntimeId(context, group);
  return base === null ? 0 : base + offset;
}

/**
 * Runtime image id of a house of the given level, as native HouseChangeTypeImage writes it for a house that
 * holds population (unmerged house). Returns 0 for a non-house type.
 * @param {object} context game context
 * @param {number} type BuildingType of the house (HouseCrudeHut..HousePalatialEstate)
 * @param {number} random the grid's random byte at the house tile (variant selection), default 0
 * @returns {number} runtime image id or 0
 */
export function houseLevelImage(context, type, random = 0) {
  const index = type - FIRST_HOUSE_TYPE;
  if (index < 0 || index >= HOUSE_TYPE_COUNT) return 0;
  const variants = HOUSE_NORMAL_VARIANTS[index];
  const variant = variants > 0 ? random & (variants - 1) : 0;
  return groupImage(context, HOUSE_IMAGE_GROUPS[index], HOUSE_UNMERGED_OFFSETS[index] + variant);
}

/**
 * Runtime image id that the original writes into the images grid for a building of `type` when it is placed.
 * Houses start as vacant lots (native HouseChangeToVacantLots, no population). Orientation variants read
 * orientation / 2 as the native surface orientation does. The placement path has no climate branch.
 * Types outside the ported table (farms, roads, shrines, statues, docks, ruins, monuments, walls) return 0.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {number} type BuildingType value
 * @param {{orientation?: number, random?: number}} [options] surface orientation (default 0) and grid random byte (default 0)
 * @returns {number} runtime image id, or 0 when unknown or not loaded
 */
export function buildingImage(context, type, options = {}) {
  const orientation = options.orientation ?? 0;
  const random = options.random ?? 0;
  const halfTurn = Math.floor(orientation / 2);
  if (type >= FIRST_HOUSE_TYPE && type <= LAST_HOUSE_TYPE) return groupImage(context, ImageGroup.VacantLot);
  switch (type) {
    case BuildingType.NativeHut:
      return groupImage(context, ImageGroup.NativeHut, random & (NATIVE_HUT_VARIANTS - 1));
    case BuildingType.NativeMeeting:
      return groupImage(context, ImageGroup.NativeHut, NATIVE_MEETING_OFFSET);
    case BuildingType.MortuaryTemple:
      return groupImage(context, ImageGroup.MortuaryTemple, halfTurn & (HALF_TURN_VARIANTS - 1));
    case BuildingType.Causeway:
      return groupImage(context, ImageGroup.Causeway, halfTurn & (HALF_TURN_VARIANTS - 1));
    case BuildingType.ValleyTemple:
      return groupImage(context, ImageGroup.ValleyTemple, halfTurn);
    default: {
      const group = GROUP_BY_TYPE.get(type);
      return group === undefined ? 0 : groupImage(context, group);
    }
  }
}
