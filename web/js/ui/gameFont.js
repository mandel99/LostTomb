/**
 * Game fonts for the HTML interface. The original draws every text with bitmap glyphs from the
 * sprite libraries (game/ui/BitmapFont.c: BitmapTextDrawNative, BitmapFontDrawGlyph). Here each word is
 * drawn once into a small picture; words stay separate inline images, so the browser still wraps
 * lines and the layout stays responsive. The text itself is kept as the element's accessible name.
 */
import { canvasUrl } from "../assets/pictureEncoder.js";
import { locateTagImage } from "../core/startup.js";
import { TEXT_PENDING } from "./paintGate.js";

/** Colour of a text in RGB565 (the native colour argument of the bitmap text draws). */
export const FontColour = Object.freeze({
  /** City names on the empire map (EmpireMapDrawLive, RGB565 pixel mode). */
  CityName: 33220,
});

/** Draw type of glyphs drawn in the text colour (ImageDrawCompressedColor, ImageDrawTypeIds.h). */
const DRAW_TYPE_COMPRESSED_COLOR = 20;

/** Font image tags (ImageGroups.h). */
export const GameFont = Object.freeze({
  Small: 634,
  Black: 635,
  Green: 636,
  White: 637,
  Red: 638,
  Link: 639,
  Title: 640,
  Heading: 641,
});

/**
 * Space width, extra gap after each glyph and baseline per font when drawing (BitmapTextDrawNative),
 * and the space and gap used to measure text for centring (BitmapTextWidthNative).
 */
const FONT_METRICS = Object.freeze({
  [GameFont.Title]: { space: 8, gap: 0, baseline: 23, measureSpace: 10, measureGap: 1 },
  [GameFont.Heading]: { space: 8, gap: 0, baseline: 24, measureSpace: 10, measureGap: 1 },
  [GameFont.Small]: { space: 4, gap: 1, baseline: 9, measureSpace: 4, measureGap: 1 },
});
const DEFAULT_METRICS = Object.freeze({ space: 6, gap: 0, baseline: 11, measureSpace: 6, measureGap: 0 });

/** First character code of the glyph table below. */
const FIRST_PRINTABLE = 32;
/** Characters from this code on may carry an accent above the baseline. */
const FIRST_ACCENTED = 128;
/** Accented character drawn without the accent shift (ç; BitmapFontDrawGlyph tests its index 199). */
const UNSHIFTED_ACCENTED = new Set([231]);

/** Glyph number (1-based, 0 = none) of each Windows-1252 byte from 32 to 255 (the game's glyph map). */
const GLYPHS = Uint8Array.from([
  0, 63, 64, 0, 0, 65, 0, 74, 67, 68, 66, 70, 78, 69, 79, 77,
  62, 53, 54, 55, 56, 57, 58, 59, 60, 61, 72, 73, 0, 71, 0, 75,
  0, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41,
  42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 0, 99, 0, 0, 80,
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 0, 0, 0, 0, 0,
  101, 97, 86, 84, 81, 83, 1, 103, 129, 85, 87, 89, 110, 93, 105, 27,
  106, 103, 109, 96, 93, 95, 100, 99, 25, 123, 107, 0, 111, 0, 0, 0,
  82, 127, 94, 98, 102, 108, 1, 15, 128, 0, 0, 0, 0, 0, 0, 0,
  130, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128,
  114, 112, 113, 113, 105, 131, 109, 101, 116, 106, 115, 115, 119, 117, 118, 118,
  0, 108, 122, 120, 121, 121, 123, 0, 132, 126, 124, 125, 107, 51, 0, 104,
  83, 82, 84, 81, 81, 133, 103, 101, 87, 86, 88, 85, 91, 90, 92, 89,
  0, 102, 95, 94, 96, 96, 93, 0, 134, 99, 98, 100, 97, 25, 0, 25,
]);

/** Rich text in the small font (RichTextDrawLine): extra advance after a glyph, the advance of a space and the height the glyphs rise over. */
const RICH_EXTRA_ADVANCE = 2;
const RICH_SPACE = 6;
const RICH_BASELINE = 11;

/** Windows-1252 byte of a character (the game texts are Windows-1252). */
const CP1252 = (() => {
  const map = new Map();
  const decoder = new TextDecoder("windows-1252");
  for (let byte = FIRST_PRINTABLE; byte < 256; byte++) map.set(decoder.decode(Uint8Array.of(byte)), byte);
  return map;
})();

/** Glyph numbers a font draws from (each one is the image `glyph - 1` after the font's first image). */
export const FONT_GLYPHS = Object.freeze([...new Set(GLYPHS)].filter(Boolean));

/**
 * Expands a 5-bit colour channel to 8 bits (the top bits repeat in the low bits).
 * @param {number} value channel value from 0 to 31
 * @returns {number} channel value from 0 to 255
 */
function expand5(value) {
  return (value << 3) | (value >> 2);
}

/**
 * Expands a 6-bit colour channel to 8 bits (the top bits repeat in the low bits).
 * @param {number} value channel value from 0 to 63
 * @returns {number} channel value from 0 to 255
 */
function expand6(value) {
  return (value << 2) | (value >> 4);
}

/**
 * A picture in a colour: a solid one (ImageDrawCompressedColor) takes the colour on every drawn pixel, any other keeps
 * its own pixels masked by the colour's channels (the tint of ImageDraw ANDs the channels). The source picture is not
 * changed. Text uses textGlyph, because the text colour is not the tint.
 * @param {{width: number, height: number, data: Uint8ClampedArray}} image decoded glyph (RGBA)
 * @param {number} colour text colour in RGB565
 * @param {boolean} solid true for a glyph drawn in the colour
 * @returns {{width: number, height: number, data: Uint8ClampedArray}} the coloured glyph
 */
export function colourGlyph(image, colour, solid) {
  const data = new Uint8ClampedArray(image.data);
  const red = colour >> 11;
  const green = (colour >> 5) & 63;
  const blue = colour & 31;
  for (let i = 0; i < data.length; i += 4) {
    if (data[i + 3] === 0) continue;
    if (solid) {
      data[i] = expand5(red);
      data[i + 1] = expand6(green);
      data[i + 2] = expand5(blue);
    } else {
      data[i] = expand5((data[i] >> 3) & red);
      data[i + 1] = expand6((data[i + 1] >> 2) & green);
      data[i + 2] = expand5((data[i + 2] >> 3) & blue);
    }
  }
  return { width: image.width, height: image.height, data };
}

/**
 * A glyph picture as the native bitmap glyph draw shows it in a text colour: the draw sets only the solid colour of
 * ImageDraw, not its tint, so a glyph of the compressed colour type takes the colour and a plain glyph keeps its pixels.
 * @param {{width: number, height: number, data: Uint8ClampedArray}} image decoded glyph (RGBA)
 * @param {number|undefined} colour text colour in RGB565
 * @param {boolean} solid true for a glyph of the compressed colour type
 * @returns {{width: number, height: number, data: Uint8ClampedArray}} the glyph to draw
 */
export function textGlyph(image, colour, solid) {
  return solid && colour !== undefined ? colourGlyph(image, colour, true) : image;
}

/** Glyph number of a character, or 0 when the font has none. "_" is drawn as a space like in the game. */
export function glyphOf(character) {
  const byte = CP1252.get(character) ?? 0;
  return byte >= FIRST_PRINTABLE ? GLYPHS[byte - FIRST_PRINTABLE] : 0;
}

/** Splits a text into words; "_" and "#" separate words like spaces (BitmapTextDrawNative). */
export function splitWords(text) {
  return text.replace(/[_#]/g, " ").split(/\s+/).filter(Boolean);
}

/**
 * Number of spaces between the words of a text, one entry for each gap; a run of spaces is drawn as wide as all of them.
 * @param {string} text text without spaces at its ends
 * @returns {number[]} spaces before the second word, the third word and so on
 */
export function wordGaps(text) {
  return (text.replace(/[_#]/g, " ").match(/\s+/g) ?? []).map((run) => run.length);
}

/** Renders words with the game's bitmap fonts and caches the pictures. */
/** Pixels between two glyphs of a glyph sheet. */
const ATLAS_GAP = 2;
/** Width of a space when the original measures words for line breaking. */
const WRAP_SPACE_WIDTH = 4;

export class GameFonts {
  #context;
  #fonts = new Map();
  #words = new Map();
  /** Glyph sheets by font and colour. */
  #atlases = new Map();
  /** Decoded word pictures, kept so the browser shows a word at once when it is used again. */
  #decoded = [];

  constructor(context) {
    this.#context = context;
  }

  /** Loads the glyph images of a font once; returns null when the font tag is not loaded. */
  async #font(tag) {
    if (!this.#fonts.has(tag)) {
      this.#fonts.set(tag, (async () => {
        const first = locateTagImage(this.#context.imageTags, tag);
        if (!first) return null;
        const metrics = FONT_METRICS[tag] ?? DEFAULT_METRICS;
        const glyphs = new Map();
        const solid = new Set();
        const library = await this.#context.sprites.library(first.library);
        let headroom = 0;
        let height = 0;
        for (const glyph of new Set(GLYPHS)) {
          if (glyph === 0) continue;
          try {
            const image = await this.#context.sprites.decode(first.library, first.imageIndex + glyph - 1);
            glyphs.set(glyph, image);
            if (library.images[first.imageIndex + glyph - 1]?.type === DRAW_TYPE_COMPRESSED_COLOR) solid.add(glyph);
            height = Math.max(height, image.height);
          } catch {
            // A glyph outside the font simply stays undrawn.
          }
        }
        for (let byte = FIRST_ACCENTED; byte < 256; byte++) {
          const image = glyphs.get(GLYPHS[byte - FIRST_PRINTABLE]);
          if (image && !UNSHIFTED_ACCENTED.has(byte)) headroom = Math.max(headroom, image.height - metrics.baseline);
        }
        return { metrics, glyphs, solid, headroom, height: headroom + height };
      })());
    }
    return this.#fonts.get(tag);
  }

  /**
   * Pen position change of one drawn string (BitmapTextDrawNative cursor): a space or underscore and every character
   * without a glyph advance the font space, a glyph advances its width plus the font gap, and the end of the string
   * adds one more space. The native text width of consecutive runs is the sum of these.
   * @param {string} text text of one drawn run
   * @param {number} tag font image tag
   * @returns {Promise<number>} advance in game pixels
   */
  async penAdvance(text, tag) {
    const font = await this.#font(tag);
    const space = font?.metrics.space ?? DEFAULT_METRICS.space;
    let width = space;
    for (const character of text) {
      const image = character === " " || character === "_" ? undefined : font?.glyphs.get(glyphOf(character));
      width += image ? image.width + font.metrics.gap : space;
    }
    return width;
  }

  /** Space width of a font in game pixels. */
  async spaceWidth(tag) {
    return (await this.#font(tag))?.metrics.space ?? DEFAULT_METRICS.space;
  }

  /**
   * Draws every glyph of a font in a text colour side by side into one picture, the font's glyph sheet, so words are
   * laid out from it at once like the characters of an ordinary font. Glyphs are kept ATLAS_GAP pixels apart so a
   * scaled glyph never shows the edge of its neighbour.
   * @param {number} tag font image tag
   * @param {number|undefined} colour text colour in RGB565; undefined keeps the glyphs' own pixels
   * @returns {Promise<{url: string, width: number, height: number, places: Map<number, number>}|null>} the sheet and the
   *   left edge of each glyph in it, or null when the font is missing
   */
  #atlas(tag, colour) {
    const key = `${tag}:${colour}`;
    if (!this.#atlases.has(key)) {
      this.#atlases.set(key, (async () => {
        const font = await this.#font(tag);
        if (!font) return null;
        const places = new Map();
        const images = [];
        let width = 0;
        let height = 1;
        for (const [glyph, source] of font.glyphs) {
          const image = textGlyph(source, colour, font.solid.has(glyph));
          places.set(glyph, width);
          images.push([image, width]);
          width += image.width + ATLAS_GAP;
          height = Math.max(height, image.height);
        }
        const canvas = new OffscreenCanvas(Math.max(1, width), height);
        const graphics = canvas.getContext("2d");
        for (const [image, left] of images) graphics.putImageData(new ImageData(image.data, image.width, image.height), left, 0);
        const url = await canvasUrl(canvas);
        const picture = new Image();
        picture.src = url;
        await picture.decode().catch(() => null);
        this.#decoded.push(picture);
        return { url, width: canvas.width, height, places };
      })());
    }
    return this.#atlases.get(key);
  }

  /**
   * Draws the glyph sheets of fonts ahead of time, so text that first uses them later shows in the same frame.
   * @param {number[]} tags font image tags, in their own glyph colours
   * @returns {Promise<void>} settles once every sheet is drawn
   */
  async prepare(tags) {
    await Promise.all(tags.map((tag) => this.#atlas(tag, undefined)));
  }

  /**
   * Lays out one word in a text colour from the font's glyph sheet: { glyphs, width, height, headroom, atlas } in game
   * pixels, or null when the font is missing. Accented capitals rise above the line by their height over the baseline.
   * @param {string} text word to draw
   * @param {number} tag font image tag
   * @param {number|undefined} colour text colour in RGB565; undefined keeps the glyphs' own pixels
   * @returns {Promise<object|null>} the word layout
   */
  async word(text, tag, colour) {
    const key = `${tag}:${colour}:${text}`;
    const known = this.#words.get(key);
    if (known) return known;
    const [font, atlas] = await Promise.all([this.#font(tag), this.#atlas(tag, colour)]);
    if (!font || !atlas) return null;
    const glyphs = [];
    let x = 0;
    for (const character of text) {
      const byte = CP1252.get(character) ?? 0;
      const glyph = glyphOf(character);
      const image = font.glyphs.get(glyph);
      if (!image) {
        x += font.metrics.space;
        continue;
      }
      const accent = byte >= FIRST_ACCENTED && !UNSHIFTED_ACCENTED.has(byte) ? Math.max(0, image.height - font.metrics.baseline) : 0;
      glyphs.push({ sheetX: atlas.places.get(glyph), x, y: font.headroom - accent, width: image.width, height: image.height });
      x += image.width + font.metrics.gap;
    }
    const word = { glyphs, width: Math.max(1, x), height: font.height, headroom: font.headroom, atlas };
    this.#words.set(key, word);
    return word;
  }

  /**
   * Draws one line of rich text in the small font as RichTextDrawLine does for it (RichTextDrawGlyph): every glyph advances
   * by its width plus two, a space or a character without a glyph by six, and the line is drawn twice, a shadow at the line
   * origin and the face one pixel up and to the left. Glyphs of accented characters rise by their height over eleven.
   * @param {string} text the line
   * @param {number} tag font image tag
   * @param {number} shadowColour colour of the shadow in RGB565
   * @param {number} faceColour colour of the face in RGB565
   * @returns {Promise<{url: string, width: number, height: number, originX: number, originY: number}|null>} the picture and the
   *   place of the line origin inside it, or null when the font is missing
   */
  async richLine(text, tag, shadowColour, faceColour) {
    const key = `rich:${tag}:${shadowColour}:${faceColour}:${text}`;
    if (!this.#words.has(key)) {
      this.#words.set(key, (async () => {
        const font = await this.#font(tag);
        if (!font) return null;
        const placed = [];
        let pen = 0;
        let rise = 0;
        let tallest = 0;
        for (const character of text) {
          const glyph = glyphOf(character);
          const source = font.glyphs.get(glyph);
          if (!source) {
            pen += RICH_SPACE;
            continue;
          }
          const byte = CP1252.get(character) ?? 0;
          const lift = byte >= FIRST_ACCENTED && !UNSHIFTED_ACCENTED.has(byte) ? Math.max(0, source.height - RICH_BASELINE) : 0;
          placed.push({ glyph, source, x: pen, lift });
          rise = Math.max(rise, lift);
          tallest = Math.max(tallest, source.height);
          pen += source.width + RICH_EXTRA_ADVANCE;
        }
        const originX = 1;
        const originY = rise + 1;
        const width = Math.max(1, pen + 1);
        const height = Math.max(1, originY + tallest);
        const canvas = new OffscreenCanvas(width, height);
        const graphics = canvas.getContext("2d");
        for (const [colour, shift] of [[shadowColour, 0], [faceColour, -1]]) {
          for (const { glyph, source, x, lift } of placed) {
            const image = textGlyph(source, colour, font.solid.has(glyph));
            const bitmap = await createImageBitmap(new ImageData(image.data, image.width, image.height));
            graphics.drawImage(bitmap, originX + x + shift, originY - lift + shift);
          }
        }
        const url = await canvasUrl(canvas);
        const picture = new Image();
        picture.src = url;
        await picture.decode().catch(() => null);
        this.#decoded.push(picture);
        return { url, width, height, originX, originY };
      })());
    }
    return this.#words.get(key);
  }

  /**
   * Width of a word for line breaking (RichTextCharacterWidth): every glyph counts one pixel more
   * than its image, a space four pixels.
   */
  async measure(text, tag) {
    return (await this.measurer(tag))(text);
  }

  /** A synchronous `measure` for one font, for code that measures many words (rich text). */
  async measurer(tag) {
    const font = await this.#font(tag);
    return (text) => {
      let width = 0;
      for (const character of text) {
        if (character === " ") width += WRAP_SPACE_WIDTH;
        // The word measure gives a dollar sign no width (BitmapWrappedWordWidth).
        else if (character !== "$") width += (font?.glyphs.get(glyphOf(character))?.width ?? -1) + 1;
      }
      return width;
    };
  }

  /**
   * Pen advance of a text drawn in a font (BitmapTextDrawNative): glyph width plus the font gap, the font space
   * for a space and for a character without a glyph. A drawn run that follows another starts at the advance of the run
   * before it.
   * @param {string} text text to advance over
   * @param {number} tag font image tag
   * @returns {Promise<number>} advance in game pixels
   */
  async advance(text, tag) {
    const font = await this.#font(tag);
    if (!font) return 0;
    let width = 0;
    for (const character of text) {
      const image = font.glyphs.get(glyphOf(character));
      width += image ? image.width + font.metrics.gap : font.metrics.space;
    }
    return width;
  }

  /** Width of a text as the original measures it for centring (BitmapTextWidthNative). */
  async centringWidth(text, tag) {
    const font = await this.#font(tag);
    if (!font) return 0;
    let width = 0;
    for (const character of text) {
      if (character === " ") width += font.metrics.measureSpace;
      else {
        const image = font.glyphs.get(glyphOf(character));
        if (image) width += image.width + font.metrics.measureGap;
      }
    }
    return width;
  }

  /**
   * Indices of the words that start a new line when the words are wrapped into `width` pixels
   * (BitmapTextDrawWrappedNative): a word, with its leading space, goes to the next line once the
   * line would reach the width.
   * @param {string[]} words words of the text
   * @param {number} tag font image tag
   * @param {number} width wrap width in game pixels
   * @param {number[]} [gaps] spaces between the words (wordGaps); one space without it
   * @returns {Promise<Set<number>>} indices of the words that start a line
   */
  async lineStarts(words, tag, width, gaps = []) {
    const starts = new Set();
    let lineWidth = 0;
    for (const [index, word] of words.entries()) {
      const spaced = " ".repeat(gaps[index - 1] ?? 1) + word;
      const wordWidth = await this.measure(lineWidth === 0 ? word : spaced, tag);
      if (lineWidth > 0 && lineWidth + wordWidth >= width) {
        starts.add(index);
        lineWidth = await this.measure(spaced, tag);
      } else {
        lineWidth += wordWidth;
      }
    }
    return starts;
  }

  /**
   * Pen state a wrapped text leaves behind (BitmapTextDrawWrappedNative): every line restarts the pen, so the text
   * width is the advance of the last line; the text height grows by one line height per line.
   * @param {string} text wrapped text
   * @param {number} tag font image tag
   * @param {number} width wrap width in game pixels
   * @returns {Promise<{lines: number, pen: number}>} the number of lines and the advance of the last one
   */
  async wrapEnd(text, tag, width) {
    const words = splitWords(text);
    const starts = await this.lineStarts(words, tag, width, wordGaps(text.trim()));
    const last = Math.max(0, ...starts);
    return { lines: starts.size + 1, pen: await this.penAdvance(`${last > 0 ? " " : ""}${words.slice(last).join(" ")}`, tag) };
  }

  /**
   * Replaces an element's text with word pictures; the text stays as its accessible name.
   * An element with `data-wrap` breaks its lines at that width in game pixels like the original.
   */
  async render(element, raw, tag) {
    const text = raw.trim();
    const words = splitWords(text);
    const gaps = wordGaps(text);
    const colour = colourOf(element);
    const pictures = await Promise.all(words.map((word) => this.word(word, tag, colour)));
    if (pictures.some((picture) => !picture)) return false;
    const space = await this.spaceWidth(tag);
    const lineStarts = element.dataset.wrap ? await this.lineStarts(words, tag, Number(element.dataset.wrap), gaps) : new Set();
    element.dataset.gameText = text;
    element.dataset.rawText = raw;
    element.setAttribute("aria-label", text);
    // Centred text in a native frame starts where the original puts it: half the measured free width
    // in from the left (BitmapTextDrawCenteredNative), plus 4 pixels on framed buttons (MenuDrawCenteredRect).
    const centred = centringBox(element);
    if (centred) {
      const free = Math.trunc((centred.width - (await this.centringWidth(raw, tag))) / 2);
      element.style.setProperty("--text-x", Math.max(0, free) + centred.dx);
      element.classList.add("centred-text");
    }
    // The leading spaces are drawn too.
    const leading = (raw.length - raw.trimStart().length) * space;
    element.replaceChildren(
      ...pictures.flatMap(({ glyphs, width, height, headroom, atlas }, index) => {
        const image = document.createElement("span");
        image.className = "glyph-word";
        image.setAttribute("aria-hidden", "true");
        image.style.setProperty("--sheet", `url("${atlas.url}")`);
        image.style.setProperty("--sheet-w", atlas.width);
        image.style.setProperty("--sheet-h", atlas.height);
        for (const glyph of glyphs) {
          const piece = document.createElement("i");
          piece.style.setProperty("--x", glyph.x);
          piece.style.setProperty("--y", glyph.y);
          piece.style.setProperty("--gw", glyph.width);
          piece.style.setProperty("--gh", glyph.height);
          piece.style.setProperty("--sx", glyph.sheetX);
          image.append(piece);
        }
        image.style.setProperty("--w", width);
        image.style.setProperty("--h", height);
        image.style.setProperty("--headroom", headroom);
        image.style.setProperty("--space", index < pictures.length - 1 && !lineStarts.has(index + 1) ? space * (gaps[index] ?? 1) : 0);
        if (index === 0 && leading) image.style.setProperty("--lead", leading);
        if (!lineStarts.has(index)) return [image];
        // A wrapped line keeps the spaces before its first word (BitmapTextDrawWrappedNative).
        image.style.setProperty("--lead", space * (gaps[index - 1] ?? 1));
        const lineBreak = document.createElement("span");
        lineBreak.className = "line-break";
        return [lineBreak, image];
      }),
    );
    return true;
  }
}

/**
 * Width and extra offset for an element whose text the original centres in a native frame: placed
 * headings and button labels with a width, and the texts of the city's hint strip, warnings and paused banner.
 * Returns null for other text.
 * @param {HTMLElement} element text element
 * @returns {{width: number, dx: number} | null} the width the text is centred in and its extra offset in pixels
 */
export function centringBox(element) {
  if (!element.closest(".native-frame, .city-sidebar-frame, .city-build-popup, .city-overlay-menu, .city-hint, .city-paused")) return null;
  // A text placed by its own position inside a button (a list row's columns) is drawn where it is placed.
  const placed = element.style.getPropertyValue("--x") !== "" && !element.matches("button, h1, h2, h3, .centred");
  const box = placed ? null : element.closest("button, h1, h2, h3, .centred");
  const width = box && Number(box.style.getPropertyValue("--w"));
  if (!width) return null;
  // Message box buttons centre their label over the plain button width (MessageBoxDraw).
  const framed = box.tagName === "BUTTON" && !box.classList.contains("label") && !box.classList.contains("box-button");
  return { width, dx: framed ? 4 : 0 };
}

/**
 * Text colour of an element in RGB565: its data-colour, else undefined, which keeps the glyphs' own pixels.
 * It shows only on fonts with glyphs of the compressed colour type, such as the small font (textGlyph).
 * @param {HTMLElement} element text element
 * @returns {number|undefined} colour or undefined
 */
function colourOf(element) {
  return element.dataset.colour ? Number(element.dataset.colour) : undefined;
}

/** Default font of an element (title, heading or body text), unless it names one in data-font. */
function fontOf(element) {
  if (element.dataset.font) return GameFont[element.dataset.font] ?? GameFont.Black;
  if (element.tagName === "H1") return GameFont.Title;
  if (element.tagName === "H2") return GameFont.Heading;
  return GameFont.Black;
}

/** Elements whose text is drawn with game fonts. */
const TEXT_SELECTOR = "h1, h2, h3, p, li, button, label, th, td, summary, output, span, a, legend, dt, dd";

/** True for an element that holds only text (no child elements). */
function isTextLeaf(element) {
  return element.children.length === 0 && element.textContent.trim() !== "";
}

/**
 * Draws all text inside `root` with game fonts and keeps it updated when screens change their text.
 * Inputs, text areas and options keep the browser font, so typing stays native.
 */
export function useGameFonts(root, fonts) {
  const pending = new Set();
  /** Latest drawing of each element; an older one finishing does not reveal the element. */
  const drawings = new WeakMap();

  /** Queues every text element inside a node. */
  const collect = (node) => {
    if (node.nodeType === Node.TEXT_NODE) node = node.parentElement;
    if (!(node instanceof Element)) return;
    const candidates = node.matches(TEXT_SELECTOR) ? [node, ...node.querySelectorAll(TEXT_SELECTOR)] : node.querySelectorAll(TEXT_SELECTOR);
    for (const element of candidates) {
      if (!isTextLeaf(element) || element.closest("[data-native-font]")) continue;
      pending.add(element);
      // Hidden until its glyphs are drawn, so the browser font never shows for a frame.
      element.classList.add(TEXT_PENDING);
    }
  };

  /** Renders the queued elements before the browser paints them; cached words land in the same frame. */
  const flush = () => {
    const elements = [...pending];
    pending.clear();
    for (const element of elements) {
      const raw = isTextLeaf(element) ? element.textContent : element.dataset.rawText;
      const drawing = raw?.trim() ? fonts.render(element, raw, fontOf(element)).catch(() => false) : Promise.resolve();
      drawings.set(element, drawing);
      drawing.then(() => drawings.get(element) === drawing && element.classList.remove(TEXT_PENDING));
    }
  };

  const observer = new MutationObserver((mutations) => {
    for (const mutation of mutations) {
      if (mutation.type === "characterData") collect(mutation.target);
      else if (mutation.type === "attributes") {
        // A row selected or a font changed: draw the text already shown again.
        const target = mutation.target;
        for (const element of [target, ...target.querySelectorAll("[data-game-text]")]) if (element.dataset.gameText) pending.add(element);
      } else {
        collect(mutation.target);
        mutation.addedNodes.forEach(collect);
      }
    }
    if (pending.size) flush();
  });
  observer.observe(root, { childList: true, characterData: true, subtree: true, attributes: true, attributeFilter: ["aria-selected", "data-font", "data-colour"] });
  collect(root);
  flush();
  return observer;
}
