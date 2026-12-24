/** Test of the saved-game dialog parameters of a running city. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { fileDialogParams } from "../js/ui/city/fileDialogParams.js";

test("a save made after the city released its grids still writes the game as it was when the dialog opened", async () => {
  const map = { terrain: new Uint8Array([64, 8, 128]) };
  const written = [];
  const params = fileDialogParams("save", () => map.terrain.slice().buffer, async (path, bytes) => written.push([path, bytes]));
  map.terrain = null;
  await params.save("Save/Tester/city.sav");
  assert.equal(written[0][0], "Save/Tester/city.sav");
  assert.deepEqual([...new Uint8Array(written[0][1])], [64, 8, 128]);
  assert.equal(params.returnParams.saveBytes, written[0][1]);
  assert.deepEqual([params.mode, params.returnTo], ["save", "city"]);
});
