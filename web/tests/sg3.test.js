// Tests for the .sg3 / .555 reader against the real game files (skipped when the game is not installed).
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSg3, decodeSg3Image, pixelFileName, SG3_KIND } from "../js/assets/sg3.js";

const SG3_NAME = "Pharaoh_General.sg3";
const sg3Buffer = gameFile(`Data/${SG3_NAME}`);
const pixelBuffer = gameFile("Data/Pharaoh_General.555");
const available = sg3Buffer !== null && pixelBuffer !== null;
const skip = available ? false : "game files not found";

/** Counts pixels whose alpha channel is opaque in an RGBA buffer. */
function countOpaque(data) {
  let opaque = 0;
  for (let alpha = 3; alpha < data.length; alpha += 4) {
    if (data[alpha] === 255) opaque++;
  }
  return opaque;
}

/** Returns the index of the first image of a kind, or -1 when none exists. */
function findImage(sg3, predicate) {
  return sg3.images.findIndex(predicate);
}

test("parses the metadata of Pharaoh_General.sg3", { skip }, () => {
  const sg3 = parseSg3(sg3Buffer);
  assert.equal(sg3.images.length, 2746);
  assert.equal(sg3.bitmaps.length, 18);
  assert.equal(sg3.bitmaps[0].name, "system.bmp");
  assert.ok(sg3.groups.length > 0);
  for (const image of sg3.images.slice(0, 50)) {
    assert.ok(Object.values(SG3_KIND).includes(image.kind));
    assert.equal(typeof image.animation.sprites, "number");
  }
});

test("decodes a plain raw image", { skip }, () => {
  const sg3 = parseSg3(sg3Buffer);
  const index = findImage(sg3, (image) => image.kind === SG3_KIND.plain && !image.isExternal);
  assert.ok(index >= 0, "a plain image exists");
  const { width, height, data } = decodeSg3Image(sg3, index, pixelBuffer);
  assert.equal(width, sg3.images[index].width);
  assert.equal(height, sg3.images[index].height);
  assert.equal(data.length, width * height * 4);
  assert.ok(countOpaque(data) > 0, "some pixels are opaque");
});

test("decodes a run-length compressed image", { skip }, () => {
  const sg3 = parseSg3(sg3Buffer);
  const index = findImage(sg3, (image) => image.kind === SG3_KIND.compressed && !image.isExternal);
  assert.ok(index >= 0, "a compressed image exists");
  const { width, height, data } = decodeSg3Image(sg3, index, pixelBuffer);
  assert.equal(width, sg3.images[index].width);
  assert.equal(height, sg3.images[index].height);
  assert.ok(countOpaque(data) > 0, "some pixels are opaque");
});

test("decodes an isometric tile with its diamond top", { skip }, () => {
  const sg3 = parseSg3(sg3Buffer);
  const index = findImage(sg3, (image) => image.kind === SG3_KIND.isometric && !image.isExternal);
  assert.ok(index >= 0, "an isometric image exists");
  const { width, height, data } = decodeSg3Image(sg3, index, pixelBuffer);
  assert.equal(width, 58);
  assert.equal(height, sg3.images[index].height);
  assert.ok(countOpaque(data) > 0, "some pixels are opaque");
});

test("decodes a packed terrain diamond", { skip }, () => {
  const sg3 = parseSg3(sg3Buffer);
  const index = findImage(sg3, (image) => image.kind === SG3_KIND.diamond);
  assert.ok(index >= 0, "a diamond image exists");
  const { width, height, data } = decodeSg3Image(sg3, index, pixelBuffer);
  assert.equal(width, 58);
  assert.equal(height, 30);
  assert.ok(countOpaque(data) > 0, "some pixels are opaque");
});

test("resolves the pixel file names of internal and external images", { skip }, () => {
  const sg3 = parseSg3(sg3Buffer);
  const internal = findImage(sg3, (image) => !image.isExternal);
  assert.equal(pixelFileName(sg3, internal, `C:\\game\\Data\\${SG3_NAME}`), "Pharaoh_General.555");
  const external = findImage(sg3, (image) => image.isExternal);
  if (external >= 0) {
    const bitmap = sg3.bitmaps[sg3.images[external].bitmapId].name;
    assert.match(pixelFileName(sg3, external, SG3_NAME), /\.555$/);
    assert.equal(pixelFileName(sg3, external, SG3_NAME), bitmap.replace(/\.[^.]+$/, ".555"));
  }
});

test("a linked image is mirrored one column to the right, as the native mirrored blit", () => {
  const plain = { width: 2, height: 1, offset: 1, kind: SG3_KIND.plain, isExternal: false, hasLinkedVariant: false, linkedImageOffset: 0 };
  const sg3 = { images: [plain, { ...plain, hasLinkedVariant: true, linkedImageOffset: -1 }] };
  const pixels = new Uint8Array([31, 0, 0, 0, 0, 0]);
  const source = decodeSg3Image(sg3, 0, pixels.buffer);
  const mirrored = decodeSg3Image(sg3, 1, pixels.buffer);
  const pixel = (image, x) => [...image.data.slice(x * 4, x * 4 + 4)];
  assert.equal(mirrored.width, 3);
  assert.deepEqual(pixel(mirrored, 0), [0, 0, 0, 0]);
  assert.deepEqual(pixel(mirrored, 2), pixel(source, 0));
  assert.deepEqual(pixel(mirrored, 1), pixel(source, 1));
});

test("a terrain diamond is one diamond high whatever its record says", { skip }, () => {
  const sg3 = parseSg3(sg3Buffer);
  // The ground of an empty storage room is such an image: its record holds 41 rows for a diamond of 30.
  const index = findImage(sg3, (image) => image.kind === SG3_KIND.diamond && image.height !== 30);
  assert.ok(index >= 0, "an image with a wrong height exists");
  assert.equal(decodeSg3Image(sg3, index, pixelBuffer).height, 30);
});
