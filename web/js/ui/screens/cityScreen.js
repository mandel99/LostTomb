/**
 * City screen: loads the scenario or saved game and shows the map with the city interface (top bar menus,
 * funds, population, date and the sidebar). The menu rows and sidebar buttons run the actions of the
 * original city window (WindowsMenuState.c, CityInputProgramData.c). Every menu row and sidebar button runs its action; the
 * "start timer" ankh of the command row opens the mission review (SmallButtonStartTimer, briefingScreen.js).
 */
import { el } from "../dom.js";
import { CityRenderer } from "../../render/cityRenderer.js";
import { MAP_SIDE, mapTileOfGrid } from "../../render/cityGeometry.js";
import { Minimap } from "../../render/minimap.js";
import { ensureTileChain } from "../../sim/tileChain.js";
import { adoptSavedTileChain } from "../../render/savedTileChain.js";
import { sidebarProblem } from "../../sim/cityProblem.js";
import { createCityState } from "../../sim/cityState.js";
import { updateTutorialMissionMessages } from "../../sim/tutorialFlags.js";
import { advanceTick } from "../../sim/simulationTick.js";
import { canPlace, footprintCornerOf, placeBuilding } from "../../sim/construction.js";
import { answerDemolition, commitClearLand as commitClearLandDrag } from "../../sim/clearLandCommit.js";
import { finishCommitLabel } from "../../sim/commitFinish.js";
import { commitHousing } from "../../sim/housingConstruction.js";
import { rebuildMonumentSlots } from "../../sim/monumentSlots.js";
import { needsWaterRevalidation, clearGhostTiles, repairHouseTilePlaces, repairLoadedState } from "../../sim/loadRepairs.js";
import { runGranarySupplyStep } from "../../sim/food.js";
import { upgradeLoadedRecords, upgradeSavedGame } from "../../sim/saveUpgrade.js";
import { rebuildRoutesAfterSave, refreshLoadedEmpire } from "../../sim/empireLoad.js";
import { beginConstructionCommit } from "../../sim/constructionWarnings.js";
import { constructionBegin } from "../../sim/undoArming.js";
import { canUndo, sidebarUndo } from "../../sim/undoRestore.js";
import { beginRouteFill, committedAnchors, dragPreview, isDragType } from "../../sim/constructionDrag.js";
import { commitCanal } from "../../sim/canalPlacement.js";
import { commitRoad } from "../../sim/roadPlacement.js";
import { commitSurfacePaint, isPaintType } from "../../sim/surfacePaint.js";
import { planWaterLiftConnection, setConstructionMarks } from "../../sim/waterLiftConnection.js";
import { isPaintedTool, markPreview, openPreview, paintPreview, previewCost, requestPreviewSound, restorePreview } from "../../sim/constructionPreview.js";
import { canalImageBases } from "../../sim/canalRouting.js";
import { placeWaterBridge } from "../../sim/waterBridges.js";
import { isWallType, placeWallStrip } from "../../sim/wallPlacement.js";
import { loadGhostMask, drawGhost, drawGhostCost, loadCostFont } from "../../render/constructionGhost.js";
import { drawSphinxGhost } from "../../render/sphinxGhost.js";
import { pyramidSpecOf, pyramidMouseAnchor } from "../../sim/pyramidPlacement.js";
import { monumentLiftAt } from "../../render/monumentStages.js";
import { drawMonumentStages } from "../../render/monumentDraw.js";
import { drawFarmCrops } from "../../render/farmCrops.js";
import { isFarmType } from "../../sim/farmTypes.js";
import { buildingRegionHasWater } from "../../sim/farmOperations.js";
import { drawPyramidPart } from "../../render/pyramidDraw.js";
import { drawHighTileWalkers, drawTileWalkers, drawWalkers, preloadWalkerSprites } from "../../render/walkerLayer.js";
import { buildingImage } from "../../sim/buildingImages.js";
import { gatehousePreview, isGatehouseStripType } from "../../sim/gatehousePlacement.js";
import {
  isTempleComplexType, isTempleUpgradeType, loadTempleComplexLibrary, templeComplexPreview, templeComplexRotation,
} from "../../sim/templeComplexPlacement.js";
import { drawTempleComplexGhost } from "../../render/templeComplexGhost.js";
import { drawTempleUpgradeGhost } from "../../render/templeUpgradeGhost.js";
import { drawVenueGhost } from "../../render/venueGhost.js";
import { drawStatueGhost, isStatueType, statueRotation } from "../../render/statueGhost.js";
import { drawBuildingGhost, toolStartRotation } from "../../render/buildingGhost.js";
import { drawWaterGhost, isWaterGhostType } from "../../render/waterGhost.js";
import { drawSunTempleGhost } from "../../render/sunTempleGhost.js";
import { drawPyramidGhost } from "../../render/pyramidGhost.js";
import { drawBridgeGhost, isBridgeGhostType } from "../../render/bridgeGhost.js";
import { drawFerryGhost, ferryCrossingLength } from "../../render/ferryGhost.js";
import { ferryLandingPreview, cancelFerryLink } from "../../sim/ferry.js";
import { drawMonumentPartsGhost, isMonumentPartsGhostType } from "../../render/monumentPartsGhost.js";
import { monumentSiteGeometry } from "../../sim/monumentPlacement.js";
import { drawFortGhost, isFortType } from "../../render/fortGhost.js";
import { HAIL_FLASH_FRAMES, HAIL_FRAME_MS, cityFrameFrozen, hailEffectOf, isHailSpeck, paintHailEffect } from "../../render/hailEffect.js";
import { hailCovers } from "../hailCovers.js";
import { isVenueType } from "../../sim/venues.js";
import { groundImage } from "../../sim/groundImages.js";
import { WARNING_ORIENTATION, WARNING_NOT_AVAILABLE, clearCityWarnings, postCityWarning } from "../../sim/cityWarnings.js";
import { commandsLocked } from "../../sim/military/legionOrders.js";
import { legionCommandKey, shipKey } from "../../sim/military/unitCommandOrders.js";
import { refreshFloodTiles, refreshRoadImages, refreshRotatedImages, refreshSurfaceImages, refreshSweepImages, refreshWaterImages } from "../../sim/rotationImages.js";
import { rebuildLoadedCoverage } from "../../sim/cultureRatings.js";
import { updateRoadNetworks } from "../../sim/roadNetworks.js";
import { updateKingdomAccess } from "../../sim/kingdomAccess.js";
import { buildWallRouting, ensureRoutingGrids } from "../../sim/routingGrids.js";
import { repairSentries } from "../../sim/military/towerSentry.js";
import { LegionCommandMode, fighterAtTile, legionMapInput } from "../../sim/military/legionTarget.js";
import { CursorSelector, CursorWindow, frameCursorSelector, selectCursor } from "../gameCursor.js";
import { UnitWindow, selectUnitAtTile, shipCursorSelector, transportTargetInput, warshipTargetInput } from "../../sim/military/shipCommands.js";
import { Adjust, adjustGameSpeed } from "../../sim/settingsActions.js";
import { rebuildMapImages, finishLoadedImages } from "../../sim/savedGameImages.js";
import { resetMatchTables } from "../../sim/surfaceMatchTables.js";
import { attachHostConfig, landMarkersOf, loadEnemyLibrary, refreshDifficultyModels } from "../../sim/hostConfig.js";
import { loadSpriteLibrarySlot } from "../../sim/spriteSlots.js";
import { reloadDifficultyModels } from "../../core/startup.js";
import { sectionDword } from "../../assets/saveFile.js";
import { groupRuntimeId } from "../../sim/buildingImages.js";
import { handleOutcome } from "../outcomeFlow.js";
import { missionRunOf, RunKind } from "../../sim/missionEnd.js";
import { replayFromMenu, restartFromMenu } from "../missionReplay.js";
import { dueMissionSave, SaveWord } from "../../sim/missionAutosave.js";
import { crtRandom } from "../../sim/gods.js";
import { applyMissionRecords, carriedSavings, normalizeOpenPlay, startCampaignMission, storeMissionPosition } from "../../sim/missionStart.js";
import { TICK_BUDGET_MS, holdTicks, ticksDue } from "../../sim/speed.js";
import { createAnimationSource } from "../../render/animationSource.js";
import { parseScenarioFile, parseSaveGame, scenarioInfo } from "../../assets/saveFile.js";
import { serializeLiveSaveGame, serializeLiveSaveGameInBackground, storePlayerName } from "../../sim/saveGameWriter.js";
import { openCityFileDialog } from "./fileDialogScreen.js";
import { createMapGesture, placementVibration } from "../mapGesture.js";
import { TWO_FINGER_TAP_EVENT, fingerOfWiderTap } from "../twoFingerRightClick.js";
import { limitMapZoom, mapZoomLimits, wheelZoom, zoomScroll } from "../mapZoom.js";
import { bookmarkSlotOfKey, bookmarkTile, setBookmark } from "../../sim/cityBookmarks.js";
import { parseMissionPak } from "../../assets/missionPak.js";
import {
  openDisplayOptions, openSoundOptions, openSpeedOptions, openDifficultyOptions, openGameOptions, prepareOptionWindows,
  leaveGameOptions,
} from "../optionsDialogs.js";
import { HeldWindow, TickWindow, cityWindowId, windowHoldsTicks } from "../tickWindows.js";
import { confirmQuit, familyPopup } from "../popups.js";

import { drawGatehouseAnnex } from "../../render/gatehouseAnnex.js";
import { loadSavedMonumentLibraries, loadSceneMonumentLibraries } from "../../sim/monumentLibraries.js";
import { openAdvisors, Advisor, HOTKEY_ADVISORS, advisorAvailable, findAvailableAdvisor } from "../advisors/advisorWindow.js";
import { openTileInfo } from "../buildingInfo/buildingInfoWindow.js";
import { openEmpire, prepareEmpireWindow } from "../empire/empireWindow.js";
import { openMessageList } from "../messages/messageList.js";
import { openMessage, openMessageType } from "../messages/messageDialog.js";
import { loadMessageQueue, processQueue } from "../../sim/cityMessages.js";
import { milestonesFromSave } from "../../sim/migration.js";
import { drawOverlayTopTile, overlayDrawsAllTiles, overlayShowsBuilding, overlayTileImage, OVERLAYS } from "../../render/overlays.js";
import { tileOccludes } from "../../render/occlusion.js";
import { sweepHasPassed, sweepOfState } from "../../sim/mapSweep.js";
import { walkerMatchesOverlay } from "../../render/minimapWalkers.js";
import { openOverlayMenu } from "../city/overlayMenu.js";
import { newGameFromMap } from "../../sim/newGame.js";
import { saveSettings } from "../../core/settings.js";
import { saveProfile } from "../../core/profiles.js";
import { buildCityChrome } from "../city/cityChrome.js";
import { missionStatus } from "../city/missionStatus.js";
import { installCityCheatKeys } from "../city/cheatKeys.js";
import { cheatSession } from "../../sim/cheatSession.js";
import { installTooltips } from "../tooltip/tooltips.js";
import { createCitySource } from "../tooltip/citySource.js";
import { cityHintEntry } from "../city/cityHint.js";
import { openMissionReview } from "./briefingScreen.js";
import { BuildMenuRow, buildMenuRows, countBuildMenuItems, sidebarCategoryCounts, sidebarCategoryEnabled, BuildingType, BuildMenuGroup, MONUMENT_TUTORIAL_MISSION, SIDEBAR_CATEGORY_ORDER } from "../../sim/buildMenu.js";
import { monumentMenuTool } from "../../sim/monumentMenu.js";
import { loadSphinxStageLibraries } from "../../sim/sphinxWork.js";
import { canProduceResource, canProducePotentially, supplyFromState } from "../../sim/resourceSupply.js";
import { monumentGuildRequired } from "../../sim/monumentDemand.js";
import { playWalkerSounds } from "../walkerSound.js";
import { middleTiles } from "../ambientSound.js";
import { CityMusic } from "../cityMusic.js";
import { playTileSound } from "../tileSound.js";
import { playEffectSounds } from "../effectSound.js";
import { finishMapStart, prepareMapStart } from "../../sim/mapStart.js";
import { adoptProgramCells, keepProgramCells, programCellsOf } from "../../sim/programState.js";
import { buildNativeSettlements } from "../../sim/nativeSettlements.js";

/** Tint word of a building marked for demolition (RGB565; the native tint written in decimal). */
const DEMOLITION_TINT = 63587;

/** Loads the parsed game file for the given start parameters. */
async function loadGameFile(gameFolder, { savePath, saveBytes, mapPath, missionIndex }) {
  if (saveBytes) return upgradeSavedGame(parseSaveGame(saveBytes));
  if (savePath) return upgradeSavedGame(parseSaveGame(await gameFolder.readBytes(savePath)));
  if (mapPath) return parseScenarioFile(await gameFolder.readBytes(mapPath));
  const pak = parseMissionPak(await gameFolder.readBytes("mission1.pak"));
  return upgradeSavedGame(parseSaveGame(pak.getScenario(missionIndex)));
}

/** Overlay of each overlay hotkey letter (WindowProcedureKeys.c GeneralKey overlays). */
const HOTKEY_OVERLAYS = Object.freeze({
  F: OVERLAYS.Fire, D: OVERLAYS.Damage, C: OVERLAYS.Crime, T: OVERLAYS.Problems, W: OVERLAYS.Water, H: OVERLAYS.HideCliffs,
  X: OVERLAYS.TaxIncome, Y: OVERLAYS.Malaria, Z: OVERLAYS.Disease,
});
/** Legion records the L key cycles through (native LegionFocusNext, records 1 to 6). */
const LEGION_FOCUS_COUNT = 6;
/** Formation state of a record in use. */
const FORMATION_IN_USE = 1;

/** Build categories that bypass the popup: housing, clear land and roads (CitySidebarBuildClick). */
const DIRECT_CATEGORIES = new Set([1, 2, 3]);
/** Messages of the Help menu rows: the help overview and the about box (MenuHelp, MenuAbout). */
const HELP_MESSAGE = 10;
const ABOUT_MESSAGE = 0;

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


/** CSS pixels per game pixel of the city interface (--city-px); the map multiplies it by its zoom. */
function cityScale() {
  return Number.parseFloat(getComputedStyle(document.documentElement).getPropertyValue("--city-px")) || 1;
}

/**
 * Keeps the map canvas sized in game pixels and lets the player scroll it: dragging with a mouse button or a
 * finger, the arrow keys, and the minimap. Returns a function that redraws the view on the next frame.
 */
/** Pointer height in screen pixels at the last press on the map (PositionWindow places info windows by it). */
let pointerY = 0;

/**
 * Runs a compass part of the city view (native CityRotateCommand): 1 turns right, 2 turns left, 0 faces north (from the
 * right view one right turn; from the bottom view two left turns and an extra rebuild; from the left view one left
 * turn; nothing from the top view). Each turn keeps the view centre (rotateKeepingCentre); then the map is rebuilt, the
 * view cell kept inside the turned map (native CityViewCheckCameraBoundaries), the orientation warning posted and the view
 * redrawn.
 * @param {CityRenderer} map the city map being shown
 * @param {number} part compass part from the click (see compassPart in cityChrome.js)
 * @param {() => void} redraw redraws the city view
 * @param {(bridgeTurn: number) => void} refresh rebuilds the turned map (native CityRotationRebuild) with the bridge turn
 * @param {() => void} warn posts the orientation warning
 * @returns {void}
 */
export function rotateCityView(map, part, redraw, refresh, warn) {
  // Native bridgeTurn: 1 after a right turn, else the left mapping of MapRotateBridgeSprites.
  let bridgeTurn = part;
  if (part === 0) {
    const orientation = map.orientation;
    if (orientation === NATIVE_TOP) return;
    if (orientation === NATIVE_RIGHT) {
      bridgeTurn = 1;
      map.rotateKeepingCentre(false);
    } else {
      bridgeTurn = 0;
      map.rotateKeepingCentre(true);
      if (orientation !== NATIVE_LEFT) {
        map.rotateKeepingCentre(true);
        refresh(bridgeTurn);
      }
    }
  } else if (part === 2) map.rotateKeepingCentre(true);
  else if (part === 1) map.rotateKeepingCentre(false);
  refresh(bridgeTurn);
  map.checkCameraBoundaries();
  warn();
  redraw();
}

/** Native city orientations of the compass command (OrientationTop, OrientationRight, OrientationLeft). */
const NATIVE_TOP = 0;
const NATIVE_RIGHT = 2;
const NATIVE_LEFT = 6;

/**
 * Shows the map view in the canvas and lets the player scroll it by dragging with the mouse or a
 * finger, the arrow keys, and the minimap. A press released without dragging is a tap; `tools` receives
 * `hover(tile)`, `tap(tile)` and `cancel()` for the construction mode. The city state gives the hailstorm drawn over it.
 */
export function startMapView(canvas, map, minimap, signal, tools = {}, scrollSpeed = () => DEFAULT_SCROLL_SPEED, state = null) {
  let pending = false;
  let flashFrames = 0;
  /** Effect of the last drawn frame and the time of its drawing. */
  let hailShown = "none";
  let hailDrawnAt = 0;
  /** Screen pixels per game pixel of the map: the interface scale times the zoom of the view. */
  const mapScale = () => cityScale() * map.zoom;
  const covers = hailCovers(canvas, mapScale, cityScale);
  signal.addEventListener("abort", () => covers.clear());
  /** Window in front for the hailstorm; a shown tooltip is a window of its own (native WindowTooltip). */
  const hailWindow = () => (document.querySelector(".game-tooltip:not([hidden])") ? TickWindow.Tooltip : state?.currentWindowId);
  let withMinimap = false;
  /**
   * Draws the map, and the minimap unless every request of the frame left it out, once on the next animation frame:
   * the requests of one frame (a tick, an animation step, a scroll) share a single draw.
   * @param {{minimap?: boolean}} [options] minimap false for a request that only changes the map pictures
   * @returns {void}
   */
  const redraw = (options) => {
    if (options?.minimap !== false) withMinimap = true;
    // The frames of a lightning flash come first, as the native shows them before the next city frame.
    if (flashFrames > 0) return;
    if (pending) return;
    pending = true;
    requestAnimationFrame(() => {
      pending = false;
      // A dialog flashes on over the frozen city frame, which keeps the steps of the flash before.
      const frozen = hailShown === "flash" && cityFrameFrozen(state.currentWindowId)
        && hailEffectOf(state.hailstormCountdown, hailWindow()) === "flash";
      if (!frozen) {
        holdZoom();
        map.draw();
      }
      drawHail();
      if (withMinimap) minimap.draw();
      withMinimap = false;
    });
  };
  /**
   * Draws the hailstorm over the frame just drawn (native GraphicsRefreshScreen): white specks on a darkened view, or
   * the first step of a lightning flash, whose further steps follow on the next frames. The native flash holds the game
   * until it ends (redraw.flashing), and starts again as long as the countdown stands on a flash.
   * @returns {void}
   */
  const drawHail = () => {
    const effect = hailEffectOf(state?.hailstormCountdown ?? 0, hailWindow());
    // An open popup keeps the grey of its panel and draws only its buttons again; the game options window draws its panel too.
    if (hailShown === "flash" && effect === "flash" && state.currentWindowId === HeldWindow.Popup) covers.redrawButtons();
    else if (hailShown !== "none") covers.clear();
    hailShown = effect;
    if (effect === "none" || !state.rng || canvas.width === 0 || canvas.height === 0) return;
    hailDrawnAt = performance.now();
    const drawn = paintHailEffect(canvas, effect, state.rng);
    if (effect !== "flash") {
      covers.hail(drawn, isHailSpeck);
      return;
    }
    covers.flash(drawn);
    flashFrames = HAIL_FLASH_FRAMES - 1;
    const step = () => {
      if (signal.aborted) return;
      covers.flash(paintHailEffect(canvas, "flash", state.rng));
      flashFrames -= 1;
      if (flashFrames > 0) requestAnimationFrame(step);
      else requestAnimationFrame(() => redraw());
    };
    requestAnimationFrame(step);
  };
  /** Whether a lightning flash is under way, which holds the game. */
  redraw.flashing = () => flashFrames > 0;
  /**
   * Asks for the next frame of the hailstorm: a flash follows at once, hail falls every 50 ms, and a window that shows
   * another effect than the last frame draws the city again.
   * @param {number} now time of the frame
   * @returns {void}
   */
  redraw.hailFrame = (now) => {
    const wanted = hailEffectOf(state?.hailstormCountdown ?? 0, hailWindow());
    if (wanted === "flash" || wanted !== hailShown || (wanted === "hail" && now - hailDrawnAt >= HAIL_FRAME_MS)) redraw({ minimap: false });
  };
  /** Sizes the backing store to the canvas in game pixels. */
  const resize = () => {
    const scale = mapScale();
    const width = Math.max(1, Math.round(canvas.clientWidth / scale));
    const height = Math.max(1, Math.round(canvas.clientHeight / scale));
    // Setting a size empties the canvas, whose pixels the next frame may still show.
    const resized = canvas.width !== width || canvas.height !== height;
    if (canvas.width !== width) canvas.width = width;
    if (canvas.height !== height) canvas.height = height;
    return resized;
  };
  /** Fits the backing store and draws an emptied canvas at once. */
  const fit = () => {
    // A zoom chosen for another canvas size may no longer be allowed.
    map.zoom = limitMapZoom(map.zoom, zoomLimits());
    // The observer runs after this frame's animation callbacks, so an emptied canvas is drawn here, before the paint.
    if (resize() && flashFrames === 0) {
      map.draw();
      drawHail();
    }
    redraw();
  };
  /**
   * Smallest and largest zoom of the view: zooming out stops where the view would pass the edge of the map.
   * @returns {{min: number, max: number}} limits
   */
  const zoomLimits = () => mapZoomLimits({ width: canvas.clientWidth / cityScale(), height: canvas.clientHeight / cityScale() }, map.largestView);
  /**
   * Comes closer when the view no longer fits the map: a turned view and the editor's edge limits have other bounds.
   * @returns {void}
   */
  const holdZoom = () => {
    const largest = map.zoom < 1 ? map.largestView : null;
    if (!largest || (canvas.width <= largest.width && canvas.height - map.viewTop <= largest.height)) return;
    // The view keeps its centre, not the corner that a turn left.
    map.scrollBy(0, 0);
    map.zoom = limitMapZoom(map.zoom, zoomLimits());
    resize();
  };
  /**
   * Zooms the view by a factor about a point of the page (not in the original: the mouse wheel and a pinch). The map
   * point under it stays under it unless the edge of the map stops the view.
   * @param {number} factor factor of the zoom, above 1 to come closer
   * @param {number} clientX page x of the fixed point
   * @param {number} clientY page y of the fixed point
   * @param {boolean} [snap] whether a zoom close to the plain view becomes the plain view
   * @returns {void}
   */
  const zoomBy = (factor, clientX, clientY, snap = false) => {
    // The steps of a lightning flash work on the pixels of the canvas, which a new size empties.
    if (flashFrames > 0) return;
    const before = map.zoom;
    const zoom = limitMapZoom(before * factor, zoomLimits(), snap);
    if (zoom === before) return;
    const rect = canvas.getBoundingClientRect();
    const { width, height } = canvas;
    map.zoom = zoom;
    resize();
    map.scrollBy(zoomScroll((clientX - rect.left) / rect.width, width, canvas.width),
      zoomScroll((clientY - rect.top) / rect.height, height, canvas.height));
    // The emptied canvas is drawn on the next animation frame, which comes before the next paint.
    redraw();
  };
  canvas.addEventListener("wheel", (event) => {
    event.preventDefault();
    const { factor, notch } = wheelZoom(event);
    zoomBy(factor, event.clientX, event.clientY, notch);
  }, { signal, passive: false });
  const observer = new ResizeObserver(fit);
  observer.observe(canvas);
  signal.addEventListener("abort", () => observer.disconnect());

  /** Map tile under a pointer event, or null. */
  const tileOf = (event) => {
    const rect = canvas.getBoundingClientRect();
    const scale = mapScale();
    return map.tileAt((event.clientX - rect.left) / scale, (event.clientY - rect.top) / scale);
  };
  const gesture = createMapGesture({
    drawing: () => tools.drawing?.() === true,
    dragTool: () => tools.dragTool?.() === true,
    tileAt: (x, y) => tileOf({ clientX: x * cityScale(), clientY: y * cityScale() }),
    view: () => {
      const rect = canvas.getBoundingClientRect();
      const scale = cityScale();
      return { left: rect.left / scale, top: rect.top / scale, right: rect.right / scale, bottom: rect.bottom / scale };
    },
    scale: cityScale,
  });
  /**
   * Converts a pointer event for the gesture tracker: game pixels and the map tile under it.
   * @param {PointerEvent} event the pointer event
   * @returns {{id: number, type: string, button: number, x: number, y: number, time: number, tile: object|null}} tracker event
   */
  const gestureEvent = (event) => {
    const scale = cityScale();
    return { id: event.pointerId, type: event.pointerType, button: event.button, x: event.clientX / scale, y: event.clientY / scale, time: event.timeStamp, tile: tileOf(event) };
  };
  /**
   * Carries out the actions of the gesture tracker on the map and the construction tools.
   * @param {Array<object>} actions actions from the tracker
   * @param {boolean} [vibrates] whether a placement answers with a vibration (a finger, not the mouse)
   * @returns {void}
   */
  const run = (actions, vibrates = false) => {
    for (const a of actions) {
      if (a.kind === "capture") canvas.setPointerCapture(a.id);
      else if (a.kind === "scroll") {
        // The tracker counts in pixels of the plain view; a zoomed view moves fewer or more game pixels.
        map.scrollBy(a.dx / map.zoom, a.dy / map.zoom);
        redraw();
      } else if (a.kind === "zoom") zoomBy(a.factor, a.x * cityScale(), a.y * cityScale());
      else if (a.kind === "hover") tools.hover?.(a.tile);
      else {
        const pattern = placementVibration(tools[a.kind]?.(a.tile));
        if (vibrates && pattern) navigator.vibrate?.([...pattern]);
      }
    }
  };
  let framePending = false;
  /**
   * Runs the frames of the touch inertia and edge scroll while the tracker needs them; an open dialog holds them.
   * @returns {void}
   */
  const animate = () => {
    if (framePending || !gesture.animating()) return;
    framePending = true;
    requestAnimationFrame((now) => {
      framePending = false;
      if (signal.aborted) return;
      if (document.querySelector("dialog[open]")) gesture.stop();
      else run(gesture.frame(now));
      animate();
    });
  };
  canvas.addEventListener("pointerdown", (event) => {
    pointerY = (event.clientY - canvas.getBoundingClientRect().top) / cityScale();
    run(gesture.down(gestureEvent(event)));
    animate();
  }, { signal });
  canvas.addEventListener("pointermove", (event) => {
    run(gesture.move(gestureEvent(event)));
    animate();
  }, { signal });
  canvas.addEventListener("pointerup", (event) => {
    const actions = gesture.up(gestureEvent(event));
    // A finger tapped together with one beside the map is half of a right click: it places nothing by itself.
    const tapsAlone = event.pointerType !== "touch" || !fingerOfWiderTap(event.timeStamp);
    run(tapsAlone ? actions : actions.filter((a) => a.kind !== "tap"), event.pointerType === "touch");
    // The end of a pinch close to the plain view settles on it.
    if (event.pointerType === "touch" && !gesture.panning()) zoomBy(1, event.clientX, event.clientY, true);
    animate();
  }, { signal });
  canvas.addEventListener("pointercancel", (event) => run(gesture.cancel(gestureEvent(event))), { signal });
  // Right-click leaves the construction mode (the original's right button).
  canvas.addEventListener("contextmenu", (event) => {
    event.preventDefault();
    // A long press of a finger comes here too: only one that rests on its press point counts.
    if (!gesture.longPress()) return;
    tools.rightClick?.(tileOf(event));
  }, { signal });
  /** Arrow keys pressed since the scroll last looked (native keyScroll cells). */
  const pressedKeys = new Set();
  addEventListener("keydown", (event) => {
    if (document.querySelector("dialog[open]")) return;
    if (!SCROLL_KEYS.has(event.key)) return;
    event.preventDefault();
    pressedKeys.add(event.key);
  }, { signal });
  startEdgeScroll(map, redraw, signal, scrollSpeed, pressedKeys);
  return redraw;
}

/** Scroll speed of the settings when none is stored (the default settings value). */
const DEFAULT_SCROLL_SPEED = 70;
/** One scroll step in game pixels: one column across and four rows down (CameraScrollApply with the large vertical step). */
const CAMERA_COLUMN_PIXELS = 60;
const CAMERA_ROW_PIXELS = 4 * 15;
/** Camera moves of the eight scroll directions (WalkerDirection order top, top right, ... top left) in steps. */
const SCROLL_MOVES = Object.freeze([[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1]]);
/** Keys that scroll the city. */
const SCROLL_KEYS = new Set(["ArrowLeft", "ArrowRight", "ArrowUp", "ArrowDown"]);
const NO_KEYS = new Set();
/** Direction that scrolls nothing (WalkerDirectionArrived). */
const NO_SCROLL = 8;

/**
 * Scroll cadence gate (native CityScrollTickGatePoll): the speed index is (100 - scroll speed) / 10, the wait is
 * index * 12 + 2 ms, and an index of 10 (speed 0) never scrolls. An open gate takes the current time.
 * @param {{last: number}} gate time of the last open gate
 * @param {number} speed scroll speed of the settings (0 to 100)
 * @param {number} now current time in ms
 * @returns {boolean} whether this poll may scroll
 */
function scrollGateOpen(gate, speed, now) {
  const index = Math.trunc((100 - speed) / 10);
  let elapsed = now - gate.last;
  if (elapsed < 0) elapsed = 10000;
  if (index < 10 && elapsed >= index * 12 + 2) {
    gate.last = now;
    return true;
  }
  return false;
}

/**
 * Scroll direction of the cursor at the screen edge (native CameraScrollDirection): one pixel from the left or top
 * edge, or the last pixel at the right or bottom, scrolls that way; two edges give the diagonal.
 * @param {number} x cursor x in game pixels
 * @param {number} y cursor y in game pixels
 * @param {number} width screen width in game pixels
 * @param {number} height screen height in game pixels
 * @param {Set<string>} [keys] arrow keys pressed, which count as their edges
 * @returns {number} the direction (0 top, clockwise to 7 top left) or NO_SCROLL
 */
export function edgeScrollDirection(x, y, width, height, keys = NO_KEYS) {
  const west = x < 1 || keys.has("ArrowLeft");
  const east = x >= width - 1 || keys.has("ArrowRight");
  const north = y < 1 || keys.has("ArrowUp");
  const south = y >= height - 1 || keys.has("ArrowDown");
  if (west && north) return 7;
  if (west && south) return 5;
  if (east && north) return 1;
  if (east && south) return 3;
  if (west) return 6;
  if (north) return 0;
  if (south) return 4;
  return east ? 2 : NO_SCROLL;
}

/**
 * Scrolls the city when the mouse rests on a screen edge (native CameraScrollApply after CameraScrollDirection, polled
 * every frame of a city window). A cursor that leaves the browser window stays on the edge it crossed, as the native
 * cursor stays on the screen edge.
 * @param {Object} map the city renderer
 * @param {Function} redraw redraws the view
 * @param {AbortSignal} signal ends the polling
 * @param {Function} scrollSpeed returns the scroll speed of the settings
 * @param {Set<string>} keys arrow keys pressed since the last open gate, emptied by it
 * @returns {void}
 */
function startEdgeScroll(map, redraw, signal, scrollSpeed, keys) {
  const cursor = { x: -1, y: -1, active: false };
  const gate = { last: performance.now() };
  addEventListener("pointermove", (event) => {
    if (event.pointerType !== "mouse") return;
    cursor.x = event.clientX;
    cursor.y = event.clientY;
    cursor.active = true;
  }, { signal });
  document.addEventListener("mouseout", (event) => {
    if (event.relatedTarget !== null || !cursor.active) return;
    // Out of the window: keep the cursor on the nearest edge.
    const w = innerWidth;
    const h = innerHeight;
    const x = Math.min(Math.max(event.clientX, 0), w - 1);
    const y = Math.min(Math.max(event.clientY, 0), h - 1);
    const edges = [x, w - 1 - x, y, h - 1 - y];
    const nearest = edges.indexOf(Math.min(...edges));
    cursor.x = nearest === 0 ? 0 : nearest === 1 ? w - 1 : x;
    cursor.y = nearest === 2 ? 0 : nearest === 3 ? h - 1 : y;
  }, { signal });
  addEventListener("blur", () => { cursor.active = false; }, { signal });
  const poll = (now) => {
    if (signal.aborted) return;
    requestAnimationFrame(poll);
    if (document.querySelector("dialog[open]")) return;
    if (!scrollGateOpen(gate, scrollSpeed() ?? DEFAULT_SCROLL_SPEED, now)) return;
    const scale = cityScale();
    const width = innerWidth / scale;
    const height = innerHeight / scale;
    // Without a mouse on the page only the keys scroll.
    const direction = cursor.active ? edgeScrollDirection(cursor.x / scale, cursor.y / scale, width, height, keys)
      : edgeScrollDirection(width / 2, height / 2, width, height, keys);
    keys.clear();
    // While the view scrolls the city stands still and its ambience fades (native cityScrollRequested).
    map.scrolling = direction !== NO_SCROLL;
    if (!map.scrolling) return;
    const [dx, dy] = SCROLL_MOVES[direction];
    // A zoomed view moves as fast on the screen as the plain one.
    map.scrollBy((dx * CAMERA_COLUMN_PIXELS) / map.zoom, (dy * CAMERA_ROW_PIXELS) / map.zoom);
    redraw();
  };
  requestAnimationFrame(poll);
}

export const cityScreen = {
  name: "city",
  className: "city-screen",
  /** The city is shown only when every picture it draws is decoded (the native loading step holds them all). */
  revealWhenMounted: true,

  /** Loads the game file and shows the map with the city interface. */
  async mount(root, context, params = {}) {
    this.context = context;
    const { gameFolder } = context;
    // A city that leaves the screen while it still loads (a second load over it) must not start: its frame loop would
    // tick on after the maps are released. Every wait below ends the mount when the screen was left meanwhile.
    const controller = new AbortController();
    this.controller = controller;
    const left = () => controller.signal.aborted;
    let parsed = await loadGameFile(gameFolder, params);
    if (left()) return;
    // Every load of a saved game or a mission ends by storing the player's name as the name of the game (LoadFile).
    const loadedNames = params.mapPath ? null : parsed.sections?.playerNames?.data;
    if (loadedNames) storePlayerName(loadedNames, context.settings?.playerName ?? "");
    // A custom map starts the native new game (ScenarioNewGameSetup), which fills every chunk the map does not hold.
    if (params.mapPath) {
      // The start keeps the mission cells of the settings, and its last step hands them the savings of the mission they
      // name (ScenarioStartMission, MissionRecordsApply); the cells no new game clears hold what the game before left.
      const settings = context.settings ?? {};
      parsed = newGameFromMap(parsed, {
        difficulty: settings.difficulty ?? 2, playerName: settings.playerName ?? "",
        mapFileName: params.mapPath.split(/[\\/]/).pop(),
        missionId: settings.missionId ?? 0, campaign: settings.campaign ?? 0,
        campaignLink: settings.campaignLink ?? 0, previousCampaignLink: settings.previousCampaignLink ?? 0,
        personalSavings: carriedSavings(context, settings.missionId ?? 0),
        carried: programCellsOf(context).chunks,
      });
    }
    // A mission or map start (not a loaded save) ends with the open-play normalization of ScenarioStartMission.
    // Missions start from the briefing or from the single mission list; both run ScenarioStartMission.
    const missionStart = params.missionIndex !== undefined;
    if (params.mapPath || missionStart) normalizeOpenPlay(parsed.sections);
    if (missionStart) {
      storeMissionPosition(parsed.sections, missionRunOf({ params, sections: parsed.sections, campaign: context.campaign }), context.settings?.difficulty ?? 2);
    }
    const info = scenarioInfo(parsed);
    context.game = { parsed, info, params };
    // The difficulty chunk of a game is the settings cell itself: a loaded game brings its difficulty, and the load reads the
    // models of that difficulty (SavedGameInitialize: BuildingModelLoad, FigureModelLoad and TaxSentimentModelLoad).
    const loadedDifficulty = sectionDword(parsed, "difficulty");
    if (context.settings && loadedDifficulty !== undefined && loadedDifficulty !== context.settings.difficulty) {
      context.settings.difficulty = loadedDifficulty;
      await reloadDifficultyModels(context);
      if (left()) return;
    }
    const state = createCityState(parsed);
    // The original clears its grids before it reads a saved game, a mission or a map, and with them the frame state of the
    // match tables of the surface pictures (MapGridsClearAll).
    resetMatchTables();
    // The count of the building list belongs to the running program, not to the city: a loaded city finds the count the
    // last city of this run left, and none in a run that has had no city (buildingList.js).
    state.buildingListCells = (context.buildingListCells ??= { count: 0 });
    // The allow-all debug switch outlives the city (native cheatAllowAll), which reads it live.
    Object.defineProperty(state, "cheatAllowAll", { get: () => cheatSession.allowAll, configurable: true });
    if (parsed.crtRandom) state.crtRandom = parsed.crtRandom;
    state.cityMessages = loadMessageQueue(parsed, { subtypeOf: (message) => context.messages.get(message)?.subtype ?? 0 });
    state.populationMilestones = milestonesFromSave(parsed);
    state.cityMessages.onDialog = (entry) => openMessage(context, state, entry.index, entry.popup);
    // Messages posted while another window is open wait in the queue.
    state.cityMessages.cityWindowOpen = () => !document.querySelector("dialog[open], .city-build-popup, .city-overlay-menu");
    // A message filed while a legion or ship command window is open returns to the city window (CityMessagePost).
    state.cityMessages.leaveCommandWindow = () => {
      construction.legion = null;
      construction.ship = null;
    };
    this.overlay = OVERLAYS.None;
    // A right click on the legion window starts the map targeting (native WindowLegionCommand, WindowFortLegionCommand).
    context.legionCommand = (formationId, mode = LegionCommandMode.target) => {
      construction.legion = { formationId, mode };
    };
    // An order of a ship panel or key shows the command window of the ship, or the city for a command without a window.
    context.shipCommand = (command) => {
      construction.ship = command.window === null ? null : command;
    };
    // The advisor button of a message: an advisor the scenario lacks posts the warning (native AdvisorsShowChecked).
    // Tells whether the advisor opens, which leaves the message dialog without its close routine.
    context.openAdvisor = (advisor) => {
      run("advisor", advisor);
      return Boolean(context.settings?.isCustomScenario) || advisorAvailable(state.menuFlags, advisor);
    };
    // The sound of an animal selected in the walker window plays at once, not after the next tick.
    context.playWalkerSounds = () => playWalkerSounds(state, this.map, context.effects, context.settings);
    /** True from the click that opens an info window until that window is closed. */
    let infoShown = false;
    /** Opens the info window of the building on `tile`, if there is one. */
    const showBuildingInfo = (tile) => {
      // The native window is current from the click on; here its pictures may still load, and no second one may open meanwhile.
      if (infoShown) return;
      infoShown = true;
      const placement = { mouseY: pointerY, orientation: this.map.viewTurn, renderer: this.map };
      void openTileInfo(context, { state, info, parsed }, tile, placement).finally(() => { infoShown = false; });
    };
    // Scenario, model and building tables that the daily, monthly and yearly city steps read.
    attachHostConfig(state, {
      parsed, info, models: context.models,
      groupBase: (group) => groupRuntimeId(context, group),
      reasonTable: context.reasonTable, tradeRecommendations: context.tradeRecommendations,
      scenarioText: (group, entry) => context.texts.getUntrimmed(group, entry),
    });
    // The read samples the trade routes again and binds their ends with the picture ids of the file; the load then gives the
    // empire objects their pictures (empireLoad.js).
    await refreshLoadedEmpire(context, state.empire, state.city.initialRank ?? 0);
    if (left()) return;
    // The generator, the repair queues and the carried records belong to the running program (programState.js).
    adoptProgramCells(context, state, { parsed, newMap: Boolean(params.mapPath) });
    // The record upgrades of an older file (SavedGameStateRead), then the repairs that end every native load
    // (SavedGameInitialize). A new game on a map gets the steps of the map loader instead (mapStart.js, below).
    if (!params.mapPath) {
      upgradeLoadedRecords(state, parsed.version, context.settings);
      repairLoadedState(state, parsed.version);
    }
    // The host clock that seeds the C runtime random of the herd reactions (native sampled timeGetTime).
    state.hostClock = { milliseconds: () => Math.trunc(performance.now()) >>> 0 };
    context.state = state;
    // Campaign starts take the difficulty values and the carried savings (ScenarioStartMission); the run says how the player came.
    context.missionRun = missionRunOf({ params, sections: parsed.sections, campaign: context.campaign });
    if (context.settings) {
      // A loaded game and a mission start set the settings cells the simulation reads (the save chunks share those cells);
      // a new game on a map keeps the mission cells (ScenarioStartMission puts them back after its setup).
      context.settings.missionId = state.missionId ?? context.missionRun.missionId;
      if (!params.mapPath) {
        context.settings.campaign = context.missionRun.period;
        context.settings.campaignLink = new Int8Array(parsed.sections.campaignLink?.data ?? [0])[0] ?? 0;
        context.settings.previousCampaignLink = parsed.sections.previousCampaignLink?.data?.[0] ?? 0;
      }
      context.settings.isCustomScenario = context.missionRun.isCustom ? 1 : 0;
    }
    // A new mission of a campaign is saved after its first tick (CampaignStart, CampaignContinue).
    if (params.campaignLink !== undefined) state.city.cityStateWord = SaveWord.newMission;
    if (missionStart) {
      startCampaignMission(state, {
        difficulty: context.settings?.difficulty ?? 2, personalSavingsLastMission: carriedSavings(context, params.missionIndex),
      });
    }
    /** Every game that is running can be saved: a loaded save, a mission start and a scenario start. */
    const saved = true;
    /** Top-left cell of the view that the camera chunks store (settleCamera's whole column and even row). */
    const cameraCell = () => this.map.savedViewCell;
    /** Writes the live game into a saved-game file of the game folder (month-end autosave). */
    const save = async (path) => {
      // The picture of the state is taken at once; a native write then samples the routes again and binds their ends.
      const bytes = serializeLiveSaveGameInBackground({ parsed, state, grids: this.map, cameraCell });
      await rebuildRoutesAfterSave(context, state.empire);
      return gameFolder.writeBytes(path, await bytes);
    };
    // Month-end autosave of the day tick (native "last.sav" of the game folder).
    // The host settings the simulation reads live (native settings cells): the autosave, the warnings, the message filter and
    // the cells of the gods mood step.
    state.hostSettings = {
      get monthlyAutosave() { return context.settings?.monthlyAutosave; },
      get warnings() { return context.settings?.warnings; },
      get messageFilter() { return context.settings?.messageFilter; },
      get missionId() { return context.settings?.missionId; },
      get campaign() { return context.settings?.campaign; },
      get isCustomScenario() { return context.settings?.isCustomScenario; },
      get difficulty() { return context.settings?.difficulty; },
      get godsEnabled() { return context.settings?.godsEnabled; },
      get playerName() { return context.settings?.playerName; },
    };
    state.autosave = (file) => void save(file).catch((error) => console.error("Autosave failed", error));

    /** Runs a menu row or sidebar button of the original city window. */
    const buildMenu = {
      get cheatAllowAll() { return cheatSession.allowAll; },
      missionId: new Int8Array(parsed.sections.missionId?.data ?? [0])[0] ?? 0,
      finalMissionId: MONUMENT_TUTORIAL_MISSION,
      isCustomScenario: (parsed.sections.isCustomScenario?.data?.[0] ?? 0) !== 0,
      allowedBuildings: info.allowedBuildingSlots ?? [],
      // The live flags: a tutorial rule set in play unlocks its buildings at once (TutorialSetFlag, BuildMenuUpdate).
      get tutorialFlags() { return state.tutorialFlags ?? []; },
      godStatus: info.godStatus,
      complexesAllowed: info.complexesAllowed,
      buildings: state.buildings,
      // The live player record and the scenario goals (native menu.goalTextIds is the goal definition table).
      get player() { return state.city; },
      get goalTextIds() { return state.goalDefinitionIds; },
      get goalDefinitionIds() { return state.goalDefinitionIds; },
      models: buildingCosts(context),
      // The rows follow what the empire can produce or import now (EmpireCanProduceResource and the import gates).
      empire: {
        canProduce: (resource) => canProduceResource(supplyFromState(state), resource),
        canProducePotentially: (resource) => canProducePotentially(supplyFromState(state), resource),
        canImport: (resource) => supplyFromState(state).canImport(resource),
      },
      // The guild rows follow the unfinished monuments (MonumentGuildIsRequired).
      monuments: { guildRequired: (buildingType) => monumentGuildRequired(state, buildingType) },
    };
    /**
     * Commits a clear land rectangle (native ConstructionCommit with ConstructionRequestDemolition): without a question
     * the land is cleared and charged; with one the count of the last preview is charged now, the question is asked over
     * the painted preview, and the answer clears the land free of charge (native DemolitionConfirm*), demolishing the
     * asked kind only on yes.
     * @param {{x: number, y: number}} from pressed cell
     * @param {{x: number, y: number}} to cell under the pointer
     * @param {number} previewCount placed count of the last preview of the drag
     * @returns {boolean} true when the commit reached its finish label
     */
    const commitClearLand = (from, to, previewCount) => {
      const started = commitClearLandDrag(this.map, state, context, from, to, buildMenu.models, previewCount);
      if (!started) return false;
      if (started.question === 0) return true;
      // The native preview stays on the map under the question; the ticks wait, so nothing reads the marked records.
      const asked = openPreview(state.undoTimer?.saved ?? null);
      paintPreview(asked, state, this.map, BuildingType.ClearLand, from, to, { models: buildMenu.models, context });
      construction.asking = true;
      familyPopup(context, started.question, { ask: true }).finally(() => {
        restorePreview(asked, this.map);
        construction.asking = false;
      }).then((yes) => {
        answerDemolition(this.map, state, context, from, to, started.question, yes);
        this.chrome.update();
        this.redraw();
      });
      return true;
    };
    /** Opens the build popup of a category; a row with a submenu opens that one, others pick the building. */
    const openBuildMenu = (category) => {
      void this.chrome.setCategory(category);
      const rows = buildMenuRows(buildMenu, category);
      // Housing, clear land and roads start their first item without a popup (CitySidebarBuildClick); the other
      // categories open the popup even with a single row.
      if (DIRECT_CATEGORIES.has(category) && rows.length > 0 && (rows[0].submenu === null || rows[0].submenu === undefined)) return void construction.start(rows[0].type);
      this.chrome.openBuildPopup(rows, (row) => {
        if (row.submenu !== null && row.submenu !== undefined) openBuildMenu(row.submenu);
        else if (category === BuildMenuGroup.MenuMonuments) {
          // A monument slot starts the tool of its scenario definition (CityIngameDispatch, case MenuMonuments); the
          // sphinx loads its first stage pictures for the preview.
          const choice = monumentMenuTool(state.goalDefinitionIds?.[row.type - 1] ?? 0);
          if (choice === null) return;
          if (choice.sphinx) loadSphinxStageLibraries(context, 1);
          // A pyramid or mastaba puts the size of its definition in the size selector.
          if (choice.pyramidSize !== undefined) state.pyramidSize = choice.pyramidSize;
          construction.start(choice.tool);
        } else construction.start(row.type);
      }, countBuildMenuItems(buildMenu, category));
    };

    /**
     * Construction mode: the chosen building follows the pointer as a green or red preview; a tap places
     * it and right-click or Escape cancels.
     */
    const construction = {
      type: null,
      /** Active legion command ({formationId, mode}) while the map targeting of a company runs, else null. */
      legion: null,
      /** Open ship command window ({window, id, active}: native WindowTransportCommand or WindowWarshipCommand), else null. */
      ship: null,
      /** Cursor selector shown last (the transport input compares it with the embark and land cursors). */
      cursor: CursorSelector.normal,
      ghost: null,
      dragFrom: null,
      dragTo: null,
      preview: null,
      /** Preview painted into the map by the drag under way (constructionPreview.js), else null. */
      painted: null,
      /** Whether a clear land question is open over its painted preview; the city does not tick meanwhile. */
      asking: false,
      /** Ends the drag under way without a commit: the map gets its own tiles back. */
      dropDrag: () => {
        restorePreview(construction.painted, this.map);
        construction.painted = null;
        construction.dragFrom = null;
        construction.preview = null;
      },
      /** Starts placing buildings of `type`. */
      start: (type) => {
        construction.dropDrag();
        construction.type = type;
        // The simulation reads the selected tool (native buildingTool) for the clear land undo.
        state.buildingTool = type;
        // Native CityIngameDispatch: a picked tool starts with its own rotation.
        state.buildRotation = toolStartRotation(type, state.cityOrientation ?? 0);
        construction.ghost = null;
        // Native CityBuildMenuSetType: a picked tool frees the footprint the M key froze.
        construction.locked = false;
      },
      /** Whether the M key froze the footprint (native selectionLocked): the tool stays on its last tile. */
      locked: false,
      /**
       * Tile the construction works on (native anchorTile of CityViewMouseSelect): the one under the pointer, or the last
       * one while the footprint is frozen.
       * @param {{x: number, y: number}|null} tile tile under the pointer
       * @returns {{x: number, y: number}|null} the tile to use
       */
      anchorOf: (tile) => {
        if (!construction.locked || construction.type === null) return tile;
        return (construction.dragFrom ? construction.dragTo : construction.pointerTile) ?? tile;
      },
      /** Leaves the construction mode. */
      cancel: () => {
        // Native ConstructionCancelLive: a ferry link under way is dropped with the tool.
        if (state.ferryLink) cancelFerryLink(state);
        construction.dropDrag();
        construction.legion = null;
        construction.ship = null;
        construction.type = null;
        state.buildingTool = 0;
        construction.ghost = null;
        this.redraw?.();
      },
      /** Right click: leaves a tool or a command window; a free city view shows the info of `tile` (ConstructionCancelLive). */
      rightClick: (tile) => {
        const busy = construction.type !== null || construction.legion || construction.ship
          || document.querySelector(".city-build-popup, .city-overlay-menu") || this.chrome.menuOpen();
        if (construction.legion || construction.ship) clearCityWarnings(state);
        construction.cancel();
        if (!busy && tile) void showBuildingInfo(tile);
      },
      /** Moves the preview to `tile`. */
      hover: (pointed) => {
        const tile = construction.anchorOf(pointed);
        construction.pointerTile = tile ?? null;
        if (construction.type === null || !tile) return;
        const grids = this.map;
        const spec = pyramidSpecOf(state);
        // The pointer holds the corner of the footprint that faces the view; the site rules start at its top-left tile.
        const site = footprintCornerOf(construction.type, tile, this.map.viewTurn);
        if (isGatehouseStripType(construction.type)) {
          // Native GhostDrawGatehouse: the part pictures when the strip fits, else the red and green tile masks.
          const gate = gatehousePreview(grids, state, context, tile.x, tile.y, state.buildRotation ?? 0, this.map.viewTurn, info.godStatus ?? []);
          construction.ghost = {
            tiles: [], valid: gate.fits, cells: gate.fits && gate.parts.length > 0 ? undefined : gate.cells, parts: gate.parts, anchor: tile,
          };
          this.redraw();
          return;
        }
        if (isFortType(construction.type)) {
          // Native PairedBuildingGhostDraw: the fort, its flag and the parade ground, or the masks of both parts.
          construction.ghost = {
            tiles: [], valid: canPlace(grids, construction.type, site.x, site.y, state, buildMenu.models).ok,
            anchor: tile, fort: construction.type,
          };
          this.redraw();
          return;
        }
        if (construction.type === BuildingType.FerryLanding) {
          // Native ConstructionPreview FerryLanding case: the link step on a waiting landing under the cursor.
          const accepted = ferryLandingPreview(state, tile.x, tile.y, ferryCrossingLength(),
            grids.orientation ?? this.map.viewTurn * 2);
          if (accepted !== null) state.ferryLinkAccepted = accepted;
          // Native FerryGhostDraw: the crossing cone, the free landings and the route test of the cursor.
          construction.ghost = {
            tiles: [], valid: canPlace(grids, construction.type, site.x, site.y, state, buildMenu.models).ok,
            anchor: site, ferry: new Map(),
          };
          this.redraw();
          return;
        }
        if (isBridgeGhostType(construction.type)) {
          // Native CityBuildingGhost Bridge: the span pieces in the valid tint, or the end masks of a refused span.
          construction.ghost = { tiles: [], valid: true, anchor: tile, bridge: construction.type };
          this.redraw();
          return;
        }
        if (construction.type === BuildingType.Pyramid && spec) {
          // Native PyramidPreviewUpdate: a ring search moves the anchor to the first site that fits; then
          // PyramidDrawPreviewLive draws the sample masks of every part, the complex temple segment and the strip.
          const anchor = pyramidMouseAnchor(grids, tile.x, tile.y, spec);
          construction.ghost = {
            tiles: [], valid: canPlace(grids, construction.type, anchor.x, anchor.y, state, buildMenu.models).ok,
            anchor, pyramid: spec,
          };
          this.redraw();
          return;
        }
        if (isMonumentPartsGhostType(construction.type)) {
          // Native MonumentPreviewPartsLive: a mask per part tile, green where the part's tile test accepts it.
          construction.ghost = {
            tiles: [], valid: canPlace(grids, construction.type, tile.x, tile.y, state, buildMenu.models).ok,
            anchor: tile, monumentParts: construction.type,
          };
          this.redraw();
          return;
        }
        if (construction.type === BuildingType.SunTemple || construction.type === BuildingType.Mausoleum) {
          // Native GhostDrawSunTemple and MausoleumPreviewDrawLive: the tile masks of every part, green when the site fits.
          construction.ghost = {
            tiles: [], valid: canPlace(grids, construction.type, site.x, site.y, state, buildMenu.models).ok,
            anchor: tile, sunTemple: construction.type,
          };
          this.redraw();
          return;
        }
        if (isWaterGhostType(construction.type)) {
          // Native WaterLiftGhostDraw and WaterBuildingGhost3Draw: the picture turned to the shore, or red masks.
          construction.ghost = {
            tiles: [], valid: canPlace(grids, construction.type, site.x, site.y, state, buildMenu.models).ok,
            anchor: site, water: construction.type,
          };
          this.redraw();
          return;
        }
        if (isStatueType(construction.type)) {
          // Native RotatingBuildingGhostDraw: the statue picture of the build rotation, or the tile masks.
          construction.ghost = {
            tiles: [], valid: canPlace(grids, construction.type, site.x, site.y, state, buildMenu.models).ok,
            anchor: tile, statue: construction.type,
          };
          this.redraw();
          return;
        }
        if (isVenueType(construction.type)) {
          // Native VenueGhostDraw: the venue's parts in their slots and its plaza pictures, or a red mask per tile.
          construction.ghost = {
            tiles: [], valid: canPlace(grids, construction.type, site.x, site.y, state, buildMenu.models).ok,
            anchor: tile, venue: construction.type,
          };
          this.redraw();
          return;
        }
        if (isTempleUpgradeType(construction.type)) {
          // Native TempleUpgradeDrawPreviewLive: the upgrade picture on its complex part, or the red masks.
          construction.ghost = { tiles: [], valid: true, anchor: tile, templeUpgrade: construction.type };
          this.redraw();
          return;
        }
        if (isTempleComplexType(construction.type)) {
          // Native TempleComplexPreviewLive: the rotation is kept to the two the view allows until a complex stands.
          if (!state.city?.templeComplexPlaced) {
            state.buildRotation = templeComplexRotation(state.cityOrientation ?? 0, state.buildRotation ?? 0, false);
          }
          // A free site shows the pictures (templeComplexGhost.js) after the god's library is loaded; else the masks.
          const temple = templeComplexPreview(state, grids, tile.x, tile.y);
          if (temple.fits) loadTempleComplexLibrary(context, construction.type);
          construction.ghost = {
            tiles: [], valid: temple.fits, cells: temple.fits ? undefined : temple.cells, anchor: tile, temple: temple.fits,
          };
          this.redraw();
          return;
        }
        // Native CityBuildingGhost: the sphinx has its own preview, every other tool the building, road or ditch one.
        this.map.imageBases ??= canalImageBases(context);
        const sphinx = construction.type === BuildingType.Sphinx;
        construction.ghost = {
          tiles: [], valid: canPlace(grids, construction.type, site.x, site.y, state, buildMenu.models).ok,
          anchor: sphinx ? tile : site, sphinx, building: sphinx || construction.type === BuildingType.Pyramid ? 0 : construction.type,
        };
        this.redraw();
      },
      /** Places the building on `tile`; returns whether the site was accepted, undefined when nothing was tried. */
      tap: (pointed) => {
        const tile = construction.legion || construction.ship ? pointed : construction.anchorOf(pointed);
        // The legion command window (native WindowLegionCommand): a map click gives the active company its target and
        // returns to the city, as a click off the map does.
        if (construction.legion) {
          const { mode, formationId } = construction.legion;
          if (tile ? legionMapInput(state, mode, formationId, tile) : !commandsLocked(state)) construction.legion = null;
          return void this.redraw?.();
        }
        // The ship command windows (native WindowTransportCommand, WindowWarshipCommand): a map click gives the ship its target.
        if (construction.ship) {
          const done = construction.ship.window === UnitWindow.transport
            ? transportTargetInput(state, construction.ship, tile, construction.cursor)
            : warshipTargetInput(state, construction.ship, tile);
          if (done) construction.ship = null;
          return void this.redraw?.();
        }
        if (!tile) return;
        if (construction.type === null) {
          // A press on a legion or a ship opens its command window before anything else (native CitySelectLegion,
          // CitySelectTransportLive, CitySelectWarshipLive).
          const unit = selectUnitAtTile(state, tile);
          if (unit?.window === UnitWindow.legion) construction.legion = { formationId: unit.id, mode: LegionCommandMode.target };
          else if (unit) construction.ship = { window: unit.window, id: unit.id, active: true };
          if (unit) return void this.redraw?.();
          return void showBuildingInfo(tile);
        }
        if (construction.type === BuildingType.Road || construction.type === BuildingType.ClearLand) {
          // Native ConstructionBegin and ConstructionFinish: a press and release on one tile commits that tile.
          construction.dragStart(tile);
          const done = construction.dragEnd(tile);
          construction.hover(tile);
          return done ?? false;
        }
        construction.hover(tile);
        // Native ConstructionBegin: the undo backup runs at the press, then the distance fill of the route tools.
        if (!constructionBegin(state, construction.type)) return false;
        beginRouteFill(this.map, state, construction.type, tile.x, tile.y);
        /** Whether the tool was accepted, for the vibration of a touch placement. */
        let accepted = true;
        /** The tile that alerts the herds, as in dragEnd. */
        let alertTile = mapTileOfGrid(tile.x, tile.y, state.gridStart ?? 0);
        const models = buildMenu.models;
        beginConstructionCommit(state);
        if (isWallType(construction.type)) {
          // A wall tap lays a one-tile strip (native ConstructionCommit with the first and last tile equal).
          accepted = placeWallStrip(this.map, state, construction.type, tile.x, tile.y, tile.x, tile.y, models).finished;
        } else {
          alertTile = construction.placeAt(tile, tile);
          accepted = alertTile !== null;
        }
        construction.finishCommit(accepted ? alertTile : null);
        construction.hover(tile);
        this.redraw();
        return accepted;
      },
      /**
       * Commits a tool that lays housing, a bridge or a ditch, paints a rectangle or places one building at the released tile.
       * @param {{x: number, y: number}} from pressed cell
       * @param {{x: number, y: number}} to cell under the pointer
       * @returns {{x: number, y: number} | null} the map tile that alerts the herds, null when nothing was committed
       */
      placeAt: (from, to) => {
        const type = construction.type;
        const models = buildMenu.models;
        const gridStart = state.gridStart ?? 0;
        if (type === BuildingType.IrrigationDitch) {
          this.map.imageBases ??= canalImageBases(context);
          return commitCanal(this.map, state, context, from, to, models) ? mapTileOfGrid(to.x, to.y, gridStart) : null;
        }
        if (isPaintType(type)) {
          return commitSurfacePaint(this.map, state, context, type, from, to, models) ? mapTileOfGrid(to.x, to.y, gridStart) : null;
        }
        if (type === BuildingType.HouseCrudeHut) {
          // Native ConstructionFinish passes the pressed cell (the drag's endX and endY, which ConstructionBegin sets and
          // the drag keeps) first and the cell under the pointer (startX and startY) second.
          return commitHousing(this.map, state, context, from.x, from.y, to.x, to.y, models).finished ? mapTileOfGrid(to.x, to.y, gridStart) : null;
        }
        if (type === BuildingType.SmallBridge || type === BuildingType.LargeBridge) {
          return placeWaterBridge(this.map, state, type, to.x, to.y, models).placed ? mapTileOfGrid(to.x, to.y, gridStart) : null;
        }
        const image = buildingImage(context, type, { orientation: this.map.orientation, random: Math.trunc(Math.random() * 256) });
        const spec = type === BuildingType.Pyramid ? pyramidSpecOf(state) : null;
        const selected = pyramidMouseAnchor(this.map, to.x, to.y, spec);
        const at = footprintCornerOf(type, selected, this.map.viewTurn);
        const placed = placeBuilding(this.map, state, type, at.x, at.y, { ...models, [type]: { ...models[type], image } }, from, selected);
        // Native ConstructionCommit: an accepted site frees the footprint.
        if (placed?.ok) construction.locked = false;
        const building = placed?.ok ? state.buildings[placed.id] : null;
        return building ? { x: building.x, y: building.y } : null;
      },
      /** Whether a press-and-drag builds: a building type is chosen. */
      drawing: () => construction.type !== null,
      /** Whether a finger draws the tool from its press tile; every other tool is a ghost moved by the finger. */
      dragTool: () => isDragType(construction.type) || construction.type === BuildMenuRow.WaterLiftTool,
      /** Starts a drag at `tile`, the tile where the button or finger went down. */
      dragStart: (pointed) => {
        const tile = construction.anchorOf(pointed);
        if (construction.type !== null && !constructionBegin(state, construction.type)) return;
        if (construction.type !== null && tile) beginRouteFill(this.map, state, construction.type, tile.x, tile.y);
        construction.dragFrom = tile ?? null;
        construction.dragTo = tile ?? null;
        // A ferry landing with no link under way makes no backup (constructionBegin), so its preview only sets marks.
        const backed = construction.type !== BuildingType.FerryLanding || (state.ferryLink?.ferryState ?? 0) !== 0;
        construction.painted = openPreview(backed ? state.undoTimer?.saved ?? null : null);
        construction.paintedAt = "";
      },
      /** Tile of the last painted preview, to paint once per tile. */
      paintedAt: "",
      /**
       * Turns the view during a drag: the turned map is rebuilt from its own tiles, then the drag goes on from a new backup.
       * @param {() => void} turn turns the view and rebuilds the map
       * @returns {void}
       */
      turnDuringDrag: (turn) => {
        if (!construction.dragFrom) return turn();
        restorePreview(construction.painted, this.map);
        turn();
        if (constructionBegin(state, construction.type) && construction.painted?.saved) construction.painted = openPreview(state.undoTimer.saved);
        construction.paintedAt = "";
        construction.dragMove(construction.dragTo);
        return undefined;
      },
      /** Shows the preview of the drag from its start to `tile`: the cells, their validity and the cost. */
      dragMove: (pointed) => {
        const tile = construction.anchorOf(pointed);
        if (construction.type === null || !construction.dragFrom || !tile) return;
        construction.dragTo = tile;
        const from = construction.dragFrom;
        this.map.imageBases ??= canalImageBases(context);
        const at = `${tile.x},${tile.y}`;
        if (construction.paintedAt === at) return;
        construction.paintedAt = at;
        const viewTurn = this.map.viewTurn;
        restorePreview(construction.painted, this.map);
        if (!isDragType(construction.type)) {
          // Native CityConstructionDrag: the ghost follows the pointer with the cost of the tool beside it, and an accepted
          // site shows its tiles as cleared land instead of the ghost.
          construction.preview = null;
          construction.hover(tile);
          if (!construction.ghost) return;
          if (construction.type === BuildMenuRow.WaterLiftTool) {
            const plan = planWaterLiftConnection(this.map, state, from.x, from.y, tile.x, tile.y, buildMenu.models);
            setConstructionMarks(this.map, plan.marks);
            construction.painted.dirty = true;
            construction.ghost.cost = previewCost(state, plan.cost);
          } else {
            const cost = buildMenu.models?.[construction.type]?.cost ?? 0;
            if (markPreview(construction.painted, state, this.map, construction.type, tile, viewTurn)) construction.ghost = { anchor: tile, hidden: true };
            construction.ghost.cost = previewCost(state, cost);
          }
          this.redraw();
          return;
        }
        const preview = dragPreview(this.map, state, construction.type, from.x, from.y, tile.x, tile.y, buildMenu.models);
        construction.preview = preview;
        // Native order: the preview is painted into the map, then the ghost of the pointer tile is judged on the painted map.
        if (isPaintedTool(construction.type)) {
          paintPreview(construction.painted, state, this.map, construction.type, from, tile, { models: buildMenu.models, context });
          // Native cost of a clear land preview: its placed count times the clear land cost.
          if (construction.type === BuildingType.ClearLand) {
            preview.cost = construction.painted.count * (buildMenu.models?.[BuildingType.ClearLand]?.cost ?? 0);
          }
        } else if (construction.type === BuildingType.HouseCrudeHut) {
          markPreview(construction.painted, state, this.map, construction.type, tile, viewTurn, preview.cells);
        }
        construction.hover(tile);
        if (construction.ghost) construction.ghost.cost = previewCost(state, preview.cost);
        this.redraw();
      },
      /** Ends the drag at `tile` and places the valid part of the preview; returns whether the commit was accepted. */
      dragEnd: (tile) => {
        if (!construction.dragFrom) return;
        construction.dragMove(tile);
        const preview = construction.preview;
        const type = construction.type;
        const from = construction.dragFrom;
        const to = construction.dragTo ?? from;
        // Placed count of the last painted pass, which a clear land commit charges when it has to ask first.
        const paintedCount = construction.painted?.count ?? 0;
        // The commit starts from the map without the preview (native: every commit restores the backup first).
        construction.dropDrag();
        construction.ghost = null;
        if (type === null || (!preview && isDragType(type))) return void this.redraw();
        const models = buildMenu.models;
        // Native ConstructionCommit clears the posted-warning flag first.
        beginConstructionCommit(state);
        // The tile the finish label alerts the herds around (native lastX and lastY, in map tiles): the pointer cell of a
        // drag, or the tile of the placed building; null when the commit returned before its finish label.
        const gridStart = state.gridStart ?? 0;
        let alertTile = null;
        if (type === BuildingType.ClearLand) {
          if (commitClearLand(from, to, paintedCount)) alertTile = mapTileOfGrid(to.x, to.y, gridStart);
        } else if (type === BuildingType.Road) {
          if (commitRoad(this.map, state, context, from, to, models)) {
            alertTile = mapTileOfGrid(to.x, to.y, gridStart);
          }
        } else if (type === BuildingType.HouseCrudeHut || type === BuildingType.IrrigationDitch || type === BuildingType.SmallBridge || type === BuildingType.LargeBridge
          || isPaintType(type) || !isDragType(type)) {
          alertTile = construction.placeAt(from, to);
        } else if (isWallType(type)) {
          if (placeWallStrip(this.map, state, type, from.x, from.y, to.x, to.y, models).finished) {
            alertTile = mapTileOfGrid(to.x, to.y, gridStart);
          }
        } else {
          for (const anchor of committedAnchors(preview)) {
            const image = buildingImage(context, type, { orientation: this.map.orientation, random: Math.trunc(Math.random() * 256) });
            const placed = placeBuilding(this.map, state, type, anchor.x, anchor.y, { ...models, [type]: { ...models[type], image } });
            if (placed?.ok) construction.locked = false;
            const building = placed?.ok ? state.buildings[placed.id] : null;
            if (building) alertTile = { x: building.x, y: building.y };
          }
        }
        construction.finishCommit(alertTile);
        return alertTile !== null;
      },
      /**
       * Ends a commit: a commit that reached the native finish label runs it (commitFinish.js); a refused one changed
       * nothing. A commit draws the tiles it changes and leaves the rest of the map alone, as the exe does; the lighthouse,
       * the royal tombs and Abu Simbel draw the whole map again inside their own placement (sim/construction.js).
       * @param {{x: number, y: number} | null} alertTile last map tile of the commit, null when it was refused
       * @returns {void}
       */
      finishCommit: (alertTile) => {
        if (alertTile) finishCommitLabel(state, alertTile);
        this.chrome.update();
        this.redraw();
      },
      /** Drops a drag that the pointer cancelled. */
      dragCancel: () => {
        construction.dropDrag();
        construction.ghost = null;
        this.redraw?.();
      },
    };
    /**
     * The R key of the original: turns the gate strip (GhostDrawGatehouse) or the temple complex between the two
     * rotations of the view (TempleComplexPreviewLive). A three-finger tap on a touch screen does the same.
     * @returns {void}
     */
    const pressRotate = () => {
      if (isTempleComplexType(construction.type)) {
        if (state.city?.templeComplexPlaced) return;
        state.buildRotation = templeComplexRotation(state.cityOrientation ?? 0, state.buildRotation ?? 0, true);
      } else if (isGatehouseStripType(construction.type)) {
        state.buildRotation = state.buildRotation === 1 ? 0 : 1;
      } else if (isStatueType(construction.type)) {
        // Native RotatingBuildingGhostDraw: R steps the statue's variant and facing through sixteen values.
        state.buildRotation = statueRotation(state.buildRotation ?? 0);
      } else if (construction.ghost?.building && construction.type !== BuildingType.Road
        && construction.type !== BuildingType.IrrigationDitch && (state.buildRotation ?? 0) > 0) {
        // Native CityBuildingGhost Building: R changes the rotation of a tool that started with one between 1 and 2.
        state.buildRotation = state.buildRotation === 1 ? 2 : 1;
      } else return;
      if (construction.dragFrom) {
        construction.paintedAt = "";
        construction.dragMove(construction.dragTo);
      } else if (construction.ghost?.anchor) construction.hover(construction.pointerTile ?? construction.ghost.anchor);
    };
    construction.threeFingerTap = pressRotate;
    // Two fingers tapped together on the map are the right mouse button.
    construction.twoFingerTap = (tile) => construction.rightClick(tile);
    // Tapped anywhere else on the city screen they end the construction tool when one is chosen, and nothing more.
    root.addEventListener(TWO_FINGER_TAP_EVENT, (event) => {
      if (construction.type === null || document.querySelector("dialog[open]")) return;
      event.preventDefault();
      construction.rightClick(null);
    }, { signal: controller.signal });
    addEventListener("keydown", (event) => {
      // The key is read while the city draws its preview, so a letter typed in a window over it does not count.
      if ((event.key !== "r" && event.key !== "R") || event.repeat || document.querySelector("dialog[open]")) return;
      pressRotate();
    }, { signal: controller.signal });
    // Escape keeps the construction tool: the native key procedure answers it with the quit question before the
    // city window sees the key (a right click leaves the tool).

    /**
     * Opens the saved-game dialog over the running game, which stands still under it.
     * @param {string} mode dialog mode: "load", "save" or "delete"
     * @returns {Promise<unknown>|undefined} resolves when the dialog closes; undefined while a clear land question is open
     */
    const openFileDialog = (mode) => {
      // The saved game holds the map without the preview of a drag under way; an open clear land question blocks the dialog.
      if (construction.asking) return undefined;
      construction.dropDrag();
      return openWindow(() => openCityFileDialog(context, root, { mode, save: saveByHand }));
    };
    /**
     * Writes a save of the dialog; in a family run the family record then keeps its path (native FileDialogConfirm).
     * @param {string} path path of the saved game
     * @returns {Promise<void>} resolves when the files are written
     */
    const saveByHand = async (path) => {
      const bytes = serializeLiveSaveGame({ parsed, state, grids: this.map, cameraCell });
      await rebuildRoutesAfterSave(context, state.empire);
      await gameFolder.writeBytes(path, bytes);
      const { profile } = context;
      if (context.missionRun.kind !== RunKind.family || !profile) return;
      profile.savedGamePath = path;
      await saveProfile(gameFolder, context.playerName, profile);
    };

    /*
     * The original switches to a window at once, so the next click already goes to it. The web windows draw their
     * pictures first: until the window is on the page, further city actions are ignored (no second window opens).
     */
    let windowOpening = false;
    /**
     * Opens a city window and holds the city actions until it is shown or closed.
     * @param {() => Promise<unknown>} open opens the window and resolves when it closes
     * @returns {Promise<unknown>} resolves when the window closes
     */
    const openWindow = (open) => {
      windowOpening = true;
      const settle = () => {
        windowOpening = false;
        shown.disconnect();
      };
      const shown = new MutationObserver(() => {
        if (document.querySelector("dialog.native-modal[open]")) settle();
      });
      shown.observe(document.body, { childList: true, subtree: true, attributeFilter: ["open"] });
      return open().finally(settle);
    };

    /** Overlay the hotkeys swap back to (native previousOverlay). */
    let previousOverlay = OVERLAYS.None;
    /** Shows an overlay on the map: its caption, the tiles it draws and its columns. */
    const applyOverlay = (overlay) => {
      this.overlay = overlay;
      this.chrome.setOverlayCaption(overlay);
      this.map.overlayAllTiles = overlayDrawsAllTiles(overlay);
      this.map.overlayTile = overlay === OVERLAYS.None ? null : (renderer, index) => overlayTileImage(renderer, state, overlay, index);
      // The cliff overlay keeps the normal top pass (native CityRender); every other overlay has its own.
      const ownTop = overlay !== OVERLAYS.None && overlay !== OVERLAYS.HideCliffs;
      this.map.overlayTop = ownTop ? (renderer, index, x, y) => drawOverlayTopTile(renderer, state, overlay, index, x, y) : null;
      this.map.overlayShown = (index) => {
        const building = state.buildings?.[this.map.buildingIds[index]];
        return !!building && overlayShowsBuilding(overlay, building);
      };
      this.redraw();
    };
    const run = (action, parameter) => {
      if (windowOpening) return undefined;
      switch (action) {
        case "buildMenu": return openBuildMenu(parameter);
        case "overlay": return void openOverlayMenu(context, document.activeElement).then((overlay) => {
          if (overlay === null || overlay === undefined) return;
          // Native OverlayMenuSelectRow: the "None" row keeps the overlay it clears for the space key, any other forgets it.
          previousOverlay = overlay === OVERLAYS.None ? this.overlay : OVERLAYS.None;
          applyOverlay(overlay);
        });
        case "rotate": return construction.turnDuringDrag(() => rotateCityView(this.map, parameter, () => this.redraw(), (bridgeTurn) => {
          // The simulation's map updates (pyramid parts) read the turned view.
          state.viewTurn = this.map.viewTurn;
          refreshRotatedImages(context, state, this.map, this.map.orientation, bridgeTurn);
          // Native CityRotation: the wall routing is rebuilt, then CityRotationRepairSentries moves sentries off marked tiles.
          if (state.grids?.wallRouting) buildWallRouting(state);
          repairSentries(state);
        }, () => postCityWarning(state, WARNING_ORIENTATION, this.map.orientation)));
        case "empire": return openWindow(() => openEmpire(context, { state, info, parsed }));
        case "undo":
          // Native CitySidebarUndo: the last road, wall or bridge comes back and the view redraws.
          if (sidebarUndo(state)) { this.chrome.update(); this.redraw(); }
          return undefined;
        case "messages": return openWindow(() => openMessageList(context, state));
        case "problem": {
          // Native CitySidebarProblem: the view moves to the next disaster or invasion (the button parameter is 1).
          const tile = sidebarProblem(state, performance.now());
          if (tile >= 0) {
            const x = tile % MAP_SIDE;
            this.map.focusTile(x, (tile - x) / MAP_SIDE);
            // Native CityProblemLocate: a found trouble spot makes the city view the window again, so the build menu
            // closes and a legion or ship command ends.
            this.chrome.closeBuildPopup();
            construction.legion = null;
            construction.ship = null;
            this.redraw();
          }
          return undefined;
        }
        // The overseers button opens the last advisor, or the next one the scenario allows (native AdvisorsShowLast).
        case "advisors": {
          const selection = context.settings?.isCustomScenario ? context.settings.lastAdvisor ?? Advisor.Labor
            : findAvailableAdvisor(state.menuFlags, context.settings?.lastAdvisor ?? Advisor.Labor);
          if (selection === null) return void postCityWarning(state, WARNING_NOT_AVAILABLE);
          if (context.settings) context.settings.lastAdvisor = selection;
          return openWindow(() => openAdvisors(context, { state, info, parsed }, selection));
        }
        // Overseers menu rows: the row parameter is the advisor number (native AdvisorsShowChecked reads it from the
        // button parameter); an advisor the scenario does not allow posts a warning instead.
        case "advisor":
          if (!context.settings?.isCustomScenario && !advisorAvailable(state.menuFlags, parameter)) {
            return void postCityWarning(state, WARNING_NOT_AVAILABLE);
          }
          if (context.settings) context.settings.lastAdvisor = parameter;
          return openWindow(() => openAdvisors(context, { state, info, parsed }, parameter));
        // Help menu: MenuHelp shows message 10 and MenuAbout message 0 (MenuSystemActions.c).
        // The ankh (SmallButtonStartTimer): the mission review, except in a custom scenario.
        case "timer": return void (context.missionRun.isCustom || openMissionReview(context, {
          run: context.missionRun, info, modelsLoaded: () => this.applyDifficultyModels(),
          hint: cityHintEntry(state, info, buildMenu.missionId, state.tutorialFlags),
        }));
        case "help": return void openMessageType(context, state, HELP_MESSAGE);
        // A right click on a sidebar button or a top-bar figure (CityButtonMessageHelp, CityTopMenuHelp).
        case "messageHelp": return void openMessageType(context, state, parameter);
        case "about": return void openMessageType(context, state, ABOUT_MESSAGE);
        case "restart": return restartFromMenu(context);
        case "replay": return replayFromMenu(context, context.missionRun);
        case "load": return openFileDialog("load");
        case "save": return saved && openFileDialog("save");
        case "delete": return openFileDialog("delete");
        case "exit": return confirmQuit(context);
        case "display": return openDisplayOptions(context);
        case "sound": return openWindow(() => openSoundOptions(context));
        case "speed": return openWindow(() => openSpeedOptions(context));
        case "gameOptions": return openWindow(() => openGameOptions(context));
        // Each step reloads the models of the new difficulty into the running city (WindowsAdjustDifficulty); closing caps
        // the player's difficulty at the selected one.
        case "difficulty": return openDifficultyOptions(context, {
          adjusted: () => void this.reloadDifficulty(),
          closed: () => {
            if (state.city && state.city.difficulty > context.settings.difficulty) state.city.difficulty = context.settings.difficulty;
          },
        });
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
      messages: () => state.cityMessages.records.filter((record) => record.type).length,
      // Native problemCount: 1 after a disaster or invasion message, the number of trouble spots after a search.
      problems: () => state.cityMessages.problemCount ?? 0,
      customScenario: () => Boolean(context.settings?.isCustomScenario),
      // Native messageButtonAlert: a message filed without a popup starts the animation of the messages button.
      takeMessageAlert: () => {
        const alert = Boolean(state.cityMessages.buttonAlert);
        state.cityMessages.buttonAlert = false;
        return alert;
      },
      canUndo: () => canUndo(state),
      hint: () => cityHintEntry(state, info, buildMenu.missionId, state.tutorialFlags),
      missionStatus: () => missionStatus(state, state.buildingTool ?? 0),
    });
    if (left()) return;

    this.chrome.setBuildEnabled(sidebarCategoryEnabled(buildMenu));

    this.map = new CityRenderer(canvas, context);
    await this.map.load(parsed);
    if (left()) return;
    // The native city orientation (cityOrientation, 0, 2, 4 or 6) that the map updates read follows the view.
    // The walker, routing and work tile code reads the same native value under its shorter names.
    for (const name of ["cityOrientation", "orientation", "mapOrientation"]) {
      Object.defineProperty(state, name, { get: () => this.map.orientation, configurable: true });
    }
    // The walkers move on the map grids that the renderer holds.
    state.grids = this.map;
    // The walker grid of the save blocks the empty-ground squares (native MapEmptyRectangleFits reads walkerIds) and heads
    // the walker lists of the tiles.
    const loadedWalkers = parsed.sections.walkerIds?.data;
    if (loadedWalkers) {
      this.map.loadWalkerIds = new Int16Array(loadedWalkers.buffer.slice(loadedWalkers.byteOffset, loadedWalkers.byteOffset + loadedWalkers.byteLength));
      adoptSavedTileChain(state, this.map, this.map.loadWalkerIds.slice());
    }
    // The one desirability grid of the native game: the saved values stand until the first desirability step.
    state.desirabilityGrid = this.map.desirability;
    // A new game on a map runs the first final steps of the map loader (mapStart.js: the fish, the herds and the reset of
    // the loaded map), then builds the native buildings (NativeSettlementsBuild).
    if (params.mapPath) {
      prepareMapStart(state, parsed.mapVersion);
      state.nativeImages = info.nativeImages;
      buildNativeSettlements(state, context);
    }
    // Grid index of map tile (0, 0): the water routes convert map positions with it (shipRouting.js cellOf).
    Object.defineProperty(this.map, "mapOrigin", { get: () => state.mapOrigin ?? 0, configurable: true });
    // Map size in tiles: the water routing defers the outer ring of the map (native SavedGameGeometry width and height).
    Object.defineProperty(this.map, "width", { get: () => info.mapWidth, configurable: true });
    Object.defineProperty(this.map, "height", { get: () => info.mapHeight, configurable: true });
    // The god statuses of the save pick the god picture of a new gatehouse (native GatehouseUpdateMap).
    state.godStatus ??= info.godStatus ?? null;
    // A mission takes over the monuments of the last one (MissionRecordsApply).
    if (missionStart) {
      applyMissionRecords(context, {
        state, grids: this.map, models: buildMenu.models, missionId: params.missionIndex,
        imageOf: (type) => buildingImage(context, type, { orientation: this.map.orientation, random: 0 }),
      });
    }
    // Native MapLoadResetLive: the flood lists of the map, then the surface images (MapRefreshAllTiles).
    // The scene's monument libraries by era (native SceneLoadMonumentLibraries): the royal tomb pictures of the tomb missions; the pyramid
    // pictures of the rebuild below need the pyramid library.
    // The monument era byte (native animationSet) also picks the mausoleum floor group.
    state.monumentEra = info.monumentEra ?? 0;
    await loadSceneMonumentLibraries(context, { monumentEra: info.monumentEra ?? 0, missionId: params.missionIndex ?? buildMenu.missionId, pyramidStyle: state.pyramidStyle, goalDefinitionIds: state.goalDefinitionIds, title: info.title });
    // The enemy nation's sprite library (SceneInitializeEnemyProperties; its rows went to the walker types in attachHostConfig).
    await loadEnemyLibrary(context, state.enemyKind ?? 0, loadSpriteLibrarySlot);
    if (left()) return;
    // The pictures of the option windows and the world map are encoded in a worker while the map is prepared here.
    const windowPictures = Promise.all([prepareOptionWindows(context), prepareEmpireWindow(context, parsed, state)]);
    windowPictures.catch(() => null); // reported where it is awaited below
    // Native SavedGameInitialize: clear the images, rebuild them with no flood lists, then build the flood lists.
    // The scenario's land entry and exit, where every surface refresh puts the entry and exit flags (MapUpdateEntryExitFlags).
    state.landMarkers = landMarkersOf(parsed.sections.scenario);
    // The flag tiles of the save (native entryX, entryY, entryTile and the exit ones), which a view turn removes first.
    const savedFlag = (x, y, tile) => ({ x: sectionDword(parsed, x), y: sectionDword(parsed, y), index: sectionDword(parsed, tile) });
    state.entryFlag = savedFlag("entryX", "entryY", "entryTile");
    state.exitFlag = savedFlag("exitX", "exitY", "exitTile");
    // Collapses and flood-list builds refresh the surface images through the simulation (fire.js, floodBuild.js). It is
    // bound before the load rebuild: the FloodsBuild of SavedGameInitialize ends with MapRefreshAllTiles, which draws the
    // floodplain again with the new flood lists.
    state.surfaceRefresh = (s) => refreshSurfaceImages(context, s, this.map, this.map.orientation);
    // Each flood step refreshes the areas around the tiles it changed (floodWorld.js).
    state.floodRefresh = (s, tiles) => refreshFloodTiles(context, s, this.map, this.map.orientation, tiles);
    // The monthly road pass of the day step (DayStepRoads).
    state.roadRefresh = (s) => refreshRoadImages(context, this.map, this.map.orientation, s);
    // The monthly water image pass of the day step (GameDayTick refreshWater).
    state.waterRefresh = (s) => refreshWaterImages(context, s, this.map, this.map.orientation);
    // The channel pass of that refresh needs the canal group and the image context: without them the canals of a save stay blank.
    this.map.imageBases = canalImageBases(context);
    state.evolveContext = { imageContext: context };
    // Native SavedGameInitialize steps InitBuildingCounts and InitCultureCoverage, before the pictures: the dock limit and the
    // traders read the counts, and the gods read their coverage in the first tick.
    if (!params.mapPath) {
      rebuildLoadedCoverage(state);
      repairHouseTilePlaces(state, this.map, this.map.orientation);
      clearGhostTiles(state);
    }
    rebuildMapImages(context, state, this.map, this.map.orientation, { revalidateWater: !params.mapPath && needsWaterRevalidation(parsed.version) });
    // Native SavedGameInitialize steps InitWaterRoutes to InitWallRoutes (the last final steps of the map loader for a new
    // map): the routing grids stand before the first tick, so a road can be dragged while the game is still paused.
    ensureRoutingGrids(state);
    if (params.mapPath) {
      // The map loader ends here; the new game then releases the river effects, and the start takes over the records of
      // the mission the settings name (mapStart.js; ScenarioStartMission ends with MissionRecordsApply).
      finishMapStart(state, { riverTraffic: info.riverTraffic });
      const { placed } = applyMissionRecords(context, {
        state, grids: this.map, models: buildMenu.models, missionId: context.settings?.missionId ?? 0,
        imageOf: (type) => buildingImage(context, type, { orientation: this.map.orientation, random: 0 }),
      });
      if (placed.length) {
        rebuildMapImages(context, state, this.map, this.map.orientation);
        ensureRoutingGrids(state);
      }
    } else {
      // Steps InitRoadNetwork and InitKingdomAccess: the road networks and the access of every building.
      updateRoadNetworks(state);
      updateKingdomAccess(state);
      // Step InitGranaryStocks: the getter granaries find their sources, which need the access just computed.
      runGranarySupplyStep(state);
      // Steps InitGardens and InitRotatedBuildings come after the routes: the venues write into the finished citizen grid.
      finishLoadedImages(context, state, this.map, this.map.orientation);
      // Native SavedGameInitialize step InitMonumentSlots: the goal slots follow the monuments on the map.
      rebuildMonumentSlots(state);
    }
    // The map sweep of the river of blood rewrites the water and marsh images at its front (native CityTickPhase).
    state.sweepRefresh = (s, rect) => refreshSweepImages(context, s, this.map, this.map.orientation, rect);
    // Pyramid parts still under construction are drawn raised (monumentStages.js).
    // Building animations follow the native gating by workers, stock and shows (buildingAnimationOffset.js).
    this.map.animationSource = createAnimationSource(state);
    // A building marked for demolition is drawn tinted (native CityGround and CityTop: tint 63587 for demolitionMarked).
    this.map.demolitionTint = (renderer, index) => (state.buildings?.[renderer.buildingIds?.[index] ?? 0]?.demolitionMarked ? DEMOLITION_TINT : 0);
    this.map.gatehouseAnnex = (renderer, building) => drawGatehouseAnnex(renderer, building, info.godStatus ?? [], state.gridStart);
    this.map.monumentLift = (renderer, index) => monumentLiftAt(state, renderer.buildingIds, index);
    this.map.monumentDraw = (renderer, index, x, y) => {
      const id = renderer.buildingIds?.[index] ?? 0;
      if (id !== 0) drawMonumentStages(renderer, { registry: state.monumentAnimation, buildings: state.buildings, walkers: state.walkers, partId: id }, state.buildings?.[id], x, y);
    };
    // Farms draw their crops and laborer over the ground every frame (native MapDrawFarm from CityTop DrawBase).
    this.map.farmDraw = (renderer, index, x, y) => {
      const id = renderer.buildingIds?.[index] ?? 0;
      if (id === 0 || !isFarmType(state.buildings?.[id]?.buildingType)) return;
      drawFarmCrops(renderer, {
        buildings: state.buildings, origin: state.mapOrigin ?? state.gridStart ?? 0, orientation: state.orientation ?? 0,
        floodState: state.flood?.state, day: state.day ?? 0, tick: state.tick ?? 0, locustCountdown: state.locustCountdown ?? 0,
        isFloodplainFarm: (farm) => this.map.animationSource?.isFloodplainFarm?.(farm) ?? false,
        regionHasWater: (farm) => buildingRegionHasWater(state, farm),
      }, id, x, y);
    };
    state.viewTurn = this.map.viewTurn;
    // Swapped sprite library slots (sphinx stages, obelisk stages) drop the decoded pictures of the slot's image ids.
    state.spriteSlotContext = context;
    context.onSpriteSlotChanged = (first, last) => this.map.invalidateImages(first, last);
    // A saved sphinx and the saved obelisks show their stage libraries (native ConstructionPlaceSphinx / ObeliskUpdateImage at load).
    loadSavedMonumentLibraries(context, state);
    // The native loading step has every city picture in memory before the view opens; decode them now, not while drawing.
    await this.map.preload();
    if (left()) return;
    await preloadWalkerSprites(this.map, state.walkers, this.map.orientation);
    await loadCostFont(context);
    await windowPictures;
    if (left()) return;
    state.lifecycleContext = { ...context, groundImage: (grids, x, y) => groundImage(grids, x, y, context) };
    this.minimap = new Minimap(this.chrome.minimap, this.map);
    this.minimap.cityState = () => state;
    this.minimap.attach(context, state.buildings, () => this.redraw?.());
    this.minimap.walkerSource = () => ({
      walkers: state.walkers, formations: state.formations, buildings: state.buildings,
      heads: ensureTileChain(state)?.gridHeads ?? null, overlay: this.overlay, climate: info.climate ?? 0, city: state.city,
    });
    loadGhostMask(context).then(() => this.redraw?.());
    this.redraw = startMapView(canvas, this.map, this.minimap, controller.signal, construction,
      () => context.settings?.scrollSpeed, state);
    // Hover tooltips (game/ui/TooltipHoverLive.c): the controller reads this city's map, state and overlay.
    const tooltipSource = createCitySource({ canvas, renderer: this.map, state, overlay: () => this.overlay });
    installTooltips(context).attachCity(tooltipSource);
    controller.signal.addEventListener("abort", () => context.tooltips.detachCity(tooltipSource));
    // "Go to site of event" in a message dialog centres the view on the event tile.
    context.goToTile = (tile) => { this.map.focusTile(tile.x, tile.y); this.redraw(); };
    /** Whether the city window itself is in front: no dialog, popup, menu or command window. */
    const cityInFront = () => !document.querySelector("dialog[open], .city-build-popup, .city-overlay-menu") && !this.chrome.menuOpen()
      && !construction.legion && !construction.ship;
    // Page Down turns the view right, Page Up left and Home faces it north (WindowProcedureKeys PageKey and VK_HOME on
    // the city window: button parameter 1, 2 or 0 for the compass command).
    addEventListener("keydown", (event) => {
      const part = { PageDown: 1, PageUp: 2, Home: 0 }[event.key];
      if (part === undefined || !cityInFront() || event.target?.closest?.("input, textarea")) return;
      event.preventDefault();
      run("rotate", part);
    }, { signal: controller.signal });
    installCityCheatKeys(context, state, {
      signal: controller.signal, inFront: cityInFront, map: this.map, canvas, scale: cityScale,
      pointerTile: () => construction.pointerTile ?? { x: 0, y: 0 }, redraw: () => this.redraw(), overlay: () => this.overlay,
      refreshBuildMenu: () => this.chrome.setBuildEnabled(sidebarCategoryEnabled(buildMenu)),
    });
        // Ctrl+F1..F4 store the tile at the middle of the view, F1..F4 centre the view on it (cityBookmarks.js).
    addEventListener("keydown", (event) => {
      const slot = bookmarkSlotOfKey(event.key);
      if (slot < 0 || event.altKey || event.shiftKey || document.querySelector("dialog[open], .city-build-popup, .city-overlay-menu")) return;
      event.preventDefault();
      if (event.ctrlKey) {
        setBookmark(state, slot, this.map.tileAt(canvas.width / 2, canvas.height / 2));
        return;
      }
      // A legion command gives way to the city, a ship command keeps the key (CityHotkeyGoToBookmark).
      if (construction.ship || this.chrome.menuOpen()) return;
      construction.legion = null;
      const tile = bookmarkTile(state, slot);
      if (!tile) return;
      this.map.focusTile(tile.x, tile.y);
      this.redraw();
    }, { signal: controller.signal });
    // The row passes of the renderer draw the walkers in the native order (bases, walkers, animations, walkers; with an
    // overlay: walkers, tops and columns, animations), and the final pass takes the listed walkers whose tile no row met.
    const drawnWalkers = new Set();
    const walkerBases = new Map();
    // A pyramid part is drawn whole with the walkers that work on it (native PyramidDrawPart).
    this.map.pyramidPart = (renderer, index, x, y) => drawPyramidPart(renderer, state, index, x, y, { ctx: renderer.ctx, baseCache: walkerBases, drawn: drawnWalkers });
    /* With an overlay the native top pass draws a walker only when the overlay shows it (CityDrawWalker with the
       overlay selection 9999 asks WalkerMatchesOverlay); without one every walker is drawn. A walker selected for its
       picture is drawn with any overlay. */
    const overlayShows = (walker) => walker === this.map.selectedWalker || this.overlay === OVERLAYS.None || this.overlay === OVERLAYS.HideCliffs
      || walkerMatchesOverlay(this.overlay, walker, state.buildings, state.city);
    this.map.tileWalkers = (ctx, renderer, tile) => {
      drawTileWalkers(ctx, renderer, state, tile, walkerBases, drawnWalkers, overlayShows);
    };
    this.map.highWalkers = (ctx, renderer, tile) => drawHighTileWalkers(ctx, renderer, state, tile, overlayShows);
    this.map.occludes = (tile) => tileOccludes(state, this.map.buildingIds, tile);
    this.map.sweepPassed = (column) => sweepHasPassed(sweepOfState(state), column);
    this.map.walkerPass = (ctx, renderer) => {
      drawWalkers(ctx, renderer, state, drawnWalkers, overlayShows);
      drawnWalkers.clear();
      walkerBases.clear();
      if (construction.ghost?.sphinx) drawSphinxGhost(ctx, renderer, renderer, construction.ghost.anchor, state.city);
      else if (construction.ghost?.fort) drawFortGhost(ctx, renderer, state, construction.ghost.anchor, construction.ghost.fort);
      else if (construction.ghost?.ferry) {
        // Native ferryLandingOk: the commit reads the route result of the last drawn preview.
        state.ferryLandingOk = drawFerryGhost(ctx, renderer, state, construction.ghost.anchor, construction.ghost.ferry).routeOk;
      }
      else if (construction.ghost?.bridge) drawBridgeGhost(ctx, renderer, state, construction.ghost.anchor, construction.ghost.bridge);
      else if (construction.ghost?.pyramid) drawPyramidGhost(ctx, renderer, state, construction.ghost.anchor, construction.ghost.pyramid);
      else if (construction.ghost?.monumentParts) {
        drawMonumentPartsGhost(ctx, renderer, state.grids, construction.ghost.anchor, construction.ghost.monumentParts, monumentSiteGeometry(state));
      } else if (construction.ghost?.sunTemple) drawSunTempleGhost(ctx, renderer, state.grids, construction.ghost.anchor, construction.ghost.sunTemple, monumentSiteGeometry(state));
      else if (construction.ghost?.water) drawWaterGhost(ctx, renderer, state, construction.ghost.anchor, construction.ghost.water);
      else if (construction.ghost?.statue) drawStatueGhost(ctx, renderer, state, construction.ghost.anchor, construction.ghost.statue);
      else if (construction.ghost?.venue) drawVenueGhost(ctx, renderer, state, construction.ghost.anchor, construction.ghost.venue);
      else if (construction.ghost?.templeUpgrade) {
        drawTempleUpgradeGhost(ctx, renderer, state, renderer, construction.ghost.anchor, construction.ghost.templeUpgrade);
      } else if (construction.ghost?.temple) {
        drawTempleComplexGhost(renderer, construction.ghost.anchor, renderer.viewTurn * 2, state.buildRotation ?? 0);
      }
      else if (construction.ghost?.building) {
        drawBuildingGhost(ctx, renderer, state, renderer, construction.ghost.anchor, construction.ghost.building,
          construction.dragFrom ? construction.ghost.cost ?? 0 : null);
      }
      else drawGhost(ctx, renderer, construction.ghost);
      drawGhostCost(ctx, renderer, construction.ghost, { anchor: construction.pointerTile, treasury: state.city?.treasury ?? 0 });
    };
    // Native CityViewFocusTile from the simulation (a house cut off from the kingdom road): the view centres on the grid tile.
    state.focusView = (tile) => {
      const x = tile % MAP_SIDE;
      this.map.focusTile(x, (tile - x) / MAP_SIDE);
      this.redraw();
    };
    this.minimap.onPick(({ x, y }) => {
      this.map.focusTile(x, y);
      this.redraw();
    });
    this.map.onImageReady = () => this.redraw();

    // The calendar and the city run while the city window is in front (GameTickGatePoll): a tick
    // runs once the delay of the game speed has passed, several after a slow frame; an open window pauses them.
    // Victory and defeat windows run after the tick that ended the mission; a dialog pauses the ticks meanwhile.
    const outcomeActions = {
      root,
      shown: new Set(),
      busy: false,
      /** Stops or resumes the ticks while an end window decides. */
      setBusy: (value) => { outcomeActions.busy = value; },
    };
    state.onEvent = (name, data) => {
      this.chrome.update();
      if (name === "victory" || name === "defeat") {
        leaveGameOptions();
        void handleOutcome(context, name, data, outcomeActions);
      }
    };
    let lastTick = performance.now();
    // The P key toggles the pause of the city window (WM_CHAR in WindowProcedureKeys.c); a paused game runs no tick
    // and shows the "Game paused" banner. A dialog stands for another window and leaves the key alone.
    state.gamePaused = false;
    addEventListener("keydown", (event) => {
      if ((event.key !== "p" && event.key !== "P") || event.ctrlKey || event.altKey || event.metaKey || event.repeat) return;
      if (document.querySelector("dialog[open], .city-build-popup, .city-overlay-menu") || this.chrome.menuOpen()) return;
      if (event.target?.closest?.("input, textarea")) return;
      state.gamePaused = !state.gamePaused;
      clearCityWarnings(state);
      this.chrome.setPaused(state.gamePaused);
    }, { signal: controller.signal });
    // The [ key slows the game and ] speeds it up while the city window is in front (WM_CHAR, HotkeyChangeGameSpeed).
    addEventListener("keydown", (event) => {
      if ((event.key !== "[" && event.key !== "]") || event.ctrlKey || event.altKey || event.metaKey) return;
      if (!cityInFront() || event.target?.closest?.("input, textarea")) return;
      if (context.settings) adjustGameSpeed(context.settings, event.key === "[" ? Adjust.Down : Adjust.Up);
    }, { signal: controller.signal });
    // F12 shows the whole map in the minimap or only the reachable part, whatever the window (WM_KEYDOWN, showAll).
    this.minimap.showAll = context.minimapShowAll ?? false;
    addEventListener("keydown", (event) => {
      if (event.key !== "F12") return;
      event.preventDefault();
      context.minimapShowAll = !this.minimap.showAll;
      this.minimap.showAll = context.minimapShowAll;
      this.redraw();
    }, { signal: controller.signal });
    // The M key freezes the footprint of the tool on its tile, or frees it (WM_CHAR, placementToggle), whatever the window.
    addEventListener("keydown", (event) => {
      if ((event.key !== "m" && event.key !== "M") || event.ctrlKey || event.altKey || event.metaKey) return;
      if (!context.settings?.editorActive) construction.locked = !construction.locked;
    }, { signal: controller.signal });
    // The general keys of the city window (WindowProcedureKeys.c GeneralKey): the space swaps the overlay with the previous
    // one, a letter toggles its overlay (CityHotkeyToggleOverlay), a digit or sign opens its advisor (CityHotkeyShowAdvisor)
    // and L centres the view on the next legion (LegionFocusNext). A legion or ship command returns to the city first.
    addEventListener("keydown", (event) => {
      if (event.ctrlKey || event.altKey || event.metaKey || event.repeat || context.settings?.editorActive) return;
      if (document.querySelector("dialog[open], .city-build-popup, .city-overlay-menu")) return;
      if (event.target?.closest?.("input, textarea")) return;
      const key = event.key;
      // Only a key that types a character reaches the native handler (WM_CHAR); an arrow or a shift key does not. Escape
      // does too, but its character goes to the quit question that its key press opened.
      if (key.length !== 1 && key !== "Enter" && key !== "Backspace" && key !== "Tab") return;
      // A command window keeps the keys for its legion or ship; an inactive ship window leaves them to the city.
      if (construction.legion) {
        construction.legion = legionCommandKey(state, construction.legion.formationId, key);
        return void this.redraw();
      }
      if (construction.ship?.active) {
        const command = shipKey(state, construction.ship.window, construction.ship.id, key);
        if (command) context.shipCommand(command);
        return void this.redraw();
      }
      const overlay = HOTKEY_OVERLAYS[key.toUpperCase()];
      const advisor = HOTKEY_ADVISORS[key];
      // The legion focus answers only in the city window itself, not in a command window (LegionFocusNext).
      const legionKey = (key === "l" || key === "L") && !construction.ship;
      if (key !== " " && overlay === undefined && advisor === undefined && !legionKey) return;
      event.preventDefault();
      if (construction.legion || construction.ship) {
        construction.legion = null;
        construction.ship = null;
      }
      if (key === " ") {
        const swap = previousOverlay;
        previousOverlay = this.overlay;
        applyOverlay(swap);
      } else if (overlay !== undefined) {
        if (this.overlay === overlay) {
          previousOverlay = overlay;
          applyOverlay(OVERLAYS.None);
        } else {
          previousOverlay = OVERLAYS.None;
          applyOverlay(overlay);
        }
      } else if (advisor !== undefined) {
        run("advisor", advisor);
      } else {
        focusNextLegion();
      }
    }, { signal: controller.signal });
    /** Legion the L key centred the view on last (native focusedLegion, 0 for none). */
    let focusedLegion = 0;
    /** Centres the view on the next legion in use after the last one, from legion 1 to 6 (native LegionFocusNext). */
    const focusNextLegion = () => {
      let found = 0;
      for (let step = 0; step < LEGION_FOCUS_COUNT; step += 1) {
        focusedLegion += 1;
        if (focusedLegion > LEGION_FOCUS_COUNT) focusedLegion = 1;
        const legion = state.formations?.[focusedLegion];
        if (legion && legion.state === FORMATION_IN_USE && legion.herdKind === 0 && legion.isLegion !== 0 && found === 0) {
          found = focusedLegion;
        }
      }
      focusedLegion = found;
      if (found > 0) {
        const legion = state.formations[found];
        state.focusView((state.gridStart ?? 0) + legion.x + legion.y * MAP_SIDE);
      }
    };
    /** Tutorial flags the sidebar build buttons were last enabled for, and the item count of each build button then. */
    let shownTutorialFlags = (state.tutorialFlags ?? []).join(",");
    const buildItemCounts = () => sidebarCategoryCounts(buildMenu);
    let shownItemCounts = buildItemCounts();
    /** Writes the save that is due after a tick (MissionAutosave); a family run keeps its path in the family record. */
    const autosaveMission = () => {
      if (!context.playerName) return;
      const due = dueMissionSave(state.city, {
        kind: context.missionRun.kind, autosave: context.settings?.autosave ?? 0, playerName: context.playerName,
      });
      if (!due) return;
      const written = save(due.path);
      const { profile } = context;
      if (due.family && profile) profile.savedGamePath = due.path;
      written.then(() => (due.family && profile ? saveProfile(gameFolder, context.playerName, profile) : undefined))
        .catch((error) => console.error("Mission autosave failed", error));
    };
    /** Music, ambience and tile sounds of one frame (MissionMusicFrame, WindowsSimulationAmbientFrame and -Stream). */
    const playCitySounds = (now) => {
      const { settings } = context;
      const random = () => crtRandom(state);
      const cityWindow = cityInFront();
      context.cityMusic ??= new CityMusic(context.musicTable, state.missionId ?? 0);
      context.cityMusic.setMission(state.missionId ?? 0);
      context.cityMusic.frame({ player: context.music, city: state.city, settings, random, now, cityWindow });
      if (cityWindow) playTileSound(state, this.map, random, context.effects, settings);
      const dialog = [...document.querySelectorAll("dialog[open]")].at(-1);
      context.ambient?.sync(state, settings, {
        scrolling: Boolean(this.map.scrolling),
        listening: dialog ? dialog.classList.contains("building-info-window") || dialog.querySelector(".message-dialog") !== null : cityWindow,
        tiles: () => middleTiles(this.map, state.buildings),
      });
    };
    /** Whether a window, the pause or a construction holds the ticks. */
    const ticksHeld = () => Boolean(windowHoldsTicks() || windowOpening || state.gamePaused || outcomeActions.busy
      || this.chrome.menuOpen() || construction.dragFrom || construction.asking);
    /** Whether a lightning flash held the game since the last frame. */
    let flashed = false;
    const step = (now) => {
      if (controller.signal.aborted) return;
      // The lightning flash of a hailstorm holds the whole game loop; at most one tick is due after it.
      if (this.redraw.flashing()) {
        flashed = true;
        requestAnimationFrame(step);
        return;
      }
      playCitySounds(now);
      state.currentWindowId = cityWindowId({
        menuOpen: this.chrome.menuOpen(),
        legion: construction.legion && { fort: construction.legion.mode === LegionCommandMode.fort },
        ship: construction.ship && { transport: construction.ship.window === UnitWindow.transport },
      });
      // The marker of the ship under command (native selectedTransport, selectedWarship and their active cells).
      const command = construction.ship;
      state.selectedTransport = command?.window === UnitWindow.transport ? command.id : 0;
      state.selectedTransportActive = Boolean(state.selectedTransport && command.active);
      state.selectedWarship = command?.window === UnitWindow.warship ? command.id : 0;
      state.selectedWarshipActive = Boolean(state.selectedWarship && command.active);
      // The tick gate (GameTickGatePoll) also holds while a top menu is open, while a construction is dragged and while a
      // window that holds the ticks is still loading its pictures. The build menu, the overlay menu and the unit command
      // windows let the ticks run, and so does the game options window (tickWindows.js).
      const clock = { lastTickMs: lastTick, nowMs: now, gameSpeed: context.settings?.gameSpeed ?? 100 };
      if (ticksHeld()) lastTick = now;
      else if (this.map.scrolling) lastTick = holdTicks(clock);
      else {
        const due = ticksDue(clock);
        lastTick = due.lastTickMs;
        const count = flashed ? Math.min(due.count, 1) : due.count;
        const started = performance.now();
        // A slow frame runs several ticks; each posts its sounds and messages, and a window that opens holds the rest.
        for (let tick = 0; tick < count; tick++) {
          if (tick > 0 && (ticksHeld() || performance.now() - started >= TICK_BUDGET_MS)) break;
          advanceTick(state);
          autosaveMission();
          playWalkerSounds(state, this.map, context.effects, context.settings);
          processQueue(state);
        }
        if (count > 0) {
          // The animation frames read the building gating again after the ticks; the view is drawn again.
          this.map.advanceAnimation();
          this.redraw();
        }
      }
      flashed = false;
      this.redraw.hailFrame(now);
      // Every input frame of the city window posts the due mission messages of a tutorial (CityIngameDispatch calls
      // TutorialUpdateMissionMessages); the build menu window, the overlay menu and the dialogs are other windows.
      if (!windowOpening && !document.querySelector("dialog[open], .city-build-popup, .city-overlay-menu")) {
        const posted = state.cityMessages?.nextSequence;
        updateTutorialMissionMessages(state);
        if (state.cityMessages?.nextSequence !== posted) processQueue(state);
      }
      // A tutorial flag set in play changes the build menu at once: the sidebar buttons follow it, and a button whose
      // menu gained items starts its new-items animation (TutorialSetFlag: SidebarUpdateBuildButtons and
      // TutorialMenuCountsCompare, which marks only the expanded buttons).
      const tutorialKey = (state.tutorialFlags ?? []).join(",");
      if (tutorialKey !== shownTutorialFlags) {
        shownTutorialFlags = tutorialKey;
        this.chrome.setBuildEnabled(sidebarCategoryEnabled(buildMenu));
        const counts = buildItemCounts();
        this.chrome.flashBuild(SIDEBAR_CATEGORY_ORDER.filter((_, index) => shownItemCounts[index] < counts[index]));
        shownItemCounts = counts;
      }
      this.chrome.drawWarnings(state, Boolean(construction.legion || construction.ship));
      // The top bar, the mission status and the sidebar buttons are drawn every frame (WindowsCityUiDrawForeground).
      this.chrome.follow();
      // Sound effects of the ticks and of the player's actions (a demolition plays at once, also while paused).
      requestPreviewSound(construction.painted, state);
      playEffectSounds(state, context.effects, context.settings);
      // The cursor block of the game frame (GameFrameUpdateCursor): an open dialog stands for another window.
      const legion = construction.legion;
      const pointer = construction.pointerTile;
      const shipCursor = construction.ship && !document.querySelector("dialog[open]")
        ? shipCursorSelector(state, construction.ship, pointer) : undefined;
      // A ship window that selects no cursor keeps the one shown (the native returns before CursorSelect).
      if (shipCursor !== undefined) {
        if (shipCursor !== null) construction.cursor = shipCursor;
      } else construction.cursor = frameCursorSelector({
        window: document.querySelector("dialog[open]") ? CursorWindow.other
          : legion ? (legion.mode === LegionCommandMode.fort ? CursorWindow.fortLegionCommand : CursorWindow.legionCommand)
            : CursorWindow.city,
        formation: legion ? state.formations?.[legion.formationId] : null,
        fighterId: legion && pointer ? fighterAtTile(state, pointer.x, pointer.y) : 0,
        tool: construction.type,
      });
      selectCursor(construction.cursor);
      // Building animations and the water run on the millisecond clock of every frame, whatever the game speed and the
      // pause (GameFrameLive, CityRender). A window over the city keeps the picture of the city it opened on: the native
      // draws the city under a window only when the window asks for its background again (ScreenBackgroundDispatch).
      if (!document.querySelector("dialog[open]") && this.map.advanceFrame(now)) this.redraw({ minimap: false });
      requestAnimationFrame(step);
    };
    requestAnimationFrame(step);
  },

  /**
   * Points the running city at the reloaded models of the selected difficulty and copies the enemy rows again (native
   * WindowsAdjustDifficulty after its model loads: SceneInitializeEnemyProperties).
   * @returns {Promise<void>}
   */
  async applyDifficultyModels() {
    const { context } = this;
    if (!context?.state) return;
    refreshDifficultyModels(context.state, context.models);
    await loadEnemyLibrary(context, context.state.enemyKind ?? 0, loadSpriteLibrarySlot);
  },

  /**
   * Reloads the models of the selected difficulty, then applies them to the city; the steps run in order.
   * @returns {Promise<void>}
   */
  reloadDifficulty() {
    this.difficultyReload = (this.difficultyReload ?? Promise.resolve())
      .then(() => reloadDifficultyModels(this.context))
      .then(() => this.applyDifficultyModels())
      .catch((error) => console.error("Difficulty models unavailable", error));
    return this.difficultyReload;
  },

  /** Stops watching the canvas size and the page events of the interface. */
  unmount() {
    // The next game finds what this one leaves in the cells no new game clears (programState.js).
    if (this.context?.state && this.map?.terrain) {
      keepProgramCells(this.context, { parsed: this.context.game?.parsed, state: this.context.state, grids: this.map });
    }
    this.controller?.abort();
    this.context?.ambient?.stop();
    selectCursor(CursorSelector.normal);
    this.minimap?.dispose();
    this.map?.dispose();
  },
};
