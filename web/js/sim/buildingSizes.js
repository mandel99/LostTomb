/**
 * Footprint sides of the building types, shared by construction.js and constructionRequirements.js. The table
 * is the native buildingAllocationDefinitions first field, indexed by BuildingType.
 */

/**
 * Footprint side in tiles of each building type, indexed by BuildingType (native
 * buildingAllocationDefinitions, first field; 0 for types that have no square footprint).
 */
const BUILDING_SIZES = Object.freeze([
  0, 0, 0, 0, 0, 1, 1, 2, 1, 0, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 1, 1,
  4, 2, 3, 4, 2, 3, 1, 1, 3, 1, 2, 3, 3, 3, 1, 2,
  0, 1, 3, 2, 0, 3, 4, 1, 3, 3, 2, 2, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 2, 4, 1, 1, 3, 3, 2, 3, 4, 5,
  2, 1, 1, 1, 0, 5, 2, 0, 1, 2, 2, 0, 1, 1, 4, 3,
  0, 0, 2, 1, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 2, 1, 1, 1, 1, 1, 0, 2, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 2, 2, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 0, 0,
  0, 2, 2, 2, 2, 2, 3, 2, 3, 4, 4, 4, 5, 6, 2, 4,
  3, 1, 3, 2, 3, 1, 1, 2, 2, 2, 2, 2, 2, 4, 2, 3,
  5, 5, 6, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1,
  3, 1, 6, 1, 1, 1, 1, 2, 2, 2, 0, 0, 0,
]);

/**
 * Returns the footprint side of a building type.
 * @param {number} type BuildingType value
 * @returns {number} side length in tiles, 0 when the type has no square footprint or is unknown
 */
export function buildingSize(type) {
  return BUILDING_SIZES[type] ?? 0;
}


/**
 * Fire proof flag of each building type, indexed by BuildingType (native buildingAllocationDefinitions, second field;
 * the allocator copies it to the isFireProof byte of a new record).
 */
const BUILDING_FIRE_PROOF = Object.freeze([
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0,
  0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 1, 1, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 1, 1, 0, 0,
  0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0, 0, 0, 0, 1,
  1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0, 1, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
]);

/**
 * Returns the fire proof flag a new record of a building type starts with.
 * @param {number} type BuildingType value
 * @returns {number} 1 for a fire proof type, else 0 (also for an unknown type)
 */
export function buildingFireProof(type) {
  return BUILDING_FIRE_PROOF[type] ?? 0;
}
