/**
 * Readers for the model tables Figure_model*.txt and Pharaoh_Model_*.txt: numeric rows under `ALL ...` headers.
 */
import { decodeText } from "./binaryReader.js";

const FIGURE_SECTION = "ALL FIGURES";
const ENEMY_SECTION = "ALL ENEMIES";
const BUILDING_SECTION = "ALL BUILDINGS";
const HOUSE_SECTION = "ALL HOUSES";
const NEXT_SECTION = /^ALL [A-Z ]+$/;
const ROW_PATTERN = /^(?:(-?\d+),)?(.*?),\{([^}]*)(?:\}|$)/;

/** Numeric fields per figure row. */
export const FIGURE_FIELD_COUNT = 14;
/** Numeric fields per building row. */
export const BUILDING_FIELD_COUNT = 10;
/** Numeric fields per house row. */
export const HOUSE_FIELD_COUNT = 22;

/**
 * Reads the rows under one `ALL ...` header. Each row is { typeId, name, labels, fields }; typeId is null
 * for rows without a leading number (the house rows); labels holds the text columns after the name.
 */
function readSection(lines, header, fieldCount) {
  const start = lines.findIndex((line) => line.trim() === header);
  if (start < 0) return [];
  const rows = [];
  for (const rawLine of lines.slice(start + 1)) {
    const line = rawLine.trim();
    if (NEXT_SECTION.test(line)) break;
    const match = ROW_PATTERN.exec(line);
    if (!match) continue;
    const fields = match[3]
      .split(",")
      .map((part) => part.trim())
      .filter((part) => part !== "")
      .map(Number)
      .slice(0, fieldCount);
    while (fields.length < fieldCount) fields.push(0);
    const [name, ...labels] = match[2].split(",").map((part) => part.trim());
    rows.push({ typeId: match[1] === undefined ? null : Number(match[1]), name, labels, fields });
  }
  return rows;
}

/** Parses Figure_model*.txt into the figure rows and the enemy rows (nation by kind, flattened). */
export function parseFigureModel(buf) {
  const lines = decodeText(buf).split(/\r?\n/);
  return {
    figures: readSection(lines, FIGURE_SECTION, FIGURE_FIELD_COUNT),
    enemies: readSection(lines, ENEMY_SECTION, FIGURE_FIELD_COUNT),
  };
}

/** Parses Pharaoh_Model_*.txt into the building rows and the house rows. */
export function parseBuildingModel(buf) {
  const lines = decodeText(buf).split(/\r?\n/);
  return {
    buildings: readSection(lines, BUILDING_SECTION, BUILDING_FIELD_COUNT),
    houses: readSection(lines, HOUSE_SECTION, HOUSE_FIELD_COUNT),
  };
}
