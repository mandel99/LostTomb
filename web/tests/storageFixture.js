import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Storage bays one native yard links to after its root. */
export const BAYS_PER_YARD = 8;

/**
 * Writes a native storage yard into a city state: the root record (no goods of its own) and its eight bay records
 * chained after it, each bay holding one resource in subtype and its amount in storedAmount.
 * @param {{buildings: Array<Object>}} state city state; buildings[rootId] and the next eight ids are replaced
 * @param {number} rootId id of the root record
 * @param {Object} [root] extra fields of the root record
 * @param {Array<{resource: number, amount: number}|null>} [bays] stock of the first bays, in link order
 * @param {number} [firstBayId] id of the first bay (the ids after the root by default)
 * @returns {number[]} the bay ids in link order
 */
export function addNativeYard(state, rootId, root = {}, bays = [], firstBayId = rootId + 1) {
  const ids = [];
  for (let k = 0; k < BAYS_PER_YARD; k += 1) ids.push(firstBayId + k);
  state.buildings[rootId] = {
    id: rootId, state: BuildingState.InUse, buildingType: BuildingType.StorageYard, storageId: 1, numWorkers: 1,
    subtype: 0, storedAmount: 0, prevPartBuildingId: 0, nextPartBuildingId: ids[0], hasRoadAccess: 1, ...root,
  };
  ids.forEach((id, k) => {
    const stock = bays[k] ?? null;
    state.buildings[id] = {
      id, state: BuildingState.InUse, buildingType: BuildingType.StorageRoom, subtype: stock ? stock.resource : 0,
      storedAmount: stock ? stock.amount : 0, prevPartBuildingId: k === 0 ? rootId : ids[k - 1],
      nextPartBuildingId: k + 1 < ids.length ? ids[k + 1] : 0, x: root.x ?? 0, y: root.y ?? 0, hasRoadAccess: 1, distanceFromEntry: 1,
    };
  });
  return ids;
}
