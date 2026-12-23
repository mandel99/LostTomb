/**
 * Ratings advisor page (RatingsAdvisorDrawLive in RatingsAdvisorLive.c): population and house goals, the
 * four rating columns over the advisor background with their goals, and the explanation of the selected
 * rating in the panel below.
 */
import { el, hold, place } from "../../dom.js";
import { houseCountAtLevel, monumentResourcesComplete } from "../../../sim/missionEnd.js";
import { tagImageUrl } from "../../uiTextures.js";
import { panel, innerPanel, border, sprite, text, centred, multiline, gameText, runText, penLine } from "../advisorPage.js";

/** Text group of the page and the house level names. */
const TEXTS = 53;
const HOUSE_NAMES = 29;
const HOUSE_NAME_FIRST = 40;
/** Image tags: the advisor portraits, the page background and the rating column pieces. */
const ImageTag = Object.freeze({ Portraits: 397, Background: 2, Column: 458 });
const PORTRAIT = 3;
/** Rating columns: their step, box and column positions. */
const COLUMN_STEP = 120;
const BOX_LEFT = 80;
const BOX_TOP = 294;
const BOX_WIDTH = 120;
const BOX_HEIGHT = 66;
/** The rating button of each column (the page button rows, RatingsChoiceAction). */
const BUTTON_TOP = 286;
/** Column of the monument rating, whose goal also needs the monument's provisions. */
const MONUMENT_COLUMN = 2;
const COLUMN_LEFT = 110;
const COLUMN_BOTTOM = 274;
const COLUMN_MAX = 100;
/** Rating kinds in column order with their text entries (TEXTS entry index + 1). */
const RATINGS = Object.freeze(["cultureRating", "prosperityRating", "monumentRating", "kingdomRating"]);
const GOAL_KEYS = Object.freeze(["culture", "prosperity", "monument", "kingdom"]);
/** A rating above this explains itself with the "perfect" message. */
const PERFECT_RATING = 90;

/**
 * A rating column (SpriteColumnDraw): the base, one row of the middle piece per 2/3 point and the cap
 * when the goal is reached, standing on (x, bottom).
 */
async function ratingColumn(context, x, bottom, length, cap) {
  const [baseUrl, middleUrl, capUrl] = await Promise.all([0, 1, 2].map((step) => tagImageUrl(context, ImageTag.Column, step)));
  const [base, piece, top] = await Promise.all([baseUrl, middleUrl, capUrl].map(async (url) => {
    const image = new Image();
    image.src = url ?? "";
    await image.decode().catch(() => {});
    return image;
  }));
  const sizes = [base.naturalHeight, top.naturalHeight];
  const rows = Math.trunc(length / 2) + length;
  const baseTop = bottom - sizes[0];
  const nodes = [place(el("img", { alt: "", class: "advisor-sprite", src: baseUrl ?? "" }), x, baseTop)];
  const middle = place(el("div", { class: "advisor-column" }), x + 15, baseTop - rows, undefined, rows);
  middle.style.setProperty("--piece", `url("${middleUrl}")`);
  middle.style.setProperty("--w", piece.naturalWidth);
  nodes.push(middle);
  if (cap) nodes.push(place(el("img", { alt: "", class: "advisor-sprite", src: capUrl ?? "" }), x - 2, baseTop - rows - sizes[1]));
  return nodes;
}

/** Message of the selected rating: [title entry, detail entry, message entry, centred] (switch at 004F770C). */
function explanation(city) {
  switch (city.selectedRating ?? 0) {
    case 1: return [1, -1, city.cultureRating > PERFECT_RATING ? 65 : (city.cultureExplanation ?? 0) + 9, false];
    case 2: {
      if (city.prosperityRating > PERFECT_RATING) return [2, -1, 66, false];
      const reason = city.prosperityExplanation ?? 0;
      return [2, (city.prosperityTrend ?? 0) + 20, reason ? reason + 20 : -1, false];
    }
    case 3: return [3, -1, city.monumentRating > PERFECT_RATING ? 67 : (city.monumentRatingReset ?? 0) + 55, false];
    case 4: return [4, -1, city.kingdomRating > PERFECT_RATING ? 68 : (city.kingdomExplanation ?? 0) + 32, false];
    default: return [-1, -1, 8, true];
  }
}

/**
 * Draws the ratings page. `data.state` holds the player's city record and the buildings, `data.info` the scenario
 * info with its goals; `data.selectRating(index)` selects the rating of a clicked column (1 to 4).
 * @param {object} context game context
 * @param {object} data page data
 * @returns {Promise<Array>} the page nodes
 */
export async function ratingsPage(context, data) {
  const city = data.state?.city ?? {};
  const info = data.info ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const run = (entry) => ({ text: runText(context, TEXTS, entry) });
  const nodes = [
    panel(0, 0, 40, 27),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(60, 12, t(0), "Title"),
    penLine(context, 280, 17, [run(6), { number: city.population ?? 0 }], "Black"),
  ];
  const kingdomFixed = info.kingdomFixed ?? 0;
  if (info.population?.enabled && kingdomFixed === 0) nodes.push(penLine(context, 280, 34, [{ number: info.population.value }, run(5)], "Black"));
  if (info.houses?.count && kingdomFixed === 0) {
    const houses = data.state?.buildings ? houseCountAtLevel(data.state, info.houses.level) : 0;
    nodes.push(penLine(context, 430, 17, [{ text: runText(context, HOUSE_NAMES, info.houses.level + HOUSE_NAME_FIRST) }, { number: houses }], "Black"));
    nodes.push(penLine(context, 430, 34, [{ number: info.houses.count }, run(5)], "Black"));
  }
  nodes.push(sprite(context, ImageTag.Background, 0, 60, 48));
  for (const [index, key] of RATINGS.entries()) {
    const x = BOX_LEFT + COLUMN_STEP * index;
    const value = city[key] ?? 0;
    const goal = info.goals?.[GOAL_KEYS[index]] ?? { enabled: false, value: 0 };
    // The rating button holds the box, which lights while the pointer is over it.
    const frame = border(x, BOX_TOP - 8, BOX_WIDTH, BOX_HEIGHT);
    const button = el("button", { type: "button", class: "plain", onclick: () => data.selectRating?.(index + 1) });
    button.addEventListener("pointerenter", () => frame.classList.add("focused"));
    button.addEventListener("pointerleave", () => frame.classList.remove("focused"));
    nodes.push(hold(place(button, x, BUTTON_TOP, BOX_WIDTH, BOX_HEIGHT), frame,
      centred(x, BOX_TOP, BOX_WIDTH, t(index + 1)),
      centred(x, BOX_TOP + 15, BOX_WIDTH - 10, `@${value}$`, "Title"),
      ...await penLine(context, x + 5, BOX_TOP + 40, [{ number: goal.enabled ? goal.value : 0, suffix: "" }, run(5)], "Black")));
    // The column is capped once the goal is met (the monument goal also needs its resources).
    const cap = (!goal.enabled || value >= goal.value)
      && (index !== MONUMENT_COLUMN || !data.state?.scenarioMetadata || monumentResourcesComplete(data.state));
    nodes.push(ratingColumn(context, COLUMN_LEFT + COLUMN_STEP * index, COLUMN_BOTTOM, Math.max(0, Math.min(COLUMN_MAX, value)), cap));
  }
  nodes.push(innerPanel(64, 356, 32, 4));
  const [title, detail, message, centre] = explanation(city);
  if (title >= 0) nodes.push(penLine(context, 72, 359, [run(title), ...(detail >= 0 ? [run(detail)] : [])], "White"));
  if (message >= 0) {
    nodes.push(centre ? centred(72, 380, 496, t(message), "White") : multiline(72, 374, 496, t(message), "White"));
  }
  return nodes;
}
