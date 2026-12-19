/**
 * Line breaking of the game's rich text (briefings and messages), ported from RichTextDraw and
 * RichTextWordWidth (game/ui/RichText.c). Pure: the caller supplies the word measure and draws the lines.
 *
 * Markup: "@P" ends the paragraph and indents the next line by 50 pixels, "@L" ends the line,
 * "@G<n>" places picture n on its own lines, "@<n>" before a word makes it a link to message n.
 */

/** Indent of a line that starts a paragraph. */
const PARAGRAPH_INDENT = 50;

/**
 * Reads one word from `text` at `start` like RichTextWordWidth: leading spaces, then the characters up
 * to the next space. A leading "@P", "@L" or "@G<digits>" is returned alone as a `code`.
 * Returns { length, code? }.
 */
function nextWord(text, start) {
  let index = start;
  while (text[index] === " ") index++;
  if (text[index] === "@" && /[PLG]/i.test(text[index + 1] ?? "") && index === start) {
    const code = text[index + 1].toUpperCase();
    let end = index + 2;
    if (code === "G") while (/\d/.test(text[end] ?? "")) end++;
    return { length: end - start, code, picture: code === "G" ? Number(text.slice(index + 2, end)) : undefined };
  }
  while (index < text.length && text[index] !== " ") index++;
  return { length: index - start };
}

/** The text of a word as drawn: a link marker "@<digits>" draws nothing. */
function visible(word) {
  return word.replace(/@\d+/g, "");
}

/**
 * Breaks rich text into lines no wider than `width`. `measure(text)` gives a text's width as the
 * original measures words (glyph width + 1, spaces 4). Returns lines `{ text, indent, picture? }`;
 * a picture line holds the picture number and stands for its height in empty lines.
 */
export function richTextLines(content, width, measure) {
  const text = content.replace(/\r?\n/g, " ");
  const lines = [];
  let position = 0;
  let indent = false;
  while (position < text.length) {
    const lineIndent = indent ? PARAGRAPH_INDENT : 0;
    indent = false;
    let used = lineIndent;
    let line = "";
    let picture;
    while (position < text.length && used < width) {
      const word = nextWord(text, position);
      if (word.code) {
        position += word.length;
        if (word.code === "P") indent = true;
        if (word.code === "G") picture = word.picture;
        break;
      }
      let chunk = text.slice(position, position + word.length);
      const chunkWidth = measure(visible(chunk));
      // A word that does not fit starts the next line (unless the line is still empty).
      if (used + chunkWidth >= width && line) break;
      used += chunkWidth;
      // A code inside the word ends the line where it stands; the rest of the word starts the next line.
      const code = /@([PLG])(\d*)/i.exec(chunk);
      if (code) {
        chunk = chunk.slice(0, code.index);
        if (code[1].toUpperCase() === "P") indent = true;
        if (code[1].toUpperCase() === "G") picture = Number(code[2]);
        position += code.index + code[0].length;
      } else position += word.length;
      line += line ? chunk : chunk.trimStart();
      if (code) break;
    }
    lines.push({ text: visible(line).trimEnd(), indent: lineIndent });
    if (picture !== undefined) lines.push({ text: "", indent: 0, picture });
  }
  return lines;
}
