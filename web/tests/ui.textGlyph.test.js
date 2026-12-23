/** Tests of the text colour of a glyph: only a glyph of the compressed colour type takes it. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { textGlyph } from "../js/ui/gameFont.js";

/** RGB565 pure red. */
const RED = 63488;

/** One dark brown pixel of the black font. */
const glyph = () => ({ width: 1, height: 1, data: new Uint8ClampedArray([57, 8, 0, 255]) });

test("a plain glyph keeps its own pixels in any text colour", () => {
  const image = glyph();
  assert.equal(textGlyph(image, RED, false), image);
});

test("a compressed colour glyph takes the text colour and leaves the source alone", () => {
  const image = glyph();
  assert.deepEqual([...textGlyph(image, RED, true).data], [255, 0, 0, 255]);
  assert.deepEqual([...image.data], [57, 8, 0, 255]);
});

test("a glyph without a text colour keeps its own pixels", () => {
  const image = glyph();
  assert.equal(textGlyph(image, undefined, true), image);
});
