/**
 * Start-up between choosing the game folder and the logo screen. The steps run in the native order:
 * settings and texts (WindowsStartupHostLoad), map info and the four sprite stages that draw the
 * loading picture (WindowsStartupHostLoadAssets, StartupAssetSetup), then the models, campaign,
 * trade table and reason phrases (WindowsStartupHostLoadPreIntroData). Intro movie choice:
 * WindowsStartupHostPlayIntro (see `introVideoPath`).
 */
import { parseSettings, SETTINGS_BYTES } from "../assets/settingsFile.js";
import { parseSettingsIni } from "../assets/settingsIni.js";
import { parseCampaign } from "../assets/campaignFile.js";
import { parseBuildingModel, parseFigureModel } from "../assets/modelFiles.js";
import { parseEventMessages, parseReasonPhrases, REASON_ROW_COUNT } from "../assets/eventMessages.js";
import { parseMusic } from "../assets/musicFile.js";
import { decodeText } from "../assets/binaryReader.js";
import { loadGameData } from "./gameData.js";
import { preloadInterface } from "../ui/preload.js";

/** Sprite libraries loaded at boot, in native order; each library's image ids follow the previous one's. */
export const SPRITE_LIBRARIES = Object.freeze([
  "Pharaoh_Unloaded", "SprMain", "Hyksos", "Pharaoh_General",
  "Pharaoh_Terrain", "SPHINX1A", "SPHINX1B", "SPHINX1C", "SPHINX1D",
  "SPHINX_EXTRA", "TEMPLE_NILE", "empire", "SprAmbient", "Pharaoh_Fonts",
  "Egyptian", "SprMain2", "expansion", "PyramidDummy", "CaesareumDummy",
  "LtHouseDummy", "LibMainDummy", "LibMainDummy", "LibMainDummy",
  "LibExtra", "MausCarryoverDummy", "TombThutDummy", "AbuSimbelDummy",
  "TombTutDummy", "TombSetiDummy", "TombRamDummy",
]);

/** Text group of the loading-screen status lines ("Setup" messages). */
export const LOADING_TEXT_GROUP = 11;

/** Runtime image id of the first loading picture (Load1); stages 0 to 3 use the next three ids. */
export const LOADING_STAGE_IMAGE = 509;

/**
 * Runtime image id of the picture drawn over the last stage. The host resolves it inside the
 * expansion library (DrawSpritePixels): its first image plus the id minus the system images and
 * the one reserved id.
 */
export const LOADING_BACKGROUND_IMAGE = 900;

/** Library that holds the loading background picture. */
const LOADING_BACKGROUND_LIBRARY = "expansion";

/** Runtime ids reserved before the first loaded image. */
const RESERVED_RUNTIME_IMAGES = 1;

/** Images at the start of each non-first sprite library that belong to the system bitmap set. */
const SYSTEM_IMAGE_COUNT = 200;

/** Screen height below which the low-resolution intro is used. */
const LOW_INTRO_MAX_HEIGHT = 233;

/** Settings below this RAM value start with the slower default game and scroll speed. */
const MINIMUM_RAM_FOR_DEFAULT_SPEED = 24;
/** Screens narrower than the first width start in the 640 x 480 mode, those narrower than the second in 800 x 600. */
const SCREEN_WIDTH_LOW = 800;
const SCREEN_WIDTH_MEDIUM = 1024;

/** Values the original uses when Pharaoh.inf is missing or lacks a field (SettingsLoad). */
export const DEFAULT_SETTINGS = Object.freeze({
  fullscreen: 1,
  soundEffectsEnabled: 1,
  soundMusicEnabled: 1,
  soundSpeechEnabled: 1,
  soundCityEnabled: 1,
  warnings: 1,
  tooltips: 2,
  gameSpeed: 90,
  scrollSpeed: 70,
  difficulty: 2,
  lastAdvisor: 1,
  displayMode: 1,
  ram: 15,
  cpu: 66,
  soundEffectsVolume: 100,
  soundMusicVolume: 80,
  soundSpeechVolume: 100,
  soundCityVolume: 100,
});

/** Model and table files per difficulty, indexed by settings.difficulty (0 = very easy). */
const BUILDING_MODEL_FILES = Object.freeze([
  "Pharaoh_Model_VeryEasy.txt", "Pharaoh_Model_Easy.txt", "Pharaoh_Model_Normal.txt",
  "Pharaoh_Model_Hard.txt", "Pharaoh_Model_Impossible.txt",
]);
const FIGURE_MODEL_FILES = Object.freeze([
  "Figure_model_VeryEasy.txt", "Figure_model_Easy.txt", "Figure_model_Normal.txt",
  "Figure_model_Hard.txt", "Figure_model_Impossible.txt",
]);
const TAX_MODEL_FILES = Object.freeze([
  "Tax_Sentiment_Model_VeryEasy.txt", "Tax_Sentiment_Model_Easy.txt", "Tax_Sentiment_Model_Normal.txt",
  "Tax_Sentiment_Model_Hard.txt", "Tax_Sentiment_Model_Impossible.txt",
]);

/** Row counts the original expects; a different count is reported as a warning. */
const BUILDING_ROW_COUNT = 237;
const HOUSE_ROW_COUNT = 20;
const TAX_ROW_COUNT = 26;

/** Default difficulty when the settings hold an unknown value. */
const FALLBACK_DIFFICULTY = 2;

/**
 * Ordered start-up steps (StartupAssetSetup and the data loads after it). `libraries` lists sprite library indices (in SPRITE_LIBRARIES),
 * `stage` is the loading picture shown after the step, `textEntry` the status line of group LOADING_TEXT_GROUP.
 */
export const STARTUP_STEPS = Object.freeze([
  Object.freeze({ id: "settings", label: "Reading settings" }),
  Object.freeze({ id: "texts", label: "Loading game texts" }),
  Object.freeze({ id: "mapInfo", label: "Reading map information" }),
  Object.freeze({ id: "folders", label: "Preparing save folders" }),
  Object.freeze({ id: "sprites0", libraries: [0], stage: 0, textEntry: 7 }),
  Object.freeze({ id: "sprites1", libraries: [1], stage: 1, textEntry: 8 }),
  Object.freeze({ id: "sprites2", libraries: [2], stage: 2, textEntry: 9 }),
  Object.freeze({ id: "sprites3", libraries: [3, 4, 5, 6, 7], stage: 3, textEntry: 10 }),
  Object.freeze({
    id: "spritesAll",
    libraries: Array.from({ length: SPRITE_LIBRARIES.length - 8 }, (_, index) => index + 8),
    stage: 3,
    textEntry: 11,
    background: true,
  }),
  Object.freeze({ id: "buildingModel", label: "Loading building models" }),
  Object.freeze({ id: "figureModel", label: "Loading figure models" }),
  Object.freeze({ id: "taxModel", label: "Loading tax sentiment model" }),
  Object.freeze({ id: "campaign", label: "Loading campaign" }),
  Object.freeze({ id: "trade", label: "Loading trade recommendations" }),
  Object.freeze({ id: "reasons", label: "Loading reason phrases" }),
  Object.freeze({ id: "events", label: "Loading event messages" }),
  Object.freeze({ id: "music", label: "Loading music table" }),
]);

/** Returns the native intro movie for a screen height, as a path in the game folder (not checked for existence). */
export function introVideoPath(settings, screenHeight) {
  void settings; // The original chooses only by height.
  return screenHeight < LOW_INTRO_MAX_HEIGHT
    ? "BINKS/low/intro.bik"
    : "BINKS/High/Intro_big.bik";
}

/** Returns the system-image count skipped by a library: only non-first libraries whose first bitmap is system.bmp. */
export function systemImageSkip(libraryIndex, sg3) {
  const first = sg3.bitmaps[0]?.name;
  return libraryIndex !== 0 && first === "system.bmp" ? SYSTEM_IMAGE_COUNT : 0;
}

/**
 * Appends one library to the runtime image table in load order. `sg3` is the parsed library or null when
 * the file is missing (it then takes no image ids, as in the original).
 */
export function appendRuntimeImage(table, name, sg3) {
  const libraryIndex = table.length;
  const skip = sg3 ? systemImageSkip(libraryIndex, sg3) : 0;
  const count = sg3 ? Math.max(0, sg3.images.length - skip) : 0;
  const first = table.length ? table[table.length - 1].last + 1 : 1;
  table.push({ name, first, count, last: first + count - 1, skip });
  return table;
}

/**
 * Appends one library's image tags (SpriteLibraryRead): every group whose first image lies past the
 * skipped system images takes the next tag, in group order. A missing library takes no tags.
 */
export function appendImageTags(tags, name, sg3, skip) {
  if (!sg3) return tags;
  const groups = [...sg3.groups].sort((a, b) => a.group - b.group);
  for (const { firstImage } of groups) {
    if (firstImage - skip <= 0) continue;
    tags.push({ library: name, imageIndex: firstImage - 1 });
  }
  return tags;
}

/**
 * Finds the image `offset` images after the first image of a game image tag (tags count from 1).
 * Returns { library, imageIndex } or null when no loaded library owns the tag.
 */
export function locateTagImage(tags, tag, offset = 0) {
  const entry = tags?.[tag - 1];
  return entry ? { library: entry.library, imageIndex: entry.imageIndex + offset } : null;
}

/** Finds the library and sg3 image index behind a runtime image id; null when no loaded library holds it. */
export function locateRuntimeImage(table, runtimeId) {
  const entry = table.find((item) => item.count > 0 && runtimeId >= item.first && runtimeId <= item.last);
  if (!entry) return null;
  return { library: entry.name, imageIndex: entry.skip + runtimeId - entry.first };
}

/** Finds the loading background picture in the expansion library; null when that library is missing or too short. */
export function locateLoadingBackground(table) {
  const entry = table.find((item) => item.name === LOADING_BACKGROUND_LIBRARY);
  const local = LOADING_BACKGROUND_IMAGE - SYSTEM_IMAGE_COUNT - RESERVED_RUNTIME_IMAGES;
  if (!entry || entry.count === 0 || local >= entry.count) return null;
  return { library: entry.name, imageIndex: entry.skip + local };
}

/** Parses the `{ ... }` rows of a model or table file (one row per line, comments skipped). */
export function parseBraceRows(buf) {
  const rows = [];
  for (const rawLine of decodeText(buf).split(/\r?\n/)) {
    const line = rawLine.trim();
    if (line.startsWith(";")) continue;
    const match = /\{([^}]*)\}/.exec(line);
    if (!match) continue;
    rows.push(match[1].split(",").map((part) => part.trim()).filter((part) => part !== "").map(Number));
  }
  return rows;
}

/** Returns the message text of a step: the game's status line when texts are loaded, else its English label. */
function stepMessage(step, context) {
  if (step.textEntry !== undefined && context.texts) {
    return context.texts.get(LOADING_TEXT_GROUP, step.textEntry);
  }
  return step.label ?? "Loading";
}

/** Reads a required game file, throwing an English error that names it when it is missing. */
async function requireFile(gameFolder, name) {
  const bytes = await gameFolder.tryReadBytes(name);
  if (!bytes) throw new Error(`Required game file "${name}" was not found in the game folder.`);
  return bytes;
}

/** Returns a settings object with the defaults applied to a blank record (used when Pharaoh.inf is missing). */
function defaultSettings() {
  return Object.assign(parseSettings(new ArrayBuffer(SETTINGS_BYTES)), DEFAULT_SETTINGS);
}

/**
 * Settings of a start (SettingsLoad): the defaults with the memory of Pharaoh.ini, which sets the default speeds, and the
 * display mode of the desktop's width, then the stored settings in their place, and the memory and processor values of Pharaoh.ini again.
 * @param {?ArrayBuffer} stored Pharaoh.inf, or null when it is missing
 * @param {?ArrayBuffer} ini Pharaoh.ini, or null when it is missing
 * @param {number} [screenWidth] width of the desktop in pixels
 * @returns {Object} the settings
 */
export function startSettings(stored, ini, screenWidth = SCREEN_WIDTH_MEDIUM) {
  const machine = ini ? parseSettingsIni(ini) : {};
  let settings;
  if (stored) settings = parseSettings(stored);
  else {
    settings = Object.assign(defaultSettings(), machine);
    if (settings.ram < MINIMUM_RAM_FOR_DEFAULT_SPEED) {
      settings.gameSpeed = 100;
      settings.scrollSpeed = 100;
    }
    // A desktop of 1024 pixels or more keeps the 640 x 480 default, as in the original.
    if (screenWidth >= SCREEN_WIDTH_LOW && screenWidth < SCREEN_WIDTH_MEDIUM) settings.displayMode = 2;
    settings.displayModeStart = settings.displayMode;
  }
  return Object.assign(settings, machine, { checkCd: 1, paused: 0 });
}

/** Reads Pharaoh.inf and Pharaoh.ini (both optional). */
async function loadSettingsStep(context) {
  const { gameFolder } = context;
  const [stored, ini] = [await gameFolder.tryReadBytes("Pharaoh.inf"), await gameFolder.tryReadBytes("Pharaoh.ini")];
  context.settings = startSettings(stored, ini, globalThis.screen?.width);
}

/** Loads Pharaoh_Text.eng and Pharaoh_MM.eng (both required) and creates the sprite cache. */
async function loadTextsStep(context) {
  for (const name of ["Pharaoh_Text.eng", "Pharaoh_MM.eng"]) {
    await requireFile(context.gameFolder, name);
  }
  await loadGameData(context, context.gameFolder);
}

/** Reads Pharaohmap.inf if present; the original continues without it. */
async function loadMapInfoStep(context) {
  context.mapInfo = await context.gameFolder.tryReadBytes("Pharaohmap.inf");
}

/** Creates the Save and Maps folders; a read-only folder is tolerated. */
async function prepareFoldersStep(context) {
  for (const folder of ["Save", "Maps"]) {
    try {
      await context.gameFolder.ensureFolder(folder);
    } catch (error) {
      console.warn(`Folder "${folder}" unavailable:`, error.message);
    }
  }
}

/** Loads the given sprite libraries in order; missing ones take no image ids, as in the original. */
async function loadSpriteLibrariesStep(context, step) {
  context.runtimeImages ??= [];
  context.imageTags ??= [];
  for (const index of step.libraries) {
    const name = SPRITE_LIBRARIES[index];
    const present = await context.gameFolder.has(`Data/${name}.sg3`);
    const sg3 = present ? await context.sprites.library(name) : null;
    appendRuntimeImage(context.runtimeImages, name, sg3);
    const entry = context.runtimeImages.at(-1);
    // The slot keeps its tag range (native library firstTag and tagCount); a library swap rewrites the tags in place.
    entry.tagStart = context.imageTags.length;
    appendImageTags(context.imageTags, name, sg3, entry.skip);
    entry.tagCount = context.imageTags.length - entry.tagStart;
  }
  // With the last libraries in, the interface pictures are decoded like the native keeps them in memory.
  if (step.background) await preloadInterface(context);
}

/** Reads the building, figure and tax models for the chosen difficulty; the files are required. */
async function loadModelsStep(context, file) {
  const difficulty = Number.isInteger(context.settings.difficulty) &&
    context.settings.difficulty >= 0 && context.settings.difficulty < BUILDING_MODEL_FILES.length
    ? context.settings.difficulty
    : FALLBACK_DIFFICULTY;
  context.models ??= {};
  if (file === "buildingModel") {
    const name = BUILDING_MODEL_FILES[difficulty];
    const model = parseBuildingModel(await requireFile(context.gameFolder, name));
    if (model.buildings.length !== BUILDING_ROW_COUNT || model.houses.length !== HOUSE_ROW_COUNT) {
      console.warn(`${name}: ${model.buildings.length} building rows and ${model.houses.length} house rows`);
    }
    context.models.building = model;
  } else if (file === "figureModel") {
    context.models.figure = parseFigureModel(await requireFile(context.gameFolder, FIGURE_MODEL_FILES[difficulty]));
  } else {
    const rows = parseBraceRows(await requireFile(context.gameFolder, TAX_MODEL_FILES[difficulty]));
    if (rows.length !== TAX_ROW_COUNT) console.warn(`Tax sentiment model: ${rows.length} rows, expected ${TAX_ROW_COUNT}`);
    context.models.taxSentiment = rows;
  }
}

/**
 * Reloads the building, figure and tax sentiment models of the current difficulty (the model refreshes of
 * WindowsAdjustDifficulty: BuildingModelLoad, FigureModelLoad and TaxSentimentModelLoad pick the file by difficulty).
 * @param {Object} context game context with settings, gameFolder and models
 * @returns {Promise<void>}
 */
export async function reloadDifficultyModels(context) {
  await loadModelsStep(context, "buildingModel");
  await loadModelsStep(context, "figureModel");
  await loadModelsStep(context, "taxModel");
}

/** Startup step handlers keyed by step id. */
const HANDLERS = Object.freeze({
  settings: loadSettingsStep,
  texts: loadTextsStep,
  mapInfo: loadMapInfoStep,
  folders: prepareFoldersStep,
  buildingModel: (context) => loadModelsStep(context, "buildingModel"),
  figureModel: (context) => loadModelsStep(context, "figureModel"),
  taxModel: (context) => loadModelsStep(context, "taxModel"),
  campaign: async (context) => {
    context.campaign = parseCampaign(await requireFile(context.gameFolder, "campaign.txt"));
  },
  trade: async (context) => {
    context.tradeRecommendations = parseBraceRows(await requireFile(context.gameFolder, "trade_recommends.txt"));
  },
  reasons: async (context) => {
    const rows = parseReasonPhrases(await requireFile(context.gameFolder, "auto reason phrases.txt"));
    if (rows.length !== REASON_ROW_COUNT) console.warn(`Reason table: ${rows.length} rows, expected ${REASON_ROW_COUNT}`);
    context.reasonTable = rows;
  },
  events: async (context) => {
    const bytes = await context.gameFolder.tryReadBytes("eventmsg.txt");
    context.eventMessages = bytes ? parseEventMessages(bytes) : new Map();
  },
  music: async (context) => {
    const bytes = await context.gameFolder.tryReadBytes("music.txt");
    context.musicTable = bytes ? parseMusic(bytes) : [];
  },
});

/**
 * Runs the start-up sequence and stores its results on `context` (settings, texts, messages, sprites, campaign,
 * models, tradeRecommendations, reasonTable, eventMessages, musicTable, runtimeImages, mapInfo).
 * `onProgress({ index, total, fraction, id, message, stage, background })` is called after each step.
 * Required game files that are missing throw an English error.
 */
export async function runStartup(context, { onProgress = () => {} } = {}) {
  context.runtimeImages = [];
  context.imageTags = [];
  const total = STARTUP_STEPS.length;
  for (const [index, step] of STARTUP_STEPS.entries()) {
    if (step.libraries) await loadSpriteLibrariesStep(context, step);
    else await HANDLERS[step.id](context);
    onProgress({
      index,
      total,
      fraction: (index + 1) / total,
      id: step.id,
      message: stepMessage(step, context),
      stage: step.stage ?? null,
      background: step.background === true,
    });
  }
}
