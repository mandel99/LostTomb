/**
 * Interface around the city map: the top bar (menus, funds, population, date) and the sidebar (overlay
 * button, minimap, advisors, build categories, messages). Layout and pictures follow the native city
 * window (game/ui/CityTopbar.c, CityChromeDraw.c, SidebarBackground.c, SidebarContent.c and the button
 * rows of CityInputProgramData.c); it is HTML laid out in game pixels and scaled with the screen.
 */
import { el, place } from "../dom.js";
import { tagImageUrl } from "../uiTextures.js";
import { GameFont } from "../gameFont.js";
import { DisplayMode, displayModeOf } from "../displayMode.js";
import { createWarningStrips } from "./warningStrip.js";
import { createMissionStatus } from "./missionStatus.js";

/** Image groups of the city interface (ImageGroups.h). */
const ImageGroup = Object.freeze({
  Sidebar: 390,
  SidebarButtons: 379,
  OverlayButton: 362,
  AdvisorButtons: 387,
  BuildCategories: 386,
  BuildButtons: 405,
  CollapsedBuildButtons: 377,
});

/** Pictures of the Sidebar group, after its first image. */
const SidebarPicture = Object.freeze({ Expanded: 0, Collapsed: 1, Header: 8 });

/** Image offsets after a button's own picture: pointer over it, activated, disabled (ImageButtonsDraw). */
const ButtonState = Object.freeze({ Focused: 1, Activated: 2, Disabled: 3 });

/**
 * Layout of the city screen per display mode, everything measured from the right edge of the screen: the open and the
 * collapsed sidebar with its strip (SidebarInitPositions), the picture of the strip and of the two sidebar extensions
 * (SidebarDrawBackground, none on the smallest screen), the width of the map view, the texts of the top bar with the gaps
 * between a label and its number (CityDrawTopbar), the compass (47 pixels left of the date's x, 10 on the smallest screen),
 * the pixels the year and the era move left, the rows under the view that stay black and the rows the black fill cuts from the
 * strip. The height is that of the mode's screen: the sidebar frame is as high, so the sidebar of the smallest screen ends
 * with the screen.
 */
const SCREEN_LAYOUTS = Object.freeze({
  [DisplayMode.small]: Object.freeze({
    sidebar: 162, collapsed: 42, edge: null, edgeWidth: 0, extension: null, collapsedExtension: null, width: 640, height: 480, view: 480,
    funds: 390, fundsGap: 7, population: 265, populationGap: 4, date: 125, compass: 165, yearShift: 11, black: 0, edgeClip: 0,
  }),
  [DisplayMode.medium]: Object.freeze({
    sidebar: 202, collapsed: 82, edge: 3, edgeWidth: 40, extension: 6, collapsedExtension: 7, width: 800, height: 600, view: 600,
    funds: 457, fundsGap: 8, population: 330, populationGap: 8, date: 145, compass: 195, yearShift: 0, black: 0, edgeClip: 6,
  }),
  [DisplayMode.large]: Object.freeze({
    sidebar: 186, collapsed: 66, edge: 2, edgeWidth: 24, extension: 4, collapsedExtension: 5, width: 1024, height: 768, view: 840,
    funds: 529, fundsGap: 18, population: 379, populationGap: 18, date: 141, compass: 186, yearShift: 0, black: 3, edgeClip: 9,
  }),
});
/** Place of the strip down the right edge of the screen in the sidebar. */
const RIGHT_EDGE = Object.freeze({ x: 162, y: 0 });
/** Sidebar picture top; its buttons are placed from here (SidebarDrawButtons origin). */
const SIDEBAR_TOP = 30;
/** Height of the sidebar picture and of the extension drawn below it on taller screens. */
const SIDEBAR_HEIGHT = 450;

/**
 * Header picture of the top bar (CityHeaderBackgroundDraw): 1000 pixels that end where the strip of the right edge starts, so
 * its right part (from x 838) joins the sidebar. The native draws nothing for wider screens; here the picture keeps its
 * place against the sidebar and its bordered part left of the sidebar (the first 838 columns) repeats to the left edge.
 */
const HEADER = Object.freeze({ fillWidth: 838 });

/** Text groups of the top bar: labels (6), months (25), "BC"/"AD" (20) and the menu titles 1-4. */
const TopText = Object.freeze({ Funds: [6, 0], Population: [6, 1], Months: 25, Era: 20 });
/**
 * Top-bar text tops and the first menu title (nativeGameMenu: left 10; each title is followed by the 10 pixels of CityMenuBarDraw plus the 6-pixel end space of the drawn text). The native draws its
 * glyphs 3 pixels above the given y (BitmapFontDrawGlyph), and the web word pictures sit 3 pixels lower than
 * the native glyph rows, so both are set 3 pixels above the native values 5 and 6.
 */
const TOP_TEXT_Y = 2;
const MENU_LEFT = 10;
const MENU_TOP = 3;
const MENU_SPACING = 16;
/** Pixels per layout block, and the distance between dropdown rows (the rows' relative y steps). */
const BLOCK = 16;
const DROPDOWN_ROW = 20;
/** Pixels the drawn panel is shorter than its block height (measured on the reference frames). */
const DROPDOWN_TRIM = 6;

/** Advisor numbers opened by the rows of the Overseers menu (the rows' parameters). */
const ADVISORS = [1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14];

/**
 * Menu rows of the four game menus (WindowsCityUiMenuRows.inc): each is the text entry in the menu's
 * own text group and the action it runs (WindowsMenuStateFillRowActions).
 */
export const GAME_MENUS = Object.freeze([
  { group: 1, rows: [[1, "restart"], [2, "replay"], [3, "load"], [4, "save"], [6, "delete"], [5, "exit"]] },
  {
    group: 2,
    rows: [[1, "display"], [2, "sound"], [3, "speed"], [11, "gameOptions"], [7, "classicalNames"], [6, "difficulty"], [9, "autosave"], [15, "pyramidSpeedup"]],
  },
  { group: 3, rows: [[1, "help"], [2, "tooltips"], [5, "warnings"], [7, "about"]] },
  { group: 4, rows: Array.from({ length: 13 }, (_, index) => [index + 1, "advisor", ADVISORS[index]]) },
]);

/** Text group of the sidebar tooltips and the first entry of each button row (ImageTooltip calls). */
const TOOLTIP_GROUP = 68;
const Tooltip = Object.freeze({ Extra: 10, Build: 20, Top: 41 });
/** First image focus id of each button row (ImageTooltip calls in CityIngameDispatch.c); the hover rules map it to the text entry. */
const TipImage = Object.freeze({ Extra: 10, Build: 30, Top: 50 });

/** Build-category buttons (initialExpandedBuild): x, y, width, height, picture offset and category. */
const BUILD_BUTTONS = Object.freeze([
  [9, 251, 34, 48, 0, 1], [9, 300, 34, 48, 4, 3], [9, 351, 34, 48, 8, 2],
  [46, 251, 34, 48, 12, 4], [46, 300, 34, 48, 16, 10], [46, 351, 34, 48, 20, 12],
  [86, 251, 34, 48, 24, 8], [86, 300, 34, 48, 28, 6], [86, 351, 34, 48, 32, 7],
  [125, 251, 34, 48, 36, 5], [125, 300, 34, 48, 40, 9], [125, 351, 34, 48, 44, 11],
]);
/** The row under the categories: undo, messages, go to problem, start timer (same table). */
/** Command buttons of trigger 2: they share the radio group of the build buttons in the same table. */
const RADIO_COMMANDS = new Set(["problem"]);
const COMMAND_BUTTONS = Object.freeze([
  ["undo", 9, 404, 35, 45, 48],
  ["messages", 46, 404, 38, 45, 52],
  ["problem", 86, 404, 28, 45, 56],
  ["timer", 116, 404, 43, 45, 60],
]);
/** Advisors and empire buttons (initialExpandedTop) and the extra row (initialExpandedExtra). */
const TOP_BUTTONS = Object.freeze([
  ["advisors", 16, 143, 60, 36, ImageGroup.AdvisorButtons, 0],
  ["empire", 90, 143, 62, 36, ImageGroup.AdvisorButtons, 4],
]);
/** Help messages a right click opens (ActionMessageHelp of the button tables, CityTopMenuHelp of the top-bar figures). */
const HelpMessage = Object.freeze({ overlay: 18, advisors: 14, empire: 32, messages: 34, build: 110, funds: 15, population: 16, date: 17 });
const EXTRA_BUTTONS = Object.freeze([
  ["collapse", 128, 0, 33, 20, ImageGroup.SidebarButtons, 7],
  ["overlay", 8, -5, 117, 25, ImageGroup.OverlayButton, 0],
]);
/** Expand button of the collapsed sidebar (initialCollapsedExpand): x, y, width, height, group, picture offset. */
const COLLAPSED_EXPAND = Object.freeze({ x: 9, y: 0, width: 33, height: 20, offset: 10 });
/** Build-category buttons of the collapsed sidebar (initialCollapsedBuild): y, height, picture offset; x 9 and width 27 are shared. */
const COLLAPSED_BUILD_X = 9;
const COLLAPSED_BUILD_WIDTH = 27;
const COLLAPSED_BUILD = Object.freeze([
  [21, 35, 0], [57, 34, 4], [92, 36, 8], [129, 33, 12], [163, 34, 16], [198, 34, 20],
  [233, 32, 24], [266, 35, 28], [302, 34, 32], [338, 35, 36], [374, 31, 40], [406, 39, 44],
]);
/** Distance of the collapsed sidebar from the left edge of the open one (SidebarInitPositions: 958 less 838). */
const COLLAPSED_LEFT = 120;
/** Sidebar offsets of the slide, one per step (the pinned table sidebarSlideOffsets without its final zero). */
const SLIDE_OFFSETS = Object.freeze([
  1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 18, 21, 24, 27, 30, 33, 37, 41, 45, 49,
  54, 59, 64, 70, 76, 83, 91, 99, 106, 113, 119, 125, 130, 135, 139, 143, 146,
  149, 152, 154, 156, 158, 160, 162, 165, 0,
]);
/** The slide ends at this step (CitySidebarSlide). */
const SLIDE_LAST_STEP = 47;
/** Steps added per frame by the frame duration in milliseconds: up to 24, 60 and 96, else 4 (CitySidebarSlide). */
const SLIDE_INCREMENTS = Object.freeze([[24, 1], [60, 2], [96, 3]]);
const SLIDE_INCREMENT_SLOW = 4;
/** The black fill over the minimap area while the sidebar slides: x, y, width (less the offset beyond the first 8) and height. */
const SLIDE_FILL = Object.freeze({ x: 8, y: 59, width: 145, height: 111, leadingOffset: 8 });
/** The collapsed buttons' hit rectangle starts this far above their picture (ImageMouse origin 24 against drawing at 30). */
const HIT_SHIFT = 6;
/** Interface effect 6 (audio\wavs\menu.wav) plays when the slide starts (CitySidebarCollapse). */
const MENU_SOUND = "audio/wavs/menu.wav";

/** Compass button left of the date (CityMenuButtonDraw). */
const COMPASS = Object.freeze({ y: 0, width: 36, height: 21, offset: 0, action: "rotate" });
/** Category whose picture a city shows at the start: the last button SidebarUpdateBuildButtons leaves selected. */
const START_CATEGORY = 11;
/** Category picture shown under the advisors (SidebarDrawCategory offsets by category). */
const CATEGORY_PICTURES = Object.freeze([0, 1, 9, 5, 10, 4, 7, 11, 3, 8, 6, 12, 2]);
/** Minimap area and the caption above it (SidebarDrawMinimap, SidebarDrawCaption). */
const MINIMAP = Object.freeze({ x: 12, y: 59, width: 147, height: 111 });
/** Caption above the minimap: native y 34 less the 3-pixel glyph offset of the word pictures (see TOP_TEXT_Y). */
const CAPTION = Object.freeze({ x: 11, y: 31, width: 117, text: [6, 4], overlayGroup: 14 });
const CATEGORY_PICTURE = Object.freeze({ x: 11, y: 211 });
/**
 * Mission hint strip under the top bar (WarningDrawLive): a small label of 29 blocks in style 1 at x - 229, its caps
 * at x - 228 and x + 200 and the centred text 4 pixels down (less the 3-pixel glyph offset), 460 pixels wide. Its text group is 62. The warning x is
 * (screen width - 180) / 2 (CityWarningClearAll), so the strip starts 319 pixels left of the screen centre.
 */
const HINT = Object.freeze({ centreOffset: 319, y: 30, width: 464, height: 20, labelStyle: 1, capGroup: 403, cap: 16, capX: [1, 429], capY: 2, textY: 1, textWidth: 460, group: 62 });
/**
 * "Game paused" banner (CityMissionStatus): an outer panel of 28 by 3 blocks, 448 by 48 pixels, centred in the
 * city view (840 pixels of the 1024 layout, the screen less 184) at y 40, with its text (group 13, entry 2) centred 18 pixels below the panel top (native y 58, less
 * the 3-pixel glyph offset). While the game is paused the hint strip moves 70 pixels down (WarningDrawLive).
 */
const PAUSED = Object.freeze({ width: 448, height: 48, y: 40, textY: 15, group: 13, entry: 2, hintShift: 70 });
/** Message count drawn over the messages button: native y 453 less the 3-pixel glyph offset (see TOP_TEXT_Y). */
const MESSAGE_COUNT = Object.freeze({ x: 47, y: 450, width: 32 });
/** The count is drawn in white with a black shadow one pixel up-left (SidebarDrawMessageCount). */
const MESSAGE_SHADOW = Object.freeze({ dx: 1, dy: -1 });

/**
 * Top of the build popup by its number of rows (buildPopupSizes, first values): the rows are 24 pixels
 * apart from 110 pixels below it (CityBuildPopupDrawForeground).
 */
const BUILD_POPUP_TOPS = Object.freeze([
  44, 322, 306, 274, 258, 226, 210, 178, 162, 130, 114, 82, 66, 34, 18, -14, -30, -46, -62, -78, -78, -94, -94,
  -110, -110, 162, 162, 162, 162, 162, 162,
]);
const BUILD_POPUP_ROW_TOP = 110;
const BUILD_POPUP_ROW_STEP = 24;
/** Width over which a popup row's text is centred (CityBuildPopupDrawForeground, PopupText). */
const POPUP_TEXT_WIDTH = 176;
/** Text group of the building names, whose widest entry sets the popup strip width (UiLayoutInitLabelWidth). */
const BUILDING_NAME_GROUP = 28;
/** Pixels per label column and the columns added to the name columns for the popup strip (CityLabelDrawAnimatedUi). */
const LABEL_COLUMN_PIXELS = 16;
const POPUP_EXTRA_COLUMNS = 7;
/** Text groups of the monument names and of the temple complex upgrades in the build popup. */
const MONUMENT_NAME_GROUP = 198;
const UPGRADE_NAME_GROUP = 189;
/** Monument strips: 18 columns wide, 10 pixels left of the sidebar, the text 32 pixels in (CityBuildPopupDrawForeground). */
const MONUMENT_STRIP = Object.freeze({ width: 288, edge: 10, textIn: 32 });
/** Money suffix after a cost ("Db", the native popup postfix). */
const MONEY_POSTFIX = "Db";

/** Text of a year as BitmapTextDrawYearNative writes it: "2500 BC" or "AD 30". */
export function yearText(texts, year) {
  return year < 0 ? `${-year} ${texts.get(TopText.Era, 0)}` : `${texts.get(TopText.Era, 1)} ${year}`;
}

/**
 * Year of the top bar as CityDrawTopbar lays it out: each run advances by its glyphs plus one end space, and the
 * number starts with a blank and ends with a space, so a space separates the runs twice ("3098  BC", "AD  30").
 * @param {object} texts game texts
 * @param {number} year year, negative before the era
 * @returns {string} the year text
 */
export function topbarYear(texts, year) {
  return year < 0 ? `${-year}  ${texts.get(TopText.Era, 0)}` : `${texts.get(TopText.Era, 1)}  ${year}`;
}

/**
 * Part of the compass a click at `clientX` hits (CityRotateButtonInput): 1 the left third (turn right), 2 the
 * right third (turn left), 0 the middle (face north).
 * @param {HTMLElement} node the compass button
 * @param {number} clientX pointer x in viewport pixels
 * @returns {number} 0, 1 or 2
 */
export function compassPart(node, clientX) {
  const rect = node.getBoundingClientRect();
  const fraction = (clientX - rect.left) / rect.width;
  if (fraction < 1 / 3) return 1;
  return fraction >= 2 / 3 ? 2 : 0;
}

/** Buttons whose new-items animation runs, stepped once per drawn frame (ImageButtonsDraw with animation set). */
const animatedButtons = new Set();

/** Steps the animation of every animated button each frame while any runs. */
function runButtonAnimations() {
  if (animatedButtons.size === 0) return;
  animatedButtons.forEach((node) => (node.isConnected ? node.stepAnimation() : animatedButtons.delete(node)));
  requestAnimationFrame(runButtonAnimations);
}

/**
 * Next value of a button's new-items animation byte (ImageButtonsDraw): the low two bits pick the picture (1 the
 * button's own, 2 the one under the pointer), the rest counts down the 16 frames each picture stays.
 * @param {number} animation current animation byte (not zero)
 * @returns {{animation: number, variant: number}} the stored byte and the picture variant drawn this frame
 */
export function stepButtonAnimation(animation) {
  let phase = animation >> 2;
  let variant = animation & 3;
  if (phase === 0) {
    variant = (variant !== 2 ? 1 : 0) + 1;
    phase = 16;
  }
  return { animation: (((phase + 63) * 4) | variant) & 255, variant };
}

/**
 * Makes the follower of the undo button. The native sets the button from the undo cells every time it draws the sidebar
 * buttons (SidebarDrawButtons), so the button lights up in the frame the undo is armed and goes dark in the frame it runs
 * out, also while the game is paused. Each call of the follower reads the undo state and switches the button only when
 * the state changed.
 * @param {() => boolean|undefined} canUndo reads whether an undo is armed
 * @param {{setEnabled: (on: boolean) => void}|undefined} button the undo button of the sidebar
 * @returns {() => void} the follower
 */
export function undoFollower(canUndo, button) {
  let shown = null;
  return () => {
    const on = Boolean(canUndo());
    if (on === shown) return;
    shown = on;
    button?.setEnabled(on);
  };
}

/**
 * Joins the values the city chrome shows, for the frame follower: the funds, the population, the date, the message and
 * problem counts, the custom scenario flag, the undo state, the hint entry, the mission status and whether the city view
 * itself is the window.
 * @param {object} city getters of the city screen (funds, population, date and the optional messages, problems,
 *   customScenario, canUndo, hint and missionStatus)
 * @param {boolean} cityView whether the city view itself is the window
 * @returns {string} the joined values
 */
export function chromeKey(city, cityView) {
  const { month, year } = city.date();
  const status = city.missionStatus?.() ?? null;
  return [city.funds(), city.population(), month, year, city.messages?.() ?? 0, city.problems?.() ?? 0,
    Boolean(city.customScenario?.()), Boolean(city.canUndo?.()), city.hint?.() ?? "",
    status ? `${status.entry}:${status.months ?? ""}` : "", cityView].join("|");
}

/**
 * Creates a sprite button: the group's picture at `offset`, the next one while the pointer is over it, and the
 * disabled picture while `disabled` is set. Its `element.setEnabled(on)` switches that. `tipImage` is the image
 * focus id the hover tooltip rules read (data-tip-image). A button of a `radio` group (the image buttons of
 * trigger 2) keeps the activated picture after a left click until another button of the group is clicked: the
 * native click clears the group's activations and sets the clicked one, which nothing else ends.
 */
export async function spriteButton(context, group, offset, label, onPress, tipImage, radio = null) {
  const urls = await Promise.all([0, ButtonState.Focused, ButtonState.Activated, ButtonState.Disabled]
    .map((state) => tagImageUrl(context, group, offset + state)));
  const picture = el("img", { alt: "", draggable: "false" });
  // The picture keeps its own size, which can differ from the pressed rectangle by a pixel or two (ImageButtonsDraw).
  picture.addEventListener("load", () => {
    picture.style.setProperty("--w", picture.naturalWidth);
    picture.style.setProperty("--h", picture.naturalHeight);
  });
  const node = el("button", { type: "button", class: "sprite-button", "aria-label": label ?? "", "data-tip-image": tipImage }, picture);
  let state = 0;
  let activated = false;
  /** New-items animation byte (ImageButtonRecord.animation): while set it picks the picture instead of the pointer. */
  let animation = 0;
  let variant = 1;
  const show = () => (picture.src = urls[node.disabled ? ButtonState.Disabled : animation ? variant - 1
    : activated ? ButtonState.Activated : state] ?? urls[0] ?? "");
  node.addEventListener("pointerenter", () => ((state = ButtonState.Focused), show()));
  node.addEventListener("pointerleave", () => ((state = 0), show()));
  node.addEventListener("click", (event) => {
    // A left click ends the new-items animation (ImageButtonsHandleMouse).
    animation = 0;
    animatedButtons.delete(node);
    if (radio) {
      radio.forEach((other) => other.setActivated(false));
      node.setActivated(true);
    }
    onPress?.(event);
  });
  /** Sets or clears the activated picture of a radio button. */
  node.setActivated = (on) => ((activated = on), show());
  radio?.push(node);
  node.setEnabled = (on) => ((node.disabled = !on), show());
  /** Starts the new-items animation (the button's itemsAdded handed to its animation). */
  node.startAnimation = () => {
    animation = 1;
    if (animatedButtons.size === 0) requestAnimationFrame(runButtonAnimations);
    animatedButtons.add(node);
  };
  /** Draws one frame of the animation; a disabled button shows its disabled picture and keeps its state. */
  node.stepAnimation = () => {
    if (!node.disabled) ({ animation, variant } = stepButtonAnimation(animation));
    show();
  };
  show();
  return node;
}

/**
 * Cuts the bordered part of the header picture (its first HEADER.fillWidth columns) that repeats left of the header.
 * @param {string} url header picture URL
 * @returns {Promise<string>} PNG data URL of the cut part
 */
export async function headerFill(url) {
  const image = new Image();
  image.src = url;
  await image.decode();
  const canvas = document.createElement("canvas");
  canvas.width = HEADER.fillWidth;
  canvas.height = image.height;
  canvas.getContext("2d").drawImage(image, 0, 0);
  return canvas.toDataURL();
}

/** Sets a picture and sizes it in game pixels once it is decoded. */
export async function setPicture(image, url) {
  image.src = url ?? "";
  if (!url) return;
  await image.decode().catch(() => null);
  image.style.setProperty("--w", image.naturalWidth);
  image.style.setProperty("--h", image.naturalHeight);
}

/** A sprite picture placed at native coordinates. */
export async function sprite(context, group, offset, x, y) {
  const image = place(el("img", { alt: "", draggable: "false", class: "sprite" }), x, y);
  await setPicture(image, await tagImageUrl(context, group, offset));
  return image;
}

/**
 * Text entries of the rows that show a setting, from the settings as SettingsLoad and the Menu* toggles
 * in MenuSystemActions.c set them (the autosave entry follows the native rule as it is).
 */
const SETTING_ENTRIES = Object.freeze({
  tooltips: (s) => [2, 3, 4][s.tooltips] ?? 4,
  warnings: (s) => (s.warnings === 1 ? 6 : 5),
  autosave: (s) => (s.autosave ? 1 : 0) + 9,
  pyramidSpeedup: (s) => (s.pyramidSpeedup ? 1 : 0) + 4,
  classicalNames: (s) => (s.classicalNames ? 1 : 0) + 7,
});

/** Text entry of a menu row: its own, or the one showing the current setting. */
function rowEntry(context, entry, action) {
  const settingEntry = SETTING_ENTRIES[action];
  return settingEntry && context.settings ? settingEntry(context.settings) : entry;
}

/** Menu actions whose window is drawn over the open dropdown: the native window does not draw the city again. */
const KEEPS_DROPDOWN = new Set(["display", "sound", "speed", "gameOptions", "difficulty", "load", "save", "delete", "newMap", "loadMap", "saveMap"]);

/**
 * Opens a dropdown of one game menu under its title; `run(action, parameter)` runs a chosen row. A row closes the menu,
 * except the rows that switch a setting.
 */
export function openDropdown(context, menu, title, run, close, widthBlocks) {
  const rows = menu.rows.map(([entry, action, parameter]) => {
    const row = el("button", { type: "button", role: "menuitem", "data-font": "Black" }, context.texts.get(menu.group, rowEntry(context, entry, action)));
    // The row under the pointer is drawn in the Red font (highlightFont, tag 638); the others in Black.
    const mark = (on) => list.inert || row.setAttribute("data-font", on ? "Red" : "Black");
    row.addEventListener("pointerenter", () => mark(true));
    row.addEventListener("pointerleave", () => mark(false));
    row.addEventListener("focus", () => mark(true));
    row.addEventListener("blur", () => mark(false));
    row.addEventListener("click", () => {
      if (SETTING_ENTRIES[action]) {
        // A row that switches a setting leaves the menu open and shows the new setting at once: the Menu* toggles of
        // MenuSystemActions.c set the cell MenuDropdownHandleInput reads before it closes the menu.
        void run(action, parameter);
        row.textContent = context.texts.get(menu.group, rowEntry(context, entry, action));
        return;
      }
      mark(true);
      list.inert = true;
      close();
      if (!KEEPS_DROPDOWN.has(action)) return void run(action, parameter);
      // The window opens over the dropdown, which stays on the screen until the window closes.
      title.after(list);
      void Promise.resolve(run(action, parameter)).finally(() => list.remove());
    });
    return row;
  });
  const list = el("div", { class: "city-dropdown", role: "menu" }, rows);
  list.style.setProperty("--left", title.offsetLeft);
  // MenuDropdownDraw: the panel is the group's widest text in blocks plus 2 wide, and (rows * 20 + 20) / 16 blocks high; rows are 20 pixels apart.
  list.style.setProperty("--w", widthBlocks * BLOCK);
  list.style.setProperty("--h", Math.trunc((menu.rows.length * DROPDOWN_ROW + DROPDOWN_ROW) / BLOCK) * BLOCK - DROPDOWN_TRIM);
  list.style.setProperty("--row", DROPDOWN_ROW);
  return list;
}

/**
 * Builds the city interface into `root` around the map element `map`. `city` supplies
 * `{ funds(), population(), date() -> {month, year}, messages() }` and `run(action, parameter)` for menu
 * rows and buttons. Returns `{ update(), setCategory(c), minimap }`.
 */
export async function buildCityChrome(root, context, map, city) {
  const { texts } = context;

  // Top bar: the header picture, the four menu titles and the funds, population and date.
  const header = await tagImageUrl(context, ImageGroup.Sidebar, SidebarPicture.Header);
  const menus = el("nav", { class: "city-menus", "aria-label": "Game" });
  let openMenu = null;
  // Panel widths of the four menus in blocks (UiLayoutInitColumnWidths: widest entry of the menu's text group, without its title, / 16 + 2).
  const menuBlocks = await Promise.all(GAME_MENUS.map(async (menu) => {
    const widths = await Promise.all(texts.group(menu.group).slice(1).map((entry) => context.fonts.centringWidth(entry, GameFont.Black)));
    return Math.trunc(Math.max(1, ...widths) / BLOCK) + 2;
  }));
  // Dropdown rows show in Black and, under the pointer, in Red: both glyph sheets are drawn before a menu opens.
  await context.fonts.prepare([GameFont.Black, GameFont.Red]);
  /** Closes the open dropdown. */
  const closeMenu = () => {
    openMenu?.list.remove();
    openMenu?.title.removeAttribute("aria-expanded");
    openMenu = null;
    refreshHint();
  };
  GAME_MENUS.forEach((menu, menuIndex) => {
    // data-tip-menu is the menu bar header focus the hover rules read (1 to 4).
    const title = el("button", { type: "button", class: "city-menu-title", "data-font": "Black", "aria-haspopup": "menu", "data-tip-menu": menuIndex + 1 }, texts.get(menu.group, 0));
    title.addEventListener("click", (event) => {
      event.stopPropagation();
      const wasOpen = openMenu?.title === title;
      closeMenu();
      if (wasOpen) return;
      const list = openDropdown(context, menu, title, city.run, closeMenu, menuBlocks[menuIndex]);
      menus.append(list);
      title.setAttribute("aria-expanded", "true");
      openMenu = { title, list };
      refreshHint();
    });
    // Moving over another title while a menu is open opens that one, as in the original menu bar.
    // Only a mouse hovers; a finger's pointerenter would reopen the menu its own tap then closes.
    title.addEventListener("pointerenter", (event) => event.pointerType === "mouse" && openMenu && openMenu.title !== title && title.click());
    menus.append(title);
  });
  // A press outside the open menu only closes it (the native dropdown consumes that click); the click that follows is swallowed.
  addEventListener("pointerdown", (event) => {
    if (!openMenu || menus.contains(event.target)) return;
    closeMenu();
    event.stopPropagation();
    event.preventDefault();
    // A right release over the dropdown window only closes the menu too (InputDispatchPartial, WindowCityTopMenu).
    const follower = event.button === 2 ? "contextmenu" : "click";
    const swallow = (next) => { next.stopPropagation(); next.preventDefault(); };
    addEventListener(follower, swallow, { capture: true, once: true });
    setTimeout(() => removeEventListener(follower, swallow, { capture: true }), 600);
  }, { capture: true, signal: city.signal });
  addEventListener("contextmenu", (event) => {
    if (!openMenu) return;
    event.preventDefault();
    closeMenu();
  }, { capture: true, signal: city.signal });
  // Escape leaves an open dropdown open: the native key procedure answers it with the quit question first.

  // Top-bar texts: CityDrawTopbar draws them in its body font (tag 635, the dark glyphs) with colour 0 or 65535,
  // both of which keep the glyphs' own pixels.
  const funds = el("span", { "data-font": "Black" });
  const population = el("span", { "data-font": "Black" });
  const date = el("span", { "data-font": "Black" });
  /** Month, year and era as single texts for the screen that draws them closer together. */
  const dateParts = Array.from({ length: 3 }, () => el("span", { "data-font": "Black" }));
  const dateHolder = el("span", { class: "city-date" }, date);
  /** Number of the top-bar figure (funds 1, population 2, date 3), the focus the hover rules read. */
  let statIndex = 0;
  const stat = (label, value) => el("span", { class: "city-stat", "data-tip-top-info": ++statIndex }, el("span", { "data-font": "Black" }, label), value);
  /**
   * Opens a help message on a right click of a button or a figure; an open build menu takes the click itself.
   * @param {HTMLElement} node the button or figure
   * @param {number|undefined} message help message, or undefined for a part without help
   * @returns {HTMLElement} the node
   */
  const withHelp = (node, message) => {
    if (message !== undefined) node.addEventListener("contextmenu", (event) => {
      event.preventDefault();
      event.stopPropagation();
      if (!node.disabled && !popup) city.run("messageHelp", message);
    });
    return node;
  };
  const fundsStat = withHelp(stat(texts.get(...TopText.Funds), funds), HelpMessage.funds);
  const populationStat = withHelp(stat(texts.get(...TopText.Population), population), HelpMessage.population);
  const dateStat = withHelp(stat("", dateHolder), HelpMessage.date);
  const topbar = el("header", { class: "city-topbar" }, menus, fundsStat, populationStat, dateStat);
  const headerRepeat = header ? await headerFill(header) : null;
  const compass = await spriteButton(context, ImageGroup.SidebarButtons, COMPASS.offset, "", (event) => city.run(COMPASS.action, compassPart(compass, event.clientX)));
  compass.classList.add("city-compass");
  compass.style.top = `calc(${COMPASS.y} * var(--px) * 1px)`;
  compass.style.width = `calc(${COMPASS.width} * var(--px) * 1px)`;
  compass.style.height = `calc(${COMPASS.height} * var(--px) * 1px)`;
  topbar.append(compass);
  topbar.style.setProperty("--menu-left", MENU_LEFT);
  topbar.style.setProperty("--menu-top", MENU_TOP);
  topbar.style.setProperty("--menu-spacing", MENU_SPACING);
  topbar.style.setProperty("--text-y", TOP_TEXT_Y);

  // Sidebar: picture, extension, buttons, caption, minimap and category picture.
  const tooltip = (entry) => texts.get(TOOLTIP_GROUP, entry);
  const frame = el("div", { class: "city-sidebar-frame" });
  /** Starts or ends the sidebar slide; replaced below once the sidebar exists. */
  let toggleSidebar = () => {};
  /* The expanded and collapsed build tables are separate image-button tables, so separate radio groups. */
  const expandedRadio = [];
  const collapsedRadio = [];
  /** Extensions under the two sidebars; the layout of the display mode picks their pictures. */
  const extensionPicture = place(el("img", { alt: "", draggable: "false", class: "sprite", hidden: true }), 0, SIDEBAR_TOP + SIDEBAR_HEIGHT);
  const collapsedExtension = place(el("img", { alt: "", draggable: "false", class: "sprite", hidden: true }), 0, SIDEBAR_TOP + SIDEBAR_HEIGHT);
  const parts = await Promise.all([
    sprite(context, ImageGroup.Sidebar, SidebarPicture.Expanded, 0, SIDEBAR_TOP),
    extensionPicture,
    ...EXTRA_BUTTONS.map(async ([action, x, y, w, h, group, offset], index) => {
      const node = await spriteButton(context, group, offset, tooltip(Tooltip.Extra + index), action === "collapse" ? () => toggleSidebar() : () => city.run(action), TipImage.Extra + index);
      node.dataset.action = action;
      return place(withHelp(node, HelpMessage[action]), x, SIDEBAR_TOP + y, w, h);
    }),
    ...TOP_BUTTONS.map(async ([action, x, y, w, h, group, offset], index) =>
      place(withHelp(await spriteButton(context, group, offset, tooltip(Tooltip.Top + index), () => city.run(action), TipImage.Top + index), HelpMessage[action]), x, SIDEBAR_TOP + y, w, h)),
    ...BUILD_BUTTONS.map(async ([x, y, w, h, offset, category], index) => {
      const node = await spriteButton(context, ImageGroup.BuildButtons, offset, tooltip(Tooltip.Build + index), () => city.run("buildMenu", category), TipImage.Build + index, expandedRadio);
      node.dataset.category = category;
      return place(withHelp(node, HelpMessage.build), x, SIDEBAR_TOP + y, w, h);
    }),
    ...COMMAND_BUTTONS.map(async ([action, x, y, w, h, offset], index) => {
      const node = await spriteButton(context, ImageGroup.BuildButtons, offset, tooltip(Tooltip.Build + BUILD_BUTTONS.length + index), () => city.run(action), TipImage.Build + BUILD_BUTTONS.length + index,
        RADIO_COMMANDS.has(action) ? expandedRadio : null);
      node.dataset.action = action;
      return place(withHelp(node, HelpMessage[action]), x, SIDEBAR_TOP + y, w, h);
    }),
  ]);
  /** The sidebar button of `action` and its top-left corner in sidebar pixels. */
  const buttonOf = (action) => {
    const node = parts.find((part) => part.dataset?.action === action);
    return { node, x: Number(node.style.getPropertyValue("--x")), y: Number(node.style.getPropertyValue("--y")) };
  };
  // The overlay caption belongs to the overlay button and is placed from the button's corner.
  const overlayButton = buttonOf("overlay");
  const caption = place(el("span", { class: "centred city-caption", "data-font": "Black" }, texts.get(...CAPTION.text)),
    CAPTION.x - overlayButton.x, CAPTION.y - overlayButton.y, CAPTION.width);
  overlayButton.node.append(caption);
  const minimap = place(el("canvas", { class: "city-minimap", "data-tip-navigation": 1, width: MINIMAP.width, height: MINIMAP.height }), MINIMAP.x, MINIMAP.y, MINIMAP.width, MINIMAP.height);
  const hintBar = el("div", { class: "city-hint small-label", "data-label-style": HINT.labelStyle, hidden: true });
  hintBar.style.left = `calc(50% - ${HINT.centreOffset} * var(--px) * 1px)`;
  hintBar.style.top = `calc(${HINT.y} * var(--px) * 1px)`;
  hintBar.style.width = `calc(${HINT.width} * var(--px) * 1px)`;
  hintBar.style.height = `calc(${HINT.height} * var(--px) * 1px)`;
  const hintText = el("span", { class: "centred", "data-font": "White" });
  hintText.style.left = "0";
  hintText.style.top = `calc(${HINT.textY} * var(--px) * 1px)`;
  hintText.style.width = `calc(${HINT.textWidth} * var(--px) * 1px)`;
  // The width the original centres the text in (BitmapTextDrawCenteredNative).
  hintText.style.setProperty("--w", HINT.textWidth);
  const hintCaps = await Promise.all(HINT.capX.map(async (x) => {
    const cap = el("img", { alt: "", draggable: "false", class: "sprite hint-cap" });
    cap.style.left = `calc(${x} * var(--px) * 1px)`;
    cap.style.top = `calc(${HINT.capY} * var(--px) * 1px)`;
    await setPicture(cap, await tagImageUrl(context, HINT.capGroup, HINT.cap));
    return cap;
  }));
  hintBar.append(...hintCaps, hintText);
  const pausedBanner = el("div", { class: "panel city-paused", hidden: true });
  pausedBanner.style.top = `calc(${PAUSED.y} * var(--px) * 1px)`;
  pausedBanner.style.width = `calc(${PAUSED.width} * var(--px) * 1px)`;
  pausedBanner.style.height = `calc(${PAUSED.height} * var(--px) * 1px)`;
  const pausedText = el("span", { class: "centred", "data-font": "Black" }, texts.get(PAUSED.group, PAUSED.entry));
  pausedText.style.top = `calc(${PAUSED.textY} * var(--px) * 1px)`;
  pausedText.style.width = `calc(${PAUSED.width} * var(--px) * 1px)`;
  pausedText.style.setProperty("--w", PAUSED.width);
  pausedBanner.append(pausedText);
  const categoryPicture = place(el("img", { alt: "", class: "sprite" }), CATEGORY_PICTURE.x, CATEGORY_PICTURE.y);
  // The count is the small font: black (colour 0) one pixel up-right, white (65535) over it (SidebarDrawMessageCount).
  // The count belongs to the messages button and is placed from the button's corner.
  const messageButton = buttonOf("messages");
  const countX = MESSAGE_COUNT.x - messageButton.x;
  const countY = MESSAGE_COUNT.y - messageButton.y;
  const messageShadow = place(el("span", { class: "centred city-caption", "data-font": "Small", "data-colour": "0" }), countX + MESSAGE_SHADOW.dx, countY + MESSAGE_SHADOW.dy, MESSAGE_COUNT.width);
  const messageCount = place(el("span", { class: "centred city-caption", "data-font": "Small", "data-colour": "65535" }), countX, countY, MESSAGE_COUNT.width);
  messageButton.node.append(messageShadow, messageCount);
  const rightEdge = place(el("img", { alt: "", draggable: "false", class: "sprite city-edge", hidden: true }), RIGHT_EDGE.x, RIGHT_EDGE.y);
  const slideFill = place(el("div", { class: "city-slide-fill", hidden: true }), SLIDE_FILL.x, SLIDE_FILL.y, SLIDE_FILL.width, SLIDE_FILL.height);
  slideFill.style.background = "black";
  const expanded = el("div", { class: "city-sidebar-expanded" }, ...parts, minimap, categoryPicture, slideFill);

  // Collapsed sidebar (SidebarDrawBackground, SidebarDrawButtons): its picture, the extension under it and the expand and
  // build buttons, positioned from the collapsed sidebar's left edge.
  const collapsedParts = await Promise.all([
    sprite(context, ImageGroup.Sidebar, SidebarPicture.Collapsed, 0, SIDEBAR_TOP),
    collapsedExtension,
    (async () => {
      const node = await spriteButton(context, ImageGroup.SidebarButtons, COLLAPSED_EXPAND.offset, tooltip(Tooltip.Extra), () => toggleSidebar(), TipImage.Extra);
      node.classList.add("hit-shifted");
      return place(node, COLLAPSED_EXPAND.x, SIDEBAR_TOP + COLLAPSED_EXPAND.y - HIT_SHIFT, COLLAPSED_EXPAND.width, COLLAPSED_EXPAND.height);
    })(),
    ...COLLAPSED_BUILD.map(async ([y, h, offset], index) => {
      const node = await spriteButton(context, ImageGroup.CollapsedBuildButtons, offset, tooltip(Tooltip.Build + index), () => city.run("buildMenu", BUILD_BUTTONS[index][5]), TipImage.Build + index, collapsedRadio);
      node.classList.add("hit-shifted");
      return place(withHelp(node, HelpMessage.build), COLLAPSED_BUILD_X, SIDEBAR_TOP + y - HIT_SHIFT, COLLAPSED_BUILD_WIDTH, h);
    }),
  ]);
  const collapsedGroup = el("div", { class: "city-sidebar-collapsed", hidden: true }, ...collapsedParts);
  frame.append(collapsedGroup, expanded, rightEdge);
  const sidebar = el("aside", { class: "city-sidebar" }, frame);

  root.classList.add("city-screen");
  const missionLine = createMissionStatus(context);
  root.replaceChildren(map, missionLine.node, topbar, sidebar, hintBar, pausedBanner);

  // Open/collapse state and the slide between them (CitySidebarCollapse, CitySidebarSlide).
  /** Layout of the current display mode. */
  let layout = SCREEN_LAYOUTS[displayModeOf(context.settings)];
  let collapsed = false;
  let sliding = false;
  /** Applies the settled layout: which sidebar shows and how much room the map leaves it. */
  const settle = () => {
    root.classList.toggle("sidebar-collapsed", collapsed);
    root.classList.remove("sidebar-sliding");
    root.style.setProperty("--sidebar-w", collapsed ? layout.collapsed : layout.sidebar);
    root.style.setProperty("--map-sidebar", collapsed ? layout.collapsed : layout.sidebar);
    expanded.hidden = collapsed;
    collapsedGroup.hidden = !collapsed;
    expanded.style.setProperty("--slide", 0);
    slideFill.hidden = true;
    minimap.style.visibility = "";
    messageCount.hidden = messageShadow.hidden = false;
  };
  /** Draws the date; the smallest screen moves the year and the era to the left (BitmapTextDrawYearNative). */
  const showDate = () => {
    const { month, year } = city.date();
    const name = texts.get(TopText.Months, month);
    if (layout.yearShift === 0) {
      date.textContent = `${name}  ${topbarYear(texts, year)}`;
      if (dateHolder.firstChild !== date) dateHolder.replaceChildren(date);
      return;
    }
    // The era of a year before the common one also moves; after it the era comes first and only the pair moves.
    const words = year < 0 ? [name, String(-year), texts.get(TopText.Era, 0)] : [name, topbarYear(texts, year), ""];
    dateParts.forEach((part, index) => {
      if (part.dataset.words === words[index]) return;
      part.dataset.words = words[index];
      part.textContent = words[index];
    });
    if (dateHolder.firstChild !== dateParts[0]) dateHolder.replaceChildren(...dateParts);
  };
  /** Lays the screen out for the display mode: the strip, the extensions, the top bar and the paused banner. */
  const applyLayout = async () => {
    layout = SCREEN_LAYOUTS[displayModeOf(context.settings)];
    const chosen = layout;
    frame.style.setProperty("--w", layout.sidebar);
    frame.style.setProperty("--screen-h", layout.height);
    frame.style.setProperty("--edge-clip", layout.edgeClip);
    frame.style.setProperty("--edge-width", layout.edgeWidth);
    root.style.setProperty("--black-rows", layout.black);
    for (const [node, right, gap] of [[fundsStat, layout.funds, layout.fundsGap], [populationStat, layout.population, layout.populationGap], [dateStat, layout.date, 0]]) {
      node.style.setProperty("--right", right);
      node.style.setProperty("--gap", gap);
    }
    compass.style.left = `calc(100% - ${layout.compass} * var(--px) * 1px)`;
    pausedBanner.style.left = `calc(50% - ${(layout.width - layout.view + PAUSED.width) / 2} * var(--px) * 1px)`;
    topbar.style.setProperty("--header-right", layout.edgeWidth);
    if (!sliding) settle();
    showDate();
    const space = layout.yearShift === 0 || !context.fonts ? 0 : await context.fonts.spaceWidth(GameFont.Black);
    // A blank ends each text and another one starts the number.
    dateHolder.style.setProperty("--part-gap", 2 * space - layout.yearShift);
    const pictures = [[rightEdge, layout.edge], [extensionPicture, layout.extension], [collapsedExtension, layout.collapsedExtension]];
    for (const [node, offset] of pictures) {
      node.hidden = offset === null;
      if (offset !== null) await setPicture(node, await tagImageUrl(context, ImageGroup.Sidebar, offset));
      if (chosen !== layout) return;
    }
    if (!header) return;
    // The right edge strip starts at the screen top, beside the header picture (SidebarDrawRightEdge1024).
    const edge = layout.edge === null ? null : await tagImageUrl(context, ImageGroup.Sidebar, layout.edge);
    if (chosen === layout) topbar.style.backgroundImage = `${edge ? `url("${edge}")` : "none"}, url("${header}"), url("${headerRepeat}")`;
  };
  await applyLayout();
  addEventListener("resize", () => {
    if (layout !== SCREEN_LAYOUTS[displayModeOf(context.settings)]) void applyLayout();
  }, { signal: city.signal });
  /** Steps per frame by the frame duration (CitySidebarSlide). */
  const slideIncrement = (duration) => SLIDE_INCREMENTS.find(([limit]) => duration <= limit)?.[1] ?? SLIDE_INCREMENT_SLOW;
  toggleSidebar = () => {
    if (sliding) return;
    sliding = true;
    // The map takes the width without the sidebar at once (CityViewSetViewportWithoutSidebar).
    root.style.setProperty("--map-sidebar", layout.collapsed);
    root.style.setProperty("--sidebar-w", layout.sidebar);
    root.classList.add("sidebar-sliding");
    expanded.hidden = false;
    collapsedGroup.hidden = false;
    minimap.style.visibility = "hidden";
    messageCount.hidden = messageShadow.hidden = true;
    slideFill.hidden = false;
    if (context.effects && context.settings?.soundEffectsEnabled !== 0) void context.effects.play(MENU_SOUND, (context.settings?.soundEffectsVolume ?? 100) / 100);
    let step = 0;
    let last = performance.now();
    const tick = (now) => {
      step += slideIncrement(now - last);
      last = now;
      if (step >= SLIDE_LAST_STEP) {
        collapsed = !collapsed;
        sliding = false;
        settle();
        return;
      }
      const offset = SLIDE_OFFSETS[collapsed ? SLIDE_LAST_STEP - step : step];
      expanded.style.setProperty("--slide", offset);
      slideFill.style.setProperty("--w", Math.min(offset, SLIDE_FILL.leadingOffset) - offset + SLIDE_FILL.width);
      requestAnimationFrame(tick);
    };
    requestAnimationFrame(tick);
  };

  const commands = Object.fromEntries([...frame.querySelectorAll("[data-action]")].map((node) => [node.dataset.action, node]));

  /** Shows the build category picture of `category` (0: none chosen). */
  const setCategory = async (category) => {
    const offset = CATEGORY_PICTURES[category] ?? 0;
    await setPicture(categoryPicture, await tagImageUrl(context, ImageGroup.BuildCategories, offset));
  };

  const warnings = await createWarningStrips(context, root);
  let hintEntry = null;
  /**
   * Shows the mission hint `entry` of the hint text group, or hides the strip for null.
   * @param {number|null} entry text entry of the hint, or null for none
   * @returns {void}
   */
  const setHint = (entry) => {
    if (entry === hintEntry) return;
    hintEntry = entry;
    hintBar.hidden = entry === null;
    hintText.textContent = entry === null ? "" : texts.get(HINT.group, entry);
  };

  let gamePaused = false;
  /**
   * Draws one frame of the city warnings (WarningDrawLive); a window over the city clears them.
   * @param {object} state city state with the warning slots
   * @param {boolean} commanding true while a legion or ship command window is in front
   * @returns {void}
   */
  const drawWarnings = (state, commanding) => {
    const front = !commanding && openMenu === null && popup === null && root.querySelector(".city-overlay-menu") === null
      && document.querySelector("dialog[open]") === null;
    warnings.draw(state, { city: front, paused: gamePaused, hint: hintEntry !== null, now: state.hostClock?.milliseconds?.() ?? 0 });
  };
  /**
   * The banner belongs to the mission status, which the frame draws only for the city window itself: the build
   * popup and an open dropdown are windows of their own, so the banner is gone while one is open (the hint strip stays shifted).
   * @returns {void}
   */
  const showPausedBanner = () => {
    pausedBanner.hidden = !gamePaused || popup !== null || openMenu !== null;
  };

  /**
   * Shows or hides the paused banner; the hint strip moves down by the banner shift while the game is paused.
   * @param {boolean} paused true while the game is paused (the P key)
   * @returns {void}
   */
  const setPaused = (paused) => {
    gamePaused = paused;
    showPausedBanner();
    hintBar.style.top = `calc(${HINT.y + (paused ? PAUSED.hintShift : 0)} * var(--px) * 1px)`;
  };

  /**
   * Captions the sidebar with the current overlay (SidebarDrawCaption): the word "Overlays" for none, else the
   * overlay's name from text group 14.
   * @param {number} overlay current overlay id (0 for none)
   * @returns {void}
   */
  const setOverlayCaption = (overlay) => {
    caption.textContent = overlay === 0 ? texts.get(...CAPTION.text) : texts.get(CAPTION.overlayGroup, overlay);
  };

  /**
   * Shows the parts the original draws only in some windows. The hint strip shows over the city view and its build
   * popup (WarningDrawLive); the top menu, the overlay menu and every other window hide it. The message count shows
   * only in the city view itself (SidebarDrawMessageCount), so the build popup hides it too.
   * @returns {void}
   */
  const refreshHint = () => {
    const otherWindow = openMenu !== null || root.querySelector(".city-overlay-menu") !== null || document.querySelector("dialog.native-modal[open]") !== null;
    setHint(otherWindow ? null : city.hint?.() ?? null);
    const countHidden = otherWindow || root.querySelector(".city-build-popup") !== null;
    messageCount.hidden = countHidden;
    messageShadow.hidden = countHidden;
    // The mission status is drawn only in the city view itself (CityDrawMissionStatus).
    showPausedBanner();
    void missionLine.show(countHidden ? null : city.missionStatus?.() ?? null, !countHidden);
  };
  // A window opening or closing (a dialog added to the page or shown, the overlay menu or the build popup in the city
  // screen) refreshes these parts.
  const windowWatch = new MutationObserver(refreshHint);
  windowWatch.observe(document.body, { childList: true });
  windowWatch.observe(root, { childList: true });
  const dialogWatch = new MutationObserver(refreshHint);
  dialogWatch.observe(document.body, { subtree: true, attributes: true, attributeFilter: ["open"] });
  city.signal?.addEventListener("abort", () => {
    windowWatch.disconnect();
    dialogWatch.disconnect();
  });

  /** Follows the undo state on the undo button (SidebarDrawButtons). */
  const syncUndo = undoFollower(() => city.canUndo?.(), commands.undo);

  /** Redraws the changing texts and button states from the city; the numbers are drawn after a blank (their prefix '@'). */
  const update = () => {
    refreshHint();
    const money = city.funds();
    funds.textContent = ` ${money}`;
    funds.dataset.font = money < 0 ? "Red" : "Black";
    population.textContent = ` ${city.population()}`;
    showDate();
    const messages = city.messages?.() ?? 0;
    messageCount.textContent = messages > 0 ? ` ${messages}` : "";
    messageShadow.textContent = messageCount.textContent;
    // The message, trouble spot and mission buttons take their state only while the city view itself is the window
    // (SidebarDrawMessageCount); the undo button follows in every window that draws the sidebar buttons.
    if (!messageCount.hidden) {
      commands.messages?.setEnabled(messages > 0);
      commands.problem?.setEnabled((city.problems?.() ?? 0) > 0);
      commands.timer?.setEnabled(!city.customScenario?.());
    }
    syncUndo();
  };

  /** Values the last frame showed, joined (chromeKey). */
  let followed = null;
  /**
   * Follows the city every frame, as the native foreground draw does (WindowsCityUiDrawForeground: the sidebar buttons,
   * the mission status, CityDrawTopbar and the forced SidebarDrawMessageCount): the texts and the button states are
   * drawn again when a value they show changed since the last frame.
   */
  const follow = () => {
    // A message filed without a popup starts the animation of the messages button, which a click on the button ends
    // (CityMessagePost writes the animation byte of the button record).
    if (city.takeMessageAlert?.()) commands.messages?.startAnimation();
    const key = chromeKey(city, !messageCount.hidden);
    if (key === followed) return;
    followed = key;
    update();
  };

  /**
   * Width of a build popup strip: (columns + 7) * 16 pixels, with the columns the widest building name takes
   * (UiLayoutInitLabelWidth measures group 28 in the normal popup font as BitmapTextWidthNative does).
   */
  let popupStripWidth = null;
  if (context.fonts) {
    let widest = 1;
    for (const name of texts.group(BUILDING_NAME_GROUP).slice(1)) widest = Math.max(widest, await context.fonts.centringWidth(name, GameFont.Black));
    popupStripWidth = (Math.ceil(widest / LABEL_COLUMN_PIXELS) + POPUP_EXTRA_COLUMNS) * LABEL_COLUMN_PIXELS;
  }
  let popup = null;
  /** Closes the build popup. */
  const closeBuildPopup = () => {
    popup?.remove();
    popup = null;
    showPausedBanner();
  };
  /**
   * Shows the build popup left of the sidebar with `rows` ({ row, text: [group, entry], cost }); `choose(row)`
   * runs for a picked row. A press outside it closes it. `count` is the number of items of the group, which places the
   * popup; an item the popup leaves out (a monument that names an earlier goal again) keeps its row empty.
   */
  const openBuildPopup = (rows, choose, count = rows.length) => {
    closeBuildPopup();
    if (rows.length === 0) return;
    const top = BUILD_POPUP_TOPS[Math.min(count, BUILD_POPUP_TOPS.length - 1)] + BUILD_POPUP_ROW_TOP;
    popup = el("div", { class: "city-build-popup", role: "menu" },
      rows.map((row) => {
        const item = el("button", { type: "button", role: "menuitem" },
          el("span", { "data-font": "Black", class: "centred popup-name" }, texts.get(...row.text)),
          el("span", { "data-font": "Black", class: "cost" }, row.cost ? `${row.cost}${MONEY_POSTFIX}` : ""));
        item.style.gridRow = String((row.row ?? 0) + 1);
        // The focused row is drawn with the green font (tag 636), the others with the normal one.
        const font = (name) => item.querySelectorAll("[data-font]").forEach((span) => (span.dataset.font = name));
        item.addEventListener("pointerenter", () => font("Green"));
        item.addEventListener("pointerleave", () => font("Black"));
        item.addEventListener("click", (event) => {
          event.stopPropagation();
          closeBuildPopup();
          choose(row);
        });
        return item;
      }));
    popup.querySelectorAll(".popup-name").forEach((name) => name.style.setProperty("--w", POPUP_TEXT_WIDTH));
    popup.style.setProperty("--top", top);
    popup.style.setProperty("--step", BUILD_POPUP_ROW_STEP);
    const group = rows[0].text[0];
    if (group === MONUMENT_NAME_GROUP) {
      popup.style.setProperty("--strip", MONUMENT_STRIP.width);
      popup.style.setProperty("--edge", MONUMENT_STRIP.edge);
      popup.style.setProperty("--text-in", MONUMENT_STRIP.textIn);
    } else if (popupStripWidth !== null && (group === BUILDING_NAME_GROUP || group === UPGRADE_NAME_GROUP)) {
      popup.style.setProperty("--strip", popupStripWidth);
      if (group === UPGRADE_NAME_GROUP) popup.style.setProperty("--text-in", 0);
    }
    root.append(popup);
    showPausedBanner();
  };
  /**
   * While the build menu window is current only its rows, the build buttons and the problem button take a left
   * press (CityIngameDispatch, WindowCityBuildMenu): the map and the other sidebar buttons get none, and the click
   * that follows is swallowed too. A right press closes the menu, as does a touch outside it (a phone has no
   * right button).
   */
  addEventListener("pointerdown", (event) => {
    if (!popup) return;
    const right = event.button === 2;
    const live = [...expandedRadio, ...collapsedRadio];
    if (!right && (popup.contains(event.target) || live.some((node) => node.contains(event.target)))) return;
    event.stopImmediatePropagation();
    event.preventDefault();
    const follower = right ? "contextmenu" : "click";
    const swallow = (next) => { next.stopPropagation(); next.preventDefault(); };
    addEventListener(follower, swallow, { capture: true, once: true });
    setTimeout(() => removeEventListener(follower, swallow, { capture: true }), 600);
    if (right || event.pointerType === "touch") closeBuildPopup();
  }, { capture: true, signal: city.signal });

  const categoryButtons = [...frame.querySelectorAll("[data-category]")];
  /** Enables the build category buttons in the sidebar order (SidebarUpdateBuildButtons). */
  const setBuildEnabled = (enabled) => categoryButtons.forEach((node, index) => node.setEnabled(enabled[index] !== false));
  /** Starts the new-items animation of the expanded build buttons of these build menu groups (TutorialMenuCountsCompare). */
  const flashBuild = (categories) => categoryButtons
    .filter((node) => categories.includes(Number(node.dataset.category)))
    .forEach((node) => node.startAnimation());

  await setCategory(START_CATEGORY);
  setHint(null);
  update();
  return { update, follow, setPaused, menuOpen: () => openMenu !== null, drawWarnings, setOverlayCaption, setCategory, setBuildEnabled, flashBuild, setHint, minimap, closeMenu, openBuildPopup, closeBuildPopup };
}
