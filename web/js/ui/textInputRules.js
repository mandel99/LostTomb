/**
 * Typing rules of the game's text fields: which characters a field takes, how many, and how wide the text may get.
 *
 * Original owner: game/runtime/TextInputState.c (KeyboardCharacter, TextInputInsert, TextInputUpdateCursor).
 */
import { GameFont } from "./gameFont.js";

/** Character code ranges the fields take besides space and hyphen: digits, letters and the accented letters of the font. */
const ACCEPTED_RANGES = Object.freeze([[48, 57], [65, 90], [97, 122], [128, 154], [160, 167], [225, 225]]);
/** Punctuation that only an unrestricted field takes. */
const FREE_PUNCTUATION = ",.?!";

/**
 * Whether a field takes a typed character (KeyboardCharacter).
 * @param {string} character one character
 * @param {boolean} [restricted] whether the field refuses punctuation, as the family and file names do
 * @returns {boolean} true when the character is typed
 */
export function acceptsCharacter(character, restricted = true) {
  if (character === " " || character === "-") return true;
  if (FREE_PUNCTUATION.includes(character)) return !restricted;
  const code = character.codePointAt(0);
  return ACCEPTED_RANGES.some(([first, last]) => code >= first && code <= last);
}

/**
 * Text that a field takes from a typed or pasted one.
 * @param {string} typed new text
 * @param {number} room characters the field still takes
 * @param {boolean} [restricted] whether the field refuses punctuation
 * @returns {string} the accepted characters
 */
export function acceptedText(typed, room, restricted = true) {
  return [...typed].filter((character) => acceptsCharacter(character, restricted)).slice(0, Math.max(0, room)).join("");
}

/**
 * Applies the rules of a native text field to an input element. Text that is wide enough takes no more characters.
 * @param {HTMLInputElement} input the text input
 * @param {{maxLength: number, width: number, fonts?: Object}} field longest text, its width in game pixels and the game fonts
 * @returns {{measure: function(): Promise<void>}} `measure` is called after the text is set by the program
 */
export function applyTextInputRules(input, { maxLength, width, fonts }) {
  let full = false;
  const measure = async () => {
    const text = input.value;
    const measured = fonts ? await fonts.centringWidth(text, GameFont.Small) : 0;
    if (text === input.value) full = measured >= width;
  };
  input.addEventListener("input", () => void measure());
  input.addEventListener("beforeinput", (event) => {
    const typed = event.data ?? event.dataTransfer?.getData("text/plain");
    if (!typed || !event.cancelable) return;
    const { selectionStart, selectionEnd } = input;
    const accepted = full ? "" : acceptedText(typed, maxLength - (input.value.length - (selectionEnd - selectionStart)));
    if (accepted === typed) return;
    event.preventDefault();
    if (accepted === "") return;
    input.setRangeText(accepted, selectionStart, selectionEnd, "end");
    input.dispatchEvent(new Event("input"));
  });
  // A phone keyboard composes a word before it can be refused: the refused characters leave with the finished word.
  input.addEventListener("compositionend", (event) => {
    const accepted = acceptedText(event.data ?? "", maxLength);
    if (accepted === event.data) return;
    input.value = input.value.replace(event.data, accepted);
    input.dispatchEvent(new Event("input"));
  });
  void measure();
  return { measure };
}
