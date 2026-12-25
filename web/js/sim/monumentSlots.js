/**
 * Monument slots of the player (native MonumentRebuildPlayerSlots and MonumentDefinitionForBuilding): after each
 * construction commit, a load and an undo, the three goal slots of the city record are cleared and refilled with the
 * monuments that stand on the map, in record order. A monument fills the first slot whose goal is its definition and
 * that is still empty. The build menu, the monument deliveries and the mission end read these slots.
 * Original owner: game/monuments/ScenarioSlots.c, with the definition table of game/monuments/Definitions.c
 * (monumentMenu.js).
 */

import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { monumentDefinitionCount, monumentDefinitionOf } from "./monumentMenu.js";
import { mausoleumSizeOfGoals } from "./mausoleumProgress.js";
import { pyramidStyleOfGoals } from "./pyramidPlacement.js";

/** Monument kinds (MonumentKindPyramid, MonumentKindMonument). */
const KIND_PYRAMID = 1;
const KIND_MONUMENT = 2;
/** Monument subkinds (game/monuments/Definitions.h). */
const Subkind = Object.freeze({
  sphinx: 1, obelisk: 2, sunTemple: 3, mausoleum: 4, lighthouse: 5, library: 6, caesareum: 7,
  smallTomb: 10, mediumTomb: 11, largeTomb: 12, grandTomb: 13, abuSimbel: 14,
});
/** Parts of a pyramid and of a mastaba by size variant (native pyramidPartCounts and mastabaPartCounts). */
const PYRAMID_PARTS = Object.freeze([16, 36, 64, 100, 144]);
const MASTABA_PARTS = Object.freeze([10, 21, 36]);
/** Pyramid style of the mastaba (PyramidStyleMastaba). */
const MASTABA_STYLE = 5;
/** Record ids each monument kind spans after its root (the native id skips of the rebuild loop). */
const RECORD_SKIPS = new Map([
  [BuildingType.SunTemple, 99], [BuildingType.Mausoleum, 115], [BuildingType.AlexandriaLibrary, 24],
  [BuildingType.Caesareum, 8], [BuildingType.SmallRoyalTomb, 166], [BuildingType.AbuSimbel, 15],
  [BuildingType.MediumRoyalTomb, 157], [BuildingType.LargeRoyalTomb, 436], [BuildingType.GrandRoyalTomb, 512],
]);
/** Serial number of a record that does not count (native -1). */
const NO_SERIAL = -1;
/** Goal slots of the city record. */
const SLOTS = 3;

/**
 * First definition of a kind that matches (native FindOption). Mode 0 matches a pyramid by the style of the scenario
 * goals (ScenarioGetPyramidStyle, read from the goals at each call) and the record's size variant; the other modes match
 * the subkind, mode 3 alone, mode 1 with the given size and mode 2 with the scenario's mausoleum size.
 * @param {Object} state city state with goalDefinitionIds
 * @param {Object} building building record
 * @param {number} kind monument kind
 * @param {number} subkind monument subkind
 * @param {number} size wanted size (mode 1)
 * @param {number} mode match mode
 * @returns {number} the definition index, or -1
 */
function findOption(state, building, kind, subkind, size, mode) {
  for (let i = 0; i < monumentDefinitionCount(); i++) {
    const d = monumentDefinitionOf(i);
    if (d.kind !== kind) continue;
    if (mode === 0) {
      if (d.subkind === pyramidStyleOfGoals(state.goalDefinitionIds) && (d.size & 65535) === (building.pyramidSizeVariant ?? 0)) return i;
    } else if (d.subkind === subkind) {
      if (mode === 3) return i;
      const wanted = mode === 2 ? mausoleumSizeOfGoals(state.goalDefinitionIds) : size;
      if (d.size === wanted) return i;
    }
  }
  return -1;
}

/**
 * Monument definition of a building (native MonumentDefinitionForBuilding); a mausoleum without its own row falls back
 * to the small royal tomb.
 * @param {Object} state city state with buildings
 * @param {number} buildingId building id
 * @returns {number} the definition index, or -1 for other buildings
 */
export function monumentDefinitionForBuilding(state, buildingId) {
  const b = state.buildings[buildingId];
  switch (b.buildingType) {
    case BuildingType.Pyramid: return findOption(state, b, KIND_PYRAMID, 0, 0, 0);
    case BuildingType.SmallObelisk: return findOption(state, b, KIND_MONUMENT, Subkind.obelisk, 0, 1);
    case BuildingType.LargeObelisk: return findOption(state, b, KIND_MONUMENT, Subkind.obelisk, 1, 1);
    case BuildingType.Sphinx: return findOption(state, b, KIND_MONUMENT, Subkind.sphinx, 0, 3);
    case BuildingType.SunTemple: return findOption(state, b, KIND_MONUMENT, Subkind.sunTemple, 0, 3);
    case BuildingType.Mausoleum: {
      const result = findOption(state, b, KIND_MONUMENT, Subkind.mausoleum, 0, 2);
      if (result !== -1) return result;
      return findOption(state, b, KIND_MONUMENT, Subkind.smallTomb, 0, 3);
    }
    case BuildingType.AlexandriaLibrary: return findOption(state, b, KIND_MONUMENT, Subkind.library, 0, 3);
    case BuildingType.Caesareum: return findOption(state, b, KIND_MONUMENT, Subkind.caesareum, 0, 3);
    case BuildingType.Lighthouse: return findOption(state, b, KIND_MONUMENT, Subkind.lighthouse, 0, 3);
    case BuildingType.SmallRoyalTomb: return findOption(state, b, KIND_MONUMENT, Subkind.smallTomb, 0, 3);
    case BuildingType.AbuSimbel: return findOption(state, b, KIND_MONUMENT, Subkind.abuSimbel, 0, 3);
    case BuildingType.MediumRoyalTomb: return findOption(state, b, KIND_MONUMENT, Subkind.mediumTomb, 0, 3);
    case BuildingType.LargeRoyalTomb: return findOption(state, b, KIND_MONUMENT, Subkind.largeTomb, 0, 3);
    case BuildingType.GrandRoyalTomb: return findOption(state, b, KIND_MONUMENT, Subkind.grandTomb, 0, 3);
    default: return -1;
  }
}

/**
 * Rebuilds the monument slots of the city record (native MonumentRebuildPlayerSlots): the slots are cleared, then
 * every created or used monument root (pyramid, obelisks, lighthouse, the first sphinx part, and the multi-record
 * monuments, whose parts are skipped) fills the first empty slot whose goal is its definition.
 * @param {Object} state city state with buildings, highestBuildingId, city, goalDefinitionIds and pyramidStyle
 * @returns {void}
 */
export function rebuildMonumentSlots(state) {
  const city = state.city;
  if (!city) return;
  city.monumentDefinitionIds ??= new Array(SLOTS).fill(0);
  city.monumentBuildingIds ??= new Array(SLOTS).fill(0);
  for (let slot = 0; slot < SLOTS; slot++) {
    city.monumentDefinitionIds[slot] = 0;
    city.monumentBuildingIds[slot] = 0;
  }
  const goals = state.goalDefinitionIds ?? [];
  const highest = state.highestBuildingId ?? 0;
  for (let id = 1; id <= highest; id++) {
    const original = id;
    const b = state.buildings[id];
    if (!b || (b.state !== BuildingState.InUse && b.state !== BuildingState.Created) || b.serialNumber === NO_SERIAL) continue;
    let result;
    switch (b.buildingType) {
      case BuildingType.Pyramid:
        result = monumentDefinitionForBuilding(state, id);
        id += ((state.pyramidStyle === MASTABA_STYLE ? MASTABA_PARTS : PYRAMID_PARTS)[b.pyramidSizeVariant ?? 0] ?? 0) - 1;
        break;
      case BuildingType.SmallObelisk:
      case BuildingType.LargeObelisk:
      case BuildingType.Lighthouse:
        result = monumentDefinitionForBuilding(state, id);
        break;
      case BuildingType.Sphinx:
        if ((b.prevPartBuildingId ?? 0) !== 0) continue;
        result = monumentDefinitionForBuilding(state, id);
        break;
      default:
        if (!RECORD_SKIPS.has(b.buildingType)) continue;
        result = monumentDefinitionForBuilding(state, id);
        id += RECORD_SKIPS.get(b.buildingType);
        break;
    }
    if (result <= 0) continue;
    for (let slot = 0; slot < SLOTS; slot++) {
      if ((goals[slot] ?? 0) === result && city.monumentBuildingIds[slot] === 0) {
        city.monumentDefinitionIds[slot] = result;
        city.monumentBuildingIds[slot] = original;
        break;
      }
    }
  }
}

/**
 * Puts a monument into the first free goal slot of its definition (native ConstructionMonumentRegister): only the first
 * part counts. The constructors keep the slot in every part, where the sun temple picture reads it.
 * @param {Object} state city state with goalDefinitionIds and the city records
 * @param {number} id building record id
 * @returns {number} the slot, or -1 when no slot takes the monument
 */
export function monumentRegister(state, id) {
  if ((state.buildings[id].prevPartBuildingId ?? 0) !== 0) return -1;
  const definition = monumentDefinitionForBuilding(state, id);
  if (definition < 0) return -1;
  // Native: the definition is read and written in player record 1, the building in the current player's record.
  const first = state.cities?.[1] ?? state.city;
  const current = state.cities?.[state.currentCity ?? 0] ?? state.city;
  if (!first || !current) return -1;
  first.monumentDefinitionIds ??= new Array(SLOTS).fill(0);
  current.monumentBuildingIds ??= new Array(SLOTS).fill(0);
  for (let slot = 0; slot < SLOTS; slot++) {
    if ((state.goalDefinitionIds?.[slot] ?? -1) !== definition || first.monumentDefinitionIds[slot] !== 0) continue;
    first.monumentDefinitionIds[slot] = definition;
    current.monumentBuildingIds[slot] = id;
    return slot;
  }
  return -1;
}
