/**
 * Campaign menu: the nine periods of Egyptian history.
 * Original owner: game/ui/CampaignMenu.c (CampaignMenuDraw, CampaignMenuSelectPeriod,
 * CampaignMenuStartSelected, CampaignMenuOpenIndividualMissions, CampaignMenuOpenCampaigns).
 *
 * Family mode: only the family's latest period can be started ("Begin").
 * Explore-history mode: every period can be replayed ("Play"), and a toggle switches to
 * the individual-mission list.
 */
import { el, render, button, place } from "../dom.js";
import { campaignTitleImage, MenuImage, setMenuBackground } from "../menuImages.js";
import { imageButton } from "../uiTextures.js";
import { playBinkMovie } from "../binkPlayer.js";
import { CampaignMenuMode, PERIOD_COUNT, PERIODS_WITH_MOVIE, periodStartScreen, startCampaignPeriod } from "../../sim/campaign.js";

/** Text group of the campaign menu; each period owns four entries starting at period * 4. */
const CAMPAIGN_TEXT = 294;
/** Text group of the period names on the rows, one entry per period. */
const PERIOD_NAMES_TEXT = 27;
const Text = Object.freeze({
  Begin: 36,
  Play: 37,
  IndividualMissions: 38,
  Campaigns: 39,
  PharaohFooter: 41,
  CleopatraFooter: 42,
});
/** Title of the menu: "[player_name] family" in family mode, "Explore History" otherwise (group 293). */
const TITLE_TEXT = { [CampaignMenuMode.Family]: [293, 5], [CampaignMenuMode.ExploreHistory]: [293, 6] };
/** Exit label of explore mode (group 44). */
const EXIT_TEXT = [44, 217];

/** Picture of the campaign menu and the campaign mission list (1024 x 768, group 33). */
const CAMPAIGN_BACKGROUND = { group: 33, offset: 0 };

/** Period rows as [left, top, right, bottom] in game pixels (the menu's button table). */
const PERIOD_RECTS = Object.freeze([
  [20, 291, 164, 316], [20, 321, 164, 346], [172, 261, 316, 286], [172, 291, 316, 316], [172, 321, 316, 346],
  [20, 391, 164, 416], [20, 421, 164, 446], [172, 391, 316, 416], [172, 421, 316, 446],
]);
/** Explore-mode toggle buttons "Individual Missions" and "Campaigns". */
const TOGGLE_RECTS = Object.freeze([[32, 208, 192, 233], [195, 208, 288, 233]]);
/** Image buttons: start arrow (tag 461) and exit (tag 365), 27 x 27 pixels. */
const START_ARROW = Object.freeze({ x: 600, y: 440, tag: 461, offset: 0 });
const EXIT_ICON = Object.freeze({ x: 335, y: 440, tag: 365, offset: 4 });

/** Mission list the "Individual Missions" toggle opens; its Back leads to the family menu (HostMapSelectionBack). */
export const INDIVIDUAL_MISSIONS_LIST = Object.freeze({ list: "campaign", returnTo: "main-menu" });

/** Places a button in the menu area from a [left, top, right, bottom] rectangle. */
function placeRect(element, [left, top, right, bottom]) {
  return place(element, left, top, right - left, bottom - top);
}

/** Intro movies of the first five periods (campaignPeriodMovies, high-resolution column). */
const PERIOD_MOVIES = Object.freeze([
  "BINKS/High/pre_dynastic_big.bik",
  "BINKS/High/archaic_big.bik",
  "BINKS/High/old_kingdom_big.bik",
  "BINKS/High/middle_kingdom_big.bik",
  "BINKS/High/new_king_big.bik",
]);

/**
 * Description entry of a period: in family mode 1 for done, 2 for the current and 3 for
 * future periods; explore mode always shows entry 2 (CampaignMenuDraw).
 */
export function periodDescriptionEntry(mode, period, latestPeriod) {
  if (mode !== CampaignMenuMode.Family) return 2;
  if (period < latestPeriod) return 1;
  return period === latestPeriod ? 2 : 3;
}

/** True when the selected period can be started in this mode (CampaignMenuStartSelected guard). */
export function periodStartable(mode, period, latestPeriod) {
  return mode !== CampaignMenuMode.Family || period === latestPeriod;
}

/** Plays a period movie (binkPlayer.js); a key or left press skips it and a missing movie is skipped. */
async function playPeriodMovie(root, context, period) {
  if (period >= PERIODS_WITH_MOVIE) return;
  await playBinkMovie(root, context, PERIOD_MOVIES[period]);
}

export const campaignMenuScreen = {
  name: "campaign-menu",

  /** Draws the menu like CampaignMenuDraw: everything at its original place over the 1024 x 768 picture. */
  async mount(root, context) {
    const { texts } = context;
    // The selected and latest periods persist between visits like the original globals (both start at 0).
    const menu = (context.campaignMenu = { selectedPeriod: 0, latestPeriod: 0, mode: CampaignMenuMode.Family, ...context.campaignMenu });
    const text = (index) => texts.get(CAMPAIGN_TEXT, index, { playerName: context.playerName });
    const explore = menu.mode === CampaignMenuMode.ExploreHistory;
    root.classList.add("wide-backdrop");
    await setMenuBackground(root, context, CAMPAIGN_BACKGROUND);

    const picture = place(el("img", { alt: "" }), 78, explore ? 56 : 60);
    const periodTitle = place(el("h2", { "data-font": "Heading" }), 339, 57, 283);
    const description = place(el("p", { "data-font": "Green", "data-wrap": 269, class: "wrapped" }), 347, 113, 269);
    const footer = el("div", { class: "campaign-start" });

    /** Shows the selected period (CampaignMenuSelectPeriod + CampaignMenuDraw). */
    const select = async (period) => {
      menu.selectedPeriod = period;
      for (const row of periodRows) row.setAttribute("aria-current", String(Number(row.dataset.period) === period));
      periodTitle.textContent = text(period * 4);
      description.textContent = text(period * 4 + periodDescriptionEntry(menu.mode, period, menu.latestPeriod));
      const image = campaignTitleImage(menu.mode, period);
      picture.onload = () => place(picture, 78, explore ? 56 : 60, picture.naturalWidth, picture.naturalHeight);
      picture.src = await context.sprites.groupUrl(image.library, image.group, image.offset).catch(() => "");
      await drawStartButtons();
    };

    /** Start and exit: image buttons and their labels, shown only when the period can be started. */
    const drawStartButtons = async () => {
      if (!periodStartable(menu.mode, menu.selectedPeriod, menu.latestPeriod)) return render(footer);
      const arrow = place(await imageButton(context, START_ARROW, text(explore ? Text.Play : Text.Begin), () => start()), START_ARROW.x, START_ARROW.y);
      if (!explore) return render(footer, arrow, place(el("span", {}, text(Text.Begin)), 420, 442));
      const exit = () => context.screens.show("main-menu");
      render(
        footer,
        place(await imageButton(context, EXIT_ICON, texts.get(...EXIT_TEXT), exit), EXIT_ICON.x, EXIT_ICON.y),
        place(el("span", {}, texts.get(...EXIT_TEXT)), 380, 442),
        place(el("span", {}, text(Text.Play)), 550, 442),
        arrow,
      );
    };

    /**
     * Starts the period: plays its movie, finds its first mission and opens the briefing, or the choice screen when the
     * period begins with a choice of cities (CampaignMenuStartSelected).
     */
    const start = async () => {
      if (!periodStartable(menu.mode, menu.selectedPeriod, menu.latestPeriod)) return;
      context.music.stop();
      const run = startCampaignPeriod(context.campaign, menu.selectedPeriod);
      context.campaignRun = { ...run, isReplay: menu.mode !== CampaignMenuMode.Family };
      await playPeriodMovie(root, context, menu.selectedPeriod);
      const next = periodStartScreen(run);
      if (next !== "briefing") return void context.screens.show(next);
      // The movie cleared the menu; show the briefing backdrop at once so the empty menu panels never flash.
      await setMenuBackground(root, context, MenuImage.BriefingBackdrop);
      context.screens.show("briefing");
    };

    // Family mode writes the periods other than the latest one in the red font and never lights them (CampaignMenuDraw).
    const periodRows = PERIOD_RECTS.map((rect, period) => {
      const locked = !explore && period !== menu.latestPeriod;
      const row = placeRect(button(el("span", { "data-font": locked ? "Red" : "Black" }, texts.get(PERIOD_NAMES_TEXT, period)), () => select(period),
        { className: locked ? "label locked" : "label" }), rect);
      row.dataset.period = String(period);
      row.addEventListener("dblclick", () => start());
      return row;
    });

    render(
      root,
      el(
        "div",
        { class: "native-frame campaign-menu" },
        place(el("h1", {}, texts.get(...TITLE_TEXT[menu.mode], { playerName: context.playerName })), 20, 14, 600),
        picture,
        periodTitle,
        description,
        place(el("p", {}, text(Text.PharaohFooter)), 30, 263, 144),
        place(el("p", {}, text(Text.CleopatraFooter)), 30, 363, 144),
        explore
          ? [
              placeRect(
                button(text(Text.IndividualMissions), () =>
                  context.screens.show("map-selection", INDIVIDUAL_MISSIONS_LIST),
                ),
                TOGGLE_RECTS[0],
              ),
              // "Campaigns" is the current view, drawn as the selected toggle (CampaignMenuOpenCampaigns).
              placeRect(button(text(Text.Campaigns), () => {}, { className: "selected" }), TOGGLE_RECTS[1]),
            ]
          : null,
        periodRows,
        footer,
      ),
    );
    context.screens.setBack(() => context.screens.show("main-menu"));
    await select(Math.min(menu.selectedPeriod, PERIOD_COUNT - 1));
  },
};
