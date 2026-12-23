// Tests for the file name order of the lists (js/core/profiles.js compareFileNames) and the scroll keys of the city.
import { test } from "node:test";
import assert from "node:assert/strict";
import { compareFileNames } from "../js/core/profiles.js";
import { edgeScrollDirection } from "../js/ui/screens/cityScreen.js";

test("names are ordered by character codes with English capitals as small letters", () => {
  assert.deepEqual(["b_1", "Zoser", "a", "B1", "\u00e1h", "A-1"].sort(compareFileNames), ["a", "A-1", "B1", "b_1", "Zoser", "\u00e1h"]);
});

test("arrow keys scroll like the screen edges, two keys diagonally", () => {
  assert.equal(edgeScrollDirection(400, 300, 800, 600, new Set(["ArrowLeft", "ArrowUp"])), 7);
  assert.equal(edgeScrollDirection(799, 300, 800, 600, new Set(["ArrowDown"])), 3);
  assert.equal(edgeScrollDirection(400, 300, 800, 600), 8);
});
