/**
 * Population advisor page (PopulationAdvisorDrawLive in PopulationAdvisorLive.c): the population graphs for
 * the selected graph mode, the food supply ratio, the room in houses and the migration report.
 */
import { el, place } from "../../dom.js";
import { panel, innerPanel, border, sprite, text, centred, multiline, gameText } from "../advisorPage.js";

/** Text groups: the page (55) and the amount group (8) and the migration detail group (61). */
const TEXTS = 55;
const AMOUNT_TEXTS = 8;
const DETAIL_TEXTS = 61;
/** Image tags: the advisor portraits, the festival graph background and the advisor bullet. */
const ImageTag = Object.freeze({ Portraits: 397, GraphBackground: 21, Bullet: 427 });
const PORTRAIT_OFFSET = 5;
const GRAPH_BACKGROUND_OFFSET = 14;
/** Height of a large graph; its bars rise from the bottom edge at y + GRAPH_HEIGHT. */
const GRAPH_HEIGHT = 200;
/** Small graphs are 50 pixels high with the baseline at their bottom edge. */
const SMALL_HEIGHT = 50;
/** Bullet rows and the migration lines of the page. */
const BULLET_Y = Object.freeze([310, 344, 362, 380, 398]);
const FOOD_LINE_Y = 308;
const FOOD_DETAIL_Y = 324;
const GRANARY_Y = 342;
const ROOM_Y = 360;
const MIGRATION_TITLE_Y = 378;
const MIGRATION_DETAIL_Y = 396;
/** Scale steps and their limits of the population graph (PopulationGraphScale in AgeCounts.c). */
const SCALES = Object.freeze([100, 200, 400, 800, 1600, 3200, 6400, 12800, 25600, 51200]);
const SCALE_LIMITS = Object.freeze([101, 201, 401, 801, 1601, 3201, 6401, 12801, 25601]);
/** Caption entries of the three graphs per mode: main, upper and lower caption. */
const CAPTIONS = Object.freeze([
  [6, 4, 5], [6, 5, 4], [7, 3, 5], [7, 5, 3], [8, 3, 4], [8, 4, 3],
]);
/** Drawing order of each mode: kind 0 history, kind 1 age buckets, kind 2 census tiers. */
const GRAPH_ORDER = Object.freeze([
  [0, 1, 2], [0, 2, 1], [1, 0, 2], [1, 2, 0], [2, 0, 1], [2, 1, 0],
]);
/** Food supply entries by ratio (the switch in PopulationAdvisorDrawLive). */
const FOOD_ENTRIES = Object.freeze({ high: 51, good: 48, fair: 45, low: 42, poor: 39, none: 36 });
/** Migration detail entries by migration reason (MigrationDetail). */
const REASON_ENTRIES = Object.freeze([21, 22, 23, 24, 32, 33]);

/**
 * Scale of a population graph whose largest value is `maximum` (PopulationGraphScale): the scale label
 * and the right shift that brings the values into the graph height.
 */
export function populationGraphScale(maximum) {
  let index = 0;
  while (index < SCALE_LIMITS.length && maximum >= SCALE_LIMITS[index]) index += 1;
  return { scale: SCALES[index], shift: index - 1 };
}

/**
 * Height of one large-graph bar: the value shifted right by `shift`, doubled when the shift is -1 as the
 * native code does for the smallest scale. Values at or below zero draw nothing.
 */
export function graphBarHeight(value, shift) {
  if (value <= 0) return 0;
  return shift === -1 ? value * 2 : value >> shift;
}

/**
 * Index of the food supply entry for `ratio`, the food supply in percent of the population: above 150 is
 * the highest entry, below 70 the lowest (the switch in PopulationAdvisorDrawLive).
 */
export function foodRatioEntry(ratio) {
  if (ratio > 150) return FOOD_ENTRIES.high;
  if (ratio > 110) return FOOD_ENTRIES.good;
  if (ratio > 95) return FOOD_ENTRIES.fair;
  if (ratio > 85) return FOOD_ENTRIES.low;
  if (ratio > 70) return FOOD_ENTRIES.poor;
  return FOOD_ENTRIES.none;
}

/**
 * Font of the food supply line for `ratio`: heading for the middle band (70 to 85), red at 70 and below
 * (the switch in PopulationAdvisorDrawLive), green above.
 */
export function foodFont(ratio) {
  if (ratio > 85) return "Green";
  if (ratio > 70) return "Heading";
  return "Red";
}

/** Values of a graph: the 100 age buckets (peopleAtAge) or the 20 census tiers (tierPopulation). */
function graphValues(city, census) {
  const source = census ? city.tierPopulation ?? [] : city.peopleAtAge ?? [];
  return Array.from({ length: census ? 20 : 100 }, (_, index) => source[index] ?? 0);
}

/**
 * A large graph at (x, y): bars rising from the bottom edge, the scale labels at its left and, for the age
 * graph, the age numbers below; the census graph gets its two captions (AdvisorGraphsLive.c Graph).
 * Returns the nodes and the shift used, which the small graphs of the same mode reuse.
 */
function largeGraph(values, census, x, y, t) {
  const max = values.reduce((top, value) => Math.max(top, value), 0);
  const { scale, shift } = populationGraphScale(max);
  const barWidth = census ? 20 : 4;
  const canvas = el("canvas", { class: "advisor-graph", width: values.length * barWidth, height: GRAPH_HEIGHT });
  const drawing = canvas.getContext?.("2d");
  values.forEach((value, index) => {
    const height = graphBarHeight(value, shift);
    if (height > 0 && drawing) drawing.fillRect(index * barWidth, GRAPH_HEIGHT - height, barWidth - 1, height);
  });
  const nodes = [
    place(canvas, x, y, values.length * barWidth, GRAPH_HEIGHT),
    centred(x - 66, y - 3, 60, String(scale)),
    centred(x - 66, y + 96, 60, String(Math.trunc(scale / 2))),
    centred(x - 66, y + 196, 60, "0"),
  ];
  if (census) {
    nodes.push(centred(x - 80, y + 210, 200, t(9)), centred(x + 280, y + 210, 200, t(10)));
  } else {
    for (let step = 0; step <= 100; step += 10) nodes.push(centred(x - 22 + 4 * step, y + 210, 40, String(step)));
  }
  return { nodes, shift };
}

/**
 * A small graph at (x, y): thin bars above the baseline at the large graph's shift plus two, drawn as lines
 * for the age graph and as 5-pixel bars for the census graph (AdvisorGraphsLive.c, non-large branch).
 */
function smallGraph(values, census, x, y, shift) {
  const step = census ? 5 : 1;
  const canvas = el("canvas", { class: "advisor-graph small", width: values.length * step, height: SMALL_HEIGHT });
  const drawing = canvas.getContext?.("2d");
  values.forEach((value, index) => {
    const height = value > 0 ? value >> (shift + 2) : 0;
    if (height > 0 && drawing) drawing.fillRect(index * step, SMALL_HEIGHT - height, census ? 4 : 1, height + 1);
  });
  return place(canvas, x, y, values.length * step, SMALL_HEIGHT);
}

/**
 * The three graphs of a graph mode: the large graph at (64, 64) first, then the two small graphs on the
 * right. The history kind (0) has no data in this port, so its graph is left out.
 */
function modeGraphs(city, mode, t) {
  const order = GRAPH_ORDER[mode];
  const kindValues = (kind) => (kind === 0 ? null : graphValues(city, kind === 2));
  const large = largeGraph(kindValues(order[0]) ?? [], order[0] === 2, 64, 64, t);
  const nodes = kindValues(order[0]) ? large.nodes : [];
  if (kindValues(order[1])) nodes.push(smallGraph(kindValues(order[1]), order[1] === 2, 505, 63, large.shift));
  if (kindValues(order[2])) nodes.push(smallGraph(kindValues(order[2]), order[2] === 2, 505, 163, large.shift));
  return nodes;
}

/**
 * Migration report lines (the migration switch in PopulationAdvisorDrawLive). Returns nodes.
 */
function migrationReport(context, city, t) {
  const state = city.migrationState ?? 0;
  const newcomers = city.migrationNewcomers ?? 0;
  const reason = city.migrationReason ?? 0;
  const detail = () => {
    const entry = REASON_ENTRIES[reason];
    return entry === undefined ? [] : [text(75, MIGRATION_DETAIL_Y, t(entry), "Heading")];
  };
  if (state === 2 || state === 3) {
    return [multiline(75, MIGRATION_TITLE_Y, 496, t(state === 2 ? 30 : 31), "Heading")];
  }
  if (state === 1) return [text(75, MIGRATION_TITLE_Y, t(26), "Heading"), ...detail()];
  if ((city.kingdomSoldiersPresent ?? 0) + (city.enemiesInCity ?? 0) > 3) {
    return [text(75, MIGRATION_TITLE_Y, t(26), "Heading"), text(75, MIGRATION_DETAIL_Y, gameText(context, DETAIL_TEXTS, 43), "Heading")];
  }
  if (newcomers > 4) {
    return [text(75, MIGRATION_TITLE_Y, t(25), "Heading"), text(75, MIGRATION_DETAIL_Y, [newcomers, " ", t(18)], "Heading")];
  }
  if ((city.refusedImmigrantsToday ?? 0) !== 0 || (city.roomInHouses ?? 0) < 1) {
    return [text(75, MIGRATION_TITLE_Y, t(25), "Heading"), text(75, MIGRATION_DETAIL_Y, t(20), "Heading")];
  }
  if ((city.migrationPercentage ?? 0) > 79) {
    return [
      text(75, MIGRATION_TITLE_Y, t(25), "Heading"),
      text(75, MIGRATION_DETAIL_Y, [newcomers, " ", t(newcomers === 1 ? 19 : 18)], "Heading"),
    ];
  }
  return [text(75, MIGRATION_TITLE_Y, t(26), "Heading"), ...detail()];
}

/**
 * Draws the population page. `data.state.city` is the player's city record, `data.info` the scenario info
 * and `data.graphMode` the selected graph mode (-1 when none). Missing city fields read as 0.
 */
export async function populationPage(context, data) {
  const city = data.state?.city ?? {};
  const info = data.info ?? {};
  const mode = data.graphMode ?? -1;
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(0, 0, 40, 27),
    sprite(context, ImageTag.Portraits, PORTRAIT_OFFSET, 10, 10),
  ];
  if (mode >= 0) nodes.push(text(60, 12, t(mode < 2 ? 0 : mode < 4 ? 1 : 2), "Title"));
  nodes.push(sprite(context, ImageTag.GraphBackground, GRAPH_BACKGROUND_OFFSET, 56, 60));
  nodes.push(border(501, 60, 106, 57), border(501, 160, 106, 57));
  if (mode >= 0 && mode < 6) {
    const [main, upper, lower] = CAPTIONS[mode];
    nodes.push(centred(60, 280, 400, t(main)), centred(504, 120, 100, t(upper)), centred(504, 220, 100, t(lower)));
    nodes.push(...modeGraphs(city, mode, t));
  }
  nodes.push(innerPanel(48, 305, 34, 7));
  for (const y of BULLET_Y) nodes.push(sprite(context, ImageTag.Bullet, 0, 56, y));

  const population = city.population ?? 0;
  const supply = city.foodSupply ?? 0;
  const ratio = population !== 0 ? Math.trunc((supply * 100) / population) : 0;
  let entry = foodRatioEntry(ratio);
  const delta = city.migrationPercentage ?? 0;
  if (delta < 0) entry += 1;
  else if (delta > 0) entry += 2;
  nodes.push(text(75, FOOD_LINE_Y, [t(34), supply, t(35)], "Green"));
  nodes.push(text(75, FOOD_DETAIL_Y, t(entry), foodFont(ratio)));

  if ((info.kingdomSuppliesGrain ?? 0) !== 0) {
    nodes.push(text(75, GRANARY_Y, t(11), "Heading"));
  } else {
    const months = city.foodMonths ?? 0;
    nodes.push(text(75, GRANARY_Y, [city.staffedGranaries ?? 0, " ", gameText(context, AMOUNT_TEXTS, 6)], "Heading"));
    if (months > 0) {
      nodes.push(text(75, GRANARY_Y, [t(12), " ", months, " ", gameText(context, AMOUNT_TEXTS, 4)], "Heading"));
    } else {
      const workers = city.foodStoredTotal ?? 0;
      const demand = city.foodMonthlyNeed ?? 0;
      const line = workers > Math.trunc(demand / 2) ? 13 : workers <= 0 ? 14 : 15;
      nodes.push(text(75, GRANARY_Y, t(line), "Heading"));
    }
  }
  nodes.push(text(75, ROOM_Y, [t(16), " ", city.roomInHouses ?? 0, " ", t(17)], "Heading"));
  nodes.push(...migrationReport(context, city, t));
  return nodes;
}
