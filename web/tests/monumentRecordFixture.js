/** Fixture for tests of monument part records that need no placement: the records of one monument, chained in a row. */

/**
 * Writes the parts of a monument into the records from `rootId` on and chains them, as the placement does with the
 * records it allocates (createMonumentParts in js/sim/construction.js).
 * @param {{buildings: object[]}} state city state with the building records
 * @param {number} rootId record id of the root part
 * @param {number} count number of parts
 * @param {(id: number, part: number) => void} writePart writes the part fields of one record
 * @returns {number[]} the record ids, root first
 */
export function writeChainedParts(state, rootId, count, writePart) {
  const ids = Array.from({ length: count }, (_, part) => rootId + part);
  ids.forEach((id, part) => {
    writePart(id, part);
    Object.assign(state.buildings[id], {
      prevPartBuildingId: part === 0 ? 0 : ids[part - 1],
      nextPartBuildingId: part + 1 < count ? ids[part + 1] : 0,
    });
  });
  return ids;
}
