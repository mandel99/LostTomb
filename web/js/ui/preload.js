/**
 * Prepares the interface pictures during the sprite loading stage of start-up, so the first opening of a
 * menu window does not wait for its glyphs, frame tiles, buttons and background to be decoded. The
 * original holds every image in memory once loading ends; this brings the web port close to that.
 */
import { locateTagImage } from "../core/startup.js";
import { FONT_GLYPHS, GameFont } from "./gameFont.js";
import { MENU_LIBRARY, MenuImage } from "./menuImages.js";

/** Image tags of the frames, labels and buttons, with the number of images each one draws from. */
const INTERFACE_TAGS = Object.freeze([
  { tag: 401, count: 144 }, // outer panel tiles
  { tag: 402, count: 49 }, // inner panel tiles
  { tag: 284, count: 52 }, // large and small labels
  { tag: 443, count: 16 }, // button borders
  { tag: 365, count: 6 }, // accept and cancel buttons
  { tag: 461, count: 2 }, // start arrow
  { tag: 481, count: 2 }, // difficulty arrows
  { tag: 285, count: 2 },
]);

/** Menu backgrounds in the order the player usually reaches them. */
const BACKGROUNDS = Object.freeze([
  MenuImage.Logo,
  MenuImage.FrontMenu,
  MenuImage.PlayerSelection,
  MenuImage.FamilyMenu,
  MenuImage.Options,
  MenuImage.BriefingPicture,
  MenuImage.BriefingBackdrop,
  MenuImage.MissionBackdrop,
  MenuImage.MessagePicture,
]);

/** Decodes images of one tag at the given offsets; images the tag does not have are skipped. */
async function decodeTag(context, tag, offsets) {
  const start = locateTagImage(context.imageTags, tag);
  if (!start) return;
  await Promise.all(offsets.map((offset) => context.sprites.decode(start.library, start.imageIndex + offset).catch(() => null)));
}

/** Offsets 0 to `count - 1`. */
function range(count) {
  return Array.from({ length: count }, (_, offset) => offset);
}

/** Builds and decodes a menu background, so showing it later only swaps a ready picture. */
async function prepareBackground(context, { library = MENU_LIBRARY, group, offset = 0 }) {
  const url = await context.sprites.groupUrl(library, group, offset).catch(() => null);
  if (!url) return;
  const picture = new Image();
  picture.src = url;
  await picture.decode().catch(() => null);
}

/**
 * Decodes the font glyphs, interface tiles and menu backgrounds of the loaded sprite libraries.
 * Failures are ignored: anything not prepared here still loads when it is first shown.
 */
export async function preloadInterface(context) {
  const glyphOffsets = FONT_GLYPHS.map((glyph) => glyph - 1);
  await Promise.all(Object.values(GameFont).map((tag) => decodeTag(context, tag, glyphOffsets)));
  await Promise.all(INTERFACE_TAGS.map(({ tag, count }) => decodeTag(context, tag, range(count))));
  for (const image of BACKGROUNDS) await prepareBackground(context, image);
}
