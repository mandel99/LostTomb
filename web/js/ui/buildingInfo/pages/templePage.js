/**
 * Temple and shrine info page (InfoServicesDrawTemple in BuildingInfoServicesLive.c): the title of the god, the
 * employment block of a temple (shrines have none), and the god's picture at the bottom when the building has road
 * access; otherwise the no-road text. The god is the temple's index in its row of five (BuildingInfoContentLive).
 */
import { BuildingType } from "../../../sim/buildMenu.js";
import {
  BLOCK, WIDTH_BLOCKS, frameTitle, hasRoad, noRoadNode, employmentNodes, innerPanel, sprite,
} from "../buildingInfoPage.js";

/** Text group of the temple titles (92 plus the god, capped at the fifth god) and of the shrine titles (161). */
const TEMPLE_TITLE_GROUP = 92;
const SHRINE_TITLE_GROUP = 161;
/** Image group of the festival graph, which holds the god pictures (ImageGroupFestivalGraph) and its first god. */
const GOD_IMAGE_GROUP = 21;
const GOD_IMAGE_FIRST = 21;
/** Title line of the temple and shrine pages. */
const TEMPLE_TITLE_Y = 12;
/** Help id of the temple and shrine pages. */
const TEMPLE_HELP = 67;
/** Employment block of a temple: its inner panel at y 56 with four blocks, the employment text at y 62. */
const EMPLOYMENT_PANEL_Y = 56;
const EMPLOYMENT_PANEL_BLOCKS = 4;
const EMPLOYMENT_Y = 62;
/** Picture position: x and the bottom offset from the window's bottom (the native y of 182 pixels above). */
const GOD_IMAGE_X = 190;
const GOD_IMAGE_BOTTOM = 182;
/** No-road text position: eight blocks above the bottom. */
const NO_ROAD_BLOCKS = 8;
/** Gods in a temple row, and the god that stands for the fifth and later gods (the native min of the god index). */
const GODS_ON_ROW = 4;
/** Shrine and temple types, and the rows of gods they belong to. */
const SHRINE_FIRST = BuildingType.ShrineOsiris;
const SHRINE_LAST = BuildingType.ShrineGod9;
const TEMPLE_FIRST = BuildingType.TempleOsiris;
const TEMPLE_LAST = BuildingType.TempleBast;
/** Gods per row of temples and of shrines (one row of five, as in the native shrine and temple tables). */
const ROW_SIZE = 5;

/**
 * Whether a building type is a shrine.
 * @param {number} type building type
 * @returns {boolean} true for the shrine types
 */
export function isShrineType(type) {
  return type >= SHRINE_FIRST && type <= SHRINE_LAST;
}

/**
 * God index of a temple or shrine type: its position in the row of five gods.
 * @param {number} type building type
 * @returns {number} the god index from 0 to 4
 */
export function godIndexOf(type) {
  return isShrineType(type) ? type - SHRINE_FIRST : (type - TEMPLE_FIRST) % ROW_SIZE;
}

/**
 * Temple or shrine info page: title, employment (temples only), and the god picture or the no-road text.
 * @param {object} context game context
 * @param {object} view window view (building, type, heightBlocks, laborers, cityPopulation, allocated)
 * @returns {Promise<object[]>} nodes
 */
export async function templePage(context, view) {
  const { building, heightBlocks } = view;
  const shrine = isShrineType(view.type);
  const shownGod = Math.min(godIndexOf(view.type), GODS_ON_ROW);
  view.helpId = TEMPLE_HELP;
  const nodes = frameTitle(context, heightBlocks, shrine ? SHRINE_TITLE_GROUP : TEMPLE_TITLE_GROUP + shownGod,
    shrine ? shownGod * 2 : 0, TEMPLE_TITLE_Y);
  const panelBlocks = shrine ? 0 : EMPLOYMENT_PANEL_BLOCKS;
  if (panelBlocks) {
    nodes.push(innerPanel(16, EMPLOYMENT_PANEL_Y, WIDTH_BLOCKS - 2, EMPLOYMENT_PANEL_BLOCKS));
    nodes.push(...await employmentNodes(context, EMPLOYMENT_Y, building, view.laborers ?? 0, view.cityPopulation ?? 0, view.allocated ?? false));
  }
  if (hasRoad(building)) {
    nodes.push(await sprite(context, GOD_IMAGE_GROUP, GOD_IMAGE_FIRST + shownGod, GOD_IMAGE_X,
      (heightBlocks + panelBlocks) * BLOCK - GOD_IMAGE_BOTTOM));
  } else {
    nodes.push(noRoadNode(context, (heightBlocks - NO_ROAD_BLOCKS) * BLOCK));
  }
  return nodes;
}
