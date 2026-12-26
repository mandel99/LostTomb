/**
 * The windows of the end of a mission: the victory dialog over the city, the transition with the mission picture, the
 * result window of a won mission and the defeat window with its choices.
 * Original owners: game/ui/VictoryDialog.c (VictoryDialogDrawBackground, VictoryDialogDrawForeground, VictoryScreenDraw,
 * DrawDefeat), game/platform/WindowsAdvisors.c (VictoryDialogFrame, MissionEndTransitionFrame, MissionEndFrame and the
 * button tables of both windows) and game/platform/WindowsStartupDispatch.c (IntermezzoFrame, the timed window 4).
 *
 * Every window returns the answer of the player; what follows (the next mission, the menu, a replay) is up to the caller.
 * The victory movies are files of the game folder: a movie that is missing or not a readable Bink file is skipped, as the
 * original goes on when a movie does not open.
 */
import { button, el, place } from "./dom.js";
import { nativeWindow } from "./dialogs.js";
import { MenuImage } from "./menuImages.js";
import { panel, innerPanel, text, centred, multiline, penLine, gameText, runText } from "./advisors/advisorPage.js";
import { finishedMonuments, cityScore, HighScoreResult, DefeatChoice, continueOffered } from "../sim/missionEnd.js";
import { missionSpeechPath } from "../sim/missionSpeech.js";
import { SpeechPlayer } from "../assets/media.js";

/** Text groups: victory and defeat (62), results (148), transitions (147), difficulties (153), monuments (198), hints (13). */
const VICTORY_GROUP = 62;
const RESULT_GROUP = 148;
const TRANSITION_GROUP = 147;
const DIFFICULTY_GROUP = 153;
const MONUMENT_GROUP = 198;
const HINT_GROUP = 13;
/** Transition text of a mission that has none of its own (DefaultTransitionTextId). */
const DEFAULT_TRANSITION_TEXT = 37;
/** Entries of the victory group (VictoryDialog.c). */
const Entry = Object.freeze({
  title: 0, defeat: 1, clickToProceed: 2, proceed: 3, continueTwo: 4, continueFive: 5, newGame: 6, defeatBody: 16,
  replay: 37, lowerTitle: 38, lowerBody: 39, lowerDifficulty: 40,
});
/** Entries of the result group (VictoryDialog.c, ResultText*). */
const Result = Object.freeze({
  culture: 0, prosperity: 1, kingdom: 3, population: 4, treasury: 5, monuments: 6, months: 7, difficulty: 8, score: 9,
  newRecord: 10, ownKept: 11, ownBeaten: 12, otherKept: 13, otherBeaten: 14, monthsPostfix: 15, cheated: 16,
});
/** The victory dialog: panel and buttons (VictoryPanelX, VictoryPanelY and the three button places). */
const DIALOG = Object.freeze({ x: 48, y: 128, blocksWide: 34, blocksHigh: 15, width: 544, buttonBlocks: 30 });
const CONTINUE_BUTTONS = Object.freeze([{ dy: 112 }, { dy: 144 }, { dy: 176 }]);
/** The result window: the panel origin and the places of its rows (VictoryScreenDraw). */
const SCREEN = Object.freeze({ x: 48, y: 16, blocksWide: 34, blocksHigh: 27, width: 544 });
const RATING_ROWS = Object.freeze([
  [Result.culture, 180], [Result.prosperity, 200], [Result.kingdom, 220], [Result.treasury, 240], [Result.population, 260],
]);
/** Places of the defeat buttons by choice: [dx, blocks, entry] (VictoryDialogDrawForeground); the row is 96 below the panel. */
const DEFEAT_BUTTONS = Object.freeze({
  [DefeatChoice.newGame]: [[64, 26, Entry.newGame]],
  [DefeatChoice.replay]: [[64, 9, Entry.newGame], [352, 9, Entry.replay]],
  [DefeatChoice.lowerDifficulty]: [[32, 9, Entry.lowerDifficulty], [208, 9, Entry.newGame], [384, 9, Entry.replay]],
});
const DEFEAT_ROW = 96;
/** Height of a large label in game pixels. */
const LABEL_HEIGHT = 25;
/** The transition lasts a second (WindowsTimedWindowStart). */
const TRANSITION_MS = 1000;

/**
 * A large label button (DrawButton of the victory dialog) at a place of the 640 x 480 area.
 * @param {string} label the caption
 * @param {Function} onclick click handler
 * @param {number} x left in game pixels
 * @param {number} y top in game pixels
 * @param {number} blocks width in 16-pixel blocks
 * @returns {HTMLElement} the button
 */
function largeLabel(label, onclick, x, y, blocks) {
  return place(button(el("span", { "data-font": "Black" }, label), onclick, { className: "label" }), x, y, blocks * 16, LABEL_HEIGHT);
}

/**
 * Sets the mission picture behind the end windows.
 * @param {Object} context application context with sprites
 * @returns {Promise<void>} resolves when the picture is set
 */
async function setBackdrop(context) {
  const { library = "Pharaoh_Unloaded", group, offset } = MenuImage.MissionBackdrop;
  try {
    const url = await context.sprites.groupUrl(library, group, offset);
    document.documentElement.style.setProperty("--mission-end-image", `url("${url}")`);
  } catch (error) {
    console.warn("Mission picture unavailable:", error.message);
  }
}

/**
 * The victory dialog over the city: the proceed button, and after the first two missions the buttons that
 * continue for two or five years. A right-click leaves the dialog open, as the original has no other answer.
 * @param {Object} context application context with texts
 * @param {Object} run the mission run
 * @returns {Promise<string|number>} "proceed", 1 (two years) or 2 (five years)
 */
export async function openVictoryDialog(context, run) {
  const word = (entry) => gameText(context, VICTORY_GROUP, entry);
  let answer = null;
  const offered = continueOffered(run);
  while (answer === null) {
    await nativeWindow((redraw, close) => {
      const choose = (value) => () => { answer = value; close(); };
      const entries = [[Entry.proceed, "proceed"], [Entry.continueTwo, 1], [Entry.continueFive, 2]].slice(0, offered ? 3 : 1);
      return [
        panel(DIALOG.x, DIALOG.y, DIALOG.blocksWide, DIALOG.blocksHigh),
        centred(DIALOG.x, DIALOG.y + 16, DIALOG.width, word(Entry.title), "Title"),
        centred(DIALOG.x, DIALOG.y + 47, DIALOG.width, word(Entry.clickToProceed)),
        entries.map(([entry, value], index) =>
          largeLabel(word(entry), choose(value), DIALOG.x + 32, DIALOG.y + CONTINUE_BUTTONS[index].dy, DIALOG.buttonBlocks)),
      ];
    }, null);
  }
  return answer;
}

/**
 * The text the result window shows about the high-score table (DrawHighScoreResult).
 * @param {Object} context application context with texts
 * @param {{status: number, previousFamily: string}} result the high-score pass
 * @param {string} family the family name
 * @param {string} bestFamily family of the table entry of this mission
 * @returns {string} the text, or "" when none is shown
 */
function highScoreText(context, result, family, bestFamily) {
  const group = RESULT_GROUP;
  switch (result.status) {
    case HighScoreResult.cheated: return gameText(context, group, Result.cheated);
    case HighScoreResult.newRecord: return gameText(context, group, Result.newRecord);
    case HighScoreResult.ownKept: return gameText(context, group, Result.ownKept);
    case HighScoreResult.ownBeaten: return gameText(context, group, Result.ownBeaten);
    case HighScoreResult.otherBeaten: return context.texts.get(group, Result.otherBeaten, { playerName: result.previousFamily }) ?? "";
    case HighScoreResult.otherKept: return context.texts.get(group, Result.otherKept, { playerName: bestFamily }) ?? "";
    default: return "";
  }
}

/**
 * Builds the parts of the result window of a won mission (VictoryScreenDraw).
 * @param {Object} context application context with texts and fonts
 * @param {{state: Object, result: Object, family: string, bestFamily: string, transitionText: number}} input
 *   the city state, the high-score pass, the family name, the family of the table entry and the transition text id
 * @returns {Promise<Array<HTMLElement>>} the elements
 */
async function resultParts(context, { state, result, family, bestFamily, transitionText }) {
  const { x, y } = SCREEN;
  const city = state.city;
  const label = (entry) => gameText(context, RESULT_GROUP, entry);
  /** Stored text of a result entry with the spaces at its ends, which the pen of a line counts. */
  const run = (entry) => runText(context, RESULT_GROUP, entry);
  const value = (entry) => ({ [Result.culture]: city.cultureRating, [Result.prosperity]: city.prosperityRating, [Result.kingdom]: city.kingdomRating, [Result.population]: city.population }[entry] ?? city.treasury);
  const parts = [
    panel(x, y, SCREEN.blocksWide, SCREEN.blocksHigh),
    centred(x, y + 16, SCREEN.width, gameText(context, VICTORY_GROUP, Entry.title), "Title"),
    innerPanel(x + 16, y + 56, 32, 7),
    multiline(x + 32, y + 64, 496, gameText(context, TRANSITION_GROUP, transitionText), "White"),
  ];
  for (const [entry, dy] of RATING_ROWS) parts.push(...(await penLine(context, x + 40, y + dy, [{ text: run(entry) }, { number: value(entry) }], "Black")));
  const monuments = finishedMonuments(state);
  monuments.forEach(({ definitionId }, index) => parts.push(text(x + 275, y + 200 + index * 20, gameText(context, MONUMENT_GROUP, definitionId))));
  if (monuments.length) parts.push(text(x + 275, y + 180, label(Result.monuments)));
  parts.push(
    ...(await penLine(context, x + 120, y + 280, [{ text: run(Result.months) }, { number: result.months }, { text: run(Result.monthsPostfix) }], "Black")),
    ...(await penLine(context, x + 160, y + 300, [{ text: run(Result.difficulty) }, { text: runText(context, DIFFICULTY_GROUP, city.difficulty + 1) }], "Black")),
    ...(await penLine(context, x + 200, y + 320, [{ text: run(Result.score) }, { number: cityScore(state, result.months) }], "Black")),
  );
  const message = highScoreText(context, result, family, bestFamily);
  if (message) parts.push(multiline(x + 40, y + 340, SCREEN.width, message, "Black"));
  parts.push(centred(x + 16, y + 396, 512, gameText(context, HINT_GROUP, 1), "Black"));
  return parts;
}

/**
 * Builds the parts of the defeat window (DrawDefeat and the foreground buttons of VictoryDialogDrawForeground).
 * @param {Object} context application context with texts
 * @param {number} choice the DefeatChoice offered
 * @param {Function} choose callback taking the answer name of a button
 * @returns {Array<HTMLElement>} the elements
 */
function defeatParts(context, choice, choose) {
  const { x, y } = SCREEN;
  const lower = choice >= DefeatChoice.lowerDifficulty;
  const word = (entry) => gameText(context, VICTORY_GROUP, entry);
  const answers = { [Entry.newGame]: "newGame", [Entry.replay]: "replay", [Entry.lowerDifficulty]: "lowerDifficulty" };
  return [
    panel(x, y - 7, SCREEN.blocksWide, 16),
    centred(x, y + 16, SCREEN.width, word(lower ? Entry.lowerTitle : Entry.defeat), "Title"),
    multiline(x + 25, y + 48, 512, word(lower ? Entry.lowerBody : Entry.defeatBody), "Black"),
    DEFEAT_BUTTONS[choice].map(([dx, blocks, entry]) =>
      largeLabel(word(entry), () => choose(answers[entry]), DIALOG.x + dx, DIALOG.y + DEFEAT_ROW, blocks)),
  ];
}

/**
 * Plays the victory speech of the mission while the transition shows (the speech screen of the timed window).
 * @param {Object} context application context with settings and gameFolder
 * @param {Object} run the mission run
 * @returns {void}
 */
function playVictorySpeech(context, run) {
  const settings = context.settings ?? {};
  if (run.isCustom || !(settings.soundSpeechEnabled ?? 1)) return;
  const path = missionSpeechPath(run.missionId, { victory: true, classical: Boolean(settings.classicalNames) });
  if (!path) return;
  context.music?.stop();
  context.speech ??= new SpeechPlayer(context.gameFolder);
  void context.speech.play(path, (settings.soundSpeechVolume ?? 100) / 100);
}

/**
 * The end window of a mission: a second of the mission picture (with the victory speech after a win), then the result
 * window of a won mission, which ends with a right-click (a tap on a touch screen), or the defeat window, which ends with
 * one of its buttons.
 * @param {Object} context application context with texts, fonts, sprites and settings
 * @param {{state: Object, run: Object, won: boolean, result?: Object, family?: string, bestFamily?: string, transitionText?: number, choice?: number}} input
 *   the city state, the run, the outcome, the high-score pass of a win, the family names, the transition text id and the
 *   DefeatChoice of a loss
 * @returns {Promise<string>} "advance" after a win; "newGame", "replay" or "lowerDifficulty" after a loss
 */
export async function openMissionEnd(context, input) {
  const { run, won } = input;
  await setBackdrop(context);
  const parts = won
    ? await resultParts(context, { ...input, transitionText: input.transitionText ?? DEFAULT_TRANSITION_TEXT })
    : null;
  let answer = null;
  let phase = "transition";
  if (won) playVictorySpeech(context, run);
  const timer = new Promise((resolve) => setTimeout(resolve, TRANSITION_MS));
  while (answer === null) {
    await nativeWindow((redraw, close) => {
      if (phase === "transition") {
        timer.then(() => { phase = "panel"; redraw(); });
        return [];
      }
      if (won) {
        const tap = el("div", { onpointerup: (event) => { if (event.pointerType === "touch") { answer = "advance"; close(); } } });
        return [place(tap, 0, 0, 640, 480), ...parts];
      }
      return defeatParts(context, input.choice, (value) => { answer = value; close(); });
    }, () => {
      // A right-click ends the transition at once and advances after a win; a defeat has no right-click answer.
      if (phase === "transition") phase = "panel";
      else if (won) answer = "advance";
    }, "mission-end");
  }
  return answer;
}
