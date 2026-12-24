// Tests for the view-dependent building images (js/sim/rotatedBuildings.js), translated from RotatedBuildings.c.
import { test } from "node:test";
import assert from "node:assert/strict";
import { addWaterBuildingTiles, sphinxImage, statueImage, waterBuildingUpdateMap } from "../js/sim/rotatedBuildings.js";
import { sweepHasPassed } from "../js/sim/mapSweep.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Context whose native group g starts at runtime image g * 100. */
const context = {
  imageTags: Array.from({ length: 900 }, (_, index) => ({ library: "lib", imageIndex: index * 100 })),
  runtimeImages: [{ name: "lib", first: 0, count: 90000, last: 89999, skip: 0 }],
};
const base = (group) => (group - 1) * 100;

test("a statue turns its facing by the view and keeps its variant block", () => {
  const statue = { buildingType: BuildingType.SmallStatue, size: 1, orientation: (1 << 4) | 2 };
  assert.equal(statueImage(context, statue, 0), base(330) + 4 + 1);
  assert.equal(statueImage(context, statue, 6), base(330) + 4 + 2);
  const variant = { buildingType: BuildingType.LargeStatue, size: 3, orientation: (2 << 4) | 1 };
  assert.equal(statueImage(context, variant, 0), base(745) + 0);
});

test("the sphinx parts swap their end groups with the view", () => {
  assert.equal(sphinxImage(context, 0, 0), base(564) + 1);
  assert.equal(sphinxImage(context, 0, 2), base(566));
  assert.equal(sphinxImage(context, 4, 4), base(565) + 1);
});

test("a waterfront footprint flags the view corner and keeps the water bit", () => {
  const cells = 228 * 228;
  const grids = { terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), footprints: new Uint8Array(cells), images: new Uint32Array(cells), edges: new Uint8Array(cells) };
  grids.terrain[10 * 228 + 10] = 4;
  addWaterBuildingTiles({ gridStart: 0, mapWidth: 228, mapHeight: 228 }, grids, 2, 7, 10, 10, 555, 0);
  assert.equal(grids.terrain[10 * 228 + 10], 4 | 8);
  assert.equal(grids.buildingIds[11 * 228 + 11], 7);
  assert.equal(grids.edges[11 * 228 + 10] & 64, 64);
  assert.equal(grids.edges[10 * 228 + 10] & 64, 0);
  assert.equal(grids.images[11 * 228 + 11], 555);
});

test("a temple complex places its three parts by facing and view and the upgrade picture", async () => {
  const { templeComplexUpdateMap } = await import("../js/sim/templeComplexImages.js");
  const cells = 228 * 228;
  const grids = { terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), footprints: new Uint8Array(cells), images: new Uint32Array(cells), edges: new Uint8Array(cells) };
  const buildings = [];
  buildings[5] = { id: 5, x: 50, y: 50, orientation: 0, prevPartBuildingId: 0, nextPartBuildingId: 6, templeUpgrade: 1 };
  buildings[6] = { id: 6, x: 53, y: 50, prevPartBuildingId: 5, nextPartBuildingId: 7 };
  buildings[7] = { id: 7, x: 56, y: 50, prevPartBuildingId: 6, nextPartBuildingId: 0 };
  const state = { gridStart: 0, buildings, city: { templeComplexBuildingId: 5 } };
  templeComplexUpdateMap(state, grids, context, 5, 0);
  assert.equal(grids.images[50 * 228 + 50], base(569));
  assert.equal(grids.images[50 * 228 + 53], base(570));
  assert.equal(grids.images[50 * 228 + 56], base(575) + 2);
  assert.equal(grids.buildingIds[52 * 228 + 58], 7);
  assert.equal(grids.images[48 * 228 + 50], base(573) + 0);
  assert.equal(grids.buildingIds[48 * 228 + 50], 5);
});

test("the sun temple, Caesareum and lighthouse queries follow the native stage and view rules", async () => {
  const { sunTempleQueryImage, caesareumQueryImage, lighthouseQueryImage } = await import("../js/sim/monumentImages.js");
  const buildings = [];
  buildings[10] = { id: 10, subtype: 0, monumentStage: 13, sunTempleVariant: 1 };
  buildings[11] = { id: 11, subtype: 28, monumentStage: 2 };
  buildings[12] = { id: 12, subtype: 2, monumentStage: 3 };
  buildings[13] = { id: 13, subtype: 99, monumentStage: 0 };
  const state = { buildings };
  assert.deepEqual(sunTempleQueryImage(state, context, 10, 2), { image: base(565) + 1, flags: 0 });
  assert.deepEqual(sunTempleQueryImage(state, context, 11, 2), { image: base(568) + 3 + 2, flags: 0 });
  assert.deepEqual(sunTempleQueryImage(state, context, 12, 2), { image: 0, flags: 5 });
  assert.deepEqual(sunTempleQueryImage(state, context, 13, 0), { image: base(759), flags: 7 });
  buildings[20] = { id: 20, subtype: 0, monumentStage: 3 };
  buildings[22] = { id: 22, subtype: 2, monumentStage: 0 };
  assert.deepEqual(caesareumQueryImage(state, context, 22, 2), { image: base(764) + 8, flags: 0 });
  buildings[30] = { id: 30, subtype: 1, monumentStage: 0 };
  assert.deepEqual(lighthouseQueryImage(state, context, 30, 9), { image: 0, flags: 9 });
});

test("the mausoleum query picks the finished block, the foundation and the floor", async () => {
  const { mausoleumQueryImage } = await import("../js/sim/monumentImages.js");
  const buildings = [];
  buildings[40] = { id: 40, subtype: 0, serialNumber: -1, mausoleumOrientation: 0, monumentStage: 0 };
  buildings[44] = { id: 44, subtype: 4, serialNumber: 3, mausoleumOrientation: 0, monumentStage: 2 };
  buildings[45] = { id: 45, subtype: 4, serialNumber: 3, mausoleumOrientation: 0, monumentStage: 0 };
  const state = { buildings, mausoleumSize: 0, monumentEra: 3 };
  assert.deepEqual(mausoleumQueryImage(state, context, 40, 2), { image: base(786), flags: 0 });
  assert.deepEqual(mausoleumQueryImage(state, context, 40, 0), { image: base(786) + 1, flags: 0 });
  assert.deepEqual(mausoleumQueryImage(state, context, 44, 0), { image: base(568), flags: 5 });
  assert.deepEqual(mausoleumQueryImage(state, context, 45, 0), { image: base(790), flags: 5 });
});

test("the Abu Simbel query turns the cliffs and shows the statues from the front views", async () => {
  const { abuSimbelQueryImage } = await import("../js/sim/monumentImages.js");
  const buildings = [];
  buildings[2] = { id: 2, subtype: 2, monumentStage: 0 };
  buildings[14] = { id: 14, subtype: 14, monumentStage: 3 };
  const state = { buildings };
  assert.equal(abuSimbelQueryImage(state, null, 2, 2).image, 0);
  assert.equal(abuSimbelQueryImage(state, context, 2, 2).image, base(824));
  assert.equal(abuSimbelQueryImage(state, context, 14, 0).image, base(813) + 6);
  assert.equal(abuSimbelQueryImage(state, context, 14, 2).image, base(812));
});

test("the library query follows the native main part chain and the extra parts", async () => {
  const { libraryPartImage } = await import("../js/sim/monumentImages.js");
  const loads = [];
  const group = (g) => g * 1000;
  const load = (name, slot) => loads.push([name, slot]);
  assert.deepEqual(libraryPartImage(1, 9, 0, group, load), { image: 766000, flags: 0 });
  assert.deepEqual(loads.pop(), ["LibMaina2", 20]);
  assert.deepEqual(libraryPartImage(1, 9, 3, group, load), { image: 768001, flags: 0 });
  assert.deepEqual(loads.pop(), ["LibMainc2", 22]);
  assert.deepEqual(libraryPartImage(2, 5, 0, group, load), { image: 500000, flags: 1 });
  assert.deepEqual(libraryPartImage(3, 1, 0, group, load), { image: 769000, flags: 7 });
  assert.deepEqual(libraryPartImage(7, 20, 1, group, load), { image: 773000, flags: 0 });
  assert.deepEqual(loads.pop(), ["LibExtra2", 23]);
  assert.deepEqual(libraryPartImage(0, 19, 3, group, load), { image: 767001, flags: 0 });
  assert.deepEqual(loads.pop(), ["LibMainb5", 21]);
});

test("the orientation corners move the draw flag of a footprint to the corner of the view", async () => {
  const { updateOrientationCorners, rotateBridgeSprites } = await import("../js/sim/rotationImages.js");
  const cells = 228 * 228;
  const grids = { terrain: new Uint32Array(cells), footprints: new Uint8Array(cells), edges: new Uint8Array(cells), tileDirection: new Uint8Array(cells) };
  const at = (x, y) => y * 228 + x;
  for (let row = 0; row < 2; row++) for (let column = 0; column < 2; column++) {
    grids.footprints[at(10 + column, 10 + row)] = 1;
    grids.edges[at(10 + column, 10 + row)] = row * 8 + column;
  }
  updateOrientationCorners(grids, 6);
  assert.equal(grids.edges[at(11, 11)] & 64, 64);
  assert.equal(grids.edges[at(10, 11)] & 64, 0);
  assert.equal(grids.edges[at(5, 5)] & 64, 64);
  updateOrientationCorners(grids, 2);
  assert.equal(grids.edges[at(10, 10)] & 64, 64);
  assert.equal(grids.edges[at(11, 11)] & 64, 0);
  grids.terrain[at(20, 20)] = 4;
  grids.tileDirection[at(20, 20)] = 1;
  rotateBridgeSprites(grids, 1);
  assert.equal(grids.tileDirection[at(20, 20)], 6);
  rotateBridgeSprites(grids, 2);
  assert.equal(grids.tileDirection[at(20, 20)], 1);
});

test("a turn removes the rock bits of the last entry and exit flags", async () => {
  const { removeEntryExitFlags } = await import("../js/sim/rotationImages.js");
  const grids = { terrain: new Uint32Array(10), surfaceBounds: { whole: false, origin: 0 } };
  grids.terrain[3] = 2 | 8;
  grids.terrain[5] = 2 | 1048576;
  removeEntryExitFlags({ entryFlag: { x: 3, y: 0 }, exitFlag: { x: 5, y: 0 } }, grids);
  assert.equal(grids.terrain[3], 8);
  assert.equal(grids.terrain[5], 0);
});

test("a region tree pass redraws only the trees its centres reach", async () => {
  const { refreshTreeImages } = await import("../js/sim/surfaceImages.js");
  const cells = 228 * 228;
  const grids = { images: new Uint32Array(cells), terrain: new Uint32Array(cells), footprints: new Uint8Array(cells),
    edges: new Uint8Array(cells), random: new Uint8Array(cells) };
  const at = (x, y) => y * 228 + x;
  for (const x of [10, 11, 20]) { grids.terrain[at(x, 10)] = 1; grids.images[at(x, 10)] = 99; }
  refreshTreeImages(grids, null, { left: 10, top: 10, right: 10, bottom: 10 });
  assert.equal(grids.images[at(10, 10)], 0);
  assert.equal(grids.images[at(11, 10)], 0);
  assert.equal(grids.images[at(20, 10)], 99);
});

test("the enemy rows of the scenario's nation go to the five enemy walker types", async () => {
  const { applyEnemyProperties, enemyNationOf } = await import("../js/sim/hostConfig.js");
  const enemies = Array.from({ length: 60 }, (_, row) => ({ fields: Array.from({ length: 14 }, (__, f) => row * 100 + f) }));
  const types = applyEnemyProperties({ 1: { speed: 5 } }, { enemies }, 2);
  assert.equal(types[44].category, 1000);
  assert.equal(types[43].maximumDamage, 1101);
  assert.equal(types[45].speed, 1208);
  assert.equal(types[93].category, 1300);
  assert.equal(types[92].category, 1400);
  assert.equal(types[1].speed, 5);
  assert.equal(enemyNationOf(15), 11);
  assert.equal(applyEnemyProperties({}, { enemies }, 20)[92].category, 5900);
});

test("a new upgraded dock takes the dock picture and a turned view the upgraded one", () => {
  const cells = 228 * 228;
  const grids = { terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), footprints: new Uint8Array(cells), images: new Uint32Array(cells), edges: new Uint8Array(cells) };
  const state = { gridStart: 0, mapWidth: 228, mapHeight: 228 };
  const dock = { id: 3, buildingType: BuildingType.DockUp, x: 20, y: 20, orientation: 1 };
  const tile = 20 * 228 + 20;
  waterBuildingUpdateMap(context, state, grids, dock, 0, true);
  assert.equal(grids.images[tile], base(546) + 1);
  waterBuildingUpdateMap(context, { ...state, sweepCountdown: 1, sweepTotal: 500 }, grids, dock, 0, true);
  const passed = sweepHasPassed({ countdown: 1, start: 500 }, dock.x);
  assert.equal(passed, true);
  assert.equal(grids.images[tile], base(729) + 1);
  waterBuildingUpdateMap(context, state, grids, dock, 0);
  assert.equal(grids.images[tile], base(524) + 1);
});
