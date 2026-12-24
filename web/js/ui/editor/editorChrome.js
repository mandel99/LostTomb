/**
 * Interface around the map of the editor: the top bar with the editor menus, and the sidebar with the minimap, the tools
 * and the lines about the map (native game/ui/CityTopbar.c, SidebarBackground.c, SidebarContent.c and
 * UiEditorStatusDrawLive of FileMenuDrawLive.c). It is built from the parts of the city interface.
 */
import { el, place } from "../dom.js";
import { tagImageUrl } from "../uiTextures.js";
import { GameFont } from "../gameFont.js";
import { compassPart, headerFill, openDropdown, sprite, spriteButton } from "../city/cityChrome.js";
import { createWarningStrips } from "../city/warningStrip.js";
import { EditorAction } from "../../sim/editor/editorIds.js";
import { mapField, mapPoint, mapPoints } from "../../sim/editor/editorState.js";

/** Image groups of the interface and the pictures used from them. */
const ImageGroup = Object.freeze({ EditorSidebar: 22, Header: 390, Compass: 379, Tools: 406, Predators: 712 });
const HEADER_PICTURE = 8;
const EDGE_PICTURE = 2;
const EXTENSION_PICTURE = 2;
/** Layout of the original at 1024 pixels: the sidebar column and its parts. */
const LAYOUT_WIDTH = 1024;
const SIDEBAR_WIDTH = 186;
const HEADER_WIDTH = 1000;
const RIGHT_EDGE_X = 162;
const SIDEBAR_TOP = 24;
const EXTENSION_TOP = 480;
/** Width of the screen as a share left of the compass: the screen less a fifth of it. */
const COMPASS = Object.freeze({ share: 80, y: 0, width: 36, height: 21 });
/** Name of the map in the top bar and the offsets of the menu titles, 3 pixels above the native text positions. */
const MAP_NAME = Object.freeze({ x: 260, y: 1 });
const MENU = Object.freeze({ left: 10, top: 3, spacing: 16, textY: 2 });
const BLOCK = 16;
/** Text drop of the word pictures below the native position. */
const TEXT_DROP = 3;

/** Editor menus: text group, and rows of text entry and action. */
export const EDITOR_MENUS = Object.freeze([
  { group: 7, rows: [[1, "newMap"], [2, "loadMap"], [3, "saveMap"], [4, "exit"]] },
  { group: 2, rows: [[1, "display"], [2, "sound"], [3, "speed"], [11, "gameOptions"]] },
  { group: 3, rows: [[1, "help"], [2, "tooltips"], [8, "guide"]] },
  { group: 10, rows: [[1, "clearPredators"], [2, "clearFishing"], [3, "clearInvasions"], [4, "clearLandings"], [5, "clearPrey"], [10, "refreshMap"]] },
]);

/** The two command buttons: x, y, their caption, and the caption position in the sidebar. */
const COMMANDS = Object.freeze([
  { action: "empireEditor", x: 7, y: 123, text: [44, 132], textX: 11 },
  { action: "mapSettings", x: 84, y: 123, text: [2, 0], textX: 94 },
]);
const COMMAND = Object.freeze({ width: 71, height: 23, offset: 45, textY: 152 });
/** Tool buttons: x, y, picture offset, action; the brush size opens its menu without staying pressed. */
const TOOL = Object.freeze({ width: 39, height: 26 });
const TOOL_BUTTONS = Object.freeze([
  [13, 267, 0, EditorAction.Clear], [63, 267, 3, EditorAction.Trees], [113, 267, 6, EditorAction.Water],
  [13, 303, 18, EditorAction.Meadow], [63, 303, 30, EditorAction.Road], [113, 303, 15, EditorAction.Rock],
  [13, 339, 33, EditorAction.River], [63, 339, 39, EditorAction.InvasionPoint], [113, 339, 42, EditorAction.EntryExit],
  [13, 375, 27, EditorAction.FishingPoint], [63, 375, 24, EditorAction.BrushSize], [113, 375, 0, EditorAction.Predators],
]);
/** Text group of the tool names. */
const TOOL_NAMES = 49;

/** Minimap area and the lines around it (SidebarDrawMinimap): dark above and left, light on the right. */
const MINIMAP = Object.freeze({ x: 8, y: 36, width: 146, height: 111 });
const MINIMAP_FRAME = Object.freeze({ dark: "rgb(66, 65, 66)", light: "rgb(198, 194, 198)" });

/** Lines about the map: position, black area, colours (RGB565) and text groups. */
const STATUS = Object.freeze({ x: 10, areaX: 8, areaY: 175, width: 145, height: 111 });
const StatusColour = Object.freeze({ Text: 64193, Unused: 16904, Set: 2016, Missing: 63488 });
const StatusText = Object.freeze({ Tools: 49, Brushes: 48, Animals: 64, Points: 44 });
/** Actions that use the brush size. */
const BRUSH_ACTIONS = new Set([
  EditorAction.Clear, EditorAction.Trees, EditorAction.Water, EditorAction.Shrub, EditorAction.Rock, EditorAction.Meadow,
  EditorAction.RaiseLand, EditorAction.LowerLand, EditorAction.Floodplain, EditorAction.Dune, EditorAction.MonumentRock,
]);

/** Type of an earthquake event of the scenario. */
const EARTHQUAKE_EVENT = 3;

/** Tops of the tool menu by its number of rows, its row grid and its text width (buildPopupSizes). */
const POPUP_TOPS = Object.freeze([
  44, 322, 306, 274, 258, 226, 210, 178, 162, 130, 114, 82, 66, 34, 18, -14, -30, -46, -62, -78, -78, -94, -94,
  -110, -110, 162, 162, 162, 162, 162, 162,
]);
const POPUP = Object.freeze({ rowTop: 110, rowStep: 24, textWidth: 176, extraColumns: 7 });
/** Strips of the brush, point and animal menus: 10 columns wide, 10 pixels left of the sidebar. */
const BRUSH_STRIP = Object.freeze({ width: 160, edge: 10, textIn: 0 });
/** Text group of the building names, which name the rock tools; the widest name sets the strip of that menu. */
const BUILDING_NAMES = 28;

/**
 * Counts the earthquakes among the scenario events (native ScenarioCountEarthquakeEvents).
 * @param {{events: {count: number, events: Object[]}}} scenario live scenario of the editor
 * @returns {number} the count
 */
function earthquakesOf({ events }) {
  return events.events.slice(0, events.count).filter((event) => event.type === EARTHQUAKE_EVENT).length;
}

/**
 * Lines of the sidebar about the tool and the map (native UiEditorStatusDrawLive).
 * @param {Object} state city state of the editor
 * @param {Object} cells editor tool cells
 * @param {number} earthquakes earthquake events of the scenario
 * @returns {Array<{y: number, group: number, entry: number, colour: number, number?: number}>} the lines
 */
export function statusLines(state, cells, earthquakes) {
  const section = state.scenarioMetadata;
  const climate = mapField(section, "climate");
  const placed = (name) => {
    const { x, y } = mapPoint(section, name);
    return x !== -1 && y !== -1;
  };
  const animals = mapField(section, "predatorVariant") === 1 ? climate + 102 : climate === 2 ? 83 : climate === 1 ? 82 : 84;
  const lines = [
    { y: 177, group: StatusText.Tools, entry: cells.category, colour: StatusColour.Text },
    { y: 193, group: StatusText.Brushes, entry: cells.brushSize, colour: BRUSH_ACTIONS.has(cells.category) ? StatusColour.Text : StatusColour.Unused },
    { y: 209, group: StatusText.Animals, entry: animals, colour: StatusColour.Text },
  ];
  const point = (y, set, entry, missing) => lines.push({
    y, group: StatusText.Points, entry: set ? entry : missing, colour: set ? StatusColour.Set : StatusColour.Missing,
  });
  if (earthquakes > 0) point(211, placed("earthquake"), 58, 57);
  point(225, placed("landEntry"), 224, 59);
  point(239, placed("landExit"), 225, 61);
  const invasions = mapPoints(section, "invasion").filter(({ x, y }) => x !== -1 && y !== -1).length;
  if (invasions > 1) lines.push({ y: 253, group: StatusText.Points, entry: 65, colour: StatusColour.Set, number: invasions });
  else point(253, invasions === 1, 64, 63);
  const entry = placed("riverEntry");
  const exit = placed("riverExit");
  point(267, entry && exit, 67, entry || exit ? 226 : 66);
  return lines;
}

/**
 * Builds the interface of the editor into `root` around the map.
 * @param {HTMLElement} root section of the editor screen
 * @param {object} context game context with the texts, fonts and images
 * @param {HTMLElement} map element of the map
 * @param {{signal: AbortSignal, run: (action: string, parameter?: number) => unknown, mapName: () => string,
 *   state: Object, cells: Object, scenario: Object}} editor the running editor
 * @returns {Promise<Object>} update, drawWarnings, openPopup, closePopup, popupOpen, menuOpen, setPreview and the minimap canvas
 */
export async function buildEditorChrome(root, context, map, editor) {
  const { texts, fonts } = context;
  const { signal, run } = editor;

  // Top bar: the header picture, the four menus, the map name and the compass.
  const menus = el("nav", { class: "city-menus", "aria-label": "Mission editor" });
  let openMenu = null;
  const menuBlocks = await Promise.all(EDITOR_MENUS.map(async (menu) => {
    const widths = await Promise.all(texts.group(menu.group).slice(1).map((entry) => fonts.centringWidth(entry, GameFont.Black)));
    return Math.trunc(Math.max(1, ...widths) / BLOCK) + 2;
  }));
  await fonts.prepare([GameFont.Black, GameFont.Red]);
  /**
   * Closes the open dropdown.
   * @returns {void}
   */
  const closeMenu = () => {
    openMenu?.list.remove();
    openMenu?.title.removeAttribute("aria-expanded");
    openMenu = null;
  };
  EDITOR_MENUS.forEach((menu, index) => {
    const title = el("button", { type: "button", class: "city-menu-title", "data-font": "Black", "aria-haspopup": "menu" }, texts.get(menu.group, 0));
    title.addEventListener("click", (event) => {
      event.stopPropagation();
      const wasOpen = openMenu?.title === title;
      closeMenu();
      if (wasOpen) return;
      const list = openDropdown(context, menu, title, run, closeMenu, menuBlocks[index]);
      menus.append(list);
      title.setAttribute("aria-expanded", "true");
      openMenu = { title, list };
    });
    title.addEventListener("pointerenter", (event) => event.pointerType === "mouse" && openMenu && openMenu.title !== title && title.click());
    menus.append(title);
  });

  const mapName = el("span", { "data-font": "Black" });
  mapName.style.cssText = `position: absolute; left: calc(${MAP_NAME.x} * var(--px) * 1px); top: calc(${MAP_NAME.y} * var(--px) * 1px); white-space: nowrap;`;
  const topbar = el("header", { class: "city-topbar" }, menus, mapName);
  const header = await tagImageUrl(context, ImageGroup.Header, HEADER_PICTURE);
  if (header) {
    const edge = await tagImageUrl(context, ImageGroup.Header, EDGE_PICTURE);
    topbar.style.backgroundImage = `url("${edge}"), url("${header}"), url("${await headerFill(header)}")`;
    topbar.style.setProperty("--header-right", LAYOUT_WIDTH - HEADER_WIDTH);
  }
  const compass = await spriteButton(context, ImageGroup.Compass, 0, "", (event) => run("rotate", compassPart(compass, event.clientX)));
  compass.classList.add("city-compass");
  compass.style.left = `${COMPASS.share}%`;
  compass.style.top = `calc(${COMPASS.y} * var(--px) * 1px)`;
  compass.style.width = `calc(${COMPASS.width} * var(--px) * 1px)`;
  compass.style.height = `calc(${COMPASS.height} * var(--px) * 1px)`;
  topbar.append(compass);
  topbar.style.setProperty("--menu-left", MENU.left);
  topbar.style.setProperty("--menu-top", MENU.top);
  topbar.style.setProperty("--menu-spacing", MENU.spacing);
  topbar.style.setProperty("--text-y", MENU.textY);

  // Sidebar: its pictures, the two commands with their captions, the tools, the minimap and the lines.
  const radio = [];
  const commandButtons = COMMANDS.map(async ({ action, x, y, text, textX }) => {
    const node = await spriteButton(context, ImageGroup.Tools, COMMAND.offset, texts.get(...text), () => run(action));
    node.dataset.action = action;
    node.append(place(el("span", { "data-font": "Black", class: "city-caption" }, texts.get(...text)), textX - x, COMMAND.textY - SIDEBAR_TOP - y - TEXT_DROP));
    return place(node, x, SIDEBAR_TOP + y, COMMAND.width, COMMAND.height);
  });
  const toolButtons = TOOL_BUTTONS.map(async ([x, y, offset, action]) => {
    const group = action === EditorAction.Predators ? ImageGroup.Predators : ImageGroup.Tools;
    const node = await spriteButton(context, group, offset, texts.get(TOOL_NAMES, action), () => run("tool", action), undefined,
      action === EditorAction.BrushSize ? null : radio);
    node.dataset.tool = action;
    return place(node, x, SIDEBAR_TOP + y, TOOL.width, TOOL.height);
  });
  const minimap = place(el("canvas", { class: "city-minimap", width: MINIMAP.width, height: MINIMAP.height }), MINIMAP.x, MINIMAP.y, MINIMAP.width, MINIMAP.height);
  const minimapFrame = [
    [MINIMAP.x - 1, MINIMAP.y - 1, MINIMAP.width + 1, 1, MINIMAP_FRAME.dark], [MINIMAP.x - 1, MINIMAP.y, 1, MINIMAP.height + 1, MINIMAP_FRAME.dark],
    [MINIMAP.x + MINIMAP.width - 1, MINIMAP.y, 1, MINIMAP.height + 1, MINIMAP_FRAME.light],
  ].map(([x, y, width, height, colour]) => {
    const line = place(el("div", {}), x, y, width, height);
    line.style.background = colour;
    return line;
  });
  const statusArea = place(el("div", { class: "editor-status" }), STATUS.areaX, STATUS.areaY, STATUS.width, STATUS.height);
  statusArea.style.background = "black";
  statusArea.style.overflow = "hidden";
  const parts = await Promise.all([
    sprite(context, ImageGroup.EditorSidebar, 0, 0, SIDEBAR_TOP),
    sprite(context, ImageGroup.EditorSidebar, EXTENSION_PICTURE, 0, EXTENSION_TOP),
    ...commandButtons, ...toolButtons,
  ]);
  const edgeStrip = await sprite(context, ImageGroup.Header, EDGE_PICTURE, RIGHT_EDGE_X, 0);
  edgeStrip.classList.add("city-edge");
  const frame = el("div", { class: "city-sidebar-frame" }, el("div", { class: "city-sidebar-expanded" }, ...parts, statusArea, minimap, ...minimapFrame), edgeStrip);
  frame.style.setProperty("--w", SIDEBAR_WIDTH);
  const sidebar = el("aside", { class: "city-sidebar" }, frame);
  root.classList.add("city-screen");
  root.style.setProperty("--sidebar-w", SIDEBAR_WIDTH);
  root.style.setProperty("--map-sidebar", SIDEBAR_WIDTH);
  root.replaceChildren(map, topbar, sidebar);
  const warnings = await createWarningStrips(context, root);
  const tools = parts.filter((part) => part.dataset?.tool !== undefined);
  const buttons = parts.filter((part) => part.matches("button"));

  /** Key of the lines shown now, to draw them again only after a change. */
  let shownLines = "";
  /**
   * Shows the current map name and the lines about the tool and the map.
   * @returns {void}
   */
  const update = () => {
    if (mapName.dataset.name !== editor.mapName()) {
      mapName.dataset.name = editor.mapName();
      mapName.textContent = editor.mapName();
    }
    const lines = statusLines(editor.state, editor.cells, earthquakesOf(editor.scenario));
    const key = JSON.stringify(lines);
    if (key === shownLines) return;
    shownLines = key;
    statusArea.replaceChildren(...lines.map(({ y, group, entry, colour, number }) => {
      const text = texts.get(group, entry);
      const line = el("span", { "data-font": "Small", "data-colour": String(colour) }, number === undefined ? text : ` ${number} ${text}`);
      line.style.whiteSpace = "nowrap";
      return place(line, STATUS.x - STATUS.areaX, y - STATUS.areaY - TEXT_DROP);
    }));
  };

  let widestName = 1;
  for (const name of texts.group(BUILDING_NAMES).slice(1)) widestName = Math.max(widestName, await fonts.centringWidth(name, GameFont.Black));
  const nameStrip = (Math.ceil(widestName / BLOCK) + POPUP.extraColumns) * BLOCK;
  let popup = null;
  /**
   * Closes the tool menu.
   * @returns {void}
   */
  const closePopup = () => {
    popup?.remove();
    popup = null;
  };
  /**
   * Opens a tool menu beside the sidebar (native CityBuildPopupDrawForeground).
   * @param {Array<{row: number, text: [number, number]}>} rows menu rows
   * @param {(selection: number) => void} choose receives the chosen row, counted from 1
   * @param {number} count items of the menu, which set its top
   * @returns {void}
   */
  const openPopup = (rows, choose, count) => {
    closePopup();
    if (rows.length === 0) return;
    const named = rows[0].text[0] === BUILDING_NAMES;
    popup = el("div", { class: "city-build-popup", role: "menu" }, rows.map((row) => {
      const name = el("span", { "data-font": "Black", class: "centred popup-name" }, texts.get(...row.text));
      name.style.setProperty("--w", named ? POPUP.textWidth : BRUSH_STRIP.width);
      if (!named) name.style.gridColumn = "1 / -1";
      const item = el("button", { type: "button", role: "menuitem" }, name);
      item.style.gridRow = String(row.row + 1);
      item.addEventListener("pointerenter", () => (name.dataset.font = "Green"));
      item.addEventListener("pointerleave", () => (name.dataset.font = "Black"));
      item.addEventListener("click", (event) => {
        event.stopPropagation();
        closePopup();
        choose(row.row + 1);
      });
      return item;
    }));
    popup.style.setProperty("--top", POPUP_TOPS[Math.min(count, POPUP_TOPS.length - 1)] + POPUP.rowTop);
    popup.style.setProperty("--step", POPUP.rowStep);
    popup.style.setProperty("--strip", named ? nameStrip : BRUSH_STRIP.width);
    if (!named) {
      popup.style.setProperty("--edge", BRUSH_STRIP.edge);
      popup.style.setProperty("--text-in", BRUSH_STRIP.textIn);
    }
    root.append(popup);
  };

  // A press outside an open dropdown closes it. An open tool menu leaves only its rows and the sidebar buttons live; a right
  // press closes it, as does a touch outside it.
  addEventListener("pointerdown", (event) => {
    const inMenu = openMenu && !menus.contains(event.target);
    const right = event.button === 2;
    const live = popup && (popup.contains(event.target) || buttons.some((node) => node.contains(event.target)));
    const inPopup = popup && (right || !live);
    if (!inMenu && !inPopup) return;
    if (inMenu) closeMenu();
    if (inPopup && (right || event.pointerType === "touch")) closePopup();
    event.stopImmediatePropagation();
    event.preventDefault();
    const follower = right ? "contextmenu" : "click";
    const swallow = (next) => {
      next.stopPropagation();
      next.preventDefault();
    };
    addEventListener(follower, swallow, { capture: true, once: true });
    setTimeout(() => removeEventListener(follower, swallow, { capture: true }), 600);
  }, { capture: true, signal });
  addEventListener("contextmenu", (event) => {
    if (!openMenu) return;
    event.preventDefault();
    closeMenu();
  }, { capture: true, signal });

  update();
  return {
    minimap, update, openPopup, closePopup,
    popupOpen: () => popup !== null,
    menuOpen: () => openMenu !== null,
    /**
     * While the map settings show, only the two commands answer (the tool table is cut to its first two buttons).
     * @param {boolean} on whether the map settings show
     * @returns {void}
     */
    setPreview: (on) => tools.forEach((node) => (node.inert = on)),
    /**
     * Draws a frame of the warnings.
     * @returns {void}
     */
    drawWarnings: () => warnings.draw(editor.state, {
      city: openMenu === null && popup === null && document.querySelector("dialog[open]") === null, paused: false, hint: false,
      now: editor.state.hostClock?.milliseconds?.() ?? 0,
    }),
  };
}
