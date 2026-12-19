/**
 * Entry point: builds the shared context, registers screens and opens the first one.
 */
import { EventBus } from "./core/events.js";
import { createGameState } from "./core/gameState.js";
import { ScreenManager } from "./ui/screenManager.js";
import { folderScreen } from "./ui/screens/folderScreen.js";
import { mainMenuScreen } from "./ui/screens/mainMenuScreen.js";

/** Creates the context object shared by all screens. */
function createContext() {
  const context = {
    bus: new EventBus(),
    state: createGameState(),
    gameFolder: null,
    screens: null,
  };
  context.screens = new ScreenManager(context);
  return context;
}

/** Starts the application. */
function main() {
  const context = createContext();
  context.screens.register(folderScreen);
  context.screens.register(mainMenuScreen);
  context.screens.show("folder");
}

main();
