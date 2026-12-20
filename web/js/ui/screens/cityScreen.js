/**
 * City screen: loads the scenario or saved game and shows the map with the city interface (top bar menus,
 * funds, population, date and the sidebar). The menu rows and sidebar buttons run the actions of the
 * original city window (WindowsMenuState.c, CityInputProgramData.c); parts of the game that are not ported
 * yet leave their action without effect.
 */
import { el } from "../dom.js";
import { CityRenderer } from "../../render/cityRenderer.js";
import { Minimap } from "../../render/minimap.js";
import { createCityState } from "../../sim/cityState.js";
import { advanceTick } from "../../sim/simulationTick.js";
import { isTickDue } from "../../sim/speed.js";
import { parseScenarioFile, parseSaveGame, scenarioInfo, serializeSaveGame } from "../../assets/saveFile.js";
import { parseMissionPak } from "../../assets/missionPak.js";
import {
  openDisplayOptions, openSoundOptions, openSpeedOptions, openDifficultyOptions, openGameOptions,
} from "../optionsDialogs.js";
import { confirmQuit } from "../popups.js";
import { saveSettings } from "../../core/settings.js";
import { buildCityChrome } from "../city/cityChrome.js";
import { buildMenuRows, sidebarCategoryEnabled } from "../../sim/buildMenu.js";

/** Loads the parsed game file for the given start parameters. */
async function loadGameFile(gameFolder, { savePath, mapPath, missionIndex }) {
  if (savePath) return parseSaveGame(await gameFolder.readBytes(savePath));
  if (mapPath) return parseScenarioFile(await gameFolder.readBytes(mapPath));
  const pak = parseMissionPak(await gameFolder.readBytes("mission1.pak"));
  return parseSaveGame(pak.getScenario(missionIndex));
}

/** Next value of each setting a menu row switches (MenuCycleTooltips and the Menu*Toggle owners). */
const SETTING_TOGGLES = Object.freeze({
  tooltips: (value) => (value === 2 ? 0 : value === 0 ? 1 : 2),
  warnings: (value) => (value ? 0 : 1),
  autosave: (value) => (value ? 0 : 1),
  pyramidSpeedup: (value) => (value ? 0 : 1),
  classicalNames: (value) => (value ? 0 : 1),
});

/** Building costs by building type from the loaded building model (the build popup shows them). */
function buildingCosts(context) {
  const models = [];
  for (const row of context.models?.building?.buildings ?? []) {
    if (row.typeId !== null) models[row.typeId] = { cost: row.fields[0] };
  }
  return models;
}

/** Reads a little-endian signed number of `bytes` bytes from the start of a saved section, or 0. */
function sectionNumber(parsed, name) {
  const data = parsed.sections?.[name]?.data;
  if (!data?.length) return 0;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  if (data.length >= 4) return view.getInt32(0, true);
  return data.length >= 2 ? view.getInt16(0, true) : view.getInt8(0);
}

/** Pixels the view moves per arrow key press (game pixels). */
const KEY_SCROLL = 60;

/** Game pixels per CSS pixel of the map: the city interface scale (--city-px). */
function cityScale() {
  return Number.parseFloat(getComputedStyle(document.documentElement).getPropertyValue("--city-px")) || 1;
}

/**
 * Keeps the map canvas sized in game pixels and lets the player scroll it: dragging with a mouse button or a
 * finger, the arrow keys, and the minimap. Returns a function that redraws the view on the next frame.
 */
function startMapView(canvas, map, minimap, signal) {
  let pending = false;
  /** Draws the map and the minimap once on the next animation frame. */
  const redraw = () => {
    if (pending) return;
    pending = true;
    requestAnimationFrame(() => {
      pending = false;
      map.draw();
      minimap.draw();
    });
  };
  /** Sizes the backing store to the canvas in game pixels. */
  const fit = () => {
    const scale = cityScale();
    canvas.width = Math.max(1, Math.round(canvas.clientWidth / scale));
    canvas.height = Math.max(1, Math.round(canvas.clientHeight / scale));
    redraw();
  };
  const observer = new ResizeObserver(fit);
  observer.observe(canvas);
  signal.addEventListener("abort", () => observer.disconnect());

  let drag = null;
  canvas.addEventListener("pointerdown", (event) => {
    drag = { id: event.pointerId, x: event.clientX, y: event.clientY };
    canvas.setPointerCapture(event.pointerId);
  }, { signal });
  canvas.addEventListener("pointermove", (event) => {
    if (drag?.id !== event.pointerId) return;
    const scale = cityScale();
    map.scrollBy((drag.x - event.clientX) / scale, (drag.y - event.clientY) / scale);
    drag.x = event.clientX;
    drag.y = event.clientY;
    redraw();
  }, { signal });
  const release = (event) => drag?.id === event.pointerId && (drag = null);
  canvas.addEventListener("pointerup", release, { signal });
  canvas.addEventListener("pointercancel", release, { signal });
  addEventListener("keydown", (event) => {
    if (document.querySelector("dialog[open]")) return;
    const move = { ArrowLeft: [-KEY_SCROLL, 0], ArrowRight: [KEY_SCROLL, 0], ArrowUp: [0, -KEY_SCROLL], ArrowDown: [0, KEY_SCROLL] }[event.key];
    if (!move) return;
    event.preventDefault();
    map.scrollBy(...move);
    redraw();
  }, { signal });
  return redraw;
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
    const state = createCityState(parsed);
    context.state = state;
    const controller = new AbortController();
    this.controller = controller;

    const saved = Boolean(params.savePath || params.missionIndex !== undefined);
    /** Saves the loaded game unchanged into the family folder (save dialog callback). */
    const save = async (path) => gameFolder.writeBytes(path, serializeSaveGame(parsed));

    /** Runs a menu row or sidebar button of the original city window. */
    const buildMenu = {
      missionId: new Int8Array(parsed.sections.missionId?.data ?? [0])[0] ?? 0,
      isCustomScenario: (parsed.sections.isCustomScenario?.data?.[0] ?? 0) !== 0,
      allowedBuildings: info.allowedBuildingSlots ?? [],
      godStatus: info.godStatus,
      buildings: state.buildings,
      models: buildingCosts(context),
    };
    /** Opens the build popup of a category; a row with a submenu opens that one, others pick the building. */
    const openBuildMenu = (category) => {
      void this.chrome.setCategory(category);
      this.chrome.openBuildPopup(buildMenuRows(buildMenu, category), (row) => {
        if (row.submenu !== null && row.submenu !== undefined) openBuildMenu(row.submenu);
        else this.construction = { type: row.type };
      });
    };

    const run = (action, parameter) => {
      switch (action) {
        case "buildMenu": return openBuildMenu(parameter);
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
        default:
          if (SETTING_TOGGLES[action] && context.settings) {
            context.settings[action] = SETTING_TOGGLES[action](context.settings[action]);
            return saveSettings(gameFolder, context.settings);
          }
          return undefined;
      }
    };

    const canvas = el("canvas", { class: "map-canvas" });
    this.chrome = await buildCityChrome(root, context, canvas, {
      signal: controller.signal,
      run,
      funds: () => state.city?.treasury ?? 0,
      population: () => state.city?.population ?? 0,
      date: () => ({ month: state.month, year: state.year }),
      messages: () => sectionNumber(parsed, "messageCount"),
    });

    this.chrome.setBuildEnabled(sidebarCategoryEnabled(buildMenu));

    this.map = new CityRenderer(canvas, context);
    await this.map.load(parsed);
    this.minimap = new Minimap(this.chrome.minimap, this.map);
    this.redraw = startMapView(canvas, this.map, this.minimap, controller.signal);
    this.minimap.onPick(({ x, y }) => {
      this.map.setCamera(x, y);
      this.redraw();
    });
    this.map.onImageReady = () => this.redraw();

    // The calendar and the city run while the city window is in front (GameTickGatePoll): at most one tick
    // per frame, once the delay of the game speed has passed; an open window pauses them.
    state.onEvent = () => this.chrome.update();
    let lastTick = performance.now();
    const step = (now) => {
      if (controller.signal.aborted) return;
      if (document.querySelector("dialog[open]")) lastTick = now;
      else if (isTickDue({ lastTickMs: lastTick, nowMs: now, gameSpeed: context.settings?.gameSpeed ?? 100 })) {
        lastTick = now;
        advanceTick(state);
      }
      requestAnimationFrame(step);
    };
    requestAnimationFrame(step);
  },

  /** Stops watching the canvas size and the page events of the interface. */
  unmount() {
    this.controller?.abort();
    this.minimap?.dispose();
    this.map?.dispose();
  },
};
