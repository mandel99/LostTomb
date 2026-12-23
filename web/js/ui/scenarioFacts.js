/**
 * Lines of the scenario fact panel in map selection, ported from DrawScenarioFacts
 * (game/ui/MapSelectionWindowDraw.c). Pure: returns text ids and values, the screen renders them.
 */

/** Text groups used by the panel. */
const SCENARIO_GROUP = 44;
const RATING_GROUP = 32;
const HOUSE_GROUP = 29;
const REQUIREMENT_GROUP = 198;
const OPEN_PLAY_GROUP = 145;
const DIFFICULTY_GROUP = 153;

/** Map widths with their own size label (44:121..125); anything else is 44:126. */
const MAP_SIZE_LABELS = new Map([[56, 121], [84, 122], [112, 123], [140, 124], [170, 125]]);
const OTHER_MAP_SIZE_LABEL = 126;

/** Upper bounds of the invasion-count labels 44:112..116. */
const INVASION_LIMITS = [1, 3, 5, 11];
const INVASION_FIRST_LABEL = 112;

/** Upper bounds of the rating levels 32:22..30. */
const RATING_LIMITS = [101, 201, 401, 601, 901, 1301, 1701, 2101];
const RATING_TOP = 2500;
const RATING_FIRST_LABEL = 22;

/** Goal labels in group 44. */
const GoalLabel = Object.freeze({
  Header: 127, Culture: 129, Prosperity: 130, Kingdom: 132,
  Population: 133, Survival: 134, Deadline: 135, Difficulty: 216,
});
const CLIMATE_FIRST_LABEL = 77;
const PLURAL_HOUSE_OFFSET = 20;

/** Index of the first limit `value` is below, or the limit count. */
function bucket(value, limits) {
  const index = limits.findIndex((limit) => value < limit);
  return index < 0 ? limits.length : index;
}

/** Returns the text id of the rating level (32:22..31). */
export function ratingLabel(rating) {
  const level = bucket(rating, RATING_LIMITS);
  return [RATING_GROUP, RATING_FIRST_LABEL + level + (level === RATING_LIMITS.length && rating > RATING_TOP ? 1 : 0)];
}

/**
 * Builds the panel lines: `{ text: [group, index], value?, highlight?, row? }`. Every goal and requirement keeps its own
 * row, so a goal the scenario lacks leaves a gap; the deadline and the survival share a row (DrawScenarioFacts).
 * `info` comes from scenarioInfo(); `difficulty` is the settings difficulty (0..4).
 */
export function scenarioFactLines(info, { invasionCount = 0, rating = 0, difficulty = 2, editorActive = false } = {}) {
  const lines = [
    { text: [SCENARIO_GROUP, CLIMATE_FIRST_LABEL + ((info.climate ?? 0) & 255)] },
    { text: [SCENARIO_GROUP, MAP_SIZE_LABELS.get(info.mapWidth) ?? OTHER_MAP_SIZE_LABEL] },
    { text: [SCENARIO_GROUP, INVASION_FIRST_LABEL + bucket(invasionCount, INVASION_LIMITS)] },
    { text: ratingLabel(rating) },
  ];
  if (info.openPlay) {
    lines.push({ text: [OPEN_PLAY_GROUP, 0], wrapped: true });
  } else {
    const goals = info.goals ?? {};
    const goal = (row, enabled, value, text) => enabled && lines.push({ text, value, row });
    lines.push({ text: [SCENARIO_GROUP, GoalLabel.Header], highlight: true });
    goal(0, goals.culture?.enabled, goals.culture?.value, [SCENARIO_GROUP, GoalLabel.Culture]);
    goal(1, goals.prosperity?.enabled, goals.prosperity?.value, [SCENARIO_GROUP, GoalLabel.Prosperity]);
    goal(2, goals.kingdom?.enabled, goals.kingdom?.value, [SCENARIO_GROUP, GoalLabel.Kingdom]);
    goal(3, info.population?.enabled, info.population?.value, [SCENARIO_GROUP, GoalLabel.Population]);
    const houses = info.houses ?? { count: 0, level: 0 };
    goal(4, houses.count > 0, houses.count, [HOUSE_GROUP, houses.level + (houses.count > 1 ? PLURAL_HOUSE_OFFSET : 0)]);
    goal(5, info.deadline?.enabled, info.deadline?.years, [SCENARIO_GROUP, GoalLabel.Deadline]);
    goal(5, info.survival?.enabled, info.survival?.years, [SCENARIO_GROUP, GoalLabel.Survival]);
    (info.requirements ?? []).forEach((requirement, row) => {
      if (requirement) lines.push({ text: [REQUIREMENT_GROUP, requirement], row });
    });
  }
  if (!editorActive) {
    lines.push({ text: [SCENARIO_GROUP, GoalLabel.Difficulty], suffix: [DIFFICULTY_GROUP, difficulty + 1] });
  }
  return lines;
}
