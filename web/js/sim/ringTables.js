/**
 * Ring tables of the native map: the tiles around a footprint, searched in order by the ferry landing placement
 * (MapWaterTileNextTo) and the road access of a building (MapHasRoadAccess). Decimal copies of the native tables
 * roadOffsets and roadXy in game/scenario/MissionSceneProgram.c.
 *
 * Layout: 7 footprint sizes (0 to 6) with 24 ring slots each. Slot i of size s is at index s * 24 + i. A tile
 * offset is a signed delta on the native 228-wide grid, so the tile is (y * 228 + x) + offset; a zero offset ends
 * the ring. ROAD_RING_XY holds the matching [dx, dy] pairs, two entries per slot. The entry at index 2 * (s * 24 + i)
 * is dx and the next one is dy.
 */

/** Ring slots per footprint size (native RingTiles). */
export const RING_SLOTS = 24;

/** Footprint sizes the tables cover. */
export const RING_SIZES = 7;

/** Tile offsets of the road ring, 24 per size, signed deltas on the 228-wide grid (native roadOffsets). */
export const ROAD_RING_OFFSETS = Object.freeze([
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  -228, 1, 228, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  -228, -227, 2, 230, 457, 456, 227, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  -228, -227, -226, 3, 231, 459, 686, 685, 684, 455, 227, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  -228, -227, -226, -225, 4, 232, 460, 688, 915, 914, 913, 912, 683, 455, 227, -1, 0, 0, 0, 0, 0, 0, 0, 0,
  -228, -227, -226, -225, -224, 5, 233, 461, 689, 917, 1144, 1143, 1142, 1141, 1140, 911, 683, 455, 227, -1, 0, 0, 0, 0,
  -228, -227, -226, -225, -224, -223, 6, 234, 462, 690, 918, 1146, 1373, 1372, 1371, 1370, 1369, 1368, 1139, 911, 683, 455, 227, -1,
]);

/** Tile steps [dx, dy] of the road ring as flat pairs, 24 slots per size (native roadXy). */
export const ROAD_RING_XY = Object.freeze([
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, -1, 1, 0, 0, 1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, -1, 1, -1, 2, 0, 2, 1, 1, 2, 0, 2, -1, 1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, -1, 1, -1, 2, -1, 3, 0, 3, 1, 3, 2, 2, 3, 1, 3, 0, 3, -1, 2, -1, 1, -1, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, -1, 1, -1, 2, -1, 3, -1, 4, 0, 4, 1, 4, 2, 4, 3, 3, 4, 2, 4, 1, 4, 0, 4,
  -1, 3, -1, 2, -1, 1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, -1, 1, -1, 2, -1, 3, -1, 4, -1, 5, 0, 5, 1, 5, 2, 5, 3, 5, 4, 4, 5, 3, 5,
  2, 5, 1, 5, 0, 5, -1, 4, -1, 3, -1, 2, -1, 1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, -1, 1, -1, 2, -1, 3, -1, 4, -1, 5, -1, 6, 0, 6, 1, 6, 2, 6, 3, 6, 4, 6, 5,
  5, 6, 4, 6, 3, 6, 2, 6, 1, 6, 0, 6, -1, 5, -1, 4, -1, 3, -1, 2, -1, 1, -1, 0,
]);

/**
 * Returns the tile offset of one ring slot.
 * @param {number} size footprint size, 0 to 6
 * @param {number} slot ring slot, 0 to 23
 * @returns {number} signed tile delta on the 228-wide grid, 0 when the ring ends
 */
export function roadRingOffset(size, slot) {
  return ROAD_RING_OFFSETS[size * RING_SLOTS + slot] ?? 0;
}

/**
 * Returns the [dx, dy] step of one ring slot.
 * @param {number} size footprint size, 0 to 6
 * @param {number} slot ring slot, 0 to 23
 * @returns {[number, number]} the column and row steps from the footprint origin
 */
export function roadRingStep(size, slot) {
  const index = 2 * (size * RING_SLOTS + slot);
  return [ROAD_RING_XY[index] ?? 0, ROAD_RING_XY[index + 1] ?? 0];
}
