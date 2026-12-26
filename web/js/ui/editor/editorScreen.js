/**
 * Mission editor screen: loads a map into the editor city, shows it with the editor interface and runs the editor menus
 * (native EditorCityRouteActionsLive.c, WindowsMenuState.c editor rows, WindowsCityUi.c editor dialogs and WindowsCityKeys.c).
 * The map is loaded like the map of a new game; no herds, fish or river traffic are created, and the simulation runs with
 * the floods and the outcome suppressed, which moves the flags of the map points.
 */
import { el } from "../dom.js";
import { CityRenderer } from "../../render/cityRenderer.js";
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { Minimap } from "../../render/minimap.js";
import { createAnimationSource } from "../../render/animationSource.js";
import { drawHighTileWalkers, drawTileWalkers, drawWalkers, preloadWalkerSprites } from "../../render/walkerLayer.js";
import { loadGhostMask } from "../../render/constructionGhost.js";
import { tileOccludes } from "../../render/occlusion.js";
import { parseScenarioFile, scenarioInfo } from "../../assets/saveFile.js";
import { saveSettings } from "../../core/settings.js";
import { BuildingType, buildMenuRows, countBuildMenuItems } from "../../sim/buildMenu.js";
import { groupRuntimeId } from "../../sim/buildingImages.js";
import { canalImageBases } from "../../sim/canalRouting.js";
import { createCityState } from "../../sim/cityState.js";
import { WARNING_ORIENTATION, postCityWarning } from "../../sim/cityWarnings.js";
import { crtRandom } from "../../sim/gods.js";
import { bookmarkSlotOfKey, bookmarkTile, setBookmark } from "../../sim/cityBookmarks.js";
import { groundImage } from "../../sim/groundImages.js";
import { readEmpire } from "../../sim/empire.js";
import { rebuildRoutesAfterSave, refreshLoadedEmpire } from "../../sim/empireLoad.js";
import { attachHostConfig } from "../../sim/hostConfig.js";
import { loadSceneMonumentLibraries } from "../../sim/monumentLibraries.js";
import { rebuildMonumentSlots } from "../../sim/monumentSlots.js";
import { installTooltips } from "../tooltip/tooltips.js";
import { buildNativeSettlements } from "../../sim/nativeSettlements.js";
import { newGameFromMap } from "../../sim/newGame.js";
import { refreshRoadImages, refreshRotatedImages, refreshSurfaceImages, refreshSweepImages, refreshWaterImages } from "../../sim/rotationImages.js";
import { buildCitizenRouting, buildWallRouting, ensureRoutingGrids } from "../../sim/routingGrids.js";
import { rebuildMapImages, finishLoadedImages } from "../../sim/savedGameImages.js";
import { advanceTick } from "../../sim/simulationTick.js";
import { TICK_BUDGET_MS, holdTicks, ticksDue } from "../../sim/speed.js";
import { ensureTileChain } from "../../sim/tileChain.js";
import { createReservedFlags } from "../../sim/walkerTypes/mapFlags.js";
import { EditorAction, MAP_SIZES, MAP_SIZE_TEXTS } from "../../sim/editor/editorIds.js";
import { clearMapPoints, createEditorCells, mapField, mapPoint, setMapPoint, syncEntryPoints } from "../../sim/editor/editorState.js";
import { captureMap, resetMap, saveMapFile } from "../../sim/editor/mapDocument.js";
import { EMPIRE_FILE, readEmpireSlot } from "../../sim/editor/empireSlot.js";
import { createEditorScenario, decodeEventTable } from "../../sim/editor/scenario/scenarioState.js";
import { finishEditorMap, prepareEditorMap } from "../../sim/editor/mapLoad.js";
import { encodeChunks } from "../../sim/saveGameWriter.js";
import { adoptProgramCells, programCellsOf } from "../../sim/programState.js";
import { adoptProgramGenerator } from "../../sim/random.js";
import { refreshClimate, refreshEditorMap } from "../../sim/editor/terrainRefresh.js";
import { selectAction, selectMenuRow, submenuOf } from "../../sim/editor/toolSelect.js";
import { findMapProblem } from "../../sim/editor/validation.js";
import { openTileInfo } from "../buildingInfo/buildingInfoWindow.js";
import { CityMusic } from "../cityMusic.js";
import { middleTiles } from "../ambientSound.js";
import { openMessageType } from "../messages/messageDialog.js";
import { messageBox } from "../dialogs.js";
import { CommonText } from "../popups.js";
import { openDisplayOptions, openGameOptions, openSoundOptions, openSpeedOptions } from "../optionsDialogs.js";
import { windowHoldsTicks } from "../tickWindows.js";
import { rotateCityView, startMapView } from "../screens/cityScreen.js";
import { TWO_FINGER_TAP_EVENT } from "../twoFingerRightClick.js";
import { chooseItem, screenPoint } from "./windows/shared.js";
import { openEditorWindow } from "./windows/index.js";
import { buildEditorChrome } from "./editorChrome.js";
import { createEditorTools } from "./editorTools.js";
import { MAP_EXTENSION, openMapFileDialog } from "./mapFileDialog.js";

/** Message of the help row and the file of the guide row. */
const HELP_MESSAGE = 10;
const GUIDE_FILE = "Mission Editor Guide.txt";
/** Corner of the map size list, its rows of names and the height of one. */
const SIZE_LIST = Object.freeze({ x: 50, y: 50, rows: 7 });
/** Rows of the Resets menu: the point list each one clears. */
const POINT_RESETS = Object.freeze({
  clearPredators: "predators", clearFishing: "fishing", clearInvasions: "invasion", clearLandings: "landing", clearPrey: "prey",
});
/** Text group of the reasons a map cannot be saved. */
const PROBLEM_TEXTS = 5;
/** Windows that keep the keys of the editor from the map. */
const WINDOWS_IN_FRONT = "dialog[open], .city-build-popup";

/**
 * Name of a map from its path.
 * @param {string} path path of the map file
 * @returns {string} the file name without folder and extension
 */
function mapNameOf(path) {
  const file = path.split("/").at(-1);
  return file.toLowerCase().endsWith(MAP_EXTENSION) ? file.slice(0, -MAP_EXTENSION.length) : file;
}

/**
 * Loads the map of the screen into the chunks of a saved game. A map opened from the menu gets the default entry and exit
 * (ScenarioInitCustom); New map and Load map keep the ones of the file, which may be unset.
 * @param {object} context game context
 * @param {{mapPath?: string, document?: Object, keepEntry?: boolean}} params path of the map, or the parsed map
 * @returns {Promise<Object>} the parsed chunks
 */
async function loadMap(context, { mapPath, document: parsedMap, keepEntry = false }) {
  const map = parsedMap ?? parseScenarioFile(await context.gameFolder.readBytes(mapPath));
  const stored = map.sectionList.find((chunk) => chunk.name === "scenario");
  const points = ["landEntry", "landExit"].map((name) => [name, mapPoint(stored, name)]);
  const parsed = newGameFromMap(map, { difficulty: context.settings?.difficulty ?? 2, playerName: context.settings?.playerName ?? "", keepRouteIds: keepEntry });
  if (keepEntry) for (const [name, point] of points) setMapPoint(parsed.sections.scenario, name, 0, point.x, point.y);
  return parsed;
}

/**
 * Building models by type with their costs.
 * @param {object} context game context
 * @returns {Array<{cost: number}>} the models
 */
function buildingModels(context) {
  const models = [];
  for (const row of context.models?.building?.buildings ?? []) if (row.typeId !== null) models[row.typeId] = { cost: row.fields[0] };
  return models;
}

export const editorScreen = {
  name: "editor",
  className: "city-screen",
  /** The editor is shown only when every picture it draws is decoded. */
  revealWhenMounted: true,

  /**
   * Loads the map and shows it with the editor interface.
   * @param {HTMLElement} root section of the screen
   * @param {object} context game context
   * @param {{mapPath?: string, document?: Object, keepEntry?: boolean, name?: string}} params map to edit
   * @returns {Promise<void>} resolves when the editor runs
   */
  async mount(root, context, params = {}) {
    this.context = context;
    const { gameFolder, texts } = context;
    let mapName = params.name ?? mapNameOf(params.mapPath ?? "");
    const parsed = await loadMap(context, params);
    const info = scenarioInfo(parsed);
    context.game = { parsed, info, params };
    const state = createCityState(parsed);
    if (parsed.crtRandom) state.crtRandom = parsed.crtRandom;
    attachHostConfig(state, {
      parsed, info, models: context.models, groupBase: (group) => groupRuntimeId(context, group),
      reasonTable: context.reasonTable, tradeRecommendations: context.tradeRecommendations,
      scenarioText: (group, entry) => texts.getUntrimmed(group, entry),
    });
    // The one generator of the program: a map opened from the menu is a new game on that map (ScenarioNewGameSetup), while
    // Load map and New map leave the program as it is and only the seeds of the map come in.
    if (params.keepEntry) {
      const program = programCellsOf(context);
      adoptProgramGenerator(state.rng, program.gameRandom);
      program.gameRandom = state.rng;
    } else {
      adoptProgramCells(context, state, { parsed, newMap: true });
    }
    state.editorActive = 1;
    state.suppressFloodEvent = 1;
    state.suppressOutcome = 1;
    if (state.flood) state.flood.suppressed = 1;
    state.hostClock = { milliseconds: () => Math.trunc(performance.now()) >>> 0 };
    state.gamePaused = false;
    context.state = state;
    const section = state.scenarioMetadata;
    const cells = createEditorCells();
    // The empire slot of the game is the climate of the map the editor started with; New map and Load map keep it.
    const empireSlot = params.empireSlot ?? mapField(section, "climate");
    const scenario = createEditorScenario(parsed.sections, state);
    // A map read from a file finds the end cities of its routes again and gives the objects their pictures (ScenarioStateRead,
    // then MapLoadResetLive); a new map keeps the empire as it is.
    if (params.mapPath) await refreshLoadedEmpire(context, scenario.empire, scenario.metadata.initialRank);
    const controller = new AbortController();
    this.controller = controller;
    const { signal } = controller;

    /** Set while a window loads its pictures: further actions wait. */
    let windowOpening = false;
    /**
     * Opens a window over the editor; the map stands still from the press on.
     * @param {() => Promise<unknown>} open opens the window and resolves when it closes
     * @returns {Promise<unknown>} resolves when the window closes
     */
    const openWindow = async (open) => {
      windowOpening = true;
      try {
        return await open();
      } finally {
        windowOpening = false;
      }
    };
    /** Whether the map settings show in place of the map. */
    let preview = false;

    context.editor = {
      scenario, state, cells,
      onScenarioChanged: () => this.chrome?.update(),
      // The empire tables of the simulation follow the edited sections.
      onEmpireChanged: () => {
        state.empire = readEmpire(parsed);
        this.chrome.update();
      },
      loadEmpireSlot: async (slot) => {
        const file = await gameFolder.tryReadBytes(EMPIRE_FILE);
        const empire = file ? readEmpireSlot(file, slot, parsed.sections, empireSlot) : null;
        if (!empire) return;
        scenario.empire.objects.splice(0, empire.objects.length, ...empire.objects);
        scenario.empire.routes.splice(0, empire.routes.length, ...empire.routes);
      },
      onClimateChanged: () => {
        refreshClimate(state, cells);
        this.chrome.update();
        this.redraw();
      },
    };

    /**
     * Shows the map settings (native EditorCityPreviewSelect); closing them returns to the map.
     * @returns {Promise<void>}
     */
    const showSettings = async () => {
      if (preview) return;
      preview = true;
      tools.start(null);
      this.chrome.setPreview(true);
      try {
        await openWindow(() => openEditorWindow("ScenarioDialog", context));
      } finally {
        preview = false;
        this.chrome.setPreview(false);
      }
    };

    /**
     * Takes a tool; a road needs the routing of the land as it is now.
     * @param {number} tool construction tool
     * @returns {void}
     */
    const takeTool = (tool) => {
      tools.start(tool);
      if (tool === BuildingType.Road) buildCitizenRouting(state);
      this.chrome.update();
    };

    /**
     * Runs a tool button: a menu for the tools that have one, else the tool itself (native CityEditorDispatch).
     * @param {number} action EditorAction value
     * @returns {void}
     */
    const pickAction = (action) => {
      if (action !== EditorAction.BrushSize) tools.start(null);
      const menu = submenuOf(action);
      if (menu === null || menu === undefined) return takeTool(selectAction(cells, action, tools.type ?? 0));
      const env = { editorActive: true, climate: mapField(section, "climate") };
      const rows = buildMenuRows(env, menu);
      this.chrome.openPopup(rows, (selection) => takeTool(selectMenuRow(state, cells, menu, selection, tools.type ?? 0) || null), countBuildMenuItems(env, menu));
      return undefined;
    };

    /**
     * Top-left cell of the view, which the map file keeps.
     * @returns {{row: number, column: number}} the cell
     */
    const cameraCell = () => this.map.savedViewCell;

    /**
     * New map: the size list, then the map is cleared in that size and keeps its scenario (native EditorMapReset).
     * @returns {Promise<void>}
     */
    const newMap = async () => {
      const size = await openWindow(() => chooseItem(context, { at: screenPoint(SIZE_LIST.x, SIZE_LIST.y), group: MAP_SIZE_TEXTS, count: SIZE_LIST.rows }));
      // The last row of the list names a size the game has no map for, and choosing it changes nothing.
      if (size === null || !MAP_SIZES[size]) return;
      scenario.save();
      const map = resetMap(captureMap({ parsed, state, grids: this.map, cameraCell }), size);
      await context.screens.show("editor", { document: map, keepEntry: true, name: mapName, empireSlot });
    };

    /**
     * Save map: a map that cannot be played is refused with the reason, else the file dialog asks for the name.
     * @returns {Promise<void>}
     */
    const saveMap = async () => {
      scenario.save();
      const problem = findMapProblem(state, scenario.empire.objects);
      if (problem) {
        await openWindow(() => messageBox(context, texts.get(PROBLEM_TEXTS, problem.title), texts.get(PROBLEM_TEXTS, problem.body), [{ label: texts.get(...CommonText.Ok), value: true }]));
        return;
      }
      await openWindow(() => openMapFileDialog(context, root, {
        mode: "save", name: mapName,
        save: async (path) => {
          await gameFolder.writeBytes(path, saveMapFile({ parsed, state, grids: this.map, cells, cameraCell }));
          // The write ends with the route work of a load (RebuildRoutes of ScenarioSaveShortLive).
          await rebuildRoutesAfterSave(context, scenario.empire);
          mapName = mapNameOf(path);
          this.chrome.update();
          this.redraw();
        },
      }));
    };

    /**
     * Runs a menu row or sidebar button.
     * @param {string} action action name
     * @param {number} [parameter] parameter of the button
     * @returns {unknown} the promise of a window, or nothing
     */
    const run = (action, parameter) => {
      if (windowOpening) return undefined;
      if (POINT_RESETS[action]) {
        clearMapPoints(section, POINT_RESETS[action]);
        syncEntryPoints(state);
        return void this.chrome.update();
      }
      switch (action) {
        case "tool": return pickAction(parameter);
        case "mapSettings": return showSettings();
        case "empireEditor":
          tools.start(null);
          return openWindow(() => openEditorWindow("WindowEditorEmpireMap", context));
        case "newMap": return newMap();
        case "loadMap": return openWindow(() => openMapFileDialog(context, root, {
          mode: "load", name: mapName, open: (path) => context.screens.show("editor", { mapPath: path, keepEntry: true, empireSlot }),
        }));
        case "saveMap": return saveMap();
        case "exit": return context.screens.show("front-menu");
        case "refreshMap":
          refreshEditorMap(state, cells);
          return void this.redraw();
        case "rotate":
          return rotateCityView(this.map, parameter, () => this.redraw(), (bridgeTurn) => {
            state.viewTurn = this.map.viewTurn;
            refreshRotatedImages(context, state, this.map, this.map.orientation, bridgeTurn);
            if (state.grids?.wallRouting) buildWallRouting(state);
          }, () => postCityWarning(state, WARNING_ORIENTATION, this.map.orientation));
        case "help": return void openMessageType(context, state, HELP_MESSAGE);
        case "guide": return openGuide();
        case "display": return openDisplayOptions(context);
        case "sound": return openWindow(() => openSoundOptions(context));
        case "speed": return openWindow(() => openSpeedOptions(context));
        case "gameOptions": return openWindow(() => openGameOptions(context));
        case "tooltips":
          if (!context.settings) return undefined;
          context.settings.tooltips = context.settings.tooltips === 2 ? 0 : context.settings.tooltips === 0 ? 1 : 2;
          return saveSettings(gameFolder, context.settings);
        default: return undefined;
      }
    };

    /**
     * Opens the guide of the editor, a text file of the game folder, outside the game.
     * @returns {Promise<void>}
     */
    const openGuide = async () => {
      // The page opens within the press, which the browser asks for; the text follows.
      const page = window.open("", "_blank");
      const bytes = await gameFolder.tryReadBytes(GUIDE_FILE);
      if (!bytes) return void page?.close();
      const url = URL.createObjectURL(new Blob([bytes], { type: "text/plain" }));
      if (page) page.location.href = url;
    };

    const canvas = el("canvas", { class: "map-canvas" });
    this.chrome = await buildEditorChrome(root, context, canvas, { signal, run, state, cells, scenario, mapName: () => mapName });

    this.map = new CityRenderer(canvas, context);
    const map = this.map;
    await map.load(parsed);
    for (const name of ["cityOrientation", "orientation", "mapOrientation"]) {
      Object.defineProperty(state, name, { get: () => map.orientation, configurable: true });
    }
    state.grids = map;
    state.desirabilityGrid = map.desirability;
    Object.defineProperty(map, "mapOrigin", { get: () => state.mapOrigin ?? 0, configurable: true });
    Object.defineProperty(map, "width", { get: () => info.mapWidth, configurable: true });
    Object.defineProperty(map, "height", { get: () => info.mapHeight, configurable: true });
    state.nativeImages = info.nativeImages;
    state.monumentEra = info.monumentEra ?? 0;
    await loadSceneMonumentLibraries(context, { monumentEra: state.monumentEra, missionId: state.missionId ?? 0, pyramidStyle: state.pyramidStyle, goalDefinitionIds: state.goalDefinitionIds, title: state.scenarioMetadata?.title });
    state.surfaceRefresh = (s) => refreshSurfaceImages(context, s, map, map.orientation);
    state.roadRefresh = (s) => refreshRoadImages(context, map, map.orientation, s);
    state.waterRefresh = (s) => refreshWaterImages(context, s, map, map.orientation);
    state.sweepRefresh = (s, rect) => refreshSweepImages(context, s, map, map.orientation, rect);
    map.imageBases = canalImageBases(context);
    state.evolveContext = { imageContext: context };
    // A map read from a file gets the steps of the map loader (mapLoad.js); a new map only clears the walkers and creates
    // the reserved flags (EditorMapReset, then WalkerReservedInitialize).
    if (params.mapPath) {
      prepareEditorMap(state, parsed.mapVersion);
      // The loader reset the events: the chunk the map is saved from and the event list of the editor take them over.
      parsed.sections.events.data.set(encodeChunks({ parsed, state, grids: map }, ["events"]).events);
      Object.assign(scenario.events, decodeEventTable(parsed.sections.events));
    } else {
      createReservedFlags(state);
    }
    buildNativeSettlements(state, context);
    rebuildMapImages(context, state, map, map.orientation);
    ensureRoutingGrids(state);
    finishLoadedImages(context, state, map, map.orientation);
    rebuildMonumentSlots(state);
    if (params.mapPath) finishEditorMap(state);
    map.animationSource = createAnimationSource(state);
    state.viewTurn = map.viewTurn;
    await map.preload();
    await preloadWalkerSprites(map, state.walkers, map.orientation);
    state.lifecycleContext = { ...context, groundImage: (grids, x, y) => groundImage(grids, x, y, context) };

    this.minimap = new Minimap(this.chrome.minimap, map);
    const minimap = this.minimap;
    minimap.cityState = () => state;
    minimap.attach(context, state.buildings, () => this.redraw?.());
    minimap.walkerSource = () => ({
      walkers: state.walkers, formations: state.formations, buildings: state.buildings,
      heads: ensureTileChain(state)?.gridHeads ?? null, overlay: 0, climate: mapField(section, "climate"), city: state.city,
    });
    loadGhostMask(context).then(() => this.redraw?.());

    const tools = createEditorTools({
      context, state, cells, map, models: buildingModels(context),
      locked: () => preview || windowOpening || this.chrome.menuOpen() || this.chrome.popupOpen(),
      changed: () => this.chrome.update(),
      redraw: () => this.redraw?.(),
      showInfo: (tile) => void openWindow(() => openTileInfo(context, { state, info, parsed }, tile, { orientation: map.viewTurn, renderer: map })),
    });
    this.redraw = startMapView(canvas, map, minimap, signal, tools, () => context.settings?.scrollSpeed, state);
    // Two fingers tapped together beside the map end the tool when one is chosen, as on the map.
    root.addEventListener(TWO_FINGER_TAP_EVENT, (event) => {
      if (tools.type === null || document.querySelector("dialog[open]")) return;
      event.preventDefault();
      tools.rightClick(null);
    }, { signal });
    context.goToTile = (tile) => {
      map.focusTile(tile.x, tile.y);
      this.redraw();
    };
    state.focusView = (tile) => context.goToTile({ x: tile % MAP_SIDE, y: Math.trunc(tile / MAP_SIDE) });
    minimap.onPick(({ x, y }) => context.goToTile({ x, y }));
    // The map flags tell what they mark.
    const tooltipSource = { canvas, renderer: map, state, overlay: () => 0 };
    installTooltips(context).attachCity(tooltipSource);
    signal.addEventListener("abort", () => context.tooltips.detachCity(tooltipSource));
    map.onImageReady = () => this.redraw();

    /**
     * Whether the map of the editor is in front.
     * @returns {boolean} false under a dialog or a menu
     */
    const inFront = () => !windowOpening && !document.querySelector(WINDOWS_IN_FRONT) && !this.chrome.menuOpen();
    addEventListener("keydown", (event) => {
      if (event.key === "Control") tools.setImmediate(true);
      if (event.key === "F12") {
        event.preventDefault();
        context.minimapShowAll = !minimap.showAll;
        minimap.showAll = context.minimapShowAll;
        return void this.redraw();
      }
      // Alt+D lets the view pass the edge of the map from the next camera move on, whatever window is in front.
      if (event.altKey && !event.ctrlKey && event.code === "KeyD") {
        event.preventDefault();
        context.wideCameraBounds = !map.wideBounds;
        map.wideBounds = context.wideCameraBounds;
        return void this.redraw();
      }
      if (!inFront() || event.target?.closest?.("input, textarea")) return undefined;
      const part = { PageDown: 1, PageUp: 2, Home: 0 }[event.key];
      if (part !== undefined) {
        event.preventDefault();
        return void run("rotate", part);
      }
      if (event.altKey && event.code === "KeyZ") {
        event.preventDefault();
        return void run("refreshMap");
      }
      const slot = bookmarkSlotOfKey(event.key);
      if (slot < 0 || event.altKey || event.shiftKey) return undefined;
      event.preventDefault();
      if (event.ctrlKey) return void setBookmark(state, slot, map.tileAt(canvas.width / 2, canvas.height / 2));
      const tile = bookmarkTile(state, slot);
      return tile ? void context.goToTile(tile) : undefined;
    }, { signal });
    addEventListener("keyup", (event) => event.key === "Control" && tools.setImmediate(false), { signal });
    addEventListener("blur", () => tools.setImmediate(false), { signal });
    minimap.showAll = context.minimapShowAll ?? false;
    map.wideBounds = context.wideCameraBounds ?? false;

    const drawnWalkers = new Set();
    const walkerBases = new Map();
    const always = () => true;
    map.tileWalkers = (ctx, renderer, tile) => drawTileWalkers(ctx, renderer, state, tile, walkerBases, drawnWalkers, always);
    map.highWalkers = (ctx, renderer, tile) => drawHighTileWalkers(ctx, renderer, state, tile, always);
    map.occludes = (tile) => tileOccludes(state, map.buildingIds, tile);
    map.walkerPass = (ctx, renderer) => {
      drawWalkers(ctx, renderer, state, drawnWalkers, always);
      drawnWalkers.clear();
      walkerBases.clear();
      tools.drawGhost(ctx, renderer);
    };

    let lastTick = performance.now();
    /**
     * One frame: the sounds, the ticks that fell due, the warnings and the animations.
     * @param {number} now time of the frame in ms
     * @returns {void}
     */
    const step = (now) => {
      if (signal.aborted) return;
      const { settings } = context;
      const front = inFront();
      const random = () => crtRandom(state);
      context.cityMusic ??= new CityMusic(context.musicTable, state.missionId ?? 0);
      context.cityMusic.frame({ player: context.music, city: state.city, settings, random, now, cityWindow: front });
      context.ambient?.sync(state, settings, { scrolling: Boolean(map.scrolling), listening: front, tiles: () => middleTiles(map, state.buildings) });
      // Of the windows over the editor only the event list and the game options are ones in which the ticks run (tickWindows.js).
      const covered = document.querySelector("dialog[open]") !== null;
      if (windowHoldsTicks() || (windowOpening && !covered) || this.chrome.menuOpen() || tools.dragging()) lastTick = now;
      else if (map.scrolling) lastTick = holdTicks({ lastTickMs: lastTick, nowMs: now, gameSpeed: settings?.gameSpeed ?? 100 });
      else {
        const due = ticksDue({ lastTickMs: lastTick, nowMs: now, gameSpeed: settings?.gameSpeed ?? 100 });
        lastTick = due.lastTickMs;
        if (due.count > 0) {
          const started = performance.now();
          for (let tick = 0; tick < due.count; tick += 1) {
            if (tick > 0 && performance.now() - started >= TICK_BUDGET_MS) break;
            advanceTick(state);
          }
          map.advanceAnimation();
          // An open window keeps the frame it was opened over.
          if (!covered) this.redraw();
        }
      }
      this.chrome.drawWarnings();
      if (!covered && map.advanceFrame(now)) this.redraw({ minimap: false });
      requestAnimationFrame(step);
    };
    requestAnimationFrame(step);
  },

  /**
   * Stops the editor and its map.
   * @returns {void}
   */
  unmount() {
    this.controller?.abort();
    this.context?.ambient?.stop();
    this.minimap?.dispose();
    this.map?.dispose();
    if (this.context) this.context.editor = null;
  },
};
