/**
 * The building info window (BuildingInfoLive.c, BuildingInfoPanels.c and the per-kind info files). The window is
 * 29 blocks wide and as high as its page needs (windowHeightBlocks); the page for the building kind draws its
 * contents over the outer panel. Help sits bottom left and close bottom right (the "?" and "V" of the native
 * window); right-click, Escape and the close button close the window.
 */
import { nativeWindow } from "../dialogs.js";
import { el, place } from "../dom.js";
import { cityScreenSize } from "../uiTextures.js";
import { gridIndex } from "../../render/cityGeometry.js";
import { BuildingKind, HeightBlocks, buildingKind, windowHeightBlocks } from "./buildingKinds.js";
import { BLOCK, ImageTag, HelpCloseOffset, windowImageButton, hasRoadAccessAt } from "./buildingInfoPage.js";
import { advisorButtonNodes } from "./advisorButtons.js";
import { advisorMayOpen, openAdvisors } from "../advisors/advisorWindow.js";
import { housePage, currentEvolveText } from "./pages/housePage.js";
import { servicePage } from "./pages/servicePage.js";
import { industryPage } from "./pages/industryPage.js";
import { storagePage } from "./pages/storagePage.js";
import { availableLists } from "./storageOrdersWindow.js";
import { monumentsPage } from "./pages/monumentsPage.js";
import { genericPage } from "./pages/genericPage.js";
import { contentPage } from "./pages/contentPage.js";
import { harborPage } from "./pages/harborPage.js";
import { templePage } from "./pages/templePage.js";
import { terrainPage, terrainHeightBlocks, TerrainInfo } from "./pages/terrainPage.js";
import { terrainKindOf, TERRAIN_BUILDING, TERRAIN_KEEP } from "./terrainKind.js";
import { legionPage } from "./pages/fortPage.js";
import { transportPage, warshipPage } from "./pages/warshipPage.js";
import { collectWalkers, selectedMilitary } from "./walkerInfo.js";
import { openMessageType } from "../messages/messageDialog.js";
import { BuildingType } from "../../sim/buildMenu.js";
import { BuildingField, BuildingState, linkRecordAliases } from "../../sim/cityState.js";
import { followLink } from "../../sim/fire.js";
import { roadAccessNearby, roadAccessTempleComplex } from "../../sim/military/recruiterSpawn.js";
import { pyramidOfComplex } from "../../sim/pyramidPlacement.js";
import { storageOrdersVisibleRows } from "../../sim/storage.js";
import { walkerSpeechPath } from "./walkerPhrase.js";
import { phraseMemory, updateWalkerPhrase } from "../../sim/walkerPhraseChoice.js";
import { playBuildingSound } from "../buildingSound.js";
import { requestWalkerSound } from "../../sim/walkerSoundRequests.js";
import { SpeechPlayer } from "../../assets/media.js";
import { WARSHIP_TYPE } from "../../sim/warships.js";
import { sectionDword } from "../../assets/saveFile.js";

/** Page of each building kind; each is `async (context, view) => nodes`. */
const PAGES = Object.freeze({
  [BuildingKind.House]: housePage,
  [BuildingKind.Service]: servicePage,
  [BuildingKind.Industry]: industryPage,
  [BuildingKind.Storage]: storagePage,
  [BuildingKind.Monument]: monumentsPage,
  [BuildingKind.Temple]: templePage,
  [BuildingKind.Content]: contentPage,
  [BuildingKind.Harbor]: harborPage,
  [BuildingKind.Generic]: genericPage,
});

/** Display mode the page is laid out for when the settings name none (1024 x 768). */
const DEFAULT_DISPLAY_MODE = 3;

/**
 * Whether the orders list of a storage yard fits without scrolling.
 * @param {object} context game context with the settings
 * @param {number} count resources of the yard
 * @returns {boolean} true when every resource has a row
 */
function yardListFits(context, count) {
  return storageOrdersVisibleRows(context.settings?.displayMode || DEFAULT_DISPLAY_MODE) >= count;
}

/** Native placement of the help and close buttons inside the window (BuildingInfoLive HelpClose records). */
const BOTTOM_BUTTONS_UP = 40;
const HELP_BUTTON = Object.freeze({ x: 14, y: 0, width: 27, height: 27 });
const CLOSE_BUTTON = Object.freeze({ x: 424, y: 3, width: 24, height: 24 });

/**
 * Places of the window by the screen height (PositionWindow): x, x with the panel on the right, the window's bottom and the
 * pointer height below which the window goes to the top. The smallest screen always has the window at the top.
 */
const WINDOW_PLACES = Object.freeze({
  480: { x: 8, panelX: 68, bottom: 0, split: -Infinity },
  600: { x: 68, panelX: 128, bottom: 592, split: 312 },
  768: { x: 188, panelX: 248, bottom: 760, split: 396 },
});
const WINDOW_TOP = 32;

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
 * Window origin on the screen (PositionWindow): the bottom of the screen when the pointer is in the upper half,
 * else the top; the panel position mode moves the window to the right.
 * @param {number} heightBlocks window height in blocks
 * @param {{mouseY?: number, panelPositionMode?: number}} [placement] pointer height and panel mode
 * @param {number} [screenHeight] height of the screen of the display mode
 * @returns {{x: number, y: number}} window origin in screen pixels
 */
export function windowOrigin(heightBlocks, placement = {}, screenHeight = cityScreenSize.height) {
  const spot = WINDOW_PLACES[screenHeight];
  const y = (placement.mouseY ?? 0) <= spot.split ? spot.bottom - heightBlocks * BLOCK : WINDOW_TOP;
  return { x: placement.panelPositionMode === 1 ? spot.panelX : spot.x, y };
}

/**
 * Places the window contents in the modal frame: the body is a box at the window origin, so every node keeps
 * its window-relative position.
 * @param {object[]} nodes window nodes
 * @param {{x: number, y: number}} origin window origin in screen pixels
 * @returns {object} the body node
 */
function windowBody(nodes, origin) {
  return place(el("div", { class: "building-info-body" }, ...nodes), origin.x - cityScreenSize.left, origin.y - cityScreenSize.top);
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
  /* An advisor button closes the window and opens that advisor; an advisor the assignment does not have yet only
     posts the warning and the window stays (native AdvisorsShowChecked). */
  view.openAdvisor = (advisor) => {
    if (!advisorMayOpen(context, view.state, advisor)) return;
    close?.(true);
    void openAdvisors(context, { state: view.state, info: view.info, parsed: view.parsed }, advisor);
  };
  let nodes = await page(context, view);
  /* The orders view has its own top and height; its page sets view.ordersLayout. */
  const origin = () => (view.ordersLayout ? { ...windowOrigin(view.heightBlocks, placement), y: view.ordersLayout.top } : windowOrigin(view.heightBlocks, placement));
  /* A redraw (order buttons, list selection) rebuilds the page nodes, then draws the window again. */
  view.redraw = async () => {
    nodes = await page(context, view);
    redrawWindow?.();
  };
  let redrawWindow = null;
  const buttonY = view.heightBlocks * BLOCK - BOTTOM_BUTTONS_UP;
  let close = null;
  /* Pages that hand over to the map (the legion target button) close the window through the view. */
  view.close = () => close?.(true);
  const help = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Help, tipImage: HELP_TIP_IMAGE, ...helpAt(buttonY, HELP_BUTTON) },
    "Help", () => void openMessageType(context, view.state, view.helpId > 0 ? view.helpId : HELP_INDEX_MESSAGE));
  const closeButton = await windowImageButton(context, { tag: ImageTag.HelpClose, offset: HelpCloseOffset.Close, tipImage: CLOSE_TIP_IMAGE, ...helpAt(buttonY, CLOSE_BUTTON) },
    "Close", () => { view.onCloseButton?.(); close?.(true); });
  /* The advisor buttons of a building; a click closes the window and opens that advisor. */
  const advisorButtons = await advisorButtonNodes(context, view, buttonY, view.openAdvisor);
  /* The letter keys of the unit panels (WindowProcedureKeys.c, the building info window with a legion or ship). */
  const onKey = (event) => {
    // A held key repeats only its scrolling (WM_KEYDOWN); a letter gives its order once.
    if (event.ctrlKey || event.altKey || event.metaKey || (event.repeat && event.key.length === 1) || document.querySelectorAll("dialog[open]").length > 1) return;
    view.onKey?.(event.key);
  };
  addEventListener("keydown", onKey);
  /* Escape is not the window's: the native key procedure answers it with the quit question over the window. */
  await nativeWindow((again, done) => {
    close = done;
    redrawWindow = again;
    if (view.ordersLayout) {
      place(help, HELP_BUTTON.x, view.ordersLayout.buttonsY, HELP_BUTTON.width, HELP_BUTTON.height);
      place(closeButton, CLOSE_BUTTON.x, view.ordersLayout.buttonsY + CLOSE_BUTTON.y, CLOSE_BUTTON.width, CLOSE_BUTTON.height);
      return [windowBody([...nodes, help, closeButton], origin())];
    }
    return [windowBody([...nodes, help, closeButton, ...advisorButtons], origin())];
  }, () => view.onRightClick?.(), "city-window building-info-window");
  removeEventListener("keydown", onKey);
}

/** Message of the help button of a window without a help message of its own (SmallButtonShowSelectedMessage). */
const HELP_INDEX_MESSAGE = 10;
/** Types whose window shows the first part of the building (NeedsMain and the temple complexes of BuildingDetails). */
const MAIN_PART_TYPES = new Set([
  BuildingType.StorageRoom, BuildingType.SenetHouse, BuildingType.Zoo, BuildingType.Sphinx, BuildingType.Booth, BuildingType.Bandstand,
  BuildingType.Pavilion, BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah,
  BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast,
]);
/** Parts of a pyramid complex: the temples and the causeway show their pyramid. */
const PYRAMID_COMPLEX_TYPES = new Set([BuildingType.MortuaryTemple, BuildingType.Causeway, BuildingType.ValleyTemple]);
/** Footprint whose road ring a storage yard reads. */
const YARD_ROAD_SIZE = 3;

/**
 * Building whose window a click on a building opens (BuildingInfoLiveInitialize and BuildingDetails): a pyramid complex
 * part and an entry tile show their pyramid, a parade ground its fort, and the parts of a composed building the first one.
 * @param {object} state city state
 * @param {number} buildingId building on the clicked tile
 * @returns {number} building shown
 */
export function shownBuilding(state, buildingId) {
  let id = buildingId;
  if (PYRAMID_COMPLEX_TYPES.has(state.buildings[id]?.buildingType)) id = pyramidOfComplex(state, id);
  if (state.buildings[id]?.buildingType === BuildingType.PyramidEntryTile) id = state.buildings[id].subtype ?? 0;
  const building = state.buildings[id];
  if (building?.buildingType === BuildingType.FortGround) return building.prevPartBuildingId;
  return MAIN_PART_TYPES.has(building?.buildingType) ? followLink(state.buildings, id) : id;
}

/**
 * Road access the window shows (BuildingDetails): a storage yard reads the ring of its first tile block, a shrine the
 * eight tiles around it, a temple complex the border of its area, and every other building the ring of its size.
 * @param {object} state city state
 * @param {object} building building record
 * @returns {boolean} true with road access
 */
export function windowRoadAccess(state, building) {
  const { buildingType: type, x, y } = building;
  if (type === BuildingType.StorageYard || type === BuildingType.StorageYardUp) return hasRoadAccessAt(state, { x, y, size: YARD_ROAD_SIZE });
  if (type >= BuildingType.ShrineOsiris && type <= BuildingType.ShrineGod9) return roadAccessNearby(state, x, y) !== null;
  if (type >= BuildingType.TempleComplexOsiris && type <= BuildingType.TempleComplexBast) {
    return roadAccessTempleComplex(state, x, y, building.industryOrientation ?? 0) !== null;
  }
  return hasRoadAccessAt(state, building);
}

/**
 * Opens the building info window for a building. `data` is `{ state, info, parsed }` as for the advisor window.
 * Resolves when the window closes; resolves at once with null when there is no such building.
 * @param {object} context game context (texts, imageTags, sprites, models)
 * @param {{state: object, info?: object, parsed?: object}} data city state, scenario info and parsed save
 * @param {number} clickedId building on the clicked tile
 * @param {{mouseY?: number, panelPositionMode?: number}} [placement] pointer height and panel mode
 * @returns {Promise<void|null>} resolves when the window is closed
 */
export async function openBuildingInfo(context, data, clickedId, placement = {}) {
  const { state } = data;
  if (!state?.buildings?.[clickedId]) return null;
  const buildingId = shownBuilding(state, clickedId);
  const building = state.buildings[buildingId];
  if (!building) return null;
  const type = building.buildingType;
  if (building.houseSize) building.houseEvolveText = currentEvolveText(state, buildingId);
  const lists = availableLists(state);
  if ((type === BuildingType.StorageYard || type === BuildingType.StorageYardUp) && yardListFits(context, lists.resources.length)) building.firstResourceRow = 1;
  const view = {
    building: linkRecordAliases({ ...building, hasRoadAccess: windowRoadAccess(state, building) ? 1 : 0 }, BuildingField), buildingId, type, state, info: data.info,
    parsed: data.parsed,
    laborers: laborersOf(state, type),
    cityPopulation: state.city?.population ?? 0,
    allocated: (state.laborCategories?.[building.laborCategory]?.allocated ?? 0) > 0,
    helpId: null,
    heightBlocks: windowHeightBlocks(type),
    /* Rubble grid entry of the building tile (details.rubbleType of BuildingInfoLive), named by the burning ruin page;
       a burning ruin covers its one tile, so its grid offset is the clicked tile. */
    rubbleType: rubbleTypeAt(data, building.gridOffset ?? (state.mapOrigin ?? 0) + gridIndex(building.x, building.y)),
  };
  playBuildingSound(context, building);
  return showWindow(context, view, PAGES[buildingKind(type)], placement);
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
 * Rubble type of a grid tile: the type recorded when the city cleared it, else the saved building type grid entry.
 * @param {{state: object, parsed?: object}} data city state and parsed save
 * @param {number} index grid index of the tile
 * @returns {number} building type, 0 when none is recorded
 */
function rubbleTypeAt(data, index) {
  return data.state.rubbleTypes?.get(index) ?? savedRubbleType(data.parsed, index);
}

/** Terrain kind of the last window: a tile without a kind of its own keeps it (native -1). */
let lastTerrainKind = TerrainInfo.Nothing;

/**
 * Opens the info window of a map tile (BuildingInfoLiveInitialize): the panel of a company or ship standing on the tile
 * or beside it, else the building of the tile, else its terrain with the walkers around it.
 * @param {object} context game context
 * @param {{state: object, info?: object, parsed?: object}} data city state, scenario info and parsed save
 * @param {{x: number, y: number}} tile map tile under the pointer
 * @param {{mouseY?: number, panelPositionMode?: number, orientation?: number, renderer?: object}} [placement] pointer height, panel mode and map view
 * @returns {Promise<void|null>} resolves when the window is closed
 */
export async function openTileInfo(context, data, tile, placement = {}) {
  const { state } = data;
  /* The clicked tile is a grid tile (cityScreen), so its grid index needs no map origin. */
  const index = gridIndex(tile.x, tile.y);
  const clickedId = state.grids?.buildingIds?.[index] ?? 0;
  const buildingId = clickedId > 0 ? shownBuilding(state, clickedId) : 0;
  if (buildingId > 0 && state.buildings[buildingId]?.state === BuildingState.Unused) return null;
  const kind = state.grids?.terrain
    ? terrainKindOf(state.grids, index, { entryTile: sectionDword(data.parsed, "entryTile"), exitTile: sectionDword(data.parsed, "exitTile"),
      lighthouse: state.buildings[buildingId]?.buildingType === BuildingType.Lighthouse, buildingId })
    : TerrainInfo.EmptyLand;
  if (kind !== TERRAIN_KEEP && kind !== TERRAIN_BUILDING) lastTerrainKind = kind;
  const walkers = collectWalkers(state, index);
  /* Each listed walker chooses what it says (CollectWalkers walkerMessage). */
  for (const walker of walkers) updateWalkerPhrase(state, walker);
  const military = selectedMilitary(walkers);
  if (military) return openMilitaryInfo(context, data, military, placement);
  if (kind === TERRAIN_BUILDING) return openBuildingInfo(context, data, buildingId, placement);
  return openTerrainInfo(context, data, tile, { ...placement, terrainKind: lastTerrainKind, walkers });
}

/**
 * Opens the panel of a company or of one of the city's ships (SelectMilitary).
 * @param {object} context game context
 * @param {{state: object}} data city state
 * @param {{formationId?: number, ship?: object}} military the company or ship
 * @param {object} placement pointer height and panel mode
 * @returns {Promise<void>} resolves when the window is closed
 */
function openMilitaryInfo(context, data, { formationId, ship }, placement) {
  const view = { state: data.state, walker: ship, building: { formationId }, buildingId: -1, heightBlocks: HeightBlocks.Default, helpId: null };
  return showWindow(context, view, !ship ? legionPage : ship.type === WARSHIP_TYPE ? warshipPage : transportPage, placement);
}

/**
 * Opens the terrain info window of a tile (InfoDrawTerrain) with the walkers around it.
 * @param {object} context game context
 * @param {{state: object, info?: object, parsed?: object}} data city state, scenario info and parsed save
 * @param {{x: number, y: number}} tile map tile under the pointer
 * @param {{terrainKind: number, walkers: object[], mouseY?: number, panelPositionMode?: number, orientation?: number, renderer?: object}} placement
 *   terrain kind, listed walkers, pointer height, panel mode and map view
 * @returns {Promise<void>} resolves when the window is closed
 */
async function openTerrainInfo(context, data, tile, placement) {
  const { terrainKind, walkers } = placement;
  const index = gridIndex(tile.x, tile.y);
  const view = {
    building: { x: tile.x, y: tile.y, size: 1 }, buildingId: -1, type: null, state: data.state, info: data.info, parsed: data.parsed, helpId: null,
    heightBlocks: terrainHeightBlocks(terrainKind),
    terrainKind,
    canalWater: (data.state.grids?.canalWater?.[index] ?? 0) !== 0,
    rubbleType: rubbleTypeAt(data, index),
    walkers,
    climate: data.info?.climate ?? 0,
    orientation: placement.orientation ?? 0,
    renderer: placement.renderer ?? null,
    onSelectWalker: (walker) => playWalkerSpeech(context, data.state, view, walker),
  };
  if (walkers.length > 0) playWalkerSpeech(context, data.state, view, walkers[0]);
  return showWindow(context, view, terrainPage, placement);
}

/** Sound of each animal kind when it is selected: hyena, lion, scorpion, asp, ostrich, antelope, hippo, crocodile, birds. */
const ANIMAL_CUES = new Map([[83, 0], [103, 1], [104, 2], [102, 3], [69, 4], [70, 5], [84, 6], [82, 7], [68, 8]]);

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
  const cue = ANIMAL_CUES.get(walker.type);
  if (cue !== undefined) {
    requestWalkerSound(state, walker, cue, 0);
    context.playWalkerSounds?.();
  }
  phraseMemory(state).shown = walker.phraseId ?? 0;
  if (!(settings.soundSpeechEnabled ?? 1)) return;
  const path = walkerSpeechPath(walker, { buildings: state.buildings, climate: view.climate });
  if (!path) return;
  context.speech ??= new SpeechPlayer(context.gameFolder);
  void context.speech.play(path, (settings.soundSpeechVolume ?? 100) / 100);
}
