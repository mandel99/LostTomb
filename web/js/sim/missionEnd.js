/**
 * Mission end: score, finished monuments, high-score table, family mission record, defeat choices, continue governing
 * and the step after a won mission.
 * Original owners: game/scenario/CityScore.c (CityScore), game/ui/VictoryDialog.c (VictoryCountFinishedMonuments,
 * DefeatOptions, VictoryContinueGoverning, VictoryExitToMenu), game/ui/HighScoreUpdateLive.c, HighScoreStoreLive.c,
 * game/scenario/MissionResultRecord.c, game/core/StaticObjects.c (NativeDefeatState), game/scenario/CampaignContinue.c
 * (MissionAdvance, MissionReplayAvailable, MissionReplay, CampaignContinue) and game/platform/WindowsAdvisors.c
 * (the Mission end helpers and the monument point table).
 *
 * Inputs: the city state (city record, year, month, scenario), the mission run (kind, period, link, mission id,
 * custom flag; see missionRunOf), the game folder (a duck-typed object with tryReadBytes, writeBytes, has) and the
 * family profile (profileFile.js). Nothing here touches the document.
 *
 * The savings, the best legions and the monument places the next mission takes over are stored and applied by
 * missionStart.js (storeMissionSavings, storeMonumentPlaces, applyMissionRecords).
 */
import { BuildingState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { METADATA_DELIVERED, METADATA_REQUIRED, metadataValue } from "./exportKeep.js";
import { pyramidBuildProgressReport } from "./pyramidProgress.js";
import { COMPLEX_ROWS } from "./monumentCompletion.js";
import { campaignFindMission, campaignLinkOfMission, markProfileLinkPlayed } from "./campaign.js";
import { parseHighScores, serializeHighScores, HIGH_SCORE_SLOTS } from "../assets/highScores.js";
import { saveProfile } from "../core/profiles.js";
import { estimateSalary } from "./advisorFinance.js";

/** Path of the high-score table in the game folder (HighScoreUpdateLive). */
export const HIGH_SCORE_FILE = "Save/highscore.jas";

/** Result of the high-score pass (HighScoreResult in game/ui/VictoryDialog.h). */
export const HighScoreResult = Object.freeze({
  none: 0, cheated: 1, newRecord: 2, ownKept: 3, ownBeaten: 4, otherBeaten: 5, otherKept: 6,
});

/** Defeat choices (NativeDefeatState): new game only, new game or replay, lower difficulty as well. */
export const DefeatChoice = Object.freeze({ newGame: 1, replay: 2, lowerDifficulty: 3 });

/** Kinds of a mission run (the saved gameIsReplay cell): none, family campaign, explored history, single mission. */
export const RunKind = Object.freeze({ none: 0, family: 1, explore: 2, single: 3 });

/** Points of each monument definition (first word of each row of the native table at the mission end). */
const MONUMENT_POINTS = Object.freeze([
  0, 4, 10, 4, 12, 26, 48, 80, 3, 9, 20, 36, 60, 4, 12, 26, 48, 80, 2, 3, 11, 10, 1, 3, 4, 5, 5, 5, 8, 12, 10, 5, 5, 4,
  12, 26, 48, 48,
]);
/** Months of the countdown a continue grants: the button parameter 1 is two years, 2 is five years. */
const CONTINUE_MONTHS = Object.freeze({ 1: 24, 2: 60 });
/** Resources a monument needs delivered before the mission counts as won (MonumentResourcesComplete). */
const MONUMENT_RESOURCES = Object.freeze([
  ResourceId.Grain, ResourceId.GameMeat, ResourceId.Weapons, ResourceId.Pottery, ResourceId.Beer, ResourceId.Linen,
  ResourceId.Gems, ResourceId.LuxuryGoods, ResourceId.Wood, ResourceId.Papyrus, ResourceId.PlainStone,
  ResourceId.Limestone, ResourceId.Granite, ResourceId.Chariots, ResourceId.Sandstone,
]);
/** Highest building record id the house count walks (BuildingRecordCount). */
const BUILDING_RECORD_COUNT = 4000;
/** Offset of a house type from the first house level (HouseCrudeHut is level 0). */
const HOUSE_LEVEL_BASE = BuildingType.HouseCrudeHut;
/** Months of a year, and the divisor of the sphinx stages that give the percent. */
const MONTHS_PER_YEAR = 12;
const SPHINX_STAGES = 16;
/** Progress at which a monument counts as finished. */
const FINISHED_PERCENT = 100;
/** First mission id from which the victory dialog offers a continue (VictoryDialogDrawForeground). */
const FIRST_CONTINUE_MISSION = 2;
/** Mission id whose large royal tomb position the original records in the profile (recordLargeTombPosition). */
export const LARGE_TOMB_MISSION = 40;
/** Words of the large royal tomb place in the profile suffix (MissionSpecialPositions; same order as missionStart.js). */
const LARGE_TOMB_X_WORD = 4;
const LARGE_TOMB_Y_WORD = 5;
/** Mask of a 16-bit profile word. */
const WORD_MASK = 65535;
/** Number of campaign periods and the chapter of the last movie. */
const PERIOD_COUNT = 9;
const WIN_MOVIE_CHAPTER = 5;

/**
 * Whether the delivered provisions cover every requirement of the monument (MonumentResourcesComplete).
 * @param {Object} state city state with scenarioMetadata
 * @returns {boolean} true when each of the fifteen provision kinds has at least the required amount
 */
export function monumentResourcesComplete(state) {
  return MONUMENT_RESOURCES.every((resource) =>
    metadataValue(state.scenarioMetadata, METADATA_DELIVERED, resource, true)
      >= metadataValue(state.scenarioMetadata, METADATA_REQUIRED, resource, true));
}

/**
 * Number of houses of at least a level (LevelMapGetHouseCountForLevel): records in use or rubble that are houses with
 * people, whose type is the level or higher.
 * @param {Object} state city state with buildings
 * @param {number} level asked house level
 * @returns {number} the house count
 */
export function houseCountAtLevel(state, level) {
  let count = 0;
  const last = Math.min(BUILDING_RECORD_COUNT, state.buildings.length - 1);
  for (let id = 1; id <= last; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state === BuildingState.Unused || !b.houseSize || !b.housePopulation) continue;
    if (level <= b.buildingType - HOUSE_LEVEL_BASE) count += 1;
  }
  return count;
}

/**
 * Progress percent of the monument of a slot (the cases of VictoryCountFinishedMonuments and the score slot rule).
 * @param {Object} state city state with buildings and city
 * @param {number} id building id of the monument
 * @returns {number|null} the percent, or null when the building is no monument
 */
export function monumentProgressOf(state, id) {
  const b = state.buildings[id];
  switch (b?.buildingType) {
    case BuildingType.Pyramid: return pyramidBuildProgressReport(state, id).percent;
    case BuildingType.SmallObelisk:
    case BuildingType.LargeObelisk: return b.pyramidWorkPhase;
    case BuildingType.Sphinx: return Math.trunc((state.city.sphinxStage * 100) / SPHINX_STAGES);
    default: return COMPLEX_ROWS[b?.buildingType]?.progress(state.buildings, id, state) ?? null;
  }
}

/**
 * The finished monuments of the three goal slots in slot order.
 * @param {Object} state city state with buildings and city
 * @returns {Array<{slot: number, definitionId: number}>} one entry per monument at 100 percent
 */
export function finishedMonuments(state) {
  const city = state.city;
  const list = [];
  for (let slot = 0; slot < 3; slot += 1) {
    const id = city.monumentBuildingIds[slot];
    if (id <= 0) continue;
    if (monumentProgressOf(state, id) === FINISHED_PERCENT) list.push({ slot, definitionId: city.monumentDefinitionIds[slot] });
  }
  return list;
}

/**
 * Low 32 bits of the native float-to-integer store (_ftol): a result outside the 64-bit range is the integer
 * indefinite, whose low word is zero.
 * @param {number} value the number to store
 * @returns {number} the signed low 32 bits
 */
function ftolLow(value) {
  if (!(value > -9223372036854775808 && value < 9223372036854775808)) return 0;
  return Number(BigInt.asIntN(32, BigInt(Math.trunc(value))));
}

/**
 * Months the mission took (the year difference times twelve plus the month).
 * @param {Object} state city state with year, month and scenario.startYear
 * @returns {number} the months played
 */
export function monthsPlayed(state) {
  return Math.abs(state.scenario.startYear - state.year) * MONTHS_PER_YEAR + state.month;
}

/**
 * City score of the mission result (CityScore).
 * @param {Object} state city state with city, buildings and monument fields
 * @param {number} months months played
 * @returns {number} the score
 */
export function cityScore(state, months) {
  const city = state.city;
  let bonus = 0;
  for (const { definitionId } of finishedMonuments(state)) bonus += MONUMENT_POINTS[definitionId] ?? 0;
  const ratings = city.kingdomRating + city.prosperityRating + city.cultureRating;
  let value = ratings * (city.population * 0.002);
  value += bonus * 20 * (bonus / (months * months * 0.00015625));
  value += city.treasury / (months * (1 / 30));
  value *= (city.difficulty + 1) * (1 / 3);
  return ftolLow(value) - city.cityScoreBase;
}

/**
 * The defeat choice shown after a lost mission (NativeDefeatState, the arguments of VictoryDefeatOptions).
 * @param {{populationFailure: number, replayAvailable: boolean, survival: boolean, difficulty: number}} input the facts
 * @returns {number} a DefeatChoice value
 */
export function defeatChoice({ populationFailure, replayAvailable, survival, difficulty }) {
  if (!populationFailure) {
    if (!replayAvailable) return DefeatChoice.newGame;
    if (survival && difficulty > 0) return DefeatChoice.lowerDifficulty;
  }
  return replayAvailable ? DefeatChoice.replay : DefeatChoice.newGame;
}

/**
 * Whether the lost mission can be replayed (MissionReplayAvailable): a custom map always can when its file exists; a
 * family run needs its replay save; any other run can.
 * @param {Object} run the mission run
 * @param {Object} folder game folder with has(path)
 * @param {string} playerName family name
 * @returns {Promise<boolean>} true when a replay is possible
 */
export async function missionReplayAvailable(run, folder, playerName) {
  if (run.isCustom) return folder.has(run.mapPath);
  if (run.kind === RunKind.family) return folder.has(replaySavePath(playerName));
  return true;
}

/**
 * Path of the family replay save written at the start of a family mission (autosave_replay.sav).
 * @param {string} playerName family name
 * @returns {string} path relative to the game folder
 */
export function replaySavePath(playerName) {
  return `Save/${playerName}/autosave_replay.sav`;
}

/**
 * Applies a continue of the victory dialog (VictoryContinueGoverning): the reign countdown starts, two or five years
 * are added to it, the salary restarts and the mission counts as open again.
 * @param {Object} state city state
 * @param {number} parameter button parameter: 1 two years, 2 five years, other none
 * @returns {void}
 */
export function continueGoverning(state, parameter) {
  const city = state.city;
  const months = CONTINUE_MONTHS[parameter] ?? 0;
  city.countdownActive = 1;
  if (months !== 0) {
    city.countdownValue += months;
    city.countdownExtensionMonths = months;
    city.salary = 0;
    city.rankClamped = 0;
    estimateSalary(state);
  }
  state.forceWin = false;
  state.outcome = 0;
  state.victoryCheated = 0;
  // The victory movie plays again when the extended reign ends.
  state.victoryVideoShown = false;
}

/**
 * Ends the reign extension when the player leaves for the menu (VictoryExitToMenu).
 * @param {Object} state city state
 * @returns {void}
 */
export function exitToMenu(state) {
  const city = state.city;
  city.countdownActive = 0;
  city.countdownValue = 0;
  city.countdownExtensionMonths = 0;
}

/**
 * Reads the high-score table, or an empty table when the file is missing or unreadable.
 * @param {Object} folder game folder with tryReadBytes
 * @returns {Promise<Array<Object>>} the 100 record slots
 */
async function readScores(folder) {
  const bytes = await folder.tryReadBytes(HIGH_SCORE_FILE).catch(() => null);
  if (bytes) {
    try { return parseHighScores(bytes); } catch { /* an unreadable table starts empty */ }
  }
  return parseHighScores(new ArrayBuffer(HIGH_SCORE_SLOTS * 76));
}

/**
 * Stores a result in the high-score table and writes the file (HighScoreStoreLive).
 * @param {Object} folder game folder with writeBytes
 * @param {Array<Object>} records the table
 * @param {Object} state city state
 * @param {string} family family name
 * @param {{index: number, count: number, score: number, months: number}} result the mission result
 * @returns {Promise<void>} resolves after the write
 */
async function storeScore(folder, records, state, family, { index, count, score, months }) {
  const city = state.city;
  const record = records[index];
  record.details = [city.cultureRating, city.prosperityRating, city.kingdomRating, city.population, city.treasury, months];
  record.difficulty = city.difficulty;
  record.mission = index;
  record.valid = true;
  record.extraField = count;
  record.name = family;
  record.score = score;
  await folder.writeBytes(HIGH_SCORE_FILE, serializeHighScores(records));
}

/**
 * Records the mission result in the family profile and saves it (MissionResultRecord).
 * @param {Object} folder game folder with writeBytes
 * @param {Object} profile family profile with missionRecords
 * @param {Object} state city state
 * @param {string} family family name
 * @param {{index: number, count: number, score: number, months: number}} result the mission result
 * @returns {Promise<void>} resolves after the profile is written
 */
async function recordMission(folder, profile, state, family, { index, count, score, months }) {
  const city = state.city;
  Object.assign(profile.missionRecords[index], {
    ratingCulture: city.cultureRating, difficulty: city.difficulty, treasury: city.treasury,
    population: city.population, ratingKingdom: city.kingdomRating, mission: index, used: 1, monuments: count,
    playerName: family, ratingProsperity: city.prosperityRating, score, months,
  });
  await saveProfile(folder, family, profile);
}

/**
 * The high-score pass of a won mission (HighScoreUpdateLive): compares the score with the table, stores a better one
 * and records the best result of the family.
 * @param {{state: Object, run: Object, folder: Object, profile: ?Object, family: string}} input the city state, the mission
 *   run, the game folder, the family profile and the family name
 * @returns {Promise<{status: number, previousFamily: string, bestFamily: string, score: number, months: number, count: number}>} the
 *   result: the pass status, the family beaten, the family holding the table entry afterwards, the score, the months and
 *   the finished monuments
 */
export async function updateHighScores({ state, run, folder, profile, family }) {
  const months = monthsPlayed(state);
  const result = { status: HighScoreResult.none, previousFamily: "", bestFamily: "", score: 0, months, count: 0 };
  if (run.isCustom) return result;
  const score = cityScore(state, months);
  const count = finishedMonuments(state).length;
  Object.assign(result, { score, count });
  if (state.victoryCheated) {
    state.victoryCheated = 0;
    result.status = HighScoreResult.cheated;
    return result;
  }
  const records = await readScores(folder);
  const index = run.missionId;
  const entry = { index, count, score, months };
  const record = records[index];
  if (!record.valid) {
    result.status = HighScoreResult.newRecord;
    await storeScore(folder, records, state, family, entry);
  } else {
    const same = record.name.toLowerCase() === family.toLowerCase();
    if (record.score >= score) {
      result.status = same ? HighScoreResult.ownKept : HighScoreResult.otherKept;
    } else {
      result.status = same ? HighScoreResult.ownBeaten : HighScoreResult.otherBeaten;
      if (!same) result.previousFamily = record.name;
      await storeScore(folder, records, state, family, entry);
    }
  }
  result.bestFamily = records[index].name;
  if (profile && profile.missionRecords[index].score < score) await recordMission(folder, profile, state, family, entry);
  return result;
}

/**
 * Records the place of the large royal tomb in the profile (the mission 40 branch of MissionAdvance). The native loop
 * has no active check: every record of the large royal tomb type counts, and the last one wins.
 * @param {Object} state city state with buildings
 * @param {Object} profile family profile with the suffix words
 * @returns {void}
 */
export function recordLargeTombPosition(state, profile) {
  const place = { dx: 1, dy: 17 };
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (building?.buildingType !== BuildingType.LargeRoyalTomb) continue;
    profile.suffix[LARGE_TOMB_X_WORD] = (building.x + place.dx) & WORD_MASK;
    profile.suffix[LARGE_TOMB_Y_WORD] = (building.y + place.dy) & WORD_MASK;
  }
}

/**
 * The step after a won mission (MissionAdvance without its side effects on the screen): marks the mission played and
 * decides the next screen.
 * @param {{run: Object, campaign: Object, profile: ?Object, folder: Object, family: string, state?: Object}} input the
 *   mission run, the campaign index, the family profile (saved when the played flag changes), the game folder, the family
 *   name and the city state (for the large royal tomb place of mission 40)
 * @returns {Promise<{screen: string, run?: Object, chapter?: number, winMovie?: boolean}>} the next screen and run:
 *   "map-selection" (custom maps), "choice" (a campaign choice), "briefing", "campaign-menu" (next chapter) or "main-menu"
 */
export async function advanceMission({ run, campaign, profile, folder, family, state }) {
  let next = -1;
  let choicePending = false;
  const nextRun = { ...run };
  if (!run.isCustom) {
    const links = campaign.links;
    if (run.link >= 0 && run.link < links.length) {
      links[run.link].played = true;
      if (profile) {
        markProfileLinkPlayed(profile, run.link);
        await saveProfile(folder, family, profile);
      }
    }
    next = campaignFindMission(campaign, run.period, run.link, 0);
    if ((run.kind === RunKind.explore || run.kind === RunKind.family) && next >= 0) {
      if (run.link >= 0 && run.link < links.length) {
        if (links[run.link].choiceCount < 2) {
          nextRun.previousLink = run.link;
          nextRun.link = next;
          nextRun.missionId = links[next].missionId;
        } else {
          choicePending = true;
        }
      }
    } else if (run.missionId === LARGE_TOMB_MISSION && state && profile?.suffix) {
      recordLargeTombPosition(state, profile);
      await saveProfile(folder, family, profile);
    }
  }
  if (run.isCustom) return { screen: "map-selection" };
  if (next >= 0 && run.kind !== RunKind.single) return { screen: choicePending ? "choice" : "briefing", run: nextRun };
  if (run.kind === RunKind.family) {
    const chapter = run.period + 1;
    if (chapter === WIN_MOVIE_CHAPTER) return { screen: "main-menu", chapter, winMovie: true };
    if (chapter < PERIOD_COUNT) return { screen: "campaign-menu", chapter };
    return { screen: "main-menu", chapter };
  }
  return { screen: "main-menu" };
}

/**
 * The run after the player picks a choice of the campaign choice screen (CampaignContinue, choice window).
 * @param {{run: Object, campaign: Object, choice: number}} input the run, the campaign index and the picked choice, 1 or 2
 * @returns {?Object} the run of the chosen mission, or null when the choice leads nowhere
 */
export function runAfterChoice({ run, campaign, choice }) {
  const next = campaignFindMission(campaign, run.period, run.link, choice - 1);
  if (next < 0 || next >= campaign.links.length) return null;
  return { ...run, previousLink: run.link, link: next, missionId: campaign.links[next].missionId };
}

/**
 * Whether the victory dialog offers the continue buttons (VictoryDialogDrawForeground): after the first two missions,
 * for a custom scenario or for a campaign.
 * @param {{missionId: number, isCustom: boolean, period: number}} run the mission run
 * @returns {boolean} true when the two continue buttons appear
 */
export function continueOffered(run) {
  return run.missionId >= FIRST_CONTINUE_MISSION || run.isCustom || run.period !== 0;
}

/**
 * Reads one signed byte of a saved chunk.
 * @param {Object} sections the sections of the parsed game file
 * @param {string} name chunk name
 * @returns {number} the signed byte, 0 when the chunk is missing
 */
function savedByte(sections, name) {
  return ((sections[name]?.data?.[0] ?? 0) << 24) >> 24;
}

/**
 * The mission run of a city that starts: how the player came (a campaign briefing, the single mission list, a custom map or
 * a saved game) and where the campaign stands (period, link, previous link, mission id).
 * @param {{params: Object, sections: Object, campaign: ?Object}} input the start parameters of the city screen, the sections
 *   of the loaded game file and the campaign index of the family
 * @returns {{kind: number, period: number, link: number, previousLink: number, missionId: number, isCustom: boolean, mapPath: ?string}} the run
 */
export function missionRunOf({ params, sections, campaign }) {
  const missionId = savedByte(sections, "missionId");
  if (params.mapPath) {
    return { kind: RunKind.none, period: 0, link: -1, previousLink: -1, missionId, isCustom: true, mapPath: params.mapPath };
  }
  if (params.campaignLink !== undefined) {
    return {
      kind: params.isReplay ? RunKind.explore : RunKind.family, period: params.campaignPeriod ?? 0, link: params.campaignLink,
      previousLink: params.previousLink ?? -1, missionId: params.missionIndex, isCustom: false, mapPath: null,
    };
  }
  if (params.missionIndex !== undefined) {
    const link = campaign ? campaignLinkOfMission(campaign, params.missionIndex) : -1;
    return { kind: RunKind.single, period: 0, link: Math.max(link, 0), previousLink: -1, missionId: params.missionIndex, isCustom: false, mapPath: null };
  }
  return {
    kind: savedByte(sections, "gameIsReplay"), period: savedByte(sections, "campaign"), link: savedByte(sections, "campaignLink"),
    previousLink: savedByte(sections, "previousCampaignLink"), missionId, isCustom: (sections.isCustomScenario?.data?.[0] ?? 0) !== 0, mapPath: null,
  };
}
