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

/** Text group of the month names (TopText.Months). */
const MONTHS_GROUP = 25;
/** Text group of the ruler's name lines (player title and name). */
const PLAYER_GROUP = 63;
/** Text group of the resource names (ResourceNameTextFirst is applied by the token lookup). */
const RESOURCE_GROUP = 23;
/** Pixels per layout block. */
const BLOCK = 16;
/** Left inset of the body. */
const INSET_X = 16;
/** Left inset of the date line from the body's left edge (native bodyX + 10). */
const DATE_INSET_X = 10;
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
export function messageTexts(context, layout, record = null) {
  const values = messageTokens(record ?? { phrases: [] }, tokenLookup(context));
  const body = formatMessageText(layout.content, values);
  return { title: layout.title, subtitle: layout.subtitle, body: body ?? layout.content };
}

/**
 * Places the title, date, subtitle and body of a message in the panel (the dialog's draw order).
 * @param {Object} context game context
 * @param {Object} layout message layout record
 * @param {{year: number, month: number}} date date of the message
 * @param {{title: string, subtitle: string, body: string}} texts texts to draw
 * @returns {Array<HTMLElement>} placed nodes
 */
function dialogNodes(context, layout, date, texts) {
  const width = layout.boxWidth * BLOCK;
  const nodes = [panel(0, 0, layout.boxWidth, layout.boxHeight)];
  let bodyTop;
  if (layout.titleX === 0) {
    nodes.push(centred(0, TITLE_TOP, width, texts.title, "Title"));
    bodyTop = TITLE_BODY_TOP;
  } else {
    nodes.push(text(layout.titleX, layout.titleY, texts.title, "Title"));
    bodyTop = RAW_TITLE_BODY_TOP;
  }
  if (layout.subtype !== MessageSubtype.Tutorial) {
    const dateLine = `${gameText(context, MONTHS_GROUP, date.month)} ${yearText(context.texts, date.year)}`;
    nodes.push(text(INSET_X + DATE_INSET_X, bodyTop + DATE_DROP, dateLine, "Black"));
  }
  if (layout.subtitleX > 0) {
    nodes.push(multiline(layout.subtitleX, layout.subtitleY, width - layout.subtitleX - INSET_X, texts.subtitle, "Heading"));
  }
  const drop = layout.subtype === MessageSubtype.Tutorial ? BODY_DROP_TUTORIAL
    : layout.subtype === MessageSubtype.Disaster || layout.subtype === MessageSubtype.Invasion ? BODY_DROP_EVENT
      : BODY_DROP_DEFAULT;
  nodes.push(multiline(INSET_X, bodyTop + drop, width - INSET_X * 2, texts.body, "Black"));
  return nodes;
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
  const nodes = dialogNodes(context, layout, { year: record.year, month: record.month }, texts);
  const frame = place(el("div", { class: "message-dialog" }), 0, 0);
  frame.append(...nodes);
  await nativeWindow(() => [frame], null, "city-window messages-window");
}
