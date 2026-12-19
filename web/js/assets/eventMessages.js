/**
 * Readers for eventmsg.txt (keyed phrases) and "auto reason phrases.txt" (the reason table).
 */
import { decodeText } from "./binaryReader.js";

/** Number of trigger rows in the reason table. */
export const REASON_ROW_COUNT = 54;
/** Number of event columns in each reason row. */
export const REASON_COLUMN_COUNT = 36;

const PHRASE_LINE = /^(PHRASE_\S+)\s+"(.*)"\s*$/;
const BRACE_GROUP = /\{([^}]*)\}/g;

/** Parses the numbers of a `{ ... }` group, skipping blank entries. */
function parseGroupNumbers(body) {
  return body
    .split(",")
    .map((part) => part.trim())
    .filter((part) => part !== "")
    .map(Number);
}

/** Returns a Map from phrase key (e.g. "PHRASE_...") to its quoted text, in file order. */
export function parseEventMessages(buf) {
  const phrases = new Map();
  for (const rawLine of decodeText(buf).split(/\r?\n/)) {
    const match = PHRASE_LINE.exec(rawLine.trim());
    if (match && !phrases.has(match[1])) phrases.set(match[1], match[2]);
  }
  return phrases;
}

/** Returns the reason table as rows of numbers, one row per `{ ... }` group (54 by 36 in the game). */
export function parseReasonPhrases(buf) {
  const rows = [];
  for (const match of decodeText(buf).matchAll(BRACE_GROUP)) {
    const numbers = parseGroupNumbers(match[1]).slice(0, REASON_COLUMN_COUNT);
    while (numbers.length < REASON_COLUMN_COUNT) numbers.push(0);
    rows.push(numbers);
  }
  return rows;
}
