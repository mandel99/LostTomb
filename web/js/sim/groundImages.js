/**
 * Ground images of the web port: the plain grass and meadow tile images that cleared land and demolished
 * buildings receive, and the rubble image of a burning ruin tile (native MapPropertyInitAlternateTerrain,
 * the meadow group of the overlay tiles, and RubbleImage in the fire code).
 *
 * The ground variant comes from the grid's per-tile random byte (grids.random); its low three bits pick one
 * of eight grass images, and the low two bits of the building's tile pick one of four rubble images.
 */
import { gridIndex } from "../render/cityGeometry.js";
import { groupRuntimeId } from "./buildingImages.js";

/** Native sprite group of the grass ground images (spriteTags 500, the base of MapPropertyInitAlternateTerrain). */
export const GRASS_GROUP = 500;

/** Native sprite group of the meadow ground images (GroupMeadow in the overlay tiles). */
export const MEADOW_GROUP = 507;

/** Native sprite group of the rubble images (spriteTags 533, the base of RubbleImage). */
export const RUBBLE_GROUP = 533;

/** Terrain flag bit of a meadow tile (native TerrainFlagMeadow); meadow tiles take the meadow images. */
const TERRAIN_MEADOW = 2048;

/** Image offsets of the four rubble variants from the rubble group base (native RubbleImage). */
const RUBBLE_OFFSETS = [0, 9, 18, 27];

/**
 * Runtime image id of the first image of a native sprite group, or 0 when no loaded library holds it.
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} group native sprite group number
 * @returns {number} runtime image id or 0
 */
function groupBase(context, group) {
  const base = groupRuntimeId(context, group);
  return base === null ? 0 : base;
}

/**
 * Returns the ground image of a tile for clear land and demolition: a meadow tile takes one of the meadow images,
 * every other tile one of the grass images, chosen by the tile's random byte.
 * @param {Object} grids grid object with terrain and random arrays
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {object | null} context game context with imageTags and runtimeImages; without it the result is 0
 * @returns {number} runtime image id, or 0 when the group is not loaded
 */
export function groundImage(grids, x, y, context = null) {
  const index = gridIndex(x, y);
  const variant = (grids.random?.[index] ?? 0) & 7;
  const group = (grids.terrain[index] & TERRAIN_MEADOW) !== 0 ? MEADOW_GROUP : GRASS_GROUP;
  const base = groupBase(context, group);
  return base === 0 ? 0 : base + variant;
}

/**
 * Returns the rubble image of a burning ruin, chosen by the low two bits of the random byte at its anchor tile
 * (native RubbleImage reads the building's grid offset). Used when a ruin is created.
 * @param {Object} grids grid object with a random array
 * @param {number} x anchor tile column
 * @param {number} y anchor tile row
 * @param {object | null} context game context with imageTags and runtimeImages; without it the result is 0
 * @returns {number} runtime image id, or 0 when the group is not loaded
 */
export function rubbleImage(grids, x, y, context = null) {
  const base = groupBase(context, RUBBLE_GROUP);
  if (base === 0) return 0;
  const variant = (grids.random?.[gridIndex(x, y)] ?? 0) & 3;
  return base + RUBBLE_OFFSETS[variant];
}
