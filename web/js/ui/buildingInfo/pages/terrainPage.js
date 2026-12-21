/**
 * Terrain info page of an empty tile (InfoDrawTerrain in BuildingInfoContentLive.c): the title and description of the
 * terrain kind, and the inner list of walkers, which reads "No people in this locality" when there are none.
 */
import { BLOCK, TITLE_Y, WIDTH, WIDTH_BLOCKS, centred, innerPanel, multiline, gameText, panel, text } from "../buildingInfoPage.js";
import { border } from "../../advisors/advisorPage.js";
import { WALKER_KIND_GROUP, selectedWalkerIndex, walkerNameEntry } from "../walkerInfo.js";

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

/** Walker list boxes (native InfoDrawWalkerList): the first box at 25, 45, 52 pixels square, 60 pixels per walker. */
const BOX_LEFT = 25;
const BOX_TOP = 45;
const BOX_SIZE = 52;
const BOX_STEP = 60;
/** Name and kind lines of the selected walker (native WalkerName at 90, 108 and WalkerKind at 92, 139). */
const NAME_LEFT = 90;
const NAME_TOP = 108;
const KIND_LEFT = 92;
const KIND_TOP = 139;

/**
 * Walker list of the tile: one box per walker, the selected walker's box focused, and its name and kind lines. A click
 * on a box selects that walker (native InfoDrawWalkerList). Portraits and phrases are not ported yet, so the boxes
 * stay empty.
 * @param {object} context game context with texts
 * @param {Array<object>} walkers walker records on the tile
 * @param {number} selected index of the walker shown
 * @param {Function} [onSelect] called with the index of a clicked box
 * @returns {object[]} nodes of the list
 */
export function walkerListNodes(context, walkers, selected = 0, onSelect = null) {
  const nodes = walkers.map((_, index) => {
    const box = border(BOX_LEFT + index * BOX_STEP, BOX_TOP, BOX_SIZE, BOX_SIZE, index === selected);
    if (onSelect) box.addEventListener("click", () => onSelect(index));
    return box;
  });
  const walker = walkers[selected];
  const name = walkerNameEntry(walker);
  if (name) nodes.push(text(NAME_LEFT, NAME_TOP, gameText(context, name.group, name.entry), "Black"));
  nodes.push(text(KIND_LEFT, KIND_TOP, gameText(context, WALKER_KIND_GROUP, walker.type), "Green"));
  return nodes;
}

/**
 * Terrain info page: frame, title (only while no walker stands on the tile), the walker list with the "No people" line
 * when empty, and the description of the terrain kind.
 * @param {object} context game context with texts
 * @param {object} view window view (terrainKind, heightBlocks, walkers: walker records on the tile)
 * @returns {Promise<object[]>} nodes
 */
export async function terrainPage(context, view) {
  const { terrainKind, heightBlocks } = view;
  const walkers = view.walkers ?? [];
  view.helpId = null;
  const nodes = [panel(0, 0, WIDTH_BLOCKS, heightBlocks)];
  if (walkers.length === 0) nodes.push(centred(0, TITLE_Y, WIDTH, [gameText(context, TERRAIN_GROUP, terrainKind + TITLE_OFFSET)], "Title"));
  nodes.push(innerPanel(16, LIST_TOP, WIDTH_BLOCKS - 2, LIST_BLOCKS));
  if (walkers.length === 0) nodes.push(centred(0, NO_PEOPLE_Y, WIDTH, [gameText(context, TERRAIN_GROUP, NO_PEOPLE_ENTRY)], "Green"));
  else {
    const selected = selectedWalkerIndex(view.selectedWalker, walkers.length);
    const onSelect = (index) => {
      view.selectedWalker = index;
      view.redraw?.();
    };
    nodes.push(...walkerListNodes(context, walkers, selected, onSelect));
  }
  nodes.push(multiline(DESCRIPTION_X, heightBlocks * BLOCK - DESCRIPTION_UP, (WIDTH_BLOCKS - 4) * BLOCK,
    [gameText(context, TERRAIN_GROUP, terrainKind + DESCRIPTION_OFFSET)]));
  return nodes;
}
