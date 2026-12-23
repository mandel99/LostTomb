/**
 * Summary (Chief) advisor page (CitySummaryDrawLive in game/ui/CitySummaryLive.c): twelve rows, each with a heading and
 * a message about the city, and a thirteenth line with the flood timing. A click on a row opens its advice
 * (AdvisorOpenSummaryAdvice, CitySummaryAdviceLive), drawn over the page by helpPanels.js.
 */
import { panel, innerPanel, sprite, text, gameText, penLine, runText } from "../advisorPage.js";
import { el, hold, place } from "../../dom.js";
import { cityFoodSupply } from "../../../sim/foodSupply.js";
import { floodQuality, hasOsirisComplex } from "../../../sim/flood.js";
import { invasionRunning } from "../../../sim/constructionWarnings.js";
import { isPendingRequest, RequestState, RequestItem } from "../../../sim/requests.js";
import { EventType } from "../../../sim/events.js";

/** Text group of the page, the messages and the advice share it; group 8 holds the unit words. */
const TEXTS = 61;
const UNIT_TEXTS = 8;
/** Image tags: the advisor portraits (portrait offset 11) and the bullet beside each row. */
const ImageTag = Object.freeze({ Portraits: 397, Bullet: 427 });
const PORTRAIT = 11;
const BULLET = 0;
/** Row records (the 13 native summary rows): x 60, the first at y 66, 20 pixels apart, 528 wide and 20 high. */
const ROW_COUNT = 12;
const ROW_LEFT = 60;
const ROW_TOP = 66;
const ROW_STEP = 20;
const ROW_WIDTH = 528;
const ROW_HEIGHT = 20;
/** Bullets beside the rows (y 67 + 20 * row at x 40). */
const BULLET_LEFT = 40;
const BULLET_TOP = 67;
/** Messages start 140 pixels right of the row (the pen of Dx). */
const MESSAGE_OFFSET = 140;
/** Fonts: good (FontAlternate), normal (FontHeading), bad (FontHighlight), the footer (FontNormal) and the title. */
const Font = Object.freeze({ Good: "Green", Normal: "White", Bad: "Red", Footer: "Black", Title: "Title" });
/** Number suffixes of the page (suffixSpace, percentText and moneySuffixText). */
const Suffix = Object.freeze({ Number: " ", Percent: "%", Money: "Db" });
/** Low mood causes (game/city/MoodCauseIds.h). */
const LowMoodCause = Object.freeze({ None: 0, Food: 1, Jobs: 2, Taxes: 3, Wages: 4, Slums: 5 });
/** Advisor ids of the advice buttons (game/ui/AdvisorIds.h). */
export const AdviceAdvisor = Object.freeze({
  None: 0, Labor: 1, Military: 2, Political: 4, Population: 7, Health: 8, Religion: 11, Finance: 12,
});

/** Signed 32-bit product (Mul). */
const mul = (a, b) => Math.imul(a, b);
/** Signed 32-bit sum (Add). */
const add = (a, b) => (a + b) | 0;
/** Truncated quotient, or null for the native divide fault (Divide). */
const divide = (a, b) => (b === 0 || (a === -2147483648 && b === -1) ? null : Math.trunc(a / b));

/**
 * Top of summary row `row` (1-based, the native row record's y).
 * @param {number} row row number 1..13
 * @returns {number} the y position of the row
 */
export function rowTop(row) {
  return ROW_TOP + ROW_STEP * (row - 1);
}

/**
 * Active requests in table order (ScenarioRequestNextActive): each found event gets its table index as id.
 * @param {object} state city state with scenarioEvents
 * @returns {object[]} the active request events
 */
function activeRequests(state) {
  const found = [];
  (state.scenarioEvents ?? []).forEach((event, index) => {
    if (event.type === EventType.request && event.isActive !== 0) {
      event.id = index;
      found.push(event);
    }
  });
  return found;
}

/**
 * Flood quality class of the season ((FloodManagerGetFloodQuality + 19) / 20).
 * @param {object} state city state with flood
 * @returns {number} the class 0..5
 */
function floodClass(state) {
  const settings = state.flood?.settings;
  const quality = settings ? floodQuality(settings, hasOsirisComplex(state)) : 0;
  return Math.trunc(add(quality, 19) / 20);
}

/**
 * Message lines of the page (CitySummaryDrawLive): per row its runs drawn from 140 pixels right of the row and their
 * font. A divide fault stops the native draw, so the rows after it are missing.
 * @param {object} state city state with city, scenario events, flood and kingdomSuppliesGrain
 * @returns {Array<{row: number, font: string, runs: object[]}>} the lines in drawing order
 */
export function summaryLines(state) {
  const city = state.city ?? {};
  const lines = [];
  const msg = (entry) => ({ text: { group: TEXTS, entry } });
  const line = (row, font, ...runs) => lines.push({ row, font, runs });
  let a; let b; let v; let e; let f;

  a = city.happiness ?? 0;
  if (a <= 0) {
    b = city.sentimentLowMoodCause ?? 0;
    line(1, Font.Bad, msg(20), ...(b ? [msg(add(b, 32))] : []));
  } else if (a >= 100) {
    line(1, Font.Good, msg(31));
  } else {
    f = a < 30 ? Font.Bad : a < 50 ? Font.Normal : Font.Good;
    b = city.sentimentLowMoodCause ?? 0;
    line(1, f, msg(Math.trunc(a / 10) + 21), ...(a < 50 && b !== LowMoodCause.None ? [msg(add(b, 31))] : []));
  }

  a = city.migrationState ?? 0;
  f = Font.Good;
  const room = (city.refusedImmigrantsToday ?? 0) === 0 && (city.roomInHouses ?? 0) > 0;
  if (a === 0) {
    if (add(city.kingdomSoldiersPresent ?? 0, city.enemiesInCity ?? 0) > 3) { e = 43; f = Font.Bad; }
    else if ((city.migrationNewcomers ?? 0) >= 5) e = 44;
    else if (room) {
      if ((city.migrationPercentage ?? 0) >= 80) e = 44;
      else { e = add(city.migrationReason ?? 0, 46); f = Font.Bad; }
    } else { e = 45; f = Font.Bad; }
  } else if (a === 1) {
    e = room ? add(city.migrationReason ?? 0, 53) : 52;
    f = Font.Bad;
  } else e = 59;
  line(2, f, msg(e));

  a = city.unemploymentRate ?? 0;
  b = city.laborUnfilled ?? 0;
  f = Font.Good;
  if (a <= 5 && b <= LowMoodCause.Slums) line(3, f, msg(84));
  else {
    if (a > 17) { e = 76; f = Font.Bad; } else if (a > 10) { e = 77; f = Font.Normal; } else if (a > 5) e = 78;
    else if (a > 0) e = 79; else if (b > 20) { e = 80; f = Font.Bad; } else if (b > 10) { e = 81; f = Font.Normal; } else e = 82;
    const runs = [msg(e)];
    if (a > 0) runs.push({ number: a, suffix: Suffix.Percent });
    else if (b > 0) runs.push({ number: b, suffix: Suffix.Number }, { text: { group: UNIT_TEXTS, entry: 13 } });
    line(3, f, ...runs);
  }

  if ((state.kingdomSuppliesGrain ?? 0) !== 0) line(4, Font.Good, msg(94));
  else if ((city.foodMonths | 0) <= 0) line(4, Font.Bad, msg(95));
  else {
    v = divide(mul(city.foodStoredTotal | 0, 100), city.foodMonthlyNeed ?? 0);
    if (v === null) return lines;
    if (v < 50) line(4, Font.Normal, msg(96));
    else line(4, Font.Good, msg(98), { number: city.foodMonths | 0, suffix: Suffix.Number }, { text: { group: UNIT_TEXTS, entry: 5 } });
  }

  f = Font.Good;
  e = 18;
  if ((city.population ?? 0) !== 0) {
    v = divide(mul(cityFoodSupply(state), 100), city.population);
    if (v === null) return lines;
    if (v > 150) e = 13; else if (v > 110) e = 14; else if (v > 95) e = 15; else if (v > 85) e = 16;
    else if (v > 70) { e = 17; f = Font.Normal; } else f = Font.Bad;
  } else f = Font.Bad;
  line(5, f, msg(e));

  a = city.healthRating ?? 0;
  line(6, a < 20 ? Font.Bad : a < 30 ? Font.Normal : Font.Good, msg(add(Math.trunc(a / 10), 103)));

  const moods = city.godMoods ?? [];
  let low = 0; let high = 0; let minimum = 100;
  for (let i = 0; i < 5; i += 1) { const mood = moods[i] ?? 0; if (mood < 30) low += 1; if (mood < minimum) minimum = mood; }
  for (let i = 0; i < 5; i += 1) if ((moods[i] ?? 0) > 70) high += 1;
  f = Font.Good;
  if (low) { e = 125 + 2 * (4 - Math.min(low, 4)); if (minimum < 20) { e += 1; f = Font.Normal; } }
  else e = 133 + Math.min(high, 4);
  line(7, f, msg(e));

  v = -1;
  f = Font.Good;
  const uncollected = city.taxesUncollected ?? [0, 0];
  const collected = city.taxesCollected ?? [0, 0];
  a = add(uncollected[1] | 0, uncollected[0] | 0);
  b = LowMoodCause.Food;
  if (a !== 0) { b = divide(add(collected[1] | 0, collected[0] | 0), a); if (b === null) return lines; }
  if (b < LowMoodCause.Food) { e = 151; f = Font.Normal; }
  else {
    a = city.treasury ?? 0;
    b = city.treasuryCopy ?? 0;
    if (a > b) { e = 152; v = (a - b) | 0; } else if (a < b) { e = 154; v = (b - a) | 0; f = Font.Normal; } else e = 153;
  }
  line(8, f, msg(e), ...(v !== -1 ? [{ number: v, suffix: Suffix.Money }] : []));

  v = -1;
  a = city.crimeLevel ?? 0;
  f = Font.Good;
  if (a >= 10) { e = 159; f = Font.Bad; v = city.criminals ?? 0; } else if (a === 0) e = 163;
  else { v = city.criminals ?? 0; if (a < 2) e = 162; else if (a < 5) e = 161; else { e = 160; f = Font.Normal; } }
  line(9, f, msg(e), ...(v !== -1 ? [{ number: v, suffix: Suffix.Number }, msg(164)] : []));

  const requests = activeRequests(state);
  let active = false; let waiting = false; let arrived = false;
  for (const request of requests) {
    if (request.itemRuntimeValue !== RequestItem.troops) continue;
    if (isPendingRequest(request)) active = true;
    if (request.state === RequestState.received) waiting = true;
    if (request.state === RequestState.troopsReturn || request.state === RequestState.troopsReturnTooLate) arrived = true;
  }
  f = Font.Good;
  if (city.kingdomSoldiersPresent) { e = 174; f = Font.Bad; } else if (city.enemiesInCity) { e = 173; f = Font.Bad; }
  else if (invasionRunning(state)) { e = 172; f = Font.Bad; } else if (arrived || waiting) e = 176; else if (active) e = 175;
  else e = (city.soldiers ?? 0) >= 0 ? 171 : 170;
  line(10, f, msg(e));

  a = 0;
  for (const request of requests) {
    if (!isPendingRequest(request)) continue;
    if (a >= 5) break;
    if (request.itemRuntimeValue !== 0) a += 1;
  }
  line(11, Font.Good, msg(a === 0 ? 187 : a <= 2 ? 186 : a <= 4 ? 185 : 184));

  v = floodClass(state);
  line(12, v === 0 ? Font.Bad : v === 1 ? Font.Normal : Font.Good, msg(add(v, 192)));
  if (v !== 0) {
    const month = state.flood?.settings?.initialSeason ?? 0;
    line(13, Font.Good, msg(add(add(Math.trunc((month % 30) / 15), 194), mul(state.flood?.seasonMonth ?? 0, 2))));
  }
  return lines;
}

/**
 * Whether a click on a summary row opens its advice (AdvisorOpenSummaryAdvice): the happiness row stays closed at full
 * happiness, the migration row while migration is stopped by more than three soldiers and enemies.
 * @param {object} city the player record
 * @param {number} row row index 0..11 (the button parameter)
 * @returns {boolean} true when the advice window opens
 */
export function canOpenSummaryAdvice(city, row) {
  if (row === 1) return !((city.migrationState ?? 0) === 0 && add(city.kingdomSoldiersPresent ?? 0, city.enemiesInCity ?? 0) > 3);
  if (row === 0) return (city.happiness ?? 0) !== 100;
  return true;
}

/**
 * Advice of a summary row (CitySummaryAdviceLive): the text entry of group 61 (-1 draws no panel) and the advisor whose
 * button the panel shows. Null for the native divide fault, which draws nothing and leaves the advisor unchanged.
 * @param {object} state city state with city, scenario events and flood
 * @param {number} row row index 0..11
 * @returns {{entry: number, advisor: number} | null} the advice
 */
export function summaryAdvice(state, row) {
  const city = state.city ?? {};
  const A = AdviceAdvisor;
  let e = -1; let adv = A.None; let v; let w;
  switch (row) {
    case 0:
      switch (city.sentimentLowMoodCause ?? 0) {
        case LowMoodCause.Food: case LowMoodCause.Slums: adv = A.Population; break;
        case LowMoodCause.Jobs: case LowMoodCause.Wages: adv = A.Labor; break;
        case LowMoodCause.Taxes: adv = A.Finance; break;
        default: break;
      }
      if ((city.happiness ?? 0) < 50) e = add(city.sentimentLowMoodCause ?? 0, 37);
      else if ((city.happiness ?? 0) < 100) { e = 42; adv = A.None; }
      break;
    case 1: {
      e = city.migrationReason ?? 0;
      if (e === LowMoodCause.None || e === LowMoodCause.Food) adv = A.Labor;
      else if (e === LowMoodCause.Jobs || e === LowMoodCause.Taxes) adv = A.Population;
      const room = (city.refusedImmigrantsToday ?? 0) === 0 && (city.roomInHouses ?? 0) > 0;
      if ((city.migrationState ?? 0) === 1) {
        if (add(city.kingdomSoldiersPresent ?? 0, city.enemiesInCity ?? 0) < 4) {
          if ((city.migrationNewcomers ?? 0) < 5) {
            if (room) {
              if ((city.migrationPercentage ?? 0) < 80) e = add(e, 61); else { e = 68; adv = A.None; }
            } else { e = 60; adv = A.Population; }
          } else { e = 68; adv = A.None; }
        } else e = -1;
      } else if ((city.migrationState ?? 0) === 0) {
        if (room) e = add(e, 70); else { adv = A.Population; e = 69; }
      } else { e = 67; adv = A.None; }
      break;
    }
    case 2:
      adv = A.Labor;
      v = city.unemploymentRate ?? 0;
      w = city.laborUnfilled ?? 0;
      if (v >= 18) e = 85; else if (v >= 11) e = 86; else if (v >= 6) e = 87; else if (v >= 1) e = 88;
      else if (w >= 21) e = 89; else if (w >= 11) e = 90; else if (w >= 6) e = 91; else if (w > 0) e = 92;
      if (v < 6 && w < 6) e = 93;
      break;
    case 3:
      adv = A.Population;
      if ((city.foodMonths | 0) < 1) e = 99;
      else {
        v = divide(mul(city.foodStoredTotal | 0, 100), city.foodMonthlyNeed ?? 0);
        if (v === null) return null;
        e = v < 50 ? 100 : 101 + ((city.foodMonths | 0) > 0 ? 1 : 0);
      }
      break;
    case 4:
      adv = A.Population;
      if ((city.population ?? 0) === 0) e = 212;
      else {
        v = divide(mul(cityFoodSupply(state), 100), city.population);
        if (v === null) return null;
        e = v > 150 ? 217 : v > 110 ? 216 : v > 95 ? 215 : v > 85 ? 214 : v >= 71 ? 213 : 212;
      }
      break;
    case 5:
      adv = A.Health;
      e = add(Math.trunc((city.healthRating ?? 0) / 10), 114);
      break;
    case 6: {
      let low = 0; let high = 0; let least = 100;
      adv = A.Religion;
      const moods = city.godMoods ?? [];
      for (let i = 0; i < 5; i += 1) { const mood = moods[i] ?? 0; if (mood < 40) low += 1; if (mood < least) least = mood; }
      for (let i = 0; i < 5; i += 1) if ((moods[i] ?? 0) > 60) high += 1;
      const worst = least < 20 ? 1 : 0;
      if (low === 0) { if (high === 0) e = 146; else if (high === 1) e = 147; else if (high === 2) e = 148; }
      else if (low < 4) { if (low === 3) e = 140 + worst; else if (low === 2) e = 142 + worst; else e = 144 + worst; }
      else e = 138 + worst;
      break;
    }
    case 7: {
      const uncollected = city.taxesUncollected ?? [0, 0];
      const collected = city.taxesCollected ?? [0, 0];
      const d = add(uncollected[1] | 0, uncollected[0] | 0);
      adv = A.Finance;
      v = 0;
      if (d !== 0) { v = divide(add(collected[1] | 0, collected[0] | 0), d); if (v === null) return null; }
      if (d === 0 || v > 0) {
        const treasury = city.treasury ?? 0;
        const copy = city.treasuryCopy ?? 0;
        e = copy < treasury ? 156 : 157 + (treasury < copy ? 1 : 0);
      } else e = 155;
      break;
    }
    case 8:
      adv = A.Finance;
      v = city.crimeLevel ?? 0;
      if (v >= 10) e = 165; else if (v === 0) e = 169; else if (v < 2) e = 168; else e = 166 + (v < 5 ? 1 : 0);
      break;
    case 9: {
      let war = false; let threat = false; let enabled = false;
      for (const request of activeRequests(state)) {
        if (request.itemRuntimeValue !== RequestItem.troops) continue;
        if (isPendingRequest(request)) enabled = true;
        if (request.state === RequestState.received) threat = true;
        if (request.state === RequestState.troopsReturn || request.state === RequestState.troopsReturnTooLate) war = true;
      }
      adv = A.Military;
      if (city.kingdomSoldiersPresent) e = 181;
      else if (city.enemiesInCity) e = 180;
      else if (invasionRunning(state)) e = 179;
      else if (war || threat) e = 183;
      else if (enabled) e = 182;
      else e = 177 + ((city.soldiers ?? 0) >= 0 ? 1 : 0);
      break;
    }
    case 10: {
      let n = 0;
      for (const request of activeRequests(state)) {
        if (!isPendingRequest(request)) continue;
        if (n >= 5) break;
        if (request.itemRuntimeValue !== 0) n += 1;
      }
      adv = A.Political;
      e = n === 0 ? 191 : n <= 2 ? 190 : 188 + (n <= 4 ? 1 : 0);
      break;
    }
    case 11:
      adv = A.Population;
      e = add(floodClass(state), 198);
      break;
    default: break;
  }
  return { entry: e < 0 ? -1 : e, advisor: adv };
}

/**
 * Draws the summary page. `data.state.city` is the player record; `data.summaryAdvice` opens a row's advice.
 * @param {object} context the port context with the texts and fonts
 * @param {object} data the page data `{ state, summaryAdvice }`
 * @returns {Promise<object[]>} the page nodes
 */
export async function summaryPage(context, data) {
  const state = data.state ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(0, 0, 40, 24),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(60, 12, t(0), Font.Title),
    text(60, 350, t(218), Font.Footer),
    innerPanel(32, 60, 36, 17),
  ];
  /** Texts of each row (line 1 is row 0), held by the row button. */
  const rowTexts = Array.from({ length: ROW_COUNT }, (_, row) => [text(ROW_LEFT, rowTop(row + 1), t(row + 1), Font.Normal)]);
  for (let row = 0; row < ROW_COUNT; row += 1) {
    nodes.push(await sprite(context, ImageTag.Bullet, BULLET, BULLET_LEFT, BULLET_TOP + ROW_STEP * row));
  }
  for (const { row, font, runs } of summaryLines(state)) {
    const drawn = runs.map((run) => (run.text ? { text: runText(context, run.text.group, run.text.entry) } : run));
    const line = await penLine(context, ROW_LEFT + MESSAGE_OFFSET, rowTop(row), drawn, font);
    if (rowTexts[row - 1]) rowTexts[row - 1].push(...line);
    else nodes.push(...line);
  }
  /* The rows open their advice (native SummaryRowAction rows: 60..588 by 66 + 20 * row .. 86 + 20 * row). */
  for (let row = 0; row < ROW_COUNT; row += 1) {
    nodes.push(hold(place(el("button", { type: "button", class: "plain", "aria-label": t(row + 1), onclick: () => data.summaryAdvice?.(row) }),
      ROW_LEFT, rowTop(row + 1), ROW_WIDTH, ROW_HEIGHT), ...rowTexts[row]));
  }
  return nodes;
}
