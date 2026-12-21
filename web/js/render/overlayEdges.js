/**
 * Tile tables of the overlay building pictures (OverlayTiles.c): the pixel offsets of the tiles of a multi-tile
 * building and the edge kind of each, so that the flat overlay picture of a building shows its outline.
 */

/** Offsets {x, y} of the tiles of footprints 2x2 to 6x6 from the tile origin, in game pixels (overlayTileOffsets). */
const TILE_OFFSET_PAIRS = Object.freeze([
  30, -15, 0, 0, 60, 0, 30, 15, 60, -30, 30, -15, 90, -15, 0, 0, 60, 0,
  120, 0, 30, 15, 90, 15, 60, 30, 90, -45, 60, -30, 120, -30, 30, -15, 90, -15,
  150, -15, 0, 0, 60, 0, 120, 0, 180, 0, 30, 15, 90, 15, 150, 15, 60, 30,
  120, 30, 90, 45, 120, -60, 90, -45, 150, -45, 60, -30, 120, -30, 180, -30, 30, -15,
  90, -15, 150, -15, 210, -15, 0, 0, 60, 0, 120, 0, 180, 0, 240, 0, 30, 15,
  90, 15, 150, 15, 210, 15, 60, 30, 120, 30, 180, 30, 90, 45, 150, 45, 120, 60,
  150, -75, 120, -60, 180, -60, 90, -45, 150, -45, 210, -45, 60, -30, 120, -30, 180, -30,
  240, -30, 30, -15, 90, -15, 150, -15, 210, -15, 270, -15, 0, 0, 60, 0, 120, 0,
  180, 0, 240, 0, 300, 0, 30, 15, 90, 15, 150, 15, 210, 15, 270, 15, 60, 30,
  120, 30, 180, 30, 240, 30, 90, 45, 150, 45, 210, 45, 120, 60, 180, 60, 150, 75,
]);

/** Edge kind (offset into the problem picture group) of each part (overlayEdgeKinds). */
const EDGE_KINDS = Object.freeze([
  0, 1, 2, 3, 0, 1, 2, 1, 3, 2, 3, 3, 3, 0, 1, 2, 1, 3, 2, 1, 3, 3, 2, 3, 3, 3, 3, 3, 3, 0,
  1, 2, 1, 3, 2, 1, 3, 3, 2, 1, 3, 3, 3, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 1, 2, 1, 3, 2,
  1, 3, 3, 2, 1, 3, 3, 3, 2, 1, 3, 3, 3, 3, 2, 1, 3, 3, 3, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
]);

/** First entry of each footprint (1 to 5, index 0 unused) in both tables, counted in parts (EdgeKindStart). */
const PART_START = Object.freeze([0, 0, 4, 13, 29, 54]);
/** Part count of each footprint (1 to 5, index 0 for a single tile). */
const PART_COUNT = Object.freeze([1, 4, 9, 16, 25, 36]);

/**
 * Returns the parts of a multi-tile building's flat picture: where each part lies and its edge kind.
 * @param {number} footprint footprint code 1 to 5 (2x2 to 6x6 tiles)
 * @param {number} [firstPart] index of the first part to read (the storage yard reads the 3x3 table from footprint 2)
 * @param {number} [count] number of parts to read
 * @returns {Array<{dx: number, dy: number, kind: number}>} offsets in game pixels from the tile origin and kinds
 */
export function buildingParts(footprint, firstPart = PART_START[footprint], count = PART_COUNT[footprint]) {
  const parts = [];
  for (let index = 0; index < count; index++) {
    const part = firstPart + index;
    parts.push({ dx: TILE_OFFSET_PAIRS[part * 2], dy: TILE_OFFSET_PAIRS[part * 2 + 1], kind: EDGE_KINDS[part] });
  }
  return parts;
}
