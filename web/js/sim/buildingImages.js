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
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";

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
  Fort: 335,
  StorageYard: 351,
  LimestoneQuarry: 439,
  GraniteQuarry: 307,
  MortuaryTemple: 760,
  Causeway: 761,
  ValleyTemple: 762,
  VacantLot: 305,
  PavedRoad: 530,
  DirtRoad: 540,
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
  ["Fort", "Fort"], ["FortCharioteers", "Fort"], ["FortArchers", "Fort"], ["FortInfantry", "Fort"],
  ["StorageYard", "StorageYard"], ["StorageYardUp", "StorageYard"], ["LimestoneQuarry", "LimestoneQuarry"],
  ["GraniteQuarry", "GraniteQuarry"],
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
 * Runtime image id of a house of the given level once it is merged into a 2x2 house (native HouseMergeTo2x2):
 * the level's image group plus 5 when the level has an unmerged offset, else plus 4. Returns 0 for a non-house type.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {number} type house BuildingType
 * @returns {number} runtime image id of the merged house, or 0 when unknown or not loaded
 */
export function houseMergedImage(context, type) {
  const index = type - FIRST_HOUSE_TYPE;
  if (index < 0 || index >= HOUSE_TYPE_COUNT) return 0;
  const merged = HOUSE_UNMERGED_OFFSETS[index] !== 0 ? 5 : 4;
  return groupImage(context, HOUSE_IMAGE_GROUPS[index], merged);
}

/**
 * Runtime image id that the original writes into the images grid for a building of `type` when it is placed.
 * Houses start as vacant lots (native HouseChangeToVacantLots, no population). Orientation variants read
 * orientation / 2 as the native surface orientation does. The placement path has no climate branch.
 * Types outside the ported table (farms, roads, shrines and statues, which construction.js draws from the record, docks, ruins, monuments, walls) return 0.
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

/** Terrain bits of a road image: road and submerged road (native MapAdjacentTerrainAny mask). */
const ROAD_NEIGHBOUR_MASK = 64 + 134217728;

/** Terrain bit of a canal tile (native TerrainFlagCanal); canal and bridge images are chosen by canalRouting.js (canalImageAt, bridgeImageAt). */
const TERRAIN_CANAL = 256;

/** Terrain bit of a floodplain tile (native TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** Terrain flag of a gatehouse tile (native TerrainFlagGatehouse). */
const TERRAIN_GATEHOUSE = 32768;
/** Gatehouse types whose passage continues a road (native MapAdjacentAddGatehouseFlags). */
const ROAD_GATEHOUSES = new Set([
  BuildingType.MudGatehouse, BuildingType.BrickGatehouse, BuildingType.Gatehouse,
  BuildingType.MudGatehouseUp, BuildingType.BrickGatehouseUp, BuildingType.GatehouseUp,
]);

/** Group of the floodplain edge images whose sprites a road on floodplain keeps (native ImageGroupFloodplainEdge). */
const FLOODPLAIN_EDGE_ROAD_GROUP = 528;

/** Group of the floodplain road images (native ImageGroupFloodplainRoad). */
const FLOODPLAIN_ROAD_GROUP = 548;

/** Edge sprite offsets that a road turns into a crossing sprite, with the crossing offset (native MapRoadCanalCrossingImage). */
const CROSSING_OFFSETS = new Map([[52, 86], [48, 84], [54, 87], [50, 85]]);

/** First and last edge offsets that always take the crossing sprite (native 84..87 test). */
const CROSSING_ALWAYS_FIRST = 84;
const CROSSING_ALWAYS_LAST = 87;

/**
 * Image offset of a floodplain edge or groundwater sprite under a road (native MapRoadCanalCrossingImage): the four
 * edge offsets 48, 50, 52 and 54 turn into their crossing offsets, every other offset is returned unchanged.
 * @param {number} offset image offset within the sprite group
 * @returns {number} the crossing offset, or the offset itself
 */
export function roadCrossingOffset(offset) {
  return CROSSING_OFFSETS.get(offset) ?? offset;
}

/** Footprint byte bit that blocks a road image (native propertyFlags top bit). */
const FOOTPRINT_NO_ROAD = 128;

/** Terrain bit 13 (native MapLastTileIsBuildableForEditor reads it as the buildable bit). */
const TERRAIN_BUILDABLE_BIT = 8192;

/** Not in the C reconstruction: tile heights are not kept in the city grids, so a flat tile of height 1 is used when the caller gives none. */
const DEFAULT_HEIGHT = 1;

/** Neighbour offsets as [dx, dy], clockwise from north (native neighbor table, -228, -227, +1, ...). */
const NEIGHBOUR_STEPS = Object.freeze([[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1]]);

/** Paved road matching rows (native pavedRoad table): neighbour requirements, orientation offsets, value, frame count. */
const PAVED_ROAD_ROWS = Object.freeze([
  [[1, 0, 1, 0, 1, 0, 1, 0],[17, 17, 17, 17],0,1], [[1, 0, 1, 0, 1, 2, 0, 2],[13, 16, 15, 14],0,1],
  [[1, 1, 1, 1, 1, 2, 0, 2],[18, 21, 20, 19],0,1], [[1, 0, 1, 1, 1, 2, 0, 2],[26, 33, 32, 31],0,1],
  [[1, 1, 1, 0, 1, 2, 0, 2],[30, 29, 28, 27],0,1], [[0, 2, 1, 0, 1, 0, 1, 2],[14, 13, 16, 15],0,1],
  [[0, 2, 1, 1, 1, 1, 1, 2],[19, 18, 21, 20],0,1], [[0, 2, 1, 0, 1, 1, 1, 2],[31, 26, 33, 32],0,1],
  [[0, 2, 1, 1, 1, 0, 1, 2],[27, 30, 29, 28],0,1], [[1, 2, 0, 2, 1, 0, 1, 0],[15, 14, 13, 16],0,1],
  [[1, 2, 0, 2, 1, 1, 1, 1],[20, 19, 18, 21],0,1], [[1, 2, 0, 2, 1, 0, 1, 1],[32, 31, 26, 33],0,1],
  [[1, 2, 0, 2, 1, 1, 1, 0],[28, 27, 30, 29],0,1], [[1, 0, 1, 2, 0, 2, 1, 0],[16, 15, 14, 13],0,1],
  [[1, 1, 1, 2, 0, 2, 1, 1],[21, 20, 19, 18],0,1], [[1, 1, 1, 2, 0, 2, 1, 0],[33, 32, 31, 26],0,1],
  [[1, 0, 1, 2, 0, 2, 1, 1],[29, 28, 27, 30],0,1], [[1, 1, 1, 2, 0, 0, 0, 2],[22, 25, 24, 23],0,1],
  [[0, 2, 1, 1, 1, 2, 0, 0],[23, 22, 25, 24],0,1], [[0, 0, 0, 2, 1, 1, 1, 2],[24, 23, 22, 25],0,1],
  [[1, 2, 0, 0, 0, 2, 1, 1],[25, 24, 23, 22],0,1], [[1, 0, 1, 0, 1, 1, 1, 1],[34, 37, 36, 35],0,1],
  [[1, 1, 1, 0, 1, 0, 1, 1],[35, 34, 37, 36],0,1], [[1, 1, 1, 1, 1, 0, 1, 0],[36, 35, 34, 37],0,1],
  [[1, 0, 1, 1, 1, 1, 1, 0],[37, 36, 35, 34],0,1], [[1, 0, 1, 0, 1, 0, 1, 1],[38, 41, 40, 39],0,1],
  [[1, 1, 1, 0, 1, 0, 1, 0],[39, 38, 41, 40],0,1], [[1, 0, 1, 1, 1, 0, 1, 0],[40, 39, 38, 41],0,1],
  [[1, 0, 1, 0, 1, 1, 1, 0],[41, 40, 39, 38],0,1], [[1, 1, 1, 1, 1, 0, 1, 1],[42, 45, 44, 43],0,1],
  [[1, 1, 1, 1, 1, 1, 1, 0],[43, 42, 45, 44],0,1], [[1, 0, 1, 1, 1, 1, 1, 1],[44, 43, 42, 45],0,1],
  [[1, 1, 1, 0, 1, 1, 1, 1],[45, 44, 43, 42],0,1], [[1, 1, 1, 0, 1, 1, 1, 0],[46, 47, 46, 47],0,1],
  [[1, 0, 1, 1, 1, 0, 1, 1],[47, 46, 47, 46],0,1], [[1, 2, 1, 2, 0, 2, 0, 2],[4, 7, 6, 5],0,1],
  [[0, 2, 1, 2, 1, 2, 0, 2],[5, 4, 7, 6],0,1], [[0, 2, 0, 2, 1, 2, 1, 2],[6, 5, 4, 7],0,1],
  [[1, 2, 0, 2, 0, 2, 1, 2],[7, 6, 5, 4],0,1], [[1, 2, 0, 2, 1, 2, 0, 2],[0, 1, 0, 1],0,1],
  [[0, 2, 1, 2, 0, 2, 1, 2],[1, 0, 1, 0],0,1], [[1, 2, 0, 2, 0, 2, 0, 2],[8, 11, 10, 9],0,1],
  [[0, 2, 1, 2, 0, 2, 0, 2],[9, 8, 11, 10],0,1], [[0, 2, 0, 2, 1, 2, 0, 2],[10, 9, 8, 11],0,1],
  [[0, 2, 0, 2, 0, 2, 1, 2],[11, 10, 9, 8],0,1], [[0, 0, 0, 0, 0, 0, 0, 0],[12, 12, 12, 12],0,1],
  [[1, 1, 1, 1, 1, 1, 1, 1],[48, 48, 48, 48],0,1], [[2, 2, 2, 2, 2, 2, 2, 2],[12, 12, 12, 12],0,1],
]);

/** Dirt road matching rows (native dirtRoad table), same layout as PAVED_ROAD_ROWS. */
const DIRT_ROAD_ROWS = Object.freeze([
  [[1, 2, 1, 2, 1, 2, 1, 2],[17, 17, 17, 17],0,1], [[1, 2, 1, 2, 1, 2, 0, 2],[13, 16, 15, 14],0,1],
  [[0, 2, 1, 2, 1, 2, 1, 2],[14, 13, 16, 15],0,1], [[1, 2, 0, 2, 1, 2, 1, 2],[15, 14, 13, 16],0,1],
  [[1, 2, 1, 2, 0, 2, 1, 2],[16, 15, 14, 13],0,1], [[1, 2, 1, 2, 0, 2, 0, 2],[4, 7, 6, 5],0,1],
  [[0, 2, 1, 2, 1, 2, 0, 2],[5, 4, 7, 6],0,1], [[0, 2, 0, 2, 1, 2, 1, 2],[6, 5, 4, 7],0,1],
  [[1, 2, 0, 2, 0, 2, 1, 2],[7, 6, 5, 4],0,1], [[1, 2, 0, 2, 1, 2, 0, 2],[0, 1, 0, 1],0,1],
  [[0, 2, 1, 2, 0, 2, 1, 2],[1, 0, 1, 0],0,1], [[1, 2, 0, 2, 0, 2, 0, 2],[8, 11, 10, 9],0,1],
  [[0, 2, 1, 2, 0, 2, 0, 2],[9, 8, 11, 10],0,1], [[0, 2, 0, 2, 1, 2, 0, 2],[10, 9, 8, 11],0,1],
  [[0, 2, 0, 2, 0, 2, 1, 2],[11, 10, 9, 8],0,1], [[0, 2, 0, 2, 0, 2, 0, 2],[12, 12, 12, 12],0,1],
  [[2, 2, 2, 2, 2, 2, 2, 2],[12, 12, 12, 12],0,1],
]);

/**
 * Reads the road flags of the eight neighbours of a tile, clockwise from north, as 0 or 1 (native
 * MapAdjacentTerrainAny, MapAdjacentAddGatehouseFlags and MapAdjacentFlagsNormalize). Tiles outside the map count as no
 * road. A straight neighbour that is a gatehouse counts as road when its passage points at the tile: subtype 1 for the
 * north and south neighbours, 2 for the east and west ones.
 * @param {Object} grids grid object with the terrain and buildingIds arrays
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {Object[]} [buildings] building records, for the gatehouses
 * @returns {number[]} eight 0/1 values in NEIGHBOUR_STEPS order
 */
function neighbourRoadFlags(grids, x, y, buildings) {
  return NEIGHBOUR_STEPS.map(([dx, dy], slot) => {
    const nx = x + dx;
    const ny = y + dy;
    if (nx < 0 || ny < 0 || nx >= MAP_SIDE || ny >= MAP_SIDE) return 0;
    const index = gridIndex(nx, ny);
    if ((grids.terrain[index] & ROAD_NEIGHBOUR_MASK) !== 0) return 1;
    if (!buildings || slot % 2 !== 0 || (grids.terrain[index] & TERRAIN_GATEHOUSE) === 0) return 0;
    const building = buildings[grids.buildingIds[index]];
    return ROAD_GATEHOUSES.has(building?.buildingType) && building.subtype === (dx === 0 ? 1 : 2) ? 1 : 0;
  });
}

/**
 * Returns the signed value of the native height grid of a tile, which is the desirability chunk of the saved game
 * (the native heightValues pointer). An explicit context.heights array wins; without any grid the default applies.
 * @param {{heights?: Uint8Array | number[]} | null} context image context with the optional tile heights
 * @param {{desirability?: Int8Array | number[]}} grids grid object with the optional desirability grid
 * @param {number} index grid index of the tile
 * @returns {number} the signed height value
 */
function tileHeight(context, grids, index) {
  return context?.heights?.[index] ?? grids?.desirability?.[index] ?? DEFAULT_HEIGHT;
}

/**
 * Tells whether a tile counts as buildable for road, plaza and canal images (native MapLastTileIsBuildableForEditor): not
 * on the floodplain, and a height above 4, or a height of at least 1 with the buildable terrain bit.
 * @param {{heights?: Uint8Array | number[]} | null} context image context with the optional tile heights
 * @param {{terrain: Uint32Array}} grids grid object with the terrain flags
 * @param {number} index grid index of the tile
 * @returns {boolean} true when the tile is buildable
 */
export function isBuildableTile(context, grids, index) {
  if ((grids.terrain[index] & TERRAIN_FLOODPLAIN) !== 0) return false;
  const height = tileHeight(context, grids, index);
  return height > 4 || (height >= 1 && (grids.terrain[index] & TERRAIN_BUILDABLE_BIT) !== 0);
}

/**
 * Finds the first matching row of a road table: a row matches when every neighbour requirement holds, where 2
 * accepts either value (native MapImageContextMatch).
 * @param {Array} rows table rows as [neighbours, orientationOffsets, value, frameCount]
 * @param {number[]} adjacent eight 0/1 neighbour flags
 * @returns {Array | null} the matching row, or null
 */
function matchRoadRow(rows, adjacent) {
  for (const row of rows) {
    const requirements = row[0];
    let matched = true;
    for (let i = 0; i < 8 && matched; i++) {
      const control = requirements[i];
      if (control !== 2 && (control !== 0) !== (adjacent[i] !== 0)) matched = false;
    }
    if (matched) return row;
  }
  return null;
}

/**
 * Runtime image id of a road on a floodplain tile (native MapSetRoadImage, the floodplain branch). A floodplain edge
 * sprite that the road turns into a crossing keeps the crossing sprite of the edge group; any other tile takes the
 * dirt road row that matches its neighbours, in the floodplain road group.
 * @param {object} context game context with imageTags and runtimeImages
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {number} orientation surface orientation
 * @param {Object[]} [buildings] building records, for the gatehouses
 * @returns {number} runtime image id, or 0 when a group is not loaded or no row matches
 */
function floodplainRoadImage(context, grids, x, y, orientation, buildings) {
  const index = gridIndex(x, y);
  const edgeBase = groupRuntimeId(context, FLOODPLAIN_EDGE_ROAD_GROUP);
  if (edgeBase === null) return 0;
  const saved = grids.images[index] - edgeBase;
  const crossing = CROSSING_OFFSETS.get(saved) ?? saved;
  if (crossing !== saved || (saved >= CROSSING_ALWAYS_FIRST && saved <= CROSSING_ALWAYS_LAST)) return edgeBase + crossing;
  const base = groupRuntimeId(context, FLOODPLAIN_ROAD_GROUP);
  if (base === null) return 0;
  const row = matchRoadRow(DIRT_ROAD_ROWS, neighbourRoadFlags(grids, x, y, buildings));
  if (row === null) return 0;
  return base + row[1][Math.floor(orientation / 2) % 4];
}

/**
 * Runtime image id of the road drawn on a tile from its neighbours (native MapSetRoadImage). A road is paved
 * when the tile is buildable, otherwise dirt. Floodplain tiles and the tiles of a flood object that is no floodplain take
 * the floodplain branch (floodplainRoadImage).
 * Tiles with a building or a canal take no road image here (the canal case is bridgeImageAt), and neither do tiles
 * whose group is not loaded.
 * The animation frame is always 0, because every road row has one frame.
 * @param {object} context game context with imageTags and runtimeImages (and optional heights, forcePavedRoads)
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {{orientation?: number, floodObjects?: Set<number>, buildings?: Object[]}} [options] surface orientation
 *   (default 0), the grid indexes of the flood objects that are no floodplain (farmTypes.js inactiveFloodTiles) and the
 *   building records, which let a gatehouse continue the road
 * @returns {number} runtime image id, or 0 when the tile takes no road image
 */
export function roadImage(context, grids, x, y, options = {}) {
  if (x < 0 || y < 0 || x >= MAP_SIDE || y >= MAP_SIDE) return 0;
  const index = gridIndex(x, y);
  if (grids.buildingIds[index] !== 0) return 0;
  if ((grids.footprints[index] & FOOTPRINT_NO_ROAD) !== 0) return 0;
  const terrain = grids.terrain[index];
  const forcePaved = context?.forcePavedRoads === true;
  if (!forcePaved && (terrain & TERRAIN_CANAL) !== 0) return 0;
  if (!forcePaved && ((terrain & TERRAIN_FLOODPLAIN) !== 0 || options.floodObjects?.has(index))) {
    return floodplainRoadImage(context, grids, x, y, options.orientation ?? 0, options.buildings);
  }
  const paved = forcePaved || isBuildableTile(context, grids, index);
  const rows = paved ? PAVED_ROAD_ROWS : DIRT_ROAD_ROWS;
  const row = matchRoadRow(rows, neighbourRoadFlags(grids, x, y, options.buildings));
  if (row === null) return 0;
  const base = groupRuntimeId(context, paved ? ImageGroup.PavedRoad : ImageGroup.DirtRoad);
  if (base === null) return 0;
  const orientation = options.orientation ?? 0;
  return base + row[1][Math.floor(orientation / 2) % 4];
}
