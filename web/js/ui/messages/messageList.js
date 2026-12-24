/**
 * The message list window (MessageListDraw.c and MessageWindowLive.c): a panel with the title, the list of
 * up to ten messages from the scroll position (month, year and title, newest state marked by its read flag)
 * and the empty-list text when there are none. A row opens its message in the message dialog.
 */
import { el, place } from "../dom.js";
import { nativeWindow } from "../dialogs.js";
import { panel, innerPanel, text, centred, multiline, gameText } from "../advisors/advisorPage.js";
import { openMessage, openMessageType, messageLayout } from "./messageDialog.js";
import { messageListTitle } from "./messageText.js";
import { ImageTag, HelpCloseOffset, windowImageButton } from "../buildingInfo/buildingInfoPage.js";
import { topbarYear } from "../city/cityChrome.js";
import { listScrollbar, panelDrag } from "../scrollbar.js";
import { tagImageUrl } from "../uiTextures.js";
import { NO_MESSAGE, MESSAGE_CAPACITY, sortMessages } from "../../sim/cityMessages.js";

/** Image group of the message icons (ImageGroupMessageIcons, MessageListDrawMessages messageIconBase). */
const MESSAGE_ICONS_TAG = 359;
/** Icon offsets in the group: unread base 14, read base 15 (MessageListDrawMessages). */
const ICON_UNREAD_BASE = 14;
const ICON_READ_BASE = 15;
/** Message kinds of the language record that pick an icon offset (MessageIconOffset): About 1 and kind 4. */
const KIND_ABOUT = 1;
const KIND_SPECIAL = 4;
/** Icon offsets for those kinds; any other kind has offset 0. The offset 4 always draws the read icon. */
const OFFSET_ABOUT = 2;
const OFFSET_SPECIAL = 4;
/** Icon position in a row: unread x 8, read x 12, y 6 (innerX+8/12, rowY+innerY+6). */
const ICON_UNREAD_X = 8;
const ICON_READ_X = 12;
const ICON_Y = 6;

/** Text group of the message list (its title, empty text, column headings and footer). */
const LIST_GROUP = 63;
/** Text group of the month names. */
const MONTHS_GROUP = 25;
/** Pixels per layout block. */
const BLOCK = 16;
/** Window origin offsets inside the window (native layout of the list panel). */
const PANEL_TOP = 32;
const PANEL_WIDTH_BLOCKS = 30;
const PANEL_HEIGHT_BLOCKS = 22;
const TITLE_TOP = 16;
/** Inner list panel: position inside the window and size in blocks. */
const INNER_LEFT = 16;
const INNER_TOP = 102;
const INNER_WIDTH_BLOCKS = 26;
const INNER_HEIGHT_BLOCKS = 13;
/** Column headings sit above the inner panel; the rows start below it. */
const HEADING_DROP = 18;
const MONTH_COLUMN = 42;
const YEAR_COLUMN = 90;
const TITLE_COLUMN = 200;
const ROW_STEP = 20;
const ROW_TEXT_DROP = 8;
/** Footer text, its width and top, and the "Delete opened messages" button (TextGroup 63, entries 4 and 6). */
const FOOTER_ENTRY = 4;
const DELETE_ENTRY = 6;
const FOOTER_X = 56;
const FOOTER_TOP = 313;
const FOOTER_WIDTH = 366;
/** Delete button frame (ButtonBorderDraw at y 344, 280 by 28). */
const DELETE_X = 100;
const DELETE_TOP = 344;
const DELETE_WIDTH = 280;
const DELETE_HEIGHT = 28;
/** The label's native y is the panel height less this many pixels. */
const DELETE_LABEL_RISE = 33;
/** Help and close corner buttons (MessageListDrawMessages): help at (16, 342), close at (442, 348). */
const HELP_BUTTON = Object.freeze({ x: 16, y: 342, size: 27 });
const CLOSE_BUTTON = Object.freeze({ x: 442, y: 348, size: 24 });
/** Image focus ids of the help and close buttons (hover tooltips). */
const HELP_TIP_IMAGE = 10;
const CLOSE_TIP_IMAGE = 11;
/** Message type the help button shows (CityMessageListHelp opens message 34). */
const HELP_MESSAGE = 34;
/** Messages shown at once (the list shows ten rows). */
export const VISIBLE_ROWS = 10;
/** Width of the empty-list text inside the inner panel, and its offsets. */
const EMPTY_INSET = 16;
const EMPTY_TOP = 80;
const EMPTY_WIDTH_TRIM = 3;
/** Scroll arrows and track at the inner panel's right edge (WarningScrollLive; arrows 26 pixels high). */
const SCROLL_X = INNER_LEFT + INNER_WIDTH_BLOCKS * BLOCK;
const ARROW_HEIGHT = 26;
const SCROLL_UP = Object.freeze({ x: SCROLL_X + 1, y: INNER_TOP });
const SCROLL_DOWN = Object.freeze({ x: SCROLL_X + 1, y: INNER_TOP + INNER_HEIGHT_BLOCKS * BLOCK - ARROW_HEIGHT });
const TRACK_TOP = INNER_TOP + ARROW_HEIGHT;
const TRACK_BLOCKS = 9;
const THUMB_X = SCROLL_X + 9;
/** Thumb travel: the track minus the thumb's height (WarningScrollDragLive subtracts 25). */
const THUMB_TRAVEL = TRACK_BLOCKS * BLOCK - 13;

/**
 * The filed messages in list order, each with its record index. The scroll position in
 * `state.cityMessages.listScroll` picks the first row shown.
 * @param {{cityMessages: {records: Array<Object>}}} state city state
 * @returns {Array<{index: number, record: Object}>} used records with their indices
 */
export function listedMessages(state) {
  const rows = [];
  for (let index = 0; index < MESSAGE_CAPACITY; index++) {
    const record = state.cityMessages.records[index];
    if (record.type !== NO_MESSAGE) rows.push({ index, record });
  }
  return rows;
}

/**
 * Current pixel scale of the window (the `--px` factor of the native frame).
 * @returns {number} the scale, 1 when unset
 */
function pixelScale() {
  return Number.parseFloat(getComputedStyle(document.documentElement).getPropertyValue("--px")) || 1;
}

/**
 * Builds one list row: a band of ROW_STEP pixels holding the read marker, month, year and title. Its
 * children are placed relative to the row, which sits in the scrolling list at its own position.
 * @param {Object} context game context
 * @param {Object} state city state
 * @param {{index: number, record: Object}} row listed message
 * @param {number} rowIndex row number in the list from 0
 * @param {(index: number) => void} onOpen opens the message at a record index
 * @returns {HTMLElement} the placed row
 */
function rowElement(context, state, { index, record }, rowIndex, onOpen, iconUrl) {
  const line = place(el("div", { class: "message-line" }), 0, rowIndex * ROW_STEP, INNER_WIDTH_BLOCKS * BLOCK, ROW_STEP);
  const button = place(el("button", { type: "button", class: "small-label message-row", "data-unread": record.isRead ? "false" : "true" }), 0, 0, INNER_WIDTH_BLOCKS * BLOCK, ROW_STEP);
  Object.assign(button.style, { background: "none", backgroundImage: "none", border: "0", borderImage: "none", boxShadow: "none", padding: "0", margin: "0", cursor: "pointer" });
  button.addEventListener("click", () => onOpen(index));
  const rowTexts = [
    text(MONTH_COLUMN, ROW_TEXT_DROP, gameText(context, MONTHS_GROUP, record.month), "White"),
    text(YEAR_COLUMN, ROW_TEXT_DROP, yearRun(context, record.year), "White"),
    text(TITLE_COLUMN, ROW_TEXT_DROP, messageListTitle(context, state, messageLayout(context, record.type), record), "White"),
  ];
  // The pointer row draws its text in the red font (MessageListDrawMessages focusedFont).
  const setFont = (font) => rowTexts.forEach((node) => node.setAttribute("data-font", font));
  button.addEventListener("pointerenter", () => setFont("Red"));
  button.addEventListener("pointerleave", () => setFont("White"));
  const offset = messageIconOffset(layoutKind(context, record.type));
  const icon = place(el("img", { alt: "", class: "advisor-sprite message-icon", src: iconUrl }), record.isRead || offset === OFFSET_SPECIAL ? ICON_READ_X : ICON_UNREAD_X, ICON_Y);
  // The marker and texts belong to the row button, which takes the press anywhere on the row.
  button.append(icon, ...rowTexts);
  line.append(button);
  return line;
}

/**
 * Year of a listed message as drawn by BitmapTextDrawYearNative: a BC year starts with the blank that the
 * number draw puts before its digits (prefix ' '), an AD year is the era word then the number. Each run ends with a
 * space, so two spaces separate the era word and the number (as in the top bar).
 * @param {Object} context game context with the texts
 * @param {number} year year of the message
 * @returns {string} the run of text for the year column
 */
function yearRun(context, year) {
  const run = topbarYear(context.texts, year);
  return year < 0 ? ` ${run}` : run;
}

/**
 * Message kind of a listed message (the language record's messageType, MessageListDrawMessages).
 * @param {Object} context game context with the message layouts
 * @param {number} messageType message id
 * @returns {number} the kind, 0 for an unknown id
 */
function layoutKind(context, messageType) {
  return messageLayout(context, messageType)?.subtype ?? 0;
}

/**
 * Icon offset for a message kind (MessageIconOffset): 4 for kind 4, 2 for About, 0 otherwise.
 * @param {number} kind message kind
 * @returns {number} icon offset within the message icon group
 */
function messageIconOffset(kind) {
  if (kind === KIND_SPECIAL) return OFFSET_SPECIAL;
  return kind === KIND_ABOUT ? OFFSET_ABOUT : 0;
}

/**
 * Icon offset in the message icon group for a row (MessageListDrawMessages): the unread icon 14 + offset, or the
 * read icon 15 + offset; the unread icon is not used for offset 4.
 * @param {boolean} isRead read flag of the message
 * @param {number} offset icon offset from messageIconOffset
 * @returns {number} offset in the message icon group
 */
function rowIconOffset(isRead, offset) {
  return !isRead && offset !== OFFSET_SPECIAL ? ICON_UNREAD_BASE + offset : ICON_READ_BASE + offset;
}

/**
 * Icon offset of a listed message in the message icon group.
 * @param {Object} context game context with the message layouts
 * @param {Object} record message record
 * @returns {number} offset in the message icon group
 */
function rowIcon(context, record) {
  return rowIconOffset(record.isRead, messageIconOffset(layoutKind(context, record.type)));
}

/**
 * Picture URLs of the row icons, resolved before the window opens.
 * @param {Object} context game context with the image tags
 * @param {Array<{index: number, record: Object}>} rows listed messages
 * @returns {Promise<Map<number, string>>} icon URL by icon offset
 */
async function rowIconUrls(context, rows) {
  const entries = await Promise.all([...new Set(rows.map(({ record }) => rowIcon(context, record)))].map(async (offset) => [offset,
    (await tagImageUrl(context, MESSAGE_ICONS_TAG, offset)) ?? ""]));
  return new Map(entries);
}

/**
 * Label of the delete button: centred in the 280 pixels from the button's left edge at native y panel height
 * less 33 (MessageListDraw.c); it lets clicks through to the button.
 * @param {object} context game context with the texts
 * @returns {HTMLElement} the label node
 */
function deleteLabel(context) {
  const label = centred(DELETE_X, PANEL_TOP + PANEL_HEIGHT_BLOCKS * BLOCK - DELETE_LABEL_RISE, DELETE_WIDTH, gameText(context, LIST_GROUP, DELETE_ENTRY), "Black");
  label.style.pointerEvents = "none";
  return label;
}

/** Layout subtype of the messages that the delete of the opened messages keeps (MessageSubtypeTutorial). */
const KEPT_SUBTYPE = 4;

/**
 * Deletes the opened (read) messages from the table, as the "Delete opened messages" button does
 * (CityMessageListDeleteRead): a read message whose layout subtype is 4 stays. The table is sorted again and a scroll
 * at or past the limit moves to the last row (MessageListSettle).
 * @param {Object} context game context with the message layouts
 * @param {{cityMessages: Object}} state city state
 * @returns {void}
 */
export function deleteOpenedMessages(context, state) {
  const queue = state.cityMessages;
  // The native loop ends before the last record of the table.
  for (const record of queue.records.slice(0, MESSAGE_CAPACITY - 1)) {
    if (record.type !== NO_MESSAGE && record.isRead && messageLayout(context, record.type)?.subtype !== KEPT_SUBTYPE) {
      record.type = NO_MESSAGE;
    }
  }
  sortMessages(queue);
  if (queue.listScroll >= queue.scrollLimit) queue.listScroll = queue.scrollLimit - 1;
  if (queue.listScroll < 0) queue.listScroll = 0;
}

/**
 * Deletes one message from the table, as a right click on its row does (CityMessageListDeleteRow). The table is sorted
 * again and a scroll at or past the limit moves up by one row (MessageListSettle).
 * @param {{cityMessages: Object}} state city state
 * @param {number} index record index of the row, which is its place in the sorted table
 * @returns {void}
 */
export function deleteListedMessage(state, index) {
  const queue = state.cityMessages;
  if (index >= queue.messagesUsed) return;
  queue.records[index].type = NO_MESSAGE;
  sortMessages(queue);
  if (queue.listScroll >= queue.scrollLimit) queue.listScroll -= 1;
  if (queue.listScroll < 0) queue.listScroll = 0;
}

/**
 * Takes the right clicks over the list area, so that they do not close the window (the row buttons of the list take the
 * release before the window does, WarningWindowInputLive).
 * @param {HTMLElement} area list area or row
 * @param {() => void} [action] what the right click does
 * @returns {HTMLElement} the area
 */
function takeRightClick(area, action = () => {}) {
  area.addEventListener("contextmenu", (event) => {
    event.preventDefault();
    event.stopPropagation();
    action();
  });
  return area;
}

/**
 * Opens the message list window (CityMessageListOpen sorts the table first). Clicking a row opens that message's dialog
 * (the list closes first), a right click deletes it; the footer button deletes the opened messages. Resolves when the
 * list closes.
 * @param {Object} context game context
 * @param {{cityMessages: {records: Array<Object>, scroll?: number}}} state city state
 * @returns {Promise<void>} resolves when the list closes
 */
export async function openMessageList(context, state) {
  let close = null;
  sortMessages(state.cityMessages);
  const iconUrls = await rowIconUrls(context, listedMessages(state));
  const help = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Help, tipImage: HELP_TIP_IMAGE, x: HELP_BUTTON.x, y: HELP_BUTTON.y, width: HELP_BUTTON.size, height: HELP_BUTTON.size },
    "Help", () => void openMessageType(context, state, HELP_MESSAGE));
  const closeButton = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, tipImage: CLOSE_TIP_IMAGE, x: CLOSE_BUTTON.x, y: CLOSE_BUTTON.y, width: CLOSE_BUTTON.size, height: CLOSE_BUTTON.size },
    "Close", () => close?.(true));
  await nativeWindow((redraw, done) => {
    close = done;
    const rows = listedMessages(state);
    // A message read from the list returns to the list when it is closed (its previous window, MessageDialogShow).
    const onOpen = (index) => {
      close(true);
      void openMessage(context, state, index).then((outcome) => {
        if (outcome === "closed") void openMessageList(context, state);
      });
    };
    const onDelete = () => { deleteOpenedMessages(context, state); redraw(); };
    const onDeleteRow = (index) => { deleteListedMessage(state, index); redraw(); };
    const nodes = [
      panel(0, PANEL_TOP, PANEL_WIDTH_BLOCKS, PANEL_HEIGHT_BLOCKS),
      centred(0, PANEL_TOP + TITLE_TOP, PANEL_WIDTH_BLOCKS * BLOCK, gameText(context, LIST_GROUP, 0), "Title"),
      innerPanel(INNER_LEFT, INNER_TOP, INNER_WIDTH_BLOCKS, INNER_HEIGHT_BLOCKS),
      takeRightClick(place(el("div", { class: "message-list-area" }), INNER_LEFT, INNER_TOP, INNER_WIDTH_BLOCKS * BLOCK, VISIBLE_ROWS * ROW_STEP)),
    ];
    // An empty list shows neither its headings nor the footer and the delete button (MessageListDrawBackground).
    if (rows.length === 0) {
      nodes.push(multiline(INNER_LEFT + EMPTY_INSET, INNER_TOP + EMPTY_TOP,
        (INNER_WIDTH_BLOCKS - EMPTY_WIDTH_TRIM) * BLOCK, gameText(context, LIST_GROUP, 1), "Green"));
    } else {
      nodes.push(
        multiline(FOOTER_X, FOOTER_TOP, FOOTER_WIDTH, gameText(context, LIST_GROUP, FOOTER_ENTRY), "Black"),
        deleteButton(context, onDelete),
        deleteLabel(context),
        text(INNER_LEFT + MONTH_COLUMN, INNER_TOP - HEADING_DROP, gameText(context, LIST_GROUP, 2), "Black"),
        text(INNER_LEFT + TITLE_COLUMN, INNER_TOP - HEADING_DROP, gameText(context, LIST_GROUP, 3), "Black"),
        listRows(context, state, rows, onOpen, onDeleteRow, nodes, iconUrls),
      );
    }
    const frame = place(el("div", { class: "message-list" }), 0, 0);
    frame.append(...nodes, help, closeButton);
    return [frame];
  }, null, "city-window messages-window");
}

/**
 * The scrolling list of rows at the inner panel, with its scrollbar when more than VISIBLE_ROWS messages
 * are listed. The scroll position is kept in `state.cityMessages.listScroll` (the first row shown).
 * @param {Object} context game context
 * @param {{cityMessages: {scroll?: number}}} state city state
 * @param {Array<{index: number, record: Object}>} rows listed messages
 * @param {(index: number) => void} onOpen opens the message at a record index
 * @param {(index: number) => void} onDeleteRow deletes the message at a record index
 * @param {Array<Node>} nodes window nodes; the scrollbar is appended to it when it is ready
 * @param {Map<number, string>} iconUrls row icon URL by icon offset
 * @returns {HTMLElement} the placed list
 */
function listRows(context, state, rows, onOpen, onDeleteRow, nodes, iconUrls) {
  const scroller = place(el("div", { class: "message-scroll" }), INNER_LEFT, INNER_TOP, INNER_WIDTH_BLOCKS * BLOCK, VISIBLE_ROWS * ROW_STEP);
  scroller.style.overflow = "hidden";
  scroller.append(...rows.map((row, rowIndex) => takeRightClick(rowElement(context, state, row, rowIndex, onOpen, iconUrls.get(rowIcon(context, row.record))), () => onDeleteRow(row.index))));
  const lastFirst = Math.max(0, rows.length - VISIBLE_ROWS);
  const first = Math.min(state.cityMessages.listScroll ?? 0, lastFirst);
  scroller.addEventListener("scroll", () => {
    state.cityMessages.listScroll = Math.round(scroller.scrollTop / (ROW_STEP * pixelScale()));
  });
  requestAnimationFrame(() => { scroller.scrollTop = first * ROW_STEP * pixelScale(); });
  if (rows.length > VISIBLE_ROWS) {
    const holder = place(el("div", { class: "message-scrollbar" }), 0, 0);
    nodes.push(holder);
    void listScrollbar(context, { element: scroller }, {
      up: SCROLL_UP,
      down: SCROLL_DOWN,
      track: { x: SCROLL_X + 4, y: TRACK_TOP, widthBlocks: 2, heightBlocks: TRACK_BLOCKS },
      thumb: { x: THUMB_X, y: TRACK_TOP },
      travel: THUMB_TRAVEL,
      drag: panelDrag(SCROLL_X, INNER_TOP, INNER_HEIGHT_BLOCKS),
      holdArrows: true,
      rows: VISIBLE_ROWS,
      rowHeight: ROW_STEP,
    }).then((parts) => holder.append(...parts));
  }
  return scroller;
}

/**
 * The "Delete opened messages" button under the list.
 * @param {Object} context game context with the texts
 * @param {() => void} onClick deletes the opened messages
 * The framed button (MenuDrawBorderRect) draws its text 7 pixels below its top, as the native label does.
 * @returns {HTMLElement} the framed button
 */
function deleteButton(context, onClick) {
  const button = place(el("button", { type: "button", class: "message-delete", "aria-label": gameText(context, LIST_GROUP, DELETE_ENTRY) }),
    DELETE_X, DELETE_TOP, DELETE_WIDTH, DELETE_HEIGHT);
  button.addEventListener("click", onClick);
  return button;
}
