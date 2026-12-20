/**
 * The building info window (BuildingInfoLive.c, BuildingInfoPanels.c and the per-kind info files). The window is
 * 29 blocks wide and as high as its page needs (windowHeightBlocks); the page for the building kind draws its
 * contents over the outer panel. Help and close buttons sit at the top right; right-click, Escape and the close
 * button close the window.
 */
import { nativeWindow } from "../dialogs.js";
import { BuildingKind, buildingKind, windowHeightBlocks } from "./buildingKinds.js";
import { WIDTH, windowButton } from "./buildingInfoPage.js";
import { housePage } from "./pages/housePage.js";
import { servicePage } from "./pages/servicePage.js";
import { industryPage } from "./pages/industryPage.js";
import { storagePage, storedRows, storageHeightBlocks } from "./pages/storagePage.js";
import { monumentsPage } from "./pages/monumentsPage.js";
import { genericPage } from "./pages/genericPage.js";

/** Page of each building kind; each is `async (context, view) => nodes`. */
const PAGES = Object.freeze({
  [BuildingKind.House]: housePage,
  [BuildingKind.Service]: servicePage,
  [BuildingKind.Industry]: industryPage,
  [BuildingKind.Storage]: storagePage,
  [BuildingKind.Monument]: monumentsPage,
  [BuildingKind.Generic]: genericPage,
});

/** Window button size and the top-right placement of the help and close buttons. */
const BUTTON_SIZE = 20;
const BUTTON_Y = 4;
const CLOSE_X = WIDTH - BUTTON_SIZE - 4;
const HELP_X = CLOSE_X - BUTTON_SIZE - 4;

/** Key that closes the window (the rest of the keys go to the game). */
const ESCAPE_KEY = "Escape";

/**
 * Laborers a building type employs, from the building model rows the host supplies (labor config of the
 * building model); 0 when the host has no model.
 * @param {object} context game context
 * @param {number} type BuildingType value
 * @returns {number} laborers
 */
export function laborersOf(context, type) {
  return context.models?.building?.buildings?.[type]?.laborers ?? 0;
}

/**
 * Opens the building info window for a building. `data` is `{ state, info, parsed }` as for the advisor window.
 * Resolves when the window closes; resolves at once with null when there is no such building.
 * @param {object} context game context (texts, imageTags, sprites, models, optional showHelp(helpId))
 * @param {{state: object, info?: object, parsed?: object}} data city state, scenario info and parsed save
 * @param {number} buildingId index of the building in state.buildings
 * @returns {Promise<void|null>} resolves when the window is closed
 */
export async function openBuildingInfo(context, data, buildingId) {
  const building = data?.state?.buildings?.[buildingId];
  if (!building) return null;
  const type = building.buildingType;
  const kind = buildingKind(type);
  const view = {
    building, buildingId, type, state: data.state, info: data.info, parsed: data.parsed,
    laborers: laborersOf(context, type),
    cityPopulation: data.state.city?.population ?? 0,
    allocated: false,
    helpId: null,
    heightBlocks: windowHeightBlocks(type),
  };
  if (kind === BuildingKind.Storage) view.heightBlocks = storageHeightBlocks(storedRows(building).length);
  const nodes = await PAGES[kind](context, view);
  let close = null;
  const onKey = (event) => {
    if (event.key !== ESCAPE_KEY) return;
    event.preventDefault();
    close?.();
  };
  document.addEventListener("keydown", onKey, true);
  try {
    await nativeWindow((_again, done) => {
      close = done;
      const help = windowButton(HELP_X, BUTTON_Y, "Help", "?", () => context.showHelp?.(view.helpId));
      const closeButton = windowButton(CLOSE_X, BUTTON_Y, "Close", "X", () => done(true));
      return [...nodes, help, closeButton];
    }, null, "city-window building-info-window");
    return undefined;
  } finally {
    document.removeEventListener("keydown", onKey, true);
  }
}
