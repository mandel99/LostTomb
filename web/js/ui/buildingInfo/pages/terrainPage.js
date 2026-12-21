/**
 * Terrain info page of an empty tile (InfoDrawTerrain in BuildingInfoContentLive.c): the title and description of the
 * terrain kind, and the inner list of walkers, which reads "No people in this locality" when there are none.
 */
import { BLOCK, TITLE_Y, WIDTH, WIDTH_BLOCKS, centred, innerPanel, multiline, gameText, panel, text } from "../buildingInfoPage.js";
import { border } from "../../advisors/advisorPage.js";
import { WALKER_KIND_GROUP, walkerNameEntry } from "../walkerInfo.js";

/** Terrain info kinds the window shows (TerrainInfoKind of BuildingInfoLive.h). */
export const TerrainInfo = Object.freeze({ Woodland: 1, EmptyLand: 10 });

/** Text group of the terrain info titles and descriptions (InfoDrawTerrain uses group 70). */
const TERRAIN_GROUP = 70;
/** Title entry offset, description entry offset and the "No people" entry (kind + 10, kind + 36, entry 0). */
const TITLE_OFFSET = 10;
const DESCRIPTION_OFFSET = 36;
const NO_PEOPLE_ENTRY = 0;

/** Walker list inner panel (window pixels: top 40, 12 blocks high) and the "No people" line at 120. */
const LIST_TOP = 40;
const LIST_BLOCKS = 12;
const NO_PEOPLE_Y = 120;
/** Description top above the bottom of the window and its left edge (InfoUiDrawMultiline at y + height - 113). */
const DESCRIPTION_UP = 113;
const DESCRIPTION_X = 36;

/**
 * Terrain info page: frame, title, walker list with the "No people" line and the description of the terrain kind.
 * @param {object} context game context with texts
 * @param {object} view window view (terrainKind, heightBlocks)
 * @returns {Promise<object[]>} nodes
 */
export async function terrainPage(context, view) {
  const { terrainKind, heightBlocks } = view;
  view.helpId = null;
  return [
    panel(0, 0, WIDTH_BLOCKS, heightBlocks),
    centred(0, TITLE_Y, WIDTH, [gameText(context, TERRAIN_GROUP, terrainKind + TITLE_OFFSET)], "Title"),
    innerPanel(16, LIST_TOP, WIDTH_BLOCKS - 2, LIST_BLOCKS),
    centred(0, NO_PEOPLE_Y, WIDTH, [gameText(context, TERRAIN_GROUP, NO_PEOPLE_ENTRY)], "Green"),
    multiline(DESCRIPTION_X, heightBlocks * BLOCK - DESCRIPTION_UP, (WIDTH_BLOCKS - 4) * BLOCK,
      [gameText(context, TERRAIN_GROUP, terrainKind + DESCRIPTION_OFFSET)]),
  ];
}
