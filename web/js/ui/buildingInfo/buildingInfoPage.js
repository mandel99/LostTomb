/**
 * Shared drawing helpers of the building info pages (InfoDraw* of BuildingInfoPanels.c, BuildingInfoServicesLive.c
 * and BuildingInfoIndustryLive.c). Pages place their nodes relative to the window origin, like the advisor pages.
 */
import { panel, innerPanel, sprite, text, centred, multiline, gameText } from "../advisors/advisorPage.js";
import { el, place } from "../dom.js";
import { imageButton as tagImageButton } from "../uiTextures.js";

export { panel, innerPanel, sprite, text, centred, multiline, gameText };

/** Size of one block in pixels and the window width in blocks (PositionWindow: widthBlocks 29). */
export const BLOCK = 16;
export const WIDTH_BLOCKS = 29;
/** Window width in pixels. */
export const WIDTH = WIDTH_BLOCKS * BLOCK;

/** Image tags: the panel button sheet (icons of the info panels) and the resource images. */
/** HelpClose is the image group of the help and close buttons (infoProgramImageSeeds: offset 0 help, 4 close). */
export const ImageTag = Object.freeze({ PanelButton: 284, Resources: 713, HelpClose: 403 });
/** Help button offset and close button offset in the HelpClose group. */
export const HelpCloseOffset = Object.freeze({ Help: 0, Close: 4 });
/** Icon ids in the panel button sheet (InfoIcon). */
export const InfoIcon = Object.freeze({ Population: 13, Workers: 14 });

/** Number suffix text group and entry (InfoTextDrawAmount: entry plus one for plural amounts). */
const AMOUNT_GROUP = 8;
export const AMOUNT_ENTRY = 10;
/** Hint text group and the right-click hint entry (GroupHints, TextRightClick). */
export const HINT_GROUP = 13;
export const HINT_RIGHT_CLICK = 1;
/** Amount entry of the employee count ("Employee"/"Employees") and the "(n needed)" text group and entry. */
export const EMPLOYEES_ENTRY = 12;
export const NEEDED_GROUP = 69;
export const NEEDED_ENTRY = 0;
/** Text group of the employment messages (EmploymentText entries are drawn from group 0). */
export const EMPLOYMENT_GROUP = 0;
/** Labour access below this many houses is poor (GoodLaborAccess). */
export const GOOD_LABOR_ACCESS = 40;
/** Employment message entries (EmploymentText). */
export const Employment = Object.freeze({
  EmployeesNeeded: 1, NoPeopleCity: 2, NoWorkersNearby: 3, PoorAccess: 4, LaborShiftAllocated: 5, LaborShift: 6,
});
/** Text group of the no-road message and its entry (GroupTerrain / TextNoRoad lines use group 69, entry 25). */
export const NO_ROAD = Object.freeze({ Group: 69, Entry: 25 });

/** Top of the title line (InfoTitle y) and the inner panel of the workers block (InfoInnerPanel y 136). */
export const TITLE_Y = 10;
export const WORKERS_PANEL_Y = 136;
export const WORKERS_PANEL_BLOCKS = 4;

/**
 * Amount with its number suffix: the value, a space and the text entry for singular or plural (InfoTextDrawAmount).
 * @param {object} context game context with texts
 * @param {number} value amount, negative values are written with a minus sign
 * @param {number} [entry] suffix entry, plural is entry + 1
 * @returns {string} the amount text
 */
export function amountText(context, value, entry = AMOUNT_ENTRY) {
  const plural = value === 1 || value === -1 ? 0 : 1;
  const magnitude = Math.abs(value);
  const sign = value < 0 ? "-" : "";
  return `${sign}${magnitude} ${gameText(context, AMOUNT_GROUP, entry + plural)}`.trim();
}

/**
 * Employment message of a building (EmploymentText). `housesCovered` is the labour access, `allocated`
 * tells whether the labour category of the building has workers allocated.
 * @param {{numWorkers:number, housesCovered:number}} building building record fields
 * @param {number} laborers laborers the building employs
 * @param {number} cityPopulation the city population
 * @param {boolean} allocated labour allocated to the category
 * @returns {number} an Employment entry
 */
export function employmentEntry(building, laborers, cityPopulation, allocated) {
  const covered = building.housesCovered ?? 0;
  if ((building.numWorkers ?? 0) >= laborers) return covered < GOOD_LABOR_ACCESS ? Employment.PoorAccess : Employment.EmployeesNeeded;
  if (cityPopulation < 1) return Employment.NoPeopleCity;
  if (covered < 1) return Employment.NoWorkersNearby;
  if (covered < GOOD_LABOR_ACCESS) return Employment.PoorAccess;
  return allocated ? Employment.LaborShiftAllocated : Employment.LaborShift;
}

/**
 * Employment block at window height `y` (BuildingDrawEmployment): the workers icon, the workers against the
 * laborers needed and the employment message.
 * @param {object} context game context
 * @param {number} y top of the block in window pixels
 * @param {{numWorkers:number, housesCovered:number}} building building record fields
 * @param {number} laborers laborers the building employs
 * @param {number} cityPopulation the city population
 * @param {boolean} [allocated] whether labour is allocated to the category
 * @returns {Promise<object[]>} nodes
 */
export async function employmentNodes(context, y, building, laborers, cityPopulation, allocated = false) {
  const entry = employmentEntry(building, laborers, cityPopulation, allocated);
  const lineY = y + (entry === Employment.EmployeesNeeded ? 16 : 10);
  const nodes = [
    await sprite(context, ImageTag.PanelButton, InfoIcon.Workers, 40, y + 6),
    text(60, lineY, [amountText(context, building.numWorkers ?? 0, EMPLOYEES_ENTRY),
      ` (${laborers} ${gameText(context, NEEDED_GROUP, NEEDED_ENTRY)}`]),
  ];
  if (entry !== Employment.EmployeesNeeded) nodes.push(text(70, y + 26, [gameText(context, EMPLOYMENT_GROUP, entry)]));
  return nodes;
}

/**
 * Title frame of a page: the outer panel of the window and the title centred at the top (TitleAt, Frame).
 * @param {number} heightBlocks window height in blocks
 * @param {number} group title text group
 * @param {number} entry title entry
 * @param {object} context game context
 * @param {number} [y] title top in window pixels
 * @returns {object[]} nodes
 */
export function frameTitle(context, heightBlocks, group, entry, y = TITLE_Y) {
  return [panel(0, 0, WIDTH_BLOCKS, heightBlocks), centred(0, y, WIDTH, [gameText(context, group, entry)], "Title")];
}

/** Right-click hint at the bottom of the window (InfoHint at heightBlocks*16 - 22). */
export function rightClickHint(context, heightBlocks) {
  return centred(0, heightBlocks * BLOCK - 22, WIDTH, [gameText(context, HINT_GROUP, HINT_RIGHT_CLICK)]);
}

/** Workers block: inner panel of four blocks and the employment message (Workers). */
export async function workersNodes(context, view) {
  const laborers = view.laborers ?? 0;
  return [
    innerPanel(16, WORKERS_PANEL_Y, WIDTH_BLOCKS - 2, WORKERS_PANEL_BLOCKS),
    ...await employmentNodes(context, 142, view.building, laborers, view.cityPopulation ?? 0, view.allocated ?? false),
  ];
}

/** True when the building has road access (details.roadAccess of the native record). */
export function hasRoad(building) {
  return (building.hasRoadAccess ?? 0) !== 0;
}

/** No-road message at window height y (NoRoad). */
export function noRoadNode(context, y) {
  return multiline(32, y, (WIDTH_BLOCKS - 4) * BLOCK, [gameText(context, NO_ROAD.Group, NO_ROAD.Entry)]);
}

/** Resource image at (x, y) of the window (ResourceImage: the resource images plus the resource id). */
export function resourceImage(context, resource, x, y) {
  return sprite(context, ImageTag.Resources, resource, x, y);
}

/**
 * Native image button placed in the window: the image `offset` of game image tag `tag` at (x, y) with the button
 * size of the native record (ImageInput and ImageTooltip). `label` is for assistive technology only.
 * @param {object} context game context with the image tags and sprites
 * @param {{tag: number, offset: number, x: number, y: number, width: number, height: number}} spec button placement
 * @param {string} label accessible label
 * @param {Function} onclick click handler
 * @returns {Promise<object>} the placed button node
 */
export async function windowImageButton(context, spec, label, onclick) {
  const node = await tagImageButton(context, { tag: spec.tag, offset: spec.offset }, label, onclick);
  return place(node, spec.x, spec.y, spec.width, spec.height);
}
