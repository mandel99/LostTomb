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
import { GameFont, splitWords } from "../gameFont.js";
import { listScrollbar } from "../scrollbar.js";
import { groupRuntimeId } from "../../sim/buildingImages.js";
import { locateRuntimeImage } from "../../core/startup.js";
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
/** Message layout type of a help page (its page history gets a back button) and the history depth (DialogControlsLive.c). */
const TYPE_HELP = 0;
const HISTORY_LIMIT = 199;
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
/** Back button of a help page that was reached by a link (DialogControlsLive.c: tag 359, offset 8, 31 x 20) and its label (text group 12, entry 0). */
const BACK_BUTTON = Object.freeze({ tag: 359, offset: 8, x: 16, rise: 36, width: 31, height: 20, tipImage: 10, labelX: 52, labelRise: 31 });
const BACK_LABEL_GROUP = 12;
/** Scrollbar of a long body (MessageDialogDrawLive.c, DialogControlsLive.c, UiDrawSliderThumb): arrows 26 high, track 46 left of the box's right edge. */
const SCROLL = Object.freeze({ arrowHeight: 26, trackInset: 46, trackTop: 26, thumbLeft: 6, thumbTop: 26, thumbTrim: 77, trackTrim: 2, columnWidth: 4 });
/** A link's hit rectangle around its word (RichTextAddLink: 2 pixels left and right, from 1 above to 13 below the line). */
const LINK = Object.freeze({ padX: 2, top: -1, height: 14 });
/** Pixels between a wrapped subtitle and the body frame below it (MessageDialogDrawLive.c). */
const SUBTITLE_GAP = 4;
/** Pixels the body frame keeps below a picture (MessageDialogDrawLive.c ExtendImage). */
const PICTURE_GAP = 8;
/** Image group of the message pictures (ImageGroupTradePanel, the base MessageDialogDrawLive.c is bound to), the second trade-panel group, and the first picture number that belongs to it. */
const PICTURE_GROUP = 10;
const PICTURE_ALT_FIRST = 1000;
const PICTURE_GROUP_ALT = 749;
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
 * Opens a message dialog by its message type with no record (the help message of the message list). The date
 * line is the city's current date.
 * @param {Object} context game context
 * @param {{month: number, year: number}} state city state with the current month and year
 * @param {number} messageType message id
 * @returns {Promise<void>} resolves when the dialog closes
 */
export async function openMessageType(context, state, messageType, history = [], scrollTop = 0) {
  const layout = messageLayout(context, messageType);
  if (!layout) return;
  const texts = messageTexts(context, layout, null);
  let closeWindow = null;
  const date = { year: state.year, month: state.month };
  // A help page reached by links keeps the pages before it (DialogControlsLive.c: up to 199) for the back button.
  const parts = await dialogParts(context, layout, date, texts, {
    help: () => { closeWindow?.(true); void openMessageType(context, state, HELP_PAGE); },
    close: () => closeWindow?.(true),
    goToSite: null,
    back: layout.type === TYPE_HELP && history.length > 0
      ? () => { closeWindow?.(true); void openMessageType(context, state, history.at(-1).page, history.slice(0, -1), history.at(-1).scroll); }
      : null,
  });
  parts.follow = (target, scroll) => {
    if (!messageLayout(context, target) || history.length >= HISTORY_LIMIT) return;
    closeWindow?.(true);
    void openMessageType(context, state, target, [...history, { page: messageType, scroll }]);
  };
  await nativeWindow((_redraw, close) => {
    closeWindow = close;
    const frame = place(el("div", { class: "message-dialog" }), 0, 0);
    frame.append(...dialogNodes(context, layout, date, texts, parts, null));
    if (scrollTop > 0) requestAnimationFrame(() => { parts.clip.scrollTop = scrollTop; });
    return [frame];
  }, null, "city-window messages-window");
}

/**
 * The texts of a message to draw: the layout's title and subtitle, and the body with its tokens replaced.
 * A token the lookup cannot resolve leaves the body as the record text.
 * @param {Object} context game context
 * @param {{title: string, subtitle: string, content: string}} layout message layout record
 * @param {{phrases: number[]} | null} [record] filed city message, which supplies the token values
 * @returns {{title: string, subtitle: string, body: string}} texts to draw
 */
export function messageTexts(context, layout, record = null) {
  const values = messageTokens(record ?? { phrases: [] }, tokenLookup(context));
  const body = formatMessageText(layout.content, values);
  return { title: layout.title, subtitle: layout.subtitle, body: body ?? layout.content };
}

/**
 * Top of the body frame below the title and the wrapped subtitle (MessageDialogDrawLive.c): a subtitle that ends below
 * the usual top pushes the frame 4 pixels under its last line.
 * @param {Object} layout message layout record
 * @param {number} subtitleHeight pixel height of the wrapped subtitle, 0 without one
 * @returns {number} body top in pixels from the box top
 */
function bodyTopOf(layout, subtitleHeight, pictures = []) {
  let base = layout.titleX === 0 ? TITLE_BODY_TOP : RAW_TITLE_BODY_TOP;
  // A picture pushes the frame under its bottom edge plus 8 pixels (ExtendImage).
  for (const picture of pictures) base = Math.max(base, picture.y + picture.height + PICTURE_GAP);
  const bottom = layout.subtitleX > 0 ? layout.subtitleY + subtitleHeight : 0;
  return bottom > base ? bottom + SUBTITLE_GAP : base;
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
  const yearX = left + BODY_FRAME_LEFT + monthAdvance + YEAR_GAP;
  const help = isMessage
    ? await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Help, x: left + HELP_BUTTON.x, y: bottom - HELP_BUTTON.rise, width: HELP_BUTTON.width, height: HELP_BUTTON.height },
      "Help", actions.help)
    : null;
  const dismiss = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, tipImage: TIP_IMAGE.Dismiss, x: left + layout.boxWidth * BLOCK - DISMISS_BUTTON.inset, y: bottom - DISMISS_BUTTON.rise, width: DISMISS_BUTTON.size, height: DISMISS_BUTTON.size },
    "Close", actions.close);
  // The wrapped subtitle is 16 pixels a line; it can push the body frame down.
  let subtitleHeight = 0;
  if (layout.subtitleX > 0) {
    const starts = await context.fonts.lineStarts(splitWords(texts.subtitle.trim()), GameFont.Small, layout.boxWidth * BLOCK - layout.subtitleX - INSET_X);
    subtitleHeight = (starts.size + 1) * BODY_LINE;
  }
  // Message pictures: runtime image (group base + number - 1), as MessageDialogDrawLive.c draws image and secondImage.
  const pictures = [];
  for (const [id, x, y] of [[layout.image1Id, layout.image1X, layout.image1Y], [layout.image2Id, layout.image2X, layout.image2Y]]) {
    // Numbers from 1000 on index the second trade-panel group (MessageDialogDrawLive.c: image - 1001).
    const base = groupRuntimeId(context, id < PICTURE_ALT_FIRST ? PICTURE_GROUP : PICTURE_GROUP_ALT);
    const location = id > 0 && base !== null ? locateRuntimeImage(context.runtimeImages ?? [], base + (id < PICTURE_ALT_FIRST ? id - 1 : id - PICTURE_ALT_FIRST - 1)) : null;
    const url = location ? await context.sprites.imageUrl(location.library, location.imageIndex).catch(() => null) : null;
    if (!url) continue;
    const size = await new Promise((resolve) => { const probe = new Image(); probe.onload = () => resolve(probe); probe.onerror = () => resolve(null); probe.src = url; });
    if (size) pictures.push({ url, x, y, width: size.naturalWidth, height: size.naturalHeight });
  }
  const bodyTop = bodyTopOf(layout, subtitleHeight, pictures);
  // The go-to-site button sits at the top of the body frame.
  const hasSite = layout.subtype === MessageSubtype.Disaster || layout.subtype === MessageSubtype.Invasion;
  const extra = isMessage && hasSite && actions.goToSite
    ? await windowImageButton(context, { tag: EXTRA_BUTTON.tag, offset: 0, tipImage: TIP_IMAGE.Extra, x: left + EXTRA_BUTTON.x, y: top + bodyTop + EXTRA_BUTTON.drop, width: EXTRA_BUTTON.size, height: EXTRA_BUTTON.size },
      gameText(context, GO_TO_SITE_GROUP, GO_TO_SITE_ENTRY), actions.goToSite)
    : null;
  const padding = layout.type ? PADDING_MESSAGE : PADDING_HELP;
  const available = layout.boxHeight - Math.trunc((bodyTop + padding) / BLOCK);
  // The body is broken like RichTextDraw: first counted 4 blocks narrower than the box; more lines than fit make it scroll.
  const measure = await context.fonts.measurer(GameFont.White);
  const textWidth = (blocks) => blocks * BLOCK - BODY_TEXT_TRIM;
  let lines = richTextLines(texts.body, textWidth(layout.boxWidth - SCROLL.columnWidth), measure);
  const scrolls = lines.length > available - 2;
  let scrollNodes = [];
  let clip = null;
  let frameBlocks = layout.boxWidth - BODY_FRAME_WIDTH_TRIM;
  if (scrolls) {
    frameBlocks = layout.boxWidth - SCROLL.columnWidth;
    clip = place(el("div", { class: "message-body" }), left + BODY_FRAME_LEFT + BODY_CLIP_INSET, top + bodyTop + BODY_CLIP_INSET,
      frameBlocks * BLOCK - 2 * BODY_CLIP_INSET, (available - 1) * BLOCK - 2 * BODY_CLIP_INSET);
    const columnX = left + BODY_FRAME_LEFT + frameBlocks * BLOCK - 1;
    const bodyHeight = available - 1;
    scrollNodes = await listScrollbar(context, { element: clip }, {
      up: { x: columnX, y: top + bodyTop },
      down: { x: columnX, y: top + bodyTop + bodyHeight * BLOCK - SCROLL.arrowHeight },
      track: { x: left + layout.boxWidth * BLOCK - SCROLL.trackInset, y: top + bodyTop + SCROLL.trackTop, widthBlocks: 2, heightBlocks: bodyHeight - SCROLL.trackTrim },
      thumb: { x: left + BODY_FRAME_LEFT + frameBlocks * BLOCK + SCROLL.thumbLeft, y: top + bodyTop + SCROLL.thumbTop },
      travel: bodyHeight * BLOCK - SCROLL.thumbTrim,
      rows: available - 1,
    });
  } else {
    lines = richTextLines(texts.body, textWidth(layout.boxWidth - BODY_FRAME_WIDTH_TRIM), measure);
  }
  // Link words: their pen offsets inside the line (the text before them, drawn in the body font).
  for (const line of lines) {
    let before = "";
    for (const segment of line.segments ?? []) {
      segment.x = await context.fonts.advance(before, GameFont.White);
      segment.width = await context.fonts.advance(segment.text, segment.link === null ? GameFont.White : GameFont.Link);
      before += segment.text;
    }
  }
  const back = actions.back
    ? await windowImageButton(context, { tag: BACK_BUTTON.tag, offset: BACK_BUTTON.offset, tipImage: BACK_BUTTON.tipImage, x: left + BACK_BUTTON.x, y: bottom - BACK_BUTTON.rise, width: BACK_BUTTON.width, height: BACK_BUTTON.height },
      gameText(context, BACK_LABEL_GROUP, 0), actions.back)
    : null;
  return { yearX, lines, help, dismiss, extra, pictures, bodyTop, available, frameBlocks, clip, scrollNodes, back, subtitleHeight };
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
  const { bodyTop } = parts;
  if (layout.titleX === 0) {
    nodes.push(centred(left, top + (layout.subtype === MessageSubtype.Tutorial ? layout.titleY : TITLE_TOP), width, texts.title, "Title"));
  } else {
    nodes.push(text(left + layout.titleX, top + layout.titleY, texts.title, "Title"));
  }
  if (layout.subtitleX > 0) {
    nodes.push(multiline(left + layout.subtitleX, top + layout.subtitleY, width - layout.subtitleX - INSET_X, texts.subtitle, "Small"));
  }
  // The body frame: from 16 pixels in, as wide as the box less two blocks, as tall as what is left under the title.
  const isMessage = layout.type === TYPE_MESSAGE;
  const { available, frameBlocks } = parts;
  for (const picture of parts.pictures) {
    nodes.push(place(el("img", { class: "advisor-sprite message-picture", alt: "", src: picture.url }), left + picture.x, top + picture.y));
  }
  nodes.push(innerPanel(left + BODY_FRAME_LEFT, top + bodyTop, frameBlocks, available - 1));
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
  // lines than fit scrolls inside that rectangle, with the scrollbar beside it.
  const clipLeft = left + BODY_FRAME_LEFT + BODY_CLIP_INSET;
  const clipTop = top + bodyTop + BODY_CLIP_INSET;
  const clipHeight = (available - 1) * BLOCK - 2 * BODY_CLIP_INSET;
  const clip = parts.clip ?? place(el("div", { class: "message-body" }), clipLeft, clipTop, frameBlocks * BLOCK - 2 * BODY_CLIP_INSET, clipHeight);
  parts.lines.forEach((line, index) => {
    // One element per line holds its pieces: plain text in the white font, link words in the red one, each link over a hit button.
    const lineX = left + BODY_FRAME_LEFT + BODY_TEXT_LEFT + line.indent - clipLeft;
    const lineY = top + bodyTop + drop + index * BODY_LINE + RICH_TEXT_DROP - clipTop;
    const row = place(el("div", { class: "message-line" }), lineX, lineY);
    for (const segment of line.segments ?? []) {
      const piece = text(segment.x, 0, segment.text, segment.link === null ? "White" : "Link");
      row.append(piece);
      if (segment.link === null || !parts.follow) continue;
      const hit = place(el("button", { type: "button", class: "image-button message-link", "aria-label": segment.text }), segment.x - LINK.padX, LINK.top, segment.width + 2 * LINK.padX, LINK.height);
      hit.addEventListener("click", () => parts.follow(segment.link, clip.scrollTop));
      row.append(hit);
    }
    clip.append(row);
  });
  // A spacer gives the scroll its range: the last line stays one line from the bottom, as the native scroll maximum (lines less visible lines).
  clip.append(place(el("span", { class: "message-body-end" }), 0, Math.max(0, parts.lines.length - (available - 2)) * BODY_LINE + clipHeight - 1));
  nodes.push(clip, ...parts.scrollNodes);
  if (parts.back) {
    nodes.push(parts.back, text(left + BACK_BUTTON.labelX, top + layout.boxHeight * BLOCK - BACK_BUTTON.labelRise, gameText(context, BACK_LABEL_GROUP, 0), "White"));
  }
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
 * right-click and back close it. The record is marked read. The result tells the caller where the original goes
 * next: "closed" returns to the window it was opened from (MessageDialogCloseLive goes to the previous window),
 * "site" to the city (MenuMessageGoTo) and "help" to the help message that replaced it.
 * @param {Object} context game context
 * @param {{cityMessages: {records: Array<Object>}}} state city state
 * @param {number} index record index in the message table
 * @returns {Promise<"closed"|"site"|"help"|undefined>} how the dialog closed (undefined when nothing opened)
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
  let outcome = "closed";
  const date = { year: record.year, month: record.month };
  const parts = await dialogParts(context, layout, date, texts, {
    help: () => { outcome = "help"; closeWindow?.(true); void openMessageType(context, state, HELP_PAGE); },
    close: () => closeWindow?.(true),
    goToSite: hasSite ? () => { outcome = "site"; context.goToTile?.(eventTile(record)); closeWindow?.(true); } : null,
  });
  await nativeWindow((_redraw, close) => {
    closeWindow = close;
    const frame = place(el("div", { class: "message-dialog" }), 0, 0);
    frame.append(...dialogNodes(context, layout, date, texts, parts, record));
    return [frame];
  }, null, "city-window messages-window");
  // MessageDialogCloseLive: the video flag is cleared (the port plays no video) and the queue category resets to 0.
  state.cityMessages.showVideo = false;
  state.cityMessages.category = 0;
  return outcome;
}
