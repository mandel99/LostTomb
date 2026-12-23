// Tests for the typing rules of the text fields (js/ui/textInputRules.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { acceptedText, acceptsCharacter } from "../js/ui/textInputRules.js";

test("a name takes letters, digits, space and hyphen, no punctuation", () => {
  assert.equal(acceptedText("Tut-ankh 2._/\\!", 32), "Tut-ankh 2");
  assert.equal(acceptsCharacter("!", false), true);
  assert.equal(acceptsCharacter("\u00e1"), true);
  assert.equal(acceptsCharacter("\u00e9"), false);
});

test("a full field takes nothing more", () => {
  assert.equal(acceptedText("abcdef", 3), "abc");
  assert.equal(acceptedText("abc", 0), "");
});
