/**
 * Little-endian cursor over an ArrayBuffer, shared by all game-file readers.
 */

const latin = new TextDecoder("windows-1252");

/** Sequential reader of little-endian integers and fixed-size strings. */
export class BinaryReader {
  /** Wraps a buffer (ArrayBuffer or typed array view); reading starts at `offset`. */
  constructor(buffer, offset = 0) {
    const bytes = buffer instanceof ArrayBuffer ? new Uint8Array(buffer) : buffer;
    this.bytes = bytes;
    this.view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    this.pos = offset;
  }

  /** Total length in bytes. */
  get length() {
    return this.bytes.byteLength;
  }

  /** Bytes left after the cursor. */
  get remaining() {
    return this.length - this.pos;
  }

  /** Moves the cursor to an absolute position. */
  seek(pos) {
    this.pos = pos;
    return this;
  }

  /** Moves the cursor forward by `count` bytes. */
  skip(count) {
    this.pos += count;
    return this;
  }

  /** Reads an unsigned 8-bit integer. */
  u8() { return this.view.getUint8(this.pos++); }
  /** Reads a signed 8-bit integer. */
  i8() { return this.view.getInt8(this.pos++); }
  /** Reads an unsigned 16-bit integer. */
  u16() { const v = this.view.getUint16(this.pos, true); this.pos += 2; return v; }
  /** Reads a signed 16-bit integer. */
  i16() { const v = this.view.getInt16(this.pos, true); this.pos += 2; return v; }
  /** Reads an unsigned 32-bit integer. */
  u32() { const v = this.view.getUint32(this.pos, true); this.pos += 4; return v; }
  /** Reads a signed 32-bit integer. */
  i32() { const v = this.view.getInt32(this.pos, true); this.pos += 4; return v; }

  /** Returns a view of the next `count` bytes (no copy) and advances. */
  bytesView(count) {
    const out = this.bytes.subarray(this.pos, this.pos + count);
    this.pos += count;
    return out;
  }

  /** Reads a fixed-size field holding a zero-terminated Windows-1252 string. */
  fixedString(size) {
    return decodeCString(this.bytesView(size));
  }
}

/** Decodes Windows-1252 bytes up to the first zero byte. */
export function decodeCString(bytes) {
  const end = bytes.indexOf(0);
  return latin.decode(end < 0 ? bytes : bytes.subarray(0, end));
}

/** Decodes a whole Windows-1252 text file into a JS string. */
export function decodeText(buffer) {
  return latin.decode(buffer);
}
