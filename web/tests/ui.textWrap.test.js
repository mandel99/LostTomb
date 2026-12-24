/** Tests of the line breaking of wrapped bitmap text (BitmapTextDrawWrappedNative). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { GameFonts, splitWords, wordGaps } from "../js/ui/gameFont.js";

/** Font tag; the stub measure does not use it. */
const TAG = 0;
/** Measures every character 4 pixels wide. */
const fonts = { measure: async (text) => text.length * 4 };

test("wordGaps counts the spaces between words", () => {
  assert.deepEqual(wordGaps("trees.  Wood regrows"), [2, 1]);
  assert.deepEqual(wordGaps("word"), []);
});

test("a run of spaces counts in full toward the wrap width", async () => {
  const text = "ab  cd";
  const starts = (gaps) => GameFonts.prototype.lineStarts.call(fonts, splitWords(text), TAG, 24, gaps);
  assert.deepEqual([...await starts(wordGaps(text))], [1]);
  assert.deepEqual([...await starts([1])], []);
});
