/**
 * Map selection for custom maps (Maps/*.map) and individual campaign missions.
 * Original owners: game/ui/CustomMapSelection.c (MapSelectionActivate, MapSelectionStart,
 * MapSelectionBack, MapSelectionAdjustDifficulty), MapSelectionListDraw.c and
 * MapSelectionWindowDraw.c (DrawScenarioFacts, DrawBriefing).
 *
 * Everything is placed at the original's coordinates over the 1024 x 768 picture.
 */
import { el, render, button, place } from "../dom.js";
import { ListView } from "../listView.js";
import { GameFont } from "../gameFont.js";
import { setMenuBackground, mapSelectionImage } from "../menuImages.js";
import { imageButton } from "../uiTextures.js";
import { listScrollbar } from "../scrollbar.js";
import { parseScenarioFile, scenarioInfo, scenarioRating } from "../../assets/saveFile.js";
import { parseMapDescription } from "../../assets/mapDescription.js";
import { compareFileNames } from "../../core/profiles.js";
import { scenarioFactLines } from "../scenarioFacts.js";
import { individualMissionEntries, loadCampaignMissionInfo } from "../../sim/campaign.js";

const MAPS_FOLDER = "Maps";
const MAP_EXTENSION = ".map";
/** Rows that Page Up and Page Down move the list (PageKey). */
const MAP_PAGE_ROWS = 15;

/** Pictures of the two lists (1024 x 768): the campaign picture and the night picture of custom maps. */
const CAMPAIGN_BACKGROUND = { group: 33, offset: 0 };
const CUSTOM_BACKGROUND = { group: 32, offset: 0 };
/** Picture of the custom maps when the mission editor picks one. */
const EDITOR_BACKGROUND = { group: 15, offset: 0 };

/** Texts of group 44. */
const Text = Object.freeze({
  GoToCity: [44, 136],
  EditMap: [44, 214],
  PlayMission: [44, 215],
  Exit: [44, 217],
  ShowPriorResults: [44, 220],
  ShowObjectives: [44, 221],
});
/** "Explore History" title (group 293) and the list toggles (group 294). */
const TITLE_TEXT = [293, 6];
const TOGGLE_TEXT = Object.freeze({ IndividualMissions: [294, 38], Campaigns: [294, 39] });
/** Mission briefing texts (297, one per mission) and the note of a mission not played yet (305). */
const BRIEFING_GROUP = 297;
const NOT_PLAYED_TEXT = [305, 0];
/** Prior-result lines (group 298) and difficulty names (group 153). */
const RESULT_GROUP = 298;
const Result = Object.freeze({ Culture: 0, Prosperity: 1, Kingdom: 3, Population: 4, Treasury: 5, Years: 6, Difficulty: 7, Score: 8, YearsSuffix: 9 });
const DIFFICULTY_GROUP = 153;
/** "BC" and "AD" (group 20). */
const ERA_GROUP = 20;

/** Layout of each list: first row, row count, picture and up-arrow heights (MapSelectionNativeButtonLayout). */
const LAYOUT = Object.freeze({
  campaign: { top: 252, rows: 13, pictureY: 56, upY: 247 },
  custom: { top: 220, rows: 15, pictureY: 36, upY: 215 },
});
const SCROLL_DOWN = Object.freeze({ x: 282, y: 435 });
const EXIT_ICON = Object.freeze({ x: 335, y: 440, tag: 365, offset: 4 });
const START_ARROW = Object.freeze({ x: 600, y: 440, tag: 461, offset: 0 });
/** Difficulty buttons of custom maps: harder (tag 481) and easier (tag 285), 17 x 17 pixels. */
const DIFFICULTY_UP = Object.freeze({ x: 368, y: 392, tag: 481, offset: 0 });
const DIFFICULTY_DOWN = Object.freeze({ x: 385, y: 392, tag: 285, offset: 0 });
const DIFFICULTY_COUNT = 5;
/** Explore-mode list toggles and the objectives toggle (250 x 23 at (350, 410)). */
const LIST_TOGGLES = Object.freeze([[32, 208, 192, 233], [195, 208, 288, 233]]);
const INFO_TOGGLE = Object.freeze([350, 410, 600, 433]);
/** Columns of the information panel. */
const INFO_X = 335;
const INFO_WIDTH = 260;
const WRAP_X = 345;
const BRIEFING_WIDTH = 270;
const NUMBER_X = 410;
/** First row of the goals and of the required monuments, and the step between rows (DrawScenarioFacts). */
const GOAL_Y = 245;
const REQUIREMENT_Y = 341;
const GOAL_STEP = 16;
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;

/** Places an element from a [left, top, right, bottom] rectangle. */
function placeRect(element, [left, top, right, bottom]) {
  return place(element, left, top, right - left, bottom - top);
}

/** A line of text at the original drawing position (x, y); centred in `width`, or wrapped at `wrap`. */
function textAt(text, x, y, { width, font, wrap } = {}) {
  const element = el(wrap ? "p" : "span", {}, text);
  if (wrap) {
    element.className = "wrapped";
    element.dataset.wrap = String(wrap);
  } else if (width) element.className = "centred";
  if (font) element.dataset.font = font;
  return place(element, x, y - TEXT_DROP, width ?? wrap);
}

/** Lists custom maps by file name in the order of the game (MapSelectionLoad). */
async function customMapEntries(gameFolder) {
  const files = await gameFolder.list(MAPS_FOLDER, MAP_EXTENSION);
  const names = files.map((file) => file.slice(0, -MAP_EXTENSION.length)).sort(compareFileNames);
  return names.map((name) => ({ kind: "custom", name }));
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

/**
 * The start year at (410, 105) as BitmapTextDrawYearNative writes it: " 3500 " and "BC" 8 pixels back from the pen,
 * or "AD" and " 30 ". Resolves to a function that makes the two texts.
 */
async function yearTexts({ texts, fonts }, year) {
  const number = ` ${Math.abs(year)} `;
  const [first, second, back] = year < 0 ? [number, texts.get(ERA_GROUP, 0), 8] : [texts.get(ERA_GROUP, 1), number, 0];
  const secondX = NUMBER_X + (await fonts.penAdvance(first, GameFont.Green)) - back;
  return () => [textAt(first, NUMBER_X, 105, { font: "Green" }), textAt(second, secondX, 105, { font: "Green" })];
}

/** DrawScenarioFacts: climate, size, enemies, rating, the win conditions and the difficulty (not for the mission editor). */
function scenarioFacts(texts, info, difficulty, editorActive) {
  const lines = scenarioFactLines(info, { editorActive, difficulty, invasionCount: info.invasionCount ?? 0, rating: info.rating ?? 0 });
  const elements = [];
  lines.forEach((line, index) => {
    const label = texts.get(...line.text);
    if (index < 4) elements.push(textAt(label, INFO_X, 125 + index * 20, { width: INFO_WIDTH, font: "Green" }));
    else if (line.wrapped) elements.push(textAt(label, WRAP_X, 225, { wrap: INFO_WIDTH, font: "Green" }));
    else if (line.highlight) elements.push(textAt(label, INFO_X, 217, { width: INFO_WIDTH, font: "White" }));
    else if (line.suffix) elements.push(textAt(`${label} ${texts.get(...line.suffix)}`, NUMBER_X, 392, { font: "Green" }));
    else if (line.value !== undefined) {
      // Goal: the number with its blank prefix and a space after it, then the label (Goal in the C draw).
      elements.push(textAt(` ${line.value}  ${label}`, NUMBER_X, GOAL_Y + line.row * GOAL_STEP, { font: "Green" }));
    } else {
      elements.push(textAt(label, 350, REQUIREMENT_Y + line.row * GOAL_STEP, { width: INFO_WIDTH, font: "Green" }));
    }
  });
  return elements;
}

/** DrawBriefing: the mission's briefing and the family's best result in it. */
function priorResults(texts, missionIndex, record, goals) {
  const line = (entry, value, y, { suffix = "", font = "Green" } = {}) =>
    textAt(`${texts.get(RESULT_GROUP, entry)} ${value} ${suffix}`, WRAP_X, y, { width: BRIEFING_WIDTH, font });
  return [
    textAt(texts.get(BRIEFING_GROUP, missionIndex), WRAP_X, 125, { wrap: BRIEFING_WIDTH, font: "Green" }),
    goals.culture ? line(Result.Culture, record.ratingCulture, 285) : null,
    goals.prosperity ? line(Result.Prosperity, record.ratingProsperity, 301) : null,
    goals.kingdom ? line(Result.Kingdom, record.ratingKingdom, 317) : null,
    goals.population ? line(Result.Population, record.population, 333) : null,
    line(Result.Treasury, record.treasury, 349),
    textAt(`${texts.get(RESULT_GROUP, Result.Difficulty)} ${texts.get(DIFFICULTY_GROUP, record.difficulty + 1)}`, INFO_X, 365, { width: BRIEFING_WIDTH, font: "Green" }),
    line(Result.Years, Math.trunc(record.months / 12), 381, { suffix: texts.get(RESULT_GROUP, Result.YearsSuffix) }),
    line(Result.Score, record.score, 397, { font: "White" }),
  ];
}

export const mapSelectionScreen = {
  name: "map-selection",

  /**
   * `params.list` is "custom" or "campaign"; `params.returnTo` is the screen Back opens
   * (the front menu when the mission editor picks a map, otherwise always the family menu, HostMapSelectionBack). `params.editor` picks the map
   * for the mission editor (native editorActive).
   */
  async mount(root, context, { list = "custom", returnTo = "main-menu", editor = false } = {}) {
    const { texts, gameFolder } = context;
    const settings = (context.settings ??= {});
    const campaign = list === "campaign";
    const layout = LAYOUT[campaign ? "campaign" : "custom"];
    root.classList.add("wide-backdrop");
    await setMenuBackground(root, context, campaign ? CAMPAIGN_BACKGROUND : editor ? EDITOR_BACKGROUND : CUSTOM_BACKGROUND);
    const entries = campaign ? individualMissionEntries(context.campaign) : await customMapEntries(gameFolder);

    const picture = place(el("img", { alt: "" }), 78, layout.pictureY)
    picture.onload = () => place(picture, 78, layout.pictureY, picture.naturalWidth, picture.naturalHeight);
    const information = el("div", { class: "map-information" });
    // Campaign missions open on the family's prior results; custom maps show their objectives.
    let showObjectives = !campaign;
    let selected = null;
    /** Harder and easier buttons, hidden with the prior results (MapSelectionDifficultyButtonsVisible). */
    let difficultyButtons = [];

    /** Draws the information column of the selected entry (MapSelectionWindowDraw). */
    const drawInformation = () => {
      if (!selected) return render(information);
      const { entry, info, year } = selected;
      const record = context.profile?.missionRecords?.[entry.missionIndex];
      const goals = {
        culture: info.goals?.culture?.enabled,
        prosperity: info.goals?.prosperity?.enabled,
        kingdom: info.goals?.kingdom?.enabled,
        population: info.population?.enabled,
      };
      const infoCaption = campaign ? textAt(texts.get(...(showObjectives ? Text.ShowPriorResults : Text.ShowObjectives)), 354, 414, { width: 250, font: "Green" }) : null;
      // The caption lies over the toggle; only the toggle's own area takes the press.
      infoCaption?.classList.add("label-caption");
      for (const control of difficultyButtons) control.hidden = !showObjectives;
      let body;
      if (showObjectives) body = scenarioFacts(texts, info, settings.difficulty ?? 2, editor);
      else if (!record?.score) body = [textAt(texts.get(...NOT_PLAYED_TEXT), WRAP_X, 125, { wrap: INFO_WIDTH, font: "Green" })];
      else body = priorResults(texts, entry.missionIndex, record, goals);
      render(
        information,
        // The entry's name, then the scenario's own title in the highlight font.
        textAt(entry.name, INFO_X, 65, { width: INFO_WIDTH, font: "Green" }),
        textAt(info.title ?? "", INFO_X, 85, { width: INFO_WIDTH, font: "White" }),
        year(),
        body,
        infoCaption,
      );
    };

    /** Shows the selected entry (MapSelectionActivate). */
    const activate = async (entry) => {
      const info = entry.kind === "custom" ? await loadCustomMapInfo(gameFolder, entry.name) : await loadCampaignMissionInfo(context, entry);
      selected = { entry, info, year: await yearTexts(context, info.startYear ?? 0) };
      // A scenario without a picture (a negative id) draws none.
      const image = mapSelectionImage(info.scenarioImageId);
      picture.hidden = !image;
      if (image) picture.src = await context.sprites.groupUrl(image.library, image.group, image.offset).catch(() => "");
      drawInformation();
    };

    /** Starts the selected scenario (MapSelectionStart): campaign missions run as replays. */
    const start = () => {
      if (!selected) return;
      context.music.stop();
      const { entry } = selected;
      if (editor) return void context.screens.show("editor", { mapPath: `${MAPS_FOLDER}/${entry.name}${MAP_EXTENSION}` });
      context.screens.show(
        "city",
        entry.kind === "custom"
          ? { mapPath: `${MAPS_FOLDER}/${entry.name}${MAP_EXTENSION}`, isCustomScenario: true }
          : { missionIndex: entry.missionIndex, isReplay: true },
      );
    };
    const back = () => context.screens.show(returnTo);

    /** Raises or lowers the difficulty one step within very easy .. very hard (MapSelectionAdjustDifficulty). */
    const adjustDifficulty = (step) => {
      settings.difficulty = Math.min(DIFFICULTY_COUNT - 1, Math.max(0, (settings.difficulty ?? 2) + step));
      drawInformation();
    };

    const listView = new ListView({
      renderItem: (entry) => entry.label ?? entry.name,
      onSelect: (entry) => activate(entry),
      onActivate: () => start(),
      visibleRows: layout.rows,
      exclusiveFocus: true,
    });
    listView.setItems(entries);
    // MapSelectionListDraw: inner panel of 16 blocks at (15, first row - 15), one row taller than the list.
    const listPanel = place(listView.element, 15, layout.top - 15, 256, (layout.rows + 1) * 16);
    listPanel.classList.add("map-list");

    const scrollbar = await listScrollbar(context, listView, {
      up: { x: 282, y: layout.upY },
      down: SCROLL_DOWN,
      track: { x: 286, y: layout.top + 22, widthBlocks: 2, heightBlocks: layout.rows - 3 },
      thumb: { x: 289, y: layout.top + 25 },
      travel: layout.rows * 16 - 76,
      drag: { left: 280, right: 312, top: layout.top + 25, bottom: layout.top + 50 + layout.rows * 16 - 76, origin: layout.top + 25, range: layout.rows * 16 - 76 },
      rows: layout.rows,
      pageRows: MAP_PAGE_ROWS,
    });

    const exit = place(await imageButton(context, EXIT_ICON, texts.get(...Text.Exit), back), EXIT_ICON.x, EXIT_ICON.y);
    difficultyButtons = editor ? [] : [
      place(await imageButton(context, DIFFICULTY_UP, "+", () => adjustDifficulty(1)), DIFFICULTY_UP.x, DIFFICULTY_UP.y),
      place(await imageButton(context, DIFFICULTY_DOWN, "-", () => adjustDifficulty(-1)), DIFFICULTY_DOWN.x, DIFFICULTY_DOWN.y),
    ];
    for (const control of difficultyButtons) control.hidden = !showObjectives;
    const footer = campaign
      ? [exit, textAt(texts.get(...Text.Exit), 380, 446), textAt(texts.get(...Text.PlayMission), 460, 446)]
      : [
          exit,
          editor ? textAt(texts.get(...Text.EditMap), 490, 446) : textAt(texts.get(...Text.GoToCity), 505, 446),
        ];
    const toggles = campaign
      ? [
          // "Individual Missions" is the current view, drawn selected; "Campaigns" returns to the periods.
          placeRect(button(texts.get(...TOGGLE_TEXT.IndividualMissions), () => {}, { className: "selected" }), LIST_TOGGLES[0]),
          placeRect(button(texts.get(...TOGGLE_TEXT.Campaigns), () => context.screens.show("campaign-menu")), LIST_TOGGLES[1]),
          placeRect(
            button("", () => {
              showObjectives = !showObjectives;
              drawInformation();
            }, { className: "info-toggle" }),
            INFO_TOGGLE,
          ),
        ]
      : [];
    // The two list toggles count as focused list buttons, so the selected row loses its highlight under them.
    for (const toggle of toggles.slice(0, 2)) {
      toggle.addEventListener("pointerenter", () => listView.setButtonFocused(true));
      toggle.addEventListener("pointerleave", () => listView.setButtonFocused(false));
    }

    render(
      root,
      el(
        "div",
        { class: `native-frame map-selection ${campaign ? "campaign" : "custom"}` },
        campaign ? place(el("h1", {}, texts.get(...TITLE_TEXT)), 20, 17 - TEXT_DROP, 600) : null,
        picture,
        toggles,
        listPanel,
        scrollbar,
        information,
        difficultyButtons,
        footer,
        place(await imageButton(context, START_ARROW, texts.get(...(campaign ? Text.PlayMission : editor ? Text.EditMap : Text.GoToCity)), start), START_ARROW.x, START_ARROW.y),
      ),
    );
    context.screens.setBack(back);
    if (entries.length) await listView.select(0);
    listView.element.focus({ preventScroll: true });
  },
};
