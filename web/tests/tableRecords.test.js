// Decoded records share their alias accessors; a blank record must behave like one decoded field by field.
import test from "node:test";
import assert from "node:assert/strict";
import { createCityState, decodeRecord, BuildingField, WalkerField, BUILDING_RECORD_SIZE, WALKER_RECORD_SIZE } from "../js/sim/cityState.js";
import { compressChunks } from "../js/assets/chunkCompressor.js";
import { compressedChunkBytes } from "../js/assets/pkCompress.js";
import { sidebarCategoryCounts, countBuildMenuItems, SIDEBAR_CATEGORY_ORDER } from "../js/sim/buildMenu.js";

/** Section bytes of three records: a blank one, one with a rising byte pattern and another blank one. */
function sectionOf(stride) {
  const data = new Uint8Array(stride * 3);
  for (let at = 0; at < stride; at += 1) data[stride + at] = (at * 7 + 3) & 255;
  return { data };
}

for (const [name, stride, layout] of [["buildings", BUILDING_RECORD_SIZE, BuildingField], ["walkers", WALKER_RECORD_SIZE, WalkerField]]) {
  test(`${name} read every field like decodeRecord`, () => {
    const section = sectionOf(stride);
    const records = createCityState({ sections: { [name]: section } })[name];
    const view = new DataView(section.data.buffer);
    records.forEach((record, index) => {
      assert.equal(record.id, index);
      const plain = decodeRecord(view, index * stride, layout);
      for (const field of Object.keys(plain)) assert.deepEqual(record[field], plain[field], `${name} ${index} ${field}`);
    });
  });
}

test("blank records do not share values, arrays or groups", () => {
  const { buildings, walkers } = createCityState({ sections: { buildings: sectionOf(BUILDING_RECORD_SIZE), walkers: sectionOf(WALKER_RECORD_SIZE) } });
  buildings[0].houseBeer = 5;
  assert.equal(buildings[0].houseInventory[8], 5);
  assert.equal(buildings[2].houseInventory[8], 0);
  const member = Object.keys(walkers[0].crossCountrySetup)[0];
  walkers[0].crossCountrySetup = { [member]: 9 };
  assert.equal(walkers[0].crossCountrySetup[member], 9);
  assert.equal(walkers[2].crossCountrySetup[member], 0);
});

test("the chunk compressor stores the bytes of the save writer", async () => {
  const chunks = [new Uint8Array(5000).fill(3), Uint8Array.from({ length: 700 }, (_, i) => (i * i) & 255)];
  assert.deepEqual(await compressChunks(chunks), chunks.map((chunk) => compressedChunkBytes(chunk)));
});

test("sidebar counts equal the count of each category", () => {
  const env = { missionId: 0, allowedBuildings: [], tutorialFlags: [1, 1], player: {}, buildings: [], models: [] };
  assert.deepEqual(sidebarCategoryCounts(env), SIDEBAR_CATEGORY_ORDER.map((category) => countBuildMenuItems(env, category)));
});
