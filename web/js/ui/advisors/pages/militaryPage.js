/**
 * Military advisor page (MilitaryAdvisorDraw in MilitaryAdvisor.c): the soldier and legion counts, the threat line,
 * the battle summary, and one row per player company with its go-to and return-to-fort buttons over the advisor
 * background. Attack-near, to-standard and the service toggle are not on the page yet.
 */
import { panel, innerPanel, sprite, text, centred, multiline, gameText, hitArea } from "../advisorPage.js";
import { imageButton } from "../../uiTextures.js";
import { place } from "../../dom.js";
import { isPlayerCompany } from "../../../sim/military/formations.js";
import { legionIsOnShip } from "../../../sim/legionRequests.js";
import { militaryRequestScan } from "../../../sim/warshipOrders.js";
import { serviceButtonState, legionRecallShown } from "../../../sim/military/kingdomService.js";
import { SOLDIER_TYPES } from "../../../sim/military/soldiers.js";

/** Text group of the page and the alternate-font text group of its empty message. */
const TEXTS = 51;
const ALTERNATE_TEXTS = 138;
/** Image tags: the advisor portraits, the bullets, the legion footer. */
const ImageTag = Object.freeze({ Portraits: 397, Bullet: 427, Footer: 273, Standard: 396, ShipStandard: 272, Morale: 271, Buttons: 400 });
/** Offsets in the command button group: go to, return to fort (not at the fort) and return to fort (at the fort). */
const ButtonOffset = Object.freeze({ GoTo: 0, Return: 1, AtFort: 2 });
/** Column of the kingdom service button (its border is 30 pixels left of the sprite column). */
const SERVICE_LEFT = 560;
/** Recall or empire button of the page (native rectangle 545, 35 to 620, 70) and the navy switch footer (532, 347 to 612, 395). */
const EMPIRE_BUTTON = Object.freeze({ x: 545, y: 35, width: 75, height: 35 });
const NAVY_BUTTON = Object.freeze({ x: 532, y: 347, width: 80, height: 48 });
/** Morale sprite column and the strength divisor of its offset (native strength + 10 over 20). */
const MORALE_SPRITE_LEFT = 363;
const STRENGTH_OFFSET_BIAS = 10;
const STRENGTH_OFFSET_DIVISOR = 20;
/** Company rows (native DrawFormationRow): first row and row step, and the columns of the standard, name and buttons. */
const ROW_TOP = 82;
const ROW_STEP = 44;
const ROW_MAX = 6;
const STANDARD_LEFT = 48;
const NAME_LEFT = 100;
const MORALE_LEFT = 200;
const MORALE_WIDTH = 150;
const GOTO_LEFT = 440;
const RETURN_LEFT = 503;
/** Column of the busy text of a company on a request (native PX + 500). */
const BUSY_LEFT = 500;
const BUTTON_WIDTH = 34;
const BUTTON_HEIGHT = 24;
/** Text group of the company names and texts (native text 138): soldier types 33 charioteer, 34 infantry, 35 archer. */
const COMPANY_TEXT = 138;
const TypeEntry = Object.freeze({ [SOLDIER_TYPES.charioteer]: 33, [SOLDIER_TYPES.infantry]: 34, [SOLDIER_TYPES.archer]: 35 });
/** Morale entry: MORALE_ENTRY plus morale / 5 (native morale / 5 plus 37). */
const MORALE_ENTRY = 37;
const MORALE_DIVISOR = 5;
/** Offset of the military advisor's portrait in its image group (the native adds one to the base). */
const PORTRAIT = 1;
const FOOTER = 0;
/** Player count indices (PlayerRecord.h) of the soldiers and legions shown on the page. */
const PlayerCount = Object.freeze({ Soldiers: 10, Legions: 7 });
/** Text entries of the page (TEXTS group). */
const Entry = Object.freeze({
  Title: 0, Battles: 1, BattlesLand: 2, BattlesSea: 3, BattlesSeaOther: 4, Soldiers: 7,
  FormationsEmpty: 16, Lost: 17, Ready: 18, Busy: 29, Empire: 5, EmpireSecond: 6, Recall: 30, RecallSecond: 31,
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
 * Company records of the page: the player's legions in the formation table (in table order).
 * @param {object} state city state with formations
 * @returns {Array<object>} company records with their formation index as `id`
 */
export function companyRows(state) {
  return (state?.formations ?? []).map((formation, id) => ({ ...formation, id }))
    .filter((formation) => formation.id > 0 && isPlayerCompany(formation));
}

/**
 * Places one command button of a company row; a row at the fort shows its inactive return button.
 * @param {object} context render context
 * @param {number} offset image offset in the command button group
 * @param {number} x button left in window pixels
 * @param {number} y button top in window pixels
 * @param {Function | null} onclick click handler, or null for a shown but inactive button
 * @returns {Promise<object>} the placed node
 */
async function commandButton(context, offset, x, y, onclick) {
  if (!onclick) return sprite(context, ImageTag.Buttons, offset, x, y);
  const node = await imageButton(context, { tag: ImageTag.Buttons, offset }, "", onclick);
  return place(node, x, y, BUTTON_WIDTH, BUTTON_HEIGHT);
}

/**
 * Nodes of one company row: the standard, the name, the soldier count, the morale, the strength sprite and the go-to,
 * return and kingdom service buttons. A company on a request shows its busy text instead of the buttons (native
 * DrawFormationRow).
 * @param {object} context render context
 * @param {object} company company record with `id`
 * @param {number} row row index
 * @param {{goTo?: Function, returnToFort?: Function, toggleService?: Function}} actions order callbacks of the page
 * @param {object} state city state with walkers and scenario events
 * @returns {Promise<Array>} nodes of the row
 */
async function companyRow(context, company, row, actions, state) {
  const top = ROW_TOP + row * ROW_STEP;
  const atFort = company.isAtFort !== 0;
  const onShip = legionIsOnShip(state, company);
  const typeText = gameText(context, COMPANY_TEXT, TypeEntry[company.walkerType] ?? TypeEntry[SOLDIER_TYPES.infantry]);
  const nodes = [
    await sprite(context, onShip ? ImageTag.ShipStandard : ImageTag.Standard, company.legionId, STANDARD_LEFT, top),
    text(NAME_LEFT, top + 1, gameText(context, COMPANY_TEXT, company.legionId)),
    text(NAME_LEFT, top + 18, [company.memberCount ?? 0, " ", typeText]),
    centred(MORALE_LEFT, top + 9, MORALE_WIDTH, [gameText(context, COMPANY_TEXT, MORALE_ENTRY + Math.trunc((company.morale ?? 0) / MORALE_DIVISOR))]),
  ];
  if (company.requestEventId >= 0) {
    nodes.push(text(BUSY_LEFT, top + 4, gameText(context, TEXTS, Entry.Busy), ALTERNATE_FONT));
  } else {
    const requests = militaryRequestScan(state);
    nodes.push(await commandButton(context, ButtonOffset.GoTo, GOTO_LEFT, top + 1, actions.goTo ? () => actions.goTo(company) : null));
    nodes.push(await commandButton(context, atFort ? ButtonOffset.AtFort : ButtonOffset.Return, RETURN_LEFT, top + 1,
      !atFort && actions.returnToFort ? () => actions.returnToFort(company) : null));
    const record = state.formations?.[company.id] ?? company;
    const offset = serviceButtonState(record, "empireService", onShip ? requests.seaCount > 0 : requests.landCount > 0);
    nodes.push(await commandButton(context, offset, SERVICE_LEFT, top + 1, actions.toggleService ? () => actions.toggleService(company) : null));
  }
  nodes.push(await sprite(context, ImageTag.Morale, Math.trunc(((company.strength ?? 0) + STRENGTH_OFFSET_BIAS) / STRENGTH_OFFSET_DIVISOR),
    MORALE_SPRITE_LEFT, top + 4));
  return nodes;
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
 * The recall or empire button of the footer (native rectangle 545, 35) with its two-line label: the recall texts while a
 * company serves the kingdom, the send texts otherwise (MilitaryAdvisorDrawForeground).
 * @param {object} context render context
 * @param {Array} formations active formation records
 * @param {{dispatch?: Function}} actions page callbacks
 * @returns {Array} the label texts and the button
 */
function empireButton(context, formations, actions) {
  const recall = legionRecallShown(formations);
  const t = (entry) => gameText(context, TEXTS, entry);
  const labels = recall
    ? [text(550, 40, t(Entry.Recall), NORMAL_FONT), text(550, 54, t(Entry.RecallSecond), NORMAL_FONT)]
    : [text(550, 43, t(Entry.Empire), NORMAL_FONT), text(550, 58, t(Entry.EmpireSecond), NORMAL_FONT)];
  return [
    ...labels,
    hitArea(EMPIRE_BUTTON.x, EMPIRE_BUTTON.y, EMPIRE_BUTTON.width, EMPIRE_BUTTON.height, () => actions.dispatch?.()),
  ];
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
  const formations = data.formations ?? companyRows(data.state);
  const actions = data.militaryActions ?? {};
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
    sprite(context, ImageTag.Footer, FOOTER + 1, FOOTER_LEFT, FOOTER_TOP),
    hitArea(NAVY_BUTTON.x, NAVY_BUTTON.y, NAVY_BUTTON.width, NAVY_BUTTON.height, () => actions.showNavy?.()),
    ...empireButton(context, formations, actions),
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
  if (hasFormations(formations)) {
    const rows = formations.slice(0, ROW_MAX);
    for (const [row, company] of rows.entries()) nodes.push(...(await companyRow(context, company, row, actions, data.state ?? {})));
  }
  if (!hasFormations(formations)) {
    nodes.push(multiline(EMPTY_LEFT, EMPTY_TOP, EMPTY_WIDTH, t(Entry.FormationsEmpty), ALTERNATE_FONT));
  }
  return nodes;
}
