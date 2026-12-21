/**
 * Wharf info pages of the transport and warship wharves (native BuildingInfoMonumentsLive.c Wharf, reached from
 * InfoMonumentsDrawTransportWharf and InfoMonumentsDrawWarshipWharf): the title, the no-road message when the wharf has
 * no road, the description line and the workers block.
 */
import { BuildingType } from "../../../sim/buildMenu.js";
import { BLOCK, frameTitle, hasRoad, noRoadNode, workersNodes, multiline, gameText } from "../buildingInfoPage.js";

/** Title and description: help id and text group of each wharf (native Wharf arguments). */
const WHARF = Object.freeze(new Map([
  [BuildingType.TransportWharf, { help: 357, group: 174 }],
  [BuildingType.WarshipWharf, { help: 356, group: 175 }],
]));

/** Title entry (the group's first line) and the description entry (native Text(c, group, 1, 76)). */
const TITLE_ENTRY = 0;
const DESCRIPTION_ENTRY = 1;
/** Window y of the no-road message and of the description line (NoRoad 40, Text y 76). */
const NO_ROAD_Y = 40;
const DESCRIPTION_Y = 76;
/** Text width: the window minus the native margins of two blocks on each side. */
const WIDTH_BLOCKS = 29;
const MARGIN_BLOCKS = 2;

/**
 * Whether a building type is a wharf that has its own page here.
 * @param {number} type building type
 * @returns {boolean} true for the transport and the warship wharf
 */
export function isWharfType(type) {
  return WHARF.has(type);
}

/**
 * Wharf info page: the title and the workers block, the no-road message when the wharf lacks road access.
 * @param {object} context game context with texts
 * @param {object} view window view (type, building, heightBlocks, laborers, cityPopulation, helpId)
 * @returns {Promise<object[]>} nodes
 */
export async function wharfPage(context, view) {
  const spec = WHARF.get(view.type);
  if (!spec) return [];
  view.helpId = spec.help;
  const nodes = frameTitle(context, view.heightBlocks, spec.group, TITLE_ENTRY);
  if (!hasRoad(view.building)) nodes.push(noRoadNode(context, NO_ROAD_Y));
  nodes.push(multiline(MARGIN_BLOCKS * BLOCK, DESCRIPTION_Y, (WIDTH_BLOCKS - 2 * MARGIN_BLOCKS) * BLOCK,
    [gameText(context, spec.group, DESCRIPTION_ENTRY)]));
  nodes.push(...await workersNodes(context, view));
  return nodes;
}
