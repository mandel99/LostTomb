/**
 * Content info pages of BuildingInfoContentLive.c: the statues and the triumphal arch (SimpleTerrain) and the burning
 * ruin (InfoDrawBurningRuin). The statue and arch draws also prepare the walker pictures off screen; that buffer is
 * not drawn by these windows, so it has no counterpart here.
 */
import { BuildingType } from "../../../sim/buildMenu.js";
import { BLOCK, WIDTH_BLOCKS, frameTitle, multiline, text, gameText } from "../buildingInfoPage.js";

/** Help id and text group of the statues and the arch (SimpleTerrain(c, 79, 80, ...)). */
const MONUMENT_HELP = 79;
const MONUMENT_GROUP = 80;
/** Title and description entries: statues 0 and 1, the triumphal arch 2 and 3. */
const STATUE_ENTRIES = Object.freeze({ title: 0, description: 1 });
const ARCH_ENTRIES = Object.freeze({ title: 2, description: 3 });
/** Description top of SimpleTerrain: 158 above the window bottom. */
const DESCRIPTION_BOTTOM = 158;
/** Burning ruin: text group 111, the building type names of group 41 at 173 and the description at 143 above the bottom. */
const RUIN_GROUP = 111;
const BUILDING_TYPES_GROUP = 41;
const RUIN_TYPE_BOTTOM = 173;
const RUIN_DESCRIPTION_BOTTOM = 143;
const RUIN_HELP = 0;
/** Left of the texts and the multiline width (Description: x 32, the window less four blocks). */
const TEXT_X = 32;
const TEXT_WIDTH = (WIDTH_BLOCKS - 4) * BLOCK;

/** Statue types (InfoDrawStatue). */
const STATUES = new Set([BuildingType.SmallStatue, BuildingType.MediumStatue, BuildingType.LargeStatue]);

/**
 * Whether a building type has a content page here.
 * @param {number} type building type
 * @returns {boolean} true for the statues, the triumphal arch and the burning ruin
 */
export function isContentType(type) {
  return STATUES.has(type) || type === BuildingType.TriumphalArch || type === BuildingType.BurningRuin;
}

/**
 * Content page entry point: the title and description of a statue or the arch, or the burning ruin with the name of
 * the building type that burnt down (view.rubbleType, the rubble grid entry of the tile).
 * @param {object} context game context
 * @param {object} view window view (type, heightBlocks, rubbleType)
 * @returns {Promise<object[]>} nodes
 */
export async function contentPage(context, view) {
  const bottom = view.heightBlocks * BLOCK;
  if (view.type === BuildingType.BurningRuin) {
    view.helpId = RUIN_HELP;
    return [
      ...frameTitle(context, view.heightBlocks, RUIN_GROUP, 0),
      text(TEXT_X, bottom - RUIN_TYPE_BOTTOM, [gameText(context, BUILDING_TYPES_GROUP, view.rubbleType ?? 0)], "Black"),
      multiline(TEXT_X, bottom - RUIN_DESCRIPTION_BOTTOM, TEXT_WIDTH, [gameText(context, RUIN_GROUP, 1)]),
    ];
  }
  const entries = view.type === BuildingType.TriumphalArch ? ARCH_ENTRIES : STATUE_ENTRIES;
  view.helpId = MONUMENT_HELP;
  return [
    ...frameTitle(context, view.heightBlocks, MONUMENT_GROUP, entries.title),
    multiline(TEXT_X, bottom - DESCRIPTION_BOTTOM, TEXT_WIDTH, [gameText(context, MONUMENT_GROUP, entries.description)]),
  ];
}
