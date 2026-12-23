import { test } from "node:test";
import assert from "node:assert/strict";
import { layOutPictureLines, richTextLines } from "../js/ui/richText.js";

/** Every character 5 pixels wide, spaces 4 (the original's word measure with uniform glyphs). */
const measure = (text) => [...text].reduce((width, character) => width + (character === " " ? 4 : 5), 0);

test("rich text breaks lines before the word that reaches the width", () => {
  const lines = richTextLines("aaaa bbbb cccc", 50, measure);
  assert.deepEqual(lines.map((line) => line.text), ["aaaa bbbb", "cccc"]);
});

test("@P indents the next line by 50 pixels and @L only breaks it", () => {
  const lines = richTextLines("one@P two @L three", 200, measure);
  assert.deepEqual(lines.map(({ text, indent }) => ({ text, indent })), [
    { text: "one", indent: 0 },
    { text: "two", indent: 50 },
    { text: "three", indent: 0 },
  ]);
});

test("link markers draw nothing", () => {
  assert.equal(richTextLines("see @12here", 200, measure)[0].text, "see here");
});

test("a paragraph code inside a word keeps the rest of the word for the next line", () => {
  assert.deepEqual(richTextLines("beyond.@POur story", 200, measure).map((line) => line.text), ["beyond.", "Our story"]);
});

test("a word after a link marker is a link segment", () => {
  const [line] = richTextLines("see @12here now", 200, measure);
  assert.deepEqual(line.segments.map(({ text, link }) => [text, link]), [["see", null], [" ", null], ["here", 12], [" ", null], ["now", null]]);
});

test("a picture starts on the line after its code and keeps its height and two more lines empty", () => {
  const lines = layOutPictureLines(richTextLines("first @Labove @G7 @Pbelow", 200, measure), () => 40);
  assert.deepEqual(lines.map(({ text, picture }) => `${text}${picture ?? ""}`), ["first", "above", "7", "", "", "", "", "", "below"]);
});

test("a picture on the first line of the text starts on that line", () => {
  const lines = layOutPictureLines(richTextLines("above @G7 @Lbelow", 200, measure), () => 40);
  assert.deepEqual(lines.map(({ text, picture }) => `${text}${picture ?? ""}`), ["above7", "", "", "", "", "", "below"]);
});

test("a lower case letter after the marker is text", () => {
  assert.deepEqual(richTextLines("the @38brick@layers go", 200, measure).map((line) => line.text), ["the bricklayers go"]);
});
