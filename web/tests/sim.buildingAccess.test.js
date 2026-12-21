/** Tests of the building access search (sim/buildingAccess.js): the perimeter tables, the ranked and nearest ring
 * searches, the wide search and the sphinx access tile. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  PERIMETER_TILE_DELTAS, PERIMETER_STEP_OFFSETS, ACCESS_RING_SLOTS, ACCESS_FOOTPRINT_SIZES, ACCESS_RANK_UNRANKED,
  roadRegionRank, buildingFindAccess, buildingFindWideAccess, mapSphinxAccessTile, SPHINX_ACCESS_DX, SPHINX_ACCESS_DY,
} from "../js/sim/buildingAccess.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { TERRAIN_ROAD, TERRAIN_WATER } from "../js/sim/roadNetworks.js";

/**
 * Builds an empty access map over the whole grid.
 * @param {Array<{id: number}>} ranked ranked road networks, best first
 * @returns {Object} access map with zeroed grids
 */
function emptyMap(ranked = []) {
  const n = MAP_SIDE * MAP_SIDE;
  return {
    origin: 0,
    terrain: new Uint32Array(n),
    routingDistance: new Uint32Array(n),
    regionColor: new Uint8Array(n),
    ranked,
  };
}

test("perimeter tables cover every footprint size and slot", () => {
  assert.equal(PERIMETER_TILE_DELTAS.length, ACCESS_FOOTPRINT_SIZES);
  assert.equal(PERIMETER_STEP_OFFSETS.length, ACCESS_FOOTPRINT_SIZES);
  for (let size = 0; size < ACCESS_FOOTPRINT_SIZES; size += 1) {
    assert.equal(PERIMETER_TILE_DELTAS[size].length, ACCESS_RING_SLOTS);
    assert.equal(PERIMETER_STEP_OFFSETS[size].length, ACCESS_RING_SLOTS);
  }
});

test("each perimeter delta equals its step in grid order", () => {
  for (let size = 0; size < ACCESS_FOOTPRINT_SIZES; size += 1) {
    for (let slot = 0; slot < ACCESS_RING_SLOTS; slot += 1) {
      const delta = PERIMETER_TILE_DELTAS[size][slot];
      if (delta === 0) continue;
      const [dx, dy] = PERIMETER_STEP_OFFSETS[size][slot];
      assert.equal(delta, dy * MAP_SIDE + dx, `size ${size} slot ${slot}`);
    }
  }
});

test("road region rank is the position among the ranked networks, otherwise unranked", () => {
  const ranked = [{ id: 7 }, { id: 2 }];
  assert.equal(roadRegionRank(ranked, 7), 0);
  assert.equal(roadRegionRank(ranked, 2), 1);
  assert.equal(roadRegionRank(ranked, 9), ACCESS_RANK_UNRANKED);
});

test("the ranked search picks the best ring road and its step", () => {
  const map = emptyMap([{ id: 4 }]);
  const x = 10;
  const y = 10;
  const base = y * MAP_SIDE + x;
  const below = base + MAP_SIDE;
  map.terrain[below] = TERRAIN_ROAD;
  map.routingDistance[below] = 5;
  map.regionColor[below] = 4;
  const found = buildingFindAccess(map, x, y, 1);
  assert.deepEqual(found, { tile: below, x: 10, y: 11 });
});

test("water roads are skipped by the ranked search but the nearest fallback still takes them", () => {
  const map = emptyMap([{ id: 1 }]);
  const base = 10 * MAP_SIDE + 10;
  map.terrain[base - MAP_SIDE] = TERRAIN_ROAD | TERRAIN_WATER;
  map.routingDistance[base - MAP_SIDE] = 5;
  map.regionColor[base - MAP_SIDE] = 1;
  assert.deepEqual(buildingFindAccess(map, 10, 10, 1), { tile: base - MAP_SIDE, x: 10, y: 9 });
});

test("the nearest fallback takes the closest routed ring tile", () => {
  const map = emptyMap();
  const base = 10 * MAP_SIDE + 10;
  map.routingDistance[base - 1] = 9;
  map.routingDistance[base + 1] = 3;
  assert.deepEqual(buildingFindAccess(map, 10, 10, 1), { tile: base + 1, x: 11, y: 10 });
});

test("the wide search tries the shifted rings", () => {
  const map = emptyMap([{ id: 3 }]);
  const x = 20;
  const y = 20;
  const shift = 3;
  const base = y * MAP_SIDE + x + shift;
  const tile = base + PERIMETER_TILE_DELTAS[3][0];
  map.terrain[tile] = TERRAIN_ROAD;
  map.routingDistance[tile] = 2;
  map.regionColor[tile] = 3;
  const [dx, dy] = PERIMETER_STEP_OFFSETS[3][0];
  assert.deepEqual(buildingFindWideAccess(map, x, y, 3), { tile, x: x + shift + dx, y: y + dy });
});

test("the sphinx access tile sits at the record offset", () => {
  const found = mapSphinxAccessTile(0, 5, 5);
  assert.equal(found.x, 5 + SPHINX_ACCESS_DX);
  assert.equal(found.y, 5 + SPHINX_ACCESS_DY);
  assert.equal(found.tile, found.y * MAP_SIDE + found.x);
});
