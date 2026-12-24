/**
 * The city message dialog (MessageDialogDrawLive.c and MessageWindowLive.c): a panel with the title, the
 * subtitle, the month and year of the message and the body text with its `[name]` tokens replaced. The box,
 * title and body positions come from the message's record in Pharaoh_MM.eng.
 */
import { el, place } from "../dom.js";
import { nativeWindow } from "../dialogs.js";
import { panel, innerPanel, multiline, centred, text, gameText, runText, border, hitArea, sprite, penLine } from "../advisors/advisorPage.js";
import { topbarYear } from "../city/cityChrome.js";
import { windowImageButton, ImageTag, HelpCloseOffset } from "../buildingInfo/buildingInfoPage.js";
import { GameFont, splitWords, wordGaps } from "../gameFont.js";
import { listScrollbar, panelDrag } from "../scrollbar.js";
import { groupRuntimeId } from "../../sim/buildingImages.js";
import { locateRuntimeImage } from "../../core/startup.js";
import { layOutPictureLines, richTextLines } from "../richText.js";
import { MessageId, MessageSubtype, NO_MESSAGE } from "../../sim/cityMessages.js";
import { EventType } from "../../sim/events.js";
import { GiftDialog, acceptGift, laterGift, refuseGift } from "../../sim/giftEvents.js";
import { RequestItem, RequestState } from "../../sim/requests.js";
import { ResourceId } from "../../sim/buildMenu.js";
import { problemGroupTile } from "../../sim/cityProblem.js";
import { empireCityName, isTemplated, messageTexts } from "./messageText.js";
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { PICTURE_BUTTONS, PICTURE_WINDOW_TOP, isStone, pictureWindowNodes, rememberDialogBody, usesPictureWindow } from "./messagePicture.js";

/** Text group of the month names (TopText.Months). */
const MONTHS_GROUP = 25;
/** Pixels per layout block. */
const BLOCK = 16;
/** The body text is as wide as the body frame less 16 pixels (MessageDialogDrawLive.c Rich: bodyWidth * 16 - 16). */
const BODY_TEXT_TRIM = 16;
/** The body text starts 8 pixels inside the body frame; its lines are 16 pixels apart. */
const BODY_TEXT_LEFT = 8;
const BODY_LINE = 16;
/** Rich text glyphs are drawn at the line's y itself, without the 3-pixel drop of bitmap text (RichTextDrawGlyph). */
const RICH_TEXT_DROP = 3;
/** A picture inside the text ("@G<n>"): 8 pixels below its line, centred in the body frame (RichTextDraw). */
const INLINE_PICTURE = Object.freeze({ drop: 8, widthTrim: 4, left: 4 });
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
/**
 * Advisor button that takes the place of the help button for a message shown from the queue, by the queue category 1 to
 * 7 (the category buttons of DialogControlsLive.c): the image offset in the advisor button group and the advisor.
 */
const CATEGORY_BUTTONS = Object.freeze([null, { offset: 0, advisor: 1 }, { offset: 12, advisor: 6 }, { offset: 15, advisor: 7 },
  { offset: 6, advisor: 4 }, { offset: 3, advisor: 2 }, { offset: 18, advisor: 8 }, { offset: 27, advisor: 11 }]);
const ADVISOR_BUTTON_TAG = 375;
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
/** Pixels the subtitle ends before the right edge of the box (subtitleWidth in MessageDialogDrawLive.c). */
const SUBTITLE_INSET = 16;
/** Pixels the body frame keeps below a picture (MessageDialogDrawLive.c ExtendImage). */
const PICTURE_GAP = 8;
/** Image group of the message pictures (ImageGroupTradePanel, the base MessageDialogDrawLive.c is bound to), the second trade-panel group, and the first picture number that belongs to it. */
const PICTURE_GROUP = 10;
const PICTURE_ALT_FIRST = 1000;
const PICTURE_GROUP_ALT = 749;
/** The "To" line of a message: text group 63, entry 5, 80 pixels right of the year's end, then the player's name after 80 more. */
const TO_GROUP = 63;
const TO_ENTRY = 5;
const TO_GAP = 80;
/** The disaster message whose first argument is an amount of debens (MessageDialogDrawLive.c), and the text of the amount. */
const AMOUNT_MESSAGE = 251;
const AMOUNT_GROUP = 8;
/** Second line of an emigration, a demand and a price message: 44 pixels below the body top; the goods icon 40 below it. */
const DETAIL = Object.freeze({ left: 64, textLeft: 100, drop: 44, iconDrop: 40, causeGroup: 12, causeFirst: 2, causes: 5, moneySuffix: " Db" });
/** Goods and time line of a request, below the drawn body text (RequestDetail of MessageDialogDrawLive.c). */
const REQUEST = Object.freeze({ iconLeft: 8, iconDrop: 81, textLeft: 20, textDrop: 86, timeLeft: 220, monthEntry: 4, complyGroup: 12, complyEntry: 2 });
/** Goods icons, the icon of debens, the text group of the goods and the distance to their plural names. */
const RESOURCES_TAG = 713;
const DEBEN_ICON = 21;
const RESOURCE_GROUP = 23;
const PLURAL_STEP = 54;
const LOAD_UNITS = 100;
/** Phrase slots of a record that the request line and the gift buttons read (CityMessageRecord.h). */
const PhraseSlot = Object.freeze({ amount: 4, item: 5, months: 6, dialogFlags: 11 });
/** Answer buttons of a gift (the generic buttons of WindowsAdvisors.c dialogRequest): 130 x 25 pixels at 280 below the box top; labels in text group 44. */
const GIFT_BUTTONS = Object.freeze([
  { flag: GiftDialog.accept, x: 306, entry: 207, answer: acceptGift },
  { flag: GiftDialog.refuse, x: 38, entry: 208, answer: refuseGift },
  { flag: GiftDialog.later, x: 172, entry: 209, answer: laterGift },
]);
const GIFT_BUTTON = Object.freeze({ y: 280, width: 130, height: 25, labelInset: 4, group: 44 });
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
  const texts = messageTexts(context, state, layout, null);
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
    if (!messageLayout(context, target)) return;
    closeWindow?.(true);
    // A full history opens the page without keeping this one.
    void openMessageType(context, state, target, history.length < HISTORY_LIMIT ? [...history, { page: messageType, scroll }] : history);
  };
  await nativeWindow((_redraw, close) => {
    closeWindow = close;
    const frame = place(el("div", { class: "message-dialog" }), 0, 0);
    frame.append(...dialogNodes(context, layout, date, texts, parts, null));
    if (scrollTop > 0) requestAnimationFrame(() => { parts.clip.scrollTop = scrollTop; });
    return [frame];
  }, null, "city-window messages-window");
  // MessageDialogCloseLive: closing the window resets the queue category.
  if (state.cityMessages) state.cityMessages.category = 0;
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
 * The goods and time line of a request message (RequestDetail of MessageDialogDrawLive.c): the goods icon, the amount and
 * name, and while the request is unanswered the months to comply. A request for troops has none.
 * @param {Object} context game context
 * @param {Object} state city state with scenarioEvents
 * @param {Object} layout message layout record
 * @param {Object} record filed city message
 * @param {number} x left of the body frame
 * @param {number} y top of the body frame plus the height of the drawn body text
 * @returns {Promise<HTMLElement[]>} placed nodes
 */
async function requestDetail(context, state, layout, record, x, y) {
  const event = state.scenarioEvents?.[record.parameter1];
  if (layout.subtype !== MessageSubtype.Request || !event) return [];
  const resource = record.phrases[PhraseSlot.item];
  if (resource === RequestItem.troops) return [];
  const counted = resource === ResourceId.Chariots || resource === ResourceId.Weapons;
  const stone = isStone(resource);
  const amount = record.phrases[PhraseSlot.amount] * (stone || counted || resource === ResourceId.Deben ? 1 : LOAD_UNITS);
  const plural = stone || (counted && amount > 1) ? PLURAL_STEP : 0;
  const nodes = [
    await sprite(context, RESOURCES_TAG, resource === ResourceId.Deben ? DEBEN_ICON : resource, x + REQUEST.iconLeft, y + REQUEST.iconDrop),
    ...await penLine(context, x + REQUEST.textLeft, y + REQUEST.textDrop, [{ number: amount }, { text: runText(context, RESOURCE_GROUP, resource + plural) }]),
  ];
  if (event.type === EventType.request && event.state < RequestState.dispatched) {
    nodes.push(...await penLine(context, x + REQUEST.timeLeft, y + REQUEST.textDrop, [
      { amount: { value: record.phrases[PhraseSlot.months], word: (many) => runText(context, AMOUNT_GROUP, REQUEST.monthEntry + (many ? 1 : 0)) } },
      { text: runText(context, REQUEST.complyGroup, REQUEST.complyEntry) },
    ]));
  }
  return nodes;
}

/**
 * The second line of an emigration, demand or price message (MessageDialogDrawLive.c): the cause of the emigration, or
 * the goods icon with the city or the price.
 * @param {Object} context game context
 * @param {Object} state city state
 * @param {Object} layout message layout record
 * @param {Object} record filed city message
 * @param {number} left left of the box
 * @param {number} top top of the body frame
 * @returns {Promise<HTMLElement[]>} placed nodes
 */
async function subtypeDetail(context, state, layout, record, left, top) {
  if (layout.subtype === MessageSubtype.Emigration) {
    const cause = state.city?.sentimentLowMoodCause ?? 0;
    return cause >= 1 && cause <= DETAIL.causes
      ? [text(left + DETAIL.left, top + DETAIL.drop, gameText(context, DETAIL.causeGroup, cause + DETAIL.causeFirst), "White")] : [];
  }
  if (layout.subtype !== MessageSubtype.DemandChange && layout.subtype !== MessageSubtype.PriceChange) return [];
  const icon = await sprite(context, RESOURCES_TAG, record.parameter2, left + DETAIL.left, top + DETAIL.iconDrop);
  if (layout.subtype === MessageSubtype.DemandChange) {
    return [icon, text(left + DETAIL.textLeft, top + DETAIL.drop, empireCityName(context, state, record.parameter1), "White")];
  }
  return [icon, ...await penLine(context, left + DETAIL.textLeft, top + DETAIL.drop, [{ number: record.parameter1, suffix: DETAIL.moneySuffix }])];
}

/**
 * The answer buttons that a gift message shows (UiActionButtonsDraw, GiftButtons.c).
 * @param {Object} context game context
 * @param {Object} layout message layout record
 * @param {number} flags answers offered (GiftDialog bits)
 * @param {(answer: Function) => void} onAnswer called with the answer function of the pressed button
 * @returns {HTMLElement[]} placed nodes
 */
function giftButtons(context, layout, flags, onAnswer) {
  return GIFT_BUTTONS.filter((entry) => (flags & entry.flag) !== 0).flatMap((entry) => {
    const x = layout.boxX + entry.x;
    const y = layout.boxY + GIFT_BUTTON.y;
    const frame = border(x, y, GIFT_BUTTON.width, GIFT_BUTTON.height);
    const label = gameText(context, GIFT_BUTTON.group, entry.entry);
    const hit = hitArea(x, y, GIFT_BUTTON.width, GIFT_BUTTON.height, () => onAnswer(entry.answer), frame);
    hit.setAttribute("aria-label", label);
    return [centred(x + GIFT_BUTTON.labelInset, y + GIFT_BUTTON.labelInset, GIFT_BUTTON.width, label, "Black"), frame, hit];
  });
}

/**
 * One numbered picture of the message pictures: the runtime image of its number, counted from 1.
 * @param {Object} context game context with the runtime images
 * @param {number} id picture number; numbers from 1000 on belong to the second picture group
 * @returns {Promise<{url: string, width: number, height: number} | null>} the picture, or null when there is none
 */
async function messagePicture(context, id) {
  const base = groupRuntimeId(context, id < PICTURE_ALT_FIRST ? PICTURE_GROUP : PICTURE_GROUP_ALT);
  const location = id > 0 && base !== null ? locateRuntimeImage(context.runtimeImages ?? [], base + (id < PICTURE_ALT_FIRST ? id - 1 : id - PICTURE_ALT_FIRST - 1)) : null;
  const url = location ? await context.sprites.imageUrl(location.library, location.imageIndex).catch(() => null) : null;
  if (!url) return null;
  const size = await new Promise((resolve) => { const probe = new Image(); probe.onload = () => resolve(probe); probe.onerror = () => resolve(null); probe.src = url; });
  return size ? { url, width: size.naturalWidth, height: size.naturalHeight } : null;
}

/**
 * The help button of a message, or the advisor button that takes its place for the category of the queue.
 * @param {Object} context game context
 * @param {Object | null} state city state of a filed message
 * @param {{help: () => void, advisor?: (advisor: number) => void}} actions button handlers
 * @param {number} x left of the button
 * @param {number} y top of the button
 * @returns {Promise<HTMLElement>} the placed button
 */
async function helpButton(context, state, actions, x, y) {
  const category = actions.advisor ? CATEGORY_BUTTONS[state?.cityMessages?.category ?? 0] ?? null : null;
  return windowImageButton(context, { tag: category ? ADVISOR_BUTTON_TAG : ImageTag.HelpClose, offset: category ? category.offset : HelpCloseOffset.Help,
    x, y, width: HELP_BUTTON.width, height: HELP_BUTTON.height },
    category ? "Advisor" : "Help", category ? () => actions.advisor(category.advisor) : actions.help);
}

/**
 * Builds the pieces of a message dialog that need the fonts and pictures before it can be drawn (the draw runs
 * synchronously): the date's year position and the help, dismiss and go-to buttons (DialogControlsLive.c).
 * @param {Object} context game context
 * @param {Object} layout message layout record
 * @param {{month: number}} date date of the message
 * @param {{body: string}} texts texts to draw
 * @param {{help: () => void, close: () => void, goToSite: (() => void) | null}} actions button handlers
 * @param {Object | null} [state] city state of a filed message
 * @param {Object | null} [record] filed city message, or null for a help page
 * @returns {Promise<{yearX: number, lines: Array<{text: string, indent: number}>, help: object | null, dismiss: object, extra: object | null}>} the prepared pieces
 */
async function dialogParts(context, layout, date, texts, actions, state = null, record = null) {
  const left = layout.boxX;
  const top = layout.boxY;
  const bottom = top + layout.boxHeight * BLOCK;
  const isMessage = layout.type === TYPE_MESSAGE;
  const monthText = gameText(context, MONTHS_GROUP, date.month);
  // The year starts after the month's pen advance (its glyphs and the end space) and the 12-pixel gap.
  const monthAdvance = context.fonts ? await context.fonts.advance(`${monthText} `, GameFont.White) : 0;
  const yearX = left + BODY_FRAME_LEFT + monthAdvance + YEAR_GAP;
  const giftFlags = actions.answer ? record.phrases[PhraseSlot.dialogFlags] : 0;
  const help = isMessage && giftFlags === 0
    ? await helpButton(context, state, actions, left + HELP_BUTTON.x, bottom - HELP_BUTTON.rise)
    : null;
  const dismiss = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, tipImage: TIP_IMAGE.Dismiss, x: left + layout.boxWidth * BLOCK - DISMISS_BUTTON.inset, y: bottom - DISMISS_BUTTON.rise, width: DISMISS_BUTTON.size, height: DISMISS_BUTTON.size },
    "Close", giftFlags === 0 ? actions.close : () => {});
  // The wrapped subtitle is 16 pixels a line; it can push the body frame down.
  let subtitleHeight = 0;
  if (layout.subtitleX > 0) {
    const starts = await context.fonts.lineStarts(splitWords(texts.subtitle.trim()), GameFont.Black, layout.boxWidth * BLOCK - layout.subtitleX - SUBTITLE_INSET, wordGaps(texts.subtitle.trim()));
    subtitleHeight = (starts.size + 1) * BODY_LINE;
  }
  // Message pictures: runtime image (group base + number - 1), as MessageDialogDrawLive.c draws image and secondImage.
  const pictures = [];
  for (const [id, x, y] of [[layout.image1Id, layout.image1X, layout.image1Y], [layout.image2Id, layout.image2X, layout.image2Y]]) {
    const picture = await messagePicture(context, id);
    if (picture) pictures.push({ ...picture, x, y });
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
  rememberDialogBody(top + bodyTop, padding);
  // The body is broken like RichTextDraw: first counted 4 blocks narrower than the box; more lines than fit make it scroll.
  const measure = await context.fonts.measurer(GameFont.White);
  const textWidth = (blocks) => blocks * BLOCK - BODY_TEXT_TRIM;
  // The pictures inside the text take empty lines of their height.
  const inlinePictures = new Map();
  for (const [, number] of texts.body.matchAll(/@G(\d+)/g)) {
    if (!inlinePictures.has(Number(number))) inlinePictures.set(Number(number), await messagePicture(context, Number(number)));
  }
  const breakLines = (blocks) => layOutPictureLines(richTextLines(texts.body, textWidth(blocks), measure), (number) => inlinePictures.get(number)?.height ?? 0);
  let lines = breakLines(layout.boxWidth - SCROLL.columnWidth);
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
      drag: panelDrag(left + BODY_FRAME_LEFT + frameBlocks * BLOCK, top + bodyTop, bodyHeight),
      holdArrows: true,
    });
  } else {
    lines = breakLines(layout.boxWidth - BODY_FRAME_WIDTH_TRIM);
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
  const details = [];
  if (isMessage && record) {
    const textHeight = Math.min(lines.length, available - 2) * BODY_LINE;
    details.push(...await subtypeDetail(context, state, layout, record, left, top + bodyTop),
      ...await requestDetail(context, state, layout, record, left + BODY_FRAME_LEFT, top + bodyTop + textHeight));
    if (layout.subtype === MessageSubtype.Disaster && record.parameter1) {
      details.push(...record.type === AMOUNT_MESSAGE
        ? await penLine(context, left + SITE_LEFT, top + bodyTop + DATE_DROP, [{ amount: { value: record.parameter1, word: (many) => runText(context, AMOUNT_GROUP, many ? 1 : 0) } }])
        : [text(left + SITE_LEFT, top + bodyTop + DATE_DROP, gameText(context, SITE_GROUP, record.parameter1), "White")]);
    } else if (layout.subtype !== MessageSubtype.Tutorial) {
      // The pen after the date (its month and year runs) carries the "To" line with the player's name.
      const yearText = date.year < 0 ? ` ${topbarYear(context.texts, date.year)}` : topbarYear(context.texts, date.year);
      const pen = monthAdvance + await context.fonts.penAdvance(yearText, GameFont.White);
      const to = runText(context, TO_GROUP, TO_ENTRY);
      const toLeft = left + BODY_FRAME_LEFT + pen + TO_GAP;
      details.push(text(toLeft, top + bodyTop + DATE_DROP, to, "White"),
        text(toLeft + await context.fonts.penAdvance(to, GameFont.White), top + bodyTop + DATE_DROP, context.playerName ?? "", "White"));
    }
    if (giftFlags !== 0) details.push(...giftButtons(context, layout, giftFlags, actions.answer));
  }
  return { yearX, details, lines, inlinePictures, help, dismiss, extra, pictures, bodyTop, available, frameBlocks, clip, scrollNodes, back, subtitleHeight };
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
    nodes.push(multiline(left + layout.subtitleX, top + layout.subtitleY, width - layout.subtitleX - SUBTITLE_INSET, texts.subtitle, "Black"));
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
  }
  const event = layout.subtype === MessageSubtype.Disaster || layout.subtype === MessageSubtype.Invasion;
  if (isMessage && event) nodes.push(text(left + GO_TO_SITE_X, top + bodyTop + GO_TO_SITE_DROP, gameText(context, GO_TO_SITE_GROUP, GO_TO_SITE_ENTRY), "White"));
  const secondLine = event || layout.subtype === MessageSubtype.Emigration || layout.subtype === MessageSubtype.DemandChange || layout.subtype === MessageSubtype.PriceChange;
  const drop = !isMessage ? DATE_DROP : layout.subtype === MessageSubtype.Tutorial ? BODY_DROP_TUTORIAL : secondLine ? BODY_DROP_EVENT : BODY_DROP_DEFAULT;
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
    const picture = line.picture === undefined ? null : parts.inlinePictures.get(line.picture);
    if (picture) {
      const centring = Math.trunc((frameBlocks * BLOCK - picture.width - INLINE_PICTURE.widthTrim) / 2);
      clip.append(place(el("img", { class: "advisor-sprite message-picture", alt: "", src: picture.url }),
        left + BODY_FRAME_LEFT + BODY_TEXT_LEFT + centring - INLINE_PICTURE.left - clipLeft, lineY - RICH_TEXT_DROP + INLINE_PICTURE.drop));
    }
  });
  // A spacer gives the scroll its range: the last line stays one line from the bottom, as the native scroll maximum (lines less visible lines).
  clip.append(place(el("span", { class: "message-body-end" }), 0, Math.max(0, parts.lines.length - (available - 2)) * BODY_LINE + clipHeight - 1));
  nodes.push(clip, ...parts.scrollNodes);
  if (parts.back) {
    nodes.push(parts.back, text(left + BACK_BUTTON.labelX, top + layout.boxHeight * BLOCK - BACK_BUTTON.labelRise, gameText(context, BACK_LABEL_GROUP, 0), "White"));
  }
  nodes.push(...[parts.help, parts.dismiss, parts.extra].filter(Boolean), ...parts.details);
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
 * Centres the city on the place of a message (MessageDialogGoTo): an invasion message asks first for the company of its
 * invasion, which has moved since; a message without a place leaves the view alone.
 * @param {Object} context game context with goToTile
 * @param {Object} state city state
 * @param {{subtype: number}} layout message layout record
 * @param {{parameter1: number, parameter2: number}} record city message record
 * @returns {void}
 */
export function goToSite(context, state, layout, record) {
  const company = layout.subtype === MessageSubtype.Invasion ? problemGroupTile(state, record.parameter1) : 0;
  const tile = company > 0 ? company : record.parameter2;
  if (tile > 0 && tile < MAP_SIDE * MAP_SIDE) context.goToTile?.(eventTile({ parameter2: tile }));
}

/**
 * The picture window of a message with its buttons (MessageWindowDrawLive with DialogControlsLive.c): the answers of a
 * gift, or the help or advisor button, and the dismiss button.
 * @param {Object} context game context
 * @param {Object} state city state
 * @param {Object} layout message layout record
 * @param {Object} record filed city message
 * @param {{title: string, body: string}} texts texts to draw
 * @param {Object} actions button handlers (help, close, advisor and answer, which is null without a gift offer)
 * @returns {Promise<HTMLElement[]>} placed nodes
 */
async function pictureWindow(context, state, layout, record, texts, actions) {
  const nodes = await pictureWindowNodes(context, state, layout, record, texts);
  if (actions.answer) {
    nodes.push(...giftButtons(context, { boxX: 0, boxY: PICTURE_WINDOW_TOP }, record.phrases[PhraseSlot.dialogFlags], actions.answer));
  } else {
    nodes.push(await helpButton(context, state, actions, PICTURE_BUTTONS.help.x, PICTURE_WINDOW_TOP + PICTURE_BUTTONS.help.y));
  }
  nodes.push(await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, x: PICTURE_BUTTONS.dismiss.x,
    y: PICTURE_WINDOW_TOP + PICTURE_BUTTONS.dismiss.y, width: DISMISS_BUTTON.size, height: DISMISS_BUTTON.size }, "Close",
    actions.answer ? () => {} : actions.close));
  return nodes;
}

/**
 * Opens the dialog of the city message at record `index` (MessageDialogShow). Resolves when it closes;
 * right-click and back close it. The record is marked read. The result tells the caller where the original goes
 * next: "closed" returns to the window it was opened from (MessageDialogCloseLive goes to the previous window),
 * "site" to the city (MenuMessageGoTo), "advisor" to the advisor of the message and "help" to the help message that replaced it.
 * @param {Object} context game context
 * @param {{cityMessages: {records: Array<Object>}}} state city state
 * @param {number} index record index in the message table
 * @param {boolean} [popup] whether the message queue shows it: a message with a picture then has the picture window
 * @returns {Promise<"closed"|"site"|"advisor"|"help"|undefined>} how the dialog closed (undefined when nothing opened)
 */
export async function openMessage(context, state, index, popup = false) {
  const record = state.cityMessages.records[index];
  if (!record || record.type === NO_MESSAGE) {
    state.cityMessages.dialogPending = false;
    return;
  }
  const layout = messageLayout(context, record.type);
  if (!layout) {
    state.cityMessages.dialogPending = false;
    return;
  }
  state.cityMessages.dialogPending = true;
  record.isRead = true;
  const texts = messageTexts(context, state, layout, record);
  const hasSite = layout.subtype === MessageSubtype.Disaster || layout.subtype === MessageSubtype.Invasion;
  let closeWindow = null;
  let outcome = "closed";
  let advisorOpened = false;
  const answers = record.type === MessageId.Gift && isTemplated(record) ? record.phrases[PhraseSlot.dialogFlags] : 0;
  const date = { year: record.year, month: record.month };
  const actions = {
    help: () => { outcome = "help"; closeWindow?.(true); void openMessageType(context, state, HELP_PAGE); },
    close: () => closeWindow?.(true),
    goToSite: hasSite ? () => { outcome = "site"; goToSite(context, state, layout, record); closeWindow?.(true); } : null,
    // Native AdvisorsShowChecked: the advisor window takes the place of the dialog; only an advisor that is not available
    // runs the close routine of the dialog.
    advisor: (advisor) => { outcome = "advisor"; advisorOpened = context.openAdvisor?.(advisor) === true; closeWindow?.(true); },
    // A gift offer (category 8) is left only by an answer: the answer takes effect before the dialog closes.
    answer: answers !== 0 ? (respond) => { respond(state, record.phrases, answers); closeWindow?.(true); } : null,
  };
  const nodes = usesPictureWindow(layout, popup)
    ? await pictureWindow(context, state, layout, record, texts, actions)
    : dialogNodes(context, layout, date, texts, await dialogParts(context, layout, date, texts, actions, state, record), record);
  await nativeWindow((_redraw, close) => {
    closeWindow = close;
    const frame = place(el("div", { class: "message-dialog" }), 0, 0);
    frame.append(...nodes);
    if (answers !== 0) {
      const keepOpen = (event) => { event.preventDefault(); event.stopImmediatePropagation(); };
      requestAnimationFrame(() => frame.closest("dialog")?.addEventListener("contextmenu", keepOpen, true));
    }
    return [frame];
  }, null, "city-window messages-window");
  state.cityMessages.dialogPending = false;
  if (advisorOpened) return outcome;
  // MessageDialogCloseLive: the video flag is cleared (the movie stops with its window) and the queue category resets to 0.
  state.cityMessages.showVideo = false;
  state.cityMessages.category = 0;
  return outcome;
}
