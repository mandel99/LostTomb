/**
 * Victory and defeat steps of a mission, shown from the city screen.
 * Original owners: game/ui/VictoryDialog.c (VictoryScreenDraw, DefeatOptions, VictoryContinueGoverning,
 * VictoryExitToMenu) and game/platform/WindowsAdvisors.c (DefeatShowMainMenu, DefeatNewGameAction). The victory
 * text group is 62 (VictoryTextGroup).
 * The victory video plays before the victory window (the win_grand movie of the mission data, WindowsStartupDispatch.c).
 * Not ported yet: the continue-governing buttons (2 and 5 years) and the defeat message box text, which reuses the
 * victory title.
 */
import { messageBox } from "./dialogs.js";
import { playBinkMovie } from "./binkPlayer.js";

/** Text group of the victory and defeat windows (VictoryTextGroup). */
const VICTORY_GROUP = 62;

/** Victory movie of the high-resolution mission data (Binks\high\win_grand_big.bik), in the web asset path form. */
export const VICTORY_MOVIE = "BINKS/High/win_grand_big.bik";

/** Text entries of the victory and defeat windows (VictoryDialog.h). */
const Entry = Object.freeze({ title: 0, clickToProceed: 2, proceed: 3, replayMission: 37, newGame: 6 });

/**
 * Shows the victory window (once, then the next mission or the campaign menu) or the defeat choice (replay or new
 * game) for one outcome stage. Each stage runs once per mount; later ticks repeat the outcome and are ignored.
 * @param {Object} context application context with texts, screens and campaignRun
 * @param {string} name "victory" or "defeat" (the event name of victory.js)
 * @param {{stage: string}} data the event data
 * @param {{root: HTMLElement, next: Function, replay: Function, menu: Function, shown: Set<string>}} actions screen
 *   actions, the element the movie is drawn in, and the stages already shown
 * @returns {Promise<void>} resolves after the player chose an answer
 */
export async function handleOutcome(context, name, data, actions) {
  const key = `${name}:${data.stage}`;
  if (actions.shown.has(key)) return;
  const text = (entry) => context.texts.get(VICTORY_GROUP, entry);
  if (name === "victory" && data.stage === "window") {
    actions.shown.add(key);
    // A movie that cannot be opened is skipped; the window still follows.
    await playBinkMovie(actions.root, context, VICTORY_MOVIE);
    await messageBox(context, text(Entry.title), text(Entry.clickToProceed), [{ label: text(Entry.proceed), value: "next" }]);
    return actions.next();
  }
  if (name === "defeat" && data.stage === "end") {
    actions.shown.add(key);
    const choice = await messageBox(context, text(Entry.title), text(Entry.clickToProceed), [
      { label: text(Entry.replayMission), value: "replay" },
      { label: text(Entry.newGame), value: "menu" },
    ]);
    return choice === "replay" ? actions.replay() : actions.menu();
  }
  return undefined;
}
