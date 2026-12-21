/**
 * Sprite library slots swapped while the game runs (native SpriteLibraryLoadFile with a fixed library index): the sphinx
 * stage libraries take slots 5 to 8 and each obelisk takes the slot of its monument slot plus 5. A swapped slot keeps its
 * first image id, tag range and image count, so every tile image id already in the map now shows the new library's
 * picture. The web holds the slot as the library name of its runtime image entry and of its image tags.
 * Original owner: game/assets/SpriteLibraries.c (SpriteLibraryLoadFile).
 */

/**
 * Loads a library into a slot (native SpriteLibraryLoadFile): the slot's runtime image entry and image tags name the new
 * library. Nothing changes when the slot already holds the name (compared without case) or the slot is not loaded. With the
 * parsed library, the slot's tags are rewritten in place from its groups (native SpriteLibraryRead at the slot's first tag);
 * without it only the library name of the tags changes, which is right for libraries whose group layout equals the old one.
 * @param {{runtimeImages: Array<{name: string, first: number, last: number, count: number, skip?: number, tagStart?: number, tagCount?: number}>, imageTags: Array<{library: string, imageIndex?: number}>, onSpriteSlotChanged?: Function}} context
 *   game context with the runtime image table and image tags
 * @param {number} slot native library index
 * @param {string} name library name to load into the slot
 * @param {{groups: Array<{group: number, firstImage: number}>} | null} [sg3] parsed new library, when its group table is known
 * @returns {boolean} true when the slot changed
 */
export function loadSpriteLibrarySlot(context, slot, name, sg3 = null) {
  const entry = context?.runtimeImages?.[slot];
  if (!entry || entry.count === 0 || entry.name.toLowerCase() === name.toLowerCase()) return false;
  const previous = entry.name;
  entry.name = name;
  if (sg3 && entry.tagStart !== undefined) {
    const groups = [...sg3.groups].sort((a, b) => a.group - b.group).filter((item) => item.firstImage - (entry.skip ?? 0) > 0);
    groups.forEach((item, index) => {
      context.imageTags[entry.tagStart + index] = { library: name, imageIndex: item.firstImage - 1 };
    });
    entry.tagCount = groups.length;
  } else {
    for (const tag of context.imageTags ?? []) {
      if (tag.library === previous) tag.library = name;
    }
  }
  context.onSpriteSlotChanged?.(entry.first, entry.last);
  return true;
}
