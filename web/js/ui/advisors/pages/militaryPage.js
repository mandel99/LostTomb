/**
 * Military advisor page (MilitaryAdvisorDraw in MilitaryAdvisor.c): the soldier and legion counts, the threat line,
 * the battle line, and one row per player company with its go-to, return-to-fort and kingdom service buttons over the
 * advisor background (MilitaryAdvisorDrawForeground: the focus borders and the recall or empire label).
 */
import { panel, innerPanel, sprite, text, centred, multiline, gameText, runText, hitArea, border, penLine } from "../advisorPage.js";
import { EventType } from "../../../sim/events.js";
import { RequestItem, RequestState } from "../../../sim/requests.js";
import { invasionRunning } from "../../../sim/constructionWarnings.js";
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
/** Border columns of the go-to, return and kingdom service buttons (native GenericButton bounds 440, 500, 560). */
const GOTO_LEFT = 440;
const RETURN_LEFT = 500;
const SERVICE_LEFT = 560;
/** Border column of the strength sprite (native Border at PX + 360). */
const STRENGTH_LEFT = 360;
/** Row buttons: a 30-pixel border one below the row top and the sprite 3 pixels inside it. */
const BUTTON_SIZE = 30;
const BUTTON_INSET = 3;
/** Recall or empire button of the page (native rectangle 545, 35 to 620, 70) and the navy switch footer (532, 347 to 612, 395). */
const EMPIRE_BUTTON = Object.freeze({ x: 545, y: 35, width: 75, height: 35 });
const SWITCH_BUTTON = Object.freeze({ x: 532, y: 347, width: 80, height: 48 });
/** Strength divisor of the morale sprite offset (native strength + 10 over 20). */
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
/** Column of the busy text of a company on a request (native PX + 500). */
const BUSY_LEFT = 500;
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
/** Entry of the group 138 caption of the summary line (drawn in the normal font). */
const ALTERNATE_EMPTY_ENTRY = 36;
/** Amount entries of the soldier and legion counts (group 8: singular entry, plural is the next entry). */
const AMOUNT_TEXTS = 8;
const AmountEntry = Object.freeze({ Soldiers: 46, Legions: 48 });
/** Threat line entries (ThreatEntry): kingdom soldiers, enemies in the city, a running invasion, none. */
export const ThreatEntry = Object.freeze({ KingdomSoldiers: 11, Enemies: 10, Invasion: 9, None: 8 });
/** Battle line entries (DrawBattleLine). */
const BattleEntry = Object.freeze({
  SiegeLand: 15, SiegeSea: 28, FightLand: 14, FightSea: 27, RequestLand: 13, RequestSea: 26, None: 12,
});
/** Highest route index a sea request may name plus one (RequestGoesBySea). */
const ROUTE_LIMIT = 50;
/** Font names: the normal text font and the alternate font (FontAlternate; its name is unconfirmed). */
const NORMAL_FONT = "Black";
const HEADING_FONT = "White";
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
/** Summary lines: bullet column, text column; the bullets sit one pixel below their text. */
const BULLET_LEFT = 50;
const LINE_LEFT = 70;
const SOLDIER_LINE_TOP = 348;
const THREAT_TOP = 368;
const THREAT_EMPTY_TOP = 358;
const BATTLE_TOP = 388;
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
 * Threat line entry of the military and navy pages (ThreatEntry): kingdom soldiers in the city, enemies in the city, a
 * running invasion, otherwise none.
 * @param {object} state city state with city and scenario events
 * @returns {number} the text entry in group 51
 */
export function threatEntry(state) {
  const city = state.city ?? {};
  if ((city.kingdomSoldiersPresent ?? 0) !== 0) return ThreatEntry.KingdomSoldiers;
  if ((city.enemiesInCity ?? 0) !== 0) return ThreatEntry.Enemies;
  return invasionRunning(state) ? ThreatEntry.Invasion : ThreatEntry.None;
}

/**
 * Battle line entry (ScanBattles and DrawBattleLine): over every active troop request, state received is a battle and
 * the return states a siege, by land or by sea; otherwise a pending request of either kind, or none.
 * @param {object} state city state with scenario events and event hooks
 * @returns {number} the text entry in group 51
 */
export function battleEntry(state) {
  const seen = { fightLand: false, fightSea: false, siegeLand: false, siegeSea: false };
  for (const event of state.scenarioEvents ?? []) {
    if (event.type !== EventType.request || event.isActive === 0 || event.itemRuntimeValue !== RequestItem.troops) continue;
    const route = event.routeRuntimeValue;
    const bySea = route >= 0 && route < ROUTE_LIMIT && state.eventHooks?.isSeaRoute?.(state, route) === true;
    if (event.state === RequestState.received) seen[bySea ? "fightSea" : "fightLand"] = true;
    if (event.state === RequestState.troopsReturn || event.state === RequestState.troopsReturnTooLate) {
      seen[bySea ? "siegeSea" : "siegeLand"] = true;
    }
  }
  const { landCount, seaCount } = militaryRequestScan(state);
  if (seen.siegeLand) return BattleEntry.SiegeLand;
  if (seen.siegeSea) return BattleEntry.SiegeSea;
  if (seen.fightLand) return BattleEntry.FightLand;
  if (seen.fightSea) return BattleEntry.FightSea;
  if (landCount > 0) return BattleEntry.RequestLand;
  return seaCount > 0 ? BattleEntry.RequestSea : BattleEntry.None;
}

/**
 * Bullet and text of a summary line: the bullet one pixel below the text.
 * @param {object} context render context
 * @param {number} y text y
 * @param {Promise<object>|object|Array} line text node or nodes
 * @returns {Array} the nodes
 */
export function summaryLine(context, y, line) {
  return [sprite(context, ImageTag.Bullet, 0, BULLET_LEFT, y + 1), line].flat();
}

/**
 * Battle line of the military and navy pages (DrawBattleLine at y 388).
 * @param {object} context render context
 * @param {object} state city state
 * @returns {Array} the nodes
 */
export function battleLine(context, state) {
  return summaryLine(context, BATTLE_TOP, text(LINE_LEFT, BATTLE_TOP, gameText(context, TEXTS, battleEntry(state)), NORMAL_FONT));
}

/**
 * Threat line (ThreatEntry): at y 368 under the count line, at y 358 when the page lists nothing.
 * @param {object} context render context
 * @param {object} state city state
 * @param {boolean} listed whether the page lists companies or ships
 * @returns {Array} the nodes
 */
export function threatLine(context, state, listed) {
  const y = listed ? THREAT_TOP : THREAT_EMPTY_TOP;
  return summaryLine(context, y, text(LINE_LEFT, y, gameText(context, TEXTS, threatEntry(state)), NORMAL_FONT));
}

/**
 * One command button of a company or warship row: the 30-pixel border one below the row top, the button sprite 3
 * pixels inside it and the click area over the border (focus border while hovered; a service button without a request
 * of its kind is never lit, as in the foreground draw).
 * @param {object} context render context
 * @param {number} offset image offset in the command button group
 * @param {number} x border left in window pixels
 * @param {number} top row top in window pixels
 * @param {Function} onclick click handler
 * @param {boolean} [lights] whether the border lights while hovered
 * @returns {Promise<Array>} the nodes
 */
export async function commandButton(context, offset, x, top, onclick, lights = true) {
  const frame = border(x, top + 1, BUTTON_SIZE, BUTTON_SIZE);
  return [
    frame,
    await sprite(context, ImageTag.Buttons, offset, x + BUTTON_INSET, top + 1 + BUTTON_INSET),
    hitArea(x, top + 1, BUTTON_SIZE, BUTTON_SIZE, onclick, lights ? frame : null),
  ];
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
    text(NAME_LEFT, top + 1, gameText(context, COMPANY_TEXT, company.legionId), HEADING_FONT),
    ...await penLine(context, NAME_LEFT, top + 18, [{ number: company.memberCount ?? 0, suffix: " " }, { text: typeText }], ALTERNATE_FONT),
    centred(MORALE_LEFT, top + 9, MORALE_WIDTH, [gameText(context, COMPANY_TEXT, MORALE_ENTRY + Math.trunc((company.morale ?? 0) / MORALE_DIVISOR))], ALTERNATE_FONT),
  ];
  if (company.requestEventId >= 0) {
    nodes.push(text(BUSY_LEFT, top + 4, gameText(context, TEXTS, Entry.Busy), ALTERNATE_FONT));
  } else {
    const requests = militaryRequestScan(state);
    const ofKind = onShip ? requests.seaCount > 0 : requests.landCount > 0;
    nodes.push(...await commandButton(context, ButtonOffset.GoTo, GOTO_LEFT, top, () => actions.goTo?.(company)));
    nodes.push(...await commandButton(context, atFort ? ButtonOffset.AtFort : ButtonOffset.Return, RETURN_LEFT, top,
      () => actions.returnToFort?.(company)));
    const record = state.formations?.[company.id] ?? company;
    const offset = serviceButtonState(record, "empireService", ofKind);
    nodes.push(...await commandButton(context, offset, SERVICE_LEFT, top, () => actions.toggleService?.(company), ofKind));
  }
  nodes.push(border(STRENGTH_LEFT, top + 1, BUTTON_SIZE, BUTTON_SIZE));
  nodes.push(await sprite(context, ImageTag.Morale, Math.trunc(((company.strength ?? 0) + STRENGTH_OFFSET_BIAS) / STRENGTH_OFFSET_DIVISOR),
    STRENGTH_LEFT + BUTTON_INSET, top + 1 + BUTTON_INSET));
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
 * Footer buttons of the military and navy pages (MilitaryAdvisorDrawForeground and NavyAdvisorDrawForeground): the page
 * switch over the footer picture (rectangle 532, 347 to 612, 395, its border always drawn) and the recall or empire
 * button (rectangle 545, 35 to 620, 70) with its two-line label; its border is drawn only while a unit serves the
 * kingdom, when the recall texts show.
 * @param {object} context render context
 * @param {boolean} recall whether a unit not on a request serves the kingdom
 * @param {Function} onSwitch page switch handler
 * @param {Function} onDispatch recall or empire handler
 * @returns {Array} the nodes
 */
export function footerButtons(context, recall, onSwitch, onDispatch) {
  const t = (entry) => gameText(context, TEXTS, entry);
  const switchFrame = border(SWITCH_BUTTON.x, SWITCH_BUTTON.y, SWITCH_BUTTON.width, SWITCH_BUTTON.height);
  const recallFrame = recall ? border(EMPIRE_BUTTON.x, EMPIRE_BUTTON.y, EMPIRE_BUTTON.width, EMPIRE_BUTTON.height) : null;
  const labels = recall
    ? [text(550, 40, t(Entry.Recall), NORMAL_FONT), text(550, 54, t(Entry.RecallSecond), NORMAL_FONT)]
    : [text(550, 43, t(Entry.Empire), NORMAL_FONT), text(550, 58, t(Entry.EmpireSecond), NORMAL_FONT)];
  return [
    switchFrame,
    hitArea(SWITCH_BUTTON.x, SWITCH_BUTTON.y, SWITCH_BUTTON.width, SWITCH_BUTTON.height, onSwitch, switchFrame),
    ...(recallFrame ? [recallFrame] : []),
    ...labels,
    hitArea(EMPIRE_BUTTON.x, EMPIRE_BUTTON.y, EMPIRE_BUTTON.width, EMPIRE_BUTTON.height, onDispatch, recallFrame),
  ];
}

/**
 * Draws the military page. `data.state.city` is the player record and `data.formations` the active formations (an
 * empty list shows the empty message).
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
    text(250, SUMMARY_LOWER_TOP, gameText(context, ALTERNATE_TEXTS, ALTERNATE_EMPTY_ENTRY), NORMAL_FONT),
  ];
  const state = data.state ?? {};
  const listed = hasFormations(formations);
  if (listed) {
    const amount = (entry, value) => ({ amount: { value, word: (plural) => gameText(context, AMOUNT_TEXTS, entry + (plural ? 1 : 0)) } });
    nodes.push(...summaryLine(context, SOLDIER_LINE_TOP, await penLine(context, LINE_LEFT, SOLDIER_LINE_TOP, [
      amount(AmountEntry.Soldiers, militaryCount(city, PlayerCount.Soldiers)),
      { text: runText(context, TEXTS, Entry.Soldiers) },
      amount(AmountEntry.Legions, militaryCount(city, PlayerCount.Legions)),
    ], NORMAL_FONT)));
  }
  nodes.push(...threatLine(context, state, listed), ...battleLine(context, state));
  nodes.push(innerPanel(LIST_LEFT, LIST_TOP, LIST_WIDTH, LIST_HEIGHT));
  if (listed) {
    const rows = formations.slice(0, ROW_MAX);
    for (const [row, company] of rows.entries()) nodes.push(...(await companyRow(context, company, row, actions, state)));
  } else {
    nodes.push(multiline(EMPTY_LEFT, EMPTY_TOP, EMPTY_WIDTH, t(Entry.FormationsEmpty), ALTERNATE_FONT));
  }
  nodes.push(sprite(context, ImageTag.Footer, FOOTER + 1, FOOTER_LEFT, FOOTER_TOP));
  // The foreground runs after the rows, whose draw may clear a service flag (DrawFormationRow).
  const recall = legionRecallShown(formations.map((company) => state.formations?.[company.id] ?? company));
  nodes.push(...footerButtons(context, recall, () => actions.showNavy?.(), () => actions.dispatch?.()));
  return nodes;
}
