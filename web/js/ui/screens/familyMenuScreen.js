/**
 * Family (main) menu shown after a family is chosen.
 * Original owners: game/runtime/MainMenuOpen.c (MainMenuWindowShow), game/ui/MainMenu.c (drawing),
 * game/ui/MainMenuAction.c (MainMenuRunContinue, MainMenuRunCampaign, MainMenuRunLoadSave,
 * MainMenuRunCustomMaps).
 */
import { el, render, button } from "../dom.js";
import { askPopup, Popup } from "../popups.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { listSavedGames } from "../../core/profiles.js";
import { readCampaign, campaignAnyPeriodOpen, campaignAnyMissionPlayed, CampaignMenuMode } from "../../sim/campaign.js";
import { MENU_MUSIC } from "./frontMenuScreen.js";

/** Texts of group 293; index 7 replaces "Resume" when no saved game can be continued. */
const MENU_GROUP = 293;
const Text = Object.freeze({
  Resume: 0,
  ChooseMission: 1,
  LoadSavedGame: 2,
  CustomMissions: 3,
  ReturnToRegistry: 4,
  FamilyTitle: 5,
  BeginFamilyHistory: 7,
});

/** Computes the menu state like MainMenuWindowShow. */
async function menuState(context) {
  const { gameFolder, profile, playerName } = context;
  const savedGame = profile.savedGamePath?.trim() ?? "";
  context.campaign = await readCampaign(gameFolder, profile);
  return {
    campaignPeriodOpen: campaignAnyPeriodOpen(context.campaign),
    saveDirectoryHasFiles: (await listSavedGames(gameFolder, playerName)).length > 0,
    selectedSaveAvailable: savedGame !== "" && (await gameFolder.has(savedGame)),
    savedGame,
  };
}

/** Continue: loads the family's current game, or starts the family history (MainMenuRunContinue). */
function runContinue(context, state) {
  context.music.stop();
  if (state.selectedSaveAvailable) {
    context.screens.show("city", { savePath: state.savedGame });
    return;
  }
  context.campaignMenu = { selectedPeriod: 0, latestPeriod: 0, mode: CampaignMenuMode.Family };
  context.screens.show("campaign-menu");
}

/** Choose a Mission: explores history or opens the campaign mission list (MainMenuRunCampaign). */
async function runCampaign(context, state) {
  if (!campaignAnyMissionPlayed(context.campaign) && !(await askPopup(context.texts, Popup.NoMissionsWon))) return;
  if (state.campaignPeriodOpen) {
    context.campaignMenu = { ...context.campaignMenu, mode: CampaignMenuMode.ExploreHistory };
    context.screens.show("campaign-menu");
  } else {
    context.screens.show("map-selection", { list: "campaign", returnTo: "main-menu" });
  }
}

export const familyMenuScreen = {
  name: "main-menu",

  /** Shows the five family actions; Choose a Mission and Load appear only when available. */
  async mount(root, context) {
    const { texts, playerName } = context;
    await setMenuBackground(root, context, MenuImage.FamilyMenu);
    context.music.play(MENU_MUSIC);
    const state = await menuState(context);
    const label = (index) => texts.get(MENU_GROUP, index, { playerName });

    // The five buttons keep their fixed places (gameMenuRects); an unavailable one leaves its place empty.
    const slot = (available, text, action) => (available ? button(label(text), action) : el("span", { class: "menu-slot" }));
    render(
      root,
      el(
        "nav",
        { class: "panel family-menu" },
        el("h1", {}, label(Text.FamilyTitle)),
        slot(true, state.selectedSaveAvailable ? Text.Resume : Text.BeginFamilyHistory, () => runContinue(context, state)),
        slot(state.campaignPeriodOpen, Text.ChooseMission, () => runCampaign(context, state)),
        slot(state.saveDirectoryHasFiles, Text.LoadSavedGame, () =>
          context.screens.show("file-dialog", { mode: "load", returnTo: "main-menu" }),
        ),
        slot(true, Text.CustomMissions, () => context.screens.show("map-selection", { list: "custom", returnTo: "main-menu" })),
        slot(true, Text.ReturnToRegistry, () => context.screens.show("player-selection")),
      ),
    );
  },
};
