/**
 * "Eternal Houses of Egypt" high-score table.
 * Original owners: game/ui/HighScores.c, HighScoreStoreLive.c (Save/highscore.jas).
 */
import { el, render, button } from "../dom.js";
import { CommonText } from "../popups.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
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

/** Reads the valid high-score records in their stored order (no sorting, as in the original). */
async function loadScores(gameFolder) {
  const bytes = await gameFolder.tryReadBytes(HIGH_SCORE_FILE);
  return bytes ? parseHighScores(bytes).filter((record) => record.valid) : [];
}

/** Mission names from campaign.txt, indexed by mission number. */
async function loadMissionNames(gameFolder) {
  const bytes = await gameFolder.tryReadBytes("campaign.txt");
  return bytes ? parseCampaign(bytes).missionNames : [];
}

export const highScoresScreen = {
  name: "high-scores",

  /** Shows the table; the button or a right click returns to the front menu. */
  async mount(root, context) {
    const { texts, gameFolder } = context;
    await setMenuBackground(root, context, MenuImage.FrontMenu);
    const [scores, missionNames] = await Promise.all([loadScores(gameFolder), loadMissionNames(gameFolder)]);
    const back = () => context.screens.show("front-menu");

    const table = scores.length
      ? el(
          "table",
          { class: "score-table" },
          el("thead", {}, el("tr", {}, Text.Columns.map((id) => el("th", {}, texts.get(...id))))),
          el(
            "tbody",
            {},
            scores.map((record) =>
              el(
                "tr",
                {},
                el("td", {}, missionNames[record.mission] ?? String(record.mission)),
                el("td", {}, `${texts.get(...Text.HouseOf)} ${record.name}`),
                el("td", {}, texts.get(DIFFICULTY_GROUP, record.difficulty + 1)),
                el("td", { class: "number" }, record.score.toLocaleString()),
              ),
            ),
          ),
        )
      : el("p", {}, texts.get(...Text.Empty));

    render(
      root,
      el("div", { class: "panel wide" }, el("h1", {}, texts.get(...Text.Title)), el("div", { class: "scroll" }, table), button(texts.get(...CommonText.Ok), back)),
    );
    root.oncontextmenu = (event) => (event.preventDefault(), back());
  },

  /** Removes the right-click handler. */
  unmount() {
    document.querySelector('[data-screen="high-scores"]').oncontextmenu = null;
  },
};
