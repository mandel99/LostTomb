/**
 * Size and place of the tooltip panels (game/ui/ActiveTooltipLive.c, TooltipTextPanels.c). Pure: all numbers are
 * game pixels in the 1024 x 768 layout; the caller supplies the pointer position and a line breaker.
 */

/** Colours of the panels in RGB565 (the native colour arguments for the 565 pixel mode). */
export const TooltipColour = Object.freeze({
  /** Panel fill and frame. */
  Fill: 48008, Frame: 22688,
  /** Text of the plain panel (also the shadow of the senate rows). */
  Text: 14626,
  /** Text of the composed (overlay) panel: the measuring colour the native draw keeps. */
  ComposedText: 16904,
  /** Face of the senate rows over their shadow. */
  SenateFace: 65338,
});

/** Line height of the rich text and the space the box adds around the lines. */
const LINE_HEIGHT = 16;
const EXTRA_HEIGHT = 10;
/** Frame grows past the text width by this much. */
const BORDER = 20;
/** Left and top padding of the text in the box. */
const PADDING = 5;
const PLAIN_TEXT_TOP = 7;
/** Lines the narrow box holds before it widens. */
const NARROW_LINES = 2;
/** Box widths: plain panel narrow and wide, composed panel narrow and wide. */
const PLAIN_WIDTH = 200;
const PLAIN_WIDE_WIDTH = 300;
const COMPOSED_WIDTH = 220;
const COMPOSED_WIDE_WIDTH = 300;
/** Inner text width is this much less than the box width. */
const PLAIN_TEXT_INSET = 20;
const COMPOSED_TEXT_INSET = 30;
/** Gap between pointer and box at its side. */
const MOUSE_GAP = 20;
/** Pointer rows from this height on put the box above the pointer. */
const LOWER_HALF_Y = 200;

/** Advisor ids with their own plain panel height rule (AdvisorIds.h). */
const Advisor = Object.freeze({ Labor: 1, Trade: 6, Population: 7 });
/** Plain panel y offsets (above the pointer by advisor, below it, above it) per window. */
const PLAIN_ADVISOR_X_GAP = 50;
const ADVISOR_BAR_TOP = 432;
const ADVISOR_ABOVE = Object.freeze({ [Advisor.Labor]: -74, [Advisor.Trade]: -54, [Advisor.Population]: -58 });
const ADVISOR_ABOVE_DEFAULT = -64;
const DONATE_ABOVE = -52;
const LABOR_PRIORITY_BELOW = 40;
const LABOR_PRIORITY_ABOVE = -72;
const CITY_BELOW = 40;
const CITY_ABOVE = -62;
/** Composed panel offsets under and over the pointer. */
const COMPOSED_BELOW = 50;
const COMPOSED_ABOVE = -72;
/** Senate panel: size, right edge test, offsets under and over the pointer, rows, row height and value column. */
const SENATE_WIDTH = 180;
const SENATE_HEIGHT = 120;
const SENATE_RIGHT_EDGE = 200;
const SENATE_BELOW = 10;
const SENATE_ABOVE = -32;
const SENATE_ROW_HEIGHT = 14;
const SENATE_VALUE_X = 140;
/** Text group of the senate rows and the entries of their labels. */
export const SENATE_TEXT_GROUP = 68;
export const SENATE_LABELS = Object.freeze([135, 136, 137, 138, 139, 142]);
/** Rows that show a percent sign after the value (unemployment and tax). */
export const SENATE_PERCENT_ROWS = Object.freeze([true, false, false, false, false, true]);

/**
 * Converts an RGB565 colour to CSS as the display shows it (each channel scaled to 255 and truncated; the reference
 * screenshots show the panel fill as 189, 113, 65).
 * @param {number} value colour in RGB565
 * @returns {string} CSS rgb colour
 */
export function rgb565Css(value) {
  const channel = (part, maximum) => Math.trunc((part * 255) / maximum);
  return `rgb(${channel(value >> 11, 31)}, ${channel((value >> 5) & 63, 63)}, ${channel(value & 31, 31)})`;
}

/**
 * Lays out the plain hover panel (kind 0 of TooltipDrawActiveLive).
 * @param {object} input
 *   breakLines(width) (lines of the text for a text width), mouseX, mouseY, window ("city", "advisors",
 *   "donate", "laborPriority", ...), originX, originY (the origin of the 640 x 480 area), advisor (advisor id)
 * @returns {{x: number, y: number, width: number, height: number, text: {x: number, y: number, width: number}, lines: Array}}
 *   frame box (the frame is `width` pixels wide), text origin and the broken lines
 */
export function layoutPlainPanel(input) {
  let width = PLAIN_WIDTH;
  let lines = input.breakLines(width - PLAIN_TEXT_INSET);
  if (lines.length > NARROW_LINES) {
    width = PLAIN_WIDE_WIDTH;
    lines = input.breakLines(width - PLAIN_TEXT_INSET);
  }
  const height = lines.length * LINE_HEIGHT + EXTRA_HEIGHT;
  const { mouseX, mouseY, window } = input;
  const left = mouseX < input.originX + width + 100;
  const above = mouseY < input.originY + LOWER_HALF_Y;
  let x = left ? mouseX + (window === "advisors" ? PLAIN_ADVISOR_X_GAP : MOUSE_GAP) : mouseX - width - MOUSE_GAP;
  let y;
  if (window === "advisors") {
    y = input.originY + ADVISOR_BAR_TOP;
    if (mouseY < y) y = mouseY + (ADVISOR_ABOVE[input.advisor] ?? ADVISOR_ABOVE_DEFAULT);
  } else if (window === "donate") y = mouseY + DONATE_ABOVE;
  else if (window === "laborPriority") {
    y = mouseY + (above ? LABOR_PRIORITY_BELOW : LABOR_PRIORITY_ABOVE);
    x = mouseX - Math.trunc(width / 2) - 10;
  } else y = mouseY + (above ? CITY_BELOW : CITY_ABOVE);
  return { x, y, width: width + BORDER, height, text: { x: x + PADDING, y: y + PLAIN_TEXT_TOP, width: width - PLAIN_TEXT_INSET }, lines };
}

/**
 * Lays out the composed text panel the overlay tooltips use (TooltipDrawComposedTextBox).
 * @param {object} input breakLines(width), mouseX, mouseY
 * @returns {{x: number, y: number, width: number, height: number, text: {x: number, y: number, width: number}, lines: Array}} the box
 */
export function layoutComposedPanel(input) {
  let width = COMPOSED_WIDTH;
  let lines = input.breakLines(width - COMPOSED_TEXT_INSET);
  if (lines.length > NARROW_LINES) {
    width = COMPOSED_WIDE_WIDTH;
    lines = input.breakLines(width - COMPOSED_TEXT_INSET);
  }
  const height = lines.length * LINE_HEIGHT + EXTRA_HEIGHT;
  const { mouseX, mouseY } = input;
  const x = mouseX < width + BORDER ? mouseX + MOUSE_GAP : mouseX - width - MOUSE_GAP;
  const y = mouseY >= LOWER_HALF_Y ? mouseY + COMPOSED_ABOVE : mouseY + COMPOSED_BELOW;
  return { x, y, width: width + BORDER, height, text: { x: x + PADDING, y: y + PLAIN_TEXT_TOP, width: width - COMPOSED_TEXT_INSET }, lines };
}

/**
 * Lays out the senate panel (TooltipDrawSenate): its box and the label and value positions of its six rows.
 * @param {{mouseX: number, mouseY: number}} input pointer position
 * @returns {{x: number, y: number, width: number, height: number, rows: Array<{labelX: number, valueX: number, y: number}>}} the box
 */
export function layoutSenatePanel(input) {
  const { mouseX, mouseY } = input;
  const x = mouseX < SENATE_RIGHT_EDGE ? mouseX + MOUSE_GAP : mouseX - SENATE_RIGHT_EDGE;
  const y = mouseY >= LOWER_HALF_Y ? mouseY + SENATE_ABOVE : mouseY + SENATE_BELOW;
  const rows = SENATE_LABELS.map((_, row) => ({ labelX: x + PADDING, valueX: x + SENATE_VALUE_X, y: y + PADDING + row * SENATE_ROW_HEIGHT }));
  return { x, y, width: SENATE_WIDTH, height: SENATE_HEIGHT, rows };
}

/** Small panel (luxury and walker goods, game/ui/TooltipGoods.c DrawSmallBox): height, text padding, gaps to the pointer. */
const SMALL_HEIGHT = 20;
const SMALL_PADDING = 5;
const SMALL_BELOW = 10;
const SMALL_ABOVE = -32;
/** Luxury panel: width of each kind and the extra width; the walker panel adds this to the text width. */
const LUXURY_KIND_WIDTH = 60;
const LUXURY_EXTRA_WIDTH = 50;
const WALKER_EXTRA_WIDTH = 20;

/**
 * Width of the luxury panel for a number of kinds (TooltipDrawLuxuryGoods).
 * @param {number} kinds number of luxury kinds the cities offer
 * @returns {number} the box width
 */
export const luxuryPanelWidth = (kinds) => kinds * LUXURY_KIND_WIDTH + LUXURY_EXTRA_WIDTH;

/**
 * Width of the walker goods panel for its text (TooltipDrawWalkerGoods).
 * @param {number} textWidth pen advance of the text
 * @returns {number} the box width
 */
export const walkerPanelWidth = (textWidth) => textWidth + WALKER_EXTRA_WIDTH;

/**
 * Lays out the small one-line panel (DrawSmallBox).
 * @param {{mouseX: number, mouseY: number, width: number}} input pointer position and box width
 * @returns {{x: number, y: number, width: number, height: number, text: {x: number, y: number}}} the box
 */
export function layoutSmallPanel(input) {
  const { mouseX, mouseY, width } = input;
  const x = mouseX < width + MOUSE_GAP ? mouseX + MOUSE_GAP : mouseX - width - MOUSE_GAP;
  const y = mouseY < LOWER_HALF_Y ? mouseY + SMALL_BELOW : mouseY + SMALL_ABOVE;
  return { x, y, width, height: SMALL_HEIGHT, text: { x: x + SMALL_PADDING, y: y + SMALL_PADDING } };
}
