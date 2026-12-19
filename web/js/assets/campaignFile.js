/**
 * Reader for campaign.txt: the mission name list and, per campaign period, the missions with their choice screens.
 */
import { decodeText } from "./binaryReader.js";

const MISSION_NAMES_SECTION = "MISSION_NAMES";

/** Parses a comma-separated list of integers; blank or non-numeric entries become null. */
function parseIntegers(text) {
  return text.split(",").map((part) => {
    const trimmed = part.trim();
    return /^-?\d+$/.test(trimmed) ? Number(trimmed) : null;
  });
}

/** Returns the header name of a `[SECTION]` line, without brackets. */
function sectionName(line) {
  return line.slice(1, line.indexOf("]")).trim();
}

/**
 * Parses campaign.txt into mission names, campaign periods and their missions.
 * Lines that the parser does not understand are collected in `problems`.
 */
export function parseCampaign(buf) {
  const missionNames = [];
  const periods = [];
  const problems = [];
  let section = null; // null, "names", or the current period object
  let mission = null; // mission that choicescreen/choice lines attach to

  for (const rawLine of decodeText(buf).split(/\r?\n/)) {
    const line = rawLine.trim();
    if (line === "" || line.startsWith(";")) continue;

    if (line.startsWith("[")) {
      mission = null;
      if (sectionName(line) === MISSION_NAMES_SECTION) {
        section = "names";
      } else {
        section = { name: sectionName(line), missions: [] };
        periods.push(section);
      }
      continue;
    }
    if (section === "names") {
      missionNames.push(line);
      continue;
    }

    const eq = line.indexOf("=");
    if (eq < 0 || section === null) {
      problems.push(line);
      continue;
    }
    const key = line.slice(0, eq).trim().toLowerCase();
    const values = parseIntegers(line.slice(eq + 1));

    if (key === "mission") {
      const [missionId, introMovieId, transitionTextId, pathId = null, ...mergePathIds] = values;
      mission = {
        missionId,
        name: missionNames[missionId] ?? null,
        introMovieId,
        transitionTextId,
        pathId,
        mergePathIds: mergePathIds.filter((id) => id !== null),
        choiceScreen: null,
        choices: [],
      };
      section.missions.push(mission);
    } else if (key === "choicescreen") {
      if (!mission) {
        mission = { missionId: null, name: null, introMovieId: null, transitionTextId: null, pathId: null, mergePathIds: [], choiceScreen: null, choices: [] };
        section.missions.push(mission);
      }
      mission.choiceScreen = { backgroundId: values[0], titleTextId: values[1] };
    } else if (key === "choice" && mission) {
      mission.choices.push({ pathId: values[0], x: values[1], y: values[2], textId: values[3] });
    } else {
      problems.push(line);
    }
  }
  return { missionNames, periods, problems };
}
