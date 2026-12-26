// The ring search for terrain must visit the tiles in the order of the original spiral, whatever part lies beyond the map.
import test from "node:test";
import assert from "node:assert/strict";
import { ringTerrainSearch, spiralCallbackSearch } from "../js/sim/animalSearch.js";

const ROW = 228;
const WATER = 4;
const OUTSIDE = 524288;

/** Small repeatable random numbers. */
function randomOf(seed) {
  let value = seed;
  return (range) => {
    value = (value * 1103515245 + 12345) % 2147483648;
    return Math.floor((value / 2147483648) * range);
  };
}

test("finds the same tile as the spiral that visits every tile", () => {
  const random = randomOf(7);
  for (let round = 0; round < 400; round += 1) {
    const width = 5 + random(30);
    const height = 5 + random(30);
    const mapOrigin = random(100) * ROW + random(100);
    const terrain = new Uint32Array(ROW * ROW);
    for (let n = random(6); n > 0; n -= 1) terrain[mapOrigin + random(height) * ROW + random(width)] = random(4) === 0 ? WATER | OUTSIDE : WATER;
    // A flagged tile beside the map must not be found.
    terrain[mapOrigin + random(height) * ROW + width] = WATER;
    const state = { grids: { terrain }, mapWidth: width, mapHeight: height, mapOrigin };
    const x = random(width + 6) - 3;
    const y = random(height + 6) - 3;
    const rings = random(45);
    const tile = spiralCallbackSearch(state, x, y, rings, (at) => ((terrain[at] & WATER) !== 0 ? at : 0));
    const wanted = tile === 0 ? null : { x: (tile - mapOrigin) % ROW, y: Math.trunc((tile - mapOrigin) / ROW) };
    assert.deepEqual(ringTerrainSearch(state, x, y, WATER, rings), wanted, `round ${round}`);
  }
});
