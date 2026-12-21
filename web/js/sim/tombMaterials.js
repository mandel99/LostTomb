/**
 * Tomb material requests (DayStepTombMaterials, native GameTickUpdateTombMaterialRequests in
 * game/building/TypeQueries.c, called from game/platform/WindowsSimulation.c). The four flags are the requests of the
 * small, medium, large and grand royal tombs; the runtime keeps them outside the save file.
 * The native pass marks a tomb when its flag is set or a laborer on a storage, haul or tomb action refers to it. The
 * second array the native code tests is never set, so every marked flag is cleared.
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { LaborerAction } from "./laborerWalkers.js";

/** Resource the tomb laborers haul: the native tomb goods carrier index, which is the Lamps resource (34). Each load adds
 * 400 work points to the tomb stock (native LoadAmount); no stone is withdrawn when a royal tomb is placed. */
export const TOMB_GOODS_RESOURCE = ResourceId.Lamps;
/** Walker type of the labourers (WalkerTypeIds Laborer). */
const LABORER_WALKER_TYPE = 85;
/** Royal tomb building types, in the order of the request flags. */
export const TOMB_REQUEST_TYPES = Object.freeze([
  BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb,
]);
/** Laborer actions that mark a tomb: going to storage, at storage and hauling to a tomb. */
const TOMB_MARKING_ACTIONS = Object.freeze([
  LaborerAction.goingToStorage, LaborerAction.atStorage, LaborerAction.haulingToTomb,
]);

/**
 * Runs the tomb material pass of one day (DayStepTombMaterials).
 * @param {Object} state city state with buildings, walkers and the optional tombMaterialRequests (four flags)
 * @returns {number[]} the request flags after the pass
 */
export function updateTombMaterialRequests(state) {
  if (!Array.isArray(state.tombMaterialRequests)) state.tombMaterialRequests = [0, 0, 0, 0];
  const requests = state.tombMaterialRequests;
  const marked = [0, 1, 2, 3].map((i) => (requests[i] !== 0 ? 1 : 0));
  for (const walker of state.walkers ?? []) {
    if (!walker || walker.type !== LABORER_WALKER_TYPE || !TOMB_MARKING_ACTIONS.includes(walker.actionState)) continue;
    for (const reference of [walker.targetBuildingId ?? 0, walker.entertainmentBuildingId ?? 0]) {
      const type = state.buildings?.[reference]?.buildingType ?? 0;
      TOMB_REQUEST_TYPES.forEach((tombType, tomb) => { if (type === tombType) marked[tomb] = 1; });
    }
  }
  for (let i = 0; i < marked.length; i += 1) {
    if (marked[i] !== 0) requests[i] = 0;
  }
  return requests;
}
