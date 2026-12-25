/**
 * Tests of the game menu dropdown: a row that switches a setting leaves the menu open with the new text, every other row
 * closes it (MenuDropdownHandleInput and the Menu* toggles of MenuSystemActions.c).
 */
import { test } from "node:test";
import assert from "node:assert/strict";
import { installDomStub, stubContext } from "./domStub.js";

installDomStub();
const { openDropdown } = await import("../js/ui/city/cityChrome.js");

/** Width of the dropdown in blocks; the tests do not look at it. */
const WIDTH_BLOCKS = 10;
/** Text group of the menu used here. */
const GROUP = 2;
/** Next value of each switched setting, as the city screen runs the rows. */
const NEXT = Object.freeze({
  tooltips: (value) => (value === 2 ? 0 : value === 0 ? 1 : 2),
  warnings: (value) => (value ? 0 : 1),
  autosave: (value) => (value ? 0 : 1),
  pyramidSpeedup: (value) => (value ? 0 : 1),
  classicalNames: (value) => (value ? 0 : 1),
});

/**
 * Opens a dropdown with one row.
 * @param {string} action action of the row
 * @param {object} settings game settings the row shows
 * @returns {{row: object, ran: string[], closed: {count: number}}} the row, the actions run and the closes
 */
function oneRow(action, settings) {
  const ran = [];
  const closed = { count: 0 };
  const run = (name) => {
    ran.push(name);
    if (NEXT[name]) settings[name] = NEXT[name](settings[name]);
  };
  const title = document.createElement("button");
  const list = openDropdown(stubContext({ settings }), { group: GROUP, rows: [[1, action]] }, title, run, () => { closed.count += 1; }, WIDTH_BLOCKS);
  return { row: list.children[0], ran, closed };
}

test("a row that switches a setting leaves the dropdown open and shows the new setting", () => {
  // Setting, its value at the start and the text entries of the row after each of three clicks.
  const cases = [
    ["tooltips", 2, [2, 3, 4]],
    ["warnings", 1, [5, 6, 5]],
    ["autosave", 0, [10, 9, 10]],
    ["pyramidSpeedup", 0, [5, 4, 5]],
    ["classicalNames", 0, [8, 7, 8]],
  ];
  for (const [action, start, entries] of cases) {
    const settings = { [action]: start };
    const { row, ran, closed } = oneRow(action, settings);
    for (const entry of entries) {
      row.click();
      assert.equal(row.textContent, `${GROUP}/${entry}`, action);
    }
    assert.deepEqual(ran, [action, action, action]);
    assert.equal(closed.count, 0, `${action} keeps the menu open`);
  }
});

test("any other row closes the dropdown and runs its action", () => {
  const { row, ran, closed } = oneRow("about", {});
  assert.equal(row.textContent, `${GROUP}/1`);
  row.click();
  assert.deepEqual(ran, ["about"]);
  assert.equal(closed.count, 1);
});
