/** Tests of the "@G" pictures inside the message texts (ui/inlinePictures.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { installDomStub, stubContext } from "./domStub.js";
import { INLINE_PICTURE_GROUP, inlinePictureLeft, inlinePictures } from "../js/ui/inlinePictures.js";

installDomStub();
/** Image that loads at once with a fixed size. */
globalThis.Image = class {
  naturalWidth = 398;
  naturalHeight = 277;
  set src(_url) { queueMicrotask(() => this.onload()); }
};

/** Context whose picture group starts at image 20 of one library. */
const context = () => stubContext({
  imageTags: Array.from({ length: INLINE_PICTURE_GROUP }, () => ({ library: "Pictures", imageIndex: 20 })),
  runtimeImages: [{ name: "Pictures", skip: 0, count: 200, first: 100, last: 299 }],
  sprites: { imageUrl: async (library, index) => `${library}/${index}` },
});

test("a text's pictures are counted from 1 in the picture group and loaded once each", async () => {
  const pictures = await inlinePictures(context(), "one @G56 two @G3 three @G56");
  assert.deepEqual([...pictures], [
    [56, { url: "Pictures/75", width: 398, height: 277 }],
    [3, { url: "Pictures/22", width: 398, height: 277 }],
  ]);
});

test("a picture the libraries lack is null", async () => {
  const missing = { ...context(), imageTags: [] };
  assert.deepEqual([...await inlinePictures(missing, "@G5 text")], [[5, null]]);
});

test("a picture is centred in the text frame less 4 pixels", () => {
  assert.equal(inlinePictureLeft(35, 398), 75);
  assert.equal(inlinePictureLeft(36, 323), 120);
});
