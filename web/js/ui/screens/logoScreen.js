/**
 * Logo screen after start-up: plays the intro movie, then shows the title picture with "Click to Start".
 * Original owners: WindowsStartupHostPlayIntro and VideoPlayer.c (a key press or left click ends the movie),
 * LogoWindowDraw in MenuScreens.c (menu music and picture), StartupWindowTransition.c and InputDispatchPartial.c
 * (the logo window leaves for the front menu when a mouse button is released; keys do nothing there).
 */
import { el, render, place } from "../dom.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { mediaUrl } from "../../assets/media.js";
import { findIntroVideo } from "../../core/startup.js";
import { MENU_MUSIC } from "./frontMenuScreen.js";

/** Text group and entry of "Click to Start". */
const CLICK_TO_START = [13, 7];
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;

/**
 * Plays the intro movie full-screen; resolves when it ends, fails, or the player presses a key or the left button.
 * Resolves at once when the movie is missing (for example when no .mp4 stands in for the .bik).
 */
async function playIntro(root, context) {
  const path = await findIntroVideo(context.gameFolder, globalThis.innerHeight, context.settings);
  const url = path && (await mediaUrl(context.gameFolder, path));
  if (!url) return;
  const video = el("video", { class: "fullscreen-video", src: url, autoplay: true });
  render(root, video);
  await new Promise((resolve) => {
    const controller = new AbortController();
    const { signal } = controller;
    const finish = () => {
      video.pause();
      controller.abort();
      resolve();
    };
    video.addEventListener("ended", finish, { signal });
    video.addEventListener("error", finish, { signal });
    globalThis.addEventListener("keydown", finish, { signal });
    root.addEventListener("mousedown", (event) => {
      if (event.button === 0) finish();
    }, { signal });
  });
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
