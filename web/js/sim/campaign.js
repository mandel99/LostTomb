/**
 * Campaign index and its queries.
 * Original owners: game/scenario/CampaignFile.c (CampaignLoad), CampaignProfileLoad.c,
 * CampaignAvailability.c, CampaignStart.c (CampaignFindMission, SettingsStartCampaign)
 * and game/ui/CampaignMenu.c (CampaignBriefingMessageId).
 *
 * The index is always rebuilt from campaign.txt; a profile only contributes the
 * "played" flags through its mission records, exactly like the original loader.
 */
import { parseCampaign } from "../assets/campaignFile.js";
import { createProfile } from "../assets/profileFile.js";
import { parseMissionPak } from "../assets/missionPak.js";
import { parseSaveGame, scenarioInfo, scenarioRating } from "../assets/saveFile.js";

/** Modes of the campaign menu. */
export const CampaignMenuMode = Object.freeze({ Family: 0, ExploreHistory: 1 });

/** Number of campaign periods (the bracketed sections of campaign.txt). */
export const PERIOD_COUNT = 9;

/** Periods that play an intro movie before their first mission. */
export const PERIODS_WITH_MOVIE = 5;

/** Section names of the periods, in period order. */
const PERIOD_SECTIONS = Object.freeze([
  "PREDYNASTIC_PERIOD",
  "ARCHAIC_PERIOD",
  "OLD_KINGDOM",
  "MIDDLE_KINGDOM",
  "NEW_KINGDOM",
  "VALLEY_OF_THE_KINGS",
  "RAMSES_II",
  "ANCIENT_CONQUERORS",
  "CLEOPATRAS_ALEXANDRIA",
]);

/** Mission id used by a choice screen that has no mission line before it. */
export const CHOICE_ONLY_MISSION = 127;

/** Capacity of the campaign index. */
const INDEX_CAPACITY = 100;

/** Message ids: briefings start at this offset in Pharaoh_MM. */
const BRIEFING_MESSAGE_BASE = 200;
/** Last intro message id that is not shifted for classical names. */
const LAST_UNSHIFTED_INTRO = 438;
/** Shift of intro messages when classical names are enabled. */
const CLASSICAL_NAMES_SHIFT = 15;

/** Default choice positions of an initialized link. */
const FIRST_CHOICE_COORDINATE = 50;
const CHOICE_COORDINATE_STEP = 50;

/** Returns a freshly initialized link (CampaignLinkInitialize). */
function emptyLink() {
  return {
    period: 255,
    pathId: 0,
    mergeIds: [],
    mergeBytes: [0, 0, 0, 0, 0],
    introId: -1,
    missionId: -1,
    transitionTextId: -1,
    textId: -1,
    backgroundId: -1,
    choices: [0, 1].map((slot) => ({
      x: FIRST_CHOICE_COORDINATE + slot * CHOICE_COORDINATE_STEP,
      y: FIRST_CHOICE_COORDINATE + slot * CHOICE_COORDINATE_STEP,
      textId: -1,
      pathId: 0,
    })),
    choiceCount: 0,
    played: false,
  };
}

/**
 * Builds the campaign links from parsed campaign.txt (CampaignLoad).
 * Like the original, the choice-screen background and text carry over to later links.
 */
export function buildCampaignLinks(parsed) {
  const links = [];
  let pending = emptyLink();

  /** Appends the pending link and resets its per-mission fields. */
  const flush = () => {
    if (pending.missionId < 0 || links.length >= INDEX_CAPACITY) return;
    links.push(structuredClone(pending));
    Object.assign(pending, { mergeIds: [], introId: -1, pathId: 0, missionId: -1, transitionTextId: -1, choiceCount: 0 });
  };

  for (const period of parsed.periods) {
    const periodIndex = PERIOD_SECTIONS.indexOf(period.name.toUpperCase());
    if (periodIndex < 0) continue;
    flush();
    pending.period = periodIndex;
    for (const mission of period.missions) {
      if (mission.missionId !== null) {
        flush();
        pending.missionId = mission.missionId;
        pending.introId = mission.introMovieId ?? -1;
        pending.transitionTextId = mission.transitionTextId ?? -1;
        pending.pathId = mission.pathId ?? 0;
        pending.mergeIds = mission.mergePathIds.slice(0, 5);
        // The original overwrites only the parsed merge slots; older ones stay in the record bytes.
        pending.mergeIds.forEach((id, slot) => (pending.mergeBytes[slot] = id));
      } else if (pending.missionId < 0) {
        pending.missionId = CHOICE_ONLY_MISSION;
      }
      if (mission.choiceScreen) {
        pending.backgroundId = mission.choiceScreen.backgroundId;
        pending.textId = mission.choiceScreen.titleTextId;
      }
      for (const choice of mission.choices.slice(0, 2 - pending.choiceCount)) {
        pending.choices[pending.choiceCount++] = { ...choice };
      }
    }
  }
  flush();
  return links;
}

/**
 * Builds the campaign of a family: links from campaign.txt, played flags from the
 * profile's mission records (CampaignProfileLoad uses the link index as the record index).
 */
export function loadCampaign(campaignTxt, profile = null) {
  const parsed = parseCampaign(campaignTxt);
  const links = buildCampaignLinks(parsed);
  if (profile) {
    parsed.missionNames.forEach((_, index) => {
      if (links[index]) links[index].played = (profile.missionRecords[index]?.used ?? 0) !== 0;
    });
  }
  return { links, missionNames: parsed.missionNames };
}

/** Reads campaign.txt from the game folder and applies the profile's played flags. */
export async function readCampaign(gameFolder, profile = null) {
  return loadCampaign(await gameFolder.readBytes("campaign.txt"), profile);
}

/**
 * Finds the next link of a period reachable from a previous link and choice (CampaignFindMission).
 * Returns the link index or -1.
 */
export function campaignFindMission(campaign, period, previousIndex = -1, choiceIndex = 0) {
  const { links } = campaign;
  let targetPath = 0;
  if (previousIndex >= 0) {
    if (previousIndex >= links.length) return -1;
    const previous = links[previousIndex];
    targetPath = previous.choiceCount > 0 ? previous.choices[choiceIndex].pathId : previous.pathId;
  } else {
    previousIndex = -1;
  }
  for (let candidate = previousIndex + 1; candidate < links.length; candidate++) {
    const link = links[candidate];
    if (link.period !== period) continue;
    if (link.pathId === 0 || link.pathId === targetPath) return candidate;
    if (link.mergeIds.includes(targetPath)) return candidate;
  }
  return -1;
}

/** True when a period can be explored: later periods always, else a played last mission (CampaignPeriodOpen). */
export function campaignPeriodOpen(campaign, period) {
  if (period > 4) return true;
  return campaign.links.some(
    (link, index) => link.period === period && link.played && campaignFindMission(campaign, period, index, 0) < 0,
  );
}

/** True when any mission of the campaign was played (CampaignAnyMissionPlayed). */
export function campaignAnyMissionPlayed(campaign) {
  return campaign.links.some((link) => link.played);
}

/** True when any of the nine periods is open (CampaignAnyPeriodOpen). */
export function campaignAnyPeriodOpen(campaign) {
  for (let period = 0; period < PERIOD_COUNT; period++) {
    if (campaignPeriodOpen(campaign, period)) return true;
  }
  return false;
}

/** True when the selected link offers a choice of two paths (CampaignHasChoices). */
export function campaignHasChoices(campaign, linkIndex) {
  return linkIndex >= 0 && linkIndex < campaign.links.length && campaign.links[linkIndex].choiceCount > 1;
}

/** Returns the link index of a mission id, or -1 (CampaignLinkOfMission). */
export function campaignLinkOfMission(campaign, missionId) {
  return campaign.links.findIndex((link) => link.missionId === missionId);
}

/**
 * Starts a period (SettingsStartCampaign): returns the first link and its mission id.
 * A period without a link starts mission 0.
 */
export function startCampaignPeriod(campaign, period) {
  const link = campaignFindMission(campaign, period, -1, 0);
  const missionId = link >= 0 ? campaign.links[link].missionId : 0;
  return { period, link, missionId };
}

/**
 * The screen that opens a started period (CampaignMenuStartSelected): the choice of two cities when the period begins with
 * a link that only offers a choice, otherwise the briefing of its first mission.
 * @param {{missionId: number}} run run of startCampaignPeriod
 * @returns {string} screen name
 */
export function periodStartScreen(run) {
  return run.missionId === CHOICE_ONLY_MISSION ? "mission-choice" : "briefing";
}

/**
 * Message id of the briefing before a mission (CampaignBriefingMessageId).
 * `run` holds the campaign link, mission id and whether the scenario is a custom map.
 */
export function campaignBriefingMessageId(campaign, { link, missionId, isCustomScenario = false, classicalNames = false }) {
  if (!isCustomScenario && link >= 0 && link < campaign.links.length) {
    const message = campaign.links[link].introId;
    if (!classicalNames) return message;
    if (message > LAST_UNSHIFTED_INTRO) return message + CLASSICAL_NAMES_SHIFT;
    return message + BRIEFING_MESSAGE_BASE;
  }
  if (missionId === CHOICE_ONLY_MISSION) return BRIEFING_MESSAGE_BASE;
  return missionId + BRIEFING_MESSAGE_BASE;
}

/** Entries of the individual-mission list: every mission name, in campaign order (FileListLoadOrIndex). */
export function individualMissionEntries(campaign) {
  return campaign.missionNames.map((name, missionIndex) => ({ kind: "campaign", name, missionIndex }));
}

/** Loads a campaign mission's scenario info from mission1.pak for the map-selection panel. */
export async function loadCampaignMissionInfo(context, entry) {
  context.missionPak ??= parseMissionPak(await context.gameFolder.readBytes("mission1.pak"));
  const info = scenarioInfo(parseSaveGame(context.missionPak.getScenario(entry.missionIndex)));
  return { ...info, rating: scenarioRating(info) };
}

/* ---- Profile creation ---- */

/** Byte size of one link record and the position of the link count in the profile. */
const LINK_BYTES = 64;
const LINK_COUNT_POSITION = INDEX_CAPACITY * LINK_BYTES;
/** Mission-name slots that follow the index. */
const NAME_BYTES = 50;
const NAMES_POSITION = LINK_COUNT_POSITION + 4;
const NAME_COUNT_POSITION = NAMES_POSITION + INDEX_CAPACITY * NAME_BYTES;

/** Field layout of a link record: [field, position inside the record, writer]. */
const LINK_LAYOUT = Object.freeze({
  period: 0,
  pathId: 1,
  mergeIds: 2,
  mergeCount: 7,
  introId: 8,
  missionId: 12,
  transitionTextId: 16,
  reserved: 20,
  textId: 24,
  backgroundId: 28,
  choices: 32,
  choiceCount: 56,
  played: 60,
});
/** Size of one choice inside a link record and its field positions. */
const CHOICE_BYTES = 12;
const CHOICE_LAYOUT = Object.freeze({ x: 0, y: 4, textId: 8, pathId: 10 });

/** Writes one link record. */
function writeLink(view, start, link) {
  view.setUint8(start + LINK_LAYOUT.period, link.period);
  view.setUint8(start + LINK_LAYOUT.pathId, link.pathId);
  link.mergeBytes.forEach((id, slot) => view.setUint8(start + LINK_LAYOUT.mergeIds + slot, id));
  view.setUint8(start + LINK_LAYOUT.mergeCount, link.mergeIds.length);
  view.setInt32(start + LINK_LAYOUT.introId, link.introId, true);
  view.setInt32(start + LINK_LAYOUT.missionId, link.missionId, true);
  view.setInt32(start + LINK_LAYOUT.transitionTextId, link.transitionTextId, true);
  view.setInt32(start + LINK_LAYOUT.reserved, -1, true);
  view.setInt32(start + LINK_LAYOUT.textId, link.textId, true);
  view.setInt32(start + LINK_LAYOUT.backgroundId, link.backgroundId, true);
  link.choices.forEach((choice, slot) => {
    const at = start + LINK_LAYOUT.choices + slot * CHOICE_BYTES;
    view.setInt32(at + CHOICE_LAYOUT.x, choice.x, true);
    view.setInt32(at + CHOICE_LAYOUT.y, choice.y, true);
    view.setInt16(at + CHOICE_LAYOUT.textId, choice.textId, true);
    view.setUint8(at + CHOICE_LAYOUT.pathId, choice.pathId);
  });
  view.setInt32(start + LINK_LAYOUT.choiceCount, link.choiceCount, true);
  view.setUint8(start + LINK_LAYOUT.played, link.played ? 1 : 0);
}

/**
 * Creates the profile of a new family: the campaign index and mission names from
 * campaign.txt with no mission played, an empty saved-game path and empty records.
 */
export function createCampaignProfile(name, campaignTxt) {
  const profile = createProfile(name);
  const { links, missionNames } = loadCampaign(campaignTxt);
  const bytes = profile.raw;
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  for (let slot = 0; slot < INDEX_CAPACITY; slot++) {
    writeLink(view, slot * LINK_BYTES, links[slot] ?? emptyLink());
  }
  view.setInt32(LINK_COUNT_POSITION, links.length, true);
  missionNames.slice(0, INDEX_CAPACITY).forEach((missionName, slot) => {
    const at = NAMES_POSITION + slot * NAME_BYTES;
    for (let i = 0; i < Math.min(missionName.length, NAME_BYTES - 1); i++) bytes[at + i] = missionName.charCodeAt(i) & 255;
  });
  view.setInt32(NAME_COUNT_POSITION, Math.min(missionNames.length, INDEX_CAPACITY), true);
  profile.missionNames = missionNames.slice(0, INDEX_CAPACITY);
  return profile;
}

/**
 * Marks every mission of the campaign as played, in the campaign and in the index block of the family profile
 * (native CampaignUnlockAll).
 * @param {{links: Array<{played: boolean}>}} campaign campaign with its links
 * @param {{raw: Uint8Array}|null} profile family profile, or null without one
 * @returns {void}
 */
export function unlockCampaign(campaign, profile) {
  campaign.links.forEach((link, index) => {
    link.played = true;
    if (profile?.raw) markProfileLinkPlayed(profile, index);
  });
}

/**
 * Sets the played flag of a link in the campaign index block of a family profile, the way the original saves the
 * index after a mission (MissionAdvance marks the link and saves the profile).
 * @param {{raw: Uint8Array}} profile family profile with its raw bytes
 * @param {number} linkIndex index of the link in the campaign
 * @returns {void}
 */
export function markProfileLinkPlayed(profile, linkIndex) {
  profile.raw[linkIndex * LINK_BYTES + LINK_LAYOUT.played] = 1;
}
