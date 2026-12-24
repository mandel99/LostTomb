/**
 * Which control's hover tooltip to show (TooltipHandleHoverLive, game/ui/TooltipHoverLive.c). Pure: the caller
 * supplies the focus cells the original's input code writes and gets the text entry of the tooltip text group
 * (group 68) and the kind of panel to draw. The memory object holds the time the pointer last rested on nothing.
 */

/** Windows the hover rules know (WindowIds.h). */
export const TooltipWindow = Object.freeze({
  City: "city", Advisors: "advisors", LaborPriority: "laborPriority", ResourceSettings: "resourceSettings", Donate: "donate", Festival: "festival",
  HoldFestival: "holdFestival", BuildingInfo: "buildingInfo", FileDialog: "fileDialog", MapFileDialog: "mapFileDialog",
  WorldMap: "worldMap", EditorEmpireMap: "editorEmpireMap", MessageList: "messageList", MessageDialog: "messageDialog",
  EditorTradePrices: "editorTradePrices",
});

/** Advisors the hover rules know (AdvisorIds.h). */
export const TooltipAdvisor = Object.freeze({
  Labor: 1, Military: 2, Navy: 3, Political: 4, Ratings: 5, Trade: 6, Population: 7, Religion: 11, Finance: 12,
});

/** Panels the hover can ask for (the native panel kind cell): the plain text box, the overlay text box, the senate, luxury goods and walker goods boxes. */
export const TooltipKind = Object.freeze({ Text: 0, Composed: 1, Senate: 2, Luxury: 3, WalkerGoods: 4 });

/** Milliseconds the pointer rests on a control before its tooltip shows (the 150 compared with the elapsed time). */
export const HOVER_DELAY_MS = 150;
/** The tooltip setting value that shows delayed tooltips (the native tooltips mode compared with 2). */
export const TOOLTIPS_FULL = 2;

/** Building types of the town and city palaces (BuildingTypeIds.h) and of the festival square. */
const Palace = Object.freeze({ TownPalace: 85, VillagePalaceUp: 187, TownPalaceUp: 188, CityPalace: 189 });
const FESTIVAL_SQUARE = 209;
/** Walker type of the map flag, whose hover shows the walker goods panel (WalkerTypeIds.h). */
const MAP_FLAG_WALKER = 36;
/** Overlays that still let the senate tooltip show (OverlayIds.h): none and hide cliffs. */
const OVERLAY_NONE = 0;
const OVERLAY_HIDE_CLIFFS = 51;

/**
 * Tooltip text of the building info image buttons, read for the focus 40 to 54 (native table of
 * tooltipBuildingButtonText; the entries below 40 are zero).
 */
export const BUILDING_BUTTON_TEXT = Object.freeze([
  ...new Array(40).fill(0), 71, 71, 72, 72, 73, 74, 70, 76, 77, 78, 79, 80, 81, 82, 83,
]);

/** True when `value` lies in the closed range. */
const between = (value, low, high) => value >= low && value <= high;

/**
 * Creates the memory the hover rules keep between frames.
 * @returns {{lastMs: number, messageSelected: number}} the time the pointer last rested on nothing and the selected message row
 */
export function createHoverMemory() {
  return { lastMs: 0, messageSelected: 0 };
}

/**
 * Runs the hover rules once for a frame.
 * @param {object} input the focus cells and settings:
 *   mode (tooltips setting), nowMs, window (TooltipWindow), cityPanelMode (0 expanded, 1 collapsed), imageFocus,
 *   focus, arrowFocus, submenuFocus, navigationHover, menuFocus, topInfoFocus, scenarioMode, flood ({ suppressed,
 *   focusAvailable }), tile ({ id, overlay, isRoad, buildingId, buildingType, walkerTypes }), advisor,
 *   mansionPlaced, festivalCounts (five counts), buildingInfo ({ kind, buildingType }), message ({ first, count }),
 *   worldResource() / briefingResource() (tooltip resource of the trade windows, 0 for none)
 * @param {{lastMs: number, messageSelected: number}} memory memory of the previous frames, updated here
 * @returns {{textId: number, kind: number} | null} the tooltip to draw this frame, or null (a textId of 0 draws nothing)
 */
export function resolveHover(input, memory) {
  const result = { textId: 0, kind: TooltipKind.Text, panel: false };
  /** Rests the clock on the given time and shows nothing. */
  const reset = (time) => {
    memory.lastMs = time;
    return null;
  };
  if (input.mode === 0) return reset(input.nowMs);
  let now = input.nowMs;
  const elapsed = (now - memory.lastMs) | 0;
  const window = input.window;
  const image = input.imageFocus ?? 0;
  const focus = input.focus ?? 0;
  const arrow = input.arrowFocus ?? 0;
  /** The panel kinds shown at once, without waiting for the delay. */
  const immediate = (kind) => ({ textId: 1, kind, panel: true });
  let textId = 0;
  switch (window) {
    case TooltipWindow.City: {
      const flood = input.flood ?? {};
      if (flood.suppressed === 1) {
        let flagFound = false;
        const types = input.tile?.walkerTypes ?? [];
        flagFound = types.includes(MAP_FLAG_WALKER);
        if (!flagFound) return reset(now);
        return immediate(TooltipKind.WalkerGoods);
      }
      const panelMode = input.cityPanelMode ?? 0;
      if (panelMode !== 0 && panelMode !== 1) return null;
      if (image === 20) {
        textId = input.submenuFocus ? input.submenuFocus + 43 : panelMode === 0 ? 20 : 12;
      } else if (between(image, 10, 29)) {
        textId = panelMode === 0 ? image : 12;
      } else if (between(image, 30, 49)) {
        if (panelMode !== 0 || image !== 45 || !input.scenarioMode) textId = image - 10;
      } else if (panelMode === 0 && between(image, 50, 69)) {
        textId = image - 9;
      } else if (panelMode === 0 && input.navigationHover) {
        textId = 36;
      } else if (input.menuFocus) {
        textId = input.menuFocus + 50;
      } else if (input.topInfoFocus) {
        textId = input.topInfoFocus + 60;
      } else {
        const tile = input.tile ?? {};
        if (!tile.id || (tile.overlay !== OVERLAY_NONE && tile.overlay !== OVERLAY_HIDE_CLIFFS)) return reset(now);
        if (tile.isRoad) return reset(now);
        const type = tile.buildingType;
        const palace = Object.values(Palace).includes(type);
        if (type === FESTIVAL_SQUARE || !(tile.buildingId > 0) || !palace) return reset(now);
        return immediate(TooltipKind.Senate);
      }
      break;
    }
    case TooltipWindow.Advisors: {
      if (between(image, 10, 24)) {
        textId = image + 61;
        break;
      }
      if (between(image, 25, 29)) {
        textId = image - 24;
        break;
      }
      switch (input.advisor) {
        case TooltipAdvisor.Labor:
          if (focus) textId = 92;
          else if (arrow) textId = 93;
          else return reset(now);
          break;
        case TooltipAdvisor.Political:
          if (focus === 2) {
            if (!input.mansionPlaced) return null;
          } else if (focus === 0) return reset(now);
          else if (focus > 2) {
            if (focus !== 3) return reset(now);
            textId = 133;
            break;
          }
          textId = focus + 95;
          break;
        case TooltipAdvisor.Ratings:
          if (!between(focus, 1, 4)) return reset(now);
          textId = focus + 103;
          break;
        case TooltipAdvisor.Military:
          if (focus !== 19) return reset(now);
          textId = 144;
          break;
        case TooltipAdvisor.Navy:
          if (focus !== 19) return reset(now);
          textId = 143;
          break;
        case TooltipAdvisor.Trade:
          if (focus === 3) return immediate(TooltipKind.Luxury);
          if (focus === 1) textId = 108;
          else if (focus === 2) textId = 42;
          else if (focus === 0) return reset(now);
          else textId = 109;
          break;
        case TooltipAdvisor.Population:
          if (!focus) return reset(now);
          textId = 113;
          break;
        case TooltipAdvisor.Religion:
          if (!focus) return reset(now);
          textId = 114;
          break;
        case TooltipAdvisor.Finance:
          if (!arrow) return reset(now);
          textId = 122;
          break;
        default:
          return reset(now);
      }
      break;
    }
    case TooltipWindow.LaborPriority:
      if (!focus) return reset(now);
      textId = focus === 1 ? 94 : 95;
      break;
    case TooltipWindow.Donate:
      if (focus === 1) textId = 100;
      else if (focus === 2) textId = 101;
      else if (focus) textId = 102;
      else if (arrow) textId = 103;
      else return reset(now);
      break;
    case TooltipWindow.Festival:
    case TooltipWindow.HoldFestival:
      if (image === 10) textId = 1;
      else if (image === 11) textId = 2;
      else if (image === 12) textId = 115;
      else if (image === 13) textId = 116;
      else {
        if (!between(focus, 1, 5)) return reset(now);
        // A zero count leaves the previous tooltip text untouched (and so none this frame).
        if (input.festivalCounts?.[focus - 1]) textId = focus + 116;
      }
      break;
    case TooltipWindow.BuildingInfo: {
      const info = input.buildingInfo ?? {};
      if (between(image, 10, 29)) {
        textId = image - 9;
        break;
      }
      if (info.kind === 4 || info.kind === 5 || info.kind === 6) break;
      if (between(image, 40, 54)) {
        textId = BUILDING_BUTTON_TEXT[image];
        break;
      }
      if (info.kind !== 2 || !between(info.buildingType, 10, 29) || !focus) return reset(now);
      textId = 123;
      break;
    }
    case TooltipWindow.FileDialog:
    case TooltipWindow.MapFileDialog:
      return null;
    case TooltipWindow.WorldMap:
    case TooltipWindow.EditorEmpireMap: {
      let value = input.worldResource?.() ?? 0;
      if (value) value += 133;
      else if (image === 12) value = 70;
      else if (between(image, 10, 29)) value = image - 9;
      else if (window === TooltipWindow.EditorEmpireMap) {
        if (between(focus, 1, 8)) value = focus + 157;
        else if (focus === 10) value = 166;
        else return reset(input.nowMs);
      } else return reset(input.nowMs);
      // The original reloads the clock after the callback; the elapsed time stays the one read before it.
      now = input.nowMs;
      textId = value;
      break;
    }
    case TooltipWindow.MessageList:
      if (image === 10) textId = 1;
      else if (image === 11) textId = 2;
      else {
        if (!focus) return reset(now);
        const selected = (input.message?.first ?? 0) - 1 + focus;
        memory.messageSelected = selected;
        if (selected >= (input.message?.count ?? 0)) return reset(now);
      }
      break;
    case TooltipWindow.MessageDialog:
      if (image === 11) {
        memory.lastMs = now;
        return null;
      }
      return reset(now);
    case TooltipWindow.EditorTradePrices: {
      const resource = input.briefingResource?.() ?? 0;
      if (!resource) return reset(input.nowMs);
      textId = resource + 133;
      break;
    }
    default:
      return reset(now);
  }
  if (input.mode !== TOOLTIPS_FULL) {
    memory.lastMs = now;
    return null;
  }
  if (elapsed < HOVER_DELAY_MS) return null;
  result.textId = textId;
  return result;
}
