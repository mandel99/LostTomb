// Tests for DOM-free core modules. Run: node --test tests/
import { test } from "node:test";
import assert from "node:assert/strict";
import { EventBus } from "../js/core/events.js";
import { createGameState, tileIndex } from "../js/core/gameState.js";
import { tileToScreen, screenToTile } from "../js/render/mapCanvas.js";

test("EventBus delivers payloads and unsubscribes", () => {
  const bus = new EventBus();
  const seen = [];
  const off = bus.on("tick", (n) => seen.push(n));
  bus.emit("tick", 1);
  off();
  bus.emit("tick", 2);
  assert.deepEqual(seen, [1]);
});

test("tileIndex rejects points outside the map", () => {
  const { map } = createGameState({ width: 4, height: 3 });
  assert.equal(tileIndex(map, 3, 2), 11);
  assert.equal(tileIndex(map, 4, 0), -1);
});

test("screenToTile inverts tileToScreen at the tile's top edge", () => {
  const camera = { x: 10, y: 5 };
  for (const [x, y] of [[0, 0], [5, 2], [3, 9]]) {
    const { sx, sy } = tileToScreen(x, y, camera);
    assert.deepEqual(screenToTile(sx, sy + 1, camera), { x, y });
  }
});
