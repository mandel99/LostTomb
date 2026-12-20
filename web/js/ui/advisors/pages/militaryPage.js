/**
 * Military advisor page (MilitaryAdvisorDraw in MilitaryAdvisor.c): the soldier and legion counts, the
 * threat line, the battle summary and the active formations over the advisor background. The formation
 * rows need the formation records, which the city state does not carry yet; they are listed as a count.
 */
import { panel, innerPanel, sprite, text, multiline, gameText } from "../advisorPage.js";

/** Text group of the page and the alternate-font text group of its empty message. */
const TEXTS = 51;
const ALTERNATE_TEXTS = 138;
/** Image tags: the advisor portraits, the bullets, the legion footer. */
const ImageTag = Object.freeze({ Portraits: 397, Bullet: 427, Footer: 273 });
/** Offset of the military advisor's portrait in its image group (the native adds one to the base). */
const PORTRAIT = 1;
const FOOTER = 0;
/** Player count indices (PlayerRecord.h) of the soldiers and legions shown on the page. */
const PlayerCount = Object.freeze({ Soldiers: 10, Legions: 7 });
/** Text entries of the page (TEXTS group). */
const Entry = Object.freeze({
  Title: 0, Battles: 1, BattlesLand: 2, BattlesSea: 3, BattlesSeaOther: 4, Soldiers: 7,
  FormationsEmpty: 16, Lost: 17, Ready: 18,
});
/** Entry of the alternate-group caption of the summary line (FontAlternate; font name unconfirmed). */
const ALTERNATE_EMPTY_ENTRY = 36;
/** Font names: the normal text font and the alternate font (FontAlternate; its name is unconfirmed). */
const NORMAL_FONT = "Black";
const ALTERNATE_FONT = "Green";
/** Geometry in pixels (window origin at 0, 0). */
const PANEL_WIDTH = 40;
const PANEL_HEIGHT = 26;
const TITLE_LEFT = 60;
const SUMMARY_TOP = 43;
const SUMMARY_LOWER_TOP = 58;
const LIST_LEFT = 32;
const LIST_TOP = 70;
const LIST_WIDTH = 36;
const LIST_HEIGHT = 17;
const EMPTY_TOP = 200;
const EMPTY_WIDTH = 496;
const EMPTY_LEFT = 64;
const SOLDIER_LINE_TOP = 348;
const THREAT_TOP = 358;
const FOOTER_LEFT = 532;
const FOOTER_TOP = 347;

/**
 * Number of a player count (soldiers or legions) on the military record.
 * @param {object} city player record with `militaryCounts` indexed by PlayerCount
 * @param {number} index PlayerCount index
 * @returns {number} the count, 0 when unknown
 */
export function militaryCount(city, index) {
  return city.militaryCounts?.[index] ?? 0;
}

/**
 * Whether the page lists formations (formations exist) or the empty message.
 * @param {Array} formations active formation records
 * @returns {boolean} true when at least one formation is active
 */
export function hasFormations(formations) {
  return (formations?.length ?? 0) > 0;
}

/**
 * Draws the military page. `data.state.city` is the player record, `data.formations` the active
 * formations (records not yet bound: an empty list shows the empty message) and `data.threatEntry` the
 * text entry of the threat line, which is left out while it is undefined.
 * @param {object} context render context with the texts and image lookups
 * @param {{state: object, info: object, parsed: object}} data advisor data
 * @returns {Promise<Array>} nodes placed in the advisor area
 */
export async function militaryPage(context, data) {
  const city = data.state?.city ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const formations = data.formations ?? [];
  const nodes = [
    panel(0, 0, PANEL_WIDTH, PANEL_HEIGHT),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(TITLE_LEFT, 12, t(Entry.Title), "Title"),
    text(425, SUMMARY_TOP, t(Entry.Battles)),
    text(425, SUMMARY_LOWER_TOP, t(Entry.BattlesLand)),
    text(490, SUMMARY_TOP, t(Entry.BattlesSea)),
    text(490, SUMMARY_LOWER_TOP, t(Entry.BattlesSeaOther)),
    text(350, SUMMARY_TOP, t(Entry.Lost)),
    text(330, SUMMARY_LOWER_TOP, t(Entry.Ready)),
    text(250, SUMMARY_LOWER_TOP, gameText(context, ALTERNATE_TEXTS, ALTERNATE_EMPTY_ENTRY), ALTERNATE_FONT),
    innerPanel(LIST_LEFT, LIST_TOP, LIST_WIDTH, LIST_HEIGHT),
    sprite(context, ImageTag.Footer, FOOTER, FOOTER_LEFT, FOOTER_TOP),
  ];
  const threatLine = data.threatEntry;
  if (hasFormations(formations)) {
    nodes.push(sprite(context, ImageTag.Bullet, 0, 50, SOLDIER_LINE_TOP));
    nodes.push(text(70, SOLDIER_LINE_TOP, [militaryCount(city, PlayerCount.Soldiers), " ", t(Entry.Soldiers)], NORMAL_FONT));
    nodes.push(text(250, SOLDIER_LINE_TOP, militaryCount(city, PlayerCount.Legions), NORMAL_FONT));
  }
  if (threatLine !== undefined) {
    nodes.push(sprite(context, ImageTag.Bullet, 0, 50, THREAT_TOP));
    nodes.push(text(70, THREAT_TOP, t(threatLine), NORMAL_FONT));
  }
  if (!hasFormations(formations)) {
    nodes.push(multiline(EMPTY_LEFT, EMPTY_TOP, EMPTY_WIDTH, t(Entry.FormationsEmpty), ALTERNATE_FONT));
  }
  return nodes;
}
