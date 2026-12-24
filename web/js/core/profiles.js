/**
 * Family (player) profiles stored in the game folder exactly like the original:
 * `Save/<name>.dat` holds the campaign record, `Save/<name>/` the family's saved games.
 * Original owners: game/ui/PlayerSelection.c, PlayerProfileActions.c.
 */
import { parseProfile, serializeProfile, storedSavedGamePath } from "../assets/profileFile.js";
import { createCampaignProfile } from "../sim/campaign.js";

const SAVE_FOLDER = "Save";
const PROFILE_EXTENSION = ".dat";
const SAVE_EXTENSION = ".sav";

/** Removes surrounding spaces from a typed family name (PlayerNameTrim). */
export function trimPlayerName(name) {
  return name.trim();
}

/** Lists family names (file names without extension), sorted case-insensitively. */
export async function listProfiles(gameFolder) {
  const files = await gameFolder.list(SAVE_FOLDER, PROFILE_EXTENSION);
  return files
    .map((file) => file.slice(0, -PROFILE_EXTENSION.length))
    .sort(compareFileNames);
}

/**
 * File name order of the game (FileListCompareCaseInsensitive): the characters are compared by their codes, with the
 * English capitals taken as small letters.
 * @param {string} a first name
 * @param {string} b second name
 * @returns {number} below zero, zero or above zero like Array.sort
 */
export function compareFileNames(a, b) {
  const small = (name) => name.replace(/[A-Z]/g, (letter) => letter.toLowerCase());
  const first = small(a);
  const second = small(b);
  if (first === second) return 0;
  return first < second ? -1 : 1;
}

/** Path of a family's profile record. */
export function profilePath(name) {
  return `${SAVE_FOLDER}/${name}${PROFILE_EXTENSION}`;
}

/** Folder holding a family's saved games. */
export function familyFolder(name) {
  return `${SAVE_FOLDER}/${name}`;
}

/** Loads and parses a family's profile record. */
export async function loadProfile(gameFolder, name) {
  return parseProfile(await gameFolder.readBytes(profilePath(name)));
}

/** Writes a family's profile record back to its file. */
export async function saveProfile(gameFolder, name, profile) {
  await gameFolder.writeBytes(profilePath(name), serializeProfile(profile));
}

/** Returns true when a family with this name already exists (case-insensitive like Windows). */
export async function profileExists(gameFolder, name) {
  return gameFolder.has(profilePath(name));
}

/** Creates a new family from campaign.txt, writes its record and returns the profile. */
export async function createFamily(gameFolder, name) {
  const campaign = await gameFolder.readBytes("campaign.txt");
  const profile = createCampaignProfile(name, campaign);
  await saveProfile(gameFolder, name, profile);
  await gameFolder.ensureFolder(familyFolder(name));
  return profile;
}

/** Lists a family's saved games (file names without extension) in the order of the file window (FileSelectorInitialize). */
export async function listSavedGames(gameFolder, name) {
  const files = await gameFolder.list(familyFolder(name), SAVE_EXTENSION);
  return files.map((file) => file.slice(0, -SAVE_EXTENSION.length)).sort(compareFileNames);
}

/**
 * Finds the file of the saved game a family continues. The profile stores the path with one byte a character, so the name of
 * a family or a city with other letters does not come back whole: then the save whose stored form is the path is taken.
 * @param {Object} gameFolder game folder with has and list
 * @param {string} name family name
 * @param {string} storedPath saved-game path of the profile
 * @returns {Promise<string>} path of the file, empty when there is none
 */
export async function findContinuedGame(gameFolder, name, storedPath) {
  if (storedPath === "") return "";
  if (await gameFolder.has(storedPath)) return storedPath;
  const paths = (await listSavedGames(gameFolder, name)).map((save) => `${familyFolder(name)}/${save}${SAVE_EXTENSION}`);
  return paths.find((path) => storedSavedGamePath(path) === storedPath) ?? "";
}

/** Deletes a family: its record, every saved game and then its folder (PlayerSelectionConfirmDelete). */
export async function deleteFamily(gameFolder, name) {
  await gameFolder.deleteFile(profilePath(name));
  for (const save of await listSavedGames(gameFolder, name)) {
    await gameFolder.deleteFile(`${familyFolder(name)}/${save}${SAVE_EXTENSION}`);
  }
  await gameFolder.deleteFolder(familyFolder(name));
}
