/**
 * Texts of the city messages: the phrases of EVENTMSG.TXT that an event message names in its record, with their
 * `[name]` tokens replaced (MessageTokens.c, EventTextFormat.c, WindowsEventText.c). A message without phrases keeps
 * the texts of its layout.
 */
import { EVENT_PHRASE_KEYS } from "../../assets/eventPhraseKeys.js";
import { formatMessageText, messageTokens } from "../../sim/cityMessages.js";
import { gameText } from "../advisors/advisorPage.js";

/** Text groups of the token values (MessageTokens.h) and the first entry of the ranks, resources and foreign armies. */
const TextGroup = Object.freeze({
  cityNamesClassical: 21, resourceNames: 23, playerRanks: 32, enemyNames: 37, pharaohNames: 151, playerTitles: 152, godNames: 157, cityNames: 195,
});
const RANK_FIRST = 11;
const RESOURCE_FIRST = 54;
const FOREIGN_ARMY_FIRST = 28;
/** Phrase slots of the texts of a record (CityMessageRecord.h). */
const PhraseSlot = Object.freeze({ body: 0, title: 1, subtitle: 2 });
/** Prefix of every phrase key in EVENTMSG.TXT. */
const KEY_PREFIX = "phrase_";

/** Phrase texts by lower-case key for each parsed EVENTMSG.TXT (the native key compare ignores case). */
const phraseTables = new WeakMap();

/**
 * Finds the template of an event phrase.
 * @param {{eventMessages?: Map<string, string>}} context game context with the parsed EVENTMSG.TXT
 * @param {number} id phrase id
 * @returns {string | null} the template, or null for an unknown id
 */
export function eventPhrase(context, id) {
  const source = context.eventMessages;
  if (!source || id < 0 || id >= EVENT_PHRASE_KEYS.length) return null;
  if (!phraseTables.has(source)) {
    phraseTables.set(source, new Map([...source].map(([key, phrase]) => [key.toLowerCase(), phrase])));
  }
  return phraseTables.get(source).get(KEY_PREFIX + EVENT_PHRASE_KEYS[id].toLowerCase()) ?? null;
}

/**
 * Name of an empire city by its city record.
 * @param {Object} context game context with the texts and settings
 * @param {Object} state city state with empire.cities
 * @param {number} cityId city record index
 * @returns {string} the city name, "" without a record
 */
export function empireCityName(context, state, cityId) {
  const city = state.empire?.cities?.[cityId];
  if (!city) return "";
  return gameText(context, context.settings?.classicalNames ? TextGroup.cityNamesClassical : TextGroup.cityNames, city.nameId);
}

/**
 * Name of the player with the title of the scenario (MessageTokenPlayerName): the family name, then the title when the
 * scenario sets one.
 * @param {Object} context game context with texts, playerName and game.info
 * @returns {string} the name
 */
export function titledPlayerName(context) {
  const family = context.playerName ?? "";
  const title = context.game?.info?.playerTitle;
  return title ? `${family} ${gameText(context, TextGroup.playerTitles, title)}` : family;
}

/**
 * Text lookups of the tokens (Refresh of WindowsEventText.c): the player, the Pharaoh and the enemy of the scenario and
 * the names behind the ids of a record.
 * @param {Object} context game context with texts, playerName, settings and game.info
 * @param {Object} state city state
 * @param {{phrases: number[]}} record message record
 * @returns {Object} lookup object for messageTokens
 */
function tokenLookup(context, state, record) {
  const info = context.game?.info ?? {};
  const name = (group, entry) => gameText(context, group, entry);
  return {
    playerRank: state.city?.initialRank ?? 0,
    enemyType: state.enemyKind ?? 0,
    rankName: (rank) => name(TextGroup.playerRanks, rank + RANK_FIRST),
    playerName: () => titledPlayerName(context),
    cityName: (cityId) => empireCityName(context, state, cityId),
    pharaohName: () => name(TextGroup.pharaohNames, info.currentPharaoh ?? 0),
    foreignArmyName: (type) => name(TextGroup.enemyNames, type + FOREIGN_ARMY_FIRST),
    godName: (god) => name(TextGroup.godNames, god),
    resourceName: (resource) => name(TextGroup.resourceNames, resource + RESOURCE_FIRST),
    formatPhrase: (id, alternate) => formatEventPhrase(context, state, record, id, alternate),
  };
}

/**
 * Event phrase `id` with the tokens of a message record replaced (EventTextFormat).
 * @param {Object} context game context
 * @param {Object} state city state
 * @param {{phrases: number[]}} record message record
 * @param {number} id phrase id
 * @param {boolean} [alternate] true to take the city, goods and god of the reason
 * @returns {string} the text, "" for an unknown phrase or token
 */
export function formatEventPhrase(context, state, record, id, alternate = false) {
  const template = eventPhrase(context, id);
  if (template === null) return "";
  return formatMessageText(template, messageTokens(record, tokenLookup(context, state, record), alternate)) ?? "";
}

/**
 * The texts of a message to draw (the start of MessageDialogDrawLive): the layout's title, subtitle and body, each
 * replaced by the event phrase that a templated record names.
 * @param {Object} context game context
 * @param {Object} state city state
 * @param {{title: string, subtitle: string, content: string}} layout message layout record
 * @param {{phrases: number[]} | null} [record] filed city message, or null for a help page
 * @returns {{title: string, subtitle: string, body: string}} texts to draw
 */
export function messageTexts(context, state, layout, record = null) {
  const templated = isTemplated(record);
  const pick = (slot, usual) => (templated && record.phrases[slot] >= 0 ? formatEventPhrase(context, state, record, record.phrases[slot]) : usual);
  return {
    title: pick(PhraseSlot.title, layout.title),
    subtitle: pick(PhraseSlot.subtitle, layout.subtitle),
    body: pick(PhraseSlot.body, layout.content),
  };
}

/**
 * Tells whether a record carries event phrases (the templated flag of CityMessageQueue.c).
 * @param {{phrases: number[]} | null} record filed city message
 * @returns {boolean} true for an event message
 */
export function isTemplated(record) {
  return (record?.phrases?.[PhraseSlot.body] ?? -1) >= 0;
}

/**
 * Title of a message in the message list (MessageListDraw.c): the phrase of its title slot, else the layout's title.
 * @param {Object} context game context
 * @param {Object} state city state
 * @param {{title: string} | null} layout message layout record
 * @param {{phrases: number[]}} record filed city message
 * @returns {string} the title
 */
export function messageListTitle(context, state, layout, record) {
  const phrase = record.phrases?.[PhraseSlot.title] ?? -1;
  return phrase >= 0 ? formatEventPhrase(context, state, record, phrase) : layout?.title ?? "";
}
