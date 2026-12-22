/**
 * Housing rectangle of the construction commit (native ConstructionBuildHousingRectangle): every free dry tile of the
 * dragged rectangle takes a crude hut plot, or in preview only a highlight flag; after a real commit the food supply,
 * unemployment, food level and migration warnings are posted, plots far from a road are reported, and the routing of
 * the rectangle is refreshed. The housing warnings (HousingWarningUnemployment and HousingWarningLaborNeed) are here
 * too.
 * Original owners: game/building/HousingConstruction.c, game/building/HousingWarnings.c (WarningInputs) and
 * game/building/ConstructionWarnings.c (WarningUnemployment, WarningLaborNeed), with the commit frame of
 * game/building/ConstructionCommit.c (the HouseCrudeHut case and the finish label).
 *
 * Coordinates are grid columns and rows (index = y * 228 + x), as the city screen gives them.
 */

import { BuildingType } from "./buildMenu.js";
import { postCityWarning } from "./cityWarnings.js";
import { warnFoodSupply } from "./constructionWarnings.js";
import { postMigrationMessage } from "./migrationWarnings.js";
import { PERCENTAGE_SCALE_OK } from "./percentage.js";
import { allocateBuildingRecord } from "./buildingAllocator.js";
import { captureUndoBuilding, finishConstruction } from "./undoArming.js";
import { buildingImage } from "./buildingImages.js";
import { placeSurfaceSquare } from "./surfaceImages.js";
import { areaExists } from "./constructionRequirements.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { TERRAIN_NOT_CLEAR_BITS, CREDIT_LIMIT } from "./construction.js";
import { areaHasEntryPoint } from "./entryPoints.js";
import { updateCitizenRect, updateNoncitizenRect } from "./routingGrids.js";
import { BuildingState, WalkerState } from "./cityState.js";

/** Map side of the grid (native 228). */
const MAP_SIDE = 228;
/** Terrain flags (game/map/TerrainFlags.h): floodplain, building and road. */
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_BUILDING = 8;
const TERRAIN_ROAD = 64;
/** Property flag of a previewed plot (native propertyFlags bit 16). */
const PREVIEW_PROPERTY_FLAG = 16;
/** Warning ids (game/ui/WarningIds.h). */
const WARNING_PLOTS_TOO_FAR_FROM_ROAD = 62;
const WARNING_TOO_FEW_JOBS = 92;
const WARNING_FOOD_LEVELS_LOW = 93;
/** Warning ids of the commit frame: out of credit, too close to enemy troops, protected breeding grounds. */
const WARNING_OUT_OF_CREDIT = 3;
const WARNING_TOO_CLOSE_ENEMY = 50;
const WARNING_BREEDING_GROUNDS = 61;
/** Walker types counted as enemies near a site: enemy archer to kingdom soldier, and the bedouin infantry. */
const FIRST_ENEMY_WALKER = 43;
const LAST_ENEMY_WALKER = 57;
const BEDOUIN_INFANTRY = 99;
/** Distance in tiles on each axis within which an enemy stops a construction (native 12). */
const ENEMY_SITE_DISTANCE = 12;
/** Population above which the housing warnings speak (native 299). */
const HOUSING_WARNING_POPULATION = 299;
/** Unemployment percentage above which the jobs warning speaks (native 10). */
const UNEMPLOYMENT_WARNING_PERCENT = 10;

/**
 * Whether the editor runs (native editor flag value 1).
 * @param {Object} state city state
 * @returns {boolean} true in the editor
 */
function editorActive(state) {
  return state.editorActive === 1 || state.editorActive === true;
}

/**
 * Warns that there are too few jobs (native WarningUnemployment through HousingWarningUnemployment): outside the
 * first campaign mission of the non-custom scenarios, with more than 299 people and over 10 percent unemployment.
 * @param {Object} state city state with city, scenarioMode and missionId
 * @returns {void}
 */
export function warnUnemployment(state) {
  if (editorActive(state)) return;
  const missionId = (state.hostSettings?.missionId ?? state.missionId ?? 0) & 255;
  if ((state.scenarioMode ?? 0) === 0 && missionId === 0) return;
  const city = state.city;
  if ((city?.population ?? 0) > HOUSING_WARNING_POPULATION && (city?.unemploymentRate ?? 0) > UNEMPLOYMENT_WARNING_PERCENT) {
    postCityWarning(state, WARNING_TOO_FEW_JOBS);
  }
}

/**
 * Warns that the food levels are low (native WarningLaborNeed through HousingWarningLaborNeed, whose inputs are the
 * stored food total and the monthly food need): with more than 299 people and at most half a month's food stored.
 * @param {Object} state city state with city
 * @returns {void}
 */
export function warnFoodLevels(state) {
  if (editorActive(state)) return;
  const city = state.city;
  const stored = (city?.foodStoredTotal ?? 0) | 0;
  const need = (city?.foodMonthlyNeed ?? 0) | 0;
  if ((city?.population ?? 0) > HOUSING_WARNING_POPULATION && stored <= Math.trunc(need / 2)) {
    postCityWarning(state, WARNING_FOOD_LEVELS_LOW);
  }
}

/**
 * Whether a tile may take a plot (native HousingCellAllowed): no floodplain flag, not a non-floodplain tile of the
 * flood lists, clear terrain and no walker on it.
 * @param {Object} grids city grids
 * @param {Object} state city state
 * @param {Set<number>} inactive grid offsets of the non-floodplain flood tiles
 * @param {number} index grid index
 * @returns {boolean} true when allowed
 */
function housingCellAllowed(grids, state, inactive, index) {
  const flags = grids.terrain[index] >>> 0;
  if ((flags & TERRAIN_FLOODPLAIN) !== 0) return false;
  if (inactive.has(index)) return false;
  if ((flags & ~TERRAIN_NOT_CLEAR_BITS) !== 0) return false;
  const walkers = grids.walkerIds ?? grids.loadWalkerIds ?? null;
  if (walkers !== null && walkers[index] !== 0) return false;
  return true;
}

/**
 * Whether a grid tile may take a housing plot in the drag preview (native HousingCellAllowed of the preview pass, over
 * the rectangle clipped to the map).
 * @param {Object} grids city grids
 * @param {Object} state city state with the flood lists
 * @param {number} x grid column
 * @param {number} y grid row
 * @returns {boolean} true when a plot may be laid
 */
export function housingPlotAllowed(grids, state, x, y) {
  const start = state?.gridStart ?? state?.mapOrigin ?? 0;
  const mx = x - (start % MAP_SIDE);
  const my = y - Math.floor(start / MAP_SIDE);
  if (mx < 0 || my < 0 || mx >= (state?.mapWidth ?? MAP_SIDE) || my >= (state?.mapHeight ?? MAP_SIDE)) return false;
  return housingCellAllowed(grids, state, inactiveFloodTiles(state ?? {}), y * MAP_SIDE + x);
}

/**
 * Releases the buildings the last commit marked for removal (native MapUndoReleaseReservations): every captured id that
 * is deleted by the player is in use again and loses its demolition mark, and the undo list is emptied.
 * @param {Object} state city state with buildings and undoTimer
 * @returns {void}
 */
export function releaseUndoReservations(state) {
  const undo = state.undoTimer;
  if (!undo) return;
  for (let i = 0; i < (undo.count | 0); i++) {
    const id = undo.ids[i];
    if (!id) continue;
    const b = state.buildings[id];
    if (!b) continue;
    if (b.state === BuildingState.DeletedByPlayer) b.state = BuildingState.InUse;
    b.demolitionMarked = 0;
  }
  undo.count = 0;
  undo.ids.fill(0);
  undo.snapshot.fill(null);
}

/**
 * Lays crude hut plots over a rectangle (native ConstructionBuildHousingRectangle). The rectangle is sorted and clipped
 * to the map; in preview each allowed tile only takes the preview property flag. A real commit allocates a crude hut on
 * each allowed tile (the record stays created until the building step takes it in use), stamps the vacant lot image,
 * captures it for undo and notes a plot with no road within two tiles; then the warnings run and the routing of the
 * rectangle is refreshed. A food supply fault ends the commit before the other warnings.
 * @param {Object} grids city grids (terrain, images, buildingIds, footprints, edges, walkerIds, propertyFlags)
 * @param {Object} state city state with gridStart, mapWidth, mapHeight, buildings, city and the flood lists
 * @param {Object | null} context image context (the vacant lot image)
 * @param {number} x1 first corner column
 * @param {number} y1 first corner row
 * @param {number} x2 second corner column
 * @param {number} y2 second corner row
 * @param {boolean} [preview] true to only mark the plots
 * @returns {{status: number, placed: number}} the percentage status and the placed count
 */
export function buildHousingRectangle(grids, state, context, x1, y1, x2, y2, preview = false) {
  const start = state.gridStart ?? state.mapOrigin ?? 0;
  const originX = start % MAP_SIDE;
  const originY = Math.floor(start / MAP_SIDE);
  let left = Math.min(x1, x2) - originX;
  let right = Math.max(x1, x2) - originX;
  let top = Math.min(y1, y2) - originY;
  let bottom = Math.max(y1, y2) - originY;
  if (left < 0) left = 0;
  if (right >= state.mapWidth) right = state.mapWidth - 1;
  if (top < 0) top = 0;
  if (bottom >= state.mapHeight) bottom = state.mapHeight - 1;
  let placed = 0;
  let failed = false;
  releaseUndoReservations(state);
  const inactive = inactiveFloodTiles(state);
  const image = buildingImage(context, BuildingType.HouseCrudeHut);
  for (let row = top; row <= bottom; row++) {
    for (let column = left; column <= right; column++) {
      const gx = column + originX;
      const gy = row + originY;
      const index = gy * MAP_SIDE + gx;
      if (!housingCellAllowed(grids, state, inactive, index)) continue;
      if (preview) {
        if (grids.propertyFlags) grids.propertyFlags[index] |= PREVIEW_PROPERTY_FLAG;
        placed++;
        continue;
      }
      const id = allocateBuildingRecord(state, state.currentCity, BuildingType.HouseCrudeHut, column, row, 0, 0, null, grids);
      captureUndoBuilding(state, id);
      if (id > 0) {
        placed++;
        placeSurfaceSquare(grids, gx, gy, 1, 1, image, TERRAIN_BUILDING, state.cityOrientation ?? 0, id);
        if (!areaExists(grids, gx, gy, 1, 2, TERRAIN_ROAD)) failed = true;
      }
    }
  }
  state.constructionPlacedCount = placed;
  if (preview) return { status: PERCENTAGE_SCALE_OK, placed };
  const status = warnFoodSupply(state, BuildingType.HouseCrudeHut);
  if (status !== PERCENTAGE_SCALE_OK) return { status, placed };
  warnUnemployment(state);
  warnFoodLevels(state);
  postMigrationMessage(state, BuildingType.HouseCrudeHut, state.editorActive ?? 0);
  if (failed) postCityWarning(state, WARNING_PLOTS_TOO_FAR_FROM_ROAD);
  const m1 = { x: x1 - originX, y: y1 - originY };
  const m2 = { x: x2 - originX, y: y2 - originY };
  updateCitizenRect(state, m1.x, m1.y, m2.x, m2.y, 1);
  updateNoncitizenRect(state, m1.x, m1.y, m2.x, m2.y);
  state.mapChanged = 1;
  return { status: PERCENTAGE_SCALE_OK, placed };
}

/**
 * Whether an enemy soldier is within 12 tiles on both axes of either corner of a site (native
 * WalkerEnemyNearBuildingSite): live walkers from the enemy archer to the kingdom soldier, and the bedouin infantry.
 * @param {Object} state city state with walkers
 * @param {number} firstX first corner column in map tiles
 * @param {number} firstY first corner row in map tiles
 * @param {number} secondX second corner column in map tiles
 * @param {number} secondY second corner row in map tiles
 * @returns {boolean} true when an enemy is near
 */
export function enemyNearBuildingSite(state, firstX, firstY, secondX, secondY) {
  const walkers = state.walkers ?? [];
  for (let id = 1; id < walkers.length; id++) {
    const w = walkers[id];
    if (!w || w.state !== WalkerState.Alive) continue;
    if (!((w.type >= FIRST_ENEMY_WALKER && w.type <= LAST_ENEMY_WALKER) || w.type === BEDOUIN_INFANTRY)) continue;
    if (Math.abs(w.x - firstX) <= ENEMY_SITE_DISTANCE && Math.abs(w.y - firstY) <= ENEMY_SITE_DISTANCE) return true;
    if (Math.abs(w.x - secondX) <= ENEMY_SITE_DISTANCE && Math.abs(w.y - secondY) <= ENEMY_SITE_DISTANCE) return true;
  }
  return false;
}

/**
 * Commits a dragged housing rectangle (native ConstructionCommit for HouseCrudeHut): the posted-warning flag is
 * cleared, a treasury at or below -5000 refuses with the out-of-credit warning, an enemy near either corner refuses,
 * a scenario entry point inside the rectangle refuses with the breeding grounds warning; else the plots are laid and,
 * at the finish label, the cost is the placed count times the hut cost, charged to the treasury, and the undo starts.
 * @param {Object} grids city grids
 * @param {Object} state city state
 * @param {Object | null} context image context
 * @param {number} x1 first corner column (grid)
 * @param {number} y1 first corner row (grid)
 * @param {number} x2 second corner column (grid)
 * @param {number} y2 second corner row (grid)
 * @param {Object} models building models with the hut cost
 * @returns {{status: number, placed: number, cost: number}} the commit result
 */
export function commitHousing(grids, state, context, x1, y1, x2, y2, models) {
  state.warningRedraw = 0;
  const start = state.gridStart ?? state.mapOrigin ?? 0;
  const ox = start % MAP_SIDE;
  const oy = Math.floor(start / MAP_SIDE);
  if ((state.city?.treasury ?? 0) <= CREDIT_LIMIT) {
    postCityWarning(state, WARNING_OUT_OF_CREDIT);
    return { status: PERCENTAGE_SCALE_OK, placed: 0, cost: 0 };
  }
  if (enemyNearBuildingSite(state, x1 - ox, y1 - oy, x2 - ox, y2 - oy)) {
    postCityWarning(state, WARNING_TOO_CLOSE_ENEMY);
    return { status: PERCENTAGE_SCALE_OK, placed: 0, cost: 0 };
  }
  if (areaHasEntryPoint(state.scenarioEntries, x1 - ox, y1 - oy, x2 - ox, y2 - oy)) {
    postCityWarning(state, WARNING_BREEDING_GROUNDS);
    return { status: PERCENTAGE_SCALE_OK, placed: 0, cost: 0 };
  }
  const result = buildHousingRectangle(grids, state, context, x1, y1, x2, y2, false);
  if (result.status !== PERCENTAGE_SCALE_OK) return { ...result, cost: 0 };
  const cost = result.placed * (models?.[BuildingType.HouseCrudeHut]?.cost ?? 0);
  state.city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
  finishConstruction(state, cost);
  return { ...result, cost };
}
