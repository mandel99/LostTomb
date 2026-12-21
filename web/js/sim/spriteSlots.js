/**
 * Sprite library slots swapped while the game runs (native SpriteLibraryLoadFile with a fixed library index): the sphinx
 * stage libraries take slots 5 to 8 and each obelisk takes the slot of its monument slot plus 5. A swapped slot keeps its
 * first image id, tag range and image count, so every tile image id already in the map now shows the new library's
 * picture. The web holds the slot as the library name of its runtime image entry and of its image tags.
 * Original owner: game/assets/SpriteLibraries.c (SpriteLibraryLoadFile).
 */

/**
 * Loads a library into a slot (native SpriteLibraryLoadFile): the slot's runtime image entry and image tags name the new
 * library. Nothing changes when the slot already holds the name (compared without case) or the slot is not loaded.
 * @param {{runtimeImages: Array<{name: string, first: number, last: number, count: number}>, imageTags: Array<{library: string}>, onSpriteSlotChanged?: Function}} context
 *   game context with the runtime image table and image tags
 * @param {number} slot native library index
 * @param {string} name library name to load into the slot
 * @returns {boolean} true when the slot changed
 */
export function loadSpriteLibrarySlot(context, slot, name) {
  const entry = context?.runtimeImages?.[slot];
  if (!entry || entry.count === 0 || entry.name.toLowerCase() === name.toLowerCase()) return false;
  const previous = entry.name;
  entry.name = name;
  for (const tag of context.imageTags ?? []) {
    if (tag.library === previous) tag.library = name;
  }
  context.onSpriteSlotChanged?.(entry.first, entry.last);
  return true;
}
