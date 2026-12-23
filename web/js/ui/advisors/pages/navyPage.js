/**
 * Navy advisor page (NavyAdvisorDraw and NavyAdvisorDrawForeground in game/ui/MilitaryAdvisor.c): the warship count with
 * the transports, the threat line, one row per warship with its go-to, return-to-dock and kingdom service buttons, and
 * the footer buttons that switch to the military page and dispatch the kingdom's requests.
 */
import { panel, innerPanel, sprite, text, centred, multiline, gameText, runText, penLine } from "../advisorPage.js";
import { commandButton, footerButtons, summaryLine, threatLine, battleLine } from "./militaryPage.js";
import { crewEntry, hullEntry } from "../../buildingInfo/walkerInfo.js";
import { militaryRequestScan } from "../../../sim/warshipOrders.js";
import {
  activeWarships, activeTransports, navyRecallShown, serviceButtonState, shipIsDockedBeside,
} from "../../../sim/military/kingdomService.js";

/** Text group of the page, the crew and hull texts (group 184) and the amount words (group 8). */
const TEXTS = 51;
const TYPE_TEXTS = 184;
const AMOUNT_TEXTS = 8;
/** Image tags: the advisor portraits, the bullets, the warship sprites, the button group and the footer. */
const ImageTag = Object.freeze({ Portraits: 397, Bullet: 427, Ships: 348, Buttons: 400, Footer: 273 });
/** Offsets in the command button group: go to, return to dock (not docked), return to dock (docked). */
const ButtonOffset = Object.freeze({ GoTo: 0, Return: 1, Docked: 2 });
/** Portrait offset in the portrait group (native portrait + 1) and footer offset (native footer + 0). */
const PORTRAIT = 1;
const FOOTER = 0;
/** Text entries of the page (TEXTS group): the title, the summary lines, the ship label, the busy and recall texts and the transports label. */
const Entry = Object.freeze({
  Title: 19, Battles: 1, BattlesLand: 20, BattlesSea: 3, BattlesSeaOther: 21, Lost: 22, Ready: 23, Hostile: 24,
  Empty: 25, Ship: 20, Busy: 29, Recall: 30, RecallSecond: 31, Empire: 5, EmpireSecond: 6, Transports: 32,
});
/** Amount entries of the warship and transport counts (group 8: singular entry, plural is the next entry). */
const AmountEntry = Object.freeze({ Warships: 50, Transports: 58 });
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
const LINE_LEFT = 70;
const SHIP_LINE_TOP = 348;
const FOOTER_LEFT = 532;
const FOOTER_TOP = 347;
const ROW_TOP = 82;
const ROW_STEP = 44;
const SHIP_LEFT = 48;
const NAME_LEFT = 100;
const CREW_LEFT = 140;
const HULL_LEFT = 273;
const ROW_TEXT_WIDTH = 150;
/** Border columns of the go-to, return-to-dock and kingdom service buttons (native GenericButton bounds). */
const GOTO_LEFT = 440;
const RETURN_LEFT = 500;
const SERVICE_LEFT = 560;
const BUSY_LEFT = 500;

/**
 * Amount run of a counted word (native InfoTextDrawAmount): the number and the group 8 word, plural unless the value is
 * 1 or -1.
 * @param {object} context render context
 * @param {number} entry singular amount entry
 * @param {number} value the count
 * @returns {object} the penLine run
 */
function amountRun(context, entry, value) {
  return { amount: { value, word: (plural) => gameText(context, AMOUNT_TEXTS, entry + (plural ? 1 : 0)) } };
}

/**
 * Nodes of one warship row: the sprite, the name, the crew and hull texts, and the go-to, return-to-dock and kingdom
 * service buttons. A warship on a request shows its busy text instead of the buttons (native DrawShipRow).
 * @param {object} context render context
 * @param {object} state city state with buildings and grids
 * @param {object} ship warship record
 * @param {number} row row index
 * @param {{goTo?: Function, returnToDock?: Function, toggleService?: Function}} actions page callbacks
 * @param {boolean} anySea whether the requests include a sea request
 * @returns {Promise<Array>} nodes of the row
 */
async function shipRow(context, state, ship, row, actions, anySea) {
  const top = ROW_TOP + row * ROW_STEP;
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    await sprite(context, ImageTag.Ships, 0, SHIP_LEFT, top),
    text(NAME_LEFT, top + 1, t(Entry.Ship), HEADING_FONT),
    centred(CREW_LEFT, top + 9, ROW_TEXT_WIDTH, gameText(context, TYPE_TEXTS, crewEntry(ship.movementPhase)), ALTERNATE_FONT),
    centred(HULL_LEFT, top + 9, ROW_TEXT_WIDTH, gameText(context, TYPE_TEXTS, hullEntry(ship.hitPoints, ship.maximumHitPoints)), ALTERNATE_FONT),
  ];
  if (ship.requestEventId >= 0) {
    nodes.push(text(BUSY_LEFT, top + 4, t(Entry.Busy), ALTERNATE_FONT));
    return nodes;
  }
  const docked = shipIsDockedBeside(state, ship);
  nodes.push(...await commandButton(context, ButtonOffset.GoTo, GOTO_LEFT, top, () => actions.goTo?.(ship)));
  nodes.push(...await commandButton(context, docked ? ButtonOffset.Docked : ButtonOffset.Return, RETURN_LEFT, top,
    () => actions.returnToDock?.(ship)));
  const offset = serviceButtonState(ship, "kingdomService", anySea);
  nodes.push(...await commandButton(context, offset, SERVICE_LEFT, top, () => actions.toggleService?.(ship), anySea));
  return nodes;
}

/**
 * Draws the navy page. `data.state` is the city state and `data.navyActions` the callbacks of the buttons.
 * @param {object} context render context with the texts and image lookups
 * @param {{state: object, navyActions?: object}} data advisor data
 * @returns {Promise<Array>} nodes placed in the advisor area
 */
export async function navyPage(context, data) {
  const state = data.state ?? {};
  const actions = data.navyActions ?? {};
  const ships = activeWarships(state);
  const transports = activeTransports(state).length;
  const anySea = militaryRequestScan(state).seaCount > 0;
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(0, 0, PANEL_WIDTH, PANEL_HEIGHT),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(TITLE_LEFT, 12, t(Entry.Title), "Title"),
    text(423, SUMMARY_TOP, t(Entry.Battles)),
    text(423, SUMMARY_LOWER_TOP, t(Entry.BattlesLand)),
    text(480, SUMMARY_TOP, t(Entry.BattlesSea)),
    text(480, SUMMARY_LOWER_TOP, t(Entry.BattlesSeaOther)),
    text(315, SUMMARY_TOP, t(Entry.Lost)),
    text(300, SUMMARY_LOWER_TOP, t(Entry.Ready)),
    text(170, SUMMARY_LOWER_TOP, t(Entry.Hostile)),
  ];
  const listed = ships.length > 0;
  if (listed) {
    const runs = [amountRun(context, AmountEntry.Warships, ships.length)];
    if (transports !== 0) runs.push({ text: runText(context, TEXTS, Entry.Transports) }, amountRun(context, AmountEntry.Transports, transports));
    nodes.push(...summaryLine(context, SHIP_LINE_TOP, await penLine(context, LINE_LEFT, SHIP_LINE_TOP, runs, NORMAL_FONT)));
  }
  nodes.push(...threatLine(context, state, listed), ...battleLine(context, state));
  nodes.push(innerPanel(LIST_LEFT, LIST_TOP, LIST_WIDTH, LIST_HEIGHT));
  if (listed) {
    for (const [row, ship] of ships.entries()) nodes.push(...(await shipRow(context, state, ship, row, actions, anySea)));
  } else {
    nodes.push(multiline(EMPTY_LEFT, EMPTY_TOP, EMPTY_WIDTH, t(Entry.Empty), ALTERNATE_FONT));
  }
  nodes.push(sprite(context, ImageTag.Footer, FOOTER, FOOTER_LEFT, FOOTER_TOP));
  // The foreground runs after the rows, whose draw may clear a service flag (DrawShipRow).
  nodes.push(...footerButtons(context, navyRecallShown(ships), () => actions.showMilitary?.(), () => actions.dispatch?.()));
  return nodes;
}
