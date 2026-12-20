/**
 * The message list window (MessageListDraw.c and MessageWindowLive.c): a panel with the title, the list of
 * up to ten messages from the scroll position (month, year and title, newest state marked by its read flag)
 * and the empty-list text when there are none. A row opens its message in the message dialog.
 */
import { el, place } from "../dom.js";
import { nativeWindow } from "../dialogs.js";
import { panel, innerPanel, text, centred, multiline, gameText } from "../advisors/advisorPage.js";
import { openMessage, openMessageType, messageLayout } from "./messageDialog.js";
import { ImageTag, HelpCloseOffset, windowImageButton } from "../buildingInfo/buildingInfoPage.js";
import { yearText } from "../city/cityChrome.js";
import { NO_MESSAGE, MESSAGE_CAPACITY } from "../../sim/cityMessages.js";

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
const FOOTER_X = 55;
const FOOTER_TOP = 312;
const FOOTER_WIDTH = 330;
const DELETE_X = 100;
const DELETE_TOP = 343;
const DELETE_WIDTH = 277;
const DELETE_HEIGHT = 25;
/** Unread marker drawn left of each row (native message scroll icon). */
const ICON_X = 31;
const ICON_SIZE = 16;
const ICON_HEIGHT = 14;
/** Help and close corner buttons (MessageWindowLive HelpClose records): help 27 squares, close 24 squares. */
const HELP_BUTTON = Object.freeze({ x: 14, y: 340, size: 27 });
const CLOSE_BUTTON = Object.freeze({ x: 442, y: 344, size: 24 });
/** Message type the help button shows (CityMessageListHelp opens message 34). */
const HELP_MESSAGE = 34;
/** Messages shown at once (the list shows ten rows). */
export const VISIBLE_ROWS = 10;
/** Width of the empty-list text inside the inner panel, and its offsets. */
const EMPTY_INSET = 16;
const EMPTY_TOP = 80;
const EMPTY_WIDTH_TRIM = 3;

/**
 * The filed messages in list order, each with its record index. The scroll position in
 * `state.cityMessages.scroll` picks the first row shown.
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
 * Title of a listed message: the message's record title from Pharaoh_MM.eng.
 * @param {Object} context game context
 * @param {number} messageType message id
 * @returns {string} the title, or an empty string for an unknown id
 */
export function listTitle(context, messageType) {
  return messageLayout(context, messageType)?.title ?? "";
}

/**
 * Builds the nodes of one list row: month, year and title in the row's band.
 * @param {Object} context game context
 * @param {{index: number, record: Object}} row listed message
 * @param {number} rowIndex visible row number from 0
 * @param {(index: number) => void} onOpen opens the message at a record index
 * @returns {Array<HTMLElement>} placed nodes of the row
 */
function rowNodes(context, { index, record }, rowIndex, onOpen) {
  const top = rowIndex * ROW_STEP + INNER_TOP + ROW_TEXT_DROP;
  const hit = place(el("button", { type: "button", class: "small-label message-row", "data-unread": record.isRead ? "false" : "true" }), INNER_LEFT, INNER_TOP + rowIndex * ROW_STEP, INNER_WIDTH_BLOCKS * BLOCK, ROW_STEP);
  Object.assign(hit.style, { background: "none", backgroundImage: "none", border: "0", borderImage: "none", boxShadow: "none", padding: "0", margin: "0", cursor: "pointer" });
  hit.addEventListener("click", () => onOpen(index));
  const icon = place(el("span", { class: "message-icon" }), ICON_X, top - ROW_TEXT_DROP + 1, ICON_SIZE, ICON_HEIGHT);
  Object.assign(icon.style, { display: "block", position: "absolute", background: "rgb(170, 40, 30)", border: "1px solid rgb(90, 20, 10)" });
  return [
    hit,
    icon,
    text(INNER_LEFT + MONTH_COLUMN, top, gameText(context, MONTHS_GROUP, record.month), "Black"),
    text(INNER_LEFT + YEAR_COLUMN, top, yearText(context.texts, record.year), "Black"),
    text(INNER_LEFT + TITLE_COLUMN, top, listTitle(context, record.type), "Black"),
  ];
}

/**
 * Deletes the opened (read) messages from the table, as the "Delete opened messages" button does.
 * @param {{cityMessages: {records: Array<Object>, messagesUsed: number}}} state city state
 * @returns {void}
 */
export function deleteOpenedMessages(state) {
  for (const record of state.cityMessages.records) {
    if (record.type !== NO_MESSAGE && record.isRead) {
      record.type = NO_MESSAGE;
      state.cityMessages.messagesUsed = Math.max(0, state.cityMessages.messagesUsed - 1);
    }
  }
}

/**
 * Opens the message list window. Clicking a row opens that message's dialog (the list closes first); the
 * footer button deletes the opened messages. Resolves when the list closes.
 * @param {Object} context game context
 * @param {{cityMessages: {records: Array<Object>, scroll?: number}}} state city state
 * @returns {Promise<void>} resolves when the list closes
 */
export async function openMessageList(context, state) {
  let close = null;
  const help = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Help, x: HELP_BUTTON.x, y: HELP_BUTTON.y, width: HELP_BUTTON.size, height: HELP_BUTTON.size },
    "Help", () => void openMessageType(context, state, HELP_MESSAGE));
  const closeButton = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, x: CLOSE_BUTTON.x, y: CLOSE_BUTTON.y, width: CLOSE_BUTTON.size, height: CLOSE_BUTTON.size },
    "Close", () => close?.(true));
  await nativeWindow((redraw, done) => {
    close = done;
    const rows = listedMessages(state);
    const scroll = state.cityMessages.scroll ?? 0;
    const shown = rows.slice(scroll, scroll + VISIBLE_ROWS);
    const onOpen = (index) => { close(true); void openMessage(context, state, index); };
    const onDelete = () => { deleteOpenedMessages(state); redraw(); };
    const nodes = [
      panel(0, PANEL_TOP, PANEL_WIDTH_BLOCKS, PANEL_HEIGHT_BLOCKS),
      centred(0, PANEL_TOP + TITLE_TOP, PANEL_WIDTH_BLOCKS * BLOCK, gameText(context, LIST_GROUP, 0), "Title"),
      innerPanel(INNER_LEFT, INNER_TOP, INNER_WIDTH_BLOCKS, INNER_HEIGHT_BLOCKS),
      multiline(FOOTER_X, FOOTER_TOP, FOOTER_WIDTH, gameText(context, LIST_GROUP, FOOTER_ENTRY), "Black"),
      deleteButton(context, onDelete),
    ];
    if (rows.length === 0) {
      nodes.push(multiline(INNER_LEFT + EMPTY_INSET, INNER_TOP + EMPTY_TOP,
        (INNER_WIDTH_BLOCKS - EMPTY_WIDTH_TRIM) * BLOCK, gameText(context, LIST_GROUP, 1), "Heading"));
    } else {
      nodes.push(
        text(INNER_LEFT + MONTH_COLUMN, INNER_TOP - HEADING_DROP, gameText(context, LIST_GROUP, 2), "Heading"),
        text(INNER_LEFT + TITLE_COLUMN, INNER_TOP - HEADING_DROP, gameText(context, LIST_GROUP, 3), "Heading"),
      );
      shown.forEach((row, rowIndex) => nodes.push(...rowNodes(context, row, rowIndex, onOpen)));
    }
    const frame = place(el("div", { class: "message-list" }), 0, 0);
    frame.append(...nodes, help, closeButton);
    return [frame];
  }, null, "city-window messages-window");
}

/**
 * The "Delete opened messages" button under the list.
 * @param {Object} context game context with the texts
 * @param {() => void} onClick deletes the opened messages
 * @returns {HTMLElement} placed button
 */
function deleteButton(context, onClick) {
  const button = place(el("button", { type: "button", class: "message-delete" }, gameText(context, LIST_GROUP, DELETE_ENTRY)),
    DELETE_X, DELETE_TOP, DELETE_WIDTH, DELETE_HEIGHT);
  Object.assign(button.style, { background: "none", border: "1px solid rgb(90, 20, 10)", padding: "0", margin: "0", cursor: "pointer" });
  button.addEventListener("click", onClick);
  return button;
}
