/**
 * Terrain info page of an empty tile (InfoDrawTerrain in BuildingInfoContentLive.c): the title and description of the
 * terrain kind, and the inner list of walkers, which reads "No people in this locality" when there are none.
 */
import { BLOCK, TITLE_Y, WIDTH, WIDTH_BLOCKS, centred, innerPanel, multiline, gameText, panel, sprite, text } from "../buildingInfoPage.js";
import { border } from "../../advisors/advisorPage.js";
import { ENEMY_FORMATION_GROUP, ENEMY_FORMATION_OFFSET, WALKER_KIND_GROUP, enemyPanelKind, selectedWalkerIndex,
  walkerNameEntry, walkerPreviewNode } from "../walkerInfo.js";
import { phraseEntry, phraseGroup, phraseTop, portraitImage } from "../walkerPhrase.js";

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
/** Inset of a walker picture in its box (native picture at 27, 47 inside the box at 25, 45). */
const PREVIEW_INSET = 2;
/** Name and kind lines of the selected walker (native WalkerName at 90, 108 and WalkerKind at 92, 139). */
const NAME_LEFT = 90;
const NAME_TOP = 108;
const KIND_LEFT = 92;
const KIND_TOP = 139;
/** Enemy panel lines (native WalkerName at 28, 108, the enemy kind at 28, 149 and the ship kind at 28, 108). */
const ENEMY_LEFT = 28;
const ENEMY_NAME_TOP = 108;
const ENEMY_FORMATION_TOP = 149;
/** Walker box of the selected walker (native InfoDrawWalker border at 24, 102; 416 wide, 122 high), the portrait at 28, 112 and the phrase line from 90. */
const DETAIL_LEFT = 24;
const DETAIL_TOP = 102;
const DETAIL_WIDTH = 416;
const DETAIL_HEIGHT = 122;
const PORTRAIT_LEFT = 28;
const PORTRAIT_TOP = 112;
const PHRASE_LEFT = 90;
const PHRASE_WIDTH = (WIDTH_BLOCKS - 9) * BLOCK;
/** Portrait code of "no text" (native group -1). */
const NO_TEXT_GROUP = -1;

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
    nodes.push(box, await walkerPreviewNode(context, walker, left + PREVIEW_INSET, BOX_TOP + PREVIEW_INSET, ctx.orientation, click));
  }
  const walker = walkers[selected];
  nodes.push(...walkerTextNodes(context, walker, ctx));
  nodes.push(...await walkerDetailNodes(context, walker, ctx));
  return nodes;
}

/**
 * Name and kind lines of the selected walker (native InfoDrawWalker). Enemy soldiers name themselves at the left edge
 * and show their formation kind below; enemy ships show only their kind at the top; all others show name and kind.
 * @param {object} context game context with texts
 * @param {{type: number, nameGroup?: number, nameId?: number, formationId?: number}} walker walker record shown
 * @param {{formations?: Array<object>}} [ctx] formations of the city, for the enemy kind
 * @returns {object[]} nodes
 */
function walkerTextNodes(context, walker, ctx = {}) {
  const name = walkerNameEntry(walker);
  const panel = enemyPanelKind(walker.type);
  if (panel === "ship") return [text(ENEMY_LEFT, ENEMY_NAME_TOP, gameText(context, WALKER_KIND_GROUP, walker.type), "Green")];
  if (panel === "soldier") {
    const nodes = [];
    if (name) nodes.push(text(ENEMY_LEFT, ENEMY_NAME_TOP, gameText(context, name.group, name.entry), "Black"));
    const formation = ctx.formations?.[walker.formationId ?? 0];
    if (formation) {
      nodes.push(text(ENEMY_LEFT, ENEMY_FORMATION_TOP,
        gameText(context, ENEMY_FORMATION_GROUP, (formation.enemyType ?? 0) + ENEMY_FORMATION_OFFSET), "Green"));
    }
    return nodes;
  }
  const nodes = [];
  if (name) nodes.push(text(NAME_LEFT, NAME_TOP, gameText(context, name.group, name.entry), "Black"));
  nodes.push(text(KIND_LEFT, KIND_TOP, gameText(context, WALKER_KIND_GROUP, walker.type), "Green"));
  return nodes;
}

/**
 * Walker box of the selected walker (native InfoDrawWalker): the bordered box, the portrait and the phrase line.
 * @param {object} context game context with texts and sprites
 * @param {object} walker walker record shown
 * @param {{buildings?: Array<object>, climate?: number}} ctx buildings and scenario climate
 * @returns {Promise<object[]>} nodes of the box
 */
async function walkerDetailNodes(context, walker, ctx) {
  const nodes = [border(DETAIL_LEFT, DETAIL_TOP, DETAIL_WIDTH, DETAIL_HEIGHT)];
  const portrait = portraitImage(walker, ctx);
  if (portrait) nodes.push(await sprite(context, portrait.group, portrait.offset, PORTRAIT_LEFT, PORTRAIT_TOP));
  const top = phraseTop(walker.type);
  const group = phraseGroup(walker, ctx);
  const entry = phraseEntry(walker);
  if (top !== null && group !== NO_TEXT_GROUP && entry !== null) {
    nodes.push(multiline(PHRASE_LEFT, top, PHRASE_WIDTH, [gameText(context, group, entry)]));
  }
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
      view.onSelectWalker?.(walkers[index]);
      view.redraw?.();
    };
    const ctx = { buildings: view.state?.buildings, climate: view.climate ?? 0, orientation: view.orientation ?? 0,
      formations: view.state?.formations ?? [] };
    nodes.push(...await walkerListNodes(context, walkers, selected, onSelect, ctx));
  }
  nodes.push(multiline(DESCRIPTION_X, heightBlocks * BLOCK - DESCRIPTION_UP, (WIDTH_BLOCKS - 4) * BLOCK,
    [gameText(context, TERRAIN_GROUP, terrainKind + DESCRIPTION_OFFSET)]));
  return nodes;
}
