/**
 * City overlays (OverlayIds.h, OverlayMetrics.c, OverlayColumns.c, OverlayColumnDraw.c, OverlayTop.c). An overlay
 * shows one value of every building as a column of height 0 to 10 above it. The metric functions give the
 * height of a value, the column rules pick the value each overlay shows, and drawOverlay draws the columns in the
 * renderer's walker pass.
 *
 * Not ported yet: the tile overlays (OverlayTiles.c: water, irrigation, fertility, desirability and goods ground
 * images) and the column sprites (the canvas draws bars instead of the game's pictures). Building fields that the
 * city state does not decode yet (fire and damage risk, entertainment and education, god count, the access flags
 * other than physician and mortuary) make their column rule return null, so the overlay shows no column for them.
 */
import { scaleValueToPercent } from "../sim/percentage.js";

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
  Zoo: 226, TempleFirst: 65, TempleLast: 69,
});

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

/** Canvas fill of each style's column pieces. */
const STYLE_FILL = Object.freeze({
  [OverlayStyle.Service]: "rgb(96 150 220)",
  [OverlayStyle.Risk]: "rgb(214 92 60)",
  [OverlayStyle.Water]: "rgb(60 170 200)",
});
/** Canvas size of a column piece in pixels. */
const PIECE_WIDTH = 8;
const PIECE_HEIGHT = 8;

/**
 * Draws one column above the tile centre `(x, y)` with canvas rectangles (the native draws the game's pictures).
 * @param {CanvasRenderingContext2D} ctx canvas context
 * @param {number} x tile centre x in pixels
 * @param {number} y tile centre y in pixels
 * @param {number} height column height
 * @param {number} style OverlayStyle value
 * @returns {void}
 */
export function drawColumn(ctx, x, y, height, style) {
  ctx.fillStyle = STYLE_FILL[style] ?? STYLE_FILL[OverlayStyle.Service];
  for (const piece of columnPieces(height)) {
    ctx.fillRect(Math.round(x + piece.dx), Math.round(y + piece.dy), PIECE_WIDTH, PIECE_HEIGHT);
  }
}

/**
 * Draws the column overlay `overlayId` for every house and building of the city state. It matches the walker
 * pass hook of the city renderer: `renderer.walkerPass = (ctx, r) => drawOverlay(ctx, r, state, id, options)`.
 * Overlays without columns (the tile overlays) draw nothing here.
 * @param {CanvasRenderingContext2D} ctx canvas context of the city renderer
 * @param {{tileCentre: (x: number, y: number) => {sx: number, sy: number}}} renderer city renderer
 * @param {{buildings: Array<Object>}} state city state from createCityState
 * @param {number} overlayId OVERLAYS value
 * @param {Object} [context] lookups passed to the column rules (houseModels, canProduce, canImport)
 * @returns {void}
 */
export function drawOverlay(ctx, renderer, state, overlayId, context = {}) {
  if (overlayId === OVERLAYS.None) return;
  for (const building of state?.buildings ?? []) {
    if (building.state !== BUILDING_IN_USE) continue;
    const column = columnFor(overlayId, building, context);
    if (!column) continue;
    const centre = renderer.tileCentre(building.gridOffset % GRID_COLUMNS, Math.trunc(building.gridOffset / GRID_COLUMNS));
    drawColumn(ctx, centre.sx, centre.sy, column.height, column.style);
  }
}
