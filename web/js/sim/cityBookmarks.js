/**
 * City view bookmarks: Ctrl+F1..F4 store the tile at the middle of the view and F1..F4 centre the view on a stored tile.
 *
 * Original owners: game/ui/WindowProcedureKeys.c (the F1..F4 key case: Ctrl held stores, otherwise goes to the bookmark),
 * game/platform/WindowsCityKeys.c (SetBookmark, GoToBookmark), game/ui/WindowStateActions.c (WindowSampleMapValue) and
 * game/ui/CityIngameDispatch.c (CityHotkeyGoToBookmark). The bookmark table holds two words per bookmark; the first word is
 * the grid offset of the stored tile (a negative value means unset) and the second word is never touched.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Number of bookmarks the F1..F4 keys address. */
export const BOOKMARK_COUNT = 4;
/** Words per bookmark in the stored table. */
export const BOOKMARK_STRIDE = 2;

/**
 * Bookmark slot of a function key.
 * @param {string} key keyboard event key ("F1".."F4")
 * @returns {number} slot 0..3, or -1 for any other key
 */
export function bookmarkSlotOfKey(key) {
  const slot = ["F1", "F2", "F3", "F4"].indexOf(key);
  return slot;
}

/**
 * Stores the tile at the middle of the view in a bookmark (WindowSampleMapValue).
 * @param {{cityBookmarks?: Int32Array}} state city state
 * @param {number} slot bookmark slot 0..3
 * @param {{x: number, y: number}|null} tile tile at the middle of the view, or null when it lies outside the grid
 * @returns {boolean} whether the bookmark changed
 */
export function setBookmark(state, slot, tile) {
  const words = state.cityBookmarks;
  if (!words || !tile || slot < 0 || slot >= BOOKMARK_COUNT) return false;
  words[slot * BOOKMARK_STRIDE] = tile.y * MAP_SIDE + tile.x;
  return true;
}

/**
 * Tile a bookmark centres the view on (CityHotkeyGoToBookmark): a stored non-negative grid offset.
 * @param {{cityBookmarks?: Int32Array}} state city state
 * @param {number} slot bookmark slot 0..3
 * @returns {{x: number, y: number}|null} the tile, or null when the bookmark is unset
 */
export function bookmarkTile(state, slot) {
  const words = state.cityBookmarks;
  if (!words || slot < 0 || slot >= BOOKMARK_COUNT) return null;
  const offset = words[slot * BOOKMARK_STRIDE];
  if (offset < 0) return null;
  return { x: offset % MAP_SIDE, y: Math.floor(offset / MAP_SIDE) };
}
