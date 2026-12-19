/**
 * "Eternal Houses of Egypt" high-score table.
 * Original owners: game/ui/HighScores.c, HighScoreStoreLive.c (Save/highscore.jas).
 */
import { el, render, place } from "../dom.js";
import { listScrollbar } from "../scrollbar.js";
import { parseHighScores } from "../../assets/highScores.js";
import { parseCampaign } from "../../assets/campaignFile.js";

const HIGH_SCORE_FILE = "Save/highscore.jas";

/** Texts of group 296 and the difficulty names of group 153. */
const Text = Object.freeze({
  Title: [296, 0],
  Columns: [1, 2, 3, 4].map((index) => [296, index]),
  HouseOf: [296, 5],
  Empty: [296, 6],
});
const DIFFICULTY_GROUP = 153;

/** "Right-click to continue" under the table (group 13). */
const CONTINUE_TEXT = [13, 1];
/** Column headings and cells start at these x positions; rows are 16 pixels apart from y 104. */
const HEADING_X = [80, 224, 368, 512];
const CELL_X = [48, 224, 368, 512];
const FIRST_ROW_Y = 104;
const VISIBLE_ROWS = 20;
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;
/** The small font's word pictures sit this much lower than the original draws them (measured). */
const SMALL_FONT_RISE = 5;

/**
 * Reads the valid high-score records in their stored order (no sorting, as in the original). Each keeps
 * its slot, which is also the number of its mission.
 */
async function loadScores(gameFolder) {
  const bytes = await gameFolder.tryReadBytes(HIGH_SCORE_FILE);
  return bytes ? parseHighScores(bytes).map((record, slot) => ({ ...record, slot })).filter((record) => record.valid) : [];
}

/** A text at a drawing position, in the given font; centred in `width` when given. */
function textAt(text, x, y, { font, width } = {}) {
  const element = el("span", { class: width ? "centred" : null }, text);
  if (font) element.dataset.font = font;
  return place(element, x, y - TEXT_DROP, width);
}

/** Mission names from campaign.txt, indexed by mission number. */
async function loadMissionNames(gameFolder) {
  const bytes = await gameFolder.tryReadBytes("campaign.txt");
  return bytes ? parseCampaign(bytes).missionNames : [];
}

export const highScoresScreen = {
  name: "high-scores",

  /**
   * Draws the table like HighScoresDrawBackground: a full-screen panel of 40 x 30 blocks on black, the
   * title, the column headings, the rows in the small font on an inner panel of 34 x 22 blocks at
   * (32, 96), the scrollbar at its right and "Right-click to continue" at the bottom.
   */
  async mount(root, context) {
    const { texts, gameFolder } = context;
    root.style.backgroundImage = "";
    const [scores, missionNames] = await Promise.all([loadScores(gameFolder), loadMissionNames(gameFolder)]);
    const back = () => context.screens.show("front-menu");

    const rows = el("div", { class: "score-rows" });
    if (scores.length === 0) rows.append(textAt(texts.get(...Text.Empty), 0, TEXT_DROP, { font: "Green" }));
    for (const record of scores) {
      const cells = [
        missionNames[record.slot] ?? String(record.slot),
        `${texts.get(...Text.HouseOf)} ${record.name}`,
        texts.get(DIFFICULTY_GROUP, record.difficulty + 1),
        // The score has a blank prefix like every number the game draws.
        ` ${record.score} `,
      ];
      rows.append(el("div", {}, cells.map((text, column) => textAt(text, CELL_X[column] - CELL_X[0], TEXT_DROP - SMALL_FONT_RISE, { font: "Small" }))));
    }
    const scroller = { element: rows };
    const scrollbar = await listScrollbar(context, scroller, {
      up: { x: 576, y: 96 },
      down: { x: 576, y: 424 },
      track: { x: 579, y: 123, widthBlocks: 2, heightBlocks: 19 },
      thumb: { x: 584, y: 130 },
      travel: 257,
      rows: VISIBLE_ROWS,
    });

    render(
      root,
      el(
        "div",
        { class: "native-frame high-scores" },
        place(el("div", { class: "panel" }), 0, 0, 640, 480),
        place(el("div", { class: "inner-panel" }), 32, 96, 544, 352),
        place(el("h1", {}, texts.get(...Text.Title)), 20, 26, 608),
        Text.Columns.map((id, column) => textAt(texts.get(...id), HEADING_X[column], 80)),
        place(rows, CELL_X[0], FIRST_ROW_Y, 512, VISIBLE_ROWS * 16),
        scrollbar,
        textAt(texts.get(...CONTINUE_TEXT), 20, 452, { width: 608 }),
      ),
    );
    context.screens.setBack(back);
  },

};
