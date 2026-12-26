/**
 * Population advisor page (PopulationAdvisorDrawLive in PopulationAdvisorLive.c): the population graphs for
 * the selected graph mode, the food supply ratio, the room in houses and the migration report.
 */
import { el, hold, place } from "../../dom.js";
import { panel, innerPanel, border, sprite, text, centred, centredNumber, multiline, gameText, runText, penLine } from "../advisorPage.js";
import { tagImageUrl } from "../../uiTextures.js";
import { cityFoodSupply } from "../../../sim/foodSupply.js";

/** Text groups: the page (55) and the amount group (8) and the migration detail group (61). */
const TEXTS = 55;
const AMOUNT_TEXTS = 8;
const DETAIL_TEXTS = 61;
/** Image tags: the advisor portraits, the festival graph background and the advisor bullet. */
const ImageTag = Object.freeze({ Portraits: 397, GraphBackground: 21, Bullet: 427, GraphBars: 426 });
/** Font of the graph numbers and captions (the Small font the native graph code reads from its font id). */
const GRAPH_FONT = "Small";
/** Bar picture variants: 20, 40 and 100 history samples, the age graph and 200 samples (native ImageGroupProblemIcons + variant). */
const BarVariant = Object.freeze({ wide: 0, age: 2 });
const PORTRAIT_OFFSET = 5;
const GRAPH_BACKGROUND_OFFSET = 14;
/** Height of a large graph; its bars rise from the bottom edge at y + GRAPH_HEIGHT. */
const GRAPH_HEIGHT = 200;
/** Small graphs rise from a baseline 50 pixels down; the bars include the baseline row. */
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
/** Graph kinds: history (kind 0), age buckets (kind 1) and census tiers (kind 2). */
const HISTORY = 0;
const CENSUS = 2;
/** Size of the large graph's bar area and the red of the bars (the native red fill). */
const LARGE_WIDTH = 400;
const BAR_RED = "rgb(255, 0, 0)";
/** Population history ring: values per history, and the calendar months per year. */
const HISTORY_CAPACITY = 2400;
const MONTHS_PER_YEAR = 12;
/** Month names of the calendar (text group 25) and the group of the graph dates. */
const MONTH_TEXTS = 25;
/** Text group of the era words (BC, AD) after a year. */
const ERA_TEXTS = 20;
/** Drawing order of each mode: kind 0 history, kind 1 age buckets, kind 2 census tiers. */
const GRAPH_ORDER = Object.freeze([
  [0, 1, 2], [0, 2, 1], [1, 0, 2], [1, 2, 0], [2, 0, 1], [2, 1, 0],
]);
/**
 * Next graph mode after a click on the upper (parameter 0) or lower (parameter 1) small graph: the clicked graph
 * becomes the large one (the table of EconomyTradeDirection, run by PopulationGraphAction).
 */
const NEXT_MODE = Object.freeze([[2, 5], [4, 3], [0, 4], [5, 1], [1, 2], [3, 0]]);
/** Click areas of the two small graphs (the population page buttons): x, y, width and height. */
const GRAPH_BUTTONS = Object.freeze([[503, 61, 104, 55], [503, 161, 104, 55]]);

/**
 * The graph mode after a click on small graph `parameter` (0 upper, 1 lower); a mode outside 0 to 5 stays.
 * @param {number} mode current graph mode
 * @param {number} parameter clicked small graph
 * @returns {number} the new graph mode
 */
export function nextGraphMode(mode, parameter) {
  return mode >= 0 && mode <= 5 && (parameter === 0 || parameter === 1) ? NEXT_MODE[mode][parameter] : mode;
}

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
  if (ratio > 70) return "White";
  return "Red";
}

/** Values of a graph: the 100 age buckets (peopleAtAge) or the 20 census tiers (tierPopulation). */
function graphValues(city, census) {
  const source = census ? city.tierPopulation ?? [] : city.peopleAtAge ?? [];
  return Array.from({ length: census ? 20 : 100 }, (_, index) => source[index] ?? 0);
}

/**
 * Number of samples of the history graph for `recorded` monthly values (AdvisorPopulationHistoryLive): the
 * smallest of 20, 40, 100, 200 or 400 that holds them; the small graph takes 20 or 100.
 * @param {number} recorded values recorded so far
 * @param {boolean} large true for the large graph
 * @returns {number} sample count
 */
export function historyCount(recorded, large) {
  const n = recorded <= 20 ? 20 : recorded <= 40 ? 40 : recorded <= 100 ? 100 : recorded <= 200 ? 200 : 400;
  if (large) return n;
  return n <= 40 ? 20 : 100;
}

/**
 * The value `offset` samples after the one `monthsBack` months ago in the city's history ring
 * (PopulationHistoryAtMonth): zero before the history was recorded.
 * @param {object} city city record with populationHistory, its write index and recorded count
 * @param {number} monthsBack months back from the newest value
 * @param {number} offset samples after that value
 * @returns {number} the population value
 */
export function historyValue(city, monthsBack, offset) {
  const recorded = city.populationHistoryRecordedCount ?? 0;
  let index = monthsBack < recorded ? (city.populationHistoryWriteIndex ?? 0) - monthsBack : 0;
  if (index < 0) index += HISTORY_CAPACITY;
  index += offset;
  if (index >= HISTORY_CAPACITY) index -= HISTORY_CAPACITY;
  return city.populationHistory?.[index] ?? 0;
}

/**
 * Calendar labels of the history graph (PopulationGraphDates): the first and last month and year that the
 * `distance` samples cover, counted back from the current month.
 * @param {object} city city record with the recorded history count
 * @param {{month: number, year: number}} date current game month (0 to 11) and year
 * @param {number} startYear scenario start year
 * @param {number} distance number of samples
 * @returns {{startMonth: number, startYear: number, endMonth: number, endYear: number}} the dates
 */
export function populationGraphDates(city, date, startYear, distance) {
  const years = Math.trunc(distance / MONTHS_PER_YEAR);
  const remainder = distance % MONTHS_PER_YEAR;
  if ((city.populationHistoryRecordedCount ?? 0) <= distance) {
    return { startMonth: 0, startYear, endMonth: remainder, endYear: startYear + years };
  }
  let year = date.year;
  let endMonth = date.month - 1;
  if (endMonth < 0) {
    endMonth += MONTHS_PER_YEAR;
    year -= 1;
  }
  let startMonth = endMonth - remainder;
  if (startMonth < 0) startMonth += MONTHS_PER_YEAR;
  // Native deliberately does not borrow another year for this correction.
  return { startMonth, startYear: year - years, endMonth, endYear: year };
}

/**
 * A large graph at (x, y): bars rising from the bottom edge, the scale labels at its left and the axis below.
 * The age and census graphs get their captions (AdvisorGraphsLive.c Graph); the history graph gets its dates.
 * Returns the nodes and the shift used, which the small graphs of the same mode reuse.
 * @param {number[]} values bar values
 * @param {number} x left of the graph
 * @param {number} y top of the graph
 * @param {(x: number, y: number, scale: number) => HTMLElement[]} axis builds the axis nodes
 * @param {string | null} barUrl picture of one bar
 * @param {boolean} [lines] draw one-pixel lines instead of pictures (the 400-sample history)
 * @returns {{nodes: HTMLElement[], shift: number}} the graph nodes and the shift
 */
function largeGraph(values, x, y, axis, barUrl, lines = false) {
  const max = values.reduce((top, value) => Math.max(top, value), 0);
  const { scale, shift } = populationGraphScale(max);
  const barWidth = LARGE_WIDTH / values.length;
  // The bars are the native bar pictures drawn from the value's top down to the baseline (clipped at y + 200).
  const bars = el("div", { class: "advisor-graph" });
  bars.style.overflow = "hidden";
  values.forEach((value, index) => {
    const height = graphBarHeight(value, shift);
    if (height <= 0) return;
    if (lines) {
      const line = el("div", { class: "advisor-graph-line" });
      line.style.cssText = `position:absolute;left:${index}px;top:${GRAPH_HEIGHT - height}px;width:1px;height:${height}px;background:${BAR_RED}`;
      bars.append(line);
      return;
    }
    const bar = el("img", { alt: "", class: "advisor-sprite", src: barUrl ?? "" });
    bar.style.cssText = `position:absolute;left:${index * barWidth}px;top:${GRAPH_HEIGHT - height}px`;
    bars.append(bar);
  });
  const number = (ny, value) => centredNumber(x - 66, ny, 60, value, GRAPH_FONT);
  const nodes = [
    place(bars, x, y, LARGE_WIDTH, GRAPH_HEIGHT),
    number(y - 3, scale),
    number(y + 96, Math.trunc(scale / 2)),
    number(y + 196, 0),
    ...axis(x, y, scale),
  ];
  return { nodes, shift };
}

/**
 * The axis of an age or census graph: the age numbers 0 to 100 below the graph, or the two captions of the
 * census graph (AdvisorDrawPopulationAgeGroupGraph's caption entries 9 and 10).
 * @param {boolean} census true for the census graph
 * @param {(entry: number) => string} t page text by entry
 * @returns {(x: number, y: number) => HTMLElement[]} axis node builder
 */
function valueAxis(census, t) {
  return (x, y) => {
    if (census) return [centred(x - 80, y + 210, 200, t(9), GRAPH_FONT), centred(x + 280, y + 210, 200, t(10), GRAPH_FONT)];
    const nodes = [];
    for (let step = 0; step <= 100; step += 10) nodes.push(centredNumber(x - 22 + 4 * step, y + 210, 40, step, GRAPH_FONT));
    return nodes;
  };
}

/**
 * The large history graph at (x, y): the recorded monthly values and the first and last month and year of
 * the samples under the graph (AdvisorPopulationHistoryLive, large branch).
 * @param {object} city city record
 * @param {object} state game state with the current month, year and scenario start year
 * @param {(group: number, entry: number) => string} texts text lookup
 * @param {object} context render context
 * @param {number} x left of the graph
 * @param {number} y top of the graph
 * @returns {{nodes: HTMLElement[], shift: number}} the graph nodes and the shift
 */
function largeHistory(city, state, context, x, y, barUrl) {
  const n = historyCount(city.populationHistoryRecordedCount ?? 0, true);
  const values = Array.from({ length: n }, (_, i) => historyValue(city, n, i));
  const dates = populationGraphDates(city, { month: state.month ?? 0, year: state.year ?? 0 },
    state.scenario?.startYear ?? 0, n);
  const monthName = (month) => gameText(context, MONTH_TEXTS, month);
  const era = (year) => gameText(context, ERA_TEXTS, year < 0 ? 0 : 1);
  const axis = (ax, ay) => [
    penLine(context, ax - 20, ay + 210, [{ text: monthName(dates.startMonth) }, { year: { value: dates.startYear, era: era(dates.startYear) } }], GRAPH_FONT),
    penLine(context, ax + 380, ay + 210, [{ text: monthName(dates.endMonth) }, { year: { value: dates.endYear, era: era(dates.endYear) } }], GRAPH_FONT),
  ];
  return largeGraph(values, x, y, axis, barUrl, n === 400);
}

/**
 * A small graph at (x, y): thin bars above the baseline at the large graph's shift plus two, drawn as lines
 * for the age graph and as 5-pixel bars for the wide graphs (census tiers and 20-sample history).
 * @param {number[]} values bar values
 * @param {boolean} wide true for the 5-pixel bars
 * The small graph scales its own values (Graph in AdvisorGraphsLive.c recomputes the shift), then shifts two more.
 * @param {number[]} values bar values
 * @param {boolean} wide true for the 5-pixel bars
 * @param {number} x left of the graph
 * @param {number} y top of the graph
 * @returns {HTMLElement} the canvas node
 */
function smallGraph(values, wide, x, y) {
  const step = wide ? 5 : 1;
  const canvas = el("canvas", { class: "advisor-graph small", width: values.length * step, height: SMALL_HEIGHT + 1 });
  const drawing = canvas.getContext?.("2d");
  if (drawing) drawing.fillStyle = BAR_RED;
  const shift = populationGraphScale(values.reduce((top, value) => Math.max(top, value), 0)).shift + 2;
  values.forEach((value, index) => {
    const height = value > 0 ? value >> shift : 0;
    if (height > 0 && drawing) drawing.fillRect(index * step, SMALL_HEIGHT - height, wide ? 4 : 1, height + 1);
  });
  return place(canvas, x, y, values.length * step, SMALL_HEIGHT + 1);
}

/**
 * The three graphs of a graph mode: the large graph at (64, 64) first, then the two small graphs on the
 * right. Each kind draws its own values: history from the monthly ring, age buckets and census tiers from
 * the city record.
 * @param {object} context render context
 * @param {object} data window data with the city state and the current date
 * @param {object} city city record
 * @param {number} mode graph mode 0 to 5
 * @param {(entry: number) => string} t page text by entry
 * @returns {Promise<{large: HTMLElement[], small: HTMLElement[][]}>} the large graph nodes and the nodes of each small graph
 */
async function modeGraphs(context, data, city, mode, t) {
  const order = GRAPH_ORDER[mode];
  const state = data.state ?? {};
  const census = (kind) => kind === CENSUS;
  const values = (kind, n) => (kind === HISTORY
    ? Array.from({ length: n }, (_, i) => historyValue(city, n, i))
    : graphValues(city, census(kind)));
  const samples = historyCount(city.populationHistoryRecordedCount ?? 0, true);
  const historyVariant = samples === 20 ? 0 : samples === 40 ? 1 : samples === 100 ? 2 : 3;
  const variant = order[0] === HISTORY ? historyVariant : census(order[0]) ? BarVariant.wide : BarVariant.age;
  const barUrl = await tagImageUrl(context, ImageTag.GraphBars, variant);
  const large = order[0] === HISTORY
    ? largeHistory(city, state, context, 64, 64, barUrl)
    : largeGraph(values(order[0]), 64, 64, valueAxis(census(order[0]), t), barUrl);
  const small = [[order[1], 63], [order[2], 163]].map(([kind, y]) => {
    const n = kind === HISTORY ? historyCount(city.populationHistoryRecordedCount ?? 0, false) : 0;
    const samples = kind === HISTORY ? values(kind, n) : values(kind);
    return settle(smallGraph(samples, kind === CENSUS || (kind === HISTORY && n === 20), 505, y));
  });
  return { large: await settle(large.nodes), small: await Promise.all(small) };
}

/** Resolves nested node lists and promises to one flat node list. */
async function settle(nodes) {
  const settled = await Promise.all([nodes].flat(Infinity));
  return (await Promise.all(settled.flat(Infinity))).flat(Infinity);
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
    return entry === undefined ? [] : [text(75, MIGRATION_DETAIL_Y, t(entry), "White")];
  };
  if (state === 2 || state === 3) {
    return [multiline(75, MIGRATION_TITLE_Y, 496, t(state === 2 ? 30 : 31), "White")];
  }
  if (state === 1) return [text(75, MIGRATION_TITLE_Y, t(26), "White"), ...detail()];
  if ((city.kingdomSoldiersPresent ?? 0) + (city.enemiesInCity ?? 0) > 3) {
    return [text(75, MIGRATION_TITLE_Y, t(26), "White"), text(75, MIGRATION_DETAIL_Y, gameText(context, DETAIL_TEXTS, 43), "White")];
  }
  if (newcomers > 4) {
    return [text(75, MIGRATION_TITLE_Y, t(25), "White"), penLine(context, 75, MIGRATION_DETAIL_Y, [{ number: newcomers }, { text: runText(context, TEXTS, 18) }], "White")];
  }
  if ((city.refusedImmigrantsToday ?? 0) !== 0 || (city.roomInHouses ?? 0) < 1) {
    return [text(75, MIGRATION_TITLE_Y, t(25), "White"), text(75, MIGRATION_DETAIL_Y, t(20), "White")];
  }
  if ((city.migrationPercentage ?? 0) > 79) {
    return [
      text(75, MIGRATION_TITLE_Y, t(25), "White"),
      penLine(context, 75, MIGRATION_DETAIL_Y, [{ number: newcomers }, { text: runText(context, TEXTS, newcomers === 1 ? 19 : 18) }], "White"),
    ];
  }
  return [text(75, MIGRATION_TITLE_Y, t(26), "White"), ...detail()];
}

/**
 * The graph mode saved with the city (ChunkGraphMode, a 4-byte integer); -1 when the save holds none.
 * @param {object|undefined} parsed parsed save
 * @returns {number} graph mode
 */
export function readGraphMode(parsed) {
  const raw = parsed?.sections?.graphMode?.data;
  if (!raw || raw.byteLength < 4) return -1;
  return new DataView(raw.buffer, raw.byteOffset, raw.byteLength).getInt32(0, true);
}

/**
 * Draws the population page. `data.state.city` is the player's city record, `data.info` the scenario info
 * and `data.graphMode` the selected graph mode (-1 when none). Missing city fields read as 0.
 */
export async function populationPage(context, data) {
  const city = data.state?.city ?? {};
  const info = data.info ?? {};
  const mode = data.graphMode ?? readGraphMode(data.parsed);
  const t = (entry) => gameText(context, TEXTS, entry);
  // Texts whose leading or trailing spaces the native text width counts.
  const raw = (entry) => context.texts.getUntrimmed(TEXTS, entry);
  const nodes = [
    panel(0, 0, 40, 27),
    sprite(context, ImageTag.Portraits, PORTRAIT_OFFSET, 10, 10),
  ];
  if (mode >= 0) nodes.push(text(60, 12, t(mode < 2 ? 0 : mode < 4 ? 1 : 2), "Title"));
  nodes.push(sprite(context, ImageTag.GraphBackground, GRAPH_BACKGROUND_OFFSET, 56, 60));
  const frames = [border(501, 60, 106, 57), border(501, 160, 106, 57)];
  nodes.push(...frames);
  let graphs = { large: [], small: [[], []] };
  if (mode >= 0 && mode < 6) {
    const [main, upper, lower] = CAPTIONS[mode];
    nodes.push(centred(60, 280, 400, t(main)), centred(504, 120, 100, t(upper)), centred(504, 220, 100, t(lower)));
    graphs = await modeGraphs(context, data, city, mode, t);
    nodes.push(...graphs.large);
  }
  // The small graphs are buttons: the one under the pointer gets the highlighted frame (UiTwoButtonFocusRefresh).
  if (data.populationActions) {
    GRAPH_BUTTONS.forEach(([x, y, width, height], parameter) => {
      const frame = frames[parameter];
      const node = el("button", { type: "button", class: "plain", "aria-label": t(CAPTIONS[Math.max(0, mode)]?.[parameter + 1] ?? 0),
        style: "background:none;border:0;padding:0;cursor:pointer",
        onclick: () => data.populationActions.graph(parameter) });
      node.addEventListener("pointerenter", () => frame.classList.add("focused"));
      node.addEventListener("pointerleave", () => frame.classList.remove("focused"));
      // The button holds its small graph.
      nodes.push(hold(place(node, x, y, width, height), ...graphs.small[parameter]));
    });
  } else nodes.push(...graphs.small.flat());
  nodes.push(innerPanel(48, 305, 34, 7));
  for (const y of BULLET_Y) nodes.push(sprite(context, ImageTag.Bullet, 0, 56, y));

  const population = city.population ?? 0;
  // The supply is queried when the page is drawn (PopulationFoodSupply runs CityFoodSupplyQuery).
  const supply = data.state ? cityFoodSupply(data.state) : 0;
  const ratio = population !== 0 ? Math.trunc((supply * 100) / population) : 0;
  let entry = foodRatioEntry(ratio);
  const delta = city.migrationPercentage ?? 0;
  if (delta < 0) entry += 1;
  else if (delta > 0) entry += 2;
  // The food line text ends in two spaces that the native text width counts before the number.
  nodes.push(penLine(context, 75, FOOD_LINE_Y, [{ text: raw(34) }, { number: supply }, { text: raw(35) }], "Green"));
  nodes.push(text(75, FOOD_DETAIL_Y, t(entry), foodFont(ratio)));

  if ((info.kingdomSuppliesGrain ?? 0) !== 0) {
    nodes.push(text(75, GRANARY_Y, t(11), "White"));
  } else {
    // One line, as the native draw continues each text after the previous amount (its text width).
    const months = city.foodMonths ?? 0;
    const granaries = { amount: { value: city.staffedGranaries ?? 0, word: (plural) => runText(context, AMOUNT_TEXTS, plural ? 7 : 6) } };
    if (months > 0) {
      nodes.push(penLine(context, 75, GRANARY_Y, [granaries, { text: raw(12) },
        { amount: { value: months, word: (plural) => runText(context, AMOUNT_TEXTS, plural ? 5 : 4) } }], "White"));
    } else {
      const workers = city.foodStoredTotal ?? 0;
      const demand = city.foodMonthlyNeed ?? 0;
      const line = workers > Math.trunc(demand / 2) ? 13 : workers <= 0 ? 14 : 15;
      nodes.push(penLine(context, 75, GRANARY_Y, [granaries, { text: raw(line) }], "White"));
    }
  }
  nodes.push(penLine(context, 75, ROOM_Y, [{ text: raw(16) }, { number: city.roomInHouses ?? 0 }, { text: raw(17) }], "White"));
  nodes.push(...migrationReport(context, city, t));
  return nodes;
}
