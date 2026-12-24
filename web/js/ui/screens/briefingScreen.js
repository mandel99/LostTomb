/**
 * Mission briefing shown before a campaign mission starts.
 * Original owners: game/ui/CampaignMenu.c (CampaignBeginBriefing, CampaignBriefingMessageId),
 * game/ui/Briefing.c (BriefingDraw), BriefingHint.c (BriefingSelectTutorialHint) and
 * RichText.c (the message text).
 *
 * Everything is placed at the original's coordinates: the panel is the 640 x 480 area inset by 16 pixels.
 */
import { el, render, place } from "../dom.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { imageButton } from "../uiTextures.js";
import { listScrollbar, panelDrag } from "../scrollbar.js";
import { layOutPictureLines, richTextLines } from "../richText.js";
import { INLINE_PICTURE_DROP, inlinePictureLeft, inlinePictures } from "../inlinePictures.js";
import { GameFont } from "../gameFont.js";
import { campaignBriefingMessageId, campaignHasChoices, loadCampaignMissionInfo } from "../../sim/campaign.js";
import { missionSpeechPath } from "../../sim/missionSpeech.js";
import { SpeechPlayer } from "../../assets/media.js";
import { reloadDifficultyModels } from "../../core/startup.js";

/** Texts of the briefing (group 62), the difficulty line (44:216, group 153) and house names (group 29). */
const BRIEFING_GROUP = 62;
const Text = Object.freeze({ ToTheCity: 7, Objectives: 10, Population: 11, FirstRating: 12 });
const DIFFICULTY_TEXT = [44, 216];
const DIFFICULTY_GROUP = 153;
const HOUSE_GROUP = 29;
/** House goal names start at text 20 of the house group (BriefingHousingFirstText). */
const HOUSE_GOAL_TEXT = 20;
const DIFFICULTY_COUNT = 5;

/** Places of the six goal labels inside the panel (goalPositions) and the panel's inset. */
const PANEL = 16;
const GOAL_POSITIONS = Object.freeze([[32, 90], [288, 90], [32, 112], [288, 112], [32, 134], [288, 134]]);
const GOAL_LABEL_BLOCKS = 15;
const HINT_LABEL_BLOCKS = 34;
const GOAL_LABEL_HEIGHT = 20;
/** Rich text: left edge, first line, width, visible lines and the clip rectangle (BriefingDraw). */
const TEXT_X = PANEL + 32;
const TEXT_Y = PANEL + 180;
const TEXT_BLOCKS = 35;
const TEXT_WIDTH = TEXT_BLOCKS * 16 - 16;
const VISIBLE_LINES = 14;
const CLIP_TOP = PANEL + 171;
const CLIP_BOTTOM = PANEL + 405;
/** Image buttons: "to the city" arrow (tag 461) and the difficulty buttons (tags 481 and 285). */
const START_ARROW = Object.freeze({ x: PANEL + 564, y: PANEL + 410, tag: 461, offset: 0 });
const DIFFICULTY_UP = Object.freeze({ x: PANEL + 110, y: PANEL + 416, tag: 481, offset: 0 });
const DIFFICULTY_DOWN = Object.freeze({ x: PANEL + 127, y: PANEL + 416, tag: 285, offset: 0 });
/** Back button (tag 359) with its text (group 13, entry 4), shown when the mission was picked on a choice screen. */
const BACK_BUTTON = Object.freeze({ x: PANEL + 10, y: PANEL + 412, tag: 359, offset: 8 });
const BACK_TEXT = [13, 4];
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;

/** The timed transition before the briefing lasts a second (CampaignBeginBriefing). */
const TRANSITION_MS = 1000;

/**
 * The mission load transition (MissionSpeechScreenDraw, kind 0): the briefing backdrop alone while the
 * mission's speech starts and the music fades. Ends after a second, or at once on a right-click (or a
 * tap on phones, which have no right button).
 */
async function missionLoadTransition(root, context, missionId) {
  const { settings } = context;
  render(root);
  if (settings.soundSpeechEnabled ?? 1) {
    const path = missionSpeechPath(missionId, { classical: Boolean(settings.classicalNames) });
    if (path) {
      context.music.stop();
      context.speech ??= new SpeechPlayer(context.gameFolder);
      void context.speech.play(path, (settings.soundSpeechVolume ?? 100) / 100);
    }
  }
  await new Promise((resolve) => {
    const controller = new AbortController();
    const finish = () => (controller.abort(), resolve());
    const timer = setTimeout(finish, TRANSITION_MS);
    controller.signal.addEventListener("abort", () => clearTimeout(timer));
    root.addEventListener("pointerup", (event) => {
      if (event.button === 2 || event.pointerType === "touch") finish();
    }, { signal: controller.signal });
  });
}

/**
 * Tutorial hint of the first five campaign missions before anything was built (BriefingSelectTutorialHint
 * with no tutorial step done): the text number in group 62, or null.
 */
export function tutorialHint(missionId) {
  return [21, 24, 28, 33, 31][missionId] ?? null;
}

/** A text at a drawing position in a font. */
function textAt(text, x, y, font = "Black", drop = TEXT_DROP) {
  return place(el("span", { "data-font": font }, text), x, y - drop);
}

/**
 * Goal labels in the original order (a number is drawn after a blank glyph behind the text and its end space): population, houses, then the four ratings (culture, prosperity,
 * monument, kingdom); at most six. Each is the label text and its number.
 */
function goalTexts(texts, info) {
  const goals = [];
  if (info.population?.enabled) goals.push(`${texts.get(BRIEFING_GROUP, Text.Population)}  ${info.population.value}`);
  const houses = info.houses ?? { count: 0, level: 0 };
  if (houses.count) goals.push(` ${houses.count}  ${texts.get(HOUSE_GROUP, houses.level + HOUSE_GOAL_TEXT)}`);
  ["culture", "prosperity", "monument", "kingdom"].forEach((name, index) => {
    const goal = info.goals?.[name];
    if (goal?.enabled) goals.push(`${texts.get(BRIEFING_GROUP, Text.FirstRating + index)}  ${goal.value}`);
  });
  return goals.slice(0, GOAL_POSITIONS.length);
}

/** One orange goal label with its red text (DrawGoalFrame + the goal text 8 and 3 pixels in). */
function goalLabel(text, [x, y], blocks) {
  return [
    place(el("div", { class: "small-label", "data-label-style": "1" }), PANEL + x, PANEL + y, blocks * 16, GOAL_LABEL_HEIGHT),
    textAt(text, PANEL + x + 8, PANEL + y + 3, "Red"),
  ];
}

/**
 * Draws the briefing panel into a screen root (BriefingDraw and the image buttons of the briefing windows): the
 * backdrop, the panel with the title, the goals and the hint, the scrolling message text, the difficulty line with its
 * buttons and the "to the city" arrow. The start briefing (window 53) and the mission review of the ankh button
 * (window 59) are drawn alike.
 * @param {HTMLElement} root the screen root, with the wide backdrop class
 * @param {Object} context game context
 * @param {{run: {link: number, missionId: number}, info: Object, hint: number | null, accept: Function, modelsLoaded?: Function, back?: Function | null}} briefing
 *   the campaign run, the scenario info with its goals, the hint text entry of group 62 (or null), the accept action and
 *   the step after each difficulty model reload; `back` adds the back button
 * @returns {Promise<void>}
 */
export async function drawBriefing(root, context, { run, info, hint, accept, modelsLoaded, back = null }) {
  const { texts, messages } = context;
  const settings = (context.settings ??= {});
  const messageId = campaignBriefingMessageId(context.campaign, {
    link: run.link,
    missionId: run.missionId,
    classicalNames: Boolean(settings.classicalNames),
  });
  const message = messages.get(messageId);

  // Goals: population, houses and ratings, then the tutorial hint on the third row.
  const goals = goalTexts(texts, info).flatMap((text, index) => goalLabel(text, GOAL_POSITIONS[index], GOAL_LABEL_BLOCKS));
  if (hint !== null) goals.push(...goalLabel(texts.get(BRIEFING_GROUP, hint), GOAL_POSITIONS[4], HINT_LABEL_BLOCKS));

  // The message text, broken like RichTextDraw and scrolled 16 pixels per line inside its clip.
  const measure = await context.fonts.measurer(GameFont.White);
  const content = message?.content ?? "";
  const pictures = await inlinePictures(context, content);
  const lines = layOutPictureLines(richTextLines(content, TEXT_WIDTH, measure), (number) => pictures.get(number)?.height ?? 0);
  /** The picture that starts on a line, centred in the text frame, or null. */
  const linePicture = (line) => {
    const picture = line.picture === undefined ? null : pictures.get(line.picture);
    return picture ? place(el("img", { class: "advisor-sprite message-picture", alt: "", src: picture.url }),
      inlinePictureLeft(TEXT_BLOCKS, picture.width), INLINE_PICTURE_DROP) : null;
  };
  const body = el(
    "div",
    { class: "briefing-lines" },
    lines.map((line) => el("div", {}, line.text ? textAt(line.text, line.indent, TEXT_DROP, "White") : null, linePicture(line))),
  );
  body.style.setProperty("--first-line", TEXT_Y - CLIP_TOP);
  const scrollbar =
    lines.length > VISIBLE_LINES
      ? await listScrollbar(context, { element: body }, {
          up: { x: PANEL + 554, y: PANEL + 168 },
          down: { x: PANEL + 554, y: PANEL + 382 },
          track: { x: PANEL + 557, y: PANEL + 192, widthBlocks: 2, heightBlocks: 12 },
          thumb: { x: PANEL + 560, y: PANEL + 196 },
          travel: 15 * 16 - 77,
          drag: panelDrag(PANEL - 6 + 35 * 16, PANEL + 170, 15),
          holdArrows: true,
          rows: VISIBLE_LINES,
        })
      : [];

  const difficulty = textAt("", PANEL + 150, PANEL + 417);
  const showDifficulty = () => {
    difficulty.textContent = `${texts.get(...DIFFICULTY_TEXT)} ${texts.get(DIFFICULTY_GROUP, (settings.difficulty ?? 2) + 1)}`;
  };
  // The model reloads of the difficulty buttons run in order; the arrow waits for the last one.
  let modelsReady = Promise.resolve();
  /** Raises or lowers the difficulty one step and reloads the models of that difficulty (WindowsAdjustDifficulty). */
  const adjustDifficulty = (step) => {
    settings.difficulty = Math.min(DIFFICULTY_COUNT - 1, Math.max(0, (settings.difficulty ?? 2) + step));
    showDifficulty();
    modelsReady = modelsReady.then(() => reloadDifficultyModels(context)).then(() => modelsLoaded?.())
      .catch((error) => console.error("Difficulty models unavailable", error));
  };
  /** Runs the accept action once the models of the chosen difficulty are loaded. */
  const acceptLoaded = () => void modelsReady.then(accept);
  showDifficulty();

  render(
    root,
    el(
      "div",
      { class: "native-frame briefing" },
      place(el("div", { class: "panel" }), PANEL, PANEL, 38 * 16, 28 * 16),
      textAt(message?.title || context.campaign.missionNames[run.missionId] || "", PANEL + 16, PANEL + 16, "Title"),
      textAt(message?.subtitle ?? "", PANEL + 16, PANEL + 46),
      place(el("div", { class: "inner-panel" }), PANEL + 16, PANEL + 64, 36 * 16, 6 * 16),
      textAt(texts.get(BRIEFING_GROUP, Text.Objectives), PANEL + 32, PANEL + 72, "White"),
      goals,
      place(el("div", { class: "inner-panel" }), PANEL + 16, PANEL + 168, 33 * 16, 15 * 16),
      place(body, TEXT_X, CLIP_TOP, TEXT_WIDTH + 16, CLIP_BOTTOM - CLIP_TOP),
      scrollbar,
      back ? [
        textAt(texts.get(...BACK_TEXT), PANEL + 50, PANEL + 419),
        place(await imageButton(context, BACK_BUTTON, texts.get(...BACK_TEXT), back), BACK_BUTTON.x, BACK_BUTTON.y),
      ] : null,
      difficulty,
      place(await imageButton(context, DIFFICULTY_UP, "+", () => adjustDifficulty(1)), DIFFICULTY_UP.x, DIFFICULTY_UP.y),
      place(await imageButton(context, DIFFICULTY_DOWN, "-", () => adjustDifficulty(-1)), DIFFICULTY_DOWN.x, DIFFICULTY_DOWN.y),
      textAt(texts.get(BRIEFING_GROUP, Text.ToTheCity), PANEL + 476, PANEL + 417),
      place(await imageButton(context, START_ARROW, texts.get(BRIEFING_GROUP, Text.ToTheCity), acceptLoaded), START_ARROW.x, START_ARROW.y),
    ),
  );
}

/**
 * Opens the mission review of the ankh button over the running city (SmallButtonStartTimer: the timed transition to
 * window 59, WindowMissionBriefingAlt). The transition shows the briefing backdrop and starts the mission speech for a
 * second; the review is then the briefing without the back button. Accept (CampaignContinue for this window) returns
 * to the city and stops the speech. Resolves when the review closes. A difficulty changed here reloads the models, and
 * modelsLoaded then points the running city at them (WindowsAdjustDifficulty).
 * @param {Object} context game context
 * @param {{run: {link: number, missionId: number}, info: Object, hint: number | null, modelsLoaded?: () => void}} review
 *   campaign run, scenario info, the live hint entry (cityHint.js) and the city's step after a model reload
 * @returns {Promise<void>}
 */
export function openMissionReview(context, { run, info, hint, modelsLoaded }) {
  return new Promise((resolve) => {
    const root = el("div", { class: "menu-screen wide-backdrop" });
    const dialog = el("dialog", { class: "native-modal city-window mission-review" }, root);
    // The review has no cancel: only its arrow leaves it (BriefingWindowInput).
    dialog.addEventListener("cancel", (event) => event.preventDefault());
    dialog.addEventListener("contextmenu", (event) => event.preventDefault());
    dialog.addEventListener("close", () => {
      dialog.remove();
      context.speech?.stop();
      resolve();
    });
    document.body.append(dialog);
    dialog.showModal();
    void (async () => {
      await setMenuBackground(root, context, MenuImage.BriefingBackdrop);
      await missionLoadTransition(root, context, run.missionId);
      await drawBriefing(root, context, { run, info, hint, modelsLoaded, accept: () => dialog.close() });
    })();
  });
}

/**
 * Screen the briefing steps back to. A mission reached from a link with several choices goes back to them, as the native
 * back button does (BriefingWindowInput); one reached from a single link has no step back; any other goes to the menu.
 * @param {{links: Array<{choiceCount: number}>}} campaign campaign with its links
 * @param {{previousLink?: number}} run pending campaign run
 * @returns {string | null} screen name, or null without a step back
 */
export function briefingBackTarget(campaign, run) {
  const previousLink = run.previousLink ?? -1;
  if (previousLink < 0) return "campaign-menu";
  return campaignHasChoices(campaign, previousLink) ? "mission-choice" : null;
}

export const briefingScreen = {
  name: "briefing",

  /** Draws the briefing of the pending campaign run; the arrow starts the mission. */
  async mount(root, context) {
    const run = context.campaignRun;
    this.context = context;
    root.classList.add("wide-backdrop");
    await setMenuBackground(root, context, MenuImage.BriefingBackdrop);
    const [info] = await Promise.all([
      loadCampaignMissionInfo(context, { missionIndex: run.missionId, name: "" }).catch(() => ({})),
      missionLoadTransition(root, context, run.missionId),
    ]);

    // Back returns to the choice screen when this mission was picked there (CampaignBriefingBack), else to the campaign menu.
    const target = briefingBackTarget(context.campaign, run);
    const back = () => {
      if (target === "campaign-menu") return context.screens.show(target);
      context.campaignRun = { ...run, link: run.previousLink, previousLink: -1 };
      return context.screens.show("mission-choice");
    };
    const begin = () => context.screens.show("city", {
      missionIndex: run.missionId, isReplay: run.isReplay, campaignLink: run.link, campaignPeriod: run.period, previousLink: run.previousLink ?? -1,
    });
    context.screens.setBack(target ? back : null);
    await drawBriefing(root, context, { run, info, hint: tutorialHint(run.missionId), accept: begin,
      back: target === "mission-choice" ? back : null });
  },

  /** Stops the mission speech when the briefing is left. */
  unmount() {
    this.context?.speech?.stop();
  },
};
