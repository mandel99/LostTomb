/**
 * Bink (BIKf) video decoder: bundle bitstream, block decoding, integer IDCT,
 * static reference tables and YUV to RGBA conversion.
 *
 * Port of the C# BinkVideoDecoder, BinkReferenceData and BinkVideoTransforms.
 * Integer math follows C# int semantics: 32-bit wrap (Math.imul), arithmetic
 * right shifts (>>) and byte casts (& 0xff) where the original casts to byte.
 */

import { BitReaderLE } from "./bitReader.js";

/* ----- Parameter bundles ----- */
const PARAM_BLOCK_TYPES = 0;
const PARAM_SUB_BLOCK_TYPES = 1;
const PARAM_COLORS = 2;
const PARAM_PATTERN = 3;
const PARAM_X_OFF = 4;
const PARAM_Y_OFF = 5;
const PARAM_INTRA_DC = 6;
const PARAM_INTER_DC = 7;
const PARAM_RUN = 8;
const PARAM_COUNT = 9;

/* ----- Block type codes ----- */
const SKIP_BLOCK = 0;
const SCALED_BLOCK = 1;
const MOTION_BLOCK = 2;
const RUN_BLOCK = 3;
const RESIDUE_BLOCK = 4;
const INTRA_BLOCK = 5;
const FILL_BLOCK = 6;
const INTER_BLOCK = 7;
const PATTERN_BLOCK = 8;
const RAW_BLOCK = 9;

/* ----- Geometry ----- */
/** Edge length of a coded block in pixels. */
const BLOCK_SIZE = 8;
/** Pixels in a coded block. */
const BLOCK_AREA = BLOCK_SIZE * BLOCK_SIZE;
/** Edge length of a scaled (double) block in pixels. */
const SCALED_BLOCK_SIZE = 16;
/** Right shift that converts a pixel count into a block count (8 pixels per block). */
const BLOCK_SHIFT = 3;
/** Mask selecting the column of a pattern position inside a block. */
const BLOCK_COLUMN_MASK = 7;
/** Rows skipped at the end of each block row (stride * 7 plus the 8-row advance). */
const PLANE_LINE_CORRECTION = 7;
/** Bias added before the log2 that sizes bundle length fields. */
const LENGTH_BIAS = 511;
/** Pattern table row shift: scan index = row << PATTERN_ROW_SHIFT | column. */
const PATTERN_ROW_SHIFT = 6;
/** Number of entries in the run pattern table. */
const PATTERN_TABLE_SIZE = 1024;
/** Scan index at which a run block terminates its last pixel. */
const RUN_END = 63;
/** Run samples budgeted per block column when sizing the run bundle. */
const RUN_SAMPLES_PER_BLOCK = 48;

/* ----- Huffman codebooks ----- */
const HUFF_TREE_COUNT = 16;
const HUFF_SYMBOL_COUNT = 16;
const HUFF_MAX_CODE_LENGTH = 7;
const HUFF_LENGTH_STRIDE = HUFF_MAX_CODE_LENGTH + 1;
const HUFF_CODE_COUNT = 1 << HUFF_MAX_CODE_LENGTH;
/** Block-type symbols at or above this value encode a run. */
const BLOCK_TYPE_RLE_BASE = 12;
/** Run lengths selected by block-type run symbols 12..15. */
const BLOCK_TYPE_RLE_LENGTHS = [4, 8, 12, 32];
/** Number of colour high-nibble trees. */
const COLOR_TREE_COUNT = 16;
/** Bit widths of the Huffman tree selector and the tree header fields. */
const TREE_INDEX_BITS = 4;
const TREE_DEPTH_BITS = 2;
const TREE_LITERAL_LENGTH_BITS = 3;
const TREE_SYMBOL_BITS = 4;
const TREE_LAST_LENGTH_INDEX = 15;

/* ----- Bitstream field widths ----- */
const NIBBLE_BITS = 4;
const DC_SIGNED_BITS = 10;
const DC_UNSIGNED_BITS = 11;
const DC_DELTA_GROUP = 8;
const DELTA_SIZE_BITS = 4;
const QUANT_INDEX_BITS = 4;
const MASK_COUNT_BITS = 7;
const RESIDUE_BITS_BITS = 3;
const COEFF_LIST_SIZE = 128;
/** Index in the coefficient list where the fixed entries start. */
const COEFF_LIST_START = 64;
/** Residue and intra lists end after 68 and 70 entries respectively. */
const RESIDUE_LIST_END = 68;
const INTRA_LIST_END = 70;
/** Bit shift that divides a dequantized value by the quantizer scale. */
const DEQUANT_SHIFT = 11;
/** Mode values of the coefficient list entries. */
const COEFF_MODE_GROUP = 0;
const COEFF_MODE_SPLIT = 1;
const COEFF_MODE_SKIP = 2;
const COEFF_MODE_SINGLE = 3;
/** Coefficient-list step between consecutive DCT scan groups. */
const COEFF_GROUP_STEP = 4;
/** Number of scan groups in a sub-block split. */
const COEFF_SPLIT_END = 16;
/** Coefficients in one scan group. */
const COEFF_GROUP_WIDTH = 4;
/** Bit-plane mask bits used when dequantizing residues. */
const SIGN_ALL_BITS = -1;

/* ----- IDCT ----- */
const DCT_C0 = 2896;
const DCT_C1 = 2217;
const DCT_C2 = 3784;
const DCT_C3 = -5352;
const DCT_SHIFT = 11;
/** Unsigned-DC offset added before the row transform. */
const IDCT_DC_OFFSET = 0x7f;
/** Right shift that brings row-transform output to pixel range. */
const IDCT_PIXEL_SHIFT = 8;
/** Byte mask for C-style (byte) casts. */
const BYTE_MASK = 0xff;
/** Largest positive int32 value. */
const INT32_MAX = 0x7fffffff;
/** Mask of the three low bits (column inside an 8-pixel block). */
const LOW3_MASK = 0x7;

/** Yuv to RGB coefficients (fixed-point, 8 bit fraction). */
const YUV_LUMA_SCALE = 298;
/** Blue gain applied to U. */
const YUV_BLUE_FROM_U = 516;
/** Green gain applied to U. */
const YUV_GREEN_FROM_U = 100;
/** Green gain applied to V. */
const YUV_GREEN_FROM_V = 208;
/** Red gain applied to V. */
const YUV_RED_FROM_V = 409;
const YUV_ROUNDING = 128;
const YUV_SHIFT = 8;
/** Luma offset (16) and chroma offset (128) of YUV studio range. */
const YUV_LUMA_OFFSET = 16;
const YUV_CHROMA_OFFSET = 128;
/** Opaque alpha value for RGBA output. */
const OPAQUE_ALPHA = 255;
/** Channels per RGBA pixel. */
const RGBA_CHANNELS = 4;

/** Packed base quantizer table (base-36 digits, column-major, four characters per value). */
const PACKED_BASE_QUANT = "11231143113210102232101034232322322312112211333332211010111110001223113211210010212110102323221222221100110032222111100011000000eyopuy4feb531jgwzmirsxwt3asvjj7r3sm2nm4jh8ulwin58cjwmrbnsfcb8mwje2b7yu6vk8fwwgbpezdvdpanec950snamd506soxoiyu5tyo3nse5lyha0qlpde7k5fr2lxpk6zrm67nd3c9t1dqhnc6n4gvhc3yvw4meg2fa83mxfva5w1az2t9fnkykiaj7wj3wpovhkgepdh5529kpareotlnzhvzr2evca6rayt5ulkq1sxt6a58x7mxg1xpjz2ogi6vom0m47tz5ftgr9aekmnura7g6c0w48u30wpasfmbljblwgxtlh8vguh077we04awyg6dtl5pzcczt3djwqhv557xe1y58ygdvvo0oh96usw9k9rl3pot";

/** Coefficient scan order (zig-zag positions to block indices). */
const EMBEDDED_SCAN = Int32Array.from([
  0, 1, 8, 9, 2, 3, 10, 11, 4, 5, 12, 13, 6, 7, 14, 15,
  20, 21, 28, 29, 22, 23, 30, 31, 16, 17, 24, 25, 32, 33, 40, 41,
  34, 35, 42, 43, 48, 49, 56, 57, 50, 51, 58, 59, 18, 19, 26, 27,
  36, 37, 44, 45, 38, 39, 46, 47, 52, 53, 60, 61, 54, 55, 62, 63
]);

/** Bit-pattern rows for run blocks (16 rows of 64 entries). */
const PATTERN_ROWS = [
  [0, 8, 16, 24, 32, 40, 48, 56, 57, 49, 41, 33, 25, 17, 9, 1, 2, 10, 18, 26, 34, 42, 50, 58, 59, 51, 43, 35, 27, 19, 11, 3, 4, 12, 20, 28, 36, 44, 52, 60, 61, 53, 45, 37, 29, 21, 13, 5, 6, 14, 22, 30, 38, 46, 54, 62, 63, 55, 47, 39, 31, 23, 15, 7],
  [59, 58, 57, 56, 48, 49, 50, 51, 43, 42, 41, 40, 32, 33, 34, 35, 27, 26, 25, 24, 16, 17, 18, 19, 11, 10, 9, 8, 0, 1, 2, 3, 4, 5, 6, 7, 15, 14, 13, 12, 20, 21, 22, 23, 31, 30, 29, 28, 36, 37, 38, 39, 47, 46, 45, 44, 52, 53, 54, 55, 63, 62, 61, 60],
  [25, 17, 18, 26, 27, 19, 11, 3, 2, 10, 9, 1, 0, 8, 16, 24, 32, 40, 48, 56, 57, 49, 41, 42, 50, 58, 59, 51, 43, 35, 34, 33, 29, 21, 22, 30, 31, 23, 15, 7, 6, 14, 13, 5, 4, 12, 20, 28, 36, 44, 52, 60, 61, 53, 45, 46, 54, 62, 63, 55, 47, 39, 38, 37],
  [3, 11, 2, 10, 1, 9, 0, 8, 16, 24, 17, 25, 18, 26, 19, 27, 35, 43, 34, 42, 33, 41, 32, 40, 48, 56, 49, 57, 50, 58, 51, 59, 60, 52, 61, 53, 62, 54, 63, 55, 47, 39, 46, 38, 45, 37, 44, 36, 28, 20, 29, 21, 30, 22, 31, 23, 15, 7, 14, 6, 13, 5, 12, 4],
  [24, 25, 16, 17, 8, 9, 0, 1, 2, 3, 10, 11, 18, 19, 26, 27, 28, 29, 20, 21, 12, 13, 4, 5, 6, 7, 14, 15, 22, 23, 30, 31, 39, 38, 47, 46, 55, 54, 63, 62, 61, 60, 53, 52, 45, 44, 37, 36, 35, 34, 43, 42, 51, 50, 59, 58, 57, 56, 49, 48, 41, 40, 33, 32],
  [0, 1, 2, 3, 8, 9, 10, 11, 16, 17, 18, 19, 24, 25, 26, 27, 32, 33, 34, 35, 40, 41, 42, 43, 48, 49, 50, 51, 56, 57, 58, 59, 4, 5, 6, 7, 12, 13, 14, 15, 20, 21, 22, 23, 28, 29, 30, 31, 36, 37, 38, 39, 44, 45, 46, 47, 52, 53, 54, 55, 60, 61, 62, 63],
  [6, 7, 15, 14, 13, 5, 12, 4, 3, 11, 2, 10, 9, 1, 0, 8, 16, 24, 17, 25, 18, 26, 19, 27, 20, 28, 21, 29, 22, 30, 23, 31, 39, 47, 38, 46, 37, 45, 36, 44, 35, 43, 34, 42, 33, 41, 32, 40, 49, 48, 56, 57, 58, 50, 59, 51, 60, 52, 61, 53, 54, 55, 63, 62],
  [0, 1, 2, 3, 4, 5, 6, 7, 15, 14, 13, 12, 11, 10, 9, 8, 16, 17, 18, 19, 20, 21, 22, 23, 31, 30, 29, 28, 27, 26, 25, 24, 32, 33, 34, 35, 36, 37, 38, 39, 47, 46, 45, 44, 43, 42, 41, 40, 48, 49, 50, 51, 52, 53, 54, 55, 63, 62, 61, 60, 59, 58, 57, 56],
  [0, 8, 9, 1, 2, 3, 11, 10, 18, 19, 27, 26, 25, 17, 16, 24, 32, 40, 41, 33, 34, 35, 43, 42, 50, 49, 48, 56, 57, 58, 59, 51, 52, 60, 61, 62, 63, 55, 54, 53, 45, 44, 36, 37, 38, 46, 47, 39, 31, 23, 22, 30, 29, 28, 20, 21, 13, 12, 4, 5, 6, 14, 15, 7],
  [24, 25, 16, 17, 8, 9, 0, 1, 2, 3, 10, 11, 18, 19, 26, 27, 28, 29, 20, 21, 12, 13, 4, 5, 6, 7, 14, 15, 22, 23, 30, 31, 38, 39, 46, 47, 54, 55, 62, 63, 60, 61, 52, 53, 44, 45, 36, 37, 34, 35, 42, 43, 50, 51, 58, 59, 56, 57, 48, 49, 40, 41, 32, 33],
  [0, 8, 1, 9, 2, 10, 3, 11, 19, 27, 18, 26, 17, 25, 16, 24, 32, 40, 33, 41, 34, 42, 35, 43, 51, 59, 50, 58, 49, 57, 48, 56, 60, 52, 61, 53, 62, 54, 63, 55, 47, 39, 46, 38, 45, 37, 44, 36, 31, 23, 30, 22, 29, 21, 28, 20, 12, 4, 13, 5, 14, 6, 15, 7],
  [0, 8, 16, 24, 25, 26, 27, 19, 11, 3, 2, 1, 9, 17, 18, 10, 4, 12, 20, 28, 29, 30, 31, 23, 15, 7, 6, 5, 13, 21, 22, 14, 36, 44, 52, 60, 61, 62, 63, 55, 47, 39, 38, 37, 45, 53, 54, 46, 32, 40, 48, 56, 57, 58, 59, 51, 43, 35, 34, 33, 41, 49, 50, 42],
  [0, 8, 9, 1, 2, 3, 11, 10, 19, 27, 26, 18, 17, 16, 24, 25, 33, 32, 40, 41, 42, 34, 35, 43, 51, 59, 58, 50, 49, 57, 56, 48, 52, 60, 61, 53, 54, 62, 63, 55, 47, 39, 38, 46, 45, 44, 36, 37, 29, 28, 20, 21, 22, 30, 31, 23, 14, 15, 7, 6, 5, 13, 12, 4],
  [24, 16, 8, 0, 1, 2, 3, 11, 19, 27, 26, 25, 17, 10, 9, 18, 28, 20, 12, 4, 5, 6, 7, 15, 23, 31, 30, 29, 21, 14, 13, 22, 60, 52, 44, 36, 37, 38, 39, 47, 55, 63, 62, 61, 53, 46, 45, 54, 56, 48, 40, 32, 33, 34, 35, 43, 51, 59, 58, 57, 49, 42, 41, 50],
  [0, 8, 9, 1, 2, 10, 18, 17, 16, 24, 25, 26, 27, 19, 11, 3, 7, 6, 14, 15, 23, 22, 21, 13, 5, 4, 12, 20, 28, 29, 30, 31, 63, 62, 54, 55, 47, 46, 45, 53, 61, 60, 52, 44, 36, 37, 38, 39, 56, 48, 49, 57, 58, 50, 42, 41, 40, 32, 33, 34, 35, 43, 51, 59],
  [0, 1, 8, 9, 16, 17, 24, 25, 32, 33, 40, 41, 48, 49, 56, 57, 58, 59, 50, 51, 42, 43, 34, 35, 26, 27, 18, 19, 10, 11, 2, 3, 4, 5, 12, 13, 20, 21, 28, 29, 36, 37, 44, 45, 52, 53, 60, 61, 62, 63, 54, 55, 46, 47, 38, 39, 30, 31, 22, 23, 14, 15, 6, 7]
];
const EMBEDDED_PATTERNS = Int32Array.from(PATTERN_ROWS.flat());

/**
 * Huffman code values per tree and symbol. Codes are stored LSB-first
 * because the bitstream is read least-significant bit first.
 */
const HUFF_CODE_BITS = [
  [ 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F ],
  [ 0x00, 0x01, 0x03, 0x05, 0x07, 0x09, 0x0B, 0x0D, 0x0F, 0x13, 0x15, 0x17, 0x19, 0x1B, 0x1D, 0x1F ],
  [ 0x00, 0x02, 0x01, 0x09, 0x05, 0x15, 0x0D, 0x1D, 0x03, 0x13, 0x0B, 0x1B, 0x07, 0x17, 0x0F, 0x1F ],
  [ 0x00, 0x02, 0x06, 0x01, 0x09, 0x05, 0x0D, 0x1D, 0x03, 0x13, 0x0B, 0x1B, 0x07, 0x17, 0x0F, 0x1F ],
  [ 0x00, 0x04, 0x02, 0x06, 0x01, 0x09, 0x05, 0x0D, 0x03, 0x13, 0x0B, 0x1B, 0x07, 0x17, 0x0F, 0x1F ],
  [ 0x00, 0x04, 0x02, 0x0A, 0x06, 0x0E, 0x01, 0x09, 0x05, 0x0D, 0x03, 0x0B, 0x07, 0x17, 0x0F, 0x1F ],
  [ 0x00, 0x02, 0x0A, 0x06, 0x0E, 0x01, 0x09, 0x05, 0x0D, 0x03, 0x0B, 0x1B, 0x07, 0x17, 0x0F, 0x1F ],
  [ 0x00, 0x01, 0x05, 0x03, 0x13, 0x0B, 0x1B, 0x3B, 0x07, 0x27, 0x17, 0x37, 0x0F, 0x2F, 0x1F, 0x3F ],
  [ 0x00, 0x01, 0x03, 0x13, 0x0B, 0x2B, 0x1B, 0x3B, 0x07, 0x27, 0x17, 0x37, 0x0F, 0x2F, 0x1F, 0x3F ],
  [ 0x00, 0x01, 0x05, 0x0D, 0x03, 0x13, 0x0B, 0x1B, 0x07, 0x27, 0x17, 0x37, 0x0F, 0x2F, 0x1F, 0x3F ],
  [ 0x00, 0x02, 0x01, 0x05, 0x0D, 0x03, 0x13, 0x0B, 0x1B, 0x07, 0x17, 0x37, 0x0F, 0x2F, 0x1F, 0x3F ],
  [ 0x00, 0x01, 0x09, 0x05, 0x0D, 0x03, 0x13, 0x0B, 0x1B, 0x07, 0x17, 0x37, 0x0F, 0x2F, 0x1F, 0x3F ],
  [ 0x00, 0x02, 0x01, 0x03, 0x13, 0x0B, 0x1B, 0x3B, 0x07, 0x27, 0x17, 0x37, 0x0F, 0x2F, 0x1F, 0x3F ],
  [ 0x00, 0x01, 0x05, 0x03, 0x07, 0x27, 0x17, 0x37, 0x0F, 0x4F, 0x2F, 0x6F, 0x1F, 0x5F, 0x3F, 0x7F ],
  [ 0x00, 0x01, 0x05, 0x03, 0x07, 0x17, 0x37, 0x77, 0x0F, 0x4F, 0x2F, 0x6F, 0x1F, 0x5F, 0x3F, 0x7F ],
  [ 0x00, 0x02, 0x01, 0x05, 0x03, 0x07, 0x27, 0x17, 0x37, 0x0F, 0x2F, 0x6F, 0x1F, 0x5F, 0x3F, 0x7F ]
];

/** Huffman code lengths in bits per tree and symbol. */
const HUFF_CODE_LENGTHS = [
  [ 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4 ],
  [ 1, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 ],
  [ 2, 2, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 ],
  [ 2, 3, 3, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 ],
  [ 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5 ],
  [ 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5 ],
  [ 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5 ],
  [ 1, 3, 3, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 ],
  [ 1, 2, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 ],
  [ 1, 3, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6 ],
  [ 2, 2, 3, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6 ],
  [ 1, 4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6 ],
  [ 2, 2, 2, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 ],
  [ 1, 3, 3, 3, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7 ],
  [ 1, 3, 3, 3, 5, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7 ],
  [ 2, 2, 3, 3, 3, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7 ]
];

/**
 * Rounds to the nearest integer, halves away from zero (C# MidpointRounding.AwayFromZero).
 * @param {number} value Value to round.
 * @returns {number} Rounded integer.
 */
function roundHalfAwayFromZero(value) {
  const truncated = Math.trunc(value);
  return Math.abs(value - truncated) >= 0.5 ? truncated + Math.sign(value) : truncated;
}

/**
 * Parses a base-36 digit string.
 * @param {string} text Digits 0-9 and a-z (case insensitive).
 * @returns {number} Parsed value.
 */
function parseBase36(text) {
  let value = 0;
  for (const character of text) {
    const c = character.toLowerCase();
    let digit;
    if (c >= "0" && c <= "9") {
      digit = c.charCodeAt(0) - "0".charCodeAt(0);
    } else if (c >= "a" && c <= "z") {
      digit = 10 + (c.charCodeAt(0) - "a".charCodeAt(0));
    } else {
      throw new Error(`Invalid base36 character: ${c}`);
    }
    value = value * 36 + digit;
    if (value > INT32_MAX) {
      throw new RangeError("Base36 value overflows int32.");
    }
  }
  return value;
}

/**
 * Unpacks the column-major base-36 table into integers.
 * @param {number} width Characters per value.
 * @param {string} packed Packed text.
 * @returns {number[]} Decoded values.
 */
function unpackValues(width, packed) {
  const len = Math.floor(packed.length / width);
  const values = new Array(len);
  for (let index = 0; index < len; index++) {
    let token = "";
    for (let i = 0; i < width; i++) {
      token += packed[i * len + index];
    }
    values[index] = parseBase36(token);
  }
  return values;
}

/**
 * Builds the intra and inter quantizer tables (16 levels x 64 coefficients).
 * @returns {{intra: Int32Array, inter: Int32Array}} Quantizer tables, row-major.
 */
function buildQuantTables() {
  const baseQuant = unpackValues(4, PACKED_BASE_QUANT);
  const factors = [
    1.0, 4.0 / 3.0, 5.0 / 3.0, 2.0,
    8.0 / 3.0, 7.0 / 2.0, 4.0, 5.0,
    6.0, 8.0, 12.0, 17.0,
    22.0, 28.0, 34.0, 44.0,
  ];
  const intra = new Int32Array(16 * BLOCK_AREA);
  const inter = new Int32Array(16 * BLOCK_AREA);
  for (let level = 0; level < 32; level++) {
    const target = level < 16 ? intra : inter;
    const targetRow = level & 15;
    const sourceOffset = level < 16 ? 0 : BLOCK_AREA;
    const factor = factors[level & 15];
    for (let i = 0; i < BLOCK_AREA; i++) {
      target[targetRow * BLOCK_AREA + i] = roundHalfAwayFromZero(baseQuant[sourceOffset + i] * factor);
    }
  }
  return { intra, inter };
}

const QUANT_TABLES = buildQuantTables();
/** Intra quantizer table, row-major [level][coefficient]. */
const INTRA_QUANT = QUANT_TABLES.intra;
/** Inter quantizer table, row-major [level][coefficient]. */
const INTER_QUANT = QUANT_TABLES.inter;

/**
 * Builds the Huffman symbol lookup: [tree][length][code] -> symbol index + 1 (0 = none).
 * @returns {Uint8Array} Flattened lookup table.
 */
function buildHuffmanSymbolLookup() {
  const lookup = new Uint8Array(HUFF_TREE_COUNT * HUFF_LENGTH_STRIDE * HUFF_CODE_COUNT);
  for (let treeIndex = 0; treeIndex < HUFF_TREE_COUNT; treeIndex++) {
    for (let symbolIndex = 0; symbolIndex < HUFF_SYMBOL_COUNT; symbolIndex++) {
      const length = HUFF_CODE_LENGTHS[treeIndex][symbolIndex];
      const code = HUFF_CODE_BITS[treeIndex][symbolIndex];
      lookup[huffLookupIndex(treeIndex, length, code)] = symbolIndex + 1;
    }
  }
  return lookup;
}

/**
 * Flattened index into the Huffman lookup.
 * @param {number} treeIndex Tree number.
 * @param {number} length Code length in bits.
 * @param {number} code Code value.
 * @returns {number} Index into the lookup array.
 */
function huffLookupIndex(treeIndex, length, code) {
  return (treeIndex * HUFF_LENGTH_STRIDE + length) * HUFF_CODE_COUNT + code;
}

/** Shared Huffman symbol lookup. */
const HUFF_SYMBOL_LOOKUP = buildHuffmanSymbolLookup();

/**
 * Reads a bit and returns -1 when it is set, 0 otherwise (C# sign mask).
 * @param {BitReaderLE} reader Source bitstream.
 * @returns {number} Sign mask.
 */
function readSignMask(reader) {
  return reader.readBit() ? SIGN_ALL_BITS : 0;
}

/**
 * Applies a sign mask to a magnitude: (value ^ sign) - sign.
 * @param {number} value Magnitude.
 * @param {number} sign Sign mask from readSignMask.
 * @returns {number} Signed value.
 */
function applySign(value, sign) {
  return (value ^ sign) - sign;
}

/**
 * Wraps an int to the signed 8-bit range (C# (sbyte) cast).
 * @param {number} value Integer.
 * @returns {number} Value in [-128, 127].
 */
function toSByte(value) {
  return (value << 24) >> 24;
}

/**
 * Clamps an integer to [min, max].
 * @param {number} value Value.
 * @param {number} min Lower bound.
 * @param {number} max Upper bound.
 * @returns {number} Clamped value.
 */
function clamp(value, min, max) {
  if (value < min) {
    return min;
  }
  if (value > max) {
    return max;
  }
  return value;
}

/**
 * Integer division rounding toward negative infinity.
 * @param {number} value Dividend.
 * @param {number} divisor Divisor (non-zero).
 * @returns {number} Floor of the quotient.
 */
function floorDiv(value, divisor) {
  let quotient = Math.trunc(value / divisor);
  const remainder = value % divisor;
  if (remainder !== 0 && (remainder < 0) !== (divisor < 0)) {
    quotient--;
  }
  return quotient;
}

/**
 * Floor of log2 for positive integers (C# IntLog2 used by the bundle length).
 * @param {number} value Positive integer.
 * @returns {number} Largest n with 2^n <= value.
 */
function intLog2Floor(value) {
  let result = 0;
  while (1 << (result + 1) <= value) {
    result++;
  }
  return result;
}

/**
 * Rounds up to a multiple of 8.
 * @param {number} value Value.
 * @returns {number} Aligned value.
 */
function align8(value) {
  return (value + 7) & ~7;
}

/**
 * Looks up a pattern-table entry for a run scan index.
 * @param {number} scanIndex Index into the 16 x 64 pattern table.
 * @returns {number} Pattern position (0 beyond the table).
 */
function patternAt(scanIndex) {
  return scanIndex < PATTERN_TABLE_SIZE ? EMBEDDED_PATTERNS[scanIndex] : 0;
}

/** Huffman tree: a symbol permutation chosen by the stream. */
class Tree {
  constructor() {
    /** @type {number} Codebook index into the static lookup. */
    this.treeIndex = 0;
    /** @type {Uint8Array} Symbols in code order. */
    this.symbols = new Uint8Array(HUFF_SYMBOL_COUNT);
  }
}

/** Parameter stream: decoded values for one row, consumed by GetValue. */
class Bundle {
  constructor() {
    /** @type {number} Bits used for the per-row element count. */
    this.lengthBits = 0;
    /** @type {Tree} */
    this.tree = new Tree();
    /** @type {number[]} */
    this.data = [];
    /** @type {number} */
    this.readIndex = 0;
    /** @type {boolean} */
    this.active = false;
  }

  /** Clears the stored values and re-arms the bundle for a new plane. */
  reset() {
    this.data.length = 0;
    this.readIndex = 0;
    this.active = true;
  }
}

/**
 * Merges two sorted halves of a Huffman tree permutation using one bit per step.
 * @param {BitReaderLE} reader Source bitstream.
 * @param {Uint8Array} destination Output symbols.
 * @param {number} destinationOffset Output start.
 * @param {Uint8Array} source Input symbols.
 * @param {number} sourceOffset Input start.
 * @param {number} size Length of each half.
 */
function mergeTreeHalves(reader, destination, destinationOffset, source, sourceOffset, size) {
  let leftOffset = sourceOffset;
  let rightOffset = sourceOffset + size;
  let left = size;
  let right = size;
  let writeOffset = destinationOffset;

  while (left > 0 && right > 0) {
    if (!reader.readBit()) {
      destination[writeOffset++] = source[leftOffset++];
      left--;
    } else {
      destination[writeOffset++] = source[rightOffset++];
      right--;
    }
  }

  while (left-- > 0) {
    destination[writeOffset++] = source[leftOffset++];
  }
  while (right-- > 0) {
    destination[writeOffset++] = source[rightOffset++];
  }
}

/** Decodes Bink BIKf video frames, keeping the reference planes between calls. */
export class BinkVideoDecoder {
  /**
   * @param {{width: number, height: number}} file Parsed header from parseBink.
   * @param {Uint8Array|null} [initialFrameData] Optional reference state (same size as the decoder state).
   */
  constructor(file, initialFrameData = null) {
    /** @type {number} */
    this.width = file.width;
    /** @type {number} */
    this.height = file.height;
    /** @type {number} */
    this.numPixels = this.width * this.height;
    /** @type {number} Samples in one chroma plane. */
    this.uvSize = ((this.width + 1) >> 1) * ((this.height + 1) >> 1);
    /** @type {Uint8Array} Reference planes: Y, then U, then V. */
    this.previousFrameData = new Uint8Array(this.numPixels + this.uvSize * 2);
    if (initialFrameData) {
      if (initialFrameData.length !== this.previousFrameData.length) {
        throw new RangeError("Initial frame state size does not match the decoder state size.");
      }
      this.previousFrameData.set(initialFrameData);
    }

    /** @type {Bundle[]} */
    this.bundles = Array.from({ length: PARAM_COUNT }, () => new Bundle());
    /** @type {Tree[]} */
    this.colorHighTrees = Array.from({ length: COLOR_TREE_COUNT }, () => new Tree());
    /** @type {Int32Array} */
    this.coeffIndex = new Int32Array(BLOCK_AREA);
    /** @type {Int32Array} */
    this.coeffList = new Int32Array(COEFF_LIST_SIZE);
    /** @type {Uint8Array} */
    this.modeList = new Uint8Array(COEFF_LIST_SIZE);
    /** @type {Uint8Array} */
    this.tempScalingBuffer = new Uint8Array(BLOCK_AREA);
    /** @type {Int32Array} */
    this.tempDctBuffer = new Int32Array(BLOCK_AREA);

    /** @type {Uint8Array} Plane currently being decoded. */
    this.planeData = new Uint8Array(0);
    /** @type {Uint8Array} Reference plane for the current plane. */
    this.previousPlaneData = new Uint8Array(0);
    this.planeDataOffset = 0;
    this.planeEndOffset = 0;
    this.stride = 0;
    this.colorLastValue = 0;
    this.currentPlaneWidth = 0;
    this.currentPlaneHeight = 0;
  }

  /**
   * Returns a copy of the current reference planes (for seeding another decoder).
   * @returns {Uint8Array} Copy of the reference state.
   */
  captureReferenceFrameData() {
    return this.previousFrameData.slice();
  }

  /**
   * Decodes one video packet.
   * @param {{video: Uint8Array}|Uint8Array} framePacket Frame packet from readFrame, or its video bytes.
   * @returns {{width: number, height: number, yuv: Uint8Array}} Planar YUV frame (Y, then U, then V).
   */
  decode(framePacket) {
    const payload = framePacket instanceof Uint8Array ? framePacket : framePacket.video;
    const chromaWidth = (this.width + 1) >> 1;
    const chromaHeight = (this.height + 1) >> 1;
    const yuv = this.previousFrameData.slice();
    const reader = new BitReaderLE(payload);

    this.decodePlane(reader, yuv, this.width, this.height, 0);
    if (reader.bitsRemaining >= 1) {
      this.decodePlane(reader, yuv, chromaWidth, chromaHeight, this.numPixels);
    }
    if (reader.bitsRemaining >= 1) {
      this.decodePlane(reader, yuv, chromaWidth, chromaHeight, this.numPixels + this.uvSize);
    }

    this.previousFrameData.set(yuv);
    return { width: this.width, height: this.height, yuv };
  }

  /**
   * Decodes one plane (Y, U or V) into frameData at planeOffset.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Uint8Array} frameData Output frame buffer.
   * @param {number} currentWidth Plane width in samples.
   * @param {number} currentHeight Plane height in samples.
   * @param {number} planeOffset Start of the plane in frameData.
   */
  decodePlane(reader, frameData, currentWidth, currentHeight, planeOffset) {
    const blockWidth = (currentWidth + BLOCK_SIZE - 1) >> BLOCK_SHIFT;
    const blockHeight = (currentHeight + BLOCK_SIZE - 1) >> BLOCK_SHIFT;
    const planeSize = currentWidth * currentHeight;

    this.planeData = frameData.slice(planeOffset, planeOffset + planeSize);
    this.previousPlaneData = this.previousFrameData.slice(planeOffset, planeOffset + planeSize);
    this.planeDataOffset = 0;
    this.planeEndOffset = planeSize;
    this.stride = currentWidth;
    this.currentPlaneWidth = currentWidth;
    this.currentPlaneHeight = currentHeight;

    this.initLengths(Math.max(currentWidth, BLOCK_SIZE), blockWidth);
    this.readPlaneTrees(reader);

    const blockLineIncrement = this.stride * PLANE_LINE_CORRECTION;
    let currentBlockY = 0;
    let currentPlanePtr = 0;
    const bundles = this.bundles;

    while (currentBlockY++ < blockHeight) {
      this.readBlockTypes(reader, bundles[PARAM_BLOCK_TYPES]);
      this.readBlockTypes(reader, bundles[PARAM_SUB_BLOCK_TYPES]);
      this.readColors(reader, bundles[PARAM_COLORS]);
      this.readPatterns(reader, bundles[PARAM_PATTERN]);
      this.readMotionValues(reader, bundles[PARAM_X_OFF]);
      this.readMotionValues(reader, bundles[PARAM_Y_OFF]);
      this.readDcs(reader, bundles[PARAM_INTRA_DC], false);
      this.readDcs(reader, bundles[PARAM_INTER_DC], true);
      this.readRuns(reader, bundles[PARAM_RUN]);

      let currentBlockX = 0;
      while (currentBlockX++ < blockWidth) {
        const blockType = this.getValue(PARAM_BLOCK_TYPES);
        switch (blockType) {
          case SKIP_BLOCK:
            break;
          case SCALED_BLOCK:
            if ((currentBlockY & 1) !== 0) {
              this.decodeScaledBlock(reader, currentPlanePtr);
            }
            currentBlockX++;
            currentPlanePtr += SCALED_BLOCK_SIZE;
            continue;
          case MOTION_BLOCK:
            this.decodeMotionBlock(currentPlanePtr);
            break;
          case RUN_BLOCK:
            this.decodeRunBlock(reader, this.planeData, currentPlanePtr, this.stride);
            break;
          case RESIDUE_BLOCK:
            this.decodeResidueBlock(reader, currentPlanePtr);
            break;
          case INTRA_BLOCK:
            this.decodeIntraBlock(reader, this.planeData, currentPlanePtr, this.stride);
            break;
          case FILL_BLOCK:
            this.decodeFillBlock(currentPlanePtr, BLOCK_SIZE);
            break;
          case INTER_BLOCK:
            this.decodeInterBlock(reader, currentPlanePtr);
            break;
          case PATTERN_BLOCK:
            this.decodePatternBlock(this.planeData, currentPlanePtr, this.stride);
            break;
          case RAW_BLOCK:
            this.decodeRawBlock(currentPlanePtr);
            break;
          default:
            throw new Error(`Invalid block type ${blockType}`);
        }
        currentPlanePtr += BLOCK_SIZE;
      }
      currentPlanePtr += blockLineIncrement;
    }

    reader.align32();
    frameData.set(this.planeData.subarray(0, planeSize), planeOffset);
  }

  /**
   * Motion block: copies an 8x8 area from the reference plane at a relative offset.
   * @param {number} destinationOffset Destination index in the plane.
   */
  decodeMotionBlock(destinationOffset) {
    const xOff = this.getValue(PARAM_X_OFF);
    const yOff = this.getValue(PARAM_Y_OFF);
    const sourceOffset = destinationOffset + xOff + yOff * this.stride;
    this.copyBlock(sourceOffset, destinationOffset);
  }

  /**
   * Run block: writes a scan-ordered run of colour values into a block.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Uint8Array} block Target buffer.
   * @param {number} offset Block origin in the target.
   * @param {number} blockStride Row stride of the target.
   */
  decodeRunBlock(reader, block, offset, blockStride) {
    let i = 0;
    let scanIndex = reader.readBits(NIBBLE_BITS) << PATTERN_ROW_SHIFT;
    do {
      const run = this.getValue(PARAM_RUN) + 1;
      i += run;

      if (reader.readBit()) {
        const value = this.getValue(PARAM_COLORS);
        for (let j = 0; j < run; j++) {
          const pos = patternAt(scanIndex++);
          this.writeBlockByte(block, offset + (pos >> BLOCK_SHIFT) * blockStride + (pos & BLOCK_COLUMN_MASK), value);
        }
      } else {
        for (let j = 0; j < run; j++) {
          const pos = patternAt(scanIndex++);
          this.writeBlockByte(block, offset + (pos >> BLOCK_SHIFT) * blockStride + (pos & BLOCK_COLUMN_MASK), this.getValue(PARAM_COLORS));
        }
      }
    } while (i < RUN_END);

    if (i === RUN_END) {
      const pos = patternAt(scanIndex);
      this.writeBlockByte(block, offset + (pos >> BLOCK_SHIFT) * blockStride + (pos & BLOCK_COLUMN_MASK), this.getValue(PARAM_COLORS));
    }
  }

  /**
   * Residue block: copies a reference block and adds a sparse DCT residue.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {number} destinationOffset Destination index in the plane.
   */
  decodeResidueBlock(reader, destinationOffset) {
    const xOff = this.getValue(PARAM_X_OFF);
    const yOff = this.getValue(PARAM_Y_OFF);
    const sourceOffset = destinationOffset + xOff + yOff * this.stride;
    this.tempDctBuffer.fill(0);
    this.readCoefficientsOrResidue(reader, this.tempDctBuffer, -1, false);
    this.copyBlock(sourceOffset, destinationOffset);
    addBlock8x8(this.tempDctBuffer, this.planeData, destinationOffset, this.stride);
  }

  /**
   * Intra block: DCT-coded block written directly into the target.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Uint8Array} block Target buffer.
   * @param {number} offset Block origin in the target.
   * @param {number} blockStride Row stride of the target.
   */
  decodeIntraBlock(reader, block, offset, blockStride) {
    const dct = this.tempDctBuffer;
    dct[0] = this.getValue(PARAM_INTRA_DC);
    dct.fill(0, 1);
    this.readCoefficientsOrResidue(reader, dct, 0, false);
    idctPut(dct, block, offset, blockStride);
  }

  /**
   * Fill block: writes one colour value over a square area.
   * @param {number} destinationOffset Destination index in the plane.
   * @param {number} size Edge length of the square.
   */
  decodeFillBlock(destinationOffset, size) {
    const value = this.getValue(PARAM_COLORS);
    for (let y = 0; y < size; y++) {
      const rowOffset = destinationOffset + y * this.stride;
      for (let x = 0; x < size; x++) {
        if (rowOffset + x < this.planeData.length) {
          this.writePlaneByte(rowOffset + x, value);
        }
      }
    }
  }

  /**
   * Inter block: motion-copied block plus a DCT residue.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {number} destinationOffset Destination index in the plane.
   */
  decodeInterBlock(reader, destinationOffset) {
    const xOff = this.getValue(PARAM_X_OFF);
    const yOff = this.getValue(PARAM_Y_OFF);
    const sourceOffset = destinationOffset + xOff + yOff * this.stride;
    this.copyBlock(sourceOffset, destinationOffset);
    const dct = this.tempDctBuffer;
    dct[0] = this.getValue(PARAM_INTER_DC);
    dct.fill(0, 1);
    this.readCoefficientsOrResidue(reader, dct, 0, true);
    idctAdd(dct, this.planeData, destinationOffset, this.stride);
  }

  /**
   * Pattern block: two colours selected per pixel by an 8x8 bit pattern.
   * @param {Uint8Array} block Target buffer.
   * @param {number} offset Block origin in the target.
   * @param {number} blockStride Row stride of the target.
   */
  decodePatternBlock(block, offset, blockStride) {
    const color0 = this.getValue(PARAM_COLORS);
    const color1 = this.getValue(PARAM_COLORS);
    for (let i = 0; i < BLOCK_SIZE; i++) {
      let value = this.getValue(PARAM_PATTERN);
      for (let j = 0; j < BLOCK_SIZE; j++) {
        this.writeBlockByte(block, offset + i * blockStride + j, (value & 1) === 0 ? color0 : color1);
        value >>= 1;
      }
    }
  }

  /**
   * Raw block: 64 literal colour values.
   * @param {number} destinationOffset Destination index in the plane.
   */
  decodeRawBlock(destinationOffset) {
    for (let y = 0; y < BLOCK_SIZE; y++) {
      const rowOffset = destinationOffset + y * this.stride;
      for (let x = 0; x < BLOCK_SIZE; x++) {
        this.writePlaneByte(rowOffset + x, this.getValue(PARAM_COLORS));
      }
    }
  }

  /**
   * Scaled block: a 16x16 area built from one 8x8 sub-block, doubled in both directions.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {number} destinationOffset Destination index in the plane.
   */
  decodeScaledBlock(reader, destinationOffset) {
    const subBlock = this.getValue(PARAM_SUB_BLOCK_TYPES);
    const temp = this.tempScalingBuffer;
    switch (subBlock) {
      case RAW_BLOCK:
        for (let i = 0; i < BLOCK_AREA; i++) {
          temp[i] = this.getValue(PARAM_COLORS);
        }
        break;
      case INTRA_BLOCK:
        this.decodeIntraBlock(reader, temp, 0, BLOCK_SIZE);
        break;
      case FILL_BLOCK:
        this.decodeFillBlock(destinationOffset, SCALED_BLOCK_SIZE);
        return;
      case RUN_BLOCK:
        this.decodeRunBlock(reader, temp, 0, BLOCK_SIZE);
        break;
      case PATTERN_BLOCK:
        this.decodePatternBlock(temp, 0, BLOCK_SIZE);
        break;
      default:
        throw new Error(`Invalid scaled sub-block type ${subBlock}`);
    }

    let sourceIndex = 0;
    let destinationLine = destinationOffset;
    const maxDestinationLine = destinationLine + this.stride * SCALED_BLOCK_SIZE;
    const lineIncrement = (this.stride << 1) - (SCALED_BLOCK_SIZE - 1);
    while (destinationLine < maxDestinationLine) {
      if (sourceIndex >= BLOCK_AREA) {
        throw new RangeError("Scaled block source index out of range.");
      }
      const value = temp[sourceIndex++];
      this.writePlaneByte(destinationLine, value);
      this.writePlaneByte(destinationLine + this.stride, value);
      destinationLine++;
      this.writePlaneByte(destinationLine, value);
      this.writePlaneByte(destinationLine + this.stride, value);
      destinationLine += (sourceIndex & LOW3_MASK) !== 0 ? 1 : lineIncrement;
    }
  }

  /**
   * Copies an 8x8 block from the reference plane with edge clamping.
   * @param {number} sourceOffset Source index in the reference plane.
   * @param {number} destinationOffset Destination index in the plane.
   */
  copyBlock(sourceOffset, destinationOffset) {
    if (sourceOffset === destinationOffset) {
      return;
    }

    const sourceBaseY = floorDiv(sourceOffset, this.stride);
    const sourceBaseX = sourceOffset - sourceBaseY * this.stride;
    let destinationRow = destinationOffset;
    for (let y = 0; y < BLOCK_SIZE; y++) {
      for (let x = 0; x < BLOCK_SIZE; x++) {
        const dstIndex = destinationRow + x;
        if (dstIndex < this.planeDataOffset || dstIndex >= this.planeEndOffset) {
          continue;
        }
        const srcX = clamp(sourceBaseX + x, 0, this.currentPlaneWidth - 1);
        const srcY = clamp(sourceBaseY + y, 0, this.currentPlaneHeight - 1);
        this.planeData[dstIndex] = this.previousPlaneData[srcY * this.stride + srcX];
      }
      destinationRow += this.stride;
    }
  }

  /**
   * Writes one byte of the current plane if it lies inside the plane bounds.
   * @param {number} index Plane index.
   * @param {number} value Colour value (masked to a byte).
   */
  writePlaneByte(index, value) {
    if (index >= this.planeDataOffset && index < this.planeEndOffset) {
      this.planeData[index] = value & BYTE_MASK;
    }
  }

  /**
   * Writes one byte into a block buffer; writes to the current plane use plane bounds.
   * @param {Uint8Array} block Target buffer.
   * @param {number} index Index in the target.
   * @param {number} value Colour value (masked to a byte).
   */
  writeBlockByte(block, index, value) {
    if (block === this.planeData) {
      this.writePlaneByte(index, value);
      return;
    }
    if (index >= 0 && index < block.length) {
      block[index] = value & BYTE_MASK;
    }
  }

  /**
   * Sets the element-count bit widths of every bundle for the plane geometry.
   * @param {number} currentWidth Plane width (at least 8).
   * @param {number} blockWidth Plane width in 8x8 blocks.
   */
  initLengths(currentWidth, blockWidth) {
    const alignedWidth = align8(currentWidth);
    const blockCount = alignedWidth >> BLOCK_SHIFT;
    const b = this.bundles;
    const lengthBits = (value) => intLog2Floor(value + LENGTH_BIAS) + 1;
    b[PARAM_BLOCK_TYPES].lengthBits = lengthBits(blockCount);
    b[PARAM_SUB_BLOCK_TYPES].lengthBits = lengthBits(blockCount >> 1);
    b[PARAM_COLORS].lengthBits = lengthBits(blockWidth * BLOCK_AREA);
    b[PARAM_PATTERN].lengthBits = lengthBits(blockWidth << BLOCK_SHIFT);
    b[PARAM_X_OFF].lengthBits = lengthBits(blockCount);
    b[PARAM_Y_OFF].lengthBits = lengthBits(blockCount);
    b[PARAM_INTRA_DC].lengthBits = lengthBits(blockCount);
    b[PARAM_INTER_DC].lengthBits = lengthBits(blockCount);
    b[PARAM_RUN].lengthBits = lengthBits(blockWidth * RUN_SAMPLES_PER_BLOCK);
  }

  /**
   * Reads the Huffman trees of the plane header and resets the bundles.
   * @param {BitReaderLE} reader Packet bitstream.
   */
  readPlaneTrees(reader) {
    for (let i = 0; i < PARAM_COUNT; i++) {
      if (i === PARAM_COLORS) {
        for (let treeIndex = 0; treeIndex < COLOR_TREE_COUNT; treeIndex++) {
          this.readTree(reader, this.colorHighTrees[treeIndex]);
        }
        this.colorLastValue = 0;
      }
      if (i !== PARAM_INTRA_DC && i !== PARAM_INTER_DC) {
        this.readTree(reader, this.bundles[i].tree);
      }
      this.bundles[i].reset();
    }
  }

  /**
   * Reads one Huffman tree definition (identity, explicit list, or merged permutation).
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Tree} tree Tree to fill.
   */
  readTree(reader, tree) {
    const treeIndex = reader.readBits(TREE_INDEX_BITS);
    tree.treeIndex = treeIndex;
    if (treeIndex === 0) {
      for (let i = 0; i < HUFF_SYMBOL_COUNT; i++) {
        tree.symbols[i] = i;
      }
      return;
    }

    if (reader.readBit()) {
      let len = reader.readBits(TREE_LITERAL_LENGTH_BITS);
      const used = new Array(HUFF_SYMBOL_COUNT).fill(false);
      for (let i = 0; i <= len; i++) {
        const symbol = reader.readBits(TREE_SYMBOL_BITS) & BYTE_MASK;
        tree.symbols[i] = symbol;
        used[symbol] = true;
      }
      for (let i = 0; i < HUFF_SYMBOL_COUNT && len < TREE_LAST_LENGTH_INDEX; i++) {
        if (!used[i]) {
          tree.symbols[++len] = i;
        }
      }
    } else {
      let current = new Uint8Array(HUFF_SYMBOL_COUNT);
      let next = new Uint8Array(HUFF_SYMBOL_COUNT);
      for (let i = 0; i < HUFF_SYMBOL_COUNT; i++) {
        current[i] = i;
      }

      const depth = reader.readBits(TREE_DEPTH_BITS);
      for (let i = 0; i <= depth; i++) {
        const size = 1 << i;
        for (let t = 0; t < HUFF_SYMBOL_COUNT; t += size << 1) {
          mergeTreeHalves(reader, next, t, current, t, size);
        }
        const swap = current;
        current = next;
        next = swap;
      }
      tree.symbols.set(current);
    }
  }

  /**
   * Reads the block type (or sub-block type) values of one row.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Bundle} bundle Destination bundle.
   */
  readBlockTypes(reader, bundle) {
    const count = this.beginBundleRead(reader, bundle);
    if (count <= 0) {
      return;
    }

    if (reader.readBit()) {
      const value = reader.readBits(NIBBLE_BITS);
      for (let i = 0; i < count; i++) {
        bundle.data.push(value);
      }
    } else {
      let last = 0;
      for (let i = 0; i < count; ) {
        const value = this.decodeHuff(reader, bundle.tree);
        if (value < BLOCK_TYPE_RLE_BASE) {
          last = value;
          bundle.data.push(value);
          i++;
        } else {
          const run = BLOCK_TYPE_RLE_LENGTHS[value - BLOCK_TYPE_RLE_BASE];
          for (let j = 0; j < run; j++) {
            bundle.data.push(last);
          }
          i += run;
        }
      }
    }
  }

  /**
   * Reads colour values (single-value run or per-element pairs of nibbles).
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Bundle} bundle Destination bundle.
   */
  readColors(reader, bundle) {
    const count = this.beginBundleRead(reader, bundle);
    if (count <= 0) {
      return;
    }

    const isRun = reader.readBit();
    let iterations = isRun ? 1 : count;
    do {
      const highValue = this.decodeHuff(reader, this.colorHighTrees[this.colorLastValue]);
      let value = this.decodeHuff(reader, bundle.tree) | (highValue << 4);
      this.colorLastValue = highValue;
      value = value > 127 ? 256 - value : value + 128;

      if (isRun) {
        for (let i = 0; i < count; i++) {
          bundle.data.push(value);
        }
      } else {
        bundle.data.push(value);
      }
    } while (--iterations > 0);
  }

  /**
   * Reads pattern bytes (two Huffman symbols per byte).
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Bundle} bundle Destination bundle.
   */
  readPatterns(reader, bundle) {
    const count = this.beginBundleRead(reader, bundle);
    if (count <= 0) {
      return;
    }
    for (let i = 0; i < count; i++) {
      const low = this.decodeHuff(reader, bundle.tree);
      const high = this.decodeHuff(reader, bundle.tree);
      bundle.data.push(low | (high << 4));
    }
  }

  /**
   * Reads signed motion vector components.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Bundle} bundle Destination bundle.
   */
  readMotionValues(reader, bundle) {
    const count = this.beginBundleRead(reader, bundle);
    if (count <= 0) {
      return;
    }

    if (reader.readBit()) {
      let value = reader.readBits(NIBBLE_BITS);
      if (value !== 0) {
        value = applySign(value, readSignMask(reader));
      }
      for (let i = 0; i < count; i++) {
        bundle.data.push(toSByte(value));
      }
    } else {
      for (let i = 0; i < count; i++) {
        let value = this.decodeHuff(reader, bundle.tree);
        if (value !== 0) {
          value = applySign(value, readSignMask(reader));
        }
        bundle.data.push(toSByte(value));
      }
    }
  }

  /**
   * Reads DC coefficients: a base value followed by 8-element delta groups.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Bundle} bundle Destination bundle.
   * @param {boolean} hasSign True when the base value is signed.
   */
  readDcs(reader, bundle, hasSign) {
    const count = this.beginBundleRead(reader, bundle);
    if (count <= 0) {
      return;
    }

    let value = reader.readBits(hasSign ? DC_SIGNED_BITS : DC_UNSIGNED_BITS);
    if (value !== 0 && hasSign) {
      value = applySign(value, readSignMask(reader));
    }

    bundle.data.push(value);
    let index = 1;
    while (index < count) {
      const len = Math.min(count - index, DC_DELTA_GROUP);
      const size = reader.readBits(DELTA_SIZE_BITS);
      if (size !== 0) {
        for (let j = 0; j < len; j++) {
          let delta = reader.readBits(size);
          if (delta !== 0) {
            delta = applySign(delta, readSignMask(reader));
          }
          value += delta;
          bundle.data.push(value);
        }
      } else {
        for (let j = 0; j < len; j++) {
          bundle.data.push(value);
        }
      }
      index += len;
    }
  }

  /**
   * Reads run lengths: one constant or Huffman-coded values.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Bundle} bundle Destination bundle.
   */
  readRuns(reader, bundle) {
    const count = this.beginBundleRead(reader, bundle);
    if (count <= 0) {
      return;
    }

    if (reader.readBit()) {
      const value = reader.readBits(NIBBLE_BITS);
      for (let i = 0; i < count; i++) {
        bundle.data.push(value);
      }
    } else {
      for (let i = 0; i < count; i++) {
        bundle.data.push(this.decodeHuff(reader, bundle.tree));
      }
    }
  }

  /**
   * Starts a bundle element run, reading its length when the previous run is consumed.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Bundle} bundle Bundle to read.
   * @returns {number} Element count (0 when no new run starts).
   */
  beginBundleRead(reader, bundle) {
    if (!bundle.active || bundle.data.length > bundle.readIndex) {
      return 0;
    }

    const count = reader.readBits(bundle.lengthBits);
    if (count === 0) {
      bundle.active = false;
      return 0;
    }
    return count;
  }

  /**
   * Takes the next decoded value from a bundle.
   * @param {number} source Bundle index.
   * @returns {number} Next value.
   */
  getValue(source) {
    const bundle = this.bundles[source];
    if (bundle.readIndex >= bundle.data.length) {
      throw new Error(`Bundle underflow for source ${source}`);
    }
    return bundle.data[bundle.readIndex++];
  }

  /**
   * Decodes one Huffman symbol using the tree's codebook.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Tree} tree Tree to use.
   * @returns {number} Decoded symbol.
   */
  decodeHuff(reader, tree) {
    let code = 0;
    for (let len = 1; len <= HUFF_MAX_CODE_LENGTH; len++) {
      code |= (reader.readBit() ? 1 : 0) << (len - 1);
      const symbolIndex = HUFF_SYMBOL_LOOKUP[huffLookupIndex(tree.treeIndex, len, code)] - 1;
      if (symbolIndex >= 0) {
        return tree.symbols[symbolIndex];
      }
    }
    throw new Error("Invalid Huffman code.");
  }

  /**
   * Reads and dequantizes a block of DCT coefficients or residue deltas.
   * @param {BitReaderLE} reader Packet bitstream.
   * @param {Int32Array} block Coefficient block (modified in place).
   * @param {number} quantStartIndex Negative for residue blocks; otherwise the DC slot (0).
   * @param {boolean} inter True to use the inter quantizer table.
   */
  readCoefficientsOrResidue(reader, block, quantStartIndex, inter) {
    const residue = quantStartIndex < 0;
    const { coeffList, modeList, coeffIndex } = this;
    let listStart = COEFF_LIST_START;
    let listEnd = residue ? RESIDUE_LIST_END : INTRA_LIST_END;
    let masksCount = 0;
    let coeffCount = 0;

    coeffList[64] = 4;
    coeffList[65] = 24;
    coeffList[66] = 44;
    modeList[64] = 0;
    modeList[65] = 0;
    modeList[66] = 0;
    if (residue) {
      masksCount = reader.readBits(MASK_COUNT_BITS);
      coeffList[67] = 0;
      modeList[67] = COEFF_MODE_SKIP;
    } else {
      coeffList[67] = 1;
      coeffList[68] = 2;
      coeffList[69] = 3;
      modeList[67] = COEFF_MODE_SINGLE;
      modeList[68] = COEFF_MODE_SINGLE;
      modeList[69] = COEFF_MODE_SINGLE;
    }

    let bits = residue ? 1 << reader.readBits(RESIDUE_BITS_BITS) : reader.readBits(NIBBLE_BITS) - 1;
    while (residue ? bits !== 0 : bits >= 0) {
      if (residue) {
        for (let i = 0; i < coeffCount; i++) {
          if (reader.readBit()) {
            const currentIndex = coeffIndex[i];
            const value = block[currentIndex];
            block[currentIndex] = value < 0 ? value - bits : value + bits;
            if (masksCount-- === 0) {
              return;
            }
          }
        }
      }

      let listPos = listStart;
      while (listPos < listEnd) {
        const coefficient = coeffList[listPos];
        const mode = modeList[listPos];
        if ((mode | coefficient) === 0 || !reader.readBit()) {
          listPos++;
          continue;
        }

        switch (mode) {
          case COEFF_MODE_GROUP:
          case COEFF_MODE_SKIP:
            if (mode === COEFF_MODE_GROUP) {
              coeffList[listPos] = coefficient + COEFF_GROUP_STEP;
              modeList[listPos] = COEFF_MODE_SPLIT;
            } else {
              coeffList[listPos] = 0;
              modeList[listPos++] = COEFF_MODE_GROUP;
            }

            for (let i = coefficient; i < coefficient + COEFF_GROUP_WIDTH; i++) {
              if (reader.readBit()) {
                coeffList[--listStart] = i;
                modeList[listStart] = COEFF_MODE_SINGLE;
              } else if (residue) {
                const offset = EMBEDDED_SCAN[i];
                coeffIndex[coeffCount++] = offset;
                block[offset] = reader.readBit() ? -bits : bits;
                if (masksCount-- === 0) {
                  return;
                }
              } else {
                const value = bits !== 0
                  ? applySign(reader.readBits(bits) | (1 << bits), readSignMask(reader))
                  : 1 - ((reader.readBit() ? 1 : 0) << 1);
                block[EMBEDDED_SCAN[i]] = value;
                coeffIndex[coeffCount++] = i;
              }
            }
            break;
          case COEFF_MODE_SPLIT:
            modeList[listPos] = COEFF_MODE_SKIP;
            for (let i = coefficient + COEFF_GROUP_STEP; i < coefficient + COEFF_SPLIT_END; i += COEFF_GROUP_STEP) {
              coeffList[listEnd] = i;
              modeList[listEnd++] = COEFF_MODE_SKIP;
            }
            break;
          case COEFF_MODE_SINGLE:
            coeffList[listPos] = 0;
            modeList[listPos++] = COEFF_MODE_GROUP;
            if (residue) {
              const offset = EMBEDDED_SCAN[coefficient];
              coeffIndex[coeffCount++] = offset;
              block[offset] = reader.readBit() ? -bits : bits;
              if (masksCount-- === 0) {
                return;
              }
            } else {
              const value = bits !== 0
                ? applySign(reader.readBits(bits) | (1 << bits), readSignMask(reader))
                : 1 - ((reader.readBit() ? 1 : 0) << 1);
              block[EMBEDDED_SCAN[coefficient]] = value;
              coeffIndex[coeffCount++] = coefficient;
            }
            break;
          default:
            break;
        }
      }

      bits = residue ? bits >> 1 : bits - 1;
    }

    if (!residue) {
      const quantIndex = reader.readBits(QUANT_INDEX_BITS);
      const quantTable = inter ? INTER_QUANT : INTRA_QUANT;
      const rowBase = quantIndex * BLOCK_AREA;
      block[0] = Math.imul(block[0], quantTable[rowBase]) >> DEQUANT_SHIFT;
      while (coeffCount-- > 0) {
        const zigZagIndex = coeffIndex[coeffCount];
        const blockIndex = EMBEDDED_SCAN[zigZagIndex];
        block[blockIndex] = Math.imul(block[blockIndex], quantTable[rowBase + zigZagIndex]) >> DEQUANT_SHIFT;
      }
    }
  }
}

/**
 * Writes the rows of an 8x8 integer block to a byte plane (in-place IDCT output or residue add).
 * @param {Int32Array} block 64 coefficients, row-major.
 * @param {Uint8Array} destination Plane.
 * @param {number} destinationOffset Top-left index.
 * @param {number} stride Row stride.
 */
function addBlock8x8(block, destination, destinationOffset, stride) {
  for (let y = 0; y < BLOCK_SIZE; y++) {
    const rowOffset = destinationOffset + y * stride;
    for (let x = 0; x < BLOCK_SIZE; x++) {
      const index = rowOffset + x;
      if (index < 0 || index >= destination.length) {
        continue;
      }
      destination[index] = (destination[index] + block[y * BLOCK_SIZE + x]) & BYTE_MASK;
    }
  }
}

/**
 * Writes one IDCT output element (row pass to a plane, or in place into the block).
 * @param {Uint8Array|null} destination Plane, or null for in-place output into source.
 * @param {Int32Array} source Coefficient block.
 * @param {number} destinationOffset Base index.
 * @param {number} indexShift Element stride shift (3 for columns, 0 for rows).
 * @param {number} destinationShift Right shift applied to the value.
 * @param {number} element Element index.
 * @param {number} value Unshifted value.
 */
function idctWrite(destination, source, destinationOffset, indexShift, destinationShift, element, value) {
  const shifted = value >> destinationShift;
  const index = destinationOffset + (element << indexShift);
  if (destination === null) {
    source[index] = shifted;
    return;
  }
  if (index < 0 || index >= destination.length) {
    return;
  }
  destination[index] = shifted & BYTE_MASK;
}

/**
 * One-dimensional Bink IDCT over 8 elements (column or row pass).
 * @param {Int32Array} source Coefficient block.
 * @param {number} sourceOffset First element index.
 * @param {Uint8Array|null} destination Output plane, or null for in-place output.
 * @param {number} destinationOffset Output base index.
 * @param {boolean} column True for the column pass.
 */
function idct(source, sourceOffset, destination, destinationOffset, column) {
  const indexShift = column ? 3 : 0;
  const constantToAdd = column ? 0 : IDCT_DC_OFFSET;
  const destinationShift = column ? 0 : IDCT_PIXEL_SHIFT;

  let a0 = source[sourceOffset] + constantToAdd;
  let b0 = source[sourceOffset + (1 << indexShift)];
  let a2 = source[sourceOffset + (2 << indexShift)];
  const x3 = source[sourceOffset + (3 << indexShift)];
  const x4 = source[sourceOffset + (4 << indexShift)];
  let a4 = source[sourceOffset + (5 << indexShift)];
  const x6 = source[sourceOffset + (6 << indexShift)];
  const x7 = source[sourceOffset + (7 << indexShift)];

  const a1 = a0 - x4;
  const a3 = Math.imul(DCT_C0, a2 - x6) >> DCT_SHIFT;
  const a5 = a4 - x3;
  const a7 = b0 - x7;
  a0 += x4;
  a2 += x6;
  a4 += x3;
  b0 += x7;

  const a0PlusA2 = a0 + a2;
  const a0MinusA2 = a0 - a2;
  const a1PlusA3MinusA2 = a1 + a3 - a2;
  const a1MinusA3PlusA2 = a1 - a3 + a2;

  const b1 = Math.imul(DCT_C2, a5 + a7) >> DCT_SHIFT;
  let b3 = Math.imul(DCT_C0, b0 - a4) >> DCT_SHIFT;
  b0 += a4;
  const b2 = (Math.imul(DCT_C3, a5) >> DCT_SHIFT) - b0 + b1;
  b3 -= b2;
  const b4 = (Math.imul(DCT_C1, a7) >> DCT_SHIFT) + b3 - b1;

  const w = (element, value) =>
    idctWrite(destination, source, destinationOffset, indexShift, destinationShift, element, value);
  w(0, a0PlusA2 + b0);
  w(1, a1PlusA3MinusA2 + b2);
  w(2, a1MinusA3PlusA2 + b3);
  w(3, a0MinusA2 - b4);
  w(4, a0MinusA2 + b4);
  w(5, a1MinusA3PlusA2 - b3);
  w(6, a1PlusA3MinusA2 - b2);
  w(7, a0PlusA2 - b0);
}

/**
 * Full 8x8 IDCT of `block` written (not added) into a byte plane.
 * @param {Int32Array} block Coefficient block (overwritten).
 * @param {Uint8Array} destination Plane.
 * @param {number} destinationOffset Top-left index.
 * @param {number} stride Row stride.
 */
function idctPut(block, destination, destinationOffset, stride) {
  for (let i = 0; i < BLOCK_SIZE; i++) {
    idct(block, i, null, i, true);
  }
  let offset = destinationOffset;
  for (let i = 0; i < BLOCK_AREA; i += BLOCK_SIZE) {
    if (offset >= destination.length) {
      break;
    }
    idct(block, i, destination, offset, false);
    offset += stride;
  }
}

/**
 * Full 8x8 IDCT of `block` added to the existing pixels of a byte plane.
 * @param {Int32Array} block Coefficient block (overwritten).
 * @param {Uint8Array} destination Plane.
 * @param {number} destinationOffset Top-left index.
 * @param {number} stride Row stride.
 */
function idctAdd(block, destination, destinationOffset, stride) {
  for (let i = 0; i < BLOCK_SIZE; i++) {
    idct(block, i, null, i, true);
  }
  for (let i = 0; i < BLOCK_AREA; i += BLOCK_SIZE) {
    idct(block, i, null, i, false);
  }
  addBlock8x8(block, destination, destinationOffset, stride);
}

/**
 * Converts a decoded planar YUV frame to RGBA pixels (fixed-point BT.601 studio range,
 * identical to the original player's conversion).
 * @param {{width: number, height: number, yuv: Uint8Array}} frame Decoded frame.
 * @param {Uint8ClampedArray} out Destination, at least width * height * 4 bytes.
 * @returns {Uint8ClampedArray} The `out` array.
 */
export function yuvToRgba(frame, out) {
  const { width, height, yuv } = frame;
  const chromaWidth = (width + 1) >> 1;
  const yPlaneSize = width * height;
  const uvPlaneSize = chromaWidth * ((height + 1) >> 1);
  const rowBytes = width * RGBA_CHANNELS;

  for (let y = 0; y < height; y++) {
    const yRow = y * width;
    const uvRow = (y >> 1) * chromaWidth;
    const pixelRow = y * rowBytes;
    for (let x = 0; x < width; x++) {
      const uv = uvRow + (x >> 1);
      const c = Math.max(0, yuv[yRow + x] - YUV_LUMA_OFFSET);
      const d = yuv[yPlaneSize + uv] - YUV_CHROMA_OFFSET;
      const e = yuv[yPlaneSize + uvPlaneSize + uv] - YUV_CHROMA_OFFSET;
      const offset = pixelRow + x * RGBA_CHANNELS;

      const blue = (YUV_LUMA_SCALE * c + YUV_BLUE_FROM_U * d + YUV_ROUNDING) >> YUV_SHIFT;
      const green = (YUV_LUMA_SCALE * c - YUV_GREEN_FROM_U * d - YUV_GREEN_FROM_V * e + YUV_ROUNDING) >> YUV_SHIFT;
      const red = (YUV_LUMA_SCALE * c + YUV_RED_FROM_V * e + YUV_ROUNDING) >> YUV_SHIFT;
      out[offset] = clamp(red, 0, 255);
      out[offset + 1] = clamp(green, 0, 255);
      out[offset + 2] = clamp(blue, 0, 255);
      out[offset + 3] = OPAQUE_ALPHA;
    }
  }
  return out;
}
