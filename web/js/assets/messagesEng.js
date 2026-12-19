/**
 * Reader for Pharaoh_MM.eng, the message and help records (text, layout, image and animation ids).
 */
import { BinaryReader, decodeCString } from "./binaryReader.js";

/** Bytes of the file header: a 16-byte signature, then the total and used record counts. */
export const MM_HEADER_BYTES = 24;
/** Bytes of one message record. */
export const MM_RECORD_BYTES = 80;
const SIGNATURE_BYTES = 16;
const TOTAL_COUNT_OFFSET = 16;
const USED_COUNT_OFFSET = 20;

/** Byte offsets of the fields inside one record (internal; the public API uses names). */
const FIELD = Object.freeze({
  type: 0, subtype: 2, data: 4,
  boxX: 6, boxY: 8, boxWidth: 10, boxHeight: 12,
  image1Id: 14, image1X: 16, image1Y: 18,
  image2Id: 20, image2X: 22, image2Y: 24,
  titleX: 26, titleY: 28, subtitleX: 30, subtitleY: 32,
  textX: 34, textY: 36, animationX: 38, animationY: 40, delay: 42,
  animationText: 60, soundText: 64,
  titleText: 68, subtitleText: 72, contentText: 76,
});

/** Message type names used by the game (TYPE= in Pharaoh_MM.txt). */
export const MESSAGE_TYPE = Object.freeze({ Help: 0, About: 1, Message: 2 });

/** Reads a 16-bit signed record field. */
function readField(view, recordStart, field) {
  return view.getInt16(recordStart + field, true);
}

/** Reads a 32-bit text offset field and returns it as an integer. */
function readTextOffset(view, recordStart, field) {
  return view.getInt32(recordStart + field, true);
}

/** A record with every byte zero is an unused slot in the file. */
function isBlankRecord(bytes, start) {
  for (let i = start; i < start + MM_RECORD_BYTES; i++) {
    if (bytes[i] !== 0) return false;
  }
  return true;
}

/** Returns the zero-terminated string at `offset` in the text payload ('' for offset 0 or out of range). */
function stringAt(payload, offset) {
  if (offset <= 0 || offset >= payload.length) return "";
  return decodeCString(payload.subarray(offset));
}

/**
 * Parses Pharaoh_MM.eng.
 * Returns { count, get(id) } where get returns a record object or null for unused ids.
 */
export function parseMessagesEng(arrayBuffer) {
  const reader = new BinaryReader(arrayBuffer);
  const view = new DataView(arrayBuffer);
  const bytes = new Uint8Array(arrayBuffer);
  const count = reader.seek(TOTAL_COUNT_OFFSET).u32();
  const payloadStart = MM_HEADER_BYTES + count * MM_RECORD_BYTES;
  const payload = new Uint8Array(arrayBuffer, Math.min(payloadStart, reader.length));
  const usedCount = view.getUint32(USED_COUNT_OFFSET, true);

  /** Builds the public record object for record `id` (fields named after their meaning). */
  const recordFor = (id) => {
    const start = MM_HEADER_BYTES + id * MM_RECORD_BYTES;
    return {
      id,
      type: readField(view, start, FIELD.type),
      subtype: readField(view, start, FIELD.subtype),
      data: readField(view, start, FIELD.data),
      boxX: readField(view, start, FIELD.boxX),
      boxY: readField(view, start, FIELD.boxY),
      boxWidth: readField(view, start, FIELD.boxWidth),
      boxHeight: readField(view, start, FIELD.boxHeight),
      image1Id: readField(view, start, FIELD.image1Id),
      image1X: readField(view, start, FIELD.image1X),
      image1Y: readField(view, start, FIELD.image1Y),
      image2Id: readField(view, start, FIELD.image2Id),
      image2X: readField(view, start, FIELD.image2X),
      image2Y: readField(view, start, FIELD.image2Y),
      titleX: readField(view, start, FIELD.titleX),
      titleY: readField(view, start, FIELD.titleY),
      subtitleX: readField(view, start, FIELD.subtitleX),
      subtitleY: readField(view, start, FIELD.subtitleY),
      textX: readField(view, start, FIELD.textX),
      textY: readField(view, start, FIELD.textY),
      animationX: readField(view, start, FIELD.animationX),
      animationY: readField(view, start, FIELD.animationY),
      delay: readField(view, start, FIELD.delay),
      animation: stringAt(payload, readTextOffset(view, start, FIELD.animationText)),
      sound: stringAt(payload, readTextOffset(view, start, FIELD.soundText)),
      title: stringAt(payload, readTextOffset(view, start, FIELD.titleText)),
      subtitle: stringAt(payload, readTextOffset(view, start, FIELD.subtitleText)),
      content: stringAt(payload, readTextOffset(view, start, FIELD.contentText)),
    };
  };

  return {
    count,
    usedCount,
    /** Returns the record with this id, or null when the id is out of range or unused. */
    get(id) {
      if (!Number.isInteger(id) || id < 0 || id >= count) return null;
      const start = MM_HEADER_BYTES + id * MM_RECORD_BYTES;
      return isBlankRecord(bytes, start) ? null : recordFor(id);
    },
  };
}
