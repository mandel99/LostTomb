import { test } from "node:test";
import assert from "node:assert/strict";
import { panelTiles, borderTiles, patternTiles } from "../js/ui/framePainter.js";

test("outer panel tiles follow PanelFrameDraw", () => {
  const tiles = panelTiles("outer", 13, 4);
  assert.deepEqual(tiles[0].slice(0, 3), [0, 1, 2]);
  assert.equal(tiles[0][11], 1, "middle columns repeat after ten pieces");
  assert.equal(tiles[0][12], 11);
  assert.deepEqual([tiles[1][0], tiles[1][1], tiles[1][12]], [12, 13, 23]);
  assert.deepEqual([tiles[2][0], tiles[2][1]], [24, 25], "each middle row moves one sheet row down");
  assert.deepEqual([tiles[3][0], tiles[3][1], tiles[3][12]], [132, 133, 143]);
});

test("inner panel middle rows wrap after five sheet rows", () => {
  const tiles = panelTiles("inner", 3, 8);
  assert.deepEqual(tiles.slice(1, 7).map((line) => line[0]), [7, 14, 21, 28, 35, 7]);
});

test("button frame crops the last column and row", () => {
  const tiles = borderTiles(225, 25);
  assert.deepEqual(tiles.find(([offset]) => offset === 2), [2, 209, 0]);
  assert.deepEqual(tiles.find(([offset]) => offset === 4), [4, 209, 9]);
  assert.equal(tiles.filter(([offset]) => offset === 1).length, 13);
});

test("frameless panel tiles repeat every ten columns and ten rows (PanelPatternFillNative)", () => {
  const tiles = patternTiles(11, 11);
  assert.deepEqual([tiles[0][0], tiles[0][9], tiles[0][10]], [13, 22, 13]);
  assert.equal(tiles[1][0], 25);
  assert.deepEqual(tiles[10], tiles[0]);
});
