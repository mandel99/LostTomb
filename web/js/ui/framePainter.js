/**
 * Panels, large labels and button frames drawn tile by tile like the original, into one picture per
 * size. A single picture scales without the seams that CSS `border-image` leaves between tiles.
 * Original owners: game/ui/PanelFrame.c (PanelFrameDraw, InnerPanelFrameDraw),
 * game/ui/LabelText.c (LargeLabelDrawAnimated) and game/ui/MenuButtonFrame.c (MenuButtonFrameDraw).
 */
import { canvasUrl } from "../assets/pictureEncoder.js";
import { locateTagImage } from "../core/startup.js";
import { PAINT_PENDING } from "./paintGate.js";

/** Game image tags of the pieces. */
const ImageTag = Object.freeze({ PanelButton: 284, OuterPanel: 401, InnerPanel: 402, ButtonBorder: 443 });

/** Edge length of one tile. */
const TILE = 16;
/** Pieces of one label style (left, middle, right); the focused style follows. */
const LABEL_PIECES = 3;
/** Small labels (LabelDrawAnimated): pieces from picture 40 of the panel button images, three per style. */
const SMALL_LABEL_IMAGES = 40;
/** Offset of the selected button-frame pieces. */
const BORDER_SELECTED_OFFSET = 8;

/**
 * Tile layout of each panel kind (PanelFrameDraw / InnerPanelFrameDraw): image offsets of the corners
 * and edges, the stride of a sheet row, the number of middle columns before the pattern repeats and
 * the last row offset the pattern climbs to.
 */
const PANELS = Object.freeze({
  outer: { tag: ImageTag.OuterPanel, topRight: 11, left: 12, middle: 13, right: 23, row: 12, bottomLeft: 132, bottom: 133, bottomRight: 143, columns: 10, rows: 119 },
  inner: { tag: ImageTag.InnerPanel, topRight: 6, left: 7, middle: 8, right: 13, row: 7, bottomLeft: 42, bottom: 43, bottomRight: 48, columns: 5, rows: 34 },
});

/** Tiles of the pattern before it repeats: columns, rows and the stride of a sheet row (PanelPatternFillNative). */
const PATTERN = Object.freeze({ first: 13, columns: 10, rows: 10, row: 12 });

/**
 * Image offsets of a frameless outer panel, row by row (PanelPatternFillNative).
 * @param {number} widthBlocks width in tiles
 * @param {number} heightBlocks height in tiles
 * @returns {number[][]} image offsets
 */
export function patternTiles(widthBlocks, heightBlocks) {
  return Array.from({ length: heightBlocks }, (_, row) => Array.from({ length: widthBlocks }, (_unused, column) =>
    PATTERN.first + (column % PATTERN.columns) + (row % PATTERN.rows) * PATTERN.row));
}

/** Image offsets of a panel of the given size, row by row (the original's tile cycling). */
export function panelTiles(kind, widthBlocks, heightBlocks) {
  const p = PANELS[kind];
  const tiles = [];
  let verticalOffset = 0;
  for (let row = 0; row < heightBlocks; row++) {
    const line = [];
    let columnOffset = 0;
    const last = row === heightBlocks - 1;
    for (let column = 0; column < widthBlocks; column++) {
      const edge = column === 0 ? "first" : column === widthBlocks - 1 ? "last" : "middle";
      if (row === 0) line.push(edge === "first" ? 0 : edge === "last" ? p.topRight : 1 + columnOffset);
      else if (!last) line.push(edge === "first" ? p.left + verticalOffset : edge === "last" ? p.right + verticalOffset : p.middle + columnOffset + verticalOffset);
      else line.push(edge === "first" ? p.bottomLeft : edge === "last" ? p.bottomRight : p.bottom + columnOffset);
      if (edge === "middle") columnOffset++;
      if (columnOffset >= p.columns) columnOffset = 0;
    }
    tiles.push(line);
    if (row > 0 && !last) verticalOffset += p.row;
    if (verticalOffset > p.rows) verticalOffset = 0;
  }
  return tiles;
}

/** Label piece of block `index` of `blocks`: left, middle or right (DrawLabelBlocks). */
function labelPiece(index, blocks) {
  if (index === 0) return 0;
  return index === blocks - 1 ? 2 : 1;
}

/** Button-frame tiles of a rectangle: [offset, x, y] in pixels (MenuButtonFrameDraw). */
export function borderTiles(width, height) {
  const columns = Math.ceil(width / TILE);
  const rows = Math.ceil(height / TILE);
  const rightCrop = columns * TILE - width;
  const bottomCrop = rows * TILE - height;
  const tiles = [];
  for (let row = 0; row < rows; row++) {
    for (let column = 0; column < columns; column++) {
      const lastColumn = column === columns - 1;
      const x = column * TILE - (lastColumn ? rightCrop : 0);
      let y = row * TILE;
      let offset;
      if (row === 0) offset = column === 0 ? 0 : lastColumn ? 2 : 1;
      else if (row < rows - 1) {
        if (column !== 0 && !lastColumn) continue;
        offset = column === 0 ? 7 : 3;
      } else {
        y -= bottomCrop;
        offset = column === 0 ? 6 : lastColumn ? 4 : 5;
      }
      tiles.push([offset, x, y]);
    }
  }
  return tiles;
}

/** Bitmaps of the tiles already drawn, by library and image index. */
const tileBitmaps = new Map();

/** Returns the bitmap of one tile image, decoding it the first time. */
function tileBitmap(context, library, imageIndex) {
  const key = `${library}#${imageIndex}`;
  if (!tileBitmaps.has(key)) {
    tileBitmaps.set(key, context.sprites.decode(library, imageIndex).then((image) => createImageBitmap(new ImageData(image.data, image.width, image.height))));
  }
  return tileBitmaps.get(key);
}

/** Draws game images of one tag into a picture and returns its PNG blob URL. */
async function drawPicture(context, tag, width, height, pieces) {
  const start = locateTagImage(context.imageTags, tag);
  if (!start) return null;
  const canvas = new OffscreenCanvas(width, height);
  const graphics = canvas.getContext("2d");
  const bitmaps = await Promise.all(pieces.map(([offset]) => tileBitmap(context, start.library, start.imageIndex + offset)));
  pieces.forEach(([, x, y], index) => graphics.drawImage(bitmaps[index], x, y));
  return canvasUrl(canvas);
}

/** Paints and caches frame pictures by kind and size. */
export class FramePainter {
  #context;
  #pictures = new Map();
  /** Decoded pictures, kept so the browser shows a picture at once when it is used again. */
  #decoded = [];

  constructor(context) {
    this.#context = context;
  }

  /** Returns the cached picture for `key`, drawing it with `draw` the first time. */
  #cached(key, draw) {
    if (!this.#pictures.has(key)) {
      this.#pictures.set(key, draw().then(async (url) => {
        if (url) {
          const picture = new Image();
          picture.src = url;
          await picture.decode().catch(() => null);
          this.#decoded.push(picture);
        }
        return url;
      }).catch(() => null));
    }
    return this.#pictures.get(key);
  }

  /** Outer or inner panel of whole blocks. */
  panel(kind, widthBlocks, heightBlocks) {
    return this.#cached(`${kind}:${widthBlocks}x${heightBlocks}`, () => {
      const tiles = kind === "pattern" ? patternTiles(widthBlocks, heightBlocks) : panelTiles(kind, widthBlocks, heightBlocks);
      const pieces = tiles.flatMap((line, row) => line.map((offset, column) => [offset, column * TILE, row * TILE]));
      return drawPicture(this.#context, PANELS[kind]?.tag ?? ImageTag.OuterPanel, widthBlocks * TILE, heightBlocks * TILE, pieces);
    });
  }

  /** Large label of whole blocks, 25 pixels high; `focused` draws the second style. */
  label(blocks, focused) {
    return this.#cached(`label:${blocks}:${focused}`, () => {
      const style = focused ? LABEL_PIECES : 0;
      const pieces = Array.from({ length: blocks }, (_, index) => [style + labelPiece(index, blocks), index * TILE, 0]);
      return drawPicture(this.#context, ImageTag.PanelButton, blocks * TILE, 25, pieces);
    });
  }

  /** Small label of whole blocks in one of its styles (1 is the orange goal label of the briefing). */
  smallLabel(blocks, style, height) {
    return this.#cached(`small:${blocks}:${style}:${height}`, () => {
      const first = SMALL_LABEL_IMAGES + style * LABEL_PIECES;
      const pieces = Array.from({ length: blocks }, (_, index) => [first + labelPiece(index, blocks), index * TILE, 0]);
      return drawPicture(this.#context, ImageTag.PanelButton, blocks * TILE, height, pieces);
    });
  }

  /** Button frame around a rectangle of any pixel size; `selected` draws the highlighted pieces. */
  border(width, height, selected) {
    return this.#cached(`border:${width}x${height}:${selected}`, () => {
      const base = selected ? BORDER_SELECTED_OFFSET : 0;
      const pieces = borderTiles(width, height).map(([offset, x, y]) => [base + offset, x, y]);
      return drawPicture(this.#context, ImageTag.ButtonBorder, width, height, pieces);
    });
  }
}

/** Elements of each kind; buttons are framed unless they are labels or image buttons. */
const KINDS = Object.freeze([
  ["label", ".menu button, .period-list button, .native-frame button.label"],
  ["small-label", ".small-label, .city-build-popup button, .city-overlay-menu button, .city-overlay-sub button"],
  ["pattern", ".city-dropdown"],
  ["outer", ".panel:not(.bare), dialog:not(.native-modal)"],
  ["inner", ".list-view, .scroll-track, .inner-panel, input[type='text']:not(.typing)"],
  ["border", ".panel button, dialog:not(.native-modal) button, .native-frame button:not(.label, .image-button, .plain), .native-frame .border-box"],
]);
/** The city menus draw their strips in style 2 and the focused one in style 1. */
const CITY_MENUS = ".city-build-popup, .city-overlay-menu";
const ALL = KINDS.map(([, selector]) => selector).join(", ");

/** Kind of a painted element, or null. Nested briefing text inside scenario details stays bare. */
function kindOf(element) {
  if (element.matches(".image-button")) return null;
  return KINDS.find(([, selector]) => element.matches(selector))?.[0] ?? null;
}

/** Scale of one game pixel in CSS pixels where `element` is laid out (the city interface has its own). */
function scale(element) {
  return Number.parseFloat(getComputedStyle(element).getPropertyValue("--px")) || 1;
}

/**
 * Paints every panel, label and framed button inside `root` with game pictures sized to the element,
 * and repaints them when they change size. Sets `--paint` and `--paint-hover` on each element.
 */
export function useFramePainter(root, painter) {
  const sizes = new WeakMap();

  /** Paints one element for its current size. */
  const paint = async (element) => {
    const kind = kindOf(element);
    if (!kind) return element.classList.remove(PAINT_PENDING);
    const px = scale(element);
    const width = Math.max(1, Math.round(element.offsetWidth / px));
    const height = Math.max(1, Math.round(element.offsetHeight / px));
    const key = `${kind}:${width}x${height}`;
    if (sizes.get(element) === key) return element.classList.remove(PAINT_PENDING);
    sizes.set(element, key);
    const blocks = (pixels) => Math.max(2, Math.round(pixels / TILE));
    const [normal, hover] =
      kind === "label"
        ? await Promise.all([painter.label(blocks(width), false), painter.label(blocks(width), true)])
        : kind === "border"
          ? await Promise.all([painter.border(width, height, false), painter.border(width, height, true)])
          : kind === "small-label"
            ? await Promise.all([
                painter.smallLabel(blocks(width), Number(element.dataset.labelStyle ?? (element.closest(CITY_MENUS) ? 2 : 1)), height),
                // Small label rows (buttons) switch to the focused style 1 under the pointer.
                element.matches("button") ? painter.smallLabel(blocks(width), 1, height) : null,
              ])
          : [await painter.panel(kind, blocks(width), blocks(height)), null];
    if (sizes.get(element) !== key) return;
    element.classList.remove(PAINT_PENDING);
    if (!normal) return;
    element.style.setProperty("--paint", `url("${normal}")`);
    if (hover) element.style.setProperty("--paint-hover", `url("${hover}")`);
    element.classList.add("painted");
  };

  const resizes = new ResizeObserver((entries) => {
    for (const entry of entries) paint(entry.target);
  });
  /** Starts watching every paintable element inside a node. */
  const watch = (node) => {
    if (!(node instanceof Element)) return;
    for (const element of node.matches(ALL) ? [node, ...node.querySelectorAll(ALL)] : node.querySelectorAll(ALL)) {
      // Hidden until its picture is drawn, so the plain look never shows for a frame.
      if (!element.classList.contains("painted")) element.classList.add(PAINT_PENDING);
      resizes.observe(element);
    }
  };
  new MutationObserver((records) => {
    for (const record of records) record.addedNodes.forEach(watch);
  }).observe(root, { childList: true, subtree: true });
  watch(root);
  // The scale changes all sizes in game pixels at once.
  addEventListener("resize", () => {
    for (const element of root.querySelectorAll(".painted")) paint(element);
  });
}
