// Tests for the typing rules of the text fields (js/ui/textInputRules.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { acceptedText, acceptsCharacter, applyTextInputRules, toggleInsertMode, typedText, windowKeyText } from "../js/ui/textInputRules.js";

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

test("typing writes over the text until the Insert key is pressed", () => {
  assert.equal(typedText("Khensthoth", "x", 3, 3), "Khex");
  assert.equal(toggleInsertMode(), true);
  assert.equal(typedText("Khensthoth", "x", 3, 3), "Khexnsthoth");
  assert.equal(toggleInsertMode(), false);
});

test("a full text still takes a character before its end", () => {
  const handlers = {};
  const input = {
    value: "abc", selectionStart: 1, selectionEnd: 1,
    addEventListener: (name, handler) => { handlers[name] = handler; },
    setSelectionRange(start, end) { this.selectionStart = start; this.selectionEnd = end; },
    dispatchEvent: () => true,
  };
  applyTextInputRules(input, { maxLength: 3, width: 100 });
  let prevented = false;
  handlers.beforeinput({ data: "z", cancelable: true, preventDefault: () => { prevented = true; } });
  assert.equal(prevented, true);
  assert.equal(input.value, "az");
  assert.equal(input.selectionStart, 2);
});

test("Enter deletes the character at the cursor before the field is accepted", () => {
  assert.deepEqual(windowKeyText("Enter", "Ramose", 2, false), { text: "Raose", cursor: 2 });
  assert.deepEqual(windowKeyText("Enter", "Ramose", 6, false), { text: "Ramose", cursor: 6 });
});

test("the up and down keys move the cursor only in a field that owns them", () => {
  assert.deepEqual(windowKeyText("ArrowDown", "Ramose", 5, true), { text: "Ramose", cursor: 6 });
  assert.deepEqual(windowKeyText("ArrowDown", "Ramose", 6, true), { text: "Ramose", cursor: 6 });
  assert.deepEqual(windowKeyText("ArrowUp", "Ramose", 0, true), { text: "Ramose", cursor: 0 });
  assert.equal(windowKeyText("ArrowUp", "Ramose", 3, false), null);
  assert.equal(windowKeyText("a", "Ramose", 3, true), null);
});
