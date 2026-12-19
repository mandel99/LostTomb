/**
 * City screen. The simulation is not ported yet: the screen loads the scenario or saved game,
 * draws its map grid on the canvas and offers the in-game menu (options, save, exit).
 */
import { el, render, button } from "../dom.js";
import { MapCanvas } from "../../render/mapCanvas.js";
import { createGameState } from "../../core/gameState.js";
import { parseScenarioFile, parseSaveGame, scenarioInfo, serializeSaveGame } from "../../assets/saveFile.js";
import { parseMissionPak } from "../../assets/missionPak.js";
import {
  openDisplayOptions, openSoundOptions, openSpeedOptions, openDifficultyOptions, openGameOptions,
} from "../optionsDialogs.js";

/** Labels of the options entries in the in-game Options menu (group 2). */
const OptionsText = Object.freeze({
  Display: [2, 1], Sound: [2, 2], Speed: [2, 3], Difficulty: [2, 6], GameOptions: [2, 11],
});
/** File menu entries (group 1). */
const FileText = Object.freeze({ Menu: [1, 0], SaveGame: [1, 4], ExitGame: [1, 5] });

/** Loads the parsed game file for the given start parameters. */
async function loadGameFile(gameFolder, { savePath, mapPath, missionIndex }) {
  if (savePath) return parseSaveGame(await gameFolder.readBytes(savePath));
  if (mapPath) return parseScenarioFile(await gameFolder.readBytes(mapPath));
  const pak = parseMissionPak(await gameFolder.readBytes("mission1.pak"));
  return parseSaveGame(pak.getScenario(missionIndex));
}

export const cityScreen = {
  name: "city",
  className: "city-screen",

  /** Loads the game file and shows the map with the in-game menu bar. */
  async mount(root, context, params = {}) {
    const { texts, gameFolder } = context;
    const parsed = await loadGameFile(gameFolder, params);
    const info = scenarioInfo(parsed);
    context.game = { parsed, info, params };
    context.state = createGameState({ width: info.mapWidth, height: info.mapHeight });

    const canvas = el("canvas", { class: "map-canvas" });
    /** Saves the loaded game unchanged into the family folder (save dialog callback). */
    const save = async (path) => gameFolder.writeBytes(path, serializeSaveGame(parsed));
    const menu = (label, ...items) => el("details", { class: "menu-dropdown" }, el("summary", {}, label), el("div", {}, items));

    render(
      root,
      el(
        "header",
        { class: "topbar" },
        menu(
          texts.get(...FileText.Menu),
          params.savePath || params.missionIndex !== undefined
            ? button(texts.get(...FileText.SaveGame), () => context.screens.show("file-dialog", { mode: "save", returnTo: "main-menu", save }))
            : null,
          button(texts.get(...FileText.ExitGame), () => context.screens.show(context.playerName ? "main-menu" : "front-menu")),
        ),
        menu(
          texts.get(2, 0),
          button(texts.get(...OptionsText.Display), () => openDisplayOptions(context)),
          button(texts.get(...OptionsText.Sound), () => openSoundOptions(context)),
          button(texts.get(...OptionsText.Speed), () => openSpeedOptions(context)),
          button(texts.get(...OptionsText.Difficulty), () => openDifficultyOptions(context)),
          button(texts.get(...OptionsText.GameOptions), () => openGameOptions(context)),
        ),
        el("span", { class: "city-title" }, info.title),
      ),
      canvas,
      el("aside", { class: "sidebar" }, el("p", {}, `${info.mapWidth} × ${info.mapHeight}`)),
    );

    this.map = new MapCanvas(canvas);
    this.map.camera = { x: -canvas.clientWidth / 2, y: 0 };
    this.map.draw(context.state);
  },

  /** Stops watching the canvas size. */
  unmount() {
    this.map?.dispose();
  },
};
