/**
 * City overlays (OverlayIds.h, OverlayMetrics.c, OverlayColumns.c, OverlayColumnDraw.c, OverlayTop.c). An overlay
 * shows one value of every building as a column of height 0 to 10 above it. The metric functions give the
 * height of a value, the column rules pick the value each overlay shows, and drawOverlay draws the columns in the
 * renderer's walker pass.
 *
 * Tile overlays (OverlayTiles.c, CityGround.c DrawOverlayTile): overlayTileImage returns the flat ground image of a
 * tile while an overlay is active, or null to keep the normal image. Columns are drawn with the native column
 * sprites (OverlayColumnDraw.c). The cliff overlay draws the irrigation ground (OverlayDrawIrrigationGround); its editor
 * twin, the alternate overlay of the H key, exists only in the map editor. A column rule (columnFor) returns null, so the overlay
 * shows no column, when the decoded building lacks the field it reads.
 */
import { scaleValueToPercent } from "../sim/percentage.js";
import { buildingParts } from "./overlayEdges.js";
import { DIAMOND_LEFT, DIAMOND_TOP, gridTileOfMap, gridXY, isoOffset, rotateTile } from "./cityGeometry.js";
import { BuildingType, BuildMenuRow } from "../sim/buildMenu.js";
import { followLink } from "../sim/fire.js";
import { storageyardResourceAmount } from "../sim/storage.js";

/** Overlay picture of a tile: a runtime image id, parts {image, dx, dy} drawn from the tile origin, or null for the normal tile. @typedef {number | Array<{image: number, dx: number, dy: number}> | null} OverlayTileImage */

/** City overlay ids (OverlayIds.h, the current overlay word). */
export const OVERLAYS = Object.freeze({
  None: 0, RisksMenu: 1, WaterMenu: 2, EntertainmentMenu: 3, Religion: 4, EducationMenu: 5, HealthMenu: 6,
  AdministrationMenu: 7, Fire: 8, Damage: 9, Crime: 10, Entertainment: 11, Juggler: 12, Musician: 13,
  Dancer: 14, SenetPlayers: 15, Zookeepers: 16, Education: 17, ScribalSchools: 18, Library: 19,
  WaterCrossings: 20, Dentist: 21, Physician: 22, Apothecary: 23, Mortuary: 24, TaxIncome: 25,
  BazaarAccess: 26, Desirability: 27, Fertility: 28, Labor: 29, Native: 30, Problems: 31, UnusedProblems: 32,
  Grain: 33, Chickpeas: 34, Pomegranates: 35, Figs: 36, Meat: 37, Game: 38, Pottery: 39, Jewelry: 40,
  Linen: 41, Beer: 42, Disease: 43, InfectedHousing: 44, Water: 45, EmptyHousing: 46, Irrigation: 47,
  Malaria: 48, CityDefenses: 49, Magistrate: 50, HideCliffs: 51,
});

/** Building state of a standing building (BuildingState.InUse in sim/cityState.js). */
const BUILDING_IN_USE = 1;

/** Column styles (OverlayColumnDraw): service, risk and water columns. */
export const OverlayStyle = Object.freeze({ Service: 0, Risk: 1, Water: 2 });

/** Tallest column drawn (OverlayColumnDraw caps the height). */
export const COLUMN_MAX_HEIGHT = 10;
/** Pixels between two stacked column pieces, and the top of the column over its base. */
export const COLUMN_STEP_PIXELS = 10;
/** Sprite offset of the column pictures for the second style (the native colour set 12). */
const STYLE_TWO_OFFSET = 12;
/** Sprite offsets of the risk and service columns by height band (9, 7, 5 and below). */
const HEIGHT_BANDS = Object.freeze([
  { minimum: 9, offset: 9 }, { minimum: 7, offset: 6 }, { minimum: 5, offset: 3 },
]);

/** Building types of the overlay rules (BuildingTypeIds.h). */
export const OverlayBuildingType = Object.freeze({
  Bandstand: 30, Booth: 31, Pavilion: 33, BullfightSchool: 37, PoliceStation: 55, Bazaar: 70, Granary: 71,
  FishingWharf: 76, Oracle: 98, BurningRuin: 99, Courthouse: 184, BazaarUp: 190, GranaryUp: 191, Sphinx: 210,
  Zoo: 226, TempleFirst: 65, TempleLast: 69, FestivalSquare: 209, StorageYard: 72, StorageRoom: 73,
});

/** Edge-grid bit of a tile that draws its building top and column (DrawBuildingTop). */
const TOP_DRAW_BIT = 64;
/** Building types that an overlay shows as they are (native overlayBuildingTypes, one list per overlay id). */
const SHOWN_TYPES = new Map([
  [OVERLAYS.Religion, new Set([BuildMenuRow.SubmenuShrines, BuildingType.FestivalSquare, BuildingType.Oracle, BuildingType.ShrineOsiris,
    BuildingType.ShrineRa, BuildingType.ShrinePtah, BuildingType.ShrineSeth, BuildingType.ShrineBast, BuildingType.TempleOsiris,
    BuildingType.TempleRa, BuildingType.TemplePtah, BuildingType.TempleSeth, BuildingType.TempleBast, BuildingType.TempleComplexOsiris,
    BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah, BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast,
    BuildingType.Sphinx])],
  [OVERLAYS.Fire, new Set([BuildingType.Firehouse])],
  [OVERLAYS.Damage, new Set([BuildingType.ArchitectPost])],
  [OVERLAYS.Crime, new Set([BuildingType.PoliceStation, BuildingType.Courthouse, BuildingType.FortCharioteers, BuildingType.FortArchers,
    BuildingType.FortInfantry, BuildingType.Fort])],
  [OVERLAYS.Entertainment, new Set([BuildingType.Booth, BuildingType.JugglerSchool, BuildingType.Bandstand, BuildingType.Conservatory,
    BuildingType.Pavilion, BuildingType.DanceSchool, BuildingType.SenetHouse, BuildingType.FestivalSquare, BuildingType.Zoo])],
  [OVERLAYS.Juggler, new Set([BuildingType.Booth, BuildingType.JugglerSchool])],
  [OVERLAYS.Musician, new Set([BuildingType.Bandstand, BuildingType.Conservatory])],
  [OVERLAYS.Dancer, new Set([BuildingType.Pavilion, BuildingType.DanceSchool])],
  [OVERLAYS.SenetPlayers, new Set([BuildingType.SenetHouse])],
  [OVERLAYS.Zookeepers, new Set([BuildingType.Zoo])],
  [OVERLAYS.Education, new Set([BuildingType.ScribalSchool, BuildingType.Library])],
  [OVERLAYS.ScribalSchools, new Set([BuildingType.ScribalSchool])],
  [OVERLAYS.Library, new Set([BuildingType.Library])],
  [OVERLAYS.Dentist, new Set([BuildingType.Dentist])],
  [OVERLAYS.Physician, new Set([BuildingType.Physician])],
  [OVERLAYS.Apothecary, new Set([BuildingType.Apothecary])],
  [OVERLAYS.Mortuary, new Set([BuildingType.Mortuary])],
  [OVERLAYS.TaxIncome, new Set([BuildingType.TaxCollector, BuildingType.TaxCollectorUp, BuildingType.VillagePalaceUp,
    BuildingType.TownPalaceUp, BuildingType.CityPalace])],
  [OVERLAYS.BazaarAccess, new Set([BuildingType.Bazaar, BuildingType.BazaarUp, BuildingType.Granary, BuildingType.GranaryUp,
    BuildingType.StorageYard, BuildingType.StorageYardUp, BuildingType.StorageRoom])],
  [OVERLAYS.Disease, new Set([BuildingType.Physician])],
  [OVERLAYS.Water, new Set([BuildingType.Well, BuildingType.WaterSupply])],
  [OVERLAYS.Malaria, new Set([BuildingType.Apothecary])],
  [OVERLAYS.CityDefenses, new Set([BuildingType.FortCharioteers, BuildingType.FortArchers, BuildingType.FortInfantry,
    BuildingType.FortGround, BuildingType.PoliceStation, BuildingType.TriumphalArch, BuildingType.Fort, BuildingType.MudGatehouse,
    BuildingType.MudTower, BuildingType.BrickTower, BuildingType.Tower, BuildingType.BrickWall, BuildingType.Wall,
    BuildingType.BrickGatehouse, BuildingType.Gatehouse, BuildingType.MudGatehouseUp, BuildingType.BrickGatehouseUp,
    BuildingType.GatehouseUp, BuildingType.MilitaryAcademy, BuildingType.MilitaryAcademy2, BuildingType.MilitaryAcademy3,
    BuildingType.Recruiter, BuildingType.TransportWharf, BuildingType.WarshipWharf])],
  [OVERLAYS.Magistrate, new Set([BuildingType.Courthouse])],
]);

/**
 * Tells whether the overlay shows the building itself instead of a column (BuildingOverlayAllows): the cliff overlay
 * shows everything, the fire overlay a building in ruins, and every other overlay the types of its native list.
 * @param {number} overlayId overlay id
 * @param {{buildingType: number, ruinTimer?: number}} building building of the tile (the first part of a chain)
 * @returns {boolean} true when the building is drawn as it is
 */
function overlayShowsBuilding(overlayId, building) {
  if (overlayId === OVERLAYS.HideCliffs) return true;
  if (overlayId === OVERLAYS.Fire && (building.ruinTimer ?? 0) !== 0) return true;
  return SHOWN_TYPES.get(overlayId)?.has(building.buildingType) ?? false;
}
/** Largest footprint code of a multi-tile building (6x6 tiles). */
const MAX_FOOTPRINT = 5;
/** Shift of a storage yard's parts by view orientation top, right, bottom, left, in game pixels (OverlayDrawBuildingProblems). */
const STORAGE_YARD_SHIFT = Object.freeze([{ dx: -60, dy: 30 }, { dx: 0, dy: 0 }, { dx: -60, dy: -30 }, { dx: -120, dy: 0 }]);

/** Resource ids a bazaar column counts (Grain to GameMeat, ResourceIds.h). */
const FIRST_FOOD_RESOURCE = 1;
const LAST_FOOD_RESOURCE = 8;
/** Grid columns of the map (index = row * GRID_COLUMNS + column; the walker layer uses the same width). */
const GRID_COLUMNS = 228;
/** Percent scale of the labor and coverage columns, and the houses that a building can cover. */
const COVERAGE_MAX = 300;
/** Divisor of a percent value into a column height. */
const PERCENT_PER_LEVEL = 100;
/** Divisor of the access and service values into a column height. */
const ACCESS_PER_LEVEL = 10;
/** Risk values are in hundredths; a column level is one hundred. */
const RISK_PER_LEVEL = 100;
/** Entertainment and labor metrics use these scale factors. */
const RELIGION_FACTOR = 17;
const LABOR_DIVISOR = 10;
const TAX_RATE_NUMERATOR = 20;
const TAX_RATE_DIVISOR = 100;
/** Fertility bands: the value below which each height applies (0 gives 0, values from 80 give 9). */
const FERTILITY_BANDS = Object.freeze([10, 20, 30, 40, 50, 60, 70, 80]);
/** Desirability thresholds of OverlayDesirabilityHeight. */
const DESIRABILITY_FLOOR = -10;

/** Image group of the overlay column pictures (spriteTags 372, columnImageBase of WindowsMissionRuntime.c). */
export const COLUMN_GROUP = 372;
/** Image groups of the overlay tiles (OverlayTiles.c enum). */
export const TileGroup = Object.freeze({
  meadow: 507, problem: 517, desirability: 554, desirabilityHouse: 555, levelShades: 542, waterTile: 556, waterHouse: 557,
});
/** Offset of the house problem pictures after the building ones (OverlayTiles.c, GroupProblem + 4). */
const HOUSE_PROBLEM_OFFSET = 4;
/** Column sprite offset from the column picture base (OverlayColumnDraw: the cap is two pictures on). */
const CAP_OFFSET = 2;
/** Terrain flags of the tile rules (TerrainFlag, as the renderer reads them). */
const TILE_FLAG = Object.freeze({
  tree: 1, rock: 2, water: 4, building: 8, shrub: 16, garden: 32, road: 64, groundwater: 128, canal: 256, elevation: 512,
  accessRamp: 1024, rubble: 4096, wellAccess: 8192, wall: 16384, marshland: 262144, oreRock: 1048576,
  secondOreRock: 2097152, dune: 33554432, deepWater: 67108864, monumentRock: 536870912, monumentFloor: 1 << 30,
});
/** What a road or canal has to go around (TerrainMaskObstacle): rock of any kind and the blocking ground bits. */
const OBSTACLE_MASK = TILE_FLAG.rock | TILE_FLAG.oreRock | TILE_FLAG.secondOreRock | TILE_FLAG.monumentRock | TILE_FLAG.tree
  | TILE_FLAG.water | TILE_FLAG.shrub | TILE_FLAG.garden | TILE_FLAG.elevation | TILE_FLAG.rubble | TILE_FLAG.marshland
  | TILE_FLAG.dune | TILE_FLAG.deepWater;
/** Terrain bits the water ground tile reads (TerrainMaskGroundwaterWellAccess). */
const WATER_BITS = TILE_FLAG.groundwater | TILE_FLAG.wellAccess;
/** Mask of the meadow variants a wall tile picks from the random grid. */
const MEADOW_VARIANTS_MASK = 7;
/** Grid footprint mask: the low nibble holds the part of a multi-tile building (CityGround.c). */
const FOOTPRINT_MASK = 15;
/** Royal tombs and Abu Simbel keep their own image under every overlay (CityGround.c SpecialBuilding). */
const SPECIAL_BUILDINGS = new Set([229, 230, 234, 235, 236]);
/** Scale of a goods stock into a shade level (OverlayTiles.c: 0.0003125 times -9, truncated). */
const GOODS_SCALE = 0.0003125;
const GOODS_LEVEL_SCALE = -9;
/** Shade level of a house stock of 4 per unit (OverlayTiles.c amount * 4 for houses). */
const HOUSE_GOODS_FACTOR = 4;
/** Highest shade level of the goods and desirability pictures. */
const MAX_SHADE_LEVEL = 9;
/** Desirability picture levels: values above the floor shift by two, from 70 on the top level. */
const DESIRABILITY_LEVEL_TOP = 70;
const DESIRABILITY_SHIFT = 2;

/**
 * Overlays whose tiles get their own ground image: resource overlays (goods pictures per the resource pair of
 * CityGround.c DrawOverlayTile: the resource and the house resource, both 0 based), desirability and fertility.
 * Water and irrigation keep the normal tile.
 */
const GOODS_RESOURCES = new Map([
  [OVERLAYS.Grain, [1, 0]], [OVERLAYS.Chickpeas, [3, 2]], [OVERLAYS.Pomegranates, [6, 5]], [OVERLAYS.Figs, [2, 1]],
  [OVERLAYS.Meat, [4, 3]], [OVERLAYS.Game, [5, 4]], [OVERLAYS.Pottery, [13, 9]], [OVERLAYS.Jewelry, [19, 11]],
  [OVERLAYS.Linen, [17, 10]], [OVERLAYS.Beer, [15, 8]],
]);
/** Building types of the goods rules (BuildingTypeIds.h): bazaars, granaries, storage yards and rooms. */
const GoodsBuilding = Object.freeze({
  bazaars: [70, 190], granaries: [71, 191], storageYards: [72, 193], storageRoom: 73,
});

/**
 * Column height of a soil fertility byte (OverlayFertilityHeight): zero for no fertility, then one per ten.
 * @param {number} value fertility 0 to 255
 * @returns {number} height 0 to 9
 */
export function fertilityHeight(value) {
  if (value === 0) return 0;
  const band = FERTILITY_BANDS.findIndex((limit) => value < limit);
  return band === -1 ? 9 : band + 1;
}

/**
 * Column height of a desirability value (OverlayDesirabilityHeight). Empty unbuildable ground shows nothing.
 * @param {number} value signed desirability
 * @param {boolean} buildable whether the tile carries the building flag
 * @returns {number} height 0 to 9
 */
export function desirabilityHeight(value, buildable) {
  if (!buildable && value === 0) return 0;
  if (value < DESIRABILITY_FLOOR) return 0;
  if (value < -5) return 1;
  if (value < 0) return 2;
  if (value === 0) return 3;
  if (value < 5) return 4;
  if (value < 10) return 5;
  if (value < 15) return 6;
  if (value < 20) return 7;
  return value > 24 ? 9 : 8;
}

/**
 * Column height of a house's malaria risk (OverlayMalariaHeight): zero for buildings that are not houses.
 * @param {{houseSize: number, houseMalariaRisk: number}} building building record
 * @returns {number} height
 */
export function malariaHeight(building) {
  return building.houseSize === 0 ? 0 : Math.trunc(building.houseMalariaRisk / RISK_PER_LEVEL);
}

/**
 * Column height of a house's disease (plague) risk (OverlayDiseaseHeight).
 * @param {{houseSize: number, housePlagueRisk: number}} building building record
 * @returns {number} height
 */
export function diseaseHeight(building) {
  return building.houseSize === 0 ? 0 : Math.trunc(building.housePlagueRisk / RISK_PER_LEVEL);
}

/**
 * Column height of a house's crime risk (OverlayCrimeHeight): police stations, courthouses and ruins show none.
 * @param {{buildingType: number, houseSize: number, houseCrimeRisk: number}} building building record
 * @returns {number} height
 */
export function crimeHeight(building) {
  if (building.buildingType === OverlayBuildingType.PoliceStation || building.buildingType === OverlayBuildingType.Courthouse
    || building.buildingType === OverlayBuildingType.BurningRuin) return 0;
  if (building.houseSize === 0) return 0;
  return Math.trunc(building.houseCrimeRisk / RISK_PER_LEVEL);
}

/**
 * Column height of a food stock (OverlayFoodStockHeight): the food a house holds against its population.
 * @param {Array<Object>} buildings building records
 * @param {Array<{foodTypes: number}>} houseModels house models by level
 * @param {number} buildingId index of the building
 * @param {boolean} foodSupplyAvailable whether the city has food to supply
 * @returns {number} height 0, 1, 5 or 10
 */
export function foodStockHeight(buildings, houseModels, buildingId, foodSupplyAvailable) {
  const building = buildings[buildingId];
  const excluded = building.buildingType === OverlayBuildingType.Bazaar || building.buildingType === OverlayBuildingType.BazaarUp
    || building.buildingType === OverlayBuildingType.FishingWharf || building.buildingType === OverlayBuildingType.Granary
    || building.buildingType === OverlayBuildingType.GranaryUp || building.houseSize === 0 || !foodSupplyAvailable;
  if (excluded) return 0;
  const population = houseModels[building.subtype].foodTypes !== 0 ? building.housePopulation : 0;
  const stored = building.houseFood.reduce((sum, food) => sum + food, 0);
  if (population === 0) return 0;
  const percentage = scaleValueToPercent(stored, population).value;
  if (percentage > 200) return 0;
  if (percentage >= 100) return 1;
  return percentage <= 0 ? 10 : 5;
}

/**
 * Column height of a labor coverage value (OverlayLaborHeight): the houses a building covers, out of 300.
 * @param {{houseSize: number, housesCovered: number}} building building record
 * @returns {number} height
 */
export function laborHeight(building) {
  if (building.houseSize !== 0) return 0;
  return Math.trunc(scaleValueToPercent(building.housesCovered, COVERAGE_MAX).value / LABOR_DIVISOR);
}

/**
 * Progress of a farm as a percentage of its maximum (OverlayFarmProgressPercent).
 * @param {{farmProgress: number}} building farm record
 * @param {number} maximumProgress the farm progress maximum
 * @returns {number} percent
 */
export function farmProgressPercent(building, maximumProgress) {
  return scaleValueToPercent(building.farmProgress, maximumProgress).value;
}

/**
 * Column height of the religion metric (OverlayReligionHeight): gods a house worships, scaled by 1.7.
 * @param {{buildingType: number, houseSize: number, numGods: number}} building building record
 * @param {number} religionTotal temples and shrines counted by the city, plus the oracles
 * @returns {number} height
 */
export function religionHeight(building, religionTotal) {
  if (building.buildingType === OverlayBuildingType.Oracle || building.buildingType === OverlayBuildingType.Sphinx) return 0;
  if (building.houseSize === 0 || religionTotal === 0) return 0;
  return Math.trunc((building.numGods * RELIGION_FACTOR) / LABOR_DIVISOR);
}

/**
 * Column height of the entertainment metric (OverlayEntertainmentHeight): the entertainment a house lacks.
 * @param {{buildingType: number, houseSize: number, entertainment: number}} building building record
 * @param {number[]} venueCounts number of active venues in each of the nine venue kinds
 * @returns {number} height
 */
export function entertainmentHeight(building, venueCounts) {
  if ((building.buildingType >= OverlayBuildingType.Bandstand && building.buildingType <= OverlayBuildingType.BullfightSchool)
    || building.buildingType === OverlayBuildingType.Zoo) return 0;
  if (building.houseSize === 0) return 0;
  if (venueCounts.reduce((sum, count) => sum + count, 0) === 0) return 0;
  return 10 - Math.trunc(building.entertainment / LABOR_DIVISOR);
}

/**
 * Column height of a damaged terrain tile (OverlayDamageTerrainHeight).
 * @param {number[]} damageTerrain damage value per grid cell
 * @param {number} gridOffset grid index of the tile
 * @returns {number} height
 */
export function damageTerrainHeight(damageTerrain, gridOffset) {
  return Math.trunc(damageTerrain[gridOffset] / RISK_PER_LEVEL);
}

/**
 * Index of the overlay tile image of a building type (BuildingTypeOverlayTileIndex), or -1 when the type has none.
 * @param {number[]} overlayImageIds overlay image id per building type (0 for none)
 * @param {number} buildingType building type
 * @param {number} typeCount number of building types
 * @returns {number} tile index or -1
 */
export function buildingTypeOverlayTileIndex(overlayImageIds, buildingType, typeCount) {
  if (buildingType >= 0 && buildingType < typeCount && overlayImageIds[buildingType] > 0) {
    return overlayImageIds[buildingType] - 1;
  }
  return -1;
}

/**
 * Sprite offset of a column's pictures (OverlayColumnDraw): style two uses its own set; other styles step
 * with the height band.
 * @param {number} height column height, already capped
 * @param {number} style OverlayStyle value
 * @returns {number} offset added to the column picture base
 */
export function columnSpriteOffset(height, style) {
  if (style === OverlayStyle.Water) return STYLE_TWO_OFFSET;
  if (style === OverlayStyle.Service) return 0;
  const band = HEIGHT_BANDS.find((entry) => height >= entry.minimum);
  return band ? band.offset : 0;
}

/**
 * The pieces of a column of `height` with its base at the origin (OverlayColumnDraw): a cap above the
 * building, a base piece at the top of the stack and one middle piece per level under it. The top piece is
 * placed `topHeight` pixels above the stack; the native sprite supplies that height, so callers pass it.
 * @param {number} height column height (capped to COLUMN_MAX_HEIGHT)
 * @param {number} topHeight height in pixels of the base sprite
 * @returns {Array<{piece: string, dx: number, dy: number}>} pieces with offsets from the building's anchor
 */
export function columnPieces(height, topHeight = 0) {
  const level = Math.min(height, COLUMN_MAX_HEIGHT);
  const cap = { piece: "cap", dx: 9, dy: -8 };
  if (level === 0) return [cap];
  if (level === 1) return [cap, { piece: "base", dx: 5, dy: 5 - topHeight }];
  const pieces = [cap, { piece: "base", dx: 5, dy: -level * COLUMN_STEP_PIXELS - topHeight + 15 }];
  for (let step = 0; step < level - 1; step++) {
    pieces.push({ piece: "middle", dx: 17, dy: -5 - step * COLUMN_STEP_PIXELS });
  }
  return pieces;
}

/**
 * Column rule of an overlay for one building (the value OverlayColumns.c draws): returns the height and the style,
 * or null when the overlay shows nothing for this building or its field is not decoded yet.
 * @param {number} overlay OVERLAYS value
 * @param {Object} building decoded building record
 * @param {{houseModels?: Array<{foodTypes: number}>, canProduce?: (resource: number) => boolean, canImport?: (resource: number) => boolean}} context city lookups
 * @returns {{height: number, style: number} | null} column, or null
 */
export function columnFor(overlay, building, context = {}) {
  if (overlay === OVERLAYS.Labor) return building.houseSize === 0 ? { height: columnPercent(building), style: OverlayStyle.Service } : null;
  if (overlay === OVERLAYS.Fire || overlay === OVERLAYS.Damage) {
    // Risk columns skip the extra parts of a multi-tile building (prevPartBuildingId is nonzero for them).
    const risk = overlay === OVERLAYS.Fire ? building.fireRisk : building.damageRisk;
    if (risk === undefined || building.prevPartBuildingId !== 0) return null;
    return { height: Math.trunc(risk / RISK_PER_LEVEL), style: OverlayStyle.Risk };
  }
  if (overlay === OVERLAYS.Religion) {
    if (building.houseSize === 0 || building.houseGodCount === undefined) return null;
    return { height: building.houseGodCount * RELIGION_FACTOR, style: OverlayStyle.Service };
  }
  const house = HOUSE_COLUMN_RULES.get(overlay);
  if (house) {
    if (building.houseSize === 0) return null;
    const value = building[house.field];
    if (value === undefined) return null;
    return { height: Math.trunc(value / house.divisor), style: house.style };
  }
  if (overlay === OVERLAYS.Crime) return building.houseSize === 0 ? null : { height: Math.trunc(building.houseCrimeRisk / RISK_PER_LEVEL), style: OverlayStyle.Risk };
  if (overlay === OVERLAYS.Disease) return building.houseSize === 0 ? null : { height: diseaseHeight(building), style: OverlayStyle.Risk };
  if (overlay === OVERLAYS.Malaria) return building.houseSize === 0 ? null : { height: malariaHeight(building), style: OverlayStyle.Risk };
  if (overlay === OVERLAYS.Entertainment) return building.houseSize === 0 || building.houseEntertainment === undefined
    ? null : { height: Math.trunc(building.houseEntertainment / ACCESS_PER_LEVEL), style: OverlayStyle.Service };
  if (overlay === OVERLAYS.TaxIncome) {
    if (building.houseSize === 0 || building.taxCollectorService === undefined) return null;
    return {
      height: Math.trunc((building.taxCollectorService * TAX_RATE_NUMERATOR) / TAX_RATE_DIVISOR),
      style: OverlayStyle.Service,
    };
  }
  if (overlay === OVERLAYS.BazaarAccess) return bazaarColumn(building, context);
  return null;
}

/** Percent of the houses a non-house building covers, for the labor overlay (OverlayCoverageColumnDraw). */
function columnPercent(building) {
  return scaleValueToPercent(building.housesCovered, COVERAGE_MAX).value;
}

/** Access and service fields of houses: the field read and its divisor, by overlay. */
const HOUSE_COLUMN_RULES = new Map([
  [OVERLAYS.Juggler, { field: "houseBoothAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Musician, { field: "houseBandstandAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Dancer, { field: "housePavilionAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.SenetPlayers, { field: "houseSenetAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Zookeepers, { field: "houseZooAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.ScribalSchools, { field: "houseSchoolAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Library, { field: "houseLibraryAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Dentist, { field: "houseDentistAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Physician, { field: "housePhysicianAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Apothecary, { field: "houseApothecaryAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Mortuary, { field: "houseMortuaryAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Magistrate, { field: "houseCourthouseAccess", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Service }],
  [OVERLAYS.Water, { field: "houseWaterService", divisor: ACCESS_PER_LEVEL, style: OverlayStyle.Water }],
]);

/**
 * Bazaar access column: the food a house can get from the stocks the city can produce or import, as a percent of
 * the population that eats.
 * @param {Object} building house record
 * @param {{houseModels?: Array<{foodTypes: number}>, canProduce?: (r: number) => boolean, canImport?: (r: number) => boolean}} context lookups
 * @returns {{height: number, style: number} | null} column or null
 */
function bazaarColumn(building, context) {
  if (building.houseSize === 0 || !building.houseInventory || !context.houseModels) return null;
  let population = context.houseModels[building.subtype]?.foodTypes ? building.housePopulation : 0;
  let stock = 0;
  for (let resource = FIRST_FOOD_RESOURCE; resource <= LAST_FOOD_RESOURCE; resource++) {
    if (!(context.canProduce?.(resource) || context.canImport?.(resource))) continue;
    stock += building.houseInventory[resource - 1];
  }
  const percent = population !== 0 ? scaleValueToPercent(stock, population).value : 0;
  return { height: Math.trunc(percent / PERCENT_PER_LEVEL), style: OverlayStyle.Service };
}

/**
 * Shade picture of a level 0 to 9 (OverlayTiles.c GroupLevelShades plus the level).
 * @param {{groupRuntimeId?: (group: number) => number | null}} renderer city renderer
 * @param {number} level shade level
 * @returns {number | null} runtime image id, or null while the group is not loaded
 */
function shadeImage(renderer, level) {
  const base = renderer.groupRuntimeId?.(TileGroup.levelShades) ?? null;
  return base === null ? null : base + level;
}

/**
 * Shade level of a goods stock (OverlayDrawGoodsGround): four minus the truncated stock scaled by -9, capped at 9.
 * @param {number} amount stock amount
 * @returns {number} level 0 to 9
 */
export function goodsShadeLevel(amount) {
  return Math.min(MAX_SHADE_LEVEL, 4 - Math.trunc(amount * GOODS_SCALE * GOODS_LEVEL_SCALE));
}

/**
 * Shade level a building shows under a goods overlay (OverlayDrawGoodsGround): bazaars count the house resource,
 * granaries the resource, houses four times their stock of the house resource, and other non-house buildings
 * show level 0. Storage yards count their stored loads of the resource, and a storage room those of its yard
 * (StorageyardResourceAmount over BuildingFollowLink).
 * @param {Object} state city state with buildings
 * @param {number} buildingId id of the building
 * @param {Object} building building record
 * @param {number} resource goods resource
 * @param {number} houseResource house inventory index
 * @returns {number} shade level 0 to 9
 */
export function goodsBuildingLevel(state, buildingId, building, resource, houseResource) {
  const type = building.buildingType;
  if (GoodsBuilding.bazaars.includes(type)) return goodsShadeLevel(building.resourceStock?.[houseResource] ?? 0);
  if (GoodsBuilding.granaries.includes(type)) return goodsShadeLevel(building.resourceStock?.[resource] ?? 0);
  if (GoodsBuilding.storageYards.includes(type)) return goodsShadeLevel(storageyardResourceAmount(state, buildingId, resource));
  if (type === GoodsBuilding.storageRoom) {
    return goodsShadeLevel(storageyardResourceAmount(state, followLink(state.buildings, buildingId), resource));
  }
  if (building.houseSize === 0) return 0;
  return goodsShadeLevel((building.houseInventory?.[houseResource] ?? 0) * HOUSE_GOODS_FACTOR);
}

/**
 * Ground picture of a tile under a goods overlay: building tiles show their stock shade.
 * @param {Object} renderer city renderer
 * @param {Object} state city state with buildings
 * @param {number[]} pair resource and house resource of the overlay
 * @param {number} terrain terrain flags of the tile
 * @param {number} buildingId building id of the tile, 0 without one
 * @param {Object | undefined} building building record of the tile, when it has one
 * @param {number} gridOffset grid index of the tile
 * @returns {OverlayTileImage} runtime image id, parts, or null
 */
function goodsTile(renderer, state, pair, terrain, buildingId, building, gridOffset) {
  // OverlayDrawGoodsGround: road and obstacle ground keeps the normal draw (nothing without the draw bit), canal and
  // wall tiles show the meadow, open ground its own picture at the tile origin, and building tiles their stock shade.
  if ((terrain & (OBSTACLE_MASK | TILE_FLAG.road | TILE_FLAG.accessRamp)) !== 0 && (terrain & TILE_FLAG.building) === 0) {
    return ((renderer.edges?.[gridOffset] ?? 0) & TOP_DRAW_BIT) !== 0 ? null : [];
  }
  if ((terrain & (TILE_FLAG.canal | TILE_FLAG.wall)) !== 0) {
    const meadow = renderer.groupRuntimeId?.(TileGroup.meadow) ?? null;
    return meadow === null ? null : meadow + ((renderer.random?.[gridOffset] ?? 0) & MEADOW_VARIANTS_MASK);
  }
  if ((terrain & TILE_FLAG.building) === 0) return [{ image: renderer.images?.[gridOffset] ?? 0, dx: 0, dy: 0 }];
  if (building === undefined) return null;
  return shadeImage(renderer, goodsBuildingLevel(state, buildingId, building, pair[0], pair[1]));
}

/**
 * Overlay tile image of one grid cell, or null to keep the normal tile (CityGround.c DrawOverlayTile). Desirability
 * and fertility shade the ground; goods overlays shade the buildings; every other overlay shows the building
 * tiles (not roads or canals) as the flat problem picture of their building kind (OverlayDrawBuildingProblems).
 * The parts and edges of a multi-tile building come from overlayEdges.js (buildingParts).
 * @param {{groupRuntimeId?: (group: number) => number | null, terrain?: number[], buildingIds?: number[],
 *   footprints?: number[]}} renderer city renderer (its grids and groupRuntimeId)
 * @param {{buildings?: Array<Object>, grids?: {fertility?: number[], desirability?: number[]}}} state city state
 * @param {number} overlayId OVERLAYS value of the active overlay
 * @param {number} gridOffset grid index of the tile
 * @returns {OverlayTileImage} runtime image id (or parts) to draw instead of the tile's own image, or null
 */
export function overlayTileImage(renderer, state, overlayId, gridOffset) {
  const image = overlayTileImageOf(renderer, state, overlayId, gridOffset);
  // A flat picture on the anchor tile of a multi-tile building is drawn at the tile origin, without the footprint shift.
  if (typeof image === "number" && ((renderer.footprints?.[gridOffset] ?? 0) & FOOTPRINT_MASK) !== 0) return [{ image, dx: 0, dy: 0 }];
  return image;
}

/**
 * Tells whether the overlay draws every tile, also those without the draw bit (CityDrawOverlayGround calls the
 * desirability, fertility and goods draws for each tile that holds no royal tomb; the other overlays only for tiles
 * with the draw bit).
 * @param {number} overlayId OVERLAYS value of the active overlay
 * @returns {boolean} true when tiles without the draw bit go through the overlay too
 */
export function overlayDrawsAllTiles(overlayId) {
  return overlayId === OVERLAYS.Desirability || overlayId === OVERLAYS.Fertility || GOODS_RESOURCES.has(overlayId);
}

/**
 * Overlay picture of one grid cell before the footprint rule of overlayTileImage.
 * @param {Object} renderer city renderer (grids and groupRuntimeId)
 * @param {Object} state city state
 * @param {number} overlayId OVERLAYS value of the active overlay
 * @param {number} gridOffset grid index of the tile
 * @returns {OverlayTileImage} runtime image id, parts, or null
 */
function overlayTileImageOf(renderer, state, overlayId, gridOffset) {
  if (overlayId === OVERLAYS.None) return null;
  if (overlayId === OVERLAYS.Water) return waterTileImage(renderer, state, gridOffset);
  const terrain = renderer.terrain?.[gridOffset] ?? 0;
  const buildingId = renderer.buildingIds?.[gridOffset] ?? 0;
  const building = buildingId > 0 ? state?.buildings?.[buildingId] : undefined;
  if (building !== undefined && SPECIAL_BUILDINGS.has(building.buildingType)) return ((renderer.edges?.[gridOffset] ?? 0) & TOP_DRAW_BIT) !== 0 ? null : [];
  if (overlayId === OVERLAYS.HideCliffs) return irrigationGroundImage(renderer, terrain, gridOffset);
  const pair = GOODS_RESOURCES.get(overlayId);
  if (pair) return goodsTile(renderer, state, pair, terrain, buildingId, building, gridOffset);
  if (overlayId === OVERLAYS.Fertility) {
    // OverlayDrawFertility: a fertile tile takes its shade; a tile without fertility keeps its own picture at the
    // tile origin, except road and obstacle ground, which keeps the normal footprint draw (or nothing without the draw bit).
    const value = state?.grids?.fertility?.[gridOffset] ?? 0;
    if (value !== 0) return shadeImage(renderer, fertilityHeight(value));
    if ((terrain & (OBSTACLE_MASK | TILE_FLAG.road | TILE_FLAG.accessRamp)) !== 0 && (terrain & TILE_FLAG.building) === 0) {
      return ((renderer.edges?.[gridOffset] ?? 0) & TOP_DRAW_BIT) !== 0 ? null : [];
    }
    return [{ image: renderer.images?.[gridOffset] ?? 0, dx: 0, dy: 0 }];
  }
  if (overlayId === OVERLAYS.Desirability) {
    const value = (state?.desirabilityGrid ?? renderer.desirability)?.[gridOffset];
    if (value === undefined) return null;
    // OverlayDrawDesirability: open ground and building tiles take the desirability tile, a wall the meadow; roads
    // and the other obstacles keep their own picture.
    const flagged = ((renderer.edges?.[gridOffset] ?? 0) & TOP_DRAW_BIT) !== 0;
    if ((terrain & (OBSTACLE_MASK | TILE_FLAG.road | TILE_FLAG.canal | TILE_FLAG.accessRamp)) !== 0 && (terrain & TILE_FLAG.building) === 0) {
      return flagged ? null : [];
    }
    if ((terrain & TILE_FLAG.wall) !== 0) {
      const meadow = renderer.groupRuntimeId?.(TileGroup.meadow) ?? null;
      return meadow === null ? null : meadow + ((renderer.random?.[gridOffset] ?? 0) & MEADOW_VARIANTS_MASK);
    }
    if ((terrain & (TILE_FLAG.building | TILE_FLAG.garden)) === 0 && value === 0) {
      return flagged ? null : [{ image: renderer.images?.[gridOffset] ?? 0, dx: 0, dy: 0 }];
    }
    const group = building !== undefined && building.houseSize !== 0 ? TileGroup.desirabilityHouse : TileGroup.desirability;
    const level = value > DESIRABILITY_FLOOR - 1 ? (value < DESIRABILITY_LEVEL_TOP ? Math.trunc(value / 10) + DESIRABILITY_SHIFT : MAX_SHADE_LEVEL) : 0;
    const base = renderer.groupRuntimeId?.(group) ?? null;
    return base === null ? null : base + level;
  }
  if ((terrain & TILE_FLAG.building) === 0 || (terrain & (TILE_FLAG.road | TILE_FLAG.canal)) !== 0) return null;
  // A building that the overlay shows keeps its own picture (OverlayDrawBuildingProblems: the first part is listed).
  const first = buildingId > 0 ? state?.buildings?.[followLink(state.buildings, buildingId)] : undefined;
  if (first !== undefined && overlayShowsBuilding(overlayId, first)) return null;
  return buildingProblemImage(renderer, building, gridOffset, state);
}

/**
 * Cliff overlay picture of a tile (OverlayDrawIrrigationGround): a cliff tile (rock with the monument rock bit) takes
 * the first water tile picture, on each tile of a 2x2 or 3x3 footprint; any other tile keeps its own picture.
 * @param {Object} renderer city renderer (groupRuntimeId, footprints)
 * @param {number} terrain terrain flags of the tile
 * @param {number} gridOffset grid index of the tile
 * @returns {OverlayTileImage} runtime image id, parts, or null to keep the normal tile
 */
function irrigationGroundImage(renderer, terrain, gridOffset) {
  const cliff = TILE_FLAG.rock | TILE_FLAG.monumentRock;
  if ((terrain & cliff) !== cliff) return null;
  const image = renderer.groupRuntimeId?.(TileGroup.waterTile) ?? null;
  if (image === null) return null;
  const footprint = (renderer.footprints?.[gridOffset] ?? 0) & FOOTPRINT_MASK;
  if (footprint !== 1 && footprint !== 2) return image;
  return buildingParts(footprint).map((part) => ({ image, dx: part.dx, dy: part.dy }));
}

/**
 * Flat problem picture of a building tile (OverlayDrawBuildingProblems, variant 0). A tile of a building with a
 * footprint code draws every part of the building's outline from its tile origin; a storage yard shifts its parts
 * by the view orientation and its rooms draw nothing.
 * @param {Object} renderer city renderer (groupRuntimeId, footprints, terrain, orientation)
 * @param {Object | undefined} building building of the tile
 * @param {number} gridOffset grid index of the tile
 * @param {Object} [state] city state (gridStart, for the edges of a temple complex)
 * @returns {OverlayTileImage} runtime image id, parts, or null to keep the normal tile
 */
function buildingProblemImage(renderer, building, gridOffset, state) {
  if (building === undefined) return null;
  const footprint = (renderer.footprints?.[gridOffset] ?? 0) & FOOTPRINT_MASK;
  // The festival square, and a booth, bandstand or pavilion on garden or road ground, keep their own picture.
  if (building.buildingType === OverlayBuildingType.FestivalSquare) return null;
  const venue = building.buildingType === OverlayBuildingType.Booth || building.buildingType === OverlayBuildingType.Bandstand
    || building.buildingType === OverlayBuildingType.Pavilion;
  if (venue && ((renderer.terrain?.[gridOffset] ?? 0) & (TILE_FLAG.garden | TILE_FLAG.road)) !== 0) return null;
  const base = renderer.groupRuntimeId?.(TileGroup.problem) ?? null;
  if (base === null) return null;
  const houseShift = building.houseSize !== 0 ? HOUSE_PROBLEM_OFFSET : 0;
  if (building.buildingType === OverlayBuildingType.StorageYard) {
    const shift = STORAGE_YARD_SHIFT[renderer.viewTurn ?? 0] ?? { dx: 0, dy: 0 };
    return buildingParts(2).map((part) => ({ image: base + part.kind + houseShift, dx: part.dx + shift.dx, dy: part.dy + shift.dy }));
  }
  if (building.buildingType === OverlayBuildingType.StorageRoom) return [];
  if (building.buildingType >= OverlayBuildingType.TempleFirst && building.buildingType <= OverlayBuildingType.TempleLast) {
    return building.prevPartBuildingId === 0 ? templeComplexEdges(renderer, building, gridOffset, state, base) : [];
  }
  if (footprint !== 0) {
    if (footprint > MAX_FOOTPRINT) return [];
    return buildingParts(footprint).map((part) => ({ image: base + part.kind + houseShift, dx: part.dx, dy: part.dy }));
  }
  return base + houseShift;
}

/** Origin of a temple complex from the building tile by its facing top, right, bottom, left (overlayPartOffsets). */
const COMPLEX_PART_OFFSETS = Object.freeze([{ x: 0, y: -2 }, { x: 4, y: 2 }, { x: 2, y: 4 }, { x: -2, y: 0 }]);
/** Tile rows and columns of the edge grid of a temple complex, and the map tiles between two edge pictures, by facing. */
const COMPLEX_EDGE_GRIDS = Object.freeze([
  { rows: 13, columns: 7, step: 1 }, { rows: 7, columns: 13, step: 5 }, { rows: 13, columns: 7, step: 5 }, { rows: 7, columns: 13, step: 1 },
]);

/**
 * Edge kind of one tile of the temple complex outline (ComplexEdgeKind) by the view orientation.
 * @param {number} orientation view orientation 0 to 3 (top, right, bottom, left)
 * @param {number} row row of the edge grid
 * @param {number} column column of the edge grid
 * @param {number} rows rows of the edge grid
 * @param {number} columns columns of the edge grid
 * @returns {number} edge picture kind 0 to 3
 */
function complexEdgeKind(orientation, row, column, rows, columns) {
  if (orientation === 0) {
    if (row === 0) return column === 0 ? 0 : 1;
    return row > 0 && column === 0 ? 2 : 3;
  }
  if (orientation === 1) {
    if (row === rows - 1) {
      if (column === 0) return 0;
      if (column > 0) return 2;
    }
    return row > 0 && column === 0 ? 1 : 3;
  }
  if (orientation === 2) {
    if (row === rows - 1) {
      if (column === columns - 1) return 0;
      if (column >= 0) return 1;
    }
    return column === columns - 1 ? 2 : 3;
  }
  if (row === 0) return column === columns - 1 ? 0 : 2;
  return row > 0 && column === columns - 1 ? 1 : 3;
}

/**
 * Edge pictures of a temple complex (DrawComplexEdges): the outline of the whole complex, drawn from its first part
 * by the pixel offsets from the tile that is being drawn.
 * @param {Object} renderer city renderer (orientation)
 * @param {Object} building first part of the complex (x, y, templeComplexOrientation)
 * @param {number} gridOffset grid index of the tile that draws
 * @param {Object | undefined} state city state (gridStart)
 * @param {number} base runtime image id of the problem picture group
 * @returns {Array<{image: number, dx: number, dy: number}>} the edge parts, empty when the facing is not known
 */
function templeComplexEdges(renderer, building, gridOffset, state, base) {
  const facing = (building.templeComplexOrientation ?? 0) >> 1;
  const grid = COMPLEX_EDGE_GRIDS[facing];
  if (grid === undefined || (building.templeComplexOrientation & 1) !== 0) return [];
  const view = renderer.viewTurn ?? 0;
  const here = gridXY(gridOffset);
  const hereTurned = rotateTile(here.x, here.y, view);
  const baseX = building.x + COMPLEX_PART_OFFSETS[facing].x;
  const baseY = building.y + COMPLEX_PART_OFFSETS[facing].y;
  const parts = [];
  for (let row = 0; row < grid.rows; row++) {
    for (let column = 0; column < grid.columns; column++) {
      const tile = gridTileOfMap(row * grid.step + baseX, column * grid.step + baseY, state?.gridStart ?? 0);
      const turned = rotateTile(tile.x, tile.y, view);
      const { dx, dy } = isoOffset(turned.a, turned.b, hereTurned.a, hereTurned.b);
      parts.push({ image: base + complexEdgeKind(view, row, column, grid.rows, grid.columns), dx, dy });
    }
  }
  return parts;
}

/**
 * Water overlay picture of a ground tile (OverlayDrawWaterGround): the ground tile by its groundwater and well
 * access, the water picture of a building the overlay does not show, the meadow of a wall, and the normal tile
 * (null) for obstacles.
 * @param {Object} renderer city renderer (terrain, random, groupRuntimeId)
 * @param {Object} state city state (buildings)
 * @param {number} gridOffset grid index of the tile
 * @returns {OverlayTileImage} runtime image id, parts, or null to keep the normal tile
 */
function waterTileImage(renderer, state, gridOffset) {
  const terrain = renderer.terrain?.[gridOffset] ?? 0;
  const buildingId = renderer.buildingIds?.[gridOffset] ?? 0;
  const building = buildingId > 0 ? state?.buildings?.[buildingId] : undefined;
  const shown = building !== undefined && overlayShowsBuilding(OVERLAYS.Water, building);
  if ((terrain & (OBSTACLE_MASK | TILE_FLAG.road | TILE_FLAG.canal | TILE_FLAG.accessRamp)) !== 0) {
    if ((terrain & TILE_FLAG.building) === 0 || shown) return null;
    return buildingProblemImage(renderer, building, gridOffset);
  }
  if ((terrain & TILE_FLAG.monumentFloor) !== 0) return waterBuildingImage(renderer, building, gridOffset, terrain, terrain);
  if ((terrain & TILE_FLAG.wall) !== 0) {
    const meadow = renderer.groupRuntimeId?.(TileGroup.meadow) ?? null;
    return meadow === null ? null : meadow + ((renderer.random?.[gridOffset] ?? 0) & MEADOW_VARIANTS_MASK);
  }
  if ((terrain & TILE_FLAG.building) !== 0) {
    if (shown) return null;
    return waterBuildingImage(renderer, building, gridOffset, terrain & WATER_BITS, terrain & WATER_BITS);
  }
  const base = renderer.groupRuntimeId?.(TileGroup.waterTile) ?? null;
  if (base === null) return null;
  if ((terrain & TILE_FLAG.wellAccess) !== 0) return base + 2;
  return (terrain & WATER_BITS) === TILE_FLAG.groundwater ? base + 1 : base;
}

/**
 * Water picture of a building tile (DrawWaterHouseTiles): a house with water service keeps its problem picture,
 * every other building tile shows the water tile (or house tile) by well access and groundwater.
 * @param {Object} renderer city renderer
 * @param {Object | undefined} building building of the tile
 * @param {number} gridOffset grid index of the tile
 * @param {number} highBits terrain bits tested for well access
 * @param {number} compareBits terrain bits compared with groundwater alone
 * @returns {OverlayTileImage} runtime image id, parts, or null
 */
function waterBuildingImage(renderer, building, gridOffset, highBits, compareBits) {
  const house = building !== undefined && building.houseSize !== 0;
  if (house && building.houseWaterService !== 0) return buildingProblemImage(renderer, building, gridOffset);
  const base = renderer.groupRuntimeId?.(house ? TileGroup.waterHouse : TileGroup.waterTile) ?? null;
  if (base === null) return null;
  let image = base;
  if ((highBits & TILE_FLAG.wellAccess) !== 0) image = base + 2;
  else if (compareBits === TILE_FLAG.groundwater) image = base + 1;
  const footprint = (renderer.footprints?.[gridOffset] ?? 0) & FOOTPRINT_MASK;
  if (footprint === 0 || footprint > MAX_FOOTPRINT) return image;
  return buildingParts(footprint).map((part) => ({ image, dx: part.dx, dy: part.dy }));
}

/**
 * Draws one column above the tile centre `(x, y)` with the native column pictures (OverlayColumnDraw): a cap on
 * the building, a base picture at the top of the stack and one middle picture per level below it. The picture
 * set is the style's offset from `columnBase`.
 * @param {{drawRuntimeImage: (imageId: number, x: number, y: number) => void, imageHeight: (imageId: number) => number}} renderer
 *   city renderer that draws a runtime image with its origin at (x, y)
 * @param {number} x tile centre x in backing-store pixels
 * @param {number} y tile centre y in backing-store pixels
 * @param {number} height column height
 * @param {number} style OverlayStyle value
 * @param {number} columnBase runtime image id of the first column picture (COLUMN_GROUP)
 * @returns {void}
 */
export function drawColumn(renderer, x, y, height, style, columnBase) {
  const level = Math.min(height, COLUMN_MAX_HEIGHT);
  const image = columnBase + columnSpriteOffset(level, style);
  renderer.drawRuntimeImage(image + CAP_OFFSET, x + 9, y - 8);
  if (level === 0) return;
  const topHeight = renderer.imageHeight(image);
  if (level === 1) {
    renderer.drawRuntimeImage(image, x + 5, y - topHeight + 5);
    return;
  }
  renderer.drawRuntimeImage(image, x + 5, y - level * COLUMN_STEP_PIXELS - topHeight + 15);
  for (let step = 0; step < level - 1; step++) {
    renderer.drawRuntimeImage(image + 1, x + 17, y - 5 - step * COLUMN_STEP_PIXELS);
  }
}

/**
 * Building whose column the native top pass draws on a tile (DrawBuildingTop): the tile carries the top-draw bit and
 * building terrain, and the building is in use and not shown by the overlay.
 * @param {{edges: ArrayLike<number>, terrain: ArrayLike<number>, buildingIds: ArrayLike<number>}} renderer city renderer grids
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} overlayId OVERLAYS value
 * @param {number} gridOffset grid index of the tile
 * @returns {Object | null} the building record, or null when the tile has no column
 */
function columnBuildingAt(renderer, state, overlayId, gridOffset) {
  if ((renderer.edges[gridOffset] & TOP_DRAW_BIT) === 0 || (renderer.terrain[gridOffset] & TILE_FLAG.building) === 0) return null;
  const building = state?.buildings?.[renderer.buildingIds[gridOffset]];
  if (building === undefined || building.state !== BUILDING_IN_USE || overlayShowsBuilding(overlayId, building)) return null;
  return building;
}

/** Image groups of the house disease markers (spriteTags 366 sickness and 742 frogs, WindowsMissionRuntime.c). */
export const HOUSE_MARKER_GROUP = Object.freeze({ sick: 366, frog: 742 });
/** House disease states of the house record (houseDiseaseState): 1 sick, 2 frogs (HouseStatusOverlayDraw). */
const HOUSE_STATE_SICK = 1;
const HOUSE_STATE_FROG = 2;
/** Per-tile step of a house marker: the viewport tileHalfWidth (29), not the 30-pixel diamond step. */
const HOUSE_MARKER_TILE_STEP = 29;
/** Horizontal inset of a house marker from the footprint origin (HouseStatusOverlayDraw, 18 pixels). */
const HOUSE_MARKER_INSET = 18;

/**
 * Draws the sickness or frog marker over a house of the infected housing overlay (native HouseStatusOverlayDraw).
 * A house with disease state 1 gets the sickness picture and state 2 the frog picture, placed at the origin of its
 * footprint shifted by the footprint width less one tile, so a multi-tile house keeps the marker at its right edge.
 * @param {Object} renderer city renderer (groupRuntimeId, drawRuntimeImage)
 * @param {{houseSize: number, size: number, houseDiseaseState: number}} house building record of the tile
 * @param {number} x diamond top-left x of the tile, in backing-store pixels
 * @param {number} y diamond top-left y of the tile, in backing-store pixels
 * @returns {void}
 */
export function drawHouseStatusMarker(renderer, house, x, y) {
  if (house.houseSize === 0) return;
  let group = null;
  if (house.houseDiseaseState === HOUSE_STATE_SICK) group = HOUSE_MARKER_GROUP.sick;
  else if (house.houseDiseaseState === HOUSE_STATE_FROG) group = HOUSE_MARKER_GROUP.frog;
  if (group === null) return;
  const image = renderer.groupRuntimeId(group);
  if (image === null || image === undefined) return;
  renderer.drawRuntimeImage(image, (house.size - 1) * HOUSE_MARKER_TILE_STEP + HOUSE_MARKER_INSET + x, y);
}

/**
 * Draws the column of one tile of the active column overlay, for the renderer's row-by-row top pass.
 * @param {Object} renderer city renderer (grids, tileCentre, groupRuntimeId, drawRuntimeImage, imageHeight)
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} overlayId OVERLAYS value
 * @param {Object} context lookups passed to the column rules (see drawOverlay)
 * @param {number} gridOffset grid index of the tile
 * @returns {void}
 */
export function drawOverlayColumnAt(renderer, state, overlayId, context, gridOffset) {
  if (overlayId === OVERLAYS.None) return;
  if (overlayId === OVERLAYS.InfectedHousing) {
    const house = columnBuildingAt(renderer, state, overlayId, gridOffset);
    if (!house) return;
    const centre = renderer.tileCentre(gridOffset % GRID_COLUMNS, Math.trunc(gridOffset / GRID_COLUMNS));
    drawHouseStatusMarker(renderer, house, centre.sx - DIAMOND_LEFT, centre.sy - DIAMOND_TOP);
    return;
  }
  const columnBase = context.columnBase ?? renderer.groupRuntimeId(COLUMN_GROUP);
  if (columnBase === null || columnBase === undefined) return;
  const building = columnBuildingAt(renderer, state, overlayId, gridOffset);
  if (!building) return;
  const column = columnFor(overlayId, building, context);
  if (!column) return;
  const centre = renderer.tileCentre(gridOffset % GRID_COLUMNS, Math.trunc(gridOffset / GRID_COLUMNS));
  drawColumn(renderer, centre.sx - DIAMOND_LEFT, centre.sy - DIAMOND_TOP, column.height, column.style, columnBase);
}

/**
 * Draws the column overlay `overlayId` for every house and building of the city state. It matches the walker
 * pass hook of the city renderer: `renderer.walkerPass = (ctx, r) => drawOverlay(ctx, r, state, id, options)`.
 * Overlays without columns (the tile overlays) draw nothing here. The column pictures come from COLUMN_GROUP,
 * or from `context.columnBase` when the caller has already resolved it.
 * @param {CanvasRenderingContext2D} ctx canvas context of the city renderer (unused: the renderer draws the sprites)
 * @param {{tileCentre: (x: number, y: number) => {sx: number, sy: number}, groupRuntimeId: (group: number) => number | null,
 *   drawRuntimeImage: Function, imageHeight: Function}} renderer city renderer
 * @param {{buildings: Array<Object>}} state city state from createCityState
 * @param {number} overlayId OVERLAYS value
 * @param {Object} [context] lookups passed to the column rules (houseModels, canProduce, canImport) and columnBase
 * @returns {void}
 */
export function drawOverlay(ctx, renderer, state, overlayId, context = {}) {
  if (overlayId === OVERLAYS.None) return;
  const columnBase = context.columnBase ?? renderer.groupRuntimeId(COLUMN_GROUP);
  if ((columnBase === null || columnBase === undefined) && overlayId !== OVERLAYS.InfectedHousing) return;
  const draw = (building, gridOffset) => {
    const centre = renderer.tileCentre(gridOffset % GRID_COLUMNS, Math.trunc(gridOffset / GRID_COLUMNS));
    if (overlayId === OVERLAYS.InfectedHousing) {
      drawHouseStatusMarker(renderer, building, centre.sx - DIAMOND_LEFT, centre.sy - DIAMOND_TOP);
      return;
    }
    const column = columnFor(overlayId, building, context);
    if (!column) return;
    // The native column draw takes the top left corner of the tile's diamond.
    drawColumn(renderer, centre.sx - DIAMOND_LEFT, centre.sy - DIAMOND_TOP, column.height, column.style, columnBase);
  };
  if (renderer.edges && renderer.terrain && renderer.buildingIds) {
    // The native top pass draws the column on each building tile that carries the top-draw bit (DrawBuildingTop).
    for (let gridOffset = 0; gridOffset < renderer.edges.length; gridOffset++) {
      const building = columnBuildingAt(renderer, state, overlayId, gridOffset);
      if (building) draw(building, gridOffset);
    }
    return;
  }
  for (const building of state?.buildings ?? []) {
    if (building.state === BUILDING_IN_USE) draw(building, building.gridOffset);
  }
}
