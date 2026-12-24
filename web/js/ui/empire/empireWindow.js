/**
 * The empire map window (EmpireMapDrawLive, EmpireWindowDrawFrame, EmpireWindowDrawCityTradeLive): the
 * full-screen city window with the empire map on a canvas, scrolled by drag (mouse or touch), the arrow keys and the
 * screen edges, the city names, labels, trade routes and army markers drawn over it, and the trade panel of the
 * selected city or the text of the selected army at the bottom. It shows the live empire of the city (state.empire).
 */
import { el, place } from "../dom.js";
import { nativeWindow } from "../dialogs.js";
import { cityScreenSize, tagImageUrl } from "../uiTextures.js";
import { locateRuntimeImage } from "../../core/startup.js";
import { border, centred, gameText, hitArea, multiline, penLine, runText, text } from "../advisors/advisorPage.js";
import { openAdvisors, Advisor } from "../advisors/advisorWindow.js";
import { openMessageType } from "../messages/messageDialog.js";
import { FontColour, GameFont } from "../gameFont.js";
import { eventMonthsRemaining, troopMarkerPlacement } from "../../sim/legionRequests.js";
import { eventIsRunning } from "../../sim/military/invasionLaunch.js";
import { EventType } from "../../sim/events.js";
import { RequestState } from "../../sim/requests.js";
import { WARNING_NOT_AVAILABLE, postCityWarning } from "../../sim/cityWarnings.js";
import { TUTORIAL_WORLD_MAP, setTutorialFlag, tutorialIsDue } from "../../sim/tutorialFlags.js";
import { SpriteClock } from "./spriteClock.js";
import { edgeStep, trackEdgeCursor } from "../edgeCursor.js";
import {
  EmpireCityType, EmpireObjectKind, EmpireRouteKind, adjustedLimit, hasTradeLimit, isTradingCity,
  openTradeRoute, raTradeValues, readEmpire, routeIsOpen, routeTravelMonths, tradeRoutePopup,
} from "../../sim/empire.js";
import { familyPopup } from "../popups.js";
import { empireCityImage, refreshEmpireCityDimensions, refreshEmpireObjectImages } from "../../sim/empireCityImage.js";
import { groupRuntimeId } from "../../sim/buildingImages.js";
import { tradeRouteOpenedWindow } from "./tradeRouteOpened.js";

/** The map's content size (the native world content values). */
const CONTENT_WIDTH = 1200;
const CONTENT_HEIGHT = 1600;
/** Viewport insets: 16 pixels on the left, top and right; the bottom leaves room for the trade panel. */
const INSET_X = 16;
const INSET_Y = 16;
const INSET_BOTTOM = 130;
/**
 * Layout of the window on the screen of the display mode, which the window fills (EmpireWindowDraw* use the screen size):
 * the screen, the window area centred on it, the map view and the parts of the trade panel. Read when a part is placed.
 */
const LAYOUT = Object.freeze({
  /** @returns {number} screen width */
  get width() { return cityScreenSize.width; },
  /** @returns {number} screen height */
  get height() { return cityScreenSize.height; },
  /** @returns {number} width of the map view */
  get viewWidth() { return cityScreenSize.width - 2 * INSET_X; },
  /** @returns {number} height of the map view */
  get viewHeight() { return cityScreenSize.height - INSET_Y - INSET_BOTTOM; },
  /** @returns {number} left edge of the trade panel */
  get panelLeft() { return (cityScreenSize.width - PANEL_WIDTH) / 2; },
  /** @returns {number} top edge of the trade panel */
  get panelTop() { return cityScreenSize.height - 108; },
  /** @returns {number} top of the hint without a selection */
  get hintTop() { return cityScreenSize.height - 76; },
  /** @returns {number} left edge of the line of a city without trade */
  get centreLeft() { return (cityScreenSize.width - CENTRE_WIDTH) / 2; },
  /** @returns {number} top of that line */
  get centreTop() { return cityScreenSize.height - 46; },
  /** @returns {number} top of the open route button's hit area (worldOpenRoute) */
  get routeHitTop() { return cityScreenSize.height - 37; },
});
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
/** Text groups: trade panel, city names (and the classical ones of the settings) and map labels. */
const TRADE_TEXTS = 47;
const CITY_NAMES = 195;
const CLASSICAL_CITY_NAMES = 21;
const LABEL_TEXTS = 196;
/** Trade panel text entries (group 47). */
const Entry = Object.freeze({
  Hint: 9, BuysHeader: 4, SellsHeader: 5, OpenBuys: 10, OpenSells: 11, Separator: 12,
  LandRoute: 6, SeaRoute: 7, Invasion: 15, ArmyLeaving: 16, ArmyReturning: 17,
});
/** Text of a selected army marker (EmpireWindowDrawRouteInfo): its width and distance from the bottom. */
const ROUTE_INFO_WIDTH = 240;
const ROUTE_INFO_FROM_BOTTOM = 68;
/** Help message of the world map (HostWorldMapHelp). */
const WORLD_MAP_HELP_MESSAGE = 32;
/** The map animation counter runs from 0 to this value, one step a frame (EmpireMapDrawLive). */
const ANIMATION_LAST = 100;
/** Most army markers kept for picking (worldMarkers). */
const MARKER_LIMIT = 100;
/** Pixels the map scrolls per frame (EmpireScrollMap). */
const SCROLL_STEP = 20;
/** Resource codes in the trade panel: the native loop runs from 1 to 35. */
const FIRST_RESOURCE = 1;
const LAST_RESOURCE = 35;
/** Trade panel layout in area pixels (the native positions for the 640 x 480 area). */
const PANEL_WIDTH = 500;
const HINT_WIDTH = 640;
const CENTRE_WIDTH = 240;
const DIVIDER_OFFSET = 240;
const DIVIDER_TOP = 15;
const DIVIDER_HEIGHT = 76;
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
/** The amounts of an open-route slot: the traded amount, then the separator and the limit after the pen (OpenRow). */
const TRADED_LEFT = 18;
const SEPARATOR_LEFT = 16;
const LIMIT_LEFT = 10;
/** Height of the open route button's hit area (worldOpenRoute). */
const ROUTE_HIT_HEIGHT = 23;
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
 * Animation record of the first picture of an image group, or null when no library holds it.
 * @param {object} context render context
 * @param {number} group image group
 * @returns {Promise<{sprites: number, speed: number, canReverse: boolean}|null>} the animation record
 */
async function tagAnimation(context, group) {
  const id = groupRuntimeId(context, group);
  const location = id ? locateRuntimeImage(context.runtimeImages, id) : null;
  if (!location) return null;
  return (await context.sprites.library(location.library)).images[location.imageIndex]?.animation ?? null;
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
  const bannerAnimation = await tagAnimation(context, ImageTag.Banner);
  // The banner draws its first image plus the frame number, which runs from 1 to the frame count of its record.
  const banners = await Promise.all(Array.from({ length: Math.max(1, bannerAnimation?.sprites ?? 0) + 1 }, (_, i) => tag(ImageTag.Banner, i)));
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
    bannerAnimation,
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
 * Position of a city name for its anchor (textAlign: 0 left of the picture, 1 above, 2 right, 3 below), in viewport
 * pixels (EmpireMapDrawLive).
 * @param {number} anchor the object's textAlign
 * @param {{width: number, height: number}} size size of the city picture
 * @param {number} sx picture left in the viewport
 * @param {number} sy picture top in the viewport
 * @param {number} textWidth measured width of the name
 * @returns {{left: number, top: number}} the name placement
 */
export function namePlacement(anchor, size, sx, sy, textWidth) {
  const middle = sx + Math.trunc((size.width - textWidth) / 2);
  if (anchor === 0) return { left: sx - textWidth, top: sy + Math.trunc(size.height / 2) };
  if (anchor === 1) return { left: middle, top: sy - LABEL_DROP };
  if (anchor === 2) return { left: sx + size.width, top: sy + Math.trunc(size.height / 2) };
  return { left: middle, top: sy + size.height + NAME_BELOW };
}

/**
 * Next frame of a sprite animation (SpriteAnimationNextFrame): a frame below 1 starts at 1, a speed slot that is not due
 * keeps the frame, and the reverse bit (128) marks a reversible animation running back.
 * @param {number} frame stored frame byte
 * @param {{sprites: number, canReverse: boolean}} animation frame count and reverse flag of the image record
 * @param {boolean} due whether the animation's speed slot is due
 * @returns {number} the frame byte to store and draw
 */
export function nextSpriteFrame(frame, animation, due) {
  const current = frame < 1 ? 1 : frame;
  if (!due) return current;
  if (!animation.canReverse) return current + 1 <= animation.sprites ? current + 1 : 1;
  if ((current & 128) === 0) {
    const next = (current & 127) + 1;
    return next <= animation.sprites ? next : (animation.sprites | 128) & 255;
  }
  const next = (current & 127) - 1;
  return next > 0 ? next | 128 : 1;
}

/**
 * Point of a route path at a progress (PathPosition): the percent of the path length plus an offset, held to the last
 * point.
 * @param {Array<{x: number, y: number}>} path path samples of the route
 * @param {number} percent progress, held to 0 to 100
 * @param {number} offset samples added to the progress
 * @returns {{x: number, y: number}|null} the point in map coordinates, or null without a path
 */
export function pathPosition(path, percent, offset) {
  if (path.length < 1) return null;
  const index = Math.trunc((path.length * Math.min(100, Math.max(0, percent))) / 100) + offset;
  return path[Math.min(path.length - 1, index)];
}

/**
 * Marker of an invading army on its route (the invasion loop of EmpireMapDrawLive): drawn while the invasion runs and
 * is no more months away than the route takes.
 * @param {object} state city state with the calendar and the scenario
 * @param {object[]} routes decoded routes
 * @param {object} event invasion event
 * @param {number} animation map animation counter, which moves the marker up to 12 samples ahead
 * @returns {{x: number, y: number, land: boolean}|null} the map position and picture kind, or null when not drawn
 */
export function invasionMarkerPlacement(state, routes, event, animation) {
  if (event.type !== EventType.invasion || !eventIsRunning(state, event)) return null;
  const route = routes[event.invasionValue];
  if (!route) return null;
  const remaining = eventMonthsRemaining(state, event);
  const months = routeTravelMonths(route);
  if (remaining > months) return null;
  let percent = 100 - Math.trunc((remaining * 100) / months);
  if (percent > 100) percent = 0;
  // Without a path the original draws the marker at the view's zero point; there is nothing to place it on here.
  const point = pathPosition(route.path, percent, Math.max(0, Math.trunc((animation - 50) / 4)));
  return point && { x: point.x, y: point.y, land: route.kind !== EmpireRouteKind.Sea };
}

/**
 * Text entry of a selected army marker (EmpireWindowDrawRouteInfo): a troop request that was received has the army on
 * its way out, any other request the army coming back; the rest are invasions.
 * @param {{type: number, state: number}} event event of the marker
 * @returns {number} entry of the trade panel texts
 */
export function routeInfoEntry(event) {
  if (event.type !== EventType.request) return Entry.Invasion;
  return event.state === RequestState.received ? Entry.ArmyLeaving : Entry.ArmyReturning;
}

/** Pixels around an object picture that still pick it (EmpireHitTesting.c HitPadding). */
const HIT_PADDING = 8;
/** A left press picks an object only nearer than this to its centre (NearbyDistance). */
const NEARBY_DISTANCE = 30;

/**
 * Distance of a point to the centre of a picture, the larger of the two axis distances (RecordDistance).
 * @param {{x: number, y: number}} at top left of the picture
 * @param {number} width picture width
 * @param {number} height picture height
 * @param {{x: number, y: number}} point the point
 * @returns {number} the distance in pixels
 */
function pictureDistance(at, width, height, point) {
  return Math.max(Math.abs(point.x - at.x - Math.trunc(width / 2)), Math.abs(point.y - at.y - Math.trunc(height / 2)));
}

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
    const distance = pictureDistance(object, object.imageWidth, object.imageHeight, world);
    if (distance < bestDistance) {
      best = object;
      bestDistance = distance;
    }
  }
  return best;
}

/**
 * The target a left press picks (EmpireFindNearestTarget): the nearest object of objectAt, or the army marker whose
 * centre is nearer to the pointer than that object (or than NEARBY_DISTANCE without one).
 * @param {object[]} objects decoded objects, in record order
 * @param {Array<{x: number, y: number, width: number, height: number}>} markers army markers in viewport pixels
 * @param {{x: number, y: number}} point pointer in viewport pixels
 * @param {{x: number, y: number}} scroll map offset of the viewport
 * @returns {{object: object|null, marker: object|null}} the picked object or marker
 */
export function nearestTarget(objects, markers, point, scroll) {
  const world = { x: point.x + scroll.x, y: point.y + scroll.y };
  const object = objectAt(objects, world);
  let best = object ? pictureDistance(object, object.imageWidth, object.imageHeight, world) : NEARBY_DISTANCE;
  let marker = null;
  for (const candidate of markers) {
    const distance = pictureDistance(candidate, candidate.width, candidate.height, point);
    if (distance < best) {
      best = distance;
      marker = candidate;
    }
  }
  return { object: marker ? null : object, marker };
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
 * The inset frame of a resource slot (GraphicsDrawInsetRect, 19 x 17 pixels).
 * @param {number} x left in the area
 * @param {number} y top in the area
 * @returns {HTMLElement} the frame node
 */
function inset(x, y) {
  return place(el("div", { class: "empire-inset" }), x, y, INSET_WIDTH, INSET_HEIGHT);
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
 * @param {object} city the selected closed trading city
 * @returns {Promise<HTMLElement[]>} the text nodes
 */
async function costLineNodes(context, view, city) {
  const runs = [{ amount: { value: city.costToOpen, word: (plural) => runText(context, MONEY_GROUP, plural ? 1 : 0) } }];
  if (city.routeId < ROUTE_LIMIT) {
    const entry = view.routes[city.routeId]?.kind === EmpireRouteKind.Land ? Entry.LandRoute : Entry.SeaRoute;
    runs.push({ text: view.texts(TRADE_TEXTS, entry) });
  }
  return penLine(context, LAYOUT.panelLeft + COST_LEFT, LAYOUT.panelTop + COST_TOP, runs, "Black");
}

/**
 * Slots of one side of an open trade panel (OpenRow): two columns, then the next row.
 * @param {object} view window view
 * @param {object} city the selected open city
 * @param {boolean} buying true for the goods the city buys
 * @returns {Array<{resource: number, x: number, y: number, limit: number, traded: number, amounts: boolean}>} the slots
 *   with their adjusted limit and traded amount; goods the city both sells and buys show no amounts in the sold list
 */
function openSlots(view, city, buying) {
  const ra = raTradeValues(view.state);
  return tradeRowResources(city, view.limits, buying, ra).map((resource, index) => ({
    resource,
    x: LAYOUT.panelLeft + (buying ? BUY_COLUMN_OFFSET : 0) + (index % 2) * COLUMN_STEP,
    y: LAYOUT.panelTop + OPEN_ROW_TOP + Math.trunc(index / 2) * ROW_STEP,
    limit: adjustedLimit(city, view.limits, resource, ra),
    traded: view.traded[city.routeId]?.[resource] ?? 0,
    amounts: buying || !(city.sold.includes(resource) && city.bought.includes(resource)),
  }));
}

/**
 * Vertical part of an open slot that shows its tooltip (EmpireTooltipColumnResource): the test squares are taller than
 * the row step and the first slot that holds the pointer wins, so a slot below another starts where that one ends.
 * @param {number} index slot index of the side, two per row
 * @returns {{drop: number, height: number}} pixels below the slot top and the height of the box
 */
export function openTipSpan(index) {
  const drop = index < 2 ? 0 : OPEN_TIP_SIZE - ROW_STEP;
  return { drop, height: OPEN_TIP_SIZE - drop };
}

/**
 * Amounts of an open route: the traded amount, the separator and the limit, each placed where the pen of the previous
 * draws ended (OpenRow). A traded amount above the limit is shown as the limit.
 * @param {object} context the port context with the texts and fonts
 * @param {object} view window view
 * @param {object} city the selected open city
 * @returns {Promise<HTMLElement[]>} the text nodes
 */
async function amountNodes(context, view, city) {
  const nodes = [];
  const separator = runText(context, TRADE_TEXTS, Entry.Separator);
  const separatorPen = await context.fonts.penAdvance(separator, GameFont.Small);
  for (const buying of [false, true]) {
    for (const { resource, x, y, limit, traded, amounts } of openSlots(view, city, buying)) {
      if (!amounts) continue;
      const top = y + OPEN_NUMBER_DROP;
      const first = `@${displayedAmount(resource, traded)}`;
      const pen = await context.fonts.penAdvance(first, GameFont.Small);
      nodes.push(
        text(x + TRADED_LEFT, top, first, "Small"),
        text(x + SEPARATOR_LEFT + pen, top, separator, "Small"),
        text(x + LIMIT_LEFT + pen + separatorPen, top, `@${displayedAmount(resource, Math.max(limit, traded))}`, "Small"),
      );
    }
  }
  return nodes;
}

/**
 * Texts of the trade panel that are placed by the width of the text before them.
 * @param {object} context the port context with the texts and fonts
 * @param {object} view window view
 * @returns {Promise<HTMLElement[]>} the text nodes of the selected trading city, none for another selection
 */
async function penNodes(context, view) {
  const city = view.selected >= 0 ? view.objects[view.selected] : null;
  if (!city || city.kind !== EmpireObjectKind.City || !isTradingCity(city.cityType)) return [];
  return city.isOpen ? amountNodes(context, view, city) : costLineNodes(context, view, city);
}

/**
 * Bottom panel (EmpireWindowDrawInfoPanel, EmpireWindowDrawCityTradeLive): the text of a selected army marker, the hint
 * without a selection or for a non-trading city, the closed rows with the open-route button, or the open rows.
 * @param {object} view window view
 * @returns {HTMLElement[]} panel nodes in area coordinates
 */
function tradePanel(view) {
  const { texts, objects, limits, pictures, state, onOpenRoute } = view;
  const city = view.selected >= 0 ? objects[view.selected] : null;
  if (!city && view.markerEvent) {
    return [multiline((LAYOUT.width - ROUTE_INFO_WIDTH) / 2, LAYOUT.height - ROUTE_INFO_FROM_BOTTOM, ROUTE_INFO_WIDTH,
      texts(TRADE_TEXTS, routeInfoEntry(view.markerEvent)))];
  }
  if (!city) return [centred(cityScreenSize.left, LAYOUT.hintTop, HINT_WIDTH, texts(TRADE_TEXTS, Entry.Hint))];
  // A picked object that is not a city draws nothing in the panel (EmpireWindowDrawInfoPanel).
  if (city.kind !== EmpireObjectKind.City) return [];
  if (!isTradingCity(city.cityType)) {
    const hint = HINT_BY_TYPE[city.cityType] ?? 0;
    return [centred(LAYOUT.centreLeft, LAYOUT.centreTop, CENTRE_WIDTH, texts(TRADE_TEXTS, hint))];
  }
  const ra = raTradeValues(state);
  const nodes = [];
  const x = LAYOUT.panelLeft;
  const y = LAYOUT.panelTop;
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
    const frame = border(x + BUTTON_LEFT, y + BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT);
    const route = hitArea(x + BUTTON_LEFT, LAYOUT.routeHitTop, BUTTON_WIDTH, ROUTE_HIT_HEIGHT, () => onOpenRoute?.(city.index), frame);
    route.setAttribute("aria-label", `${city.costToOpen}`);
    nodes.push(frame, ...view.penNodes, route);
    return nodes;
  }
  for (const buying of [false, true]) {
    const headerEntry = buying ? Entry.OpenBuys : Entry.OpenSells;
    nodes.push(text(x + (buying ? BUY_HEADER_OFFSET : SELL_HEADER_OFFSET), y, texts(TRADE_TEXTS, headerEntry)));
    for (const [index, { resource, x: left, y: top, limit }] of openSlots(view, city, buying).entries()) {
      nodes.push(inset(left, top + (buying ? 0 : 1)));
      nodes.push(picture(pictures.resources[resource], left + 1, top + (buying ? 1 : 2)));
      nodes.push(arrow(pictures, limit, left + 13, top));
      const span = openTipSpan(index);
      nodes.push(tipBox(left, top + span.drop, OPEN_TIP_SIZE, span.height, { resource, bought: buying, nameId: city.nameId }));
    }
  }
  nodes.push(...view.penNodes);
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
  const bandRows = BAND_ROWS.map((row) => LAYOUT.height - row);
  const runRows = [0, ...HORIZONTAL_ROWS.map((row) => LAYOUT.height - row)];
  const edgeRows = [...Array.from({ length: Math.floor(LAYOUT.height / RUN_TILE) }, (_, i) => EDGE + i * RUN_TILE),
    LAYOUT.height - RUN_TILE];
  const right = LAYOUT.width - EDGE;
  const nodes = [];
  for (const x of runPositions(LAYOUT.width, BAND_TILE)) for (const y of bandRows) nodes.push(piece(BorderPiece.Band, x, y));
  for (const x of runPositions(LAYOUT.width, RUN_TILE)) for (const y of runRows) nodes.push(piece(BorderPiece.Horizontal, x, y));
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
  const left = (LAYOUT.width - NAME_WIDTH) / 2;
  return [centred(left, LAYOUT.height - NAME_FROM_BOTTOM, NAME_WIDTH, view.texts(view.cityNames, city.nameId), "Title")];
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
 * Draws the map picture, the object pictures and the banners of the trading cities into the viewport, and places the
 * labels and the city names over them (the first half of EmpireMapDrawLive).
 * @param {object} view window view
 * @param {boolean} [names] false keeps the labels and names as they are
 * @returns {void}
 */
function paintScene(view, names = true) {
  const { canvas, labels, scroll, pictures, objects, texts } = view;
  const ctx = canvas.getContext("2d");
  ctx.clearRect(0, 0, LAYOUT.viewWidth, LAYOUT.viewHeight);
  if (pictures.background) ctx.drawImage(pictures.background, -scroll.x, -scroll.y);
  const nodes = [];
  for (const object of objects) {
    const sx = object.x - scroll.x;
    const sy = object.y - scroll.y;
    if (object.kind === EmpireObjectKind.Label) {
      if (!names) continue;
      // Native: black text at the position, then the label colour one pixel up and left (EmpireMapDrawLive).
      const label = texts(LABEL_TEXTS, object.nameId);
      nodes.push(labelNode(label, sx, sy, 0), labelNode(label, sx - 1, sy - 1, LABEL_COLOUR));
      continue;
    }
    if (object.kind === EmpireObjectKind.InvasionPoint) continue;
    const image = object.imageId > 0 ? pictures.objects.get(object.imageId) : null;
    if (image) ctx.drawImage(image, sx, sy);
    if (object.kind !== EmpireObjectKind.City || object.imageId === 0) continue;
    const size = image ?? { width: object.imageWidth, height: object.imageHeight };
    // The frame byte is the image offset of the banner; its reverse bit picks no picture.
    const banner = isTradingCity(object.cityType) ? pictures.banners[object.animationFrame] : null;
    if (banner) ctx.drawImage(banner, sx + Math.trunc(size.width / 2), sy + size.height - banner.height);
    if (!names) continue;
    const pos = namePlacement(object.textAlign, size, sx, sy, view.nameWidths.get(object.nameId) ?? 0);
    nodes.push(place(el("span", { class: "empire-name", "data-font": "Small", "data-colour": String(FontColour.CityName) },
      texts(view.cityNames, object.nameId)), pos.left, pos.top - TEXT_DROP));
  }
  if (names) labels.replaceChildren(...nodes);
}

/**
 * Draws the open trade routes and the armies over the map and lists the army markers for picking (the second half of
 * EmpireMapDrawLive): the running invasions first, then the troop requests on their way.
 * @param {object} view window view; markers is replaced
 * @returns {void}
 */
function paintRoutes(view) {
  const { overlay, scroll, pictures, objects, routes } = view;
  const ctx = overlay.getContext("2d");
  ctx.clearRect(0, 0, LAYOUT.viewWidth, LAYOUT.viewHeight);
  for (const route of routes) {
    if (!pictures.dots || !routeDrawn(route, objects)) continue;
    for (const p of route.path) ctx.drawImage(pictures.dots, p.x - scroll.x, p.y - scroll.y);
  }
  view.markers = [];
  const mark = (event, point) => {
    if (!point) return;
    const image = point.land ? pictures.land : pictures.ship;
    if (!image) return;
    const x = point.x - scroll.x;
    const y = point.y - scroll.y;
    ctx.drawImage(image, x, y);
    if (view.markers.length < MARKER_LIMIT) view.markers.push({ event, x, y, width: image.width, height: image.height });
  };
  for (const event of view.events) mark(event, invasionMarkerPlacement(view.state, routes, event, mapAnimation));
  for (const event of view.events) if (event.type === EventType.request) mark(event, troopMarkerPlacement(view.state, event));
}

/**
 * Advances the banners of the trading cities by the due updates of their speed slot.
 * @param {object} view window view
 * @param {Uint8Array} due due count per speed slot
 * @returns {boolean} true when a banner changed
 */
function advanceBanners(view, due) {
  const animation = view.pictures.bannerAnimation;
  if (!animation) return false;
  let changed = false;
  for (const object of view.objects) {
    if (object.kind !== EmpireObjectKind.City || object.imageId === 0 || !isTradingCity(object.cityType)) continue;
    let frame = nextSpriteFrame(object.animationFrame, animation, false);
    for (let i = 0; i < due[animation.speed]; i += 1) frame = nextSpriteFrame(frame, animation, true);
    changed ||= frame !== object.animationFrame;
    object.animationFrame = frame;
  }
  return changed;
}

/**
 * The buttons of the world map (nativeWorldMapButtons): help at the bottom left, the commerce overseer above it and the
 * exit button at the bottom right.
 * @param {Array<HTMLImageElement|null>} pictures button pictures (help, exit, commerce)
 * @param {{exit: Function, help: Function, commerce: Function}} actions click handlers
 * @returns {HTMLElement[]} the button nodes in screen coordinates
 */
function windowButtons(pictures, actions) {
  const make = (image, label, tip, onclick, x, y, size) => {
    const node = el("button", { type: "button", class: "image-button", "aria-label": label },
      el("img", { alt: "", class: "advisor-sprite", src: image?.src ?? "" }));
    node.dataset.tipImage = String(tip);
    node.addEventListener("click", () => onclick());
    return place(node, x, y, size, size);
  };
  return [
    make(pictures[0], "Help", TipImage.Help, actions.help, HELP_BUTTON.left, LAYOUT.height - 44, HELP_BUTTON.size),
    make(pictures[1], "Exit", TipImage.Exit, actions.exit, LAYOUT.width - EXIT_BUTTON.inset, LAYOUT.height - 44, EXIT_BUTTON.size),
    make(pictures[2], "Trade advisor", TipImage.Commerce, actions.commerce, COMMERCE_BUTTON.left, LAYOUT.height - COMMERCE_BUTTON.bottom, COMMERCE_BUTTON.size),
  ];
}

/** Image groups of the empire ornaments: the first image and the image limit (native ImageGroupEmpireOrnamentFirst and Last). */
const ORNAMENT_GROUP = Object.freeze({ first: 459, last: 460 });

/** Empires whose object images were refreshed after their load. */
const refreshedEmpires = new WeakSet();
/** Map animation counter (worldAnimation), kept between openings. */
let mapAnimation = 0;

/**
 * Size of a runtime image, or null when no library holds it.
 * @param {object} context render context with runtimeImages and sprites
 * @param {number} id runtime image id
 * @returns {Promise<{width: number, height: number}|null>} the image record's size
 */
async function runtimeImageSize(context, id) {
  const location = locateRuntimeImage(context.runtimeImages, id);
  return location ? (await context.sprites.library(location.library)).images[location.imageIndex] ?? null : null;
}

/**
 * The empire the window shows: the live one of the city, or the one of a save without a running city. Its first use
 * refreshes the object images as the native load does (EmpireRefreshObjectImages, EmpireRefreshCityImageDimensions): the
 * cities take their city image and its size, the ornaments their offset from the first ornament image, up to the limit.
 * @param {object} context render context with the image tags
 * @param {object} parsed parsed save with the empire sections
 * @param {object|null} state city state whose city record holds the scenario rank
 * @returns {Promise<object>} the empire of readEmpire with refreshed images
 */
async function loadedEmpire(context, parsed, state) {
  const empire = state?.empire ?? readEmpire(parsed);
  // Without the image tags (no game folder read) the saved ids stay.
  if (!context?.imageTags || refreshedEmpires.has(empire)) return empire;
  refreshedEmpires.add(empire);
  const scenarioRank = state?.city?.initialRank ?? 0;
  refreshEmpireObjectImages(empire.objects, {
    context, scenarioRank,
    defaultImageBase: groupRuntimeId(context, ORNAMENT_GROUP.first) ?? 0,
    defaultImageLimit: groupRuntimeId(context, ORNAMENT_GROUP.last) ?? 0,
  });
  const images = {};
  const cities = empire.objects.filter((object) => object.kind === EmpireObjectKind.City);
  for (const id of new Set([0, ...cities.map((city) => empireCityImage(context, city, scenarioRank))])) {
    images[id] = await runtimeImageSize(context, id);
  }
  // An id past the last loaded image takes the size of image 0.
  const imageCount = Math.max(0, ...context.runtimeImages.filter((entry) => entry.count > 0).map((entry) => entry.last + 1));
  refreshEmpireCityDimensions(empire.objects, { context, scenarioRank, images, imageCount });
  return empire;
}

/**
 * Entry of the world map (EditorCityEnter): an assignment without the map posts the not-available warning, and the
 * first look in the mission of the world map tutorial shows its message before the map.
 * @param {object} context render context with the settings
 * @param {object|undefined} state city state
 * @returns {Promise<boolean>} true when the map may open
 */
async function enterWorldMap(context, state) {
  if (!state) return true;
  if (!context.settings?.isCustomScenario && state.tutorialCounter) {
    postCityWarning(state, WARNING_NOT_AVAILABLE);
    return false;
  }
  if (tutorialIsDue(state, TUTORIAL_WORLD_MAP)) {
    const queue = state.cityMessages;
    const show = queue?.onDialog;
    let shown = null;
    if (show) queue.onDialog = (entry) => { shown = show(entry); return shown; };
    setTutorialFlag(state, TUTORIAL_WORLD_MAP);
    if (show) queue.onDialog = show;
    await shown;
  }
  return true;
}

/** Scroll step of each arrow key. */
const KEY_STEP = Object.freeze({ ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] });

/**
 * Opens the empire map window over the live empire of the city: its scroll, selection and opened routes stay in
 * state.empire. The window resolves when it closes (the exit button or a right click).
 * @param {object} context render context (texts, sprites, runtimeImages, imageTags)
 * @param {{state?: object, info?: object, parsed?: object}} data window data
 * @returns {Promise<void>} resolves when the window closes
 */
export async function openEmpire(context, { state, info, parsed } = {}) {
  if (!await enterWorldMap(context, state)) return;
  const empire = await loadedEmpire(context, parsed, state);
  const pictures = await loadArt(context, empire.objects, pictureCache);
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
      await familyPopup(context, question.popup, { buttons: 0 });
      return;
    }
    if (!await familyPopup(context, question.popup, { ask: true }) || !openTradeRoute(state, city)) return;
    await refresh();
    const sea = empire.routes[city.routeId]?.kind === EmpireRouteKind.Sea;
    if (await tradeRouteOpenedWindow(context, sea) === "advisor") showTradeAdvisor();
  };
  empire.scroll.x = clampScroll(empire.scroll.x, CONTENT_WIDTH, LAYOUT.viewWidth);
  empire.scroll.y = clampScroll(empire.scroll.y, CONTENT_HEIGHT, LAYOUT.viewHeight);
  const texts = (group, entry) => gameText(context, group, entry);
  const cityNames = context.settings?.classicalNames ? CLASSICAL_CITY_NAMES : CITY_NAMES;
  const nameWidths = new Map();
  for (const object of empire.objects) {
    if (object.kind !== EmpireObjectKind.City || nameWidths.has(object.nameId)) continue;
    nameWidths.set(object.nameId, await context.fonts.centringWidth(texts(cityNames, object.nameId), GameFont.Small));
  }
  const view = {
    texts,
    cityNames,
    nameWidths,
    state,
    pictures,
    objects: empire.objects,
    routes: empire.routes,
    events: state?.scenarioEvents ?? [],
    limits: empire.limits,
    traded: empire.traded,
    onOpenRoute: state?.city ? (index) => void openRoute(index) : null,
    scroll: empire.scroll,
    get selected() { return empire.selected; },
    markers: [],
    markerEvent: null,
    canvas: null,
    overlay: null,
    labels: null,
    penNodes: [],
  };

  /**
   * Rebuilds the bottom panel after a change of the selection or of the selected route.
   * @returns {Promise<void>} resolves once the redraw has started
   */
  const refresh = async () => {
    const nodes = await penNodes(context, view);
    view.penNodes = nodes;
    redraw?.();
  };
  view.penNodes = await penNodes(context, view);

  /**
   * Selects the object or the army marker under a pointer position on the map (EmpireFindNearestTarget): a marker wins
   * when its centre is nearer than the picked object's. The right and bottom 16 pixels of the map take no press.
   * @param {number} clientX pointer x in the page
   * @param {number} clientY pointer y in the page
   */
  const pickAt = (clientX, clientY) => {
    const rect = view.canvas.getBoundingClientRect();
    const scale = rect.width / LAYOUT.viewWidth || 1;
    const x = Math.trunc((clientX - rect.left) / scale);
    const y = Math.trunc((clientY - rect.top) / scale);
    if (x < 0 || y < 0 || x >= LAYOUT.viewWidth - INSET_X || y >= LAYOUT.viewHeight - INSET_Y) return;
    const { object, marker } = nearestTarget(view.objects, view.markers, { x, y }, view.scroll);
    empire.selected = object ? object.index : -1;
    view.markerEvent = marker?.event ?? null;
    void refresh();
  };

  /** Repaints the map after a scroll. */
  const paintAll = () => {
    paintScene(view);
    paintRoutes(view);
  };
  /**
   * Scrolls the map (EmpireScrollMap) inside its bounds.
   * @param {number} x new left
   * @param {number} y new top
   */
  const scrollTo = (x, y) => {
    view.scroll.x = clampScroll(x, CONTENT_WIDTH, LAYOUT.viewWidth);
    view.scroll.y = clampScroll(y, CONTENT_HEIGHT, LAYOUT.viewHeight);
    paintAll();
  };

  /**
   * Creates the map canvas: a drag (mouse or touch, through pointer events) scrolls the map, a click selects.
   * @returns {HTMLCanvasElement} the canvas
   */
  const mapCanvas = () => {
    const canvas = el("canvas", { class: "empire-canvas", width: LAYOUT.viewWidth, height: LAYOUT.viewHeight });
    canvas.style.touchAction = "none";
    let press = NO_PRESS;
    let dragged = false;
    canvas.addEventListener("pointerdown", (event) => {
      if (event.button !== 0) return;
      press = { x: event.clientX, y: event.clientY, scrollX: view.scroll.x, scrollY: view.scroll.y };
      dragged = false;
      canvas.setPointerCapture?.(event.pointerId);
    });
    canvas.addEventListener("pointermove", (event) => {
      if (!press) return;
      const scale = canvas.getBoundingClientRect().width / LAYOUT.viewWidth || 1;
      const dx = event.clientX - press.x;
      const dy = event.clientY - press.y;
      if (!dragged && Math.hypot(dx, dy) < DRAG_THRESHOLD) return;
      dragged = true;
      scrollTo(Math.round(press.scrollX - dx / scale), Math.round(press.scrollY - dy / scale));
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
   * the panel at the bottom.
   * @param {Function} done closes the window
   * @returns {HTMLElement[]} nodes of the window
   */
  const build = (done) => {
    view.canvas = mapCanvas();
    view.labels = el("div", { class: "empire-labels" });
    view.overlay = el("canvas", { class: "empire-canvas", width: LAYOUT.viewWidth, height: LAYOUT.viewHeight });
    const viewport = el("div", { class: "empire-viewport" }, view.canvas, view.labels, view.overlay);
    place(viewport, INSET_X, INSET_Y, LAYOUT.viewWidth, LAYOUT.viewHeight);
    viewport.style.overflow = "hidden";
    // The names and routes are drawn over the map; a press on one still reaches the map below, which picks by position.
    for (const layer of [view.canvas, view.labels, view.overlay]) place(layer, 0, 0, LAYOUT.viewWidth, LAYOUT.viewHeight);
    for (const layer of [view.labels, view.overlay]) layer.style.pointerEvents = "none";
    paintAll();
    const screen = [...borderNodes(pictures.border), viewport, ...cityTitle(view), ...tradePanel(view),
      ...windowButtons(pictures.buttons, {
        exit: done,
        help: () => void openMessageType(context, state ?? {}, WORLD_MAP_HELP_MESSAGE),
        commerce: showTradeAdvisor,
      })].filter(Boolean);
    // The screen-sized content is placed from the frame's centre, so its origin is the frame's negative offset.
    const content = el("div", { class: "empire-screen" }, screen);
    // A right press clears the selection; its release leaves the map, which the dialog does on the same event.
    content.addEventListener("contextmenu", () => { empire.selected = -1; });
    return [place(content, -cityScreenSize.left, -cityScreenSize.top)];
  };

  const controller = new AbortController();
  const { signal } = controller;
  const cursor = trackEdgeCursor(signal);
  const keys = new Set();
  /** @returns {boolean} whether another window is open over the map */
  const covered = () => [...document.querySelectorAll("dialog[open]")].at(-1)?.classList.contains("empire-window") !== true;
  addEventListener("keydown", (event) => {
    if (!KEY_STEP[event.key] || covered()) return;
    event.preventDefault();
    keys.add(event.key);
  }, { signal });
  addEventListener("keyup", (event) => keys.delete(event.key), { signal });
  addEventListener("blur", () => keys.clear(), { signal });
  // Another display mode lays the window out again.
  let laidOutFor = LAYOUT.height;
  addEventListener("resize", () => {
    if (laidOutFor === LAYOUT.height) return;
    laidOutFor = LAYOUT.height;
    view.scroll.x = clampScroll(view.scroll.x, CONTENT_WIDTH, LAYOUT.viewWidth);
    view.scroll.y = clampScroll(view.scroll.y, CONTENT_HEIGHT, LAYOUT.viewHeight);
    redraw?.();
  }, { signal });
  const clock = new SpriteClock();
  /**
   * One frame of the map: the animation counter, the banners, the armies and the scrolling.
   * @param {number} now clock reading in milliseconds
   */
  const frame = (now) => {
    if (signal.aborted) return;
    requestAnimationFrame(frame);
    if (!view.canvas) return;
    mapAnimation = mapAnimation + 1 > ANIMATION_LAST ? 0 : mapAnimation + 1;
    const flags = advanceBanners(view, clock.advance(now));
    const step = covered() ? { x: 0, y: 0 } : edgeStep(cursor, innerWidth, innerHeight);
    if (step.x === 0 && step.y === 0 && !covered()) {
      for (const key of keys) {
        step.x += KEY_STEP[key][0];
        step.y += KEY_STEP[key][1];
      }
    }
    if (step.x !== 0 || step.y !== 0) {
      scrollTo(view.scroll.x + step.x * SCROLL_STEP, view.scroll.y + step.y * SCROLL_STEP);
      return;
    }
    if (flags) paintScene(view, false);
    if (view.markers.length > 0) paintRoutes(view);
  };
  requestAnimationFrame(frame);

  try {
    await nativeWindow((again, done) => {
      redraw = again;
      close = done;
      return build(done);
    }, null, "city-window empire-window");
  } finally {
    controller.abort();
  }
}

/**
 * Decodes the pictures of the empire window while the city loads (the native loading step has them in memory),
 * so the first opening shows the map at once.
 * @param {object} context render context
 * @param {object} parsed parsed save with the empire objects
 * @param {object|null} [state] city state with the live empire
 * @returns {Promise<void>} resolves when the pictures are decoded
 */
export async function prepareEmpireWindow(context, parsed, state = null) {
  await loadArt(context, (await loadedEmpire(context, parsed, state)).objects, pictureCache);
}
