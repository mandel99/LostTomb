// Tests for the native settlements of a scenario map (js/sim/nativeSettlements.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { buildNativeSettlements } from "../js/sim/nativeSettlements.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const ROW = 228;
/** City state with an empty 20 by 20 map. */
function mapState() {
  const cells = ROW * ROW;
  return {
    buildings: [null], walkers: [null], city: {}, highestBuildingId: 0, gridStart: 0, mapOrigin: 0, mapWidth: 20, mapHeight: 20,
    nativeImages: { hut: 500, meeting: 502, crops: 600 }, houseModels: [],
    grids: {
      terrain: new Uint32Array(cells), images: new Uint32Array(cells), buildingIds: new Uint16Array(cells),
      edges: new Uint8Array(cells), footprints: new Uint8Array(cells), random: new Uint8Array(cells),
    },
  };
}

test("painted huts, meeting places and crops become buildings and other building tiles are cleared", () => {
  const state = mapState();
  const { grids } = state;
  const at = (x, y) => y * ROW + x;
  const paint = (x, y, image) => { grids.terrain[at(x, y)] = 8; grids.images[at(x, y)] = image; };
  paint(10, 10, 502);
  for (const [x, y] of [[11, 10], [10, 11], [11, 11]]) grids.terrain[at(x, y)] = 8;
  paint(5, 5, 501);
  grids.random[at(5, 5)] = 1;
  paint(3, 3, 600);
  grids.random[at(3, 3)] = 1;
  paint(1, 1, 77);
  buildNativeSettlements(state, null);
  const of = (x, y) => state.buildings[grids.buildingIds[at(x, y)]];
  assert.equal(of(10, 10).buildingType, BuildingType.NativeMeeting);
  assert.equal(of(11, 11), of(10, 10));
  assert.deepEqual([state.city.meetingPointX, state.city.meetingPointY], [10, 10]);
  assert.equal(of(5, 5).buildingType, BuildingType.NativeHut);
  assert.equal(of(5, 5).walkerSpawnDelay, 1);
  assert.equal(of(5, 5).houseSentiment, 100);
  assert.equal(of(5, 5).subtype, grids.buildingIds[at(10, 10)]);
  assert.equal(of(3, 3).farmProgress, 1);
  assert.equal(grids.edges[at(8, 8)] & 128, 128);
  assert.equal(grids.buildingIds[at(1, 1)], 0);
  assert.equal(grids.terrain[at(1, 1)] & 8, 0);
});
