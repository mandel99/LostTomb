/**
 * Hover tooltips of the city interface (game/ui/TooltipHoverLive.c, TooltipOverlayLive.c, ActiveTooltipLive.c).
 * One controller watches the mouse: each frame it finds the control under the pointer from the `data-tip-*`
 * attributes of the interface (the focus cells the original's input code fills), runs the hover rules and the
 * overlay rules, and shows the panel they ask for. Only a mouse hovers; a touch has no pointer to rest, as in the
 * original, which only reads the mouse position.
 *
 * Attributes on controls: data-tip-image (image button focus id), data-tip-focus (generic button focus),
 * data-tip-arrow (arrow focus), data-tip-menu (menu bar title 1 to 4), data-tip-top-info (funds, population, date
 * 1 to 3), data-tip-navigation (minimap). A window is `.city-screen` (the city) or a dialog with a known class
 * (`advisors-window`).
 */
import { TooltipKind, TooltipWindow, createHoverMemory, resolveHover } from "./hoverRules.js";
import { resolveOverlayTooltip } from "./overlayRules.js";
import { advisorArrowFocus, advisorFocus } from "./advisorRows.js";
import { luxuryPanelText, mapFlagOnTile, walkerGoodsEntry } from "./goodsText.js";
import { luxuryPanelWidth, walkerPanelWidth } from "./panelLayout.js";
import { GameFont } from "../gameFont.js";
import { ensureTileChain } from "../../sim/tileChain.js";
import { countLuxuryKinds } from "../../sim/luxuryKinds.js";
import { firstVisibleRow } from "../advisors/pages/tradePage.js";
import { createTooltipLayer } from "./tooltipLayer.js";
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { OVERLAYS } from "../../render/overlays.js";

/** Selectors of the open menus that make the original leave the city window (the top menu and build popups). */
const MENU_SELECTOR = ".city-dropdown, .city-build-popup, .city-overlay-menu, .city-overlay-sub";
/** The text group of the hover tooltips (ImageTooltip text ids). */
const TOOLTIP_TEXT_GROUP = 68;
/** Top-bar figure hover box: rows between 3 and 18, 128 pixels wide (TopMenuHoverIndex). */
const TOP_INFO_TOP = 3;
const TOP_INFO_BOTTOM = 18;
const TOP_INFO_WIDTH = 128;
/** Dialog classes and the native window each one stands for (the classes are set by the window code). */
const DIALOG_WINDOWS = Object.freeze([
  ["advisors-window", TooltipWindow.Advisors], ["festival-window", TooltipWindow.Festival],
  ["building-info-window", TooltipWindow.BuildingInfo], ["messages-window", TooltipWindow.MessageList],
  ["empire-window", TooltipWindow.WorldMap],
]);
/** Popups drawn inside a window that count as windows of their own for the hover rules (data-tip-popup values). */
const POPUP_WINDOWS = Object.freeze({ laborPriority: TooltipWindow.LaborPriority, resourceSettings: TooltipWindow.ResourceSettings });
/** Text group of the resource names, whose entry names the resource of an empire trade hover (TextSelect 23). */
const RESOURCE_TEXT_GROUP = 23;
/** Luxury goods resource and the text entry its bought side shows (ActiveTooltipLive: 38). */
const EMPIRE_LUXURY_GOODS = 19;
const EMPIRE_LUXURY_BOUGHT_ENTRY = 38;
/** Text entry of the luxury goods a city sells, by the city's name id (empireLuxuryGoodsText, the text field). */
const EMPIRE_LUXURY_TEXT = Object.freeze([
  38, 38, 40, 38, 38, 38, 38, 42, 38, 44, 38, 46, 48, 50, 46, 38, 38, 38, 44, 38, 38, 46, 38, 44, 42, 38, 48, 40, 38, 38,
  38, 40, 38, 38, 38, 38, 46, 42, 38, 38, 38, 38, 38, 44, 46, 42, 52, 38, 52, 38, 46, 38, 52, 40, 46, 38, 38, 48, 40, 38,
  38, 44, 38, 38, 40,
]);
/** Trade advisor id, luxury goods resource, the trade statuses that list luxury kinds and the rows the list shows. */
const ADVISOR_TRADE = 6;
const LUXURY_GOODS = 19;
const LUXURY_STATUSES = Object.freeze([1, 3]);
const TRADE_VISIBLE_ROWS = 15;
/** Terrain flag of a road tile (TerrainFlags.h). */
const TERRAIN_ROAD = 64;

/** Number of a data attribute on the element or its ancestors, or 0. */
function focusOf(element, name) {
  const holder = element.closest(`[data-tip-${name}]`);
  return holder ? Number(holder.dataset[`tip${name.replace(/(^|-)(\w)/g, (_, __, letter) => letter.toUpperCase())}`]) || 0 : 0;
}

/**
 * Screen pixels per game pixel of the city interface (the --city-px of the root).
 * @returns {number} the scale
 */
function cityScale() {
  return Number.parseFloat(getComputedStyle(document.documentElement).getPropertyValue("--city-px")) || 1;
}

/**
 * Creates the tooltip controller and starts watching the mouse.
 * @param {object} context shared context (texts, fonts, settings)
 * @returns {{attachCity: Function, detachCity: Function}} controller with the city map hooks
 */
export function installTooltips(context) {
  if (context.tooltips) return context.tooltips;
  const memory = createHoverMemory();
  const layer = createTooltipLayer(context);
  const pointer = { x: 0, y: 0, active: false, rightDown: false };
  let city = null;
  let frame = 0;
  /** Widths of the drawn goods texts of the map flags, by text; a text is measured on its first hover. */
  const goodsWidths = new Map();

  /** Native window of the element under the pointer: its name and the frame element that places it. */
  const windowOf = (target) => {
    if (document.querySelector(MENU_SELECTOR)) return null;
    const dialog = target.closest("dialog");
    if (dialog) {
      for (const popup of dialog.querySelectorAll("[data-tip-popup]")) {
        const name = POPUP_WINDOWS[popup.dataset.tipPopup];
        if (name) return { name, dialog };
      }
      for (const [className, name] of DIALOG_WINDOWS) if (dialog.classList.contains(className)) return { name, dialog };
      return null;
    }
    if (document.querySelector("dialog[open]")) return null;
    return target.closest(".city-screen") ? { name: TooltipWindow.City } : null;
  };

  /** Map tile (grid offset and tile) under the pointer when it is over the city map, else null. */
  const tileUnder = (target, scale) => {
    if (!city || !target.closest(".map-canvas")) return null;
    const rect = city.canvas.getBoundingClientRect();
    // The map counts its pixels by its own zoom on top of the interface scale.
    const mapScale = scale * (city.renderer.zoom ?? 1);
    const tile = city.renderer.tileAt((pointer.x - rect.left) / mapScale, (pointer.y - rect.top) / mapScale);
    return tile ? { ...tile, offset: tile.y * MAP_SIDE + tile.x } : null;
  };

  /**
   * Top-bar figure under the pointer (TopMenuHoverIndex): the 128 pixels right of each figure's left edge, between
   * pixel rows 3 and 18; a later figure wins where they overlap.
   */
  const topInfoFocus = (mouseX, mouseY, scale) => {
    if (mouseY <= TOP_INFO_TOP || mouseY >= TOP_INFO_BOTTOM) return 0;
    let hovered = 0;
    for (const element of document.querySelectorAll("[data-tip-top-info]")) {
      const edge = element.getBoundingClientRect().left / scale;
      if (mouseX > edge && mouseX < edge + TOP_INFO_WIDTH) hovered = Math.max(hovered, Number(element.dataset.tipTopInfo));
    }
    return hovered;
  };

  /** The map flag of the editor under the pointer, as the last hover read it, or null. */
  let hoveredFlag = null;
  /** Panel of the goods text of the hovered map flag (TooltipDrawWalkerGoods), or null until its text is measured. */
  const flagPanel = () => {
    const { group, entry } = walkerGoodsEntry(hoveredFlag.resourceId);
    const text = context.texts.get(group, entry);
    if (!goodsWidths.has(text)) {
      goodsWidths.set(text, null);
      context.fonts.centringWidth(text, GameFont.Small).then((width) => goodsWidths.set(text, width));
    }
    const width = goodsWidths.get(text);
    return width === null ? null : { kind: TooltipKind.WalkerGoods, text, width: walkerPanelWidth(width) };
  };

  /** Inputs of the hover rules for the city window. */
  const cityInput = (target, tile, mouseX, mouseY, scale) => {
    const base = {
      imageFocus: focusOf(target, "image"), menuFocus: focusOf(target, "menu"), topInfoFocus: topInfoFocus(mouseX, mouseY, scale),
      navigationHover: focusOf(target, "navigation"), cityPanelMode: target.closest(".city-screen.sidebar-collapsed") ? 1 : 0, scenarioMode: 0,
    };
    if (city?.state.editorActive === 1) {
      const heads = ensureTileChain(city.state)?.gridHeads;
      hoveredFlag = tile ? mapFlagOnTile(city.state.walkers, heads?.[tile.offset] ?? 0) : null;
      return { ...base, flood: { suppressed: 1 }, tile: { walkerTypes: hoveredFlag ? [hoveredFlag.type] : [] } };
    }
    if (!city || !tile) return { ...base, tile: { id: 0 } };
    const raw = city.renderer.buildingIds?.[tile.offset] ?? 0;
    return {
      ...base,
      tile: {
        id: tile.offset + 1, overlay: city.overlay(), isRoad: Boolean((city.renderer.terrain?.[tile.offset] ?? 0) & TERRAIN_ROAD),
        buildingId: raw, buildingType: city.state.buildings[raw]?.buildingType, walkerTypes: [],
      },
    };
  };

  /**
   * Trade list as the last draw left it: the number of resources and the visible row of the luxury goods when it
   * lists several kinds (ResourceListDrawLive fills the marker row only for that row; the price view leaves it empty).
   */
  const tradePageState = () => {
    const record = city?.state;
    const ids = record?.resourceIds ?? [];
    let luxuryRow = null;
    const status = record?.city?.tradeStatus?.[LUXURY_GOODS] ?? 0;
    if ((record?.city?.resourceListFilter ?? 0) === 0 && LUXURY_STATUSES.includes(status) && countLuxuryKinds(record).total > 1) {
      const start = firstVisibleRow(record.city.resourceScroll ?? 1, ids.length);
      for (let row = 0; row < TRADE_VISIBLE_ROWS && start - 1 + row < ids.length; row += 1) {
        if (ids[start - 1 + row] === LUXURY_GOODS) luxuryRow = row;
      }
    }
    return { listed: ids.length, luxuryRow };
  };

  /** Inputs of the hover rules for the advisor window. */
  const advisorInput = (target, win, scale) => {
    const frameElement = win.dialog.querySelector(".native-frame");
    const rect = frameElement.getBoundingClientRect();
    const holder = win.dialog.querySelector("[data-tip-advisor]");
    const advisor = Number(holder?.dataset.tipAdvisor ?? 0);
    const x = (pointer.x - rect.left) / scale;
    const y = (pointer.y - rect.top) / scale;
    return {
      advisor, imageFocus: focusOf(target, "image"), focus: advisorFocus(advisor, x, y, { trade: advisor === ADVISOR_TRADE ? tradePageState() : null }),
      arrowFocus: advisorArrowFocus(advisor, x, y), mansionPlaced: (city?.state.city?.mansionPlaced ?? 1) !== 0,
      origin: { x: rect.left / scale, y: rect.top / scale },
    };
  };

  /** Resource under the pointer in the empire window, as the last hover read it (EmpireTradeTooltipResource). */
  let worldHit = null;
  /** Inputs of the hover rules for a dialog with image buttons and generic buttons marked by data attributes. */
  const dialogInput = (target, win, scale) => {
    // The world map draws in screen coordinates, so its origin is the screen's, not the centred frame's.
    const frameElement = win.name === TooltipWindow.WorldMap ? win.dialog.querySelector(".empire-screen") : win.dialog.querySelector(".native-frame");
    const rect = frameElement.getBoundingClientRect();
    const state = city?.state ?? {};
    const holder = target.closest("[data-tip-resource]");
    worldHit = holder ? { resource: Number(holder.dataset.tipResource), bought: holder.dataset.tipBought === "1", nameId: Number(holder.dataset.tipNameId) } : null;
    return {
      imageFocus: focusOf(target, "image"), focus: focusOf(target, "focus"), arrowFocus: focusOf(target, "arrow"),
      festivalCounts: state.godConfig?.godStatus ?? [], origin: { x: rect.left / scale, y: rect.top / scale },
      worldResource: () => worldHit?.resource ?? 0,
    };
  };

  /** Text of the resource hover of the empire window: the resource's name, or the luxury goods kind the city sells. */
  const worldResourceText = () => {
    const { resource, bought, nameId } = worldHit;
    const entry = resource === EMPIRE_LUXURY_GOODS ? (bought ? EMPIRE_LUXURY_BOUGHT_ENTRY : EMPIRE_LUXURY_TEXT[nameId] ?? 0) : resource;
    return context.texts.get(RESOURCE_TEXT_GROUP, entry);
  };

  /** Runs one frame: finds the tooltip for the pointer and shows or hides the panel. */
  const tick = () => {
    frame = 0;
    if (!pointer.active) return layer.hide();
    frame = requestAnimationFrame(tick);
    const now = performance.now();
    const target = document.elementFromPoint(pointer.x, pointer.y);
    const win = target && windowOf(target);
    if (!win) {
      memory.lastMs = now;
      return layer.hide();
    }
    const scale = cityScale();
    const settings = context.settings ?? {};
    const mode = settings.tooltips ?? 2;
    const mouseX = Math.round(pointer.x / scale);
    const mouseY = Math.round(pointer.y / scale);
    let input;
    let tile = null;
    let origin = { x: 0, y: 0 };
    if (win.name === TooltipWindow.City) {
      tile = tileUnder(target, scale);
      input = cityInput(target, tile, mouseX, mouseY, scale);
    } else {
      input = win.name === TooltipWindow.Advisors ? advisorInput(target, win, scale) : dialogInput(target, win, scale);
      origin = input.origin;
    }
    const result = resolveHover({ ...input, mode, nowMs: now, window: win.name }, memory);
    let spec = null;
    if (result?.kind === TooltipKind.Luxury) {
      const kinds = countLuxuryKinds(city?.state ?? {});
      const names = luxuryPanelText(kinds.counts, (group, entry) => context.texts.get(group, entry));
      spec = { kind: TooltipKind.Luxury, text: names, width: luxuryPanelWidth(kinds.total) };
    } else if (result?.kind === TooltipKind.WalkerGoods) {
      spec = flagPanel();
    } else if (result?.textId) {
      spec = result.kind === TooltipKind.Senate
        ? { kind: TooltipKind.Senate, values: senateValues() }
        : { kind: TooltipKind.Text, text: win.name === TooltipWindow.WorldMap && worldHit ? worldResourceText() : context.texts.get(TOOLTIP_TEXT_GROUP, result.textId) };
    }
    if (win.name === TooltipWindow.City && tile && city) {
      const overlay = overlayTooltip(mode, tile);
      if (overlay) spec = { kind: TooltipKind.Composed, text: overlay.text };
    }
    if (!spec || (spec.kind === TooltipKind.Text && !spec.text)) return layer.hide();
    layer.show({
      ...spec, mouseX, mouseY, window: win.name, originX: origin.x, originY: origin.y, advisor: input.advisor ?? 0,
      scale, left: 0, top: 0,
    });
  };

  /** The six values of the senate panel (city record: unemployment, ratings, tax). */
  const senateValues = () => {
    const record = city?.state.city ?? {};
    return [record.unemploymentRate, record.cultureRating, record.prosperityRating, record.monumentRating, record.kingdomRating, record.taxRate]
      .map((value) => value ?? 0);
  };

  /** Resolves the overlay tooltip of the tile through the city adapter. */
  const overlayTooltip = (mode, tile) => {
    const overlay = city.overlay();
    if (overlay === OVERLAYS.None) return null;
    return resolveOverlayTooltip(city.overlayInput({ mode, tile, rightDown: pointer.rightDown, text: (group, entry) => context.texts.get(group, entry) }));
  };

  /** Starts the frame loop if it is not running. */
  const start = () => {
    if (!frame) frame = requestAnimationFrame(tick);
  };
  addEventListener("pointermove", (event) => {
    if (event.pointerType !== "mouse") return;
    pointer.x = event.clientX;
    pointer.y = event.clientY;
    pointer.active = true;
    start();
  }, { passive: true, capture: true });
  addEventListener("pointerdown", (event) => {
    if (event.pointerType === "mouse" && event.button === 2) pointer.rightDown = true;
  }, { capture: true });
  addEventListener("pointerup", (event) => {
    if (event.pointerType === "mouse" && event.button === 2) pointer.rightDown = false;
  }, { capture: true });
  document.documentElement.addEventListener("pointerleave", () => {
    pointer.active = false;
    layer.hide();
  });

  context.tooltips = {
    /** Gives the controller the city map: `{ canvas, renderer, state, overlay(), overlayInput(extra) }`. */
    attachCity: (source) => { city = source; },
    /** Forgets the city map (the city screen closes). */
    detachCity: (source) => { if (city === source) city = null; },
  };
  return context.tooltips;
}
