/**
 * Terrain info page of an empty tile (InfoDrawTerrain in BuildingInfoContentLive.c): the title and description of the
 * terrain kind, and the inner list of walkers, which reads "No people in this locality" when there are none.
 */
import { BLOCK, TITLE_Y, WIDTH, WIDTH_BLOCKS, centred, innerPanel, multiline, gameText, panel, sprite, text } from "../buildingInfoPage.js";
import { border, hitArea } from "../../advisors/advisorPage.js";
import { walkerAdvisorNodes } from "../advisorButtons.js";
import { hasOtherPhrase, nextWalkerPhrase } from "../../../sim/walkerPhraseChoice.js";
import { selectedWalkerIndex, walkerPreviewNode } from "../walkerInfo.js";
import { walkerDetailNodes } from "../walkerDetails.js";
import { HeightBlocks } from "../buildingKinds.js";

import { TerrainInfo } from "../terrainKind.js";

export { TerrainInfo };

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
/** Inset of a walker picture in its box (native picture at 27, 47 inside the box at 25, 45). */
const PREVIEW_INSET = 2;

/**
 * Walker list of the tile: one box per walker, the selected walker's box focused, and its name and kind lines. A click
 * on a box selects that walker (native InfoDrawWalkerList). The selected walker's box shows its portrait and phrase.
 * @param {object} context game context with texts and sprites
 * @param {Array<object>} walkers walker records on the tile
 * @param {number} selected index of the walker shown
 * @param {Function} [onSelect] called with the index of a clicked box
 * @param {{buildings?: Array<object>, climate?: number}} [ctx] buildings and scenario climate for portraits and phrases
 * @returns {Promise<object[]>} nodes of the list
 */
export async function walkerListNodes(context, walkers, selected = 0, onSelect = null, ctx = {}) {
  const nodes = [];
  for (const [index, walker] of walkers.entries()) {
    const left = BOX_LEFT + index * BOX_STEP;
    const box = border(left, BOX_TOP, BOX_SIZE, BOX_SIZE, index === selected);
    const click = onSelect ? () => onSelect(index) : null;
    if (click) box.addEventListener("click", click);
    nodes.push(box, await walkerPreviewNode(context, walker, left + PREVIEW_INSET, BOX_TOP + PREVIEW_INSET, ctx.orientation, click, ctx.renderer ?? null));
  }
  const walker = walkers[selected];
  nodes.push(...await walkerDetailNodes(context, walker, ctx));
  return nodes;
}

/** Special terrain pages (TerrainPanels.c, InfoDrawMudWall, InfoDrawBrickWall and InfoDrawStrongWall): text group of each kind. */
const GARDENS_GROUP = 79;
const DITCH_GROUP = 141;
const PLAZA_GROUP = 137;
const RUBBLE_GROUP = 140;
const MUD_WALL_GROUP = 139;
const BRICK_WALL_GROUP = 165;
const STRONG_WALL_GROUP = 166;
/** Building type names (rubble line, group 41), title and description entries, and the ditch watered and dry entries. */
const BUILDING_TYPES_GROUP = 41;
const SPECIAL_X = 32;
const SPECIAL_TITLE_ENTRY = 0;
const SPECIAL_DESCRIPTION_ENTRY = 1;
const DITCH_WATERED_ENTRY = 1;
const DITCH_DRY_ENTRY = 2;
/** Description tops above the bottom of the window: gardens and walls, plaza (with its walker list), ditch, rubble. */
const SPECIAL_DESCRIPTION_UP = 158;
const RUBBLE_TYPE_UP = 173;
const RUBBLE_DESCRIPTION_UP = 143;
const DITCH_DESCRIPTION_BLOCKS_UP = 8;
/** Help ids of the terrain windows (InfoDrawTerrain). */
const TerrainHelp = Object.freeze({ Road: 57, Bridge: 58, Ditch: 59, Wall: 85, Gardens: 79, Plaza: 79, Walker: 42 });

/**
 * Window height of a terrain kind in blocks (BuildingInfoLiveHeightClass, terrain mode): gardens, the walls and rubble
 * take the middle height, the ditch the lowest.
 * @param {number} kind a TerrainInfo kind
 * @returns {number} window height in blocks
 */
export function terrainHeightBlocks(kind) {
  switch (kind) {
    case TerrainInfo.Gardens: case TerrainInfo.MudWall: case TerrainInfo.BrickWall: case TerrainInfo.Wall: case TerrainInfo.Rubble:
      return HeightBlocks.Mid;
    case TerrainInfo.IrrigationDitch: return HeightBlocks.Four;
    default: return HeightBlocks.Default;
  }
}

/**
 * Title and description of a special terrain page: frame, centred title and the description at the given distance
 * above the window bottom (FrameAndTitle and Description of TerrainPanels.c).
 * @param {object} context game context with texts
 * @param {number} heightBlocks window height in blocks
 * @param {number} group text group of the kind
 * @param {number} descriptionEntry description entry
 * @param {number} descriptionTop description top in window pixels
 * @returns {object[]} nodes
 */
function specialNodes(context, heightBlocks, group, descriptionEntry, descriptionTop) {
  return [panel(0, 0, WIDTH_BLOCKS, heightBlocks),
    centred(0, TITLE_Y, WIDTH, [gameText(context, group, SPECIAL_TITLE_ENTRY)], "Title"),
    multiline(SPECIAL_X, descriptionTop, (WIDTH_BLOCKS - 4) * BLOCK, [gameText(context, group, descriptionEntry)])];
}

/**
 * Special terrain page of gardens, the walls, the irrigation ditch and rubble (InfoDrawTerrain branches); null for
 * other kinds.
 * @param {object} context game context with texts
 * @param {object} view window view (terrainKind, heightBlocks, canalWater, rubbleType)
 * @returns {object[]|null} nodes, or null when the kind has no special page
 */
function specialTerrainNodes(context, view) {
  const { terrainKind, heightBlocks } = view;
  const bottom = heightBlocks * BLOCK;
  switch (terrainKind) {
    case TerrainInfo.Gardens:
      view.helpId = TerrainHelp.Gardens;
      return specialNodes(context, heightBlocks, GARDENS_GROUP, SPECIAL_DESCRIPTION_ENTRY, bottom - SPECIAL_DESCRIPTION_UP);
    case TerrainInfo.MudWall: case TerrainInfo.BrickWall: case TerrainInfo.Wall: {
      view.helpId = TerrainHelp.Wall;
      const group = terrainKind === TerrainInfo.MudWall ? MUD_WALL_GROUP : terrainKind === TerrainInfo.BrickWall ? BRICK_WALL_GROUP : STRONG_WALL_GROUP;
      return specialNodes(context, heightBlocks, group, SPECIAL_DESCRIPTION_ENTRY, bottom - SPECIAL_DESCRIPTION_UP);
    }
    case TerrainInfo.IrrigationDitch:
      view.helpId = TerrainHelp.Ditch;
      return specialNodes(context, heightBlocks, DITCH_GROUP, view.canalWater ? DITCH_WATERED_ENTRY : DITCH_DRY_ENTRY,
        (heightBlocks - DITCH_DESCRIPTION_BLOCKS_UP) * BLOCK);
    case TerrainInfo.Rubble: {
      view.helpId = null;
      const nodes = specialNodes(context, heightBlocks, RUBBLE_GROUP, SPECIAL_DESCRIPTION_ENTRY, bottom - RUBBLE_DESCRIPTION_UP);
      nodes.push(text(SPECIAL_X, bottom - RUBBLE_TYPE_UP, gameText(context, BUILDING_TYPES_GROUP, view.rubbleType ?? 0), "Black"));
      return nodes;
    }
    default: return null;
  }
}

/** The button for another phrase of a walker (PhraseButton): frame, text top and text (group 18, entry 7). */
const PHRASE_BUTTON = Object.freeze({ x: 285, y: 195, width: 150, height: 25, textY: 200, group: 18, entry: 7 });
/** Rise of the walker's advisor button above the window bottom (InfoDrawWalker). */
const ADVISOR_BUTTON_UP = 40;

/**
 * The button that lets a walker of the city say something else (PhraseButton), while a subject is left.
 * @param {object} context game context with texts
 * @param {object} view window view (state, redraw)
 * @param {object} walker the walker shown
 * @returns {object[]} nodes, none when the walker has nothing else to say
 */
function phraseButtonNodes(context, view, walker) {
  if (!view.state?.city || !hasOtherPhrase(view.state, walker)) return [];
  const { x, y, width, height, textY, group, entry } = PHRASE_BUTTON;
  const frame = border(x, y, width, height);
  return [frame, centred(x, textY, width, [gameText(context, group, entry)], "Green"),
    hitArea(x, y, width, height, () => { nextWalkerPhrase(view.state, walker); view.redraw?.(); }, frame)];
}

/**
 * Inner panel of the walkers around the tile (InfoDrawWalkerList): their pictures and the box of the one selected, or
 * the "No people" line.
 * @param {object} context game context
 * @param {object} view window view (walkers, selectedWalker, state, climate, orientation, renderer)
 * @returns {Promise<object[]>} nodes
 */
export async function walkerPanelNodes(context, view) {
  const walkers = view.walkers ?? [];
  const nodes = [innerPanel(16, LIST_TOP, WIDTH_BLOCKS - 2, LIST_BLOCKS)];
  if (walkers.length === 0) nodes.push(centred(0, NO_PEOPLE_Y, WIDTH, [gameText(context, TERRAIN_GROUP, NO_PEOPLE_ENTRY)], "Green"));
  else {
    const selected = selectedWalkerIndex(view.selectedWalker, walkers.length);
    /* The box is drawn last, so its help page replaces the one of the ship and animal walkers. */
    view.helpId = TerrainHelp.Walker;
    const onSelect = (index) => {
      view.selectedWalker = index;
      view.onSelectWalker?.(walkers[index]);
      view.redraw?.();
    };
    const ctx = { buildings: view.state?.buildings, climate: view.climate ?? 0, orientation: view.orientation ?? 0,
      renderer: view.renderer ?? null, formations: view.state?.formations ?? [], state: view.state, classicalNames: view.state?.classicalNames === true };
    nodes.push(...await walkerListNodes(context, walkers, selected, onSelect, ctx));
    nodes.push(...phraseButtonNodes(context, view, walkers[selected]));
    nodes.push(...await walkerAdvisorNodes(context, view, walkers[selected], view.heightBlocks * BLOCK - ADVISOR_BUTTON_UP));
  }
  return nodes;
}

/**
 * Terrain info page: frame, title (only while no walker stands on the tile), the walker list with the "No people" line
 * when empty, and the description of the terrain kind. Gardens, walls, the ditch and rubble have their own pages, and
 * an empty plaza uses the plaza texts (InfoDrawTerrain).
 * @param {object} context game context with texts
 * @param {object} view window view (terrainKind, heightBlocks, walkers: walker records on the tile)
 * @returns {Promise<object[]>} nodes
 */
export async function terrainPage(context, view) {
  const { terrainKind, heightBlocks } = view;
  const walkers = view.walkers ?? [];
  view.helpId = terrainKind === TerrainInfo.Road ? TerrainHelp.Road : terrainKind === TerrainInfo.Bridge ? TerrainHelp.Bridge : null;
  const special = specialTerrainNodes(context, view);
  if (special) return special;
  const plaza = terrainKind === TerrainInfo.Plaza && walkers.length === 0;
  if (plaza) view.helpId = TerrainHelp.Plaza;
  const nodes = [panel(0, 0, WIDTH_BLOCKS, heightBlocks)];
  if (walkers.length === 0) {
    nodes.push(centred(0, TITLE_Y, WIDTH, [plaza ? gameText(context, PLAZA_GROUP, SPECIAL_TITLE_ENTRY)
      : gameText(context, TERRAIN_GROUP, terrainKind + TITLE_OFFSET)], "Title"));
  }
  nodes.push(...await walkerPanelNodes(context, view));
  /* The road and plaza windows have no description (InfoDrawTerrain), an empty plaza has its own. */
  if (plaza) {
    nodes.push(multiline(SPECIAL_X, heightBlocks * BLOCK - DESCRIPTION_UP, (WIDTH_BLOCKS - 4) * BLOCK,
      [gameText(context, PLAZA_GROUP, SPECIAL_DESCRIPTION_ENTRY)]));
  } else if (terrainKind !== TerrainInfo.Road && terrainKind !== TerrainInfo.Plaza) {
    nodes.push(multiline(DESCRIPTION_X, heightBlocks * BLOCK - DESCRIPTION_UP, (WIDTH_BLOCKS - 4) * BLOCK,
      [gameText(context, TERRAIN_GROUP, terrainKind + DESCRIPTION_OFFSET)]));
  }
  return nodes;
}
