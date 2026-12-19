/**
 * Campaign menu: the nine periods of Egyptian history.
 * Original owner: game/ui/CampaignMenu.c (CampaignMenuDraw, CampaignMenuSelectPeriod,
 * CampaignMenuStartSelected, CampaignMenuOpenIndividualMissions, CampaignMenuOpenCampaigns).
 *
 * Family mode: only the family's latest period can be started ("Begin").
 * Explore-history mode: every period can be replayed ("Play"), and a toggle switches to
 * the individual-mission list.
 */
import { el, render, button } from "../dom.js";
import { campaignTitleImage, MenuImage, setMenuBackground } from "../menuImages.js";
import { mediaUrl, playableVideoPath } from "../../assets/media.js";
import { CampaignMenuMode, PERIOD_COUNT, PERIODS_WITH_MOVIE, startCampaignPeriod } from "../../sim/campaign.js";

/** Text group of the campaign menu; each period owns four entries starting at period * 4. */
const CAMPAIGN_TEXT = 294;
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

/** Plays a period movie full-screen; any key or left click skips it. Missing movies are skipped. */
async function playPeriodMovie(root, context, period) {
  if (period >= PERIODS_WITH_MOVIE) return;
  const path = await playableVideoPath(context.gameFolder, PERIOD_MOVIES[period]);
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
    root.addEventListener("mousedown", (event) => event.button === 0 && finish(), { signal });
  });
}

export const campaignMenuScreen = {
  name: "campaign-menu",

  /** Builds the period list, the period description and the mode buttons. */
  async mount(root, context) {
    const { texts } = context;
    // The selected and latest periods persist between visits like the original globals (both start at 0).
    const menu = (context.campaignMenu = { selectedPeriod: 0, latestPeriod: 0, mode: CampaignMenuMode.Family, ...context.campaignMenu });
    const text = (index) => texts.get(CAMPAIGN_TEXT, index, { playerName: context.playerName });
    await setMenuBackground(root, context, MenuImage.FamilyMenu);

    const picture = el("img", { class: "scenario-picture", alt: "" });
    const description = el("div", { class: "scenario-details" });
    const startButton = button("", () => start());

    /** Shows the selected period (CampaignMenuSelectPeriod + CampaignMenuDraw). */
    const select = async (period) => {
      menu.selectedPeriod = period;
      for (const row of periodRows) row.setAttribute("aria-current", String(Number(row.dataset.period) === period));
      const entry = periodDescriptionEntry(menu.mode, period, menu.latestPeriod);
      render(description, el("h2", {}, text(period * 4)), el("p", { class: "briefing-text" }, text(period * 4 + entry)));
      const startable = periodStartable(menu.mode, period, menu.latestPeriod);
      startButton.hidden = !startable;
      startButton.textContent = text(menu.mode === CampaignMenuMode.Family ? Text.Begin : Text.Play);
      const image = campaignTitleImage(menu.mode, period);
      picture.src = await context.sprites.groupUrl(image.library, image.group, image.offset).catch(() => "");
    };

    /** Starts the period: plays its movie, finds its first mission and opens the briefing. */
    const start = async () => {
      if (!periodStartable(menu.mode, menu.selectedPeriod, menu.latestPeriod)) return;
      context.music.stop();
      const run = startCampaignPeriod(context.campaign, menu.selectedPeriod);
      context.campaignRun = { ...run, isReplay: menu.mode !== CampaignMenuMode.Family };
      await playPeriodMovie(root, context, menu.selectedPeriod);
      context.screens.show("briefing");
    };

    const periodRows = Array.from({ length: PERIOD_COUNT }, (_, period) => {
      const row = button(text(period * 4), () => select(period));
      row.dataset.period = String(period);
      row.addEventListener("dblclick", () => start());
      return row;
    });

    const explore = menu.mode === CampaignMenuMode.ExploreHistory;
    render(
      root,
      el(
        "div",
        { class: "panel map-selection campaign-menu" },
        el("h1", {}, texts.get(...TITLE_TEXT[menu.mode], { playerName: context.playerName })),
        el(
          "div",
          { class: "map-list" },
          explore
            ? el(
                "div",
                { class: "button-row" },
                button(text(Text.IndividualMissions), () =>
                  context.screens.show("map-selection", { list: "campaign", returnTo: "campaign-menu" }),
                ),
                // "Campaigns" is the current view, drawn as the selected toggle (CampaignMenuOpenCampaigns).
                button(text(Text.Campaigns), () => {}, { className: "selected" }),
              )
            : null,
          el("div", { class: "period-list" }, periodRows),
          el("p", { class: "footer-note" }, text(Text.PharaohFooter)),
          el("p", { class: "footer-note" }, text(Text.CleopatraFooter)),
        ),
        el("div", { class: "map-info" }, picture, description),
        el("div", { class: "button-row" }, startButton, button(texts.get(...EXIT_TEXT), () => context.screens.show("main-menu"))),
      ),
    );
    root.addEventListener("contextmenu", (event) => {
      event.preventDefault();
      context.screens.show("main-menu");
    });
    await select(Math.min(menu.selectedPeriod, PERIOD_COUNT - 1));
  },
};
