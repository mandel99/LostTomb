/**
 * City screen: loads the scenario or saved game and shows the map with the city interface (top bar menus,
 * funds, population, date and the sidebar). The menu rows and sidebar buttons run the actions of the
 * original city window (WindowsMenuState.c, CityInputProgramData.c); parts of the game that are not ported
 * yet leave their action without effect.
 */
import { el } from "../dom.js";
import { MapCanvas } from "../../render/mapCanvas.js";
import { createGameState } from "../../core/gameState.js";
import { parseScenarioFile, parseSaveGame, scenarioInfo, serializeSaveGame } from "../../assets/saveFile.js";
import { parseMissionPak } from "../../assets/missionPak.js";
import {
  openDisplayOptions, openSoundOptions, openSpeedOptions, openDifficultyOptions, openGameOptions,
} from "../optionsDialogs.js";
import { confirmQuit } from "../popups.js";
import { buildCityChrome } from "../city/cityChrome.js";

/** Loads the parsed game file for the given start parameters. */
async function loadGameFile(gameFolder, { savePath, mapPath, missionIndex }) {
  if (savePath) return parseSaveGame(await gameFolder.readBytes(savePath));
  if (mapPath) return parseScenarioFile(await gameFolder.readBytes(mapPath));
  const pak = parseMissionPak(await gameFolder.readBytes("mission1.pak"));
  return parseSaveGame(pak.getScenario(missionIndex));
}

/** Reads a little-endian signed number of `bytes` bytes from the start of a saved section, or 0. */
function sectionNumber(parsed, name) {
  const data = parsed.sections?.[name]?.data;
  if (!data?.length) return 0;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  if (data.length >= 4) return view.getInt32(0, true);
  return data.length >= 2 ? view.getInt16(0, true) : view.getInt8(0);
}

export const cityScreen = {
  name: "city",
  className: "city-screen",

  /** Loads the game file and shows the map with the city interface. */
  async mount(root, context, params = {}) {
    const { gameFolder } = context;
    const parsed = await loadGameFile(gameFolder, params);
    const info = scenarioInfo(parsed);
    context.game = { parsed, info, params };
    context.state = createGameState({ width: info.mapWidth, height: info.mapHeight });
    const controller = new AbortController();
    this.controller = controller;

    const saved = Boolean(params.savePath || params.missionIndex !== undefined);
    /** Saves the loaded game unchanged into the family folder (save dialog callback). */
    const save = async (path) => gameFolder.writeBytes(path, serializeSaveGame(parsed));

    /** Runs a menu row or sidebar button of the original city window. */
    const run = (action) => {
      switch (action) {
        case "restart": return context.screens.show("city", params);
        case "replay": return context.screens.show("briefing", params);
        case "load": return context.screens.show("file-dialog", { mode: "load", returnTo: "city" });
        case "save": return saved && context.screens.show("file-dialog", { mode: "save", returnTo: "main-menu", save });
        case "delete": return context.screens.show("file-dialog", { mode: "delete", returnTo: "main-menu" });
        case "exit": return confirmQuit(context);
        case "display": return openDisplayOptions(context);
        case "sound": return openSoundOptions(context);
        case "speed": return openSpeedOptions(context);
        case "gameOptions": return openGameOptions(context);
        case "difficulty": return openDifficultyOptions(context);
        default: return undefined;
      }
    };

    const canvas = el("canvas", { class: "map-canvas" });
    this.chrome = await buildCityChrome(root, context, canvas, {
      signal: controller.signal,
      run,
      funds: () => context.state.treasury || sectionNumber(parsed, "treasury"),
      population: () => context.state.population,
      date: () => ({ month: sectionNumber(parsed, "month"), year: sectionNumber(parsed, "year") || (info.startYear ?? 0) }),
      messages: () => sectionNumber(parsed, "messageCount"),
    });

    this.map = new MapCanvas(canvas);
    this.map.camera = { x: -canvas.clientWidth / 2, y: 0 };
    this.map.draw(context.state);
  },

  /** Stops watching the canvas size and the page events of the interface. */
  unmount() {
    this.controller?.abort();
    this.map?.dispose();
  },
};
