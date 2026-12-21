/**
 * The city message dialog (MessageDialogDrawLive.c and MessageWindowLive.c): a panel with the title, the
 * subtitle, the month and year of the message and the body text with its `[name]` tokens replaced. The box,
 * title and body positions come from the message's record in Pharaoh_MM.eng.
 */
import { el, place } from "../dom.js";
import { nativeWindow } from "../dialogs.js";
import { panel, innerPanel, multiline, centred, text, gameText } from "../advisors/advisorPage.js";
import { topbarYear } from "../city/cityChrome.js";
import { windowImageButton, ImageTag, HelpCloseOffset } from "../buildingInfo/buildingInfoPage.js";
import { GameFont } from "../gameFont.js";
import { richTextLines } from "../richText.js";
import { messageTokens, formatMessageText, MessageSubtype, NO_MESSAGE } from "../../sim/cityMessages.js";
import { MAP_SIDE } from "../../render/cityGeometry.js";

/** Text group of the month names (TopText.Months). */
const MONTHS_GROUP = 25;
/** Text group of the ruler's name lines (player title and name). */
const PLAYER_GROUP = 63;
/** Text group of the resource names (ResourceNameTextFirst is applied by the token lookup). */
const RESOURCE_GROUP = 23;
/** Pixels per layout block. */
const BLOCK = 16;
/** Left inset of the body and the date line inside the box (native text column). */
const INSET_X = 25;
/** The body text is as wide as the body frame less 16 pixels (MessageDialogDrawLive.c Rich: bodyWidth * 16 - 16). */
const BODY_TEXT_TRIM = 16;
/** The body text starts 8 pixels inside the body frame; its lines are 16 pixels apart. */
const BODY_TEXT_LEFT = 8;
const BODY_LINE = 16;
/** Rich text glyphs are drawn at the line's y itself, without the 3-pixel drop of bitmap text (RichTextDrawGlyph). */
const RICH_TEXT_DROP = 3;
/** Text group and entry of the "Go to site of event" label (TextGroup 12). */
const GO_TO_SITE_GROUP = 12;
const GO_TO_SITE_ENTRY = 1;
/** The "Go to site" label sits 100 pixels right of the box and 44 below the body top (MessageDialogDrawLive.c). */
const GO_TO_SITE_X = 100;
const GO_TO_SITE_DROP = 44;
/** The go-to icon (DialogControlsLive.c, group 462) sits 64 pixels right of the box and 36 below the body top. */
const EXTRA_BUTTON = Object.freeze({ tag: 462, x: 64, drop: 36, size: 27 });
/** Help and dismiss buttons: help 16 right and 40 above the box bottom, dismiss 38 left of the right edge and 36 above the bottom. */
const HELP_BUTTON = Object.freeze({ x: 16, rise: 40, width: 27, height: 27 });
const DISMISS_BUTTON = Object.freeze({ inset: 38, rise: 36, size: 24 });
/** Image focus ids of the dialog's buttons (ImageTooltip ids of DialogControlsLive.c: dismiss 11, go-to 15; help is the category 0 button). */
const TIP_IMAGE = Object.freeze({ Dismiss: 11, Extra: 15 });
/** Help page opened by the help button (CityMessageDialogShow 10). */
const HELP_PAGE = 10;
/** Month text group; the date's year starts 12 pixels right of the month's advance (MessageDialogDrawLive.c). */
const YEAR_GAP = 12;
/** Left of the date line, from the body frame (native bodyX + 10, with the body frame 16 from the box). */
const DATE_LEFT = 26;
/** Text group of the site names shown by disaster messages, entry by the first message argument. */
const SITE_GROUP = 41;
/** Left of the site name from the box (native x + 240). */
const SITE_LEFT = 240;
/** The body frame starts 16 pixels in, takes the box width less 2 blocks and the box height less its own padding. */
const BODY_FRAME_LEFT = 16;
/** Pixels between the body frame and the clip rectangle of its text. */
const BODY_CLIP_INSET = 3;
const BODY_FRAME_WIDTH_TRIM = 2;
/** Padding under the body frame in pixels: 48 for a help page, 32 for a message. */
const PADDING_HELP = 48;
const PADDING_MESSAGE = 32;
/** Message layout type of a message (MessageTypeMessage). */
const TYPE_MESSAGE = 2;
/** Top of the body below a centred title, and below a title placed by its own position. */
const TITLE_BODY_TOP = 48;
const RAW_TITLE_BODY_TOP = 32;
/** Top of a centred title from the panel's top. */
const TITLE_TOP = 14;
/** Drop of the body below the date line, by message layout: tutorial, disaster and invasion, and the rest. */
const BODY_DROP_DEFAULT = 56;
const BODY_DROP_TUTORIAL = 6;
const BODY_DROP_EVENT = 86;
/** Vertical offset of the date line below the body top. */
const DATE_DROP = 6;

/**
 * Looks up the message layout record for a message id.
 * @param {{messages: {get: (id: number) => (Object | null)}}} context game context with the MM file
 * @param {number} message message id
 * @returns {Object | null} the record, or null when the id is unused
 */
export function messageLayout(context, message) {
  return context.messages.get(message);
}

/**
 * Text lookups that the token values need. The ruler's rank name and the city, god and foreign-army names are
 * taken from the texts where the scenario supplies them; the reason phrase is the record's body text.
 * @param {Object} context game context with the texts
 * @returns {Object} lookup object for messageTokens
 */
function tokenLookup(context) {
  const name = (group, entry) => gameText(context, group, entry);
  return {
    playerRank: 0,
    enemyType: 0,
    rankName: (rank) => name(PLAYER_GROUP, rank),
    cityName: () => "",
    pharaohName: () => name(PLAYER_GROUP, 0),
    foreignArmyName: () => "",
    godName: () => "",
    resourceName: (resource) => name(RESOURCE_GROUP, resource),
    formatPhrase: () => "",
  };
}

/**
 * The texts of a message to draw: the layout's title and subtitle, and the body with its tokens replaced.
 * A token the lookup cannot resolve leaves the body as the record text.
 * @param {Object} context game context
 * @param {{title: string, subtitle: string, content: string}} layout message layout record
 * @param {{phrases: number[]} | null} [record] filed city message, which supplies the token values
 * @returns {{title: string, subtitle: string, body: string}} texts to draw
 */
/**
 * Opens a message dialog by its message type with no record (the help message of the message list). The date
 * line is the city's current date.
 * @param {Object} context game context
 * @param {{month: number, year: number}} state city state with the current month and year
 * @param {number} messageType message id
 * @returns {Promise<void>} resolves when the dialog closes
 */
export async function openMessageType(context, state, messageType) {
  const layout = messageLayout(context, messageType);
  if (!layout) return;
  const texts = messageTexts(context, layout, null);
  let closeWindow = null;
  const date = { year: state.year, month: state.month };
  const parts = await dialogParts(context, layout, date, texts, {
    help: () => { closeWindow?.(true); void openMessageType(context, state, HELP_PAGE); },
    close: () => closeWindow?.(true),
    goToSite: null,
  });
  await nativeWindow((_redraw, close) => {
    closeWindow = close;
    const frame = place(el("div", { class: "message-dialog" }), 0, 0);
    frame.append(...dialogNodes(context, layout, date, texts, parts, null));
    return [frame];
  }, null, "city-window messages-window");
}

export function messageTexts(context, layout, record = null) {
  const values = messageTokens(record ?? { phrases: [] }, tokenLookup(context));
  const body = formatMessageText(layout.content, values);
  return { title: layout.title, subtitle: layout.subtitle, body: body ?? layout.content };
}

/**
 * Builds the pieces of a message dialog that need the fonts and pictures before it can be drawn (the draw runs
 * synchronously): the date's year position and the help, dismiss and go-to buttons (DialogControlsLive.c).
 * @param {Object} context game context
 * @param {Object} layout message layout record
 * @param {{month: number}} date date of the message
 * @param {{body: string}} texts texts to draw
 * @param {{help: () => void, close: () => void, goToSite: (() => void) | null}} actions button handlers
 * @returns {Promise<{yearX: number, lines: Array<{text: string, indent: number}>, help: object | null, dismiss: object, extra: object | null}>} the prepared pieces
 */
async function dialogParts(context, layout, date, texts, actions) {
  const left = layout.boxX;
  const top = layout.boxY;
  const bottom = top + layout.boxHeight * BLOCK;
  const isMessage = layout.type === TYPE_MESSAGE;
  const monthText = gameText(context, MONTHS_GROUP, date.month);
  // The year starts after the month's pen advance (its glyphs and the end space) and the 12-pixel gap.
  const monthAdvance = context.fonts ? await context.fonts.advance(`${monthText} `, GameFont.White) : 0;
  const bodyTop = layout.titleX === 0 ? TITLE_BODY_TOP : RAW_TITLE_BODY_TOP;
  const yearX = left + BODY_FRAME_LEFT + monthAdvance + YEAR_GAP;
  const help = isMessage
    ? await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Help, x: left + HELP_BUTTON.x, y: bottom - HELP_BUTTON.rise, width: HELP_BUTTON.width, height: HELP_BUTTON.height },
      "Help", actions.help)
    : null;
  const dismiss = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, tipImage: TIP_IMAGE.Dismiss, x: left + layout.boxWidth * BLOCK - DISMISS_BUTTON.inset, y: bottom - DISMISS_BUTTON.rise, width: DISMISS_BUTTON.size, height: DISMISS_BUTTON.size },
    "Close", actions.close);
  const hasSite = layout.subtype === MessageSubtype.Disaster || layout.subtype === MessageSubtype.Invasion;
  const extra = isMessage && hasSite && actions.goToSite
    ? await windowImageButton(context, { tag: EXTRA_BUTTON.tag, offset: 0, tipImage: TIP_IMAGE.Extra, x: left + EXTRA_BUTTON.x, y: top + bodyTop + EXTRA_BUTTON.drop, width: EXTRA_BUTTON.size, height: EXTRA_BUTTON.size },
      gameText(context, GO_TO_SITE_GROUP, GO_TO_SITE_ENTRY), actions.goToSite)
    : null;
  // The body is broken like RichTextDraw: bodyWidth * 16 - 16 pixels wide, a paragraph's first line indented.
  const bodyWidth = (layout.boxWidth - BODY_FRAME_WIDTH_TRIM) * BLOCK - BODY_TEXT_TRIM;
  const lines = richTextLines(texts.body, bodyWidth, await context.fonts.measurer(GameFont.White));
  return { yearX, lines, help, dismiss, extra };
}

/**
 * Places the title, body frame, date, subtitle, body and buttons of a message in its box (the draw order of
 * MessageDialogDrawLive.c). The box sits at the layout's position inside the window frame.
 * @param {Object} context game context
 * @param {Object} layout message layout record
 * @param {{year: number, month: number}} date date of the message
 * @param {{title: string, subtitle: string, body: string}} texts texts to draw
 * @param {{yearX: number, lines: Array<{text: string, indent: number}>, help: object | null, dismiss: object, extra: object | null}} parts prepared pieces
 * @param {{parameter1?: number} | null} record filed city message, or null for a help page
 * @returns {Array<HTMLElement>} placed nodes
 */
function dialogNodes(context, layout, date, texts, parts, record) {
  const width = layout.boxWidth * BLOCK;
  const left = layout.boxX;
  const top = layout.boxY;
  const nodes = [place(el("div", { class: "panel" }), left, top, width, layout.boxHeight * BLOCK)];
  let bodyTop;
  if (layout.titleX === 0) {
    nodes.push(centred(left, top + (layout.subtype === MessageSubtype.Tutorial ? layout.titleY : TITLE_TOP), width, texts.title, "Title"));
    bodyTop = TITLE_BODY_TOP;
  } else {
    nodes.push(text(left + layout.titleX, top + layout.titleY, texts.title, "Title"));
    bodyTop = RAW_TITLE_BODY_TOP;
  }
  if (layout.subtitleX > 0) {
    nodes.push(multiline(left + layout.subtitleX, top + layout.subtitleY, width - layout.subtitleX - INSET_X, texts.subtitle, "Heading"));
  }
  // The body frame: from 16 pixels in, as wide as the box less two blocks, as tall as what is left under the title.
  const isMessage = layout.type === TYPE_MESSAGE;
  const padding = layout.type ? PADDING_MESSAGE : PADDING_HELP;
  const available = layout.boxHeight - Math.trunc((bodyTop + padding) / BLOCK);
  nodes.push(innerPanel(left + BODY_FRAME_LEFT, top + bodyTop, layout.boxWidth - BODY_FRAME_WIDTH_TRIM, available - 1));
  if (isMessage && layout.subtype !== MessageSubtype.Tutorial) {
    nodes.push(text(left + DATE_LEFT, top + bodyTop + DATE_DROP, gameText(context, MONTHS_GROUP, date.month), "White"));
    // Year drawn in mode 0: a BC year starts with a blank and two spaces separate the number and the era word.
    const year = topbarYear(context.texts, date.year);
    nodes.push(text(parts.yearX, top + bodyTop + DATE_DROP, date.year < 0 ? ` ${year}` : year, "White"));
    if (layout.subtype === MessageSubtype.Disaster && record?.parameter1) {
      nodes.push(text(left + SITE_LEFT, top + bodyTop + DATE_DROP, gameText(context, SITE_GROUP, record.parameter1), "White"));
    }
  }
  const event = layout.subtype === MessageSubtype.Disaster || layout.subtype === MessageSubtype.Invasion;
  if (isMessage && event) nodes.push(text(left + GO_TO_SITE_X, top + bodyTop + GO_TO_SITE_DROP, gameText(context, GO_TO_SITE_GROUP, GO_TO_SITE_ENTRY), "White"));
  const drop = !isMessage ? DATE_DROP : layout.subtype === MessageSubtype.Tutorial ? BODY_DROP_TUTORIAL : event ? BODY_DROP_EVENT : BODY_DROP_DEFAULT;
  // The body text is clipped to the frame less 3 pixels all round (MessageDialogDrawLive clipLeft/Top/Right/Bottom); a body of more
  // lines than fit scrolls inside that rectangle.
  const clipLeft = left + BODY_FRAME_LEFT + BODY_CLIP_INSET;
  const clipTop = top + bodyTop + BODY_CLIP_INSET;
  const clip = place(el("div", { class: "message-body" }), clipLeft, clipTop,
    (layout.boxWidth - BODY_FRAME_WIDTH_TRIM) * BLOCK - 2 * BODY_CLIP_INSET, (available - 1) * BLOCK - 2 * BODY_CLIP_INSET);
  parts.lines.forEach((line, index) => {
    if (line.text) clip.append(text(left + BODY_FRAME_LEFT + BODY_TEXT_LEFT + line.indent - clipLeft, top + bodyTop + drop + index * BODY_LINE + RICH_TEXT_DROP - clipTop, line.text, "White"));
  });
  // The last line's bottom keeps the scrollable height.
  clip.append(place(el("span", { class: "message-body-end" }), 0, drop + parts.lines.length * BODY_LINE));
  nodes.push(clip);
  nodes.push(...[parts.help, parts.dismiss, parts.extra].filter(Boolean));
  return nodes;
}

/**
 * Grid offset of an event's site as stored in the message record: the map column and row (x = offset % map side).
 * @param {{parameter2: number}} record filed city message
 * @returns {{x: number, y: number}} map tile of the event
 */
export function eventTile(record) {
  return { x: record.parameter2 % MAP_SIDE, y: Math.floor(record.parameter2 / MAP_SIDE) };
}

/**
 * Opens the dialog of the city message at record `index` (MessageDialogShow). Resolves when it closes;
 * right-click and back close it. The record is marked read.
 * @param {Object} context game context
 * @param {{cityMessages: {records: Array<Object>}}} state city state
 * @param {number} index record index in the message table
 * @returns {Promise<void>} resolves when the dialog closes
 */
export async function openMessage(context, state, index) {
  const record = state.cityMessages.records[index];
  if (!record || record.type === NO_MESSAGE) return;
  const layout = messageLayout(context, record.type);
  if (!layout) return;
  record.isRead = true;
  const texts = messageTexts(context, layout, record);
  const hasSite = layout.subtype === MessageSubtype.Disaster || layout.subtype === MessageSubtype.Invasion;
  let closeWindow = null;
  const date = { year: record.year, month: record.month };
  const parts = await dialogParts(context, layout, date, texts, {
    help: () => { closeWindow?.(true); void openMessageType(context, state, HELP_PAGE); },
    close: () => closeWindow?.(true),
    goToSite: hasSite ? () => { context.goToTile?.(eventTile(record)); closeWindow?.(true); } : null,
  });
  await nativeWindow((_redraw, close) => {
    closeWindow = close;
    const frame = place(el("div", { class: "message-dialog" }), 0, 0);
    frame.append(...dialogNodes(context, layout, date, texts, parts, record));
    return [frame];
  }, null, "city-window messages-window");
}
