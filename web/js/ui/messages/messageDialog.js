/**
 * The city message dialog (MessageDialogDrawLive.c and MessageWindowLive.c): a panel with the title, the
 * subtitle, the month and year of the message and the body text with its `[name]` tokens replaced. The box,
 * title and body positions come from the message's record in Pharaoh_MM.eng.
 */
import { el, place } from "../dom.js";
import { nativeWindow } from "../dialogs.js";
import { panel, multiline, centred, text, gameText } from "../advisors/advisorPage.js";
import { yearText } from "../city/cityChrome.js";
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
/** Width of the body text column. */
const BODY_WIDTH = 392;
/** Text group and entry of the "Go to site of event" label (TextGroup 12). */
const GO_TO_SITE_GROUP = 12;
const GO_TO_SITE_ENTRY = 1;
/** Position of the "Go to site" label inside the box, and its top. */
const GO_TO_SITE_X = 99;
const GO_TO_SITE_TOP = 90;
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
/** Width of the "Go to site" button in pixels. */
const GO_TO_SITE_WIDTH = 230;
/** Row height of the "Go to site" button in pixels. */
const GO_TO_SITE_HEIGHT = 20;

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
  await nativeWindow((_redraw) => {
    const frame = place(el("div", { class: "message-dialog" }), 0, 0);
    frame.append(...dialogNodes(context, layout, { year: state.year, month: state.month }, texts, null));
    return [frame];
  }, null, "city-window messages-window");
}

export function messageTexts(context, layout, record = null) {
  const values = messageTokens(record ?? { phrases: [] }, tokenLookup(context));
  const body = formatMessageText(layout.content, values);
  return { title: layout.title, subtitle: layout.subtitle, body: body ?? layout.content };
}

/**
 * Places the title, date, subtitle, body and the "Go to site" button of a message in its box (the dialog's
 * draw order). The box sits at the layout's position inside the window frame.
 * @param {Object} context game context
 * @param {Object} layout message layout record
 * @param {{year: number, month: number}} date date of the message
 * @param {{title: string, subtitle: string, body: string}} texts texts to draw
 * @param {() => void} [onGoToSite] opens the site of the event; omitted for messages without a site
 * @returns {Array<HTMLElement>} placed nodes
 */
function dialogNodes(context, layout, date, texts, onGoToSite) {
  const width = layout.boxWidth * BLOCK;
  const left = layout.boxX;
  const top = layout.boxY;
  const nodes = [place(el("div", { class: "panel" }), left, top, width, layout.boxHeight * BLOCK)];
  let bodyTop;
  if (layout.titleX === 0) {
    nodes.push(centred(left, top + TITLE_TOP, width, texts.title, "Title"));
    bodyTop = TITLE_BODY_TOP;
  } else {
    nodes.push(text(left + layout.titleX, top + layout.titleY, texts.title, "Title"));
    bodyTop = RAW_TITLE_BODY_TOP;
  }
  if (layout.subtype !== MessageSubtype.Tutorial) {
    const dateLine = `${gameText(context, MONTHS_GROUP, date.month)} ${yearText(context.texts, date.year)}`;
    nodes.push(text(left + INSET_X, top + bodyTop + DATE_DROP, dateLine, "Black"));
  }
  if (layout.subtitleX > 0) {
    nodes.push(multiline(left + layout.subtitleX, top + layout.subtitleY, width - layout.subtitleX - INSET_X, texts.subtitle, "Heading"));
  }
  const drop = layout.subtype === MessageSubtype.Tutorial ? BODY_DROP_TUTORIAL
    : layout.subtype === MessageSubtype.Disaster || layout.subtype === MessageSubtype.Invasion ? BODY_DROP_EVENT
      : BODY_DROP_DEFAULT;
  nodes.push(multiline(left + INSET_X, top + bodyTop + drop, BODY_WIDTH, texts.body, "Black"));
  if (onGoToSite) nodes.push(goToSiteButton(context, left, top, onGoToSite));
  return nodes;
}

/**
 * The "Go to site of event" button: a plain label that scrolls the city to the event.
 * @param {Object} context game context with the texts
 * @param {number} left box left in the frame
 * @param {number} top box top in the frame
 * @param {() => void} onClick called when the label is clicked
 * @returns {HTMLElement} placed button
 */
function goToSiteButton(context, left, top, onClick) {
  const button = place(el("button", { type: "button", class: "small-label message-go-to-site" }, gameText(context, GO_TO_SITE_GROUP, GO_TO_SITE_ENTRY)),
    left + GO_TO_SITE_X, top + GO_TO_SITE_TOP, GO_TO_SITE_WIDTH, GO_TO_SITE_HEIGHT);
  Object.assign(button.style, { background: "none", backgroundImage: "none", border: "0", borderImage: "none", boxShadow: "none", padding: "0", margin: "0", cursor: "pointer", textAlign: "left" });
  button.addEventListener("click", onClick);
  return button;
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
  await nativeWindow((_redraw, close) => {
    const onGoToSite = hasSite ? () => { context.goToTile?.(eventTile(record)); close(true); } : null;
    const frame = place(el("div", { class: "message-dialog" }), 0, 0);
    frame.append(...dialogNodes(context, layout, { year: record.year, month: record.month }, texts, onGoToSite));
    return [frame];
  }, null, "city-window messages-window");
}
