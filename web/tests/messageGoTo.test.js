import test from "node:test";
import assert from "node:assert/strict";
import { goToSite } from "../js/ui/messages/messageDialog.js";
import { MessageSubtype } from "../js/sim/cityMessages.js";

/** Tiles the view was sent to for a message of a subtype. */
function visited(subtype, record) {
  const tiles = [];
  goToSite({ goToTile: (tile) => tiles.push(tile) }, { formations: [] }, { subtype }, record);
  return tiles;
}

test("a message goes to its tile and one without a place leaves the view alone", () => {
  assert.deepEqual(visited(MessageSubtype.Disaster, { parameter1: 0, parameter2: 228 * 3 + 5 }), [{ x: 5, y: 3 }]);
  assert.deepEqual(visited(MessageSubtype.Invasion, { parameter1: 4, parameter2: 230 }), [{ x: 2, y: 1 }]);
  assert.deepEqual(visited(MessageSubtype.Disaster, { parameter1: 0, parameter2: 0 }), []);
});
