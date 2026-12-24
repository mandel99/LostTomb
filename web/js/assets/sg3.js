/**
 * Reader for the .sg3 sprite metadata files and the matching .555 RGB555 pixel files.
 * Decodes plain, run-length compressed and isometric images into RGBA pixels.
 */

import { BinaryReader, decodeCString } from "./binaryReader.js";

/** Layout constants of the .sg3 metadata file. */
const SG3_VERSION_OFFSET = 0;
const SG3_IMAGE_COUNT_OFFSET = 16;
const SG3_BITMAP_COUNT_OFFSET = 20;
const SG3_GROUP_COUNT = 300;
const SG3_GROUP_TABLE_OFFSET = 80;
const SG3_BITMAP_SLOT_COUNT = 200;
const SG3_BITMAP_TABLE_OFFSET = 680;
const SG3_BITMAP_NAME_BYTES = 200;
const SG3_IMAGE_RECORD_BYTES = 64;
const SG3_UNUSED_IMAGE_OFFSET = SG3_BITMAP_TABLE_OFFSET + SG3_BITMAP_SLOT_COUNT * SG3_BITMAP_NAME_BYTES;
const SG3_IMAGE_TABLE_OFFSET = SG3_UNUSED_IMAGE_OFFSET + SG3_IMAGE_RECORD_BYTES;

/** Field offsets inside one 64-byte image record. */
const RECORD = Object.freeze({
  pixelOffset: 0,
  pixelBytes: 4,
  isometricTopBytes: 8,
  libraryIndex: 12,
  linkedImageOffset: 16,
  width: 20,
  height: 22,
  tagId: 28,
  animationFrames: 30,
  animationSpriteOffsetX: 34,
  animationSpriteOffsetY: 36,
  animationCanReverse: 48,
  drawType: 50,
  isCompressed: 51,
  isExternal: 52,
  hasIsometricTop: 53,
  bitmapId: 56,
  animationSpeedId: 58,
  hasLinkedVariant: 62,
});

/** Draw type value of isometric terrain tiles. */
const DRAW_TYPE_ISOMETRIC = 30;
/** Only the 58-pixel-wide terrain diamond is decoded; other widths are footprints. */
const DIAMOND_WIDTH = 58;
const DIAMOND_HEIGHT = 30;
/** Rows of the diamond's upper half; the lower half mirrors it. */
/** Diamond rows of one terrain tile; a footprint of n tiles has 30 * n rows. */
const DIAMOND_ROWS_PER_TILE = 30;
/** Pixels per footprint tile: a footprint of n tiles is 60 * n - 2 pixels wide. */
const FOOTPRINT_TILE_STEP = 60;
/** Layers of an isometric image: the whole image, only the diamond top, or only the run-length body. */
export const SG3_LAYER = Object.freeze({ full: "full", top: "top", body: "body" });

/** Raw RGB555 value that marks a transparent pixel in the source files. */
const TRANSPARENT_KEY = 63519;
/** Run-length token that skips transparent pixels instead of copying them. */
const RLE_SKIP_TOKEN = 255;
/** Bit mask and width of one RGB555 colour channel. */
const CHANNEL_MASK = 31;
const CHANNEL_BITS = 5;
const RED_SHIFT = 10;
const GREEN_SHIFT = 5;

/** Image kinds reported in `kind`. */
export const SG3_KIND = Object.freeze({
  plain: "plain",
  compressed: "compressed",
  isometric: "isometric",
  diamond: "diamond",
  footprint: "footprint",
});

/** Reads one 64-byte image record at a byte offset of the metadata file. */
function parseImageRecord(bytes, start, index) {
  const reader = new BinaryReader(bytes);
  const field = (offset) => reader.seek(start + offset);
  const u8 = (offset) => field(offset).u8();
  const u32 = (offset) => field(offset).u32();
  const i16 = (offset) => field(offset).i16();

  const width = i16(RECORD.width);
  const height = i16(RECORD.height);
  const drawType = u8(RECORD.drawType);
  const isCompressed = u8(RECORD.isCompressed) !== 0;
  const hasIsometricTop = u8(RECORD.hasIsometricTop) !== 0;
  return {
    index,
    bitmapId: u8(RECORD.bitmapId),
    offset: u32(RECORD.pixelOffset),
    dataLength: u32(RECORD.pixelBytes),
    isometricTopBytes: u32(RECORD.isometricTopBytes),
    /* Linked variant (ImageDraw.c): a nonzero flag draws the image `linkedImageOffset` places on, mirrored horizontally. */
    hasLinkedVariant: u8(RECORD.hasLinkedVariant) !== 0,
    linkedImageOffset: field(RECORD.linkedImageOffset).i32(),
    libraryIndex: u32(RECORD.libraryIndex),
    width,
    height,
    uncompressedLength: Math.max(0, width) * Math.max(0, height) * 2,
    type: drawType,
    kind: classifyImage(drawType, width, isCompressed, hasIsometricTop),
    isFullyCompressed: isCompressed,
    hasIsometricTop,
    isExternal: u8(RECORD.isExternal) !== 0,
    tagId: field(RECORD.tagId).u16(),
    animation: {
      sprites: i16(RECORD.animationFrames),
      speed: u8(RECORD.animationSpeedId),
      canReverse: u8(RECORD.animationCanReverse) !== 0,
      offsetX: i16(RECORD.animationSpriteOffsetX),
      offsetY: i16(RECORD.animationSpriteOffsetY),
    },
  };
}

/** Decides which decoder an image record needs from its draw type and flags. */
function classifyImage(drawType, width, isCompressed, hasIsometricTop) {
  if (drawType !== DRAW_TYPE_ISOMETRIC) return isCompressed ? SG3_KIND.compressed : SG3_KIND.plain;
  if (width !== DIAMOND_WIDTH) return SG3_KIND.footprint;
  return hasIsometricTop ? SG3_KIND.isometric : SG3_KIND.diamond;
}

/**
 * Parses an .sg3 metadata file into its version, bitmap names, sprite groups and image records.
 * Image indices are 0-based; the game's 1-based image ids are `index + 1`.
 */
export function parseSg3(arrayBuffer) {
  const bytes = new Uint8Array(arrayBuffer);
  if (bytes.byteLength < SG3_IMAGE_TABLE_OFFSET) {
    throw new RangeError("SG3 file is too short to hold its header");
  }
  const reader = new BinaryReader(bytes);
  const version = reader.seek(SG3_VERSION_OFFSET).u32();
  const imageCount = reader.seek(SG3_IMAGE_COUNT_OFFSET).u32();
  const bitmapCount = reader.seek(SG3_BITMAP_COUNT_OFFSET).u32();

  const bitmaps = [];
  for (let index = 0; index < bitmapCount; index++) {
    const start = SG3_BITMAP_TABLE_OFFSET + index * SG3_BITMAP_NAME_BYTES;
    const name = decodeCString(bytes.subarray(start, start + SG3_BITMAP_NAME_BYTES));
    bitmaps.push({ index, name });
  }

  const groups = [];
  for (let group = 0; group < SG3_GROUP_COUNT; group++) {
    const firstImage = reader.seek(SG3_GROUP_TABLE_OFFSET + group * 2).i16();
    if (firstImage > 0) groups.push({ group, firstImage });
  }

  const images = [];
  for (let index = 0; index < imageCount; index++) {
    const start = SG3_IMAGE_TABLE_OFFSET + index * SG3_IMAGE_RECORD_BYTES;
    images.push(parseImageRecord(bytes, start, index));
  }

  return { version, bitmaps, groups, images };
}

/** Converts a 5-bit colour channel to 8 bits by repeating its top bits in the low bits. */
function expandChannel(value) {
  return (value << (8 - CHANNEL_BITS)) | (value >> (2 * CHANNEL_BITS - 8));
}

/** Writes one RGB555 pixel as opaque RGBA into `out` at pixel index `pixelIndex`. */
function writeRgb555(out, pixelIndex, value) {
  const base = pixelIndex * 4;
  out[base] = expandChannel((value >> RED_SHIFT) & CHANNEL_MASK);
  out[base + 1] = expandChannel((value >> GREEN_SHIFT) & CHANNEL_MASK);
  out[base + 2] = expandChannel(value & CHANNEL_MASK);
  out[base + 3] = 255;
}

/** Reads a little-endian 16-bit pixel, failing when the pixel data is truncated. */
function readPixel(bytes, position) {
  if (position + 2 > bytes.byteLength) {
    throw new RangeError("SG3 pixel data is truncated");
  }
  return bytes[position] | (bytes[position + 1] << 8);
}

/** Decodes `width * height` raw RGB555 pixels, leaving keyed pixels transparent. */
function decodeRawInto(out, width, bytes, start, rows) {
  let position = start;
  for (let y = 0; y < rows; y++) {
    for (let x = 0; x < width; x++) {
      const value = readPixel(bytes, position);
      position += 2;
      if (value !== TRANSPARENT_KEY) writeRgb555(out, y * width + x, value);
    }
  }
  return position;
}

/**
 * Decodes run-length rows into `out`, starting at row `firstRow`; skip tokens keep pixels transparent.
 * Returns the byte position after the last consumed token.
 */
function decodeRleInto(out, width, bytes, start, rows, firstRow) {
  let position = start;
  for (let row = 0; row < rows; row++) {
    let x = 0;
    while (x < width) {
      if (position >= bytes.byteLength) {
        throw new RangeError("SG3 run-length data is truncated");
      }
      const token = bytes[position++];
      if (token === RLE_SKIP_TOKEN) {
        x += bytes[position++] ?? 0;
        continue;
      }
      for (let run = 0; run < token; run++) {
        const value = readPixel(bytes, position);
        position += 2;
        if (x < width) writeRgb555(out, (firstRow + row) * width + x, value);
        x++;
      }
    }
  }
  return position;
}

/**
 * Decodes a packed diamond of `rows` rows: rows widen by 4 pixels from 2 to 2 * rows - 2, then narrow again.
 * Returns the byte position after the last pixel.
 */
function decodeDiamondInto(out, width, bytes, start, rows) {
  let position = start;
  const diamondWidth = rows * 2 - 2;
  for (let row = 0; row < rows; row++) {
    const half = row < rows / 2 ? row : rows - 1 - row;
    const rowWidth = half * 4 + 2;
    const left = (diamondWidth - rowWidth) >> 1;
    for (let column = 0; column < rowWidth; column++) {
      const value = readPixel(bytes, position);
      position += 2;
      if (value !== TRANSPARENT_KEY) writeRgb555(out, row * width + left + column, value);
    }
  }
  return position;
}

/** Returns the byte offset of an image's pixels in its .555 file; external offsets are stored plus one. */
function imagePixelStart(image) {
  return image.isExternal ? Math.max(image.offset, 1) - 1 : image.offset;
}

/**
 * Decodes one image of a parsed .sg3 into RGBA pixels (the whole image).
 * `pixelData` is the .555 file holding the image (see `pixelFileName`).
 */
export function decodeSg3Image(sg3, imageIndex, pixelData) {
  return decodeSg3Layer(sg3, imageIndex, pixelData, SG3_LAYER.full);
}

/** Bytes of one packed terrain diamond (58 x 30 pixels, 900 of them stored). */
const DIAMOND_TILE_BYTES = 1800;

/**
 * Number of terrain tiles along one side of an isometric image `width` pixels wide (58 for one tile, then
 * 60 pixels more per tile: 118, 178, 238, 298, 358).
 * @param {number} width image width in pixels
 * @returns {number} tiles per side
 */
export function footprintTiles(width) {
  return Math.round((width + 2) / FOOTPRINT_TILE_STEP);
}

/**
 * Draws the footprint of an isometric image: its n x n terrain diamonds, stored one after another and laid
 * out diagonal by diagonal from the top tile (TerrainFootprintDraw in TerrainDiamond.c), into the bottom
 * 30 * n rows of the image.
 */
function decodeFootprintInto(out, width, height, bytes, start, tiles) {
  const firstRow = height - tiles * DIAMOND_ROWS_PER_TILE;
  let tile = 0;
  for (let diagonal = 0; diagonal < 2 * tiles - 1; diagonal++) {
    const count = diagonal < tiles ? diagonal + 1 : 2 * tiles - 1 - diagonal;
    const left = (tiles - 1) * (FOOTPRINT_TILE_STEP / 2) - (count - 1) * (FOOTPRINT_TILE_STEP / 2);
    for (let column = 0; column < count; column++, tile++) {
      const x = left + column * FOOTPRINT_TILE_STEP;
      const y = firstRow + diagonal * (DIAMOND_ROWS_PER_TILE / 2);
      decodeDiamondAt(out, width, bytes, start + tile * DIAMOND_TILE_BYTES, x, y);
    }
  }
}

/** Draws one packed 58 x 30 terrain diamond with its top-left corner at (x, y) of the image. */
function decodeDiamondAt(out, width, bytes, start, x, y) {
  let position = start;
  for (let row = 0; row < DIAMOND_HEIGHT; row++) {
    const half = row < DIAMOND_HEIGHT / 2 ? row : DIAMOND_HEIGHT - 1 - row;
    const rowWidth = half * 4 + 2;
    const left = (DIAMOND_WIDTH - rowWidth) >> 1;
    const outRow = y + row;
    for (let column = 0; column < rowWidth; column++) {
      const value = readPixel(bytes, position);
      position += 2;
      if (outRow >= 0 && value !== TRANSPARENT_KEY) writeRgb555(out, outRow * width + x + left + column, value);
    }
  }
}

/**
 * Decodes one layer of an isometric image (terrain or footprint kind): a packed diamond top, then a
 * run-length body that starts below the top. The native top pass draws the top again above neighbours.
 * A layer of an image without a separate top is null for the top layer; other kinds have only a full layer.
 * @param {object} sg3 parsed library from parseSg3
 * @param {number} imageIndex 0-based image index
 * @param {Uint8Array | ArrayBuffer} pixelData the .555 file holding the image
 * @param {string} layer one of SG3_LAYER
 * @returns {{width: number, height: number, data: Uint8ClampedArray} | null} RGBA pixels
 */
export function decodeSg3Layer(sg3, imageIndex, pixelData, layer = SG3_LAYER.full) {
  const image = sg3.images[imageIndex];
  if (!image) throw new RangeError(`SG3 image ${imageIndex} does not exist`);
  if (image.hasLinkedVariant) {
    // ImageDraw.c: the pixels come from the linked image and are drawn mirrored horizontally.
    const linked = decodeSg3Layer(sg3, imageIndex + image.linkedImageOffset, pixelData, layer);
    return linked ? mirrorHorizontally(linked) : null;
  }
  if (image.width <= 0 || image.height <= 0) {
    throw new RangeError(`SG3 image ${imageIndex} has no size`);
  }
  const bytes = pixelData instanceof ArrayBuffer ? new Uint8Array(pixelData) : pixelData;
  const { width } = image;
  // ImageDraw gives a 58-pixel isometric image without a top the height of one diamond, whatever its record says.
  const height = image.kind === SG3_KIND.diamond ? DIAMOND_HEIGHT : image.height;
  const start = imagePixelStart(image);
  const out = new Uint8ClampedArray(width * height * 4);

  // Isometric images (ImageDraw and ImageDrawIsometricTop): the footprint diamonds fill the bottom 30 * n
  // rows; the run-length top starts at the first row and covers the image down to the middle of the footprint.
  if (image.kind === SG3_KIND.isometric || image.kind === SG3_KIND.footprint) {
    const tiles = footprintTiles(width);
    if (layer !== SG3_LAYER.top) decodeFootprintInto(out, width, height, bytes, start, tiles);
    if (layer === SG3_LAYER.body) return { width, height, data: out };
    if (!image.hasIsometricTop) return layer === SG3_LAYER.top ? null : { width, height, data: out };
    const topRows = height - (tiles * DIAMOND_ROWS_PER_TILE) / 2 - 1;
    decodeRleInto(out, width, bytes, start + image.isometricTopBytes, topRows, 0);
    return { width, height, data: out };
  }
  if (layer === SG3_LAYER.top) return null;

  switch (image.kind) {
    case SG3_KIND.plain:
      decodeRawInto(out, width, bytes.subarray(start), 0, height);
      break;
    case SG3_KIND.compressed:
      decodeRleInto(out, width, bytes, start, height, 0);
      break;
    case SG3_KIND.diamond:
      decodeDiamondInto(out, width, bytes, start, DIAMOND_HEIGHT);
      break;
    default:
      throw new Error(`SG3 image ${imageIndex} has an unknown kind`);
  }
  return { width, height, data: out };
}

/**
 * Flips decoded RGBA pixels left to right as the native mirrored blit draws them (ImageBlitCompressedMirrored): each row
 * starts one pixel right of the image, so the result is one column wider and its first column stays empty.
 * @param {{width: number, height: number, data: Uint8ClampedArray}} image decoded image
 * @returns {{width: number, height: number, data: Uint8ClampedArray}} the mirrored image
 */
function mirrorHorizontally(image) {
  const { width, height, data } = image;
  const from = new Uint32Array(data.buffer, data.byteOffset, width * height);
  const wide = width + 1;
  const to = new Uint32Array(wide * height);
  for (let row = 0; row < height; row++) {
    for (let x = 0; x < width; x++) to[row * wide + width - x] = from[row * width + x];
  }
  return { width: wide, height, data: new Uint8ClampedArray(to.buffer) };
}

/** Replaces the extension of a file name (or appends it) with `.555`. */
function withPixelExtension(fileName) {
  const dot = fileName.lastIndexOf(".");
  const stem = dot > 0 ? fileName.slice(0, dot) : fileName;
  return `${stem}.555`;
}

/**
 * Returns the .555 file name holding an image's pixels: the .sg3's own base name,
 * or the bitmap named by the image for external images.
 */
export function pixelFileName(sg3, imageIndex, sg3FileName) {
  const image = sg3.images[imageIndex];
  if (!image) throw new RangeError(`SG3 image ${imageIndex} does not exist`);
  if (image.isExternal) {
    const bitmap = sg3.bitmaps[image.bitmapId];
    if (!bitmap) throw new RangeError(`SG3 image ${imageIndex} names a missing bitmap`);
    return withPixelExtension(bitmap.name);
  }
  const baseName = sg3FileName.split(/[\\/]/).pop();
  return withPixelExtension(baseName);
}
