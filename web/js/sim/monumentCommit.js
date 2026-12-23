/**
 * Commit rules of the monuments: whether an earlier monument of the same kind still refuses a new one, and the city
 * warnings of a refused site.
 * Original owner: game/building/ConstructionCommit.c (the monument cases), game/monuments/Placement.c (the HasIncomplete
 * queries), game/monuments/Stages.c (MonumentObjectHasIncomplete) and game/building/ConstructionSiteChecks.c
 * (SunTempleHasCompleted).
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { COMPLEX_ROWS } from "./monumentCompletion.js";

/** City warnings of the monument commit (game/ui/WarningIds.h). */
export const MonumentWarning = Object.freeze({
  clearedLand: 2, onlyOneOfType: 4, papyrusLibrary: 79, graniteSmallObelisk: 85, graniteLargeObelisk: 86, oneObelisk: 88,
  sandstoneSunTemple: 90, oneSunTemple: 91, sandstoneMausoleum: 190, freeOfObstructions: 213, causewayToWater: 214,
  oneLibrary: 243, oneLighthouse: 244, oneCaesareum: 245, overRocks: 249, overCliffs: 272, entranceOnClearLand: 273,
});

/** Building ids each query scans: the part count of the monument, not the whole table, as in the original. */
const SCANNED_IDS = Object.freeze({
  [BuildingType.AbuSimbel]: 16, [BuildingType.AlexandriaLibrary]: 25, [BuildingType.Caesareum]: 9,
  [BuildingType.Lighthouse]: 2, [BuildingType.SmallRoyalTomb]: 167, [BuildingType.MediumRoyalTomb]: 158,
  [BuildingType.LargeRoyalTomb]: 437, [BuildingType.GrandRoyalTomb]: 513,
});
/** Warning of the monuments that stand once; the tombs share the Caesareum text and Abu Simbel the lighthouse text. */
const EXISTING_WARNINGS = Object.freeze({
  [BuildingType.AbuSimbel]: MonumentWarning.oneLighthouse, [BuildingType.Lighthouse]: MonumentWarning.oneLighthouse,
  [BuildingType.AlexandriaLibrary]: MonumentWarning.oneLibrary, [BuildingType.Caesareum]: MonumentWarning.oneCaesareum,
  [BuildingType.SmallRoyalTomb]: MonumentWarning.oneCaesareum, [BuildingType.MediumRoyalTomb]: MonumentWarning.oneCaesareum,
  [BuildingType.LargeRoyalTomb]: MonumentWarning.oneCaesareum, [BuildingType.GrandRoyalTomb]: MonumentWarning.oneCaesareum,
});
/** Warning of the goods a type lacks at placement. */
const GOODS_WARNINGS = Object.freeze({
  [BuildingType.Library]: MonumentWarning.papyrusLibrary, [BuildingType.SmallObelisk]: MonumentWarning.graniteSmallObelisk,
  [BuildingType.LargeObelisk]: MonumentWarning.graniteLargeObelisk, [BuildingType.SunTemple]: MonumentWarning.sandstoneSunTemple,
  [BuildingType.Mausoleum]: MonumentWarning.sandstoneMausoleum,
});
/** Monuments that stand in the cliffs, with their entrance on clear land. */
const CLIFF_TYPES = new Set([
  BuildingType.AbuSimbel, BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb,
  BuildingType.GrandRoyalTomb,
]);
/** Record ids of the building table, and the ids a found sun temple skips. */
const BUILDING_LIMIT = 4000;
const SUN_TEMPLE_SKIP = 99;
/** Percentage of a finished monument. */
const COMPLETE_PERCENT = 100;
/** Failure value of the pyramid preview that names the causeway (native failureReason 2). */
const CAUSEWAY_FAILURE = 2;

/**
 * Tells whether a sun temple of the city is finished (native SunTempleHasCompleted); a finished one refuses the next.
 * @param {Object} state city state with buildings
 * @returns {boolean} true when one is finished
 */
export function sunTempleHasCompleted(state) {
  const limit = Math.min(BUILDING_LIMIT, state.buildings.length);
  for (let id = 1; id < limit; id++) {
    const building = state.buildings[id];
    if (building?.state !== BuildingState.InUse || building.buildingType !== BuildingType.SunTemple) continue;
    if (COMPLEX_ROWS[BuildingType.SunTemple].progress(state.buildings, id, state) === COMPLETE_PERCENT) return true;
    id += SUN_TEMPLE_SKIP;
  }
  return false;
}

/**
 * City warning of an earlier monument that refuses a new one of the same type (native SunTempleHasCompleted and the
 * HasIncomplete queries, whose scan ends at the part count of the monument).
 * @param {Object} state city state with buildings
 * @param {number} type BuildingType value
 * @returns {number} the warning id, 0 when the monument may be placed
 */
export function existingMonumentWarning(state, type) {
  if (type === BuildingType.SunTemple) return sunTempleHasCompleted(state) ? MonumentWarning.oneSunTemple : 0;
  const scanned = SCANNED_IDS[type];
  if (scanned === undefined) return 0;
  for (let id = 1; id < scanned; id++) {
    const building = state.buildings[id];
    if (building?.state !== BuildingState.InUse || building.buildingType !== type) continue;
    return COMPLEX_ROWS[type].progress(state.buildings, id, state) < COMPLETE_PERCENT ? EXISTING_WARNINGS[type] : 0;
  }
  return 0;
}

/**
 * City warning of the goods a type lacks at placement.
 * @param {number} type BuildingType value
 * @returns {number} the warning id, 0 for a type that takes no goods
 */
export function missingGoodsWarning(type) {
  return GOODS_WARNINGS[type] ?? 0;
}

/**
 * City warnings of a monument site that is not allowed, in the order the original posts them.
 * @param {number} type BuildingType value
 * @param {number} [failure] failure flags of the pyramid preview
 * @returns {number[]} the warning ids
 */
export function refusedSiteWarnings(type, failure = 0) {
  if (type === BuildingType.Pyramid) {
    return [failure === CAUSEWAY_FAILURE ? MonumentWarning.causewayToWater : MonumentWarning.freeOfObstructions];
  }
  if (type === BuildingType.Lighthouse) return [MonumentWarning.overRocks, MonumentWarning.entranceOnClearLand];
  if (CLIFF_TYPES.has(type)) return [MonumentWarning.overCliffs, MonumentWarning.entranceOnClearLand];
  return [MonumentWarning.clearedLand];
}
