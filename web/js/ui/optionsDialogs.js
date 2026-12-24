/**
 * Options windows (display, sound, speed, difficulty, game options) over the city.
 * Original owners: game/ui/OptionsWindows.c (drawing), the option rows and arrow records of
 * WindowsCityUi.c, and SettingsActions.c (logic, ported to js/sim/settingsActions.js).
 *
 * Everything is placed at the original's coordinates in the 640 x 480 area. Right-click and the phone
 * back gesture leave a window like its cancel row (or like accept where it has none).
 */
import { GAME_OPTIONS_CLASS } from "./tickWindows.js";
import { el, hold, place } from "./dom.js";
import { nativeWindow } from "./dialogs.js";
import { locateRuntimeImage } from "../core/startup.js";
import {
  Adjust, SoundToggle, GAME_OPTION_COUNT, captureDefaults, toggleSound, adjustVolume,
  cancelSound, adjustScrollSpeed, adjustGameSpeed, cancelSpeed, isGameOptionEnabled, toggleGameOption,
} from "../sim/settingsActions.js";
import { switchDisplayMode } from "./displayMode.js";
import { saveSettings, applyMusicSettings } from "../core/settings.js";
import { holdable } from "./holdRepeat.js";

const DISPLAY_GROUP = 42;
const SPEED_GROUP = 45;
const SOUND_GROUP = 46;
const DIFFICULTY_GROUP = 153;
const GAME_OPTIONS_GROUP = 310;
const SoundText = Object.freeze({ Title: 0, Cancel: 9, CurrentState: 10, Volume: 11, Ok: 12 });
const SpeedText = Object.freeze({ Title: 0, Cancel: 1, GameSpeed: 2, ScrollSpeed: 3, Ok: 4 });
const DisplayText = Object.freeze({ Title: 0, FullScreen: 1, Windowed: 2, FirstMode: 3 });
const DifficultyText = Object.freeze({ Title: 0, Hint: 8 });
const GameOptionsText = Object.freeze({ Title: 0, Hint: 1, FirstOption: 2, Ok: 14, Cancel: 15 });
/** Texts of each sound channel when off and on (group 46). */
const SOUND_LABELS = {
  [SoundToggle.Music]: [1, 2],
  [SoundToggle.Speech]: [3, 4],
  [SoundToggle.Effects]: [5, 6],
  [SoundToggle.City]: [7, 8],
};
const SOUND_FIELDS = {
  [SoundToggle.Music]: ["soundMusicEnabled", "soundMusicVolume"],
  [SoundToggle.Speech]: ["soundSpeechEnabled", "soundSpeechVolume"],
  [SoundToggle.Effects]: ["soundEffectsEnabled", "soundEffectsVolume"],
  [SoundToggle.City]: ["soundCityEnabled", "soundCityVolume"],
};
const DIFFICULTY_LEVELS = 5;
const DISPLAY_MODES = 3;
/** Rows of the game options window (GameOptionsDraw labelY). */
const GAME_OPTION_ROWS = Object.freeze([116, 140, 164, 188, 212, 236, 260, 284, 308, 332, 356, 380, 428, 452]);
/** Arrow buttons: runtime images 16 (up) and 18 (down); each shows the previous image while pressed. */
const ArrowImage = Object.freeze({ Up: 16, Down: 18 });
/** Height of a small label, the drop of its text and the drop of bitmap text. */
const LABEL_HEIGHT = 20;
const LABEL_TEXT_DROP = 4;
const TEXT_DROP = 3;

/** A text at a drawing position (default font Black). */
function textAt(text, x, y, font = "Black") {
  return place(el("span", { "data-font": font }, text), x, y - TEXT_DROP);
}

/** Text centred over `width` pixels from x at a drawing position. */
function centredAt(text, x, y, width, font = "Black") {
  return place(el("span", { class: "centred", "data-font": font }, text), x, y - TEXT_DROP, width);
}

/** A percentage as the game draws numbers: a blank prefix, then the value and "%". */
function percent(value) {
  return ` ${value}%`;
}

/**
 * A small label row (LabelDrawAnimated): a button `blocks` wide at (x, y), focused under the pointer, holding its
 * text centred 4 pixels down over `textWidth` pixels starting at `textX`. Returns the button (its first child is the text).
 */
function labelRow(text, x, y, blocks, onclick, { textX = x, textWidth = blocks * 16, font = "Black" } = {}) {
  // The text belongs to the label button, placed from the button's corner; the button's own area takes the press.
  const caption = place(el("span", { class: "centred label-caption", "data-font": font }, text), textX - x, LABEL_TEXT_DROP - TEXT_DROP, textWidth);
  const row = place(el("button", { type: "button", class: "small-label", "data-label-style": "2", "aria-label": text, onclick }, caption), x, y, blocks * 16, LABEL_HEIGHT);
  return row;
}

/** Picture URL of a runtime image, or "" when it is not loaded. */
async function runtimeImageUrl(context, id) {
  const location = locateRuntimeImage(context.runtimeImages, id);
  return location ? ((await context.sprites.imageUrl(location.library, location.imageIndex)) ?? "") : "";
}

/** Loads the four arrow pictures once per context. */
async function arrowPictures(context) {
  context.optionArrows ??= Object.fromEntries(
    await Promise.all(
      [ArrowImage.Up, ArrowImage.Down].map(async (id) => [id, [await runtimeImageUrl(context, id), await runtimeImageUrl(context, id - 1)]]),
    ),
  );
  return context.optionArrows;
}

/** An arrow button (InfoSquareButtonsDraw) at (x, y); `image` is ArrowImage.Up or Down. */
function arrowButton(pictures, image, label, x, y, onclick) {
  const [normal, pressed] = pictures[image];
  const picture = el("img", { alt: "", src: normal });
  const node = el("button", { type: "button", class: "image-button", "aria-label": label, onclick }, picture);
  node.addEventListener("pointerdown", () => (picture.src = pressed || normal));
  for (const end of ["pointerup", "pointerleave", "pointercancel"]) node.addEventListener(end, () => (picture.src = normal));
  return place(holdable(node), x, y);
}

/** Panels of the options windows in blocks: sound, speed, display, difficulty and game options. */
const OPTION_PANELS = Object.freeze([[24, 18], [18, 14], [18, 12], [24, 12], [26, 28]]);
/** Widths in blocks of the small labels of the options windows. */
const OPTION_LABELS = Object.freeze([12, 14]);
/** Style of the options labels, and the focused style a label button shows under the pointer. */
const LABEL_STYLE = 2;
const LABEL_FOCUSED_STYLE = 1;

/**
 * Draws the pictures of the options windows while the city loads (arrows, panels and labels), so a window opened
 * from the menu shows at once, as the original has all its pictures in memory.
 * @param {object} context render context with the frame painter
 * @returns {Promise<void>} settles once the pictures are drawn
 */
export async function prepareOptionWindows(context) {
  const painter = context.framePainter;
  await Promise.all([
    arrowPictures(context),
    ...(painter ? OPTION_PANELS.map(([width, height]) => painter.panel("outer", width, height)) : []),
    ...(painter ? OPTION_LABELS.flatMap((blocks) => [LABEL_STYLE, LABEL_FOCUSED_STYLE].map((style) => painter.smallLabel(blocks, style, LABEL_HEIGHT))) : []),
  ]);
}

/** Saves the settings file in the background; a failed write is reported and the window still closes. */
function save(context) {
  return saveSettings(context.gameFolder, context.settings).catch((error) => console.error("Settings not saved", error));
}

/** Sound options (SoundOptionsDraw): four channel toggles with volumes, OK and Cancel. */
export async function openSoundOptions(context) {
  const { texts, settings } = context;
  const text = (entry) => texts.get(SOUND_GROUP, entry);
  const arrows = await arrowPictures(context);
  const defaults = captureDefaults(settings);
  const apply = () => applyMusicSettings(context.music, settings);
  const cancel = () => (cancelSound(settings, defaults), apply());
  return nativeWindow(
    (redraw, close) => [
      place(el("div", { class: "panel" }), 48, 80, 24 * 16, 18 * 16),
      centredAt(text(SoundText.Title), 96, 92, 288, "Title"),
      textAt(text(SoundText.CurrentState), 112, 142),
      textAt(text(SoundText.Volume), 336, 142),
      Object.values(SoundToggle).map((toggle, index) => {
        const [enabledField, volumeField] = SOUND_FIELDS[toggle];
        const [offText, onText] = SOUND_LABELS[toggle];
        const y = 162 + index * 30;
        // A toggle or an arrow changes only its text, so the text is redrawn in place and the window stays on screen.
        const volume = textAt(percent(settings[volumeField]), 370, y + 4);
        const adjust = (direction) => () => {
          adjustVolume(settings, toggle, direction);
          apply();
          volume.textContent = percent(settings[volumeField]);
        };
        const row = labelRow(text(settings[enabledField] ? onText : offText), 64, y, 14, () => {
          toggleSound(settings, toggle);
          apply();
          row.firstChild.textContent = text(settings[enabledField] ? onText : offText);
        });
        return [
          row,
          arrowButton(arrows, ArrowImage.Down, text(SoundText.Volume), 320, y - 2, adjust(Adjust.Down)),
          arrowButton(arrows, ArrowImage.Up, text(SoundText.Volume), 344, y - 2, adjust(Adjust.Up)),
          volume,
        ];
      }),
      labelRow(text(SoundText.Ok), 144, 296, 12, () => (close(), void save(context)), { textX: 128, textWidth: 224 }),
      labelRow(text(SoundText.Cancel), 144, 326, 12, () => (cancel(), close()), { textX: 128, textWidth: 224 }),
    ],
    cancel,
  );
}

/** Speed options (SpeedOptionsDraw): game and scroll speed with arrows, OK and Cancel. */
export async function openSpeedOptions(context) {
  const { texts, settings } = context;
  const text = (entry) => texts.get(SPEED_GROUP, entry);
  const arrows = await arrowPictures(context);
  const defaults = captureDefaults(settings);
  const cancel = () => cancelSpeed(settings, defaults);
  const speeds = [
    [SpeedText.GameSpeed, "gameSpeed", (direction) => adjustGameSpeed(settings, direction), 146],
    [SpeedText.ScrollSpeed, "scrollSpeed", (direction) => adjustScrollSpeed(settings, direction), 182],
  ];
  return nativeWindow(
    (redraw, close) => [
      place(el("div", { class: "panel" }), 96, 80, 18 * 16, 14 * 16),
      centredAt(text(SpeedText.Title), 128, 92, 224, "Title"),
      speeds.map(([label, field, adjust, y]) => {
        // An arrow changes only the percentage, so it is redrawn in place and the window stays on screen.
        const value = textAt(percent(settings[field]), 296, y);
        const step = (direction) => () => {
          adjust(direction);
          value.textContent = percent(settings[field]);
        };
        return [
          textAt(text(label), 144, y),
          arrowButton(arrows, ArrowImage.Down, text(label), 240, y - 6, step(Adjust.Down)),
          arrowButton(arrows, ArrowImage.Up, text(label), 264, y - 6, step(Adjust.Up)),
          value,
        ];
      }),
      labelRow(text(SpeedText.Ok), 144, 232, 12, () => (close(), void save(context)), { textX: 128, textWidth: 224 }),
      labelRow(text(SpeedText.Cancel), 144, 262, 12, () => (cancel(), close()), { textX: 128, textWidth: 224 }),
    ],
    cancel,
  );
}

/**
 * Display options (DisplayOptionsDraw): the full-screen toggle, the three display modes and accept.
 * The browser's full-screen mode stands for the original's; a display mode closes the window and switches the city screen
 * (SettingsPostDisplayMode with the F7 to F9 keys it posts).
 */
export function openDisplayOptions(context) {
  const { texts } = context;
  const text = (entry) => texts.get(DISPLAY_GROUP, entry);
  /** Switches the page in or out of full-screen mode. */
  const toggleFullScreen = async () => {
    if (document.fullscreenElement) await document.exitFullscreen();
    else await document.documentElement.requestFullscreen();
  };
  /** Display mode picked in the window, 0 for none. */
  let picked = 0;
  return nativeWindow((redraw, close) => [
    place(el("div", { class: "panel" }), 96, 80, 18 * 16, 12 * 16),
    centredAt(text(DisplayText.Title), 128, 94, 224, "Title"),
    labelRow(text(document.fullscreenElement ? DisplayText.Windowed : DisplayText.FullScreen), 128, 136, 14, () => toggleFullScreen().then(close, close)),
    Array.from({ length: DISPLAY_MODES + 1 }, (_, index) => labelRow(text(DisplayText.FirstMode + index), 128, 160 + index * 24, 14, () => {
      picked = index < DISPLAY_MODES ? index + 1 : 0;
      close();
    })),
  ]).then(() => (picked === 0 ? undefined : switchDisplayMode(context, picked)));
}

/**
 * Difficulty options (DifficultyOptionsDraw): the level between two arrows and the hint below.
 * @param {Object} context game context
 * @param {{adjusted?: () => void, closed?: () => void}} [hooks] the city's model reload after each step (native
 *   WindowsAdjustDifficulty on the city scene) and its close step (the player's difficulty capped at the selected one)
 * @returns {Promise<void>}
 */
export async function openDifficultyOptions(context, hooks = {}) {
  const { texts, settings } = context;
  const text = (entry) => texts.get(DIFFICULTY_GROUP, entry);
  const arrows = await arrowPictures(context);
  /** Raises (Adjust.Up) or lowers the difficulty one step (MapSelectionAdjustDifficulty). */
  const adjust = (direction) => {
    const step = direction === Adjust.Up ? 1 : -1;
    settings.difficulty = Math.min(DIFFICULTY_LEVELS - 1, Math.max(0, (settings.difficulty ?? 2) + step));
    hooks.adjusted?.();
  };
  /** Closes the window: the city caps the player's difficulty, then the settings are saved. */
  const closed = () => {
    hooks.closed?.();
    save(context);
  };
  // An arrow changes only the level name, so it is redrawn in place and the window stays on screen.
  const level = () => text((settings.difficulty ?? 2) + 1);
  const step = (direction, name) => () => {
    adjust(direction);
    name.textContent = level();
  };
  return nativeWindow(
    (redraw, close) => {
      const name = centredAt(level(), 80, 174, 224);
      return [
        place(el("div", { class: "panel" }), 48, 80, 24 * 16, 12 * 16),
        centredAt(text(DifficultyText.Title), 48, 94, 384, "Title"),
        name,
        arrowButton(arrows, ArrowImage.Up, text(DifficultyText.Title), 288, 166, step(Adjust.Up, name)),
        arrowButton(arrows, ArrowImage.Down, text(DifficultyText.Title), 312, 166, step(Adjust.Down, name)),
        // "Right-click to continue"; on phones the hint is a button holding its text that does the same.
        hold(place(el("button", { type: "button", class: "plain", "aria-label": text(DifficultyText.Hint), onclick: () => (close(), closed()) }), 48, 240, 384, 20),
          centredAt(text(DifficultyText.Hint), 48, 246, 384)),
      ];
    },
    closed,
  );
}

/** Game options (GameOptionsDraw): twelve message filters, enabled ones in the red font (638); OK and Cancel. */
export function openGameOptions(context) {
  const { texts, settings } = context;
  const text = (entry) => texts.get(GAME_OPTIONS_GROUP, entry);
  let flags = settings.messageFilter;
  return nativeWindow((redraw, close) => [
    place(el("div", { class: "panel" }), 32, 38, 26 * 16, 28 * 16),
    centredAt(text(GameOptionsText.Title), 48, 60, 384, "Title"),
    centredAt(text(GameOptionsText.Hint), 48, 95, 384),
    // A toggle changes only the font of its row, so the row is redrawn in place and the window stays on screen.
    Array.from({ length: GAME_OPTION_COUNT }, (_, index) => {
      const row = labelRow(text(GameOptionsText.FirstOption + index), 128, GAME_OPTION_ROWS[index], 14, () => {
        flags = toggleGameOption(flags, index);
        row.firstChild.dataset.font = isGameOptionEnabled(flags, index) ? "Red" : "Black";
      }, { font: isGameOptionEnabled(flags, index) ? "Red" : "Black" });
      return row;
    }),
    labelRow(text(GameOptionsText.Ok), 128, GAME_OPTION_ROWS[12], 14, () => {
      settings.messageFilter = flags;
      close();
      void save(context);
    }),
    labelRow(text(GameOptionsText.Cancel), 128, GAME_OPTION_ROWS[13], 14, close),
  ], undefined, GAME_OPTIONS_CLASS);
}

/**
 * Closes the game options without storing them: a mission that ends meanwhile shows its own window instead.
 * @param {{querySelectorAll: (selector: string) => ArrayLike<{close: () => void}>}} [root] document to look in
 * @returns {void}
 */
export function leaveGameOptions(root = document) {
  for (const dialog of root.querySelectorAll(`dialog.${GAME_OPTIONS_CLASS}[open]`)) dialog.close();
}

