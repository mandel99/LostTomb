/**
 * Overlay selection menu of the city sidebar: the column of ten rows that opens from the "Select a city overlay
 * report" button (native window 8: the draw through UiBuildMenuLabels, the input WindowsCityUiOverlayMenuInput, the row
 * table of WindowsCityUi.c and the choice rules of CityIngameDispatch.c). A row with a submenu opens its items
 * beside it on hover; a click on a row picks it or closes the menu.
 */
import { el } from "../dom.js";
import { tagImageUrl } from "../uiTextures.js";
import { OVERLAYS } from "../../render/overlays.js";

/** Text group of the overlay names; each entry is an overlay id (UiBuildMenuLabels draws group 14 by id). */
const OVERLAY_TEXT_GROUP = 14;
/** Image tag of the submenu arrow (the bullet picture the native draw reads from sprite tag 427). */
const ARROW_TAG = 427;
/** Row rules: the native popup places row i at 34 + 24 i game pixels, its labels 160 pixels wide. */
/** The row's left is the sidebar edge less 170 (SIDEBAR 840 on the 1024 screen). Measured against the native frame, the
 *  painted strip starts 2 pixels inside its box, so the box's right edge sits 196 from the screen right. */
const ROW = Object.freeze({ top: 74, step: 24, height: 20, width: 160, right: 196 });
/** Submenu items sit 178 pixels left of their row, and the arrow 15 pixels left of it (native offsets 348 and 185). */
const SUBMENU_LEFT = 178;
const ARROW_LEFT = 15;
const ARROW_TOP = 6;

/** The ten rows of the menu (overlayMenuRows): the overlay each row shows. */
const ROWS = Object.freeze([
  OVERLAYS.None, OVERLAYS.Problems, OVERLAYS.Water, OVERLAYS.RisksMenu, OVERLAYS.EntertainmentMenu,
  OVERLAYS.EducationMenu, OVERLAYS.HealthMenu, OVERLAYS.AdministrationMenu, OVERLAYS.Religion, OVERLAYS.HideCliffs,
]);
/** The submenus by id (overlayMenuSubmenus): id 0 holds nothing. */
const SUBMENUS = Object.freeze([
  [],
  [OVERLAYS.Fire, OVERLAYS.Crime, OVERLAYS.Disease, OVERLAYS.Malaria, OVERLAYS.Damage],
  [OVERLAYS.Entertainment, OVERLAYS.Juggler, OVERLAYS.Musician, OVERLAYS.Dancer, OVERLAYS.SenetPlayers, OVERLAYS.Zookeepers],
  [OVERLAYS.Education, OVERLAYS.ScribalSchools, OVERLAYS.Library],
  [OVERLAYS.Dentist, OVERLAYS.Apothecary, OVERLAYS.Physician, OVERLAYS.Mortuary],
  [OVERLAYS.TaxIncome, OVERLAYS.BazaarAccess, OVERLAYS.Desirability, OVERLAYS.CityDefenses, OVERLAYS.Magistrate],
]);
/** The submenu id of each row (overlaySubmenuIds): 0 for rows without a submenu. */
const ROW_SUBMENU = Object.freeze([0, 0, 0, 1, 2, 3, 4, 5, 0, 0]);
/** Rows that change the overlay when picked (OverlayMenuSelectRow); the other rows only close the menu. */
const PICKABLE_ROWS = new Set([OVERLAYS.None, OVERLAYS.Problems, OVERLAYS.Water, OVERLAYS.Religion, OVERLAYS.HideCliffs]);

/**
 * The overlay a picked row sets (OverlayMenuSelectRow): None clears the overlay, the pickable rows set theirs, and
 * the menu rows change nothing.
 * @param {number} overlay overlay of the row
 * @returns {number | null} overlay to set, or null for no change
 */
export function pickedRowOverlay(overlay) {
  return PICKABLE_ROWS.has(overlay) ? overlay : null;
}

/**
 * Returns the submenu items of a submenu id (SubmenuItemCount counts the entries of the id's row).
 * @param {number} submenuId submenu id 1 to 5 (0 for none)
 * @returns {number[]} overlay ids of the items, in order
 */
export function submenuItems(submenuId) {
  return SUBMENUS[submenuId] ?? [];
}

/**
 * Opens the overlay selection menu beside the sidebar and resolves with the chosen overlay. None clears the
 * overlay (OVERLAYS.None), a pickable row or submenu item resolves with its overlay, and a closed menu (a click
 * on a menu row, a right click, a touch outside it or Escape) resolves with null, which means no change.
 * @param {{texts: {get: (group: number, entry: number) => string}}} context game context with the text groups
 * @param {HTMLElement} anchorElement the overlay button in the sidebar; the menu opens in its city screen
 * @param {number} currentOverlay overlay now active; its row and submenu item are marked and its submenu opens
 * @returns {Promise<number | null>} chosen overlay id, or null
 */
export function openOverlayMenu(context, anchorElement, currentOverlay) {
  return new Promise((resolve) => {
    const host = anchorElement?.closest?.(".city-screen") ?? anchorElement?.parentElement ?? document.body;
    const texts = context.texts;
    let openRow = -1;
    let openList = null;
    const rows = [];
    /** Submenu arrow, shown beside the open row once its picture has loaded. */
    const arrow = el("img", { class: "city-overlay-arrow sprite", alt: "", hidden: true });

    /** Removes the menu, its listeners, and resolves. */
    const finish = (overlay) => {
      removeEventListener("pointerdown", onOutside, true);
      removeEventListener("keydown", onKey, true);
      menu.remove();
      resolve(overlay);
    };
    /**
     * Ignores a left press outside the menu: while the overlay menu window is current, only its rows take a left click
     * and the city and the sidebar get no input (InputDispatchPartial, WindowCityOverlayMenu). The click that follows
     * is swallowed too. A right press anywhere closes the menu, as does a touch outside it (a phone has no right button).
     */
    const onOutside = (event) => {
      const right = event.button === 2;
      if (!right && menu.contains(event.target)) return;
      event.stopPropagation();
      event.preventDefault();
      const follower = right ? "contextmenu" : "click";
      const swallow = (next) => { next.stopPropagation(); next.preventDefault(); };
      addEventListener(follower, swallow, { capture: true, once: true });
      setTimeout(() => removeEventListener(follower, swallow, { capture: true }), 600);
      if (right || event.pointerType === "touch") finish(null);
    };
    /** Escape closes the menu. */
    const onKey = (event) => {
      if (event.key === "Escape") finish(null);
    };
    /** Opens the submenu of a row, closing the one that was open. */
    const openSubmenu = (rowIndex) => {
      if (openRow === rowIndex) return;
      openList?.remove();
      openList = null;
      openRow = rowIndex;
      const submenu = ROW_SUBMENU[rowIndex];
      if (submenu === 0) {
        openRow = -1;
        return;
      }
      const items = submenuItems(submenu).map((overlay) => {
        const item = el("button", { type: "button", role: "menuitem", "data-font": "Black", "data-overlay": overlay,
          class: overlay === currentOverlay ? "current" : "" }, texts.get(OVERLAY_TEXT_GROUP, overlay));
        centreLabel(item);
        item.addEventListener("pointerenter", () => setFont(item, "Green"));
        item.addEventListener("pointerleave", () => setFont(item, "Black"));
        item.addEventListener("click", (event) => {
          event.stopPropagation();
          finish(overlay);
        });
        return item;
      });
      openList = el("div", { class: "city-overlay-sub", role: "menu" }, items);
      rows[rowIndex].append(openList, arrow);
    };

    const menuRows = ROWS.map((overlay, index) => {
      const button = el("button", { type: "button", role: "menuitem", "data-font": "Black", "data-overlay": overlay,
        class: overlay === currentOverlay ? "current" : "" }, texts.get(OVERLAY_TEXT_GROUP, overlay));
      button.addEventListener("pointerenter", () => {
        setFont(button, "Green");
        if (ROW_SUBMENU[index] !== 0) openSubmenu(index);
        else {
          // The submenu closes with its arrow.
          openList?.remove();
          arrow.remove();
          openList = null;
          openRow = -1;
        }
      });
      button.addEventListener("pointerleave", () => setFont(button, "Black"));
      button.addEventListener("click", (event) => {
        event.stopPropagation();
        finish(pickedRowOverlay(overlay));
      });
      centreLabel(button);
      const row = el("div", { class: "city-overlay-row", role: "none" }, button);
      rows[index] = row;
      return row;
    });
    const menu = el("div", { class: "city-overlay-menu", role: "menu" }, menuRows);
    menu.style.setProperty("--top", ROW.top);
    menu.style.setProperty("--step", ROW.step);
    menu.style.setProperty("--row-width", ROW.width);
    menu.style.setProperty("--right", ROW.right);
    menu.style.setProperty("--sub-left", SUBMENU_LEFT);
    menu.style.setProperty("--arrow-left", ARROW_LEFT);
    menu.style.setProperty("--arrow-top", ARROW_TOP);
    host.append(menu);

    // The current overlay opens its submenu, as the native menu does when its row has focus.
    const current = ROWS.findIndex((overlay) => overlay === currentOverlay);
    const submenuRow = current >= 0 ? current : ROWS.findIndex((_, index) => submenuItems(ROW_SUBMENU[index]).includes(currentOverlay));
    if (submenuRow >= 0) openSubmenu(submenuRow);
    addEventListener("pointerdown", onOutside, true);
    addEventListener("keydown", onKey, true);
    tagImageUrl(context, ARROW_TAG, 0).then((url) => {
      if (!url) return;
      arrow.src = url;
      arrow.hidden = false;
    });
  });
}

/**
 * Centres a menu item's label in its strip (Centered over the 160-pixel label width of UiBuildMenuLabels).
 * @param {HTMLElement} item menu item button
 * @returns {void}
 */
function centreLabel(item) {
  item.style.textAlign = "center";
  item.style.paddingLeft = "0";
}

/**
 * Sets the font of a menu item's text spans (the focused item is green, as the build popup).
 * @param {HTMLElement} item menu item button
 * @param {string} font font name of the text
 * @returns {void}
 */
function setFont(item, font) {
  item.dataset.font = font;
}
