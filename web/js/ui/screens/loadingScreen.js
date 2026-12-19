/**
 * Loading screen shown while start-up reads the game files. Original owners: StartupAssetSetup (stage pictures
 * Load1 to Load4 drawn after each sprite stage, then the expansion picture over the last stage) and the
 * loading progress of WindowsStartupHostLoadAssets. Once start-up finishes, the logo screen is shown.
 */
import { el, render } from "../dom.js";
import { applyUiTextures } from "../uiTextures.js";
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
  const url = URL.createObjectURL(await canvas.convertToBlob({ type: "image/png" }));
  urls.set(key, url);
  return url;
}

export const loadingScreen = {
  name: "loading",

  /** Shows the progress bar and loading pictures, runs start-up, then shows the logo screen. */
  async mount(root, context) {
    const urls = new Map();
    const stagePicture = el("img", { class: "loading-picture", alt: "" });
    const backgroundPicture = el("img", { class: "loading-background", alt: "", hidden: true });
    const label = el("p", { class: "loading-label", role: "status" });
    const bar = el("progress", { class: "loading-bar", max: 1, value: 0 });
    const failure = el("p", { class: "loading-error", role: "alert", hidden: true });
    render(
      root,
      el("div", { class: "loading" }, stagePicture, backgroundPicture, bar, label, failure),
    );

    let pictures = Promise.resolve();
    const onProgress = ({ fraction, message, stage, background }) => {
      bar.value = fraction;
      label.textContent = message;
      if (stage === null) return;
      pictures = pictures.then(async () => {
        stagePicture.src = (await pictureUrl(context, locateRuntimeImage(context.runtimeImages, LOADING_STAGE_IMAGE + stage), urls)) ?? "";
        if (background) {
          backgroundPicture.src = (await pictureUrl(context, locateLoadingBackground(context.runtimeImages), urls)) ?? "";
          backgroundPicture.hidden = backgroundPicture.src === "";
        }
      });
    };

    try {
      await runStartup(context, { onProgress });
      await pictures;
    } catch (error) {
      console.error(error);
      failure.textContent = `Start-up failed: ${error.message}`;
      failure.hidden = false;
      return;
    } finally {
      for (const url of urls.values()) URL.revokeObjectURL(url);
      urls.clear();
    }
    await applyUiTextures(context);
    await context.screens.show("logo");
  },
};
