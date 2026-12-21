/**
 * The building info window (BuildingInfoLive.c, BuildingInfoPanels.c and the per-kind info files). The window is
 * 29 blocks wide and as high as its page needs (windowHeightBlocks); the page for the building kind draws its
 * contents over the outer panel. Help sits bottom left and close bottom right (the "?" and "V" of the native
 * window); right-click, Escape and the close button close the window.
 */
import { nativeWindow } from "../dialogs.js";
import { el, place } from "../dom.js";
import { findRoadAccess } from "../../sim/walkerSpawn.js";
import { gridIndex } from "../../render/cityGeometry.js";
import { BuildingKind, HeightBlocks, buildingKind, windowHeightBlocks } from "./buildingKinds.js";
import { BLOCK, ImageTag, HelpCloseOffset, windowImageButton } from "./buildingInfoPage.js";
import { advisorButtonNodes } from "./advisorButtons.js";
import { openAdvisors } from "../advisors/advisorWindow.js";
import { housePage } from "./pages/housePage.js";
import { servicePage } from "./pages/servicePage.js";
import { industryPage } from "./pages/industryPage.js";
import { storagePage, storedRows, storageHeightBlocks, isGranary } from "./pages/storagePage.js";
import { monumentsPage } from "./pages/monumentsPage.js";
import { genericPage } from "./pages/genericPage.js";
import { templePage } from "./pages/templePage.js";
import { terrainPage, terrainHeightBlocks, TerrainInfo } from "./pages/terrainPage.js";
import { terrainKindOf, TERRAIN_KEEP } from "./terrainKind.js";
import { warshipPage } from "./pages/warshipPage.js";
import { walkersOnTile, WARSHIP_WINDOW_BLOCKS } from "./walkerInfo.js";
import { walkerSpeechPath } from "./walkerPhrase.js";
import { SpeechPlayer } from "../../assets/media.js";
import { WARSHIP_TYPE } from "../../sim/warships.js";

/** Page of each building kind; each is `async (context, view) => nodes`. */
const PAGES = Object.freeze({
  [BuildingKind.House]: housePage,
  [BuildingKind.Service]: servicePage,
  [BuildingKind.Industry]: industryPage,
  [BuildingKind.Storage]: storagePage,
  [BuildingKind.Monument]: monumentsPage,
  [BuildingKind.Temple]: templePage,
  [BuildingKind.Generic]: genericPage,
});

/** Native placement of the help and close buttons inside the window (BuildingInfoLive HelpClose records). */
const BOTTOM_BUTTONS_UP = 40;
const HELP_BUTTON = Object.freeze({ x: 14, y: 0, width: 27, height: 27 });
const CLOSE_BUTTON = Object.freeze({ x: 424, y: 3, width: 24, height: 24 });

/** Key that closes the window (the rest of the keys go to the game). */
const ESCAPE_KEY = "Escape";

/** Screen origin of the 640 x 480 modal frame on the 1024 x 768 screen (the frame is centred). */
const FRAME_ORIGIN = Object.freeze({ x: 192, y: 144 });
/** PositionWindow for a 768 pixel display: x 188 (248 with the panel on the right), bottom 760 or top 32. */
const WINDOW_X = 188;
const WINDOW_X_PANEL = 248;
const WINDOW_TOP = 32;
const WINDOW_BOTTOM = 760;
/** Pointer heights at or above this value put the window at the top of the screen (PositionWindow). */
const POINTER_SPLIT = 396;

/**
 * Laborers a building type employs, from the labor configuration of the city state (the building model rows
 * of the host); 0 when the state has no configuration.
 * @param {object} state city state with the labor configuration
 * @param {number} type BuildingType value
 * @returns {number} laborers
 */
export function laborersOf(state, type) {
  return state?.laborConfig?.laborersOf?.(type) ?? 0;
}

/**
 * True when a road lies within the walker access radius of the footprint (the road access the native window
 * recomputes from the map, not the stored flag, which only industries and granaries keep up to date).
 * @param {object} state city state with the grids and map origin
 * @param {{x: number, y: number, size?: number}} footprint tile and footprint size
 * @returns {boolean} true when there is road access
 */
export function hasRoadAccessAt(state, footprint) {
  if (!state?.grids?.terrain) return false;
  return findRoadAccess(state.grids, { x: footprint.x, y: footprint.y, size: footprint.size ?? 1 }, state.mapOrigin ?? 0) !== null;
}

/**
 * Window origin on the screen (PositionWindow): the bottom of the screen when the pointer is in the upper half,
 * else the top; the panel position mode moves the window to the right.
 * @param {number} heightBlocks window height in blocks
 * @param {{mouseY?: number, panelPositionMode?: number}} [placement] pointer height and panel mode
 * @returns {{x: number, y: number}} window origin in screen pixels
 */
export function windowOrigin(heightBlocks, placement = {}) {
  const mouseY = placement.mouseY ?? 0;
  const y = mouseY <= POINTER_SPLIT ? WINDOW_BOTTOM - heightBlocks * BLOCK : WINDOW_TOP;
  const x = placement.panelPositionMode === 1 ? WINDOW_X_PANEL : WINDOW_X;
  return { x, y };
}

/**
 * Places the window contents in the modal frame: the body is a box at the window origin, so every node keeps
 * its window-relative position.
 * @param {object[]} nodes window nodes
 * @param {{x: number, y: number}} origin window origin in screen pixels
 * @returns {object} the body node
 */
function windowBody(nodes, origin) {
  return place(el("div", { class: "building-info-body" }, ...nodes), origin.x - FRAME_ORIGIN.x, origin.y - FRAME_ORIGIN.y);
}

/**
 * Placement of a button record relative to the bottom buttons row.
 * @param {number} rowTop top of the bottom buttons row in window pixels
 * @param {{x: number, y: number, width: number, height: number}} record native button record
 * @returns {{x: number, y: number, width: number, height: number}} placement in window pixels
 */
function helpAt(rowTop, record) {
  return { x: record.x, y: rowTop + record.y, width: record.width, height: record.height };
}

/** Image focus ids of the help and close buttons (the hover tooltips of the building info window). */
const HELP_TIP_IMAGE = 10;
const CLOSE_TIP_IMAGE = 11;

/**
 * Shows a built window: the page nodes, the help and close buttons, the Escape key and the window placement.
 * Resolves when the window closes.
 * @param {object} context game context (texts, sprites, optional showHelp(helpId))
 * @param {object} view window view (heightBlocks, helpId, building ...)
 * @param {Function} page page function `async (context, view) => nodes`
 * @param {object} [placement] pointer height and panel mode
 * @returns {Promise<void>} resolves when the window is closed
 */
async function showWindow(context, view, page, placement) {
  let nodes = await page(context, view);
  /* A redraw (order buttons, list selection) rebuilds the page nodes, then draws the window again. */
  view.redraw = async () => {
    nodes = await page(context, view);
    redrawWindow?.();
  };
  let redrawWindow = null;
  const origin = windowOrigin(view.heightBlocks, placement);
  const buttonY = view.heightBlocks * BLOCK - BOTTOM_BUTTONS_UP;
  let close = null;
  /* Pages that hand over to the map (the legion target button) close the window through the view. */
  view.close = () => close?.(true);
  const onKey = (event) => {
    if (event.key !== ESCAPE_KEY) return;
    event.preventDefault();
    close?.();
  };
  const help = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Help, tipImage: HELP_TIP_IMAGE, ...helpAt(buttonY, HELP_BUTTON) },
    "Help", () => context.showHelp?.(view.helpId));
  const closeButton = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, tipImage: CLOSE_TIP_IMAGE, ...helpAt(buttonY, CLOSE_BUTTON) },
    "Close", () => close?.(true));
  /* The advisor buttons of a building; a click closes the window and opens that advisor. */
  const advisorButtons = await advisorButtonNodes(context, view, buttonY, (advisor) => {
    close?.(true);
    void openAdvisors(context, { state: view.state, info: view.info, parsed: view.parsed }, advisor);
  });
  document.addEventListener("keydown", onKey, true);
  try {
    await nativeWindow((again, done) => {
      close = done;
      redrawWindow = again;
      return [windowBody([...nodes, help, closeButton, ...advisorButtons], origin)];
    }, null, "city-window building-info-window");
  } finally {
    document.removeEventListener("keydown", onKey, true);
  }
}

/**
 * Opens the building info window for a building. `data` is `{ state, info, parsed }` as for the advisor window.
 * Resolves when the window closes; resolves at once with null when there is no such building.
 * @param {object} context game context (texts, imageTags, sprites, models, optional showHelp(helpId))
 * @param {{state: object, info?: object, parsed?: object}} data city state, scenario info and parsed save
 * @param {number} buildingId index of the building in state.buildings
 * @param {{mouseY?: number, panelPositionMode?: number}} [placement] pointer height and panel mode
 * @returns {Promise<void|null>} resolves when the window is closed
 */
export async function openBuildingInfo(context, data, buildingId, placement = {}) {
  const building = data?.state?.buildings?.[buildingId];
  if (!building) return null;
  const type = building.buildingType;
  const kind = buildingKind(type);
  const road = hasRoadAccessAt(data.state, building);
  const view = {
    building: { ...building, hasRoadAccess: road ? 1 : 0 }, buildingId, type, state: data.state, info: data.info,
    parsed: data.parsed,
    laborers: laborersOf(data.state, type),
    cityPopulation: data.state.city?.population ?? 0,
    allocated: false,
    helpId: null,
    heightBlocks: windowHeightBlocks(type),
  };
  if (kind === BuildingKind.Storage && !isGranary(type)) view.heightBlocks = storageHeightBlocks(storedRows(building).length);
  return showWindow(context, view, PAGES[kind], placement);
}

/**
 * First little-endian dword of a parsed save section (the entry and exit flag tiles).
 * @param {{sections?: object}|null|undefined} parsed parsed save
 * @param {string} name section name
 * @returns {number|undefined} the dword, or undefined when the section is missing
 */
function sectionDword(parsed, name) {
  const bytes = parsed?.sections?.[name]?.data;
  return bytes && bytes.byteLength >= 4 ? new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength).getUint32(0, true) : undefined;
}

/**
 * Type of the building a cleared tile belonged to, from the saved building type grid (ChunkBuildingTypes).
 * @param {{sections?: object}|null|undefined} parsed parsed save
 * @param {number} index grid index of the tile
 * @returns {number} building type, 0 when the save has no entry
 */
function savedRubbleType(parsed, index) {
  return parsed?.sections?.buildingTypes?.data?.[index] ?? 0;
}

/**
 * Opens the terrain info window of an empty tile (InfoDrawTerrain): trees and woodland, or empty land.
 * Resolves when the window is closed.
 * @param {object} context game context
 * @param {{state: object, info?: object, parsed?: object}} data city state, scenario info and parsed save
 * @param {{x: number, y: number}} tile map tile under the pointer
 * @param {{mouseY?: number, panelPositionMode?: number}} [placement] pointer height and panel mode
 * @returns {Promise<void>} resolves when the window is closed
 */
export async function openTerrainInfo(context, data, tile, placement = {}) {
  const walkers = walkersOnTile(data.state.walkers, tile.x, tile.y);
  // A warship on the tile opens its own panel (native ship panel), other walkers are listed in the terrain window.
  const ship = walkers.find((walker) => walker.type === WARSHIP_TYPE);
  if (ship) {
    return showWindow(context, { state: data.state, walker: ship, heightBlocks: WARSHIP_WINDOW_BLOCKS, helpId: null }, warshipPage, placement);
  }
  const road = hasRoadAccessAt(data.state, { x: tile.x, y: tile.y, size: 1 });
  /* The clicked tile is a grid tile (cityScreen), so its grid index needs no map origin. */
  const index = gridIndex(tile.x, tile.y);
  const terrainKind = data.state.grids?.terrain
    ? terrainKindOf(data.state.grids, index, { entryTile: sectionDword(data.parsed, "entryTile"), exitTile: sectionDword(data.parsed, "exitTile") })
    : TerrainInfo.EmptyLand;
  /* A tile that keeps the previous kind opens no window (native -1). */
  if (terrainKind === TERRAIN_KEEP) return null;
  const view = {
    building: { x: tile.x, y: tile.y, size: 1, hasRoadAccess: road ? 1 : 0, numWorkers: 0, housesCovered: 0 },
    buildingId: -1, type: null, state: data.state, info: data.info, parsed: data.parsed, laborers: 0,
    cityPopulation: data.state.city?.population ?? 0, allocated: false, helpId: null,
    heightBlocks: terrainHeightBlocks(terrainKind),
    terrainKind,
    canalWater: (data.state.grids?.canalWater?.[index] ?? 0) !== 0,
    rubbleType: data.state.rubbleTypes?.get(index) ?? savedRubbleType(data.parsed, index),
    walkers,
    climate: data.info?.climate ?? 0,
    orientation: placement.orientation ?? 0,
    renderer: placement.renderer ?? null,
    onSelectWalker: (walker) => playWalkerSpeech(context, data.state, view, walker),
  };
  if (walkers.length > 0) playWalkerSpeech(context, data.state, view, walkers[0]);
  return showWindow(context, view, terrainPage, placement);
}

/**
 * Plays the speech of the walker shown when the terrain window opens (native InfoWalkerSelectionVoice), when speech is
 * enabled in the settings. The speech channel replaces a speech still playing.
 * @param {object} context game context with settings and game folder
 * @param {object} state city state with the buildings
 * @param {{climate: number}} view window view with the scenario climate
 * @param {object} walker walker record shown
 * @returns {void}
 */
function playWalkerSpeech(context, state, view, walker) {
  const settings = context.settings ?? {};
  if (!(settings.soundSpeechEnabled ?? 1)) return;
  const path = walkerSpeechPath(walker, { buildings: state.buildings, climate: view.climate });
  if (!path) return;
  context.speech ??= new SpeechPlayer(context.gameFolder);
  void context.speech.play(path, (settings.soundSpeechVolume ?? 100) / 100);
}
