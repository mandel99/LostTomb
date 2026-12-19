/**
 * Reader for Maps\*.txt, the description text that sits beside each .map file.
 */
import { decodeText } from "./binaryReader.js";

/** Returns { title, description }: the quoted first line and the rest of the text, with whitespace collapsed. */
export function parseMapDescription(buf) {
  const text = decodeText(buf);
  const titleMatch = /"([^"]*)"/.exec(text);
  const title = titleMatch ? titleMatch[1].trim() : "";
  const rest = titleMatch ? text.slice(titleMatch.index + titleMatch[0].length) : text;
  return { title, description: rest.replace(/\s+/g, " ").trim() };
}
