/**
 * Loading screen shown while start-up reads the game files, drawn like the original:
 * - StartupAssetSetup clears the window to black at the first stage, then after each sprite stage draws
 *   the stage picture (Load1 to Load4, 641152, centred) and its status line of text group 11.
 * - DrawLoadingStatusText writes the status line in the system font, black on a white box with a
 *   one-pixel black border, 26 pixels of padding left and right and 11 above and below, centred
 *   horizontally with its top at three quarters of the free height.
 * - After the last stage the expansion picture is drawn over everything, hiding the status line.
 * - The models, campaign and tables that follow draw nothing; the window is cleared to black before
 *   the intro (WindowsStartupHostFinishLoading). There is no progress bar.
 */
import { canvasUrl } from "../../assets/pictureEncoder.js";
import { el, render } from "../dom.js";
import { applyUiTextures, trackUiScale } from "../uiTextures.js";
import { applyStartDisplayMode } from "../displayMode.js";
import { installClickSound } from "../clickSound.js";
import { installGameCursors } from "../gameCursor.js";
import {
  runStartup,
  locateRuntimeImage,
  locateLoadingBackground,
  LOADING_STAGE_IMAGE,
} from "../../core/startup.js";

/**
 * Returns a PNG blob URL of an image location ({library, imageIndex}), or null when there is none.
 * Results are cached in `urls` by library and index.
 */
async function pictureUrl(context, location, urls) {
  if (!location) return null;
  const key = `${location.library}#${location.imageIndex}`;
  if (urls.has(key)) return urls.get(key);
  const { width, height, data } = await context.sprites.decode(location.library, location.imageIndex);
  const canvas = new OffscreenCanvas(width, height);
  canvas.getContext("2d").putImageData(new ImageData(data, width, height), 0, 0);
  const url = await canvasUrl(canvas);
  urls.set(key, url);
  return url;
}

export const loadingScreen = {
  name: "loading",
  className: "loading-screen",

  /** Runs start-up while drawing the stage pictures and status lines, then shows the logo screen. */
  async mount(root, context) {
    trackUiScale();
    const urls = new Map();
    const picture = el("img", { class: "loading-picture", alt: "", hidden: true });
    // The status line uses the Windows system font (GDI TextOutA), not the game bitmap fonts.
    const status = el("p", { class: "loading-status", role: "status", hidden: true, "data-native-font": "" });
    const failure = el("p", { class: "loading-error", role: "alert", hidden: true });
    render(root, el("div", { class: "loading" }, picture, status, failure));

    /** Draws a picture over the window (the native draws into the same back buffer). */
    const showPicture = async (location) => {
      const url = await pictureUrl(context, location, urls);
      if (!url) return;
      picture.src = url;
      picture.hidden = false;
    };

    // Drawing is queued so pictures appear in stage order even though decoding is asynchronous.
    let drawing = Promise.resolve();
    const onProgress = ({ message, stage, background }) => {
      if (stage === null) return;
      drawing = drawing.then(async () => {
        await showPicture(locateRuntimeImage(context.runtimeImages, LOADING_STAGE_IMAGE + stage));
        status.textContent = message;
        status.hidden = message === "";
        if (background) {
          // LoadingScreenDrawBackground: the expansion picture covers the stage picture and the status.
          await showPicture(locateLoadingBackground(context.runtimeImages));
          status.hidden = true;
        }
      });
    };

    try {
      // The window loads its cursors when it is created, before the start-up assets (ApplicationWindowCreate).
      await installGameCursors(context.gameFolder);
      await runStartup(context, { onProgress });
      await drawing;
      await applyUiTextures(context);
      applyStartDisplayMode(context.settings);
      installClickSound(context);
    } catch (error) {
      console.error(error);
      failure.textContent = `Start-up failed: ${error.message}`;
      failure.hidden = false;
      return;
    } finally {
      for (const url of urls.values()) URL.revokeObjectURL(url);
      urls.clear();
    }
    // WindowsStartupHostFinishLoading clears the window to black before the intro.
    render(root);
    await context.screens.show("logo");
  },
};
