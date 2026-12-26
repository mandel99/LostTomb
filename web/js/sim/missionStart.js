/**
 * Start of a campaign mission: the player values the original sets after it loads the mission scenario.
 * Original owners: game/scenario/ScenarioStartMission.c (ScenarioStartMission, campaign branch) and
 * game/scenario/CampaignRecords.c (MissionRecordsStore, MissionRecordsApply, the personal savings part).
 *
 * The scenario of a campaign mission comes from mission1.pak with the funds of a normal game; the start scales them by the
 * difficulty, sets the kingdom favor of the difficulty, takes over the savings of the last mission and derives the rank
 * and salary.
 *
 * The tutorial rule flags of the start are set by enableTutorialRules (tutorialFlags.js). The start also sets the two
 * saved cells of the early missions: firstTutorialActive in the first mission and tutorialCounter in the first five,
 * which keeps the world map closed (EditorCityEnter) until the scribe tutorial clears it. The walker action
 * initialisation of the native start (WalkerActionProfileInitialize) only resets the timing profiler of the walker
 * actions, which has no game effect; the web keeps no such profiler.
 */
import { adjustByPercentage } from "./percentage.js";
import { META } from "../assets/saveFile.js";
import { enableTutorialRules } from "./tutorialFlags.js";
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { saveProfile } from "../core/profiles.js";
import { placeBuilding } from "./construction.js";
import { completeRoyalTomb } from "./royalTombProgress.js";
import { completeLibrary, completeLighthouse, completeMausoleum } from "./monumentCompletion.js";
import { royalTombPartTotal } from "./royalTombRecords.js";
import { gridTileOfMap } from "../render/cityGeometry.js";
import { DIFFICULTY_PERCENTAGES, STARTING_FAVOR, SALARY_BY_RANK, MAX_RANK, ScenarioStart } from "./newGame.js";
import { LEGION_KINDS, NO_LEGION, bindMissionRecords, missionRecordsOf } from "./missionRecords.js";

/** The mission whose start sets the first-mission cell (ScenarioStartMission, tutorialFirstMission). */
const FIRST_MISSION = 0;
/** Last mission whose start sets the cell that keeps the world map closed (ScenarioStartMission, tutorialFirstFive). */
const LAST_MISSION_WITHOUT_WORLD_MAP = 4;
/** Text group of the per-mission record options ("1,0,0,0   // mission 12"). */
export const MISSION_RECORD_TEXT_GROUP = 307;
/** Position of the savings flag in a record option text. */
const SAVINGS_OPTION = 0;
/** Position of the option that records the monument places (the fourth option of the text). */
const POSITIONS_OPTION = 6;
/** The option value that turns it on. */
const POSITIONS_ON = "1";
/** Words of the profile suffix (MissionSpecialPositions) by name, in file order. */
const PositionWord = Object.freeze({
  smallRoyalTombX: 0, smallRoyalTombY: 1, mediumRoyalTombX: 2, mediumRoyalTombY: 3, largeRoyalTombX: 4, largeRoyalTombY: 5,
  mausoleumXAndOrientation: 6, mausoleumY: 7, sunTempleX: 8, sunTempleY: 9, lighthouseX: 10, lighthouseY: 11,
});
/** Bits the mausoleum orientation moves up in its word (the orientation sits above the 13 coordinate bits). */
const ORIENTATION_SHIFT = 13;
/** Offsets from the building position to the stored monument place, by building type (MissionRecordsStore). */
const PLACE_OFFSETS = Object.freeze({
  [BuildingType.AlexandriaLibrary]: { dx: -4, dy: 2 },
  [BuildingType.SmallRoyalTomb]: { dx: -5, dy: 6 },
  [BuildingType.MediumRoyalTomb]: { dx: -6, dy: 8 },
  [BuildingType.LargeRoyalTomb]: { dx: 1, dy: 17 },
});
/** Words that take the place of a building type: [x word, y word]. */
const PLACE_WORDS = Object.freeze({
  [BuildingType.AlexandriaLibrary]: [PositionWord.sunTempleX, PositionWord.sunTempleY],
  [BuildingType.SmallRoyalTomb]: [PositionWord.smallRoyalTombX, PositionWord.smallRoyalTombY],
  [BuildingType.MediumRoyalTomb]: [PositionWord.mediumRoyalTombX, PositionWord.mediumRoyalTombY],
  [BuildingType.LargeRoyalTomb]: [PositionWord.largeRoyalTombX, PositionWord.largeRoyalTombY],
});
/** Mask of a 16-bit word. */
const WORD = 65535;
/** The character that turns an option on. */
const OPTION_ON = "1";

/**
 * The open-play byte at the end of a mission or scenario start (ScenarioStartMission: the byte after the monument era
 * becomes 1 when it was 1, else 0). The scenario section bytes are changed in place, so the save keeps the new value.
 * @param {{scenario?: {data: Uint8Array}}} sections parsed sections of the started game
 * @returns {void}
 */
export function normalizeOpenPlay(sections) {
  const data = sections.scenario?.data;
  if (!data || data.length <= META.openPlay) return;
  data[META.openPlay] = data[META.openPlay] === 1 ? 1 : 0;
}

/**
 * Writes the mission and the campaign position of a mission start into the sections of its package file. The missions of
 * the package hold no mission id of their own (the byte is 0 in each), so the native ScenarioStartMission puts the
 * settings cells and the replay kind back after the load, and CampaignMissionLoad keeps the chosen difficulty; every
 * mission rule and every later save reads these chunks. Several package files carry a set custom-scenario word, which the
 * native start clears after the load.
 * @param {Object} sections parsed sections of the started mission (changed in place)
 * @param {{missionId: number, period: number, link: number, previousLink: number, kind: number}} run the mission run
 * @param {number} difficulty the chosen difficulty (0 very easy to 4 very hard)
 * @returns {void}
 */
export function storeMissionPosition(sections, run, difficulty) {
  const bytes = { missionId: run.missionId, campaign: run.period, campaignLink: run.link, previousCampaignLink: run.previousLink, gameIsReplay: run.kind };
  for (const [name, value] of Object.entries(bytes)) {
    if (sections[name]?.data?.length) sections[name].data[0] = value & BYTE;
  }
  sections.isCustomScenario?.data?.fill(0);
  // The difficulty chunk is a 32-bit word; its values fit the low byte.
  if (sections.difficulty?.data?.length) sections.difficulty.data.fill(0).fill(difficulty, 0, 1);
}

/**
 * Applies the campaign start to the player of a freshly loaded mission (ScenarioStartMission, not custom).
 * @param {Object} state city state with city, scenarioMetadata, missionId, tutorialFlags and menuFlags; the start
 *   also sets its firstTutorialActive and tutorialCounter cells
 * @param {{difficulty: number, personalSavingsLastMission: number}} settings the difficulty and the savings carried over
 * @returns {{startingFavor: number}} the favor the start set (the settings field of the same name)
 */
export function startCampaignMission(state, { difficulty, personalSavingsLastMission }) {
  const city = state.city;
  city.treasury = adjustByPercentage(city.treasury, DIFFICULTY_PERCENTAGES[difficulty]);
  const startingFavor = STARTING_FAVOR[difficulty];
  city.kingdomRating = startingFavor;
  city.personalSavings = personalSavingsLastMission;
  const spec = ScenarioStart.initialRank;
  const data = state.scenarioMetadata?.data;
  const rank = data ? new DataView(data.buffer, data.byteOffset, data.byteLength).getInt16(spec.offset, true) : 0;
  city.initialRank = rank;
  city.rankClamped = Math.min(rank, MAX_RANK);
  city.salary = SALARY_BY_RANK[city.rankClamped];
  city.difficulty = difficulty;
  // A campaign mission is never a custom map here: the first mission and the first five missions set their cells, and
  // the tutorial rules of the mission set the flags.
  const missionId = state.missionId ?? 0;
  state.firstTutorialActive = missionId === FIRST_MISSION ? 1 : 0;
  state.tutorialCounter = missionId <= LAST_MISSION_WITHOUT_WORLD_MAP ? 1 : 0;
  enableTutorialRules(state, missionId);
  return { startingFavor };
}

/**
 * The savings a mission starts with (MissionRecordsApply): the savings stored at the end of the last mission when the
 * record options of this mission carry them over, else none.
 * @param {{texts: {get: Function}, missionRecords?: Object}} context application context
 * @param {number} missionId the mission about to start
 * @returns {number} the savings of the last mission
 */
export function carriedSavings(context, missionId) {
  const options = context.texts.get(MISSION_RECORD_TEXT_GROUP, missionId) ?? "";
  return options[SAVINGS_OPTION] === OPTION_ON ? missionRecordsOf(context).finished.savings : 0;
}

/**
 * Stores the personal savings and the best legion of each kind of the finished city for the next mission (the first half
 * of MissionRecordsStore): among the legions in use (formations 1 to 49), the infantry, the archers and the other
 * legions each keep the one with the highest strength, the larger company winning a tie; the record holds its legion id
 * (255 without one), its strength as the experience and its member count as the soldiers. They go to the finished
 * record of the program (missionRecords.js).
 * @param {{missionRecords?: Object}} context application context
 * @param {Object} state city state with city and formations
 * @returns {void}
 */
export function storeMissionSavings(context, state) {
  const best = Array.from({ length: LEGION_KINDS }, () => ({ value: -1, index: -1, tieBreaker: 0 }));
  const formations = state.formations ?? [];
  for (let index = 1; index < FORMATION_SLOTS; index++) {
    const formation = formations[index];
    if (!formation || formation.state !== 1 || !formation.isLegion) continue;
    const slot = formation.walkerType === INFANTRY_WALKER ? 0 : formation.walkerType === ARCHER_WALKER ? 1 : 2;
    const value = formation.strength ?? 0;
    const tieBreaker = (formation.memberCount ?? 0) & BYTE;
    if (value > best[slot].value || (value === best[slot].value && tieBreaker > best[slot].tieBreaker)) {
      Object.assign(best[slot], { value, tieBreaker, index });
    }
  }
  const { finished } = missionRecordsOf(context);
  finished.savings = state.city.personalSavings;
  best.forEach((winner, kind) => Object.assign(finished.legions[kind], {
    legionId: winner.index < 0 ? NO_LEGION.legionId : formations[winner.index].legionId,
    experience: winner.value,
    soldiers: winner.tieBreaker,
  }));
}


/**
 * Writes the places of the finished monuments into the profile (the second half of MissionRecordsStore) when the record
 * options of the mission ask for it, and saves the profile.
 * @param {{texts: {get: Function}, profile: ?Object, gameFolder: Object, playerName: string}} context application context
 * @param {Object} state city state with buildings
 * @param {number} missionId the finished mission
 * @returns {Promise<void>} resolves when the profile is saved
 */
export async function storeMonumentPlaces(context, state, missionId) {
  const profile = context.profile;
  if (!profile?.suffix) return;
  const options = context.texts.get(MISSION_RECORD_TEXT_GROUP, missionId) ?? "";
  if (options[POSITIONS_OPTION] !== POSITIONS_ON) return;
  const words = profile.suffix;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!building || building.state !== BuildingState.InUse) continue;
    const type = building.buildingType;
    if (type === BuildingType.Mausoleum) {
      words[PositionWord.mausoleumY] = building.originY & WORD;
      words[PositionWord.mausoleumXAndOrientation] = (building.originX | (building.mausoleumOrientation << ORIENTATION_SHIFT)) & WORD;
    } else if (type === BuildingType.Lighthouse) {
      const parent = state.buildings[id - building.subtype];
      words[PositionWord.lighthouseX] = parent.x & WORD;
      words[PositionWord.lighthouseY] = parent.y & WORD;
    } else if (PLACE_WORDS[type]) {
      const { dx, dy } = PLACE_OFFSETS[type];
      const [xWord, yWord] = PLACE_WORDS[type];
      words[xWord] = (building.x + dx) & WORD;
      words[yWord] = (building.y + dy) & WORD;
    }
  }
  await saveProfile(context.gameFolder, context.playerName, profile);
}

/** Position of the option that selects the kind of monuments to carry (the third option of the text) and its two kinds. */
const MONUMENT_OPTION = 4;
const TOMB_KIND = "V";
const WONDER_KIND = "A";
/** The mission whose carried library and lighthouse are recreated, and the mask of the mausoleum's x coordinate (13 bits). */
const WONDER_MISSION = 51;
const MAUSOLEUM_X_MASK = 8191;
/** Position of the option that keeps the legions (the second option of the text). */
const LEGION_OPTION = 2;
const LEGION_KEPT = "1";
/** Formation slots scanned for the carried legions (native 50), the infantry and archer walker types (native Infantry 12
 * and Archer 11) and the byte mask of the member count. */
const FORMATION_SLOTS = 50;
const INFANTRY_WALKER = 12;
const ARCHER_WALKER = 11;
const BYTE = 255;
/** First missions from which the medium and the large royal tomb are carried. */
const MEDIUM_TOMB_FROM = 40;
const LARGE_TOMB_FROM = 41;

/**
 * Takes over the records of the last mission when a game starts (MissionRecordsApply, the last step of every start: a
 * campaign mission and a custom map alike, with the mission id of the settings): the started record becomes a copy of the
 * finished one without its savings, which carriedSavings hands to the settings; the recorded monuments (mausoleum, library,
 * lighthouse, royal tombs) are placed at their stored places and completed; the started legions are cleared unless the
 * mission keeps legions, which also decides whether the legion message of the tutorials may still come.
 * @param {{texts: {get: Function}, profile: ?Object, missionRecords?: Object}} context application context
 * @param {{state: Object, grids: Object, models: Object, missionId: number, imageOf?: Function}} city the new city, its grids,
 *   the building models, the mission id of the settings and the picture a placed building type gets
 * @returns {{placed: number[]}} the record ids of the monuments placed
 */
export function applyMissionRecords(context, { state, grids, models, missionId, imageOf }) {
  const options = context.texts.get(MISSION_RECORD_TEXT_GROUP, missionId) ?? "";
  const words = context.profile?.suffix;
  const placed = [];
  const records = missionRecordsOf(context);
  const { finished, started } = records;
  started.legions.forEach((legion, kind) => Object.assign(legion, finished.legions[kind]));
  started.savings = 0;
  /** Places a kept monument at a stored place without paying (RecreateMonument) and completes it with `complete`. */
  const recreate = (type, x, y, complete) => {
    const cell = gridTileOfMap(x, y, state.gridStart);
    const result = placeBuilding(grids, state, type, cell.x, cell.y, { ...models, [type]: { ...models[type], image: imageOf?.(type) } });
    if (!result.ok) return;
    // The original adds the kept monument to the map without paying for it.
    state.city.treasury += result.cost;
    complete(result.id);
    placed.push(result.id);
  };
  if (options[MONUMENT_OPTION] === WONDER_KIND && words) {
    const mausoleumX = toSigned(words[PositionWord.mausoleumXAndOrientation]);
    if (mausoleumX !== 0 && words[PositionWord.mausoleumY] !== 0) {
      recreate(BuildingType.Mausoleum, words[PositionWord.mausoleumXAndOrientation] & MAUSOLEUM_X_MASK, toSigned(words[PositionWord.mausoleumY]),
        (id) => completeMausoleum(state.buildings, id));
    }
    if (missionId === WONDER_MISSION) {
      if (words[PositionWord.sunTempleX] && words[PositionWord.sunTempleY]) {
        recreate(BuildingType.AlexandriaLibrary, toSigned(words[PositionWord.sunTempleX]), toSigned(words[PositionWord.sunTempleY]),
          (id) => completeLibrary(state.buildings, id));
      }
      if (words[PositionWord.lighthouseX] && words[PositionWord.lighthouseY]) {
        recreate(BuildingType.Lighthouse, toSigned(words[PositionWord.lighthouseX]), toSigned(words[PositionWord.lighthouseY]),
          (id) => completeLighthouse(state.buildings, id));
      }
    }
  } else if (options[MONUMENT_OPTION] === TOMB_KIND && words) {
    const places = [
      [BuildingType.SmallRoyalTomb, PositionWord.smallRoyalTombX, 0],
      [BuildingType.MediumRoyalTomb, PositionWord.mediumRoyalTombX, MEDIUM_TOMB_FROM],
      [BuildingType.LargeRoyalTomb, PositionWord.largeRoyalTombX, LARGE_TOMB_FROM],
    ];
    for (const [type, word, from] of places) {
      const x = words[word];
      const y = words[word + 1];
      if (!x || !y || missionId < from) continue;
      recreate(type, toSigned(x), toSigned(y), (id) => completeRoyalTomb(state.buildings, id, royalTombPartTotal(type)));
    }
  }
  const kept = options[LEGION_OPTION] === LEGION_KEPT;
  if (!kept) {
    for (let kind = 0; kind < LEGION_KINDS; kind += 1) Object.assign(started.legions[kind], NO_LEGION);
  }
  // Fort placement takes the started soldiers and keeps their legion ids free (fortLegion.js); the finished records stay
  // for the undo of a fort.
  bindMissionRecords(state, records);
  state.tutorialLegionsMessagePosted = kept ? 0 : 1;
  return { placed };
}

/**
 * Reads a stored 16-bit word as a signed number (the place words carry raw bits that the calls sign-extend).
 * @param {number} word the word
 * @returns {number} the signed value
 */
function toSigned(word) {
  return (word << 16) >> 16;
}
