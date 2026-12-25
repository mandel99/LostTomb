/**
 * Game textures for the HTML interface. The original draws panels and buttons from 16-pixel
 * tiles (game/ui/PanelFrame.c, MenuButtonFrame.c, LabelText.c). Here the tiles are assembled
 * once into small sheets and handed to CSS as `border-image` sources, so the layout stays
 * responsive while the look comes from the game files.
 */
import { canvasUrl } from "../assets/pictureEncoder.js";
import { locateTagImage } from "../core/startup.js";
import { GameFonts, useGameFonts } from "./gameFont.js";
import { FramePainter, useFramePainter } from "./framePainter.js";

/** Game image tags of the interface pieces (ImageGroups.h). */
const ImageTag = Object.freeze({
  PanelButton: 284,
  OuterPanel: 401,
  InnerPanel: 402,
  ButtonBorder: 443,
});

/** Edge length of one panel tile. */
const TILE = 16;

/** Tiles per row and column of the outer panel sheet (PanelFrameDraw cycles through 12 x 12 tiles). */
const OUTER_PANEL_TILES = 12;
/** Tiles per row and column of the inner panel sheet (InnerPanelFrameDraw cycles through 7 x 7 tiles). */
const INNER_PANEL_TILES = 7;

/** Pieces of one large label style (left, middle, right) and the offset of the focused style. */
const LABEL_PIECES = 3;
/** Offset of the selected button-border set (MenuButtonFrameDraw). */
const BORDER_SELECTED_OFFSET = 8;
/** Button-border pieces laid out as a 3 x 3 sheet; null leaves the centre empty. */
const BORDER_LAYOUT = Object.freeze([
  [0, 1, 2],
  [7, null, 3],
  [6, 5, 4],
]);

/**
 * Returns a PNG blob URL of an image of a game image tag (`offset` images after its first one),
 * or null when the tag is not loaded.
 */
export async function tagImageUrl(context, tag, offset = 0) {
  const location = locateTagImage(context.imageTags, tag, offset);
  return location ? context.sprites.imageUrl(location.library, location.imageIndex) : null;
}

/**
 * Creates an image button (ImageButtonsDraw): the tag's image at `offset`, the next image while the
 * pointer is over it. `label` is read by assistive technology only.
 */
export async function imageButton(context, { tag, offset }, label, onclick) {
  const [normal, focused] = await Promise.all([tagImageUrl(context, tag, offset), tagImageUrl(context, tag, offset + 1)]);
  const picture = document.createElement("img");
  picture.alt = "";
  picture.src = normal ?? "";
  const node = document.createElement("button");
  node.type = "button";
  node.className = "image-button";
  node.setAttribute("aria-label", label);
  node.append(picture);
  node.addEventListener("click", onclick);
  node.addEventListener("pointerenter", () => focused && (picture.src = focused));
  node.addEventListener("pointerleave", () => normal && (picture.src = normal));
  return node;
}

/** Builds a square sheet layout where tile (row, column) is image row * size + column. */
function sheetLayout(size) {
  return Array.from({ length: size }, (_, row) => Array.from({ length: size }, (_, column) => row * size + column));
}

/**
 * Draws images of one tag into a sheet. `layout` holds image offsets per row (null = empty);
 * every column is as wide as its widest image and every row as high as its tallest one.
 * Returns a PNG blob URL, or null when the tag is not loaded.
 */
async function composeSheet(context, tag, layout, baseOffset = 0) {
  const start = locateTagImage(context.imageTags, tag, baseOffset);
  if (!start) return null;
  const images = await Promise.all(
    layout.map((row) =>
      Promise.all(row.map((offset) => (offset === null ? null : context.sprites.decode(start.library, start.imageIndex + offset)))),
    ),
  );
  const columnWidths = layout[0].map((_, column) => Math.max(TILE, ...images.map((row) => row[column]?.width ?? 0)));
  const rowHeights = images.map((row) => Math.max(TILE, ...row.map((image) => image?.height ?? 0)));
  const canvas = new OffscreenCanvas(
    columnWidths.reduce((sum, width) => sum + width, 0),
    rowHeights.reduce((sum, height) => sum + height, 0),
  );
  const graphics = canvas.getContext("2d");
  let y = 0;
  images.forEach((row, rowIndex) => {
    let x = 0;
    row.forEach((image, column) => {
      if (image) graphics.putImageData(new ImageData(image.data, image.width, image.height), x, y);
      x += columnWidths[column];
    });
    y += rowHeights[rowIndex];
  });
  return canvasUrl(canvas);
}

/** CSS custom properties set on the document root, with the sheet each one is built from. */
const TEXTURES = Object.freeze([
  ["--ui-outer-panel", ImageTag.OuterPanel, sheetLayout(OUTER_PANEL_TILES), 0],
  ["--ui-inner-panel", ImageTag.InnerPanel, sheetLayout(INNER_PANEL_TILES), 0],
  ["--ui-button", ImageTag.PanelButton, [[0, 1, 2]], 0],
  ["--ui-button-focus", ImageTag.PanelButton, [[0, 1, 2]], LABEL_PIECES],
  ["--ui-border", ImageTag.ButtonBorder, BORDER_LAYOUT, 0],
  ["--ui-border-selected", ImageTag.ButtonBorder, BORDER_LAYOUT, BORDER_SELECTED_OFFSET],
]);

/**
 * Builds the interface textures from the loaded sprite libraries and switches the page to the
 * textured look (class "game-textures" on <html>). Missing pieces keep the plain CSS fallback.
 */
export async function applyUiTextures(context) {
  const root = document.documentElement;
  for (const [property, tag, layout, offset] of TEXTURES) {
    try {
      const url = await composeSheet(context, tag, layout, offset);
      if (url) root.style.setProperty(property, `url("${url}")`);
    } catch (error) {
      console.warn(`Texture ${property} unavailable:`, error.message);
    }
  }
  root.classList.add("game-textures");
  trackUiScale();
  context.fonts ??= new GameFonts(context);
  context.fontObserver ??= useGameFonts(document.body, context.fonts);
  if (!context.framePainter) {
    context.framePainter = new FramePainter(context);
    useFramePainter(document.body, context.framePainter);
  }
}

/** Native size of the menu pictures the interface is laid over. */
const MENU_WIDTH = 640;
const MENU_HEIGHT = 480;
/** The city interface is laid out for this screen; it is never drawn below this scale (a landscape phone
 * shows the whole 768 pixel high sidebar down to 300 CSS pixels of height). */
const citySize = { width: 1024, height: 768 };
/**
 * Margin between the city screen and the 640 x 480 window area centred on it.
 * @param {number} size width or height of the screen
 * @param {number} area width or height of the area
 * @returns {number} the margin on each side
 */
const areaMargin = (size, area) => (size - area) / 2;
const CITY_MIN_SCALE = 0.4;

/**
 * Sets the screen that the city interface is fitted to (the screen of a display mode) and lays the page out again.
 * @param {number} width screen width in game pixels
 * @param {number} height screen height in game pixels
 * @returns {void}
 */
export function setCityScreenSize(width, height) {
  if (citySize.width === width && citySize.height === height) return;
  Object.assign(citySize, { width, height });
  dispatchEvent(new Event("resize"));
}

/**
 * The screen the city interface is laid out for now, with the corner of the 640 x 480 window area on it. The values follow
 * the display mode, so read them when a window is laid out.
 */
export const cityScreenSize = Object.freeze({
  /** @returns {number} screen width in game pixels */
  get width() { return citySize.width; },
  /** @returns {number} screen height in game pixels */
  get height() { return citySize.height; },
  /** @returns {number} left edge of the window area */
  get left() { return areaMargin(citySize.width, MENU_WIDTH); },
  /** @returns {number} top edge of the window area */
  get top() { return areaMargin(citySize.height, MENU_HEIGHT); },
});

/**
 * Keeps `--px` (one game pixel in CSS pixels) equal to the scale of the menu pictures, which fill the
 * window like `background-size: contain`, so textures and glyphs grow together with the backgrounds.
 */
export function trackUiScale() {
  if (trackUiScale.active) return;
  trackUiScale.active = true;
  // The box every full screen of the game is laid out in. Its size is measured in place of the window's: a phone that
  // hides its bars (entering fullscreen, turning to landscape) can report the window's size late or not announce it, and
  // the sidebar then ends above the bottom of the screen.
  const viewport = document.createElement("div");
  viewport.className = "viewport-probe";
  document.documentElement.append(viewport);
  /** Size the scales were last set for. */
  const used = { width: 0, height: 0 };
  const update = () => {
    const width = viewport.clientWidth || innerWidth;
    const height = viewport.clientHeight || innerHeight;
    Object.assign(used, { width, height });
    const scale = Math.min(width / MENU_WIDTH, height / MENU_HEIGHT);
    document.documentElement.style.setProperty("--px", String(Math.max(0.5, scale)));
    const cityScale = Math.min(width / citySize.width, height / citySize.height);
    document.documentElement.style.setProperty("--city-px", String(Math.max(CITY_MIN_SCALE, cityScale)));
    // The menu windows opened over the city keep the city's pixel size where the screen has room for it.
    document.documentElement.style.setProperty("--over-city-px", String(Math.min(Math.max(CITY_MIN_SCALE, cityScale), Math.max(0.5, scale))));
    // One device pixel in CSS pixels: the city sidebar snaps its pieces to it.
    document.documentElement.style.setProperty("--device-px", `${1 / (devicePixelRatio || 1)}px`);
  };
  update();
  addEventListener("resize", update);
  // A size the window did not announce is announced here, so every part that lays itself out on a resize follows.
  new ResizeObserver(() => {
    if (viewport.clientWidth !== used.width || viewport.clientHeight !== used.height) dispatchEvent(new Event("resize"));
  }).observe(viewport);
}
