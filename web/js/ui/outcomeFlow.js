/**
 * Victory and defeat steps of a mission, run from the city screen.
 * Original owners: game/scenario/MissionOutcomeLive.c (the stages), game/ui/VictoryDialog.c, game/platform/WindowsAdvisors.c
 * (DefeatNewGameAction, DefeatReplayAction, DefeatLowerGoalAction, MissionEndTransitionFrame, MissionEndFrame),
 * game/scenario/CampaignContinue.c (MissionAdvance, MissionReplay) and game/ui/MissionIntermezzo.c.
 *
 * A win runs: the victory dialog (proceed, or continue for two or five years), the victory movie, the high-score pass and
 * family record, a second of the mission picture with the victory speech, the result window, and on its right-click the next
 * screen (briefing, campaign choice, the next campaign chapter or the menu). A loss runs: the defeat message (published by
 * victory.js), a second of the mission picture and the defeat window with new game, replay and lower difficulty.
 */
import { playBinkMovie } from "./binkPlayer.js";
import { openVictoryDialog, openMissionEnd } from "./missionEndWindow.js";
import { CampaignMenuMode, campaignLinkOfMission } from "../sim/campaign.js";
import {
  RunKind, advanceMission, continueGoverning, defeatChoice, exitToMenu, missionReplayAvailable, replaySavePath,
  updateHighScores,
} from "../sim/missionEnd.js";
import { storeMissionSavings, storeMonumentPlaces } from "../sim/missionStart.js";

/** Movie of the last chapter of the campaign (Binks\high\win_grand_big.bik), in the web asset path form. */
export const VICTORY_MOVIE = "BINKS/High/win_grand_big.bik";
/** Transition text of a mission that has none of its own (DefaultTransitionTextId). */
const DEFAULT_TRANSITION_TEXT = 37;
/** Highest difficulty the lower-difficulty button leaves (MenuTableDecrement). */
const LOWERED_DIFFICULTY_LIMIT = 1;
/** Milliseconds between looks at the open windows. */
const DIALOG_POLL_MS = 100;

/**
 * Waits until no window is open (the defeat message is answered before the defeat window shows).
 * @returns {Promise<void>} resolves when no dialog is open
 */
async function untilDialogsClosed() {
  while (document.querySelector("dialog[open]")) await new Promise((resolve) => setTimeout(resolve, DIALOG_POLL_MS));
}

/**
 * Starts the replay of a lost mission (MissionReplay): a custom map loads again, a family run loads its replay save (the
 * menu when there is none), any other run opens the briefing again.
 * @param {Object} context application context
 * @param {Object} run the mission run
 * @returns {Promise<void>} resolves when the next screen is shown
 */
async function replayMission(context, run) {
  const { screens } = context;
  if (run.isCustom) return screens.show("city", { mapPath: run.mapPath, isCustomScenario: true });
  if (run.kind === RunKind.family) {
    const path = replaySavePath(context.playerName);
    if (await context.gameFolder.has(path)) return screens.show("city", { savePath: path });
    return screens.show("main-menu");
  }
  const link = run.link >= 0 ? run.link : campaignLinkOfMission(context.campaign, run.missionId);
  context.campaignRun = { period: run.period, link, missionId: run.missionId, isReplay: run.kind !== RunKind.family };
  return screens.show("briefing");
}

/**
 * Shows the screen the finished mission leads to (the result of advanceMission).
 * @param {Object} context application context
 * @param {HTMLElement} root element the movie is drawn in
 * @param {Object} run the mission run
 * @param {{screen: string, run?: Object, chapter?: number, winMovie?: boolean}} next the step
 * @returns {Promise<void>} resolves when the next screen is shown
 */
async function showNext(context, root, run, next) {
  const { screens } = context;
  if (run.kind === RunKind.family && next.chapter !== undefined) {
    context.campaignMenu = { ...context.campaignMenu, latestPeriod: next.chapter };
  }
  if (next.winMovie) await playBinkMovie(root, context, VICTORY_MOVIE);
  switch (next.screen) {
    case "map-selection": return screens.show("map-selection", { list: "custom", returnTo: "main-menu" });
    case "choice":
      context.campaignRun = { ...next.run, isReplay: run.kind !== RunKind.family };
      return screens.show("mission-choice");
    case "briefing":
      context.campaignRun = { ...next.run, isReplay: run.kind !== RunKind.family };
      return screens.show("briefing");
    case "campaign-menu":
      context.campaignMenu = { ...context.campaignMenu, selectedPeriod: next.chapter, mode: CampaignMenuMode.Family };
      return screens.show("campaign-menu");
    default: return screens.show("main-menu");
  }
}

/**
 * The victory window stage: the dialog answer either returns to the city (the next pass plays the movie) or extends the reign.
 * @param {Object} context application context with state and missionRun
 * @param {Object} actions screen actions with the stages already shown
 * @returns {Promise<void>} resolves after the answer
 */
async function victoryWindow(context, actions) {
  // The victory window takes the place of whatever window is in front (the window id is set directly): a message
  // dialog that is open, or still being drawn, gives way; its message stays in the list.
  const messages = context.state.cityMessages;
  if (messages) messages.replacedByOutcome = true;
  for (const dialog of document.querySelectorAll("dialog.messages-window[open]")) dialog.close();
  let answer;
  try {
    answer = await openVictoryDialog(context, context.missionRun);
  } finally {
    if (messages) messages.replacedByOutcome = false;
  }
  if (answer === "proceed") return;
  continueGoverning(context.state, answer);
  actions.shown.delete("victory:video");
}

/**
 * The victory video stage and what follows it: movie, high-score pass, result window and the next screen.
 * @param {Object} context application context
 * @param {Object} data the event data with the movie path
 * @param {Object} actions screen actions with root
 * @returns {Promise<void>} resolves when the next screen is shown
 */
async function victoryVideo(context, data, actions) {
  const { state, missionRun: run } = context;
  await untilDialogsClosed();
  // The Smacker victory movie is skipped when it cannot be opened (no decoder in this port).
  await playBinkMovie(actions.root, context, data.movie);
  const result = await updateHighScores({ state, run, folder: context.gameFolder, profile: context.profile, family: context.playerName });
  const link = run.isCustom ? null : context.campaign?.links[run.link];
  await openMissionEnd(context, {
    state, run, won: true, result, family: context.playerName, bestFamily: result.bestFamily,
    transitionText: link?.transitionTextId ?? DEFAULT_TRANSITION_TEXT,
  });
  const next = await advanceMission({ run, campaign: context.campaign, profile: context.profile, folder: context.gameFolder, family: context.playerName, state });
  if ((next.screen === "briefing" || next.screen === "choice") && run.kind !== RunKind.single) {
    storeMissionSavings(context, state);
    await storeMonumentPlaces(context, state, run.missionId);
  }
  await showNext(context, actions.root, run, next);
}

/**
 * The defeat end stage: the defeat window and the answer it takes.
 * @param {Object} context application context
 * @param {Object} actions screen actions with the stages already shown and setBusy
 * @returns {Promise<void>} resolves when the answer is carried out
 */
async function defeatEnd(context, actions) {
  const { state, missionRun: run } = context;
  await untilDialogsClosed();
  const replayAvailable = await missionReplayAvailable(run, context.gameFolder, context.playerName);
  const choice = defeatChoice({
    populationFailure: state.populationFailure, replayAvailable,
    survival: state.scenario?.survival?.enabled === true, difficulty: state.city.difficulty,
  });
  const answer = await openMissionEnd(context, { state, run, won: false, choice });
  if (answer === "lowerDifficulty") {
    const lowered = Math.min(state.city.difficulty - 1, LOWERED_DIFFICULTY_LIMIT);
    state.city.difficulty = lowered;
    if (context.settings) context.settings.difficulty = lowered;
    actions.shown.delete("defeat:end");
    actions.setBusy(false);
    return;
  }
  if (answer === "replay") return replayMission(context, run);
  exitToMenu(state);
  return context.screens.show("main-menu");
}

/**
 * Runs one outcome stage of the tick. Each stage runs once per mount; later ticks repeat the outcome and are ignored.
 * @param {Object} context application context with state, missionRun, texts, screens and the family
 * @param {string} name "victory" or "defeat" (the event name of victory.js)
 * @param {{stage: string, movie?: string}} data the event data
 * @param {{root: HTMLElement, shown: Set<string>, setBusy: Function}} actions the element the movie is drawn in, the
 *   stages already shown and the switch that stops the ticks while a window decides
 * @returns {Promise<void>} resolves after the stage is done
 */
export async function handleOutcome(context, name, data, actions) {
  const key = `${name}:${data.stage}`;
  if (actions.shown.has(key)) return;
  if (name === "victory" && data.stage === "window") {
    actions.shown.add(key);
    return victoryWindow(context, actions);
  }
  if (name === "victory" && data.stage === "video") {
    actions.shown.add(key);
    actions.setBusy(true);
    return victoryVideo(context, data, actions);
  }
  if (name === "defeat" && data.stage === "end") {
    actions.shown.add(key);
    actions.setBusy(true);
    return defeatEnd(context, actions);
  }
  return undefined;
}
