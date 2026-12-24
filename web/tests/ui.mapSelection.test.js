import { test } from "node:test";
import assert from "node:assert/strict";
import { mapSelectionImage } from "../js/ui/menuImages.js";
import { INDIVIDUAL_MISSIONS_LIST } from "../js/ui/screens/campaignMenuScreen.js";

test("a scenario without a picture draws none in the map selection", () => {
  assert.equal(mapSelectionImage(-1), null);
  assert.deepEqual([mapSelectionImage(0), mapSelectionImage(18)].map(({ group, offset }) => [group, offset]), [[28, 0], [28, 18]]);
  assert.deepEqual([mapSelectionImage(19), mapSelectionImage(24)].map(({ group, offset }) => [group, offset]), [[37, 0], [37, 5]]);
});

test("Back from the individual missions leads to the family menu", () => {
  assert.equal(INDIVIDUAL_MISSIONS_LIST.list, "campaign");
  assert.equal(INDIVIDUAL_MISSIONS_LIST.returnTo, "main-menu");
});
