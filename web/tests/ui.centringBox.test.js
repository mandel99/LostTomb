// Tests for the box the original centres a text in (js/ui/gameFont.js centringBox).
import { test } from "node:test";
import assert from "node:assert/strict";
import { centringBox } from "../js/ui/gameFont.js";

/**
 * Builds a text element for the rule: its tag and classes, the width it names and the classes of its ancestors.
 * @param {{tag?: string, classes?: string[], width?: number, within?: string[]}} parts description of the element
 * @returns {object} element with the members centringBox reads
 */
function textElement({ tag = "SPAN", classes = [], width = 0, within = [] }) {
  /** Whether the element itself answers one part of a selector list. */
  const answers = (part) => part === tag.toLowerCase() || classes.includes(part.slice(1));
  const parts = (selector) => selector.split(",").map((part) => part.trim());
  const element = {
    tagName: tag,
    style: { getPropertyValue: (name) => (name === "--w" && width ? String(width) : "") },
    classList: { contains: (name) => classes.includes(name) },
    matches: (selector) => parts(selector).some(answers),
    closest(selector) {
      if (parts(selector).some(answers)) return element;
      return parts(selector).some((part) => within.includes(part.slice(1))) ? {} : null;
    },
  };
  return element;
}

test("the texts of the hint strip, the warnings and the paused banner are centred in the width they name", () => {
  assert.deepEqual(centringBox(textElement({ classes: ["centred"], width: 460, within: ["city-hint"] })), { width: 460, dx: 0 });
  assert.deepEqual(centringBox(textElement({ classes: ["centred"], width: 448, within: ["city-paused"] })), { width: 448, dx: 0 });
});

test("a text outside the native frames, or one that names no width, keeps the plain layout", () => {
  assert.equal(centringBox(textElement({ classes: ["centred"], width: 460, within: ["city-topbar"] })), null);
  assert.equal(centringBox(textElement({ classes: ["centred"], within: ["city-hint"] })), null);
});

test("a framed button of a native frame centres its label four pixels further right", () => {
  assert.deepEqual(centringBox(textElement({ tag: "BUTTON", width: 120, within: ["native-frame"] })), { width: 120, dx: 4 });
  assert.deepEqual(centringBox(textElement({ tag: "BUTTON", classes: ["label"], width: 120, within: ["native-frame"] })), { width: 120, dx: 0 });
});
