/**
 * Options windows (display, sound, speed, difficulty, game options) as modal dialogs.
 * Original owners: game/ui/OptionsWindows.c (drawing), SettingsActions.c (logic, ported to
 * js/sim/settingsActions.js). In the original they are opened from the city and return to it.
 */
import { el, button } from "./dom.js";
import { CommonText } from "./popups.js";
import {
  Adjust, SoundToggle, GAME_OPTION_COUNT, captureDefaults, toggleSound, adjustVolume,
  cancelSound, adjustScrollSpeed, cancelSpeed, isGameOptionEnabled, toggleGameOption,
} from "../sim/settingsActions.js";
import { saveSettings, applyMusicSettings } from "../core/settings.js";

const DisplayText = { Title: [42, 0], FullScreen: [42, 1], Windowed: [42, 2] };
const SpeedText = { Title: [45, 0], Cancel: [45, 1], GameSpeed: [45, 2], ScrollSpeed: [45, 3], Ok: [45, 4] };
const SoundText = { Title: [46, 0], Cancel: [46, 9], CurrentState: [46, 10], Volume: [46, 11], Ok: [46, 12] };
/** Sound toggle labels: [off, on] text ids per toggle (group 46). */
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
const DIFFICULTY_GROUP = 153;
const DifficultyText = { Title: [153, 0], GodsOff: [153, 6], GodsOn: [153, 7] };
const GAME_OPTIONS_GROUP = 310;
const GameOptionsText = { Title: [310, 0], Hint: [310, 1], Ok: [310, 14], Cancel: [310, 15] };
/** Difficulty levels: very easy (0) to very hard (4). */
const DIFFICULTY_LEVELS = 5;

/** Opens a <dialog> whose content is rebuilt by `draw()` after every change; resolves when closed. */
function openOptionsDialog(draw) {
  return new Promise((resolve) => {
    const dialog = el("dialog", { class: "options-dialog" });
    const redraw = () => dialog.replaceChildren(...draw(redraw, () => dialog.close()));
    dialog.addEventListener("close", () => (dialog.remove(), resolve()));
    redraw();
    document.body.append(dialog);
    dialog.showModal();
  });
}

/** A row with a label and −/+ buttons around a percentage value. */
function percentRow(label, value, onAdjust) {
  return el(
    "div",
    { class: "option-row" },
    el("span", {}, label),
    button("−", () => onAdjust(Adjust.Down), { className: "arrow" }),
    el("output", {}, `${value}%`),
    button("+", () => onAdjust(Adjust.Up), { className: "arrow" }),
  );
}

/** Sound options: four toggles with volumes; Cancel restores the values from opening. */
export function openSoundOptions(context) {
  const { texts, settings } = context;
  const defaults = captureDefaults(settings);
  const apply = ({ stopStream } = {}) => {
    applyMusicSettings(context.music, settings);
    void stopStream; // speech and city streams are not played by the menus yet
  };
  return openOptionsDialog((redraw, close) => [
    el("h2", {}, texts.get(...SoundText.Title)),
    el("p", {}, texts.get(...SoundText.CurrentState), " / ", texts.get(...SoundText.Volume)),
    ...Object.values(SoundToggle).map((toggle) => {
      const [enabledField, volumeField] = SOUND_FIELDS[toggle];
      const [offText, onText] = SOUND_LABELS[toggle];
      const label = texts.get(46, settings[enabledField] ? onText : offText);
      return el(
        "div",
        { class: "option-row" },
        button(label, () => (apply(toggleSound(settings, toggle)), redraw())),
        percentRow("", settings[volumeField], (direction) => (adjustVolume(settings, toggle, direction), apply(), redraw())),
      );
    }),
    el(
      "div",
      { class: "dialog-buttons" },
      button(texts.get(...SoundText.Ok), async () => (await saveSettings(context.gameFolder, settings), close())),
      button(texts.get(...SoundText.Cancel), () => (apply(cancelSound(settings, defaults)), close())),
    ),
  ]);
}

/** Speed options: game and scroll speed; Cancel restores both. */
export function openSpeedOptions(context) {
  const { texts, settings } = context;
  const defaults = captureDefaults(settings);
  return openOptionsDialog((redraw, close) => [
    el("h2", {}, texts.get(...SpeedText.Title)),
    percentRow(texts.get(...SpeedText.GameSpeed), settings.gameSpeed, (direction) => {
      context.adjustGameSpeed?.(settings, direction);
      redraw();
    }),
    percentRow(texts.get(...SpeedText.ScrollSpeed), settings.scrollSpeed, (direction) => (adjustScrollSpeed(settings, direction), redraw())),
    el(
      "div",
      { class: "dialog-buttons" },
      button(texts.get(...SpeedText.Ok), async () => (await saveSettings(context.gameFolder, settings), close())),
      button(texts.get(...SpeedText.Cancel), () => (cancelSpeed(settings, defaults), close())),
    ),
  ]);
}

/** Display options: the browser's full-screen mode replaces the original resolutions. */
export function openDisplayOptions(context) {
  const { texts } = context;
  return openOptionsDialog((redraw, close) => [
    el("h2", {}, texts.get(...DisplayText.Title)),
    button(texts.get(...(document.fullscreenElement ? DisplayText.Windowed : DisplayText.FullScreen)), async () => {
      if (document.fullscreenElement) await document.exitFullscreen();
      else await document.documentElement.requestFullscreen();
      close();
    }),
    button(texts.get(...CommonText.Cancel), close),
  ]);
}

/** Difficulty and gods options. */
export function openDifficultyOptions(context) {
  const { texts, settings } = context;
  return openOptionsDialog((redraw, close) => [
    el("h2", {}, texts.get(...DifficultyText.Title)),
    el(
      "div",
      { class: "choice-list", role: "radiogroup" },
      Array.from({ length: DIFFICULTY_LEVELS }, (_, level) =>
        button(texts.get(DIFFICULTY_GROUP, level + 1), () => ((settings.difficulty = level), redraw()), {
          className: settings.difficulty === level ? "selected" : "",
        }),
      ),
    ),
    button(texts.get(...(settings.godsEnabled ? DifficultyText.GodsOn : DifficultyText.GodsOff)), () => {
      settings.godsEnabled = settings.godsEnabled ? 0 : 1;
      redraw();
    }),
    button(texts.get(...CommonText.Ok), async () => (await saveSettings(context.gameFolder, settings), close())),
  ]);
}

/** Game options: twelve message filters; OK keeps the flags, Cancel discards them. */
export function openGameOptions(context) {
  const { texts, settings } = context;
  let flags = settings.messageFilter;
  return openOptionsDialog((redraw, close) => [
    el("h2", {}, texts.get(...GameOptionsText.Title)),
    el("p", {}, texts.get(...GameOptionsText.Hint)),
    el(
      "div",
      { class: "choice-list" },
      Array.from({ length: GAME_OPTION_COUNT }, (_, index) =>
        button(texts.get(GAME_OPTIONS_GROUP, index + 2), () => ((flags = toggleGameOption(flags, index)), redraw()), {
          className: isGameOptionEnabled(flags, index) ? "selected" : "",
        }),
      ),
    ),
    el(
      "div",
      { class: "dialog-buttons" },
      button(texts.get(...GameOptionsText.Ok), async () => {
        settings.messageFilter = flags;
        await saveSettings(context.gameFolder, settings);
        close();
      }),
      button(texts.get(...GameOptionsText.Cancel), close),
    ),
  ]);
}
