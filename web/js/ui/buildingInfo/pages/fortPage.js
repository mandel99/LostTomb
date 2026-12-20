/**
 * Fort company info (the legion window of BuildingInfoLive for a fort): the company's standard and name, its soldier
 * count and type, its morale, and the go-to and return-to-fort commands of the legion (native
 * MilitaryOverseerGoToCompany and MilitaryOverseerReturnCompanyToFort). A fort without a company keeps its description.
 * The health line, the formation layout buttons, attack-near and to-standard are not ported here.
 */
import { legionReturnToFort } from "../../../sim/legionRoute.js";
import { isPlayerCompany } from "../../../sim/military/formations.js";
import { SOLDIER_TYPES } from "../../../sim/military/soldiers.js";
import { BLOCK, WIDTH_BLOCKS, frameTitle, multiline, gameText, sprite, text, centred } from "../buildingInfoPage.js";
import { imageButton } from "../../uiTextures.js";
import { place } from "../../dom.js";

/** Text group of the company names and texts (native text 138) and the entries of its soldier types and morale. */
const COMPANY_TEXT = 138;
const TypeEntry = Object.freeze({ [SOLDIER_TYPES.charioteer]: 33, [SOLDIER_TYPES.infantry]: 34, [SOLDIER_TYPES.archer]: 35 });
/** Entry of the morale text: MORALE_ENTRY plus morale / 5 (native morale / 5 plus 37). */
const MORALE_ENTRY = 37;
const MORALE_DIVISOR = 5;
/** Image groups: the legion standards and the legion command buttons (native ImageGroupLegionStandard, ...Buttons). */
const STANDARD_GROUP = 396;
const BUTTON_GROUP = 400;
/** Offsets in the command button group: go to, return to fort (not at the fort) and return to fort (at the fort). */
const ButtonOffset = Object.freeze({ GoTo: 0, Return: 1, AtFort: 2 });
/** Geometry of the company block in window pixels. */
const STANDARD_LEFT = 40;
const STANDARD_TOP = 44;
const NAME_LEFT = 80;
const NAME_TOP = 46;
const COUNT_TOP = 66;
const MORALE_TOP = 86;
const MORALE_WIDTH = 150;
const BUTTON_WIDTH = 34;
const BUTTON_HEIGHT = 24;
const GOTO_LEFT = 40;
const RETURN_LEFT = 90;
const BUTTON_BOTTOM = 84;
/** Description bottom of a fort without a company (Described and Fort: y + 158). */
const DESCRIPTION_BOTTOM = 158;
const FORT_GROUP = 89;
const FORT_ENTRY = 2;
const FORT_HELP = 37;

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
 * Text of the soldier count line: the member count, a space and the soldier type text.
 * @param {object} context game context
 * @param {object} company company record
 * @returns {Array} text parts
 */
function countParts(context, company) {
  return [company.memberCount ?? 0, " ", gameText(context, COMPANY_TEXT, TypeEntry[company.walkerType] ?? TypeEntry[SOLDIER_TYPES.infantry])];
}

/**
 * Places one command button of the company block.
 * @param {object} context game context
 * @param {number} offset image offset in the command button group
 * @param {number} x button left in window pixels
 * @param {number} y button top in window pixels
 * @param {Function | null} onclick click handler, or null for a shown but inactive button
 * @returns {Promise<object>} the placed node
 */
async function commandButton(context, offset, x, y, onclick) {
  if (!onclick) return sprite(context, BUTTON_GROUP, offset, x, y);
  const node = await imageButton(context, { tag: BUTTON_GROUP, offset }, "", onclick);
  return place(node, x, y, BUTTON_WIDTH, BUTTON_HEIGHT);
}

/**
 * Draws the company block of a fort: the standard, the name, the soldier count, the morale and the two commands.
 * @param {object} context game context
 * @param {object} view window view with state and heightBlocks
 * @param {object} company company record
 * @returns {Promise<object[]>} nodes
 */
async function companyNodes(context, view, company) {
  const buttonTop = view.heightBlocks * BLOCK - BUTTON_BOTTOM;
  const atFort = company.isAtFort !== 0;
  const goTo = () => context.goToTile?.({ x: company.x, y: company.y });
  const home = () => {
    legionReturnToFort(view.state, company.homeX, company.homeY, company.id);
  };
  return [
    await sprite(context, STANDARD_GROUP, company.legionId, STANDARD_LEFT, STANDARD_TOP),
    text(NAME_LEFT, NAME_TOP, gameText(context, COMPANY_TEXT, company.legionId)),
    text(NAME_LEFT, COUNT_TOP, countParts(context, company)),
    centred(NAME_LEFT, MORALE_TOP, MORALE_WIDTH, [gameText(context, COMPANY_TEXT, MORALE_ENTRY + Math.trunc((company.morale ?? 0) / MORALE_DIVISOR))]),
    await commandButton(context, ButtonOffset.GoTo, GOTO_LEFT, buttonTop, goTo),
    await commandButton(context, atFort ? ButtonOffset.AtFort : ButtonOffset.Return, RETURN_LEFT, buttonTop, atFort ? null : home),
  ];
}

/**
 * Fort page: the company block when the fort houses a player's company, otherwise the fort description.
 * @param {object} context game context
 * @param {object} view window view (building with formationId, state, heightBlocks, helpId)
 * @returns {Promise<object[]>} nodes
 */
export async function fortPage(context, view) {
  view.helpId = FORT_HELP;
  const nodes = frameTitle(context, view.heightBlocks, FORT_GROUP, 0);
  const company = fortCompany(view.state, view.building?.formationId);
  if (company) return [...nodes, ...(await companyNodes(context, view, company))];
  nodes.push(multiline(32, view.heightBlocks * BLOCK - DESCRIPTION_BOTTOM, (WIDTH_BLOCKS - 4) * BLOCK,
    [gameText(context, FORT_GROUP, FORT_ENTRY)]));
  return nodes;
}
