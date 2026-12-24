// Tests for the scene monument library list (sceneMonumentLibraries in js/sim/monumentLibraries.js) and the tag rewrite of
// a swapped library slot (loadSpriteLibrarySlot in js/sim/spriteSlots.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { goalMonumentLibraries, sceneMonumentLibraries, reloadObeliskLibrary } from "../js/sim/monumentLibraries.js";
import { loadSpriteLibrarySlot } from "../js/sim/spriteSlots.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";

/** Slots of the royal tomb libraries. */
const TOMB_SLOTS = Object.freeze({ thut: 25, tut: 27, seti: 28, ram: 29 });
/** Slot of the pyramid library. */
const PYRAMID_SLOT = 17;

/**
 * Returns the library a scene puts into a slot.
 * @param {Object} scene scene description
 * @param {number} slot library slot
 * @returns {string | undefined} library name
 */
function libraryOf(scene, slot) {
  return sceneMonumentLibraries(scene).find((item) => item[0] === slot)?.[1];
}

test("era two loads the royal tomb libraries, the finished variants for the first valley missions", () => {
  const scene = (missionId) => ({ monumentEra: 2, missionId, pyramidStyle: PyramidStyle.pyramid });
  assert.equal(libraryOf(scene(39), TOMB_SLOTS.thut), "TombThutFin");
  assert.equal(libraryOf(scene(39), TOMB_SLOTS.tut), "TombTut");
  assert.equal(libraryOf(scene(40), TOMB_SLOTS.tut), "TombTutFin");
  assert.equal(libraryOf(scene(41), TOMB_SLOTS.seti), "TombSetiFin");
  assert.equal(libraryOf(scene(45), TOMB_SLOTS.thut), "TombThut");
  assert.equal(libraryOf(scene(45), TOMB_SLOTS.ram), "TombRam");
});

test("era one loads the pyramid library of the style and the dummy tomb libraries", () => {
  const scene = { monumentEra: 1, missionId: 0, pyramidStyle: PyramidStyle.mastaba };
  assert.equal(libraryOf(scene, PYRAMID_SLOT), "MASTABA");
  assert.equal(libraryOf(scene, TOMB_SLOTS.ram), "TombRamDummy");
  assert.equal(libraryOf({ ...scene, pyramidStyle: PyramidStyle.pyramid }, PYRAMID_SLOT), "PYRAMID");
});

test("a slot swap with the parsed library rewrites the slot's tags in place", () => {
  const context = {
    runtimeImages: [{ name: "A", first: 1, last: 10, count: 10, skip: 0, tagStart: 1, tagCount: 2 }],
    imageTags: [{ library: "Z", imageIndex: 0 }, { library: "A", imageIndex: 0 }, { library: "A", imageIndex: 1 }],
  };
  const changed = loadSpriteLibrarySlot(context, 0, "B", { groups: [{ group: 1, firstImage: 4 }, { group: 2, firstImage: 7 }] });
  assert.equal(changed, true);
  assert.deepEqual(context.imageTags.map((tag) => tag.library + tag.imageIndex), ["Z0", "B3", "B6"]);
});

test("the goals load the extra library and the obelisk stages", () => {
  const [sphinx, smallObelisk, largeObelisk, sunTemple, mausoleumLarge, lighthouse] = [21, 22, 23, 24, 27, 28];
  assert.deepEqual(goalMonumentLibraries([0, 0, 0]), [[9, "SPHINX_EXTRA"]]);
  assert.deepEqual(goalMonumentLibraries([lighthouse, mausoleumLarge, 0]), [[9, "MAUSOLEUM2_EXTRA"]]);
  assert.deepEqual(goalMonumentLibraries([sunTemple, sphinx, 0]), [[9, "SUN_TEMPLE_EXTRA"]]);
  assert.deepEqual(goalMonumentLibraries([sunTemple, mausoleumLarge, 0], "The Glory of Ptolemy"), [[9, "MAUSOLEUM2_EXTRA"]]);
  assert.deepEqual(goalMonumentLibraries([lighthouse, sphinx, mausoleumLarge]), [[9, "SPHINX_EXTRA"]]);
  assert.deepEqual(goalMonumentLibraries([largeObelisk, 0, smallObelisk]),
    [[9, "OBELISK_EXTRA"], [5, "Obelisk5x5a"], [7, "Obelisk3x3a"]]);
});

test("a removed obelisk loads the first stage of its goal again", () => {
  const [smallObelisk, lighthouse] = [22, 28];
  const runtimeImages = Array.from({ length: 8 }, () => ({ name: "Obelisk3x3d", count: 5 }));
  const state = { goalDefinitionIds: [lighthouse, smallObelisk, 0], spriteSlotContext: { runtimeImages, imageTags: [] } };
  reloadObeliskLibrary(state, 0);
  reloadObeliskLibrary(state, 1);
  assert.deepEqual([5, 6, 7].map((slot) => runtimeImages[slot].name), ["Obelisk3x3d", "Obelisk3x3a", "Obelisk3x3d"]);
});
