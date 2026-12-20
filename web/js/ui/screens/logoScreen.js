/**
 * Logo screen after start-up: plays the intro movie, then shows the title picture with "Click to Start".
 * Original owners: WindowsStartupHostPlayIntro and VideoPlayer.c (binkPlayer.js),
 * LogoWindowDraw in MenuScreens.c (menu music and picture), StartupWindowTransition.c and InputDispatchPartial.c
 * (the logo window leaves for the front menu when a mouse button is released; keys do nothing there).
 */
import { el, render, place } from "../dom.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { introVideoPath } from "../../core/startup.js";
import { playBinkMovie } from "../binkPlayer.js";
import { MENU_MUSIC } from "./frontMenuScreen.js";

/** Text group and entry of "Click to Start". */
const CLICK_TO_START = [13, 7];
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;

/** Height of the game screen, which picks the intro movie (WindowsStartupHostPlayIntro). */
const SCREEN_HEIGHT = 480;

/** Plays the intro movie; a missing movie is skipped. */
async function playIntro(root, context) {
  await playBinkMovie(root, context, introVideoPath(context.settings, SCREEN_HEIGHT));
}

export const logoScreen = {
  name: "logo",

  /** Plays the intro, then shows the title picture; a mouse press and release on it opens the front menu. */
  async mount(root, context) {
    root.style.backgroundImage = "";
    await playIntro(root, context);
    await setMenuBackground(root, context, MenuImage.Logo);
    if (context.settings?.soundMusicEnabled ?? 1) context.music.play(MENU_MUSIC);
    // "Click to Start" in the small font tinted white, centred over 320 pixels at y 462 (LogoWindowDraw).
    render(
      root,
      el("div", { class: "native-frame" }, place(el("span", { class: "centred white-tint", "data-font": "Small" }, context.texts.get(...CLICK_TO_START)), 160, 462 - TEXT_DROP, 320)),
    );

    this.controller = new AbortController();
    const { signal } = this.controller;
    let armed = false;
    root.addEventListener("pointerdown", () => {
      armed = true;
    }, { signal });
    root.addEventListener("pointerup", () => {
      if (armed) context.screens.show("front-menu");
    }, { signal });
  },

  /** Removes the pointer listeners. */
  unmount() {
    this.controller?.abort();
  },
};
