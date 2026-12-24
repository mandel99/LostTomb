/**
 * Typing rules of the game's text fields: which characters a field takes, how many, and how wide the text may get.
 *
 * Original owner: game/runtime/TextInputState.c (KeyboardCharacter, KeyboardInsert, TextInputInsert,
 * TextInputUpdateCursor).
 */
import { GameFont } from "./gameFont.js";

/** Character code ranges the fields take besides space and hyphen: digits, letters and the accented letters of the font. */
const ACCEPTED_RANGES = Object.freeze([[48, 57], [65, 90], [97, 122], [128, 154], [160, 167], [225, 225]]);
/** Punctuation that only an unrestricted field takes. */
const FREE_PUNCTUATION = ",.?!";
/** Whether typing moves the later text aside, for every field; off until the Insert key is pressed (native insertMode). */
let insertMode = false;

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
 * Changes what typing does in every text field (KeyboardInsert).
 * @returns {boolean} true when typing now inserts, false when it writes over the text
 */
export function toggleInsertMode() {
  insertMode = !insertMode;
  return insertMode;
}

/**
 * Types characters into the text of a field (TextInputInsert). Outside the insert mode each one overwrites the text at the
 * cursor and ends it there, so the later text is lost.
 * @param {string} text text of the field
 * @param {string} typed accepted characters
 * @param {number} from start of the selection (the cursor)
 * @param {number} to end of the selection
 * @returns {string} the new text; the cursor follows the typed characters
 */
export function typedText(text, typed, from, to) {
  return text.slice(0, from) + typed + (insertMode ? text.slice(to) : "");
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
  input.addEventListener("keydown", (event) => {
    if (event.key === "Insert" && !event.ctrlKey && !event.shiftKey) toggleInsertMode();
  });
  input.addEventListener("beforeinput", (event) => {
    const typed = event.data ?? event.dataTransfer?.getData("text/plain");
    if (!typed || !event.cancelable) return;
    const { selectionStart, selectionEnd } = input;
    const kept = insertMode ? input.value.length - (selectionEnd - selectionStart) : selectionStart;
    const accepted = full ? "" : acceptedText(typed, maxLength - kept);
    if (accepted === typed && (insertMode || selectionEnd === input.value.length)) return;
    event.preventDefault();
    if (accepted === "") return;
    input.value = typedText(input.value, accepted, selectionStart, selectionEnd);
    input.setSelectionRange(selectionStart + accepted.length, selectionStart + accepted.length);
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
