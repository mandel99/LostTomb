import { test } from "node:test";
import assert from "node:assert/strict";
import { expandMonumentText, monumentTokenValues } from "../js/ui/buildingInfo/monumentTokens.js";

/** The catalogue entries the monument lines read. */
const TEXTS = new Map([
  ["178:61", "The [monument_name] is [percent_complete] complete."],
  ["178:68", "The remainder of the [monument_name] will require an additional [quantity_needed_remainder_main] ([number_loads_remainder_main]). "],
  ["178:64", "[number_courses_complete] courses have been completely laid in place. "],
  ["178:89", "mausoleum"],
  ["178:93", "blocks of sandstone"],
  ["8:54", "load"],
  ["8:55", "loads"],
]);
/** Context whose trimmed lookup drops the end spaces, like the text table of the game data. */
const context = {
  texts: { get: (group, entry) => TEXTS.get(`${group}:${entry}`)?.trimEnd(), getUntrimmed: (group, entry) => TEXTS.get(`${group}:${entry}`) },
};
const state = { buildings: [{}, { serialNumber: -1, buildingType: 222, prevPartBuildingId: 0 }] };
const cells = { buildingId: 1, buildingType: 222, resources: { first: 30, second: 0 }, mausoleum: { material: 1200, percent: 42, materialTotal: 25600 } };

test("mausoleum percent line names the monument and its percent", () => {
  assert.equal(expandMonumentText(context, 61, monumentTokenValues(context, state, cells)), "The mausoleum is 42% complete.");
});

test("mausoleum remainder line gives the blocks and loads left", () => {
  assert.equal(expandMonumentText(context, 68, monumentTokenValues(context, state, cells)),
    "The remainder of the mausoleum will require an additional 12 blocks of sandstone (3 loads). ");
});

test("a course sentence keeps the space that separates it from the next one", () => {
  assert.equal(expandMonumentText(context, 64, new Map([["number_courses_complete", "5"]])), "5 courses have been completely laid in place. ");
});

test("an unknown token stops the expansion like the native one", () => {
  TEXTS.set("178:200", "Before [no_such_token] after");
  assert.equal(expandMonumentText(context, 200, new Map()), "Before ");
});
