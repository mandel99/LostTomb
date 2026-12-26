/**
 * Fort and legion windows (native UnitPanelDrawLegion and UnitPanelDrawLegionForeground, game/ui/UnitPanelLive.c): the legion's
 * badge, soldier type, morale and experience pictures, the member count, damage, experience and morale lines, the five order
 * buttons (tight line, loose line or column, charge, mop-up, and the return to the fort, LegionReturnButtonNative) with the
 * selected order's title and description, and the button that turns the company's line at the bottom (LegionOrderToggle).
 * A company without members shows the recruitment hint. A click on the fort itself shows only the fort description.
 * The close button gives the current order again (UnitLegionExit). A right click leaves the window for the map targeting of
 * the company (BuildingInfoLive.c RightClick), run by context.legionCommand of the city screen.
 */
import { legionOrderButton, legionOrderToggle, legionReturnButton, repeatLegionOrder } from "../../../sim/military/legionOrders.js";
import { legionPanelKey, windowOfLegionOrder } from "../../../sim/military/unitCommandOrders.js";
import { LegionCommandMode } from "../../../sim/military/legionTarget.js";
import { FormationLayout } from "../../../sim/military/formationIds.js";
import { isPlayerCompany } from "../../../sim/military/formations.js";
import { SOLDIER_TYPES } from "../../../sim/military/soldiers.js";
import { recruiterCounts } from "../../../sim/warehousemanDeliveries.js";
import { BLOCK, WIDTH_BLOCKS, frameTitle, multiline, centred, gameText, sprite, text } from "../buildingInfoPage.js";
import { border, hitArea, penLine, runText } from "../../advisors/advisorPage.js";
import { ORDER_BUTTON_COUNT, orderPanelNodes } from "../orderPanel.js";
import { place } from "../../dom.js";

/** Text group of the company names and texts (native text 138) and the entries of its lines. */
const COMPANY_TEXT = 138;
const Entry = Object.freeze({
  count: 23, damage: 24, experience: 25, morale: 36, colon: 73, cursed: 59, turnLine: 77,
  damageLevels: [26, 27, 28, 29, 30, 31, 32], moraleBase: 37, experienceBase: 60, noMembers: 10, noMembersNoRecruiter: 11,
});
const TypeTitle = Object.freeze({ charioteer: 76, infantry: 74, archer: 75 });
/** Image groups (native tags): legion badges, type pictures, morale bars, experience bars, experience icons and order buttons. */
const ImageGroup = Object.freeze({ badge: 396, type: 395, morale: 323, experienceBar: 493, experienceIcon: 271, infantry: 34, archer: 35, charioteer: 36 });
/** Offsets in the type picture group: charioteer 0, archer 9, infantry 18; plus 8 when all members are in place. */
const TypeOffset = Object.freeze({ charioteer: 0, archer: 9, infantry: 18, inPlace: 8 });
/** Fort group text (native 89): the cursed fort hint entry. */
const FORT_GROUP = 89;
const FORT_ENTRY = 2;
const FORT_CURSED_ENTRY = 1;
/** Help id of the legion window (native 87) and of the fort description (37). */
const FORT_HELP = 87;
const DESCRIPTION_HELP = 37;
/** Description bottom of a fort without a company (Described and Fort: y + 158). */
const DESCRIPTION_BOTTOM = 158;
/** Geometry in window pixels (native Px and Py). */
const COLUMN_LEFT = 16;
const COLUMN_WIDTH = 40;
const BADGE_TOP = 16;
const TYPE_TITLE_TOP = 30;
const LABEL_LEFT = 100;
const VALUE_LEFT = 300;
const COUNT_LEFT = 294;
const ICON_LEFT = 275;
/** Button that sends the company to its fort. */
const RETURN_BUTTON = 4;
const RETURN_WIDTH = 320;
const RETURN_HEIGHT = 30;
const RETURN_BORDER_BOTTOM = 40;
const RETURN_BLOCKS_OFFSET = 20;
/** Experience value steps: icon and text index come from (strength + 10) / 20, the bar from (strength + 3) / 5. */
const EXPERIENCE_ROUND = 10;
const EXPERIENCE_DIVISOR = 20;
const BAR_ROUND = 3;
const BAR_DIVISOR = 5;
const BAR_BASE = 20;
const MORALE_DIVISOR = 5;
/** Damage percentage limits of the damage text levels (native thresholds 1, 21, 41, 56, 71 and 91). */
const DAMAGE_LIMITS = Object.freeze([1, 21, 41, 56, 71, 91]);

/**
 * Company record of a fort: the formation the fort houses, when it is a player's company.
 * @param {object} state city state with formations
 * @param {number} formationId formation index stored on the fort
 * @returns {object | null} the company record, or null for a fort without one
 */
export function fortCompany(state, formationId) {
  if (!(formationId > 0)) return null;
  const formation = state?.formations?.[formationId];
  return formation && isPlayerCompany(formation) ? { ...formation, id: formationId } : null;
}

/**
 * Damage text entry of a company (native thresholds on the damage percentage).
 * @param {{damageTotal: number, hitPointsTotal: number}} company company record
 * @returns {number} entry in the company text group
 */
function damageEntry(company) {
  const percent = company.hitPointsTotal === 0 ? 0 : Math.trunc((company.damageTotal * 100) / company.hitPointsTotal);
  let level = 0;
  while (level < DAMAGE_LIMITS.length && percent >= DAMAGE_LIMITS[level]) level += 1;
  return Entry.damageLevels[level];
}

/**
 * Picture of the soldier type of a company (native type base plus the type offset, and the in-place offset).
 * @param {object} company company record
 * @returns {{title: number, offset: number}} title entry and image offset in the type group
 */
function typeOf(company) {
  let title = TypeTitle.archer;
  let offset = TypeOffset.archer;
  if (company.walkerType === SOLDIER_TYPES.charioteer) {
    title = TypeTitle.charioteer;
    offset = TypeOffset.charioteer;
  } else if (company.walkerType === SOLDIER_TYPES.infantry) {
    title = TypeTitle.infantry;
    offset = TypeOffset.infantry;
  }
  return { title, offset: offset + (company.allMembersInPlace !== 0 ? TypeOffset.inPlace : 0) };
}

/**
 * Places a picture of the left column: its left edge is centred in the forty pixel column (native LegionColumnImage).
 * @param {object} context game context
 * @param {number} tag image tag
 * @param {number} offset image offset in the tag
 * @param {number} y top in window pixels
 * @returns {Promise<{node: object, height: number}>} the node and the picture height
 */
async function columnPicture(context, tag, offset, y) {
  const node = await sprite(context, tag, offset, COLUMN_LEFT, y);
  await node.decode?.().catch(() => {});
  const width = node.naturalWidth || 0;
  place(node, COLUMN_LEFT + Math.trunc((COLUMN_WIDTH - width) / 2), y);
  return { node, height: node.naturalHeight || 0 };
}

/**
 * Entry of the selected order's title and help text (native foreground selection from the focus or the layout).
 * @param {object} company company record
 * @param {number} focus the focused button, 1 to 5, or 0
 * @returns {{title: number, help: number}} the title and description entries
 */
function orderTexts(company, focus) {
  if (focus === 1) return { title: 12, help: 13 };
  if (focus === 2) return company.walkerType === SOLDIER_TYPES.charioteer ? { title: 20, help: 21 } : { title: 14, help: 15 };
  if (focus === 3) return { title: 16, help: 17 };
  if (focus === 4) return { title: 18, help: 19 };
  if (focus === 5) return { title: 58, help: 22 };
  const layout = company.layout;
  if (layout === FormationLayout.TightLine || layout === FormationLayout.TightLineTurned) return { title: 12, help: 13 };
  if (layout === FormationLayout.LooseLine || layout === FormationLayout.LooseLineTurned) return { title: 14, help: 15 };
  if (layout === FormationLayout.Column) return { title: 20, help: 21 };
  if (layout === FormationLayout.Charge) return { title: 16, help: 17 };
  if (layout === FormationLayout.MopUp) return { title: 18, help: 19 };
  return { title: 58, help: 22 };
}

/**
 * Whether order button `index` is drawn selected for the company's layout (native foreground test without a focus).
 * @param {object} company company record
 * @param {number} index button index 0 to 4
 * @returns {boolean} true when the button shows the current order
 */
function orderSelected(company, index) {
  const layout = company.layout;
  return ((layout === FormationLayout.TightLine || layout === FormationLayout.TightLineTurned) && index === 0)
    || ((layout === FormationLayout.LooseLine || layout === FormationLayout.LooseLineTurned) && index === 1)
    || (layout === 0 && index === 1 && company.moveOrderActive === 0)
    || (layout === FormationLayout.Charge && index === 2)
    || (layout === FormationLayout.MopUp && index === 3);
}

/**
 * Image offset and mirroring of order button `index` (native UnitPanelDrawLegion): the chariot column button, the at-fort
 * return picture, and the plain index; a toggled layout or a map turned across an axis reflects the picture.
 * @param {object} company company record
 * @param {number} index button index 0 to 4
 * @param {number} orientation city orientation (Orientation value; top and bottom turn the layout axis)
 * @returns {{offset: number, mirrored: boolean}} the picture
 */
function buttonPicture(company, index, orientation) {
  const chariot = company.walkerType === SOLDIER_TYPES.charioteer;
  if (chariot && index === 1) return { offset: company.moveOrderActive === 0 ? 1 : 6, mirrored: false };
  if (index === 4 && company.isAtFort !== 0) return { offset: 5, mirrored: false };
  const axis = orientation === 0 || orientation === 4;
  const alternate = index < 4 && company.layoutToggled !== 0;
  return { offset: index, mirrored: alternate !== axis };
}

/**
 * Shows the window an order of the legion leaves (the city or a command window), or draws the panel again.
 * @param {object} context game context with legionCommand(formationId, mode) of the city screen
 * @param {object} view window view (close, redraw)
 * @param {ReturnType<typeof windowOfLegionOrder>} next window of the order, null to keep the panel
 * @returns {void}
 */
function showLegionWindow(context, view, next) {
  if (!next) return void view.redraw?.();
  view.close?.();
  if (next.legion) context.legionCommand?.(next.legion.formationId, next.legion.mode);
}

/**
 * Draws the legion window of a fort (UnitPanelDrawLegion and its foreground).
 * @param {object} context game context
 * @param {object} view window view with state, heightBlocks and redraw
 * @param {object} company company record (a copy of the formation)
 * @returns {Promise<object[]>} nodes
 */
async function companyNodes(context, view, company) {
  view.helpId = FORT_HELP;
  const state = view.state;
  const nodes = [];
  const badge = await columnPicture(context, ImageGroup.badge, company.legionId, BADGE_TOP);
  nodes.push(badge.node);
  const type = typeOf(company);
  const typePicture = await columnPicture(context, ImageGroup.type, type.offset, BADGE_TOP + badge.height);
  nodes.push(typePicture.node);
  nodes.push(centred(0, TYPE_TITLE_TOP, WIDTH_BLOCKS * BLOCK, [gameText(context, COMPANY_TEXT, type.title)], "Title"));
  const barTop = typePicture.height + BADGE_TOP + badge.height;
  nodes.push((await columnPicture(context, ImageGroup.morale, BAR_BASE - Math.trunc(company.morale / MORALE_DIVISOR), barTop)).node);
  nodes.push((await columnPicture(context, ImageGroup.experienceBar, BAR_BASE - Math.trunc((company.strength + BAR_ROUND) / BAR_DIVISOR), barTop)).node);
  const experience = Math.trunc((company.strength + EXPERIENCE_ROUND) / EXPERIENCE_DIVISOR);
  nodes.push(text(LABEL_LEFT, 60, gameText(context, COMPANY_TEXT, Entry.count)));
  nodes.push(...await penLine(context, COUNT_LEFT, 60, [{ number: company.memberCount }], "Black"));
  nodes.push(text(LABEL_LEFT, 80, gameText(context, COMPANY_TEXT, Entry.damage)));
  nodes.push(text(VALUE_LEFT, 80, gameText(context, COMPANY_TEXT, damageEntry(company))));
  nodes.push(...await penLine(context, LABEL_LEFT, 100, [
    { text: runText(context, COMPANY_TEXT, Entry.colon) }, { text: runText(context, COMPANY_TEXT, Entry.experience) },
  ], "Black"));
  nodes.push(await sprite(context, ImageGroup.experienceIcon, experience, ICON_LEFT, 100));
  nodes.push(text(VALUE_LEFT, 100, gameText(context, COMPANY_TEXT, experience + Entry.experienceBase)));
  if (company.cursedBySeth === 0) {
    nodes.push(...await penLine(context, LABEL_LEFT, 120, [
      { text: runText(context, COMPANY_TEXT, Entry.colon) }, { text: runText(context, COMPANY_TEXT, Entry.morale) },
    ], "Black"));
    nodes.push(text(VALUE_LEFT, 120, gameText(context, COMPANY_TEXT, Math.trunc(company.morale / MORALE_DIVISOR) + Entry.moraleBase)));
  } else {
    nodes.push(text(LABEL_LEFT, 120, gameText(context, COMPANY_TEXT, Entry.cursed)));
  }
  if (company.memberCount === 0) {
    const cursed = company.cursedBySeth !== 0;
    const entry = cursed ? FORT_CURSED_ENTRY : (recruiterCounts(state).active === 0 ? Entry.noMembersNoRecruiter : Entry.noMembers);
    nodes.push(multiline(32, 172, (WIDTH_BLOCKS - 4) * BLOCK, [gameText(context, cursed ? FORT_GROUP : COMPANY_TEXT, entry)]));
    return nodes;
  }
  const base = company.walkerType === SOLDIER_TYPES.charioteer ? ImageGroup.charioteer
    : company.walkerType === SOLDIER_TYPES.archer ? ImageGroup.archer : ImageGroup.infantry;
  const indices = Array.from({ length: ORDER_BUTTON_COUNT }, (_, index) => index);
  nodes.push(...await orderPanelNodes(context, {
    imageGroup: base, pictures: indices.map((index) => buttonPicture(company, index, state.cityOrientation ?? 0)),
    textGroup: COMPANY_TEXT,
    selected: (focus) => indices.map((index) => (focus === 0 ? orderSelected(company, index) : index === focus - 1)),
    texts: (focus) => orderTexts(company, focus),
    press: (index) => {
      if (index === RETURN_BUTTON) {
        if (legionReturnButton(state, company.id)) view.close?.();
        return;
      }
      view.lastOrder = index;
      const code = legionOrderButton(state, company.id, index);
      if (code !== null) showLegionWindow(context, view, windowOfLegionOrder(code, company.id));
    },
  }));
  const returnLeft = Math.trunc(((WIDTH_BLOCKS - RETURN_BLOCKS_OFFSET) * BLOCK) / 2);
  const returnFrame = border(returnLeft, view.heightBlocks * BLOCK - RETURN_BORDER_BOTTOM, RETURN_WIDTH, RETURN_HEIGHT, false);
  nodes.push(returnFrame);
  const turnLine = hitArea(returnLeft, view.heightBlocks * BLOCK - RETURN_BORDER_BOTTOM, RETURN_WIDTH, RETURN_HEIGHT,
    () => { if (legionOrderToggle(state, company.id)) view.redraw?.(); }, returnFrame);
  turnLine.setAttribute("aria-label", gameText(context, COMPANY_TEXT, Entry.turnLine));
  nodes.push(centred(returnLeft, (view.heightBlocks - 2) * BLOCK, RETURN_WIDTH, [gameText(context, COMPANY_TEXT, Entry.turnLine)]), turnLine);
  return nodes;
}

/**
 * Right click on the legion window (BuildingInfoLive.c RightClick): a company with members goes on to the map targeting;
 * charioteers in column get the fort variant, the others are first given the order of their layout again, and a company
 * that mops up only leaves the window.
 * @param {object} context game context with legionCommand(formationId, mode) of the city screen
 * @param {object} view window view (state, lastOrder)
 * @param {number} formationId legion record index
 */
function leaveForCommand(context, view, formationId) {
  const formation = view.state.formations[formationId];
  if (!formation?.memberCount) return;
  if (formation.walkerType === SOLDIER_TYPES.charioteer && formation.layout === FormationLayout.Column) {
    context.legionCommand?.(formationId, LegionCommandMode.fort);
  } else if (formation.layout !== FormationLayout.MopUp) {
    repeatLegionOrder(view.state, formationId, view.lastOrder ?? null);
    context.legionCommand?.(formationId, LegionCommandMode.target);
  }
}

/**
 * Legion page: the window of the company whose soldier or standard stands on or beside the clicked tile
 * (BuildingInfoModeLegion). Walkers without a player's company show the fort description.
 * @param {object} context game context
 * @param {object} view window view (building with formationId, state, heightBlocks, helpId, redraw)
 * @returns {Promise<object[]>} nodes
 */
export async function legionPage(context, view) {
  const company = fortCompany(view.state, view.building?.formationId);
  if (company) {
    const legion = { ...company, cursedBySeth: company.cursedBySeth ?? 0 };
    view.onCloseButton = () => repeatLegionOrder(view.state, company.id, view.lastOrder ?? null);
    view.onRightClick = () => leaveForCommand(context, view, company.id);
    view.onKey = (key) => {
      const { changed, next } = legionPanelKey(view.state, company.id, key);
      if (changed) showLegionWindow(context, view, next);
    };
    return [...frameTitle(context, view.heightBlocks, COMPANY_TEXT, company.legionId), ...(await companyNodes(context, view, legion))];
  }
  return fortPage(context, view);
}

/**
 * Fort page of a click on the fort itself (InfoMonumentsDrawFort): the title and the fort description, or the curse text
 * while Seth holds the company.
 * @param {object} context game context
 * @param {object} view window view (building with formationId, state, heightBlocks, helpId)
 * @returns {Promise<object[]>} nodes
 */
export async function fortPage(context, view) {
  view.helpId = DESCRIPTION_HELP;
  const cursed = (view.state?.formations?.[view.building?.formationId]?.cursedBySeth ?? 0) !== 0;
  const nodes = frameTitle(context, view.heightBlocks, FORT_GROUP, 0);
  nodes.push(multiline(32, view.heightBlocks * BLOCK - DESCRIPTION_BOTTOM, (WIDTH_BLOCKS - 4) * BLOCK,
    [gameText(context, FORT_GROUP, cursed ? FORT_CURSED_ENTRY : FORT_ENTRY)]));
  return nodes;
}
