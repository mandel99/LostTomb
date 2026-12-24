/**
 * Overlay selection menu of the city sidebar: the column of ten rows that opens from the "Select a city overlay
 * report" button (native window 8: the draw through UiBuildMenuLabels, the input WindowsCityUiOverlayMenuInput, the row
 * table of WindowsCityUi.c and the choice rules of CityIngameDispatch.c). A row with a submenu opens its items
 * beside it on hover and keeps them for half a second after the pointer left the menu; a click on a row picks it or
 * closes the menu.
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

/** Milliseconds the submenu stays open while no row has the pointer (OverlayMenuHandleSubmenu). */
const SUBMENU_LINGER_MS = 500;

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
 * @returns {Promise<number | null>} chosen overlay id, or null
 */
export function openOverlayMenu(context, anchorElement) {
  return new Promise((resolve) => {
    const host = anchorElement?.closest?.(".city-screen") ?? anchorElement?.parentElement ?? document.body;
    const texts = context.texts;
    let openRow = -1;
    let openList = null;
    let lingerTimer = 0;
    const rows = [];
    /** Submenu arrow, shown beside the open row once its picture has loaded. */
    const arrow = el("img", { class: "city-overlay-arrow sprite", alt: "", hidden: true });

    /** Removes the menu, its listeners, and resolves. */
    const finish = (overlay) => {
      removeEventListener("pointerdown", onOutside, true);
      clearTimeout(lingerTimer);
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
    /* Escape is not the menu's: the native key procedure answers it with the quit question over the menu. */
    /** Closes the open submenu with its arrow. */
    const closeSubmenu = () => {
      openList?.remove();
      arrow.remove();
      menu.classList.remove("submenu-open");
      openList = null;
      openRow = -1;
    };
    /** Keeps the submenu while a row has the pointer; a mouse that leaves the rows closes it after a while. */
    const linger = (button) => {
      button.addEventListener("pointerenter", () => clearTimeout(lingerTimer));
      button.addEventListener("pointerleave", (event) => {
        // A lifted finger leaves its row too, and the submenu it opened waits for the next tap.
        if (event.pointerType === "touch") return;
        clearTimeout(lingerTimer);
        lingerTimer = setTimeout(closeSubmenu, SUBMENU_LINGER_MS);
      });
    };
    /** Opens the submenu of a row, closing the one that was open. */
    const openSubmenu = (rowIndex) => {
      if (openRow === rowIndex) return;
      closeSubmenu();
      const submenu = ROW_SUBMENU[rowIndex];
      if (submenu === 0) return;
      openRow = rowIndex;
      menu.classList.add("submenu-open");
      const items = submenuItems(submenu).map((overlay) => {
        const item = el("button", { type: "button", role: "menuitem", "data-overlay": overlay },
          centredLabel(texts.get(OVERLAY_TEXT_GROUP, overlay)));
        linger(item);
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
      const button = el("button", { type: "button", role: "menuitem", "data-overlay": overlay },
        centredLabel(texts.get(OVERLAY_TEXT_GROUP, overlay)));
      button.addEventListener("pointerenter", () => openSubmenu(index));
      linger(button);
      button.addEventListener("click", (event) => {
        event.stopPropagation();
        // A finger cannot hover: its tap opens the submenu of the row instead of closing the menu.
        if (event.pointerType === "touch" && ROW_SUBMENU[index] !== 0) return void openSubmenu(index);
        finish(pickedRowOverlay(overlay));
      });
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

    addEventListener("pointerdown", onOutside, true);
    tagImageUrl(context, ARROW_TAG, 0).then(async (url) => {
      if (!url) return;
      arrow.src = url;
      await arrow.decode().catch(() => null);
      arrow.style.width = `calc(${arrow.naturalWidth} * var(--px) * 1px)`;
      arrow.hidden = false;
    });
  });
}

/**
 * Label of a menu item, centred in its strip (Centered over the 160-pixel label width of UiBuildMenuLabels).
 * @param {string} text label text
 * @returns {HTMLElement} label element
 */
function centredLabel(text) {
  const label = el("span", { class: "centred overlay-name", "data-font": "Black" }, text);
  label.style.setProperty("--w", ROW.width);
  return label;
}
