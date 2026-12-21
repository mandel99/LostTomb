/**
 * Pyramid and mastaba entrance tables: the entry part offset of each size variant and the layout direction of every
 * pyramid part. Ported from game/monuments/PyramidEntranceTables.c (pyramidEntranceWords: one entry row of 240 words
 * per pyramid size variant, and one 32-word mastaba row per mastaba size variant, whose first word is the entry offset
 * from the root part) and game/monuments/PyramidImageData.c (regular layouts: the first word of each shape entry is the
 * walker direction read by native BuildingSpecialEntry). Consumed by buildingSpecialEntry (buildingAccess.js) through
 * the pyramid entry hook of the host (hostConfig.js).
 */
import { PYRAMID_PART_LAYOUTS } from "./pyramidPlacementData.js";

/** Words per pyramid entry row (native PyramidEntranceRow: 960 bytes). */
export const PYRAMID_ENTRY_ROW_WORDS = 240;

/** Entry part offset from the root of each pyramid size variant (native pyramidEntranceWords row first words). */
export const PYRAMID_ENTRY_ENTRIES = Object.freeze([13, 31, 57, 91, 133]);

/** Entry part offset from the root of each mastaba size variant (native MastabaEntranceRow first words). */
export const MASTABA_ENTRY_ENTRIES = Object.freeze([8, 19, 33]);

/**
 * Walker direction of every pyramid part, flattened as variant * 144 + subtype (native layoutDirections, read as
 * PyramidEntranceDirection with the direction in its first word).
 */
export const PYRAMID_LAYOUT_DIRECTIONS = Object.freeze(
  PYRAMID_PART_LAYOUTS.flatMap((variant) => variant.map((shape) => shape[0])),
);

/**
 * Builds the map of the entrance lookup from the city state: the building records, the entry tables above, the
 * pyramid style and the grid origin of the map.
 * @param {Object} state city state with buildings, pyramidStyle and gridStart (or mapOrigin)
 * @returns {{buildings: ReadonlyArray<Object>, mastabaEntries: ReadonlyArray<number>, pyramidEntries: ReadonlyArray<number>,
 *   layoutDirections: ReadonlyArray<number>, pyramidStyle: number, origin: number}} the map for buildingSpecialEntry
 */
export function pyramidEntranceMap(state) {
  return {
    buildings: state.buildings,
    mastabaEntries: MASTABA_ENTRY_ENTRIES,
    pyramidEntries: PYRAMID_ENTRY_ENTRIES,
    layoutDirections: PYRAMID_LAYOUT_DIRECTIONS,
    pyramidStyle: state.pyramidStyle ?? 0,
    origin: state.gridStart ?? state.mapOrigin ?? 0,
  };
}
