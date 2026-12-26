/**
 * The picture window of a city message (native MessageWindowDrawLive of game/ui/MessageWindowLive.c): a message whose
 * layout names a picture or a movie, shown from the message queue, is drawn with its picture on a black field, the text in
 * a small frame below it and the title under that frame. The same message opened from the message list uses the ordinary
 * dialog (messageDialog.js).
 *
 * The movie of a layout plays in its field; a file that is missing (as all ten that the layouts name are) or in a format the movie
 * player cannot read leaves the field black, as in the original when a movie does not open.
 */
import { el, place } from "../dom.js";
import { playMessageMovie } from "../binkPlayer.js";
import { panel, innerPanel, centred, text, gameText, runText, sprite, penLine } from "../advisors/advisorPage.js";
import { topbarYear } from "../city/cityChrome.js";
import { GameFont } from "../gameFont.js";
import { groupRuntimeId } from "../../sim/buildingImages.js";
import { locateRuntimeImage } from "../../core/startup.js";
import { richTextLines } from "../richText.js";
import { MessageSubtype } from "../../sim/cityMessages.js";
import { RequestState } from "../../sim/requests.js";
import { ResourceId } from "../../sim/buildMenu.js";
import { titledPlayerName } from "./messageText.js";

/** Pixels per layout block, and the height of a body line. */
const BLOCK = 16;
const BODY_LINE = 16;
/** Top of the window in the 640 x 480 area; its size in blocks. */
export const PICTURE_WINDOW_TOP = 28;
const WINDOW = Object.freeze({ width: 30, height: 28 });
/** The black field behind the picture, and the field the picture is centred in, from the top left corner of the window. */
const BACK = Object.freeze({ x: 7, y: 9, width: 466, height: 239 });
const PICTURE = Object.freeze({ x: 8, y: 8, width: 466, height: 239 });
/** Image group of the message pictures; the layout's "@N" is the picture number N, counted from 1. */
const PICTURE_GROUP = 16;
const PICTURE_MARK = "@";
/** The text frame (position in pixels, size in blocks), the title under it and the date line with its gaps. */
const FRAME = Object.freeze({ x: 8, y: 245, width: 29, height: 10 });
const TITLE = Object.freeze({ x: 8, y: 414, width: 464 });
const DATE = Object.freeze({ x: 16, y: 257, yearGap: 2, textGap: 74 });
const MONTHS_GROUP = 25;
/** The "To" text before the player's name, and the disaster message that shows an amount of debens in its place. */
const TO_TEXT = Object.freeze({ group: 63, entry: 5 });
const AMOUNT_MESSAGE = 251;
const AMOUNT_GROUP = 8;
/** The body text; rich text glyphs are drawn without the 3-pixel drop of bitmap text. */
const BODY = Object.freeze({ x: 16, y: 277, width: 480 });
const RICH_TEXT_DROP = 3;
/** Message layout type of a message (MessageTypeMessage). */
const TYPE_MESSAGE = 2;
/** The goods line of a request: amount, icon, name, and the months to comply. */
const REQUEST = Object.freeze({ y: 384, amountX: 8, iconX: 70, iconY: 379, nameX: 100, timeX: 250, monthEntry: 4, complyGroup: 12, complyEntry: 2 });
const RESOURCES_TAG = 713;
const DEBEN_ICON = 21;
const RESOURCE_GROUP = 23;
const PLURAL_STEP = 54;
const LOAD_UNITS = 100;
/** Phrase slots of a record that the request line reads (CityMessageRecord.h). */
const PhraseSlot = Object.freeze({ amount: 4, item: 5, months: 6 });
/** Places of the help or advisor button and of the dismiss button, from the top left corner of the window. */
export const PICTURE_BUTTONS = Object.freeze({ help: Object.freeze({ x: 16, y: 408 }), dismiss: Object.freeze({ x: 436, y: 410 }) });

/**
 * Body top and padding of the last ordinary message dialog. The picture window counts its text lines with these values,
 * which it does not set itself (native bodyY and padding cells, 0 before the first dialog).
 */
const lastDialog = { bodyY: 0, padding: 0 };

/**
 * Keeps the body top and padding of an ordinary message dialog for the picture windows after it.
 * @param {number} bodyY top of the body frame in window pixels
 * @param {number} padding padding under the body frame in pixels
 * @returns {void}
 */
export function rememberDialogBody(bodyY, padding) {
  lastDialog.bodyY = bodyY;
  lastDialog.padding = padding;
}

/**
 * Text lines the picture window draws of a body.
 * @param {number} boxHeight height of the message layout in blocks
 * @returns {number} the number of lines, not below 0
 */
export function pictureTextLines(boxHeight) {
  return Math.max(0, boxHeight - Math.trunc((lastDialog.padding - PICTURE_WINDOW_TOP + lastDialog.bodyY) / BLOCK) - 2);
}

/**
 * Whether a message is shown in the picture window (native dialogVisible): only from the queue, and only with a medium.
 * @param {{animation?: string | null}} layout message layout record
 * @param {boolean} popup whether the queue shows the message
 * @returns {boolean} true for the picture window
 */
export function usesPictureWindow(layout, popup) {
  return popup && Boolean(layout.animation);
}

/**
 * Picture number of a layout's medium.
 * @param {string} media "@N" for picture N, else the path of a movie
 * @returns {number | null} the number, or null for a movie
 */
export function pictureNumber(media) {
  return media.startsWith(PICTURE_MARK) ? Number.parseInt(media.slice(PICTURE_MARK.length), 10) || 0 : null;
}

/**
 * Place of a picture, centred in its field.
 * @param {number} width picture width
 * @param {number} height picture height
 * @returns {{x: number, y: number}} top left corner in window pixels
 */
export function picturePlace(width, height) {
  return {
    x: PICTURE.x + Math.trunc((PICTURE.width - width) / 2),
    y: PICTURE_WINDOW_TOP + PICTURE.y + Math.trunc((PICTURE.height - height) / 2),
  };
}

/**
 * Tells whether goods are counted in blocks and pieces rather than loads (RawSpecial of MessageWindowLive.c).
 * @param {number} resource resource id
 * @returns {boolean} true for the stones and marble
 */
export function isStone(resource) {
  return resource === ResourceId.PlainStone || resource === ResourceId.Limestone || resource === ResourceId.Granite
    || resource === ResourceId.Sandstone || resource === ResourceId.Marble;
}

/**
 * The picture of a layout as an image node, or null for a movie or a missing picture.
 * @param {Object} context game context with the runtime images
 * @param {string} media medium of the layout
 * @returns {Promise<HTMLElement | null>} the placed picture
 */
async function pictureNode(context, media) {
  const number = pictureNumber(media);
  const base = number === null ? null : groupRuntimeId(context, PICTURE_GROUP);
  const location = base === null ? null : locateRuntimeImage(context.runtimeImages ?? [], base + number - 1);
  const image = location ? await context.sprites.decode(location.library, location.imageIndex).catch(() => null) : null;
  if (!image) return null;
  const { x, y } = picturePlace(image.width, image.height);
  const src = await context.sprites.imageUrl(location.library, location.imageIndex);
  return place(el("img", { class: "advisor-sprite message-picture", alt: "", src }), x, y);
}

/**
 * The field of a layout's movie, which starts once the window stands on the page.
 * @param {Object} context game context with the game folder
 * @param {string} path movie file of the layout
 * @returns {HTMLElement} the placed field
 */
function movieNode(context, path) {
  const field = place(el("div", { class: "message-movie" }), PICTURE.x, PICTURE_WINDOW_TOP + PICTURE.y, PICTURE.width, PICTURE.height);
  requestAnimationFrame(() => void playMessageMovie(field, context, path));
  return field;
}

/**
 * The date line: the month and year, then "To" with the player's name, or the amount of debens of a theft.
 * @param {Object} context game context
 * @param {Object} layout message layout record
 * @param {Object} record filed city message
 * @returns {Promise<HTMLElement[]>} placed nodes
 */
async function dateLine(context, layout, record) {
  const y = PICTURE_WINDOW_TOP + DATE.y;
  const month = runText(context, MONTHS_GROUP, record.month);
  const year = `${record.year < 0 ? " " : ""}${topbarYear(context.texts, record.year)}`;
  const monthWidth = await context.fonts.penAdvance(month, GameFont.White);
  const nodes = [text(DATE.x, y, gameText(context, MONTHS_GROUP, record.month), "White"), text(DATE.x + DATE.yearGap + monthWidth, y, year, "White")];
  // The width of the year alone: BitmapTextDrawYearNative clears the text width of the month before it draws.
  const left = DATE.x + DATE.textGap + await context.fonts.penAdvance(year, GameFont.White);
  if (layout.type === TYPE_MESSAGE && layout.subtype === MessageSubtype.Disaster && record.type === AMOUNT_MESSAGE) {
    return [...nodes, ...await penLine(context, left, y, [{ amount: { value: record.parameter1, word: (many) => runText(context, AMOUNT_GROUP, many ? 1 : 0) } }])];
  }
  const to = runText(context, TO_TEXT.group, TO_TEXT.entry);
  return [...nodes, ...await penLine(context, left, y, [{ text: to }, { text: titledPlayerName(context) }])];
}

/**
 * The goods line of a request: the amount, icon and name of the goods, and the months to comply while it is unanswered.
 * @param {Object} context game context
 * @param {Object} state city state with scenarioEvents
 * @param {Object} record filed city message
 * @returns {Promise<HTMLElement[]>} placed nodes
 */
async function requestLine(context, state, record) {
  const y = PICTURE_WINDOW_TOP + REQUEST.y;
  const resource = record.phrases[PhraseSlot.item];
  const stone = isStone(resource);
  const counted = resource === ResourceId.Chariots || resource === ResourceId.Weapons;
  const amount = record.phrases[PhraseSlot.amount] * (stone || counted || resource === ResourceId.Deben ? 1 : LOAD_UNITS);
  const plural = stone || (counted && amount > 1) ? PLURAL_STEP : 0;
  const nodes = [
    ...await penLine(context, REQUEST.amountX, y, [{ number: amount }]),
    await sprite(context, RESOURCES_TAG, resource === ResourceId.Deben ? DEBEN_ICON : resource, REQUEST.iconX, PICTURE_WINDOW_TOP + REQUEST.iconY),
    text(REQUEST.nameX, y, gameText(context, RESOURCE_GROUP, resource + plural), "White"),
  ];
  // The original reads the event without a test; a message without its event shows no time.
  const event = state.scenarioEvents?.[record.parameter1];
  if (event && event.state < RequestState.dispatched) {
    nodes.push(...await penLine(context, REQUEST.timeX, y, [
      { amount: { value: record.phrases[PhraseSlot.months], word: (many) => runText(context, AMOUNT_GROUP, REQUEST.monthEntry + (many ? 1 : 0)) } },
      { text: runText(context, REQUEST.complyGroup, REQUEST.complyEntry) },
    ]));
  }
  return nodes;
}

/**
 * The body text: lines of plain and link words; the links of this window lead nowhere, as in the original.
 * @param {Object} context game context
 * @param {Object} layout message layout record
 * @param {string} body body text
 * @returns {Promise<HTMLElement[]>} placed nodes
 */
async function bodyLines(context, layout, body) {
  const lines = richTextLines(body, BODY.width, await context.fonts.measurer(GameFont.White)).slice(0, pictureTextLines(layout.boxHeight));
  const nodes = [];
  for (const [index, line] of lines.entries()) {
    let before = "";
    for (const segment of line.segments ?? []) {
      const x = BODY.x + line.indent + await context.fonts.advance(before, GameFont.White);
      nodes.push(text(x, PICTURE_WINDOW_TOP + BODY.y + index * BODY_LINE + RICH_TEXT_DROP, segment.text, segment.link === null ? "White" : "Link"));
      before += segment.text;
    }
  }
  return nodes;
}

/**
 * Nodes of the picture window without its buttons, in the native draw order.
 * @param {Object} context game context
 * @param {Object} state city state
 * @param {Object} layout message layout record
 * @param {Object} record filed city message
 * @param {{title: string, body: string}} texts texts to draw
 * @returns {Promise<HTMLElement[]>} placed nodes
 */
export async function pictureWindowNodes(context, state, layout, record, texts) {
  const top = PICTURE_WINDOW_TOP;
  const nodes = [
    panel(0, top, WINDOW.width, WINDOW.height),
    place(el("div", { class: "message-picture-back" }), BACK.x, top + BACK.y, BACK.width, BACK.height),
    pictureNumber(layout.animation) === null ? movieNode(context, layout.animation) : await pictureNode(context, layout.animation),
    innerPanel(FRAME.x, top + FRAME.y, FRAME.width, FRAME.height),
    centred(TITLE.x, top + TITLE.y, TITLE.width, texts.title, "Small"),
    ...await dateLine(context, layout, record),
    ...await bodyLines(context, layout, texts.body),
  ];
  if (layout.type === TYPE_MESSAGE && layout.subtype === MessageSubtype.Request) nodes.push(...await requestLine(context, state, record));
  return nodes.filter(Boolean);
}
