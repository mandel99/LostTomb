/**
 * The empire map window (EmpireMapDrawLive, EmpireWindowDrawFrame, EmpireWindowDrawCityTradeLive): the
 * full-screen city window with the empire map on a canvas, scrolled by drag (mouse or touch), the city
 * names, labels and trade routes drawn over it, and the trade panel of the selected city at the bottom.
 */
import { el, place } from "../dom.js";
import { nativeWindow } from "../dialogs.js";
import { tagImageUrl } from "../uiTextures.js";
import { locateRuntimeImage } from "../../core/startup.js";
import { border, centred, gameText, penLine, text } from "../advisors/advisorPage.js";
import { openAdvisors, Advisor } from "../advisors/advisorWindow.js";
import { FontColour } from "../gameFont.js";
import { troopMarkerPlacement } from "../../sim/legionRequests.js";
import {
  EmpireCityType, EmpireObjectKind, EmpireRouteKind, adjustedLimit, hasTradeLimit, isTradingCity,
  openTradeRoute, raTradeValues, readEmpire, routeIsOpen, tradeRoutePopup,
} from "../../sim/empire.js";
import { familyPopup } from "../popups.js";
import { refreshEmpireObjectImages } from "../../sim/empireCityImage.js";
import { groupRuntimeId } from "../../sim/buildingImages.js";
import { tradeRouteOpenedWindow } from "./tradeRouteOpened.js";

/** The screen the window fills (EmpireWindowDraw* use the screen size), the 640 x 480 frame centred on it, and the map's content size (the native world content values). */
const SCREEN_WIDTH = 1024;
const SCREEN_HEIGHT = 768;
const FRAME_LEFT = (SCREEN_WIDTH - 640) / 2;
const FRAME_TOP = (SCREEN_HEIGHT - 480) / 2;
const CONTENT_WIDTH = 1200;
const CONTENT_HEIGHT = 1600;
/** Viewport insets: 16 pixels on the left, top and right; the bottom leaves room for the trade panel. */
const INSET_X = 16;
const INSET_Y = 16;
const INSET_BOTTOM = 130;
const VIEW_WIDTH = SCREEN_WIDTH - 2 * INSET_X;
const VIEW_HEIGHT = SCREEN_HEIGHT - INSET_Y - INSET_BOTTOM;
/** Pointer travel in pixels that turns a press into a drag. */
const DRAG_THRESHOLD = 4;
/** Image tags (image groups) of the window. */
const ImageTag = Object.freeze({
  Arrows: 440, Border: 441, Banner: 491, Dots: 418, Land: 447, Ship: 448, Resources: 713, EmpireMap: 576,
  Buttons: 403, Commerce: 375,
});
/** Image offsets of the world-map buttons (nativeWorldMapButtons): help is image 0 and exit image 4 of the Buttons group, the commerce overseer image 12 of group 375. */
const ButtonImage = Object.freeze({ Help: 0, Exit: 4, Commerce: 12 });
/** Help sits 20 pixels from the left edge; the exit 44 pixels from the right edge; both 44 pixels above the bottom. */
const HELP_BUTTON = Object.freeze({ left: 20, size: 27 });
/** Trade (commerce) button: 20 pixels from the left edge, 110 pixels above the bottom, 28 pixels square. */
const COMMERCE_BUTTON = Object.freeze({ left: 20, bottom: 110, size: 28 });
const EXIT_BUTTON = Object.freeze({ inset: 44, size: 24 });
/** Border pieces: their image offsets from the first picture of the border group (EmpireWindowDrawBorder). */
const BorderPiece = Object.freeze({ Vertical: 0, Horizontal: 1, Corner: 2, Band: 3 });
/** Border tile sizes: bottom bands of 70 pixels, horizontal runs of 86, edge pieces 16 pixels wide. */
const BAND_TILE = 70;
const RUN_TILE = 86;
const EDGE = 16;
/** Rows counted up from the bottom: the bottom panel's band rows, the horizontal pieces and the corners. */
const BAND_ROWS = Object.freeze([120, 80, 40]);
const HORIZONTAL_ROWS = Object.freeze([130, 16]);
/** The selected city's name under the map (EmpireWindowDrawCityName): its width and distance from the bottom. */
const NAME_WIDTH = 332;
const NAME_FROM_BOTTOM = 118;
/** Bitmap text is drawn this many pixels below its native position (BitmapFontDrawGlyph), as in advisorPage. */
const TEXT_DROP = 3;
/** Colour of the map labels in RGB565 (the native pixel-mode colour 43786, about rgb(172, 97, 82)). */
const LABEL_COLOUR = 43786;
/** Banner frames of a trading city: the frames read from the banner group (the native frame comes from the sprite animation record, SpriteAnimationNextFrame; the web reads four frames). */
const BANNER_FRAMES = 4;
/** Text groups: trade panel, city names and map labels. */
const TRADE_TEXTS = 47;
const CITY_NAMES = 195;
/** Window area used by the native borders and the title (640 x 480). */
const WINDOW_WIDTH = SCREEN_WIDTH;
const WINDOW_HEIGHT = SCREEN_HEIGHT;
const LABEL_TEXTS = 196;
/** Trade panel text entries (group 47). */
const Entry = Object.freeze({
  Hint: 9, BuysHeader: 4, SellsHeader: 5, OpenBuys: 10, OpenSells: 11, Separator: 12,
  LandRoute: 6, SeaRoute: 7,
});
/** Resource codes in the trade panel: the native loop runs from 1 to 35. */
const FIRST_RESOURCE = 1;
const LAST_RESOURCE = 35;
/** Trade panel layout in area pixels (the native positions for the 640 x 480 area). */
const PANEL_LEFT = (SCREEN_WIDTH - 500) / 2;
const PANEL_TOP = SCREEN_HEIGHT - 108;
const HINT_TOP = SCREEN_HEIGHT - 76;
const HINT_WIDTH = 640;
const CENTRE_LEFT = (SCREEN_WIDTH - 240) / 2;
const CENTRE_WIDTH = 240;
const CENTRE_TOP = SCREEN_HEIGHT - 46;
const DIVIDER_OFFSET = 240;
const DIVIDER_TOP = 15;
const DIVIDER_HEIGHT = 75;
const ROW_STEP = 20;
const COLUMN_STEP = 135;
const BUY_COLUMN_OFFSET = 280;
const BUY_HEADER_OFFSET = 380;
const SELL_HEADER_OFFSET = 30;
const OPEN_ROW_TOP = 15;
const OPEN_NUMBER_DROP = 8;
const INSET_WIDTH = 19;
const INSET_HEIGHT = 17;
const ITEM_WIDTH = 32;
/** Side of the hover box of an open-route resource slot (EmpireTooltipColumnResource). */
const OPEN_TIP_SIZE = 26;
/** Image focus ids of the three buttons of the world map: help, exit and trade advisor (the native tooltip ids 10 to 12). */
const TipImage = Object.freeze({ Help: 10, Exit: 11, Commerce: 12 });
const CLOSED_ICON_LEFT = 100;
const CLOSED_ARROW_LEFT = 113;
const CLOSED_TEXT_LEFT = 50;
const CLOSED_BUY_ROW = 50;
const CLOSED_SELL_ROW = 28;
const CLOSED_SELL_TEXT = 33;
const CLOSED_BUY_TEXT = 53;
const BUTTON_LEFT = 50;
const BUTTON_TOP = 68;
const BUTTON_WIDTH = 400;
const BUTTON_HEIGHT = 20;
const COST_LEFT = 60;
const COST_TOP = 73;
/** Text group of the cost's money word (InfoTextDrawAmount group 8: entry 0 singular, entry 1 plural). */
const MONEY_GROUP = 8;
/** Route ids below this name a route; the native draws the route kind text only for them. */
const ROUTE_LIMIT = 50;
const FIRST_ITEM_LEFT = 18;
/** Map name and label placement. */
const LABEL_WIDTH = 90;
const LABEL_DROP = 10;
const NAME_BELOW = 5;
/** Arrow picture by limit: above the high bound is the third, above the low bound the second. */
const ARROW_HIGH = 25;
const ARROW_LOW = 15;
/** Resources shown unscaled (the native Scaled table); the others show stored hundredths. */
const UNSCALED_RESOURCES = Object.freeze([10, 24, 25, 26, 28, 30, 35, 36]);
const SCALE = 100;
/** Trade panel hint entry of the non-trading city types. */
const HINT_BY_TYPE = Object.freeze({ [EmpireCityType.Ours]: 1, [EmpireCityType.Pharaoh]: 19, [EmpireCityType.Egyptian]: 13 });
/** Pointer-down position and state. */
const NO_PRESS = null;


/** Decoded pictures of the empire window, kept for the whole game so a later opening draws at once. */
const pictureCache = new Map();

/**
 * Loads an image once and caches the promise, so every redraw reuses the decoded picture.
 * @param {Map<string, Promise<HTMLImageElement|null>>} cache picture cache
 * @param {string|null} url picture address, or null when the game has no such picture
 * @returns {Promise<HTMLImageElement|null>} the decoded picture or null
 */
function loadPicture(cache, url) {
  if (!url) return Promise.resolve(null);
  if (!cache.has(url)) {
    cache.set(url, new Promise((resolve) => {
      const picture = new Image();
      picture.onload = () => resolve(picture);
      picture.onerror = () => resolve(null);
      picture.src = url;
    }));
  }
  return cache.get(url);
}

/**
 * Address of a runtime image id (the object pictures of the map), or null when no library holds it.
 * @param {object} context render context with runtimeImages and sprites
 * @param {number} id runtime image id
 * @returns {Promise<string|null>} the picture address
 */
async function runtimeImageUrl(context, id) {
  const location = locateRuntimeImage(context.runtimeImages, id);
  return location ? context.sprites.imageUrl(location.library, location.imageIndex) : null;
}

/**
 * Loads every picture of the map and the trade panel before the window opens.
 * @param {object} context render context
 * @param {object[]} objects decoded empire objects
 * @param {Map<string, Promise<HTMLImageElement|null>>} cache picture cache
 * @returns {Promise<object>} the pictures by role
 */
async function loadArt(context, objects, cache) {
  const tag = (group, offset) => tagImageUrl(context, group, offset);
  const ids = [...new Set(objects.filter((o) => o.imageId > 0 && o.kind !== EmpireObjectKind.Label
    && o.kind !== EmpireObjectKind.InvasionPoint).map((o) => o.imageId))];
  const [background, dots, land, ship] = await Promise.all([
    tag(ImageTag.EmpireMap, 0), tag(ImageTag.Dots, 1), tag(ImageTag.Land, 0), tag(ImageTag.Ship, 0),
  ]);
  const banners = await Promise.all(Array.from({ length: BANNER_FRAMES }, (_, i) => tag(ImageTag.Banner, i)));
  const resources = await Promise.all(Array.from({ length: LAST_RESOURCE + 1 }, (_, r) => tag(ImageTag.Resources, r)));
  const arrows = await Promise.all([0, 1, 2].map((i) => tag(ImageTag.Arrows, i)));
  const borders = await Promise.all([0, 1, 2, 3].map((i) => tag(ImageTag.Border, i)));
  const buttonUrls = await Promise.all([tag(ImageTag.Buttons, ButtonImage.Help), tag(ImageTag.Buttons, ButtonImage.Exit), tag(ImageTag.Commerce, ButtonImage.Commerce)]);
  const buttons = await Promise.all(buttonUrls.map((url) => loadPicture(cache, url)));
  const objectUrls = await Promise.all(ids.map(async (id) => [id, await runtimeImageUrl(context, id)]));
  const load = (url) => loadPicture(cache, url);
  const objectPictures = new Map(await Promise.all(objectUrls.map(async ([id, url]) => [id, await load(url)])));
  return {
    background: await load(background),
    dots: await load(dots),
    land: await load(land),
    ship: await load(ship),
    banners: await Promise.all(banners.map(load)),
    resources: await Promise.all(resources.map(load)),
    arrows: await Promise.all(arrows.map(load)),
    border: await Promise.all(borders.map(load)),
    buttons,
    objects: objectPictures,
  };
}

/**
 * Whether a route is drawn on the map: it is in use, has its path and its city is open.
 * @param {object} route decoded route
 * @param {object[]} objects decoded objects
 * @returns {boolean} true when the route is drawn
 */
export function routeDrawn(route, objects) {
  return route.inUse && route.path.length > 0 && routeIsOpen(objects, route.index);
}

/**
 * Keeps a scroll offset inside the map as the native boundary check does (EmpireCheckScrollBoundaries): a
 * negative offset becomes zero, and an offset at or past the bound (content size minus the viewport) becomes
 * the bound minus one.
 * @param {number} value scroll offset
 * @param {number} content content size on that axis
 * @param {number} view viewport size on that axis
 * @returns {number} the clamped scroll offset
 */
export function clampScroll(value, content, view) {
  if (value < 0) return 0;
  const bound = content - view;
  return bound <= value ? bound - 1 : value;
}

/**
 * Top-left position and CSS transform of a city name for its anchor (textAlign: 0 left of the picture,
 * 1 above, 2 right, 3 below). The position is in viewport pixels.
 * @param {object} object city object
 * @param {number} sx picture left in the viewport
 * @param {number} sy picture top in the viewport
 * @returns {{left: number, top: number, transform: string}} the name placement
 */
export function namePlacement(object, sx, sy) {
  const w = object.imageWidth;
  const h = object.imageHeight;
  if (object.textAlign === 0) return { left: sx, top: sy + h / 2, transform: "translate(-100%, 0)" };
  if (object.textAlign === 1) return { left: sx + w / 2, top: sy - LABEL_DROP, transform: "translate(-50%, 0)" };
  if (object.textAlign === 2) return { left: sx + w, top: sy + h / 2, transform: "translate(0, 0)" };
  return { left: sx + w / 2, top: sy + h + NAME_BELOW, transform: "translate(-50%, 0)" };
}

/** Pixels around an object picture that still pick it (EmpireHitTesting.c HitPadding). */
const HIT_PADDING = 8;
/** A left press picks an object only nearer than this to its centre (NearbyDistance). */
const NEARBY_DISTANCE = 30;

/**
 * The object a left press picks (EmpireFindNearestTarget, FindObject): of every object whose picture, widened by
 * HIT_PADDING on each side, holds the point, the first one with the smallest distance to its centre, the larger
 * of the two axis distances, below NEARBY_DISTANCE. Objects of every kind take part.
 * @param {object[]} objects decoded objects, in record order
 * @param {{x: number, y: number}} world point in world coordinates
 * @returns {object|null} the picked object or null
 */
export function objectAt(objects, world) {
  let best = null;
  let bestDistance = NEARBY_DISTANCE;
  for (const object of objects) {
    if (world.x < object.x - HIT_PADDING || world.x >= object.x + object.imageWidth + HIT_PADDING
      || world.y < object.y - HIT_PADDING || world.y >= object.y + object.imageHeight + HIT_PADDING) continue;
    const centreX = object.x + Math.trunc(object.imageWidth / 2);
    const centreY = object.y + Math.trunc(object.imageHeight / 2);
    const distance = Math.max(Math.abs(world.x - centreX), Math.abs(world.y - centreY));
    if (distance < bestDistance) {
      best = object;
      bestDistance = distance;
    }
  }
  return best;
}

/**
 * Resources drawn in a trade row, in code order: those in the city's list that have a trade limit.
 * @param {object} city city object
 * @param {number[][]} limits trade limit rows
 * @param {boolean} buying true for the bought list, false for the sold list
 * @param {{bonus: number, penalty: number, minorPenalty: number}} ra RA trade values
 * @returns {number[]} resource codes
 */
export function tradeRowResources(city, limits, buying, ra) {
  const list = buying ? city.bought : city.sold;
  const out = [];
  for (let r = FIRST_RESOURCE; r <= LAST_RESOURCE; r += 1) {
    if (list.includes(r) && hasTradeLimit(city, limits, r, ra)) out.push(r);
  }
  return out;
}

/**
 * Amount shown for a resource: stored hundredths unless the resource is unscaled (the native Scaled table).
 * @param {number} resource resource code
 * @param {number} value stored amount
 * @returns {number} the displayed amount
 */
export function displayedAmount(resource, value) {
  return UNSCALED_RESOURCES.includes(resource) ? value : value * SCALE;
}

/**
 * Picture of a resource or arrow at (x, y) of the area; nothing when the game has no such picture.
 * @param {HTMLImageElement|null} pic decoded picture
 * @param {number} x left in the area
 * @param {number} y top in the area
 * @returns {HTMLElement|null} the image node
 */
function picture(pic, x, y) {
  if (!pic) return null;
  return place(el("img", { alt: "", class: "advisor-sprite", src: pic.src }), x, y);
}

/**
 * Arrow of a trade limit: none for a zero limit, otherwise the picture of its size.
 * @param {object} pictures loaded pictures
 * @param {number} limit trade limit
 * @param {number} x left in the area
 * @param {number} y top in the area
 * @returns {HTMLElement|null} the arrow node
 */
function arrow(pictures, limit, x, y) {
  if (limit <= 0) return null;
  const index = limit > ARROW_HIGH ? 2 : limit > ARROW_LOW ? 1 : 0;
  return picture(pictures.arrows[index], x, y);
}

/**
 * The inset frame of a resource slot (19 x 17 pixels).
 * @param {number} x left in the area
 * @param {number} y top in the area
 * @returns {HTMLElement} the frame node
 */
function inset(x, y) {
  return place(el("div", { class: "border-box" }), x, y, INSET_WIDTH, INSET_HEIGHT);
}

/**
 * Invisible box over a traded resource whose hover shows the resource name (EmpireTradeTooltipResource): the
 * closed rows test 19 x 17 pixels at the slot, the open columns 26 x 26 pixels.
 * @param {number} x left in the area
 * @param {number} y top in the area
 * @param {number} width box width in pixels
 * @param {number} height box height in pixels
 * @param {{resource: number, bought: boolean, nameId: number}} hit the resource, side and the city's name id
 * @returns {HTMLElement} the box node
 */
function tipBox(x, y, width, height, { resource, bought, nameId }) {
  const node = place(el("div", { class: "empire-tip-box" }), x, y, width, height);
  node.dataset.tipResource = String(resource);
  node.dataset.tipBought = bought ? "1" : "0";
  node.dataset.tipNameId = String(nameId);
  return node;
}

/**
 * Cost line of a closed trading city (EmpireWindowDrawCityTradeLive): the cost as an amount (InfoTextDrawAmount: the
 * pen restarts, a blank-prefixed number and the singular or plural money word) at x 60, then the land or sea route text
 * where the pen stopped, for a city with a route.
 * @param {object} context the port context with the texts and fonts
 * @param {object} view window view
 * @returns {Promise<{index: number, nodes: HTMLElement[]}|null>} the line of the selected city, or null without one
 */
async function costLineNodes(context, view) {
  const city = view.selected >= 0 ? view.objects[view.selected] : null;
  if (!city || !isTradingCity(city.cityType) || city.isOpen) return null;
  const runs = [{ amount: { value: city.costToOpen, word: (plural) => gameText(context, MONEY_GROUP, plural ? 1 : 0) } }];
  if (city.routeId < ROUTE_LIMIT) {
    const entry = view.routes[city.routeId]?.kind === EmpireRouteKind.Land ? Entry.LandRoute : Entry.SeaRoute;
    runs.push({ text: view.texts(TRADE_TEXTS, entry) });
  }
  return { index: city.index, nodes: await penLine(context, PANEL_LEFT + COST_LEFT, PANEL_TOP + COST_TOP, runs, "Black") };
}

/**
 * Trade panel of the selected city (EmpireWindowDrawCityTradeLive): the hint when no city is selected or
 * a non-trading city, the closed rows with the open-route button, or the open rows.
 * @param {object} view window view
 * @returns {HTMLElement[]} panel nodes in area coordinates
 */
function tradePanel(view) {
  const { texts, objects, limits, traded, pictures, state, onOpenRoute } = view;
  const city = view.selected >= 0 ? objects[view.selected] : null;
  if (!city) return [centred(0, HINT_TOP, HINT_WIDTH, texts(TRADE_TEXTS, Entry.Hint))];
  // A picked object that is not a city draws nothing in the panel (EmpireWindowDrawInfoPanel).
  if (city.kind !== EmpireObjectKind.City) return [];
  if (!isTradingCity(city.cityType)) {
    const hint = HINT_BY_TYPE[city.cityType] ?? 0;
    return [centred(CENTRE_LEFT, CENTRE_TOP, CENTRE_WIDTH, texts(TRADE_TEXTS, hint))];
  }
  const ra = raTradeValues(state);
  const nodes = [];
  const x = PANEL_LEFT;
  const y = PANEL_TOP;
  if (!city.isOpen) {
    nodes.push(text(x + CLOSED_TEXT_LEFT, y + CLOSED_SELL_TEXT, texts(TRADE_TEXTS, Entry.SellsHeader)));
    nodes.push(text(x + CLOSED_TEXT_LEFT, y + CLOSED_BUY_TEXT, texts(TRADE_TEXTS, Entry.BuysHeader)));
    for (const buying of [false, true]) {
      let width = 0;
      const row = y + (buying ? CLOSED_BUY_ROW : CLOSED_SELL_ROW);
      const iconTop = row + (buying ? 0 : 1);
      for (const r of tradeRowResources(city, limits, buying, ra)) {
        nodes.push(inset(x + CLOSED_ICON_LEFT + width, row));
        nodes.push(tipBox(x + CLOSED_ICON_LEFT + width, row, INSET_WIDTH, INSET_HEIGHT, { resource: r, bought: buying, nameId: city.nameId }));
        nodes.push(picture(pictures.resources[r], x + CLOSED_ICON_LEFT + 1 + width, iconTop));
        nodes.push(arrow(pictures, adjustedLimit(city, limits, r, ra), x + CLOSED_ARROW_LEFT + width, iconTop));
        width += ITEM_WIDTH;
      }
    }
    nodes.push(border(x + BUTTON_LEFT, y + BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT));
    // The cost amount and the route kind text, prepared with the font pen when the city was selected (costLine).
    if (view.costLine?.index === city.index) nodes.push(...view.costLine.nodes.map((node) => node.cloneNode(true)));
    const route = el("button", {
      type: "button", class: "empire-open", disabled: !onOpenRoute,
      "aria-label": `${city.costToOpen}`,
      onclick: () => onOpenRoute?.(city.index),
    });
    Object.assign(route.style, { background: "transparent", border: "0", padding: "0" });
    nodes.push(place(route, x + BUTTON_LEFT, y + BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT));
    return nodes;
  }
  for (const buying of [false, true]) {
    const left = x + (buying ? BUY_COLUMN_OFFSET : 0);
    const headerEntry = buying ? Entry.OpenBuys : Entry.OpenSells;
    nodes.push(text(x + (buying ? BUY_HEADER_OFFSET : SELL_HEADER_OFFSET), y, texts(TRADE_TEXTS, headerEntry)));
    let column = 0;
    let rowY = y + OPEN_ROW_TOP;
    for (const r of tradeRowResources(city, limits, buying, ra)) {
      const cx = left + column * COLUMN_STEP;
      const limit = adjustedLimit(city, limits, r, ra);
      const tradedAmount = traded[city.routeId]?.[r] ?? 0;
      const cap = Math.max(limit, tradedAmount);
      nodes.push(inset(cx, rowY + (buying ? 0 : 1)));
      nodes.push(tipBox(cx, rowY, OPEN_TIP_SIZE, OPEN_TIP_SIZE, { resource: r, bought: buying, nameId: city.nameId }));
      nodes.push(picture(pictures.resources[r], cx + 1, rowY + (buying ? 1 : 2)));
      nodes.push(arrow(pictures, limit, cx + 13, rowY));
      // The sold-and-bought goods show no amounts in the sold list (EmpireWindowDrawCityTradeLive).
      const hidden = !buying && city.sold.includes(r) && city.bought.includes(r);
      if (!hidden) {
        const numbers = `${displayedAmount(r, tradedAmount)} ${texts(TRADE_TEXTS, Entry.Separator)} ${displayedAmount(r, cap)}`;
        nodes.push(text(cx + FIRST_ITEM_LEFT, rowY + OPEN_NUMBER_DROP, numbers, "Small"));
      }
      column += 1;
      if (column === 2) {
        column = 0;
        rowY += ROW_STEP;
      }
    }
  }
  nodes.push(place(el("div", { class: "empire-divider" }), x + DIVIDER_OFFSET, y + DIVIDER_TOP, 1, DIVIDER_HEIGHT));
  return nodes;
}

/**
 * Start positions of a run of pieces across `length` (EmpireWindowDrawBorder): one per whole tile from the
 * start, then one flush with the far edge.
 * @param {number} length run length in pixels
 * @param {number} tile piece size in pixels
 * @returns {number[]} start positions
 */
function runPositions(length, tile) {
  const positions = Array.from({ length: Math.floor(length / tile) }, (_, i) => i * tile);
  return [...positions, length - tile];
}

/**
 * Border of the window (EmpireWindowDrawBorder): bottom bands, horizontal runs at the top, above the bottom
 * panel and at the bottom, vertical edges from the top corner, and the corner pieces.
 * @param {Array<HTMLImageElement|null>} borders loaded border pictures by BorderPiece role
 * @returns {Array<HTMLElement|null>} border nodes in area coordinates
 */
function borderNodes(borders) {
  const piece = (role, x, y) => picture(borders[role], x, y);
  const bandRows = BAND_ROWS.map((row) => WINDOW_HEIGHT - row);
  const runRows = [0, ...HORIZONTAL_ROWS.map((row) => WINDOW_HEIGHT - row)];
  const edgeRows = [...Array.from({ length: Math.floor(WINDOW_HEIGHT / RUN_TILE) }, (_, i) => EDGE + i * RUN_TILE),
    WINDOW_HEIGHT - RUN_TILE];
  const right = WINDOW_WIDTH - EDGE;
  const nodes = [];
  for (const x of runPositions(WINDOW_WIDTH, BAND_TILE)) for (const y of bandRows) nodes.push(piece(BorderPiece.Band, x, y));
  for (const x of runPositions(WINDOW_WIDTH, RUN_TILE)) for (const y of runRows) nodes.push(piece(BorderPiece.Horizontal, x, y));
  for (const y of edgeRows) nodes.push(piece(BorderPiece.Vertical, 0, y), piece(BorderPiece.Vertical, right, y));
  for (const y of runRows) nodes.push(piece(BorderPiece.Corner, 0, y), piece(BorderPiece.Corner, right, y));
  return nodes;
}

/**
 * The selected city's name centred under the map (EmpireWindowDrawCityName), when a city is selected.
 * @param {object} view window view
 * @returns {HTMLElement[]} the name node, or an empty list
 */
function cityTitle(view) {
  const city = view.selected >= 0 ? view.objects[view.selected] : null;
  if (!city || city.kind !== EmpireObjectKind.City) return [];
  const left = (WINDOW_WIDTH - NAME_WIDTH) / 2;
  return [centred(left, WINDOW_HEIGHT - NAME_FROM_BOTTOM, NAME_WIDTH, view.texts(CITY_NAMES, city.nameId), "Title")];
}

/**
 * One map label line, centred in the label width at a viewport position (native Centered, glyphs dropped by
 * TEXT_DROP).
 * @param {string} label label text
 * @param {number} x left of the label box in the viewport
 * @param {number} y native top of the text in the viewport
 * @param {number} colour text colour in RGB565
 * @returns {HTMLElement} the label node
 */
function labelNode(label, x, y, colour) {
  const node = place(el("span", { class: "empire-label", "data-font": "Small", "data-colour": String(colour) }, label), x, y - TEXT_DROP, LABEL_WIDTH);
  node.style.textAlign = "center";
  return node;
}

/**
 * Draws the scene into the viewport: the map picture, the open routes, the objects with their pictures,
 * the city banners and the names (the native EmpireMapDrawLive on the world map).
 * @param {object} view window view
 */
function paintScene(view) {
  const { canvas, labels, scroll, pictures, objects, routes, texts } = view;
  const ctx = canvas.getContext("2d");
  ctx.clearRect(0, 0, VIEW_WIDTH, VIEW_HEIGHT);
  if (pictures.background) ctx.drawImage(pictures.background, -scroll.x, -scroll.y);
  for (const route of routes) {
    if (!pictures.dots || !routeDrawn(route, objects)) continue;
    for (const p of route.path) ctx.drawImage(pictures.dots, p.x - scroll.x, p.y - scroll.y);
  }
  const nodes = [];
  for (const object of objects) {
    const sx = object.x - scroll.x;
    const sy = object.y - scroll.y;
    if (object.kind === EmpireObjectKind.Label) {
      // Native: black text at the position, then the label colour one pixel up and left (EmpireMapDrawLive).
      const label = texts(LABEL_TEXTS, object.nameId);
      nodes.push(labelNode(label, sx, sy, 0), labelNode(label, sx - 1, sy - 1, LABEL_COLOUR));
      continue;
    }
    if (object.kind === EmpireObjectKind.InvasionPoint) continue;
    const picturePart = object.imageId > 0 ? pictures.objects.get(object.imageId) : null;
    if (picturePart) ctx.drawImage(picturePart, sx, sy);
    if (object.kind !== EmpireObjectKind.City) continue;
    const frames = pictures.banners.filter(Boolean);
    const banner = isTradingCity(object.cityType) && frames.length > 0 ? frames[object.animationFrame % frames.length] : null;
    if (banner) ctx.drawImage(banner, sx + object.imageWidth / 2, sy + object.imageHeight - banner.height);
    const pos = namePlacement(object, sx, sy);
    const name = place(el("span", { class: "empire-name", "data-font": "Small", "data-colour": String(FontColour.CityName) }, texts(CITY_NAMES, object.nameId)), pos.left, pos.top - TEXT_DROP);
    name.style.transform = pos.transform;
    nodes.push(name);
  }
  for (const event of view.requests ?? []) {
    const marker = troopMarkerPlacement(view.troopState, event);
    const picture = marker && (marker.land ? pictures.land : pictures.ship);
    if (picture) ctx.drawImage(picture, marker.x - scroll.x, marker.y - scroll.y);
  }
  labels.replaceChildren(...nodes);
}

/**
 * The buttons of the world map (nativeWorldMapButtons): help at the bottom left, drawn without a
 * world-map action, and the exit button at the bottom right, which commits the map view and closes the window.
 * @param {Array<HTMLImageElement|null>} pictures button pictures from the Buttons group (help, exit)
 * @param {() => void} done closes the window
 * @returns {HTMLElement[]} the button nodes in screen coordinates
 */
function windowButtons(pictures, done, onCommerce) {
  const help = picture(pictures[0], HELP_BUTTON.left, SCREEN_HEIGHT - 44);
  if (help) help.dataset.tipImage = String(TipImage.Help);
  const commerce = el("button", { type: "button", class: "image-button", "aria-label": "Trade advisor" },
    el("img", { alt: "", class: "advisor-sprite", src: pictures[2]?.src ?? "" }));
  commerce.dataset.tipImage = String(TipImage.Commerce);
  commerce.addEventListener("click", onCommerce);
  const commercePicture = place(commerce, COMMERCE_BUTTON.left, SCREEN_HEIGHT - COMMERCE_BUTTON.bottom, COMMERCE_BUTTON.size, COMMERCE_BUTTON.size);
  const exitImage = el("img", { alt: "", class: "advisor-sprite", src: pictures[1]?.src ?? "" });
  const exit = el("button", { type: "button", class: "image-button", "aria-label": "Exit" }, exitImage);
  exit.dataset.tipImage = String(TipImage.Exit);
  exit.addEventListener("click", () => done());
  const exitPicture = place(exit, SCREEN_WIDTH - EXIT_BUTTON.inset, SCREEN_HEIGHT - 44, EXIT_BUTTON.size, EXIT_BUTTON.size);
  return [help, exitPicture, commercePicture];
}

/** Image groups of the empire ornaments: the first image and the image limit (native ImageGroupEmpireOrnamentFirst and Last). */
const ORNAMENT_GROUP = Object.freeze({ first: 459, last: 460 });

/**
 * Reads the empire of a save and refreshes the object images as the native load does (EmpireRefreshObjectImages): the
 * cities take their city image and the ornaments their offset from the first ornament image, up to the image limit.
 * @param {object} context render context with the image tags
 * @param {object} parsed parsed save with the empire sections
 * @param {object|null} state city state whose city record holds the scenario rank
 * @returns {object} the empire of readEmpire with refreshed image ids
 */
function loadedEmpire(context, parsed, state) {
  const empire = readEmpire(parsed);
  // Without the image tags (no game folder read) the saved ids stay.
  if (!context?.imageTags) return empire;
  refreshEmpireObjectImages(empire.objects, {
    context, scenarioRank: state?.city?.initialRank ?? 0,
    defaultImageBase: groupRuntimeId(context, ORNAMENT_GROUP.first) ?? 0,
    defaultImageLimit: groupRuntimeId(context, ORNAMENT_GROUP.last) ?? 0,
  });
  return empire;
}

/**
 * Opens the empire map window. `data` holds the city state, the scenario info and the parsed save; the
 * window resolves when it closes. The map starts at the saved scroll and selection; the route button of a
 * closed trading city opens its route (openTradeRoute) and redraws the window.
 * @param {object} context render context (texts, sprites, runtimeImages, imageTags)
 * @param {{state?: object, info?: object, parsed?: object}} data window data
 * @returns {Promise<void>} resolves when the window closes
 */
export async function openEmpire(context, { state, info, parsed } = {}) {
  const empire = loadedEmpire(context, parsed, state);
  const cache = pictureCache;
  const pictures = await loadArt(context, empire.objects, cache);
  let redraw = null;
  let close = null;
  /**
   * Shows the trade advisor in place of the world map (ActionShowAdvisor with Advisor.Trade).
   * @returns {void}
   */
  const showTradeAdvisor = () => {
    close?.();
    void openAdvisors(context, { state, info, parsed }, Advisor.Trade);
  };
  /**
   * The open route button (WorldOpenRouteAction): the refusal or the payment question, and on acceptance the route
   * opens and the trade route opened window follows (window TradeRouteOpened), whose buttons go back to the map or
   * show the trade advisor.
   * @param {number} index object index of the city
   * @returns {Promise<void>} resolves when the button's windows close
   */
  const openRoute = async (index) => {
    const city = empire.objects[index];
    const question = tradeRoutePopup(state, city, empire.routes);
    if (!question.ask) {
      await familyPopup(context, question.popup);
      return;
    }
    if (!await familyPopup(context, question.popup, { ask: true }) || !openTradeRoute(state, city)) return;
    redraw?.();
    const sea = empire.routes[city.routeId]?.kind === EmpireRouteKind.Sea;
    if (await tradeRouteOpenedWindow(context, sea) === "advisor") showTradeAdvisor();
  };
  const view = {
    texts: (group, entry) => gameText(context, group, entry),
    state,
    pictures,
    objects: empire.objects,
    routes: empire.routes,
    requests: state?.scenarioEvents ?? [],
    troopState: { empire: { routes: empire.routes } },
    limits: empire.limits,
    traded: empire.traded,
    onOpenRoute: state?.city ? (index) => void openRoute(index) : null,
    scroll: {
      x: clampScroll(empire.scroll.x, CONTENT_WIDTH, VIEW_WIDTH),
      y: clampScroll(empire.scroll.y, CONTENT_HEIGHT, VIEW_HEIGHT),
    },
    selected: empire.selected,
    canvas: null,
    labels: null,
    costLine: null,
  };
  view.costLine = await costLineNodes(context, view);

  /**
   * Selects the city under a pointer position on the canvas and rebuilds the trade panel.
   * @param {number} clientX pointer x in the page
   * @param {number} clientY pointer y in the page
   */
  const pickAt = (clientX, clientY) => {
    const rect = view.canvas.getBoundingClientRect();
    const scale = rect.width / VIEW_WIDTH || 1;
    const world = { x: (clientX - rect.left) / scale + view.scroll.x, y: (clientY - rect.top) / scale + view.scroll.y };
    const picked = objectAt(view.objects, world);
    view.selected = picked ? picked.index : -1;
    void costLineNodes(context, view).then((line) => {
      view.costLine = line;
      redraw?.();
    });
  };

  /**
   * Creates the map canvas: a drag (mouse or touch, through pointer events) scrolls the map, a click selects.
   * @returns {HTMLCanvasElement} the canvas
   */
  const mapCanvas = () => {
    const canvas = el("canvas", { class: "empire-canvas", width: VIEW_WIDTH, height: VIEW_HEIGHT });
    canvas.style.touchAction = "none";
    let press = NO_PRESS;
    let dragged = false;
    canvas.addEventListener("pointerdown", (event) => {
      press = { x: event.clientX, y: event.clientY, scrollX: view.scroll.x, scrollY: view.scroll.y };
      dragged = false;
      canvas.setPointerCapture?.(event.pointerId);
    });
    canvas.addEventListener("pointermove", (event) => {
      if (!press) return;
      const dx = event.clientX - press.x;
      const dy = event.clientY - press.y;
      if (!dragged && Math.hypot(dx, dy) < DRAG_THRESHOLD) return;
      dragged = true;
      view.scroll.x = clampScroll(press.scrollX - dx, CONTENT_WIDTH, VIEW_WIDTH);
      view.scroll.y = clampScroll(press.scrollY - dy, CONTENT_HEIGHT, VIEW_HEIGHT);
      paintScene(view);
    });
    canvas.addEventListener("pointerup", (event) => {
      if (press && !dragged) pickAt(event.clientX, event.clientY);
      press = NO_PRESS;
    });
    canvas.addEventListener("pointercancel", () => { press = NO_PRESS; });
    return canvas;
  };

  /**
   * Builds the window content: the frame border, the map viewport with the city names, the city title and
   * the trade panel at the bottom.
   * @returns {HTMLElement[]} nodes of the window
   */
  const build = (done) => {
    view.canvas = mapCanvas();
    view.labels = el("div", { class: "empire-labels" });
    const viewport = el("div", { class: "empire-viewport" }, view.canvas, view.labels);
    place(viewport, INSET_X, INSET_Y, VIEW_WIDTH, VIEW_HEIGHT);
    viewport.style.overflow = "hidden";
    place(view.canvas, 0, 0, VIEW_WIDTH, VIEW_HEIGHT);
    place(view.labels, 0, 0, VIEW_WIDTH, VIEW_HEIGHT);
    // The names are drawn over the map; a press on one still reaches the map below, which picks by position.
    view.labels.style.pointerEvents = "none";
    paintScene(view);
    const screen = [...borderNodes(pictures.border), viewport, ...cityTitle(view), ...tradePanel(view),
      ...windowButtons(pictures.buttons, done, showTradeAdvisor)].filter(Boolean);
    // The screen-sized content is placed from the frame's centre, so its origin is the frame's negative offset.
    const content = el("div", { class: "empire-screen" }, screen);
    // A right press clears the selection and leaves the window open; only the exit button closes it.
    content.addEventListener("contextmenu", (event) => {
      event.preventDefault();
      event.stopPropagation();
      view.selected = -1;
      view.costLine = null;
      redraw?.();
    });
    return [place(content, -FRAME_LEFT, -FRAME_TOP)];
  };

  await nativeWindow((again, done) => {
    redraw = again;
    close = done;
    return build(done);
  }, null, "city-window empire-window");
}

/**
 * Decodes the pictures of the empire window while the city loads (the native loading step has them in memory),
 * so the first opening shows the map at once.
 * @param {object} context render context
 * @param {object} parsed parsed save with the empire objects
 * @returns {Promise<void>} resolves when the pictures are decoded
 */
export async function prepareEmpireWindow(context, parsed, state = null) {
  await loadArt(context, loadedEmpire(context, parsed, state).objects, pictureCache);
}
