/**
 * Map selection for custom maps (Maps/*.map) and individual campaign missions.
 * Original owners: game/ui/CustomMapSelection.c, MapSelection*.c (MapSelectionActivate,
 * MapSelectionStart, MapSelectionBack), MapSelectionWindowDraw.c (DrawScenarioFacts, DrawBriefing).
 */
import { el, render, button } from "../dom.js";
import { ListView } from "../listView.js";
import { setMenuBackground, mapSelectionImage, MenuImage } from "../menuImages.js";
import { parseScenarioFile, scenarioInfo, scenarioRating } from "../../assets/saveFile.js";
import { parseMapDescription } from "../../assets/mapDescription.js";
import { scenarioFactLines } from "../scenarioFacts.js";
import { individualMissionEntries, loadCampaignMissionInfo } from "../../sim/campaign.js";

const MAPS_FOLDER = "Maps";
const MAP_EXTENSION = ".map";

/** Buttons of the panel (group 44). */
const Text = Object.freeze({
  Exit: [44, 217],
  StartMission: [44, 218],
  ShowPriorResults: [44, 220],
  ShowObjectives: [44, 221],
});

/** Lists custom maps by file name (scan order of the original is not sorted; we sort by name). */
async function customMapEntries(gameFolder) {
  const files = await gameFolder.list(MAPS_FOLDER, MAP_EXTENSION);
  return files.map((file) => ({ kind: "custom", name: file.slice(0, -MAP_EXTENSION.length) }));
}

/** Loads a custom map's scenario info and its optional description text file. */
async function loadCustomMapInfo(gameFolder, name) {
  const info = scenarioInfo(parseScenarioFile(await gameFolder.readBytes(`${MAPS_FOLDER}/${name}${MAP_EXTENSION}`)));
  const description = await gameFolder.tryReadBytes(`${MAPS_FOLDER}/${name}.txt`);
  return {
    ...info,
    rating: scenarioRating(info),
    description: description ? parseMapDescription(description).description : info.briefDescription,
  };
}

/** Renders the fact lines of the selected scenario. */
function factList(texts, lines) {
  return el(
    "ul",
    { class: "scenario-facts" },
    lines.map(({ text, value, suffix, highlight }) =>
      el(
        "li",
        { class: highlight ? "highlight" : null },
        value !== undefined ? `${value.toLocaleString()} ` : "",
        texts.get(...text),
        suffix ? ` ${texts.get(...suffix)}` : "",
      ),
    ),
  );
}

export const mapSelectionScreen = {
  name: "map-selection",

  /**
   * `params.list` is "custom" or "campaign"; `params.returnTo` is the screen Back opens
   * (the front menu when entered from there, otherwise the family menu).
   */
  async mount(root, context, { list = "custom", returnTo = "main-menu" } = {}) {
    const { texts, gameFolder, settings } = context;
    await setMenuBackground(root, context, MenuImage.FamilyMenu);
    const entries =
      list === "custom" ? await customMapEntries(gameFolder) : individualMissionEntries(context.campaign);

    const picture = el("img", { class: "scenario-picture", alt: "" });
    const details = el("div", { class: "scenario-details" });
    const startButton = button(texts.get(...Text.StartMission), () => start(), { disabled: true });
    let selected = null;

    /** Shows the selected entry (MapSelectionActivate). */
    const activate = async (entry) => {
      const info =
        entry.kind === "custom" ? await loadCustomMapInfo(gameFolder, entry.name) : await loadCampaignMissionInfo(context, entry);
      selected = { entry, info };
      const image = mapSelectionImage(info.scenarioImageId);
      picture.src = await context.sprites.groupUrl(image.library, image.group, image.offset).catch(() => "");
      render(
        details,
        el("h2", {}, info.title || entry.name),
        el("p", {}, info.description ?? ""),
        factList(texts, scenarioFactLines(info, { difficulty: settings?.difficulty ?? 2, invasionCount: info.invasionCount ?? 0, rating: info.rating ?? 0 })),
      );
      startButton.disabled = false;
    };

    /** Starts the selected scenario (MapSelectionStart): campaign missions run as replays. */
    const start = () => {
      if (!selected) return;
      context.music.stop();
      const { entry } = selected;
      context.screens.show(
        "city",
        entry.kind === "custom"
          ? { mapPath: `${MAPS_FOLDER}/${entry.name}${MAP_EXTENSION}`, isCustomScenario: true }
          : { missionIndex: entry.missionIndex, isReplay: true },
      );
    };

    const listView = new ListView({
      renderItem: (entry) => entry.label ?? entry.name,
      onSelect: (entry) => activate(entry),
      onActivate: () => start(),
    });
    listView.setItems(entries);

    render(
      root,
      el(
        "div",
        { class: "panel map-selection" },
        el("div", { class: "map-list" }, listView.element),
        el("div", { class: "map-info" }, picture, details),
        el("div", { class: "button-row" }, startButton, button(texts.get(...Text.Exit), () => context.screens.show(returnTo))),
      ),
    );
    if (entries.length) listView.select(0);
  },
};
