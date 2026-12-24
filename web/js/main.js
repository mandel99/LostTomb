/**
 * Entry point: builds the shared context, registers every screen and opens the folder picker.
 * Flow (as in the original): folder → loading → logo (intro movie) → front menu → ...
 */
import { EventBus } from "./core/events.js";
import { createGameState } from "./core/gameState.js";
import { ScreenManager } from "./ui/screenManager.js";
import { installAudioUnlock } from "./assets/audioOutput.js";
import { folderScreen } from "./ui/screens/folderScreen.js";
import { loadingScreen } from "./ui/screens/loadingScreen.js";
import { logoScreen } from "./ui/screens/logoScreen.js";
import { frontMenuScreen } from "./ui/screens/frontMenuScreen.js";
import { playerSelectionScreen } from "./ui/screens/playerSelectionScreen.js";
import { nameInputScreen } from "./ui/screens/nameInputScreen.js";
import { familyMenuScreen } from "./ui/screens/familyMenuScreen.js";
import { campaignMenuScreen } from "./ui/screens/campaignMenuScreen.js";
import { mapSelectionScreen } from "./ui/screens/mapSelectionScreen.js";
import { briefingScreen } from "./ui/screens/briefingScreen.js";
import { missionChoiceScreen } from "./ui/screens/missionChoiceScreen.js";
import { fileDialogScreen } from "./ui/screens/fileDialogScreen.js";
import { highScoresScreen } from "./ui/screens/highScoresScreen.js";
import { cityScreen } from "./ui/screens/cityScreen.js";
import { editorScreen } from "./ui/editor/editorScreen.js";
import { installNativeKeys } from "./ui/nativeKeys.js";
import { installTwoFingerRightClick } from "./ui/twoFingerRightClick.js";

/** Creates the context object shared by all screens. */
function createContext() {
  const context = {
    bus: new EventBus(),
    state: createGameState(),
    gameFolder: null,
    playerName: "",
    profile: null,
    screens: null,
  };
  context.screens = new ScreenManager(context);
  installNativeKeys(context);
  return context;
}

/** Starts the application. */
function main() {
  // First, so every later press handler may already play sound.
  installAudioUnlock();
  installTwoFingerRightClick();
  const context = createContext();
  context.screens.register(
    folderScreen, loadingScreen, logoScreen, frontMenuScreen, playerSelectionScreen, nameInputScreen,
    familyMenuScreen, campaignMenuScreen, mapSelectionScreen, briefingScreen, missionChoiceScreen, fileDialogScreen,
    highScoresScreen, cityScreen, editorScreen,
  );
  context.screens.show("folder");
}

main();
