/**
 * The "New game" and "Replay mission" rows of the city's File menu. Both read the run of the city that is on the screen, so
 * they also work for a city that came from a saved game.
 *
 * Original owners: game/ui/MenuSystemActions.c (MenuRestart), game/scenario/CampaignContinue.c (MissionReplay).
 */
import { RunKind, replaySavePath } from "../sim/missionEnd.js";
import { campaignLinkOfMission } from "../sim/campaign.js";
import { resetMissionRecords } from "../sim/missionRecords.js";

/**
 * Leaves the city for the menu (MenuRestart): the records carried between missions are reset, then a family run and every
 * other run return to the family menu.
 * @param {{screens: Object, missionRecords?: Object}} context application context
 * @returns {Promise<void>} resolves when the menu is shown
 */
export async function restartFromMenu(context) {
  resetMissionRecords(context);
  await context.screens.show("main-menu");
}

/**
 * Starts the mission of a run again (MissionReplay): a custom map loads again, a family run loads its replay save (the menu
 * when there is none), any other run opens the briefing again. A custom city from a saved game has no known map file here and
 * leads to the menu.
 * @param {{screens: Object, gameFolder: Object, playerName: string, campaign: Object, campaignRun?: Object}} context
 *   application context; the briefing reads campaignRun
 * @param {{kind: number, isCustom: boolean, mapPath: ?string, period: number, link: number, missionId: number}} run the
 *   mission run (missionRunOf)
 * @returns {Promise<void>} resolves when the next screen is shown
 */
export async function replayFromMenu(context, run) {
  const { screens } = context;
  if (run.isCustom) {
    return run.mapPath ? screens.show("city", { mapPath: run.mapPath, isCustomScenario: true }) : screens.show("main-menu");
  }
  if (run.kind === RunKind.family) {
    const path = replaySavePath(context.playerName);
    return (await context.gameFolder.has(path)) ? screens.show("city", { savePath: path }) : screens.show("main-menu");
  }
  const link = run.link >= 0 ? run.link : campaignLinkOfMission(context.campaign, run.missionId);
  context.campaignRun = { period: run.period, link, missionId: run.missionId, isReplay: true };
  return screens.show("briefing");
}
