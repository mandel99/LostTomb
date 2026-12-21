/**
 * Overlay pictures of the minimap buildings (native MinimapDrawBuilding in game/rendering/MinimapBuilding.c and the metric
 * providers bound in MinimapMetricBindings.c). Under an overlay the minimap picks the picture level from a per-overlay
 * building metric, clamps it to ten and takes the overlay picture group at level times five.
 *
 * Ported metrics: fire risk, damage risk, crime, labor, native, disease, malaria and water crossings. Not ported (MinimapMetricBindings.c; the
 * city inputs they read are not kept in the web state: the per-type active building counts, the service enabled flags, the
 * food supply and the tile metrics): religion, entertainment, the service coverages, tax income, food stock,
 * fertility, desirability, the goods overlays, problems and city defenses; and the damaged-terrain metric of damage tiles
 * that hold a road, canal or wall. The caller draws the ordinary building picture for those.
 */
import { BuildingType } from "../sim/buildMenu.js";
import { OVERLAYS, crimeHeight, diseaseHeight, laborHeight, malariaHeight } from "./overlays.js";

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
 * @param {{edge: number, orientation: number, terrain: number}} tile edge byte, city orientation and terrain flags of the tile
 * @returns {number | null} the unclamped level, or null when the overlay metric is not ported
 */
export function minimapOverlayLevel(overlay, record, tile) {
  switch (overlay) {
    case OVERLAYS.Fire:
      if (record.buildingType === BuildingType.Firehouse || record.buildingType === BuildingType.BurningRuin || !farmFaceIsVisible(record, tile.edge, tile.orientation)) return 0;
      return Math.trunc(record.fireRisk / RISK_PER_LEVEL);
    case OVERLAYS.Damage:
      if ((tile.terrain & ROAD_CANAL_WALL) !== 0) return null;
      if (record.buildingType === BuildingType.ArchitectPost || !farmFaceIsVisible(record, tile.edge, tile.orientation)) return 0;
      return Math.trunc(record.damageRisk / RISK_PER_LEVEL);
    case OVERLAYS.Crime: return crimeHeight(record);
    case OVERLAYS.Labor: return laborHeight(record);
    case OVERLAYS.Native: return 1;
    case OVERLAYS.Disease: return diseaseHeight(record);
    case OVERLAYS.Malaria: return malariaHeight(record);
    case OVERLAYS.WaterCrossings: return 0;
    default: return null;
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
