/**
 * Number keypad of the editor (native EditorNumericDialog): the typed digits and the value the confirm button stores.
 */

/** Stored width of the edited number. */
export const NumericWidth = Object.freeze({ Int8: 1, Int16: 2, Int32: 4 });

/** Most digits the keypad takes for a byte and for the wider numbers. */
const BYTE_DIGITS = 3;
const WIDE_DIGITS = 5;

/**
 * Empty keypad state for a number.
 * @param {number} width stored width (NumericWidth)
 * @returns {{width: number, value: number, digits: number}} the keypad
 */
export function createKeypad(width) {
  return { width, value: 0, digits: 0 };
}

/**
 * Types one digit (EditorNumericDigit); past the digit limit it is ignored.
 * @param {{width: number, value: number, digits: number}} keypad keypad, updated in place
 * @param {number} digit digit 0 to 9
 * @returns {boolean} true when the digit was taken
 */
export function typeDigit(keypad, digit) {
  if (keypad.digits >= (keypad.width === NumericWidth.Int8 ? BYTE_DIGITS : WIDE_DIGITS)) return false;
  keypad.value = digit + keypad.value * 10;
  keypad.digits += 1;
  return true;
}

/**
 * Low 16 bits of a number as a signed one.
 * @param {number} value the number
 * @returns {number} the signed 16-bit value
 */
export function int16(value) {
  return (value << 16) >> 16;
}

/**
 * Value the confirm button stores (EditorNumericConfirm): a byte keeps its low 8 bits, a wider number takes the sign of
 * the one it replaces.
 * @param {{width: number, value: number}} keypad the keypad
 * @param {number} previous the number before the edit
 * @returns {number} the stored number
 */
export function confirmedValue(keypad, previous) {
  if (keypad.width === NumericWidth.Int8) return keypad.value & 255;
  const store = keypad.width === NumericWidth.Int16 ? int16 : (value) => value | 0;
  const value = store(keypad.value);
  const wasNegative = previous < 0;
  return (value < 0 && !wasNegative) || (value > 0 && wasNegative) ? store(-value) : value;
}
