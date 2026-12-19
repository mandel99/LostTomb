// Tests for the DOM-free parts of start-up: step order, intro choice, runtime image table and brace-row tables.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  STARTUP_STEPS,
  SPRITE_LIBRARIES,
  introVideoPath,
  findIntroVideo,
  appendRuntimeImage,
  locateRuntimeImage,
  parseBraceRows,
} from "../js/core/startup.js";

/** Fake sg3 library with `count` images and an optional first bitmap name. */
function fakeLibrary(count, firstBitmap = "") {
  return { bitmaps: firstBitmap ? [{ index: 0, name: firstBitmap }] : [], images: Array.from({ length: count }) };
}

/** Fake game folder that only knows the given relative paths. */
function fakeFolder(files) {
  return { has: async (path) => files.includes(path) };
}

test("start-up steps run in the native order and cover every sprite library once", () => {
  const ids = STARTUP_STEPS.map((step) => step.id);
  assert.deepEqual(ids.slice(0, 4), ["settings", "texts", "mapInfo", "folders"]);
  assert.deepEqual(ids.slice(4, 9), ["sprites0", "sprites1", "sprites2", "sprites3", "spritesAll"]);
  assert.deepEqual(ids.slice(9), [
    "buildingModel", "figureModel", "taxModel", "campaign", "trade", "reasons", "events", "music",
  ]);
  const libraries = STARTUP_STEPS.flatMap((step) => step.libraries ?? []);
  assert.deepEqual(libraries, SPRITE_LIBRARIES.map((_, index) => index));
});

test("loading stages use the status lines 7 to 11 and the stage pictures 0 to 3", () => {
  const sprite = STARTUP_STEPS.filter((step) => step.stage !== undefined);
  assert.deepEqual(sprite.map((step) => step.textEntry), [7, 8, 9, 10, 11]);
  assert.deepEqual(sprite.map((step) => step.stage), [0, 1, 2, 3, 3]);
  assert.equal(STARTUP_STEPS.find((step) => step.id === "spritesAll").background, true);
});

test("intro movie: low below 233 pixels, high otherwise", () => {
  assert.equal(introVideoPath(null, 232), "BINKS/low/intro.bik");
  assert.equal(introVideoPath(null, 480), "BINKS/High/Intro_big.bik");
  assert.equal(introVideoPath(null, 233), "BINKS/High/Intro_big.bik");
  assert.equal(introVideoPath({ difficulty: 0 }, 1080), "BINKS/High/Intro_big.bik");
});

test("intro movie: the .mp4 beside the .bik is used, and a missing one skips the intro", async () => {
  assert.equal(await findIntroVideo(fakeFolder(["BINKS/High/Intro_big.mp4"]), 1080), "BINKS/High/Intro_big.mp4");
  assert.equal(await findIntroVideo(fakeFolder(["BINKS/High/Intro_big.bik"]), 1080), null);
  assert.equal(await findIntroVideo(fakeFolder([]), 480), null);
});

test("runtime image table: library image ids accumulate, system bitmaps are skipped after library 0", () => {
  let table = [];
  table = appendRuntimeImage(table, "Pharaoh_Unloaded", fakeLibrary(600, "C3title.bmp"));
  table = appendRuntimeImage(table, "SprMain", fakeLibrary(250, "system.bmp"));
  table = appendRuntimeImage(table, "Hyksos", null);
  assert.deepEqual(table.map((entry) => [entry.first, entry.count]), [[1, 600], [601, 50], [651, 0]]);

  // Runtime 509 is Load1 in library 0 (no skip): sg3 image index 508.
  assert.deepEqual(locateRuntimeImage(table, 509), { library: "Pharaoh_Unloaded", imageIndex: 508 });
  // Runtime 601 is the first image of SprMain, after its 200 system images.
  assert.deepEqual(locateRuntimeImage(table, 601), { library: "SprMain", imageIndex: 200 });
  assert.equal(locateRuntimeImage(table, 700), null);
});

test("brace rows: values between braces, one row per line, comments skipped", () => {
  const text = [
    ";TAX RATE AND CITY WIDE TAX COVERAGE",
    "0%,{,3,3,3,}",
    "1%,{,3,2,2,}",
    "no braces here",
    "2%,{,-1,0,}",
  ].join("\r\n");
  const rows = parseBraceRows(new TextEncoder().encode(text));
  assert.deepEqual(rows, [[3, 3, 3], [3, 2, 2], [-1, 0]]);
});

test("image tags follow loaded groups past the system images", async () => {
  const { appendImageTags, locateTagImage } = await import("../js/core/startup.js");
  const tags = [];
  appendImageTags(tags, "first", { groups: [{ group: 2, firstImage: 5 }, { group: 1, firstImage: 1 }] }, 0);
  appendImageTags(tags, "second", { groups: [{ group: 0, firstImage: 1 }, { group: 1, firstImage: 201 }, { group: 2, firstImage: 210 }] }, 200);
  appendImageTags(tags, "missing", null, 0);
  assert.deepEqual(tags.map((t) => `${t.library}#${t.imageIndex}`), ["first#0", "first#4", "second#200", "second#209"]);
  assert.deepEqual(locateTagImage(tags, 4, 2), { library: "second", imageIndex: 211 });
  assert.equal(locateTagImage(tags, 9), null);
});

test("the loading background comes from the expansion library", async () => {
  const { locateLoadingBackground } = await import("../js/core/startup.js");
  const table = [{ name: "Pharaoh_Unloaded", first: 1, count: 900, last: 900, skip: 0 }, { name: "expansion", first: 901, count: 700, last: 1600, skip: 200 }];
  assert.deepEqual(locateLoadingBackground(table), { library: "expansion", imageIndex: 899 });
  assert.equal(locateLoadingBackground([{ name: "expansion", first: 1, count: 10, last: 10, skip: 200 }]), null);
});
