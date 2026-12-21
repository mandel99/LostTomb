// Tests for the city view bookmarks (js/sim/cityBookmarks.js) and their saved chunk.
import { test } from "node:test";
import assert from "node:assert/strict";
import { bookmarkSlotOfKey, bookmarkTile, setBookmark } from "../js/sim/cityBookmarks.js";
import { buildSavedChunks } from "../js/sim/saveGameWriter.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

test("function keys F1..F4 address the four bookmarks", () => {
  assert.deepEqual(["F1", "F2", "F3", "F4", "F5", "a"].map(bookmarkSlotOfKey), [0, 1, 2, 3, -1, -1]);
});

test("a stored bookmark returns its tile and an unset one returns null", () => {
  const state = { cityBookmarks: new Int32Array(8).fill(-1) };
  assert.equal(bookmarkTile(state, 2), null);
  assert.equal(setBookmark(state, 2, { x: 40, y: 51 }), true);
  assert.equal(state.cityBookmarks[4], 51 * MAP_SIDE + 40);
  assert.equal(state.cityBookmarks[5], -1);
  assert.deepEqual(bookmarkTile(state, 2), { x: 40, y: 51 });
  assert.equal(setBookmark(state, 2, null), false);
  assert.equal(setBookmark(state, 4, { x: 1, y: 1 }), false);
});

test("the saved chunk carries the stored bookmark words", () => {
  const state = { cityBookmarks: new Int32Array(8).fill(-1) };
  setBookmark(state, 1, { x: 7, y: 9 });
  const chunk = buildSavedChunks({ state }).find((entry) => entry.name === "cityBookmarks");
  const words = new Int32Array(chunk.data.buffer, chunk.data.byteOffset, 8);
  assert.equal(words[2], 9 * MAP_SIDE + 7);
});
