/**
 * Empire files (Pharaoh2.emp): raw, uncompressed records for 40 scenario slots.
 * Layout: a 0x500-byte header table, then per slot an object block and a trade route block.
 */

/** Bytes of the slot header table at the start of the file. */
const HEADER_BYTES = 0x500;
/** Number of scenario slots in the file. */
const SLOT_COUNT = 40;
/** Bytes of one slot header record. */
const SLOT_HEADER_BYTES = 0x20;
/** Bytes of one slot's object block. */
const OBJECT_BLOCK_BYTES = 0x4c90;
/** Bytes of one empire object record. */
const OBJECT_BYTES = 0x4c;
/** Offset of the first trade route block. */
const ROUTE_BASE = 785280;
/** Stride between the trade route blocks of consecutive slots. */
const ROUTE_STRIDE = 0x3f48;
/** Bytes read for one trade route block. */
const ROUTE_BLOCK_BYTES = 0x4c90;

/** Returns `length` bytes starting at `offset`, zero-filling anything past the end of the file. */
function bytesOrZero(bytes, offset, length) {
  const out = new Uint8Array(length);
  if (offset < bytes.length) out.set(bytes.subarray(offset, Math.min(bytes.length, offset + length)));
  return out;
}

/**
 * Reads an empire file. Returns `slots` (40 header records) and `scenarios` (one per slot with its
 * `objects` as raw OBJECT_BYTES records and its `routes` block as raw bytes).
 */
export function parseEmpireFile(arrayBuffer) {
  const bytes = new Uint8Array(arrayBuffer);
  const slots = Array.from({ length: SLOT_COUNT }, (_, index) => ({
    index,
    header: bytesOrZero(bytes, index * SLOT_HEADER_BYTES, SLOT_HEADER_BYTES),
  }));
  const scenarios = Array.from({ length: SLOT_COUNT }, (_, slot) => {
    const block = bytesOrZero(bytes, HEADER_BYTES + slot * OBJECT_BLOCK_BYTES, OBJECT_BLOCK_BYTES);
    const objectCount = Math.floor(OBJECT_BLOCK_BYTES / OBJECT_BYTES);
    const objects = Array.from({ length: objectCount }, (_, i) =>
      block.subarray(i * OBJECT_BYTES, (i + 1) * OBJECT_BYTES));
    return {
      index: slot,
      objects,
      routes: bytesOrZero(bytes, ROUTE_BASE + slot * ROUTE_STRIDE, ROUTE_BLOCK_BYTES),
    };
  });
  return { slotCount: SLOT_COUNT, slots, scenarios, byteLength: bytes.length };
}
