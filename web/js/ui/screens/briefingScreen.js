/**
 * Mission briefing shown before a campaign mission starts.
 * Original owners: game/ui/CampaignMenu.c (CampaignBeginBriefing, CampaignBriefingMessageId)
 * and game/ui/Briefing.c (the scrolling message panel; Continue starts the mission).
 */
import { el, render, button } from "../dom.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { campaignBriefingMessageId } from "../../sim/campaign.js";
import { CommonText } from "../popups.js";

/** "Begin" label of the campaign menu, reused by the briefing's start button (group 294). */
const BEGIN_TEXT = [294, 36];

/**
 * Converts the game's rich-text markup to paragraphs: "@P" starts a paragraph, "@L" breaks a line;
 * other "@" codes (fonts, links, images) are dropped.
 */
export function richTextParagraphs(content) {
  return content
    .split(/@P/i)
    .map((paragraph) =>
      paragraph
        .replace(/@L/gi, "\n")
        .replace(/@[A-Z]-?\d*/gi, "")
        .replace(/[ \t]+/g, " ")
        .trim(),
    )
    .filter(Boolean);
}

export const briefingScreen = {
  name: "briefing",

  /** Shows the briefing message of the pending campaign run and starts the mission on Begin. */
  async mount(root, context) {
    const { texts, messages, settings } = context;
    const run = context.campaignRun;
    await setMenuBackground(root, context, MenuImage.MissionBackdrop);
    const messageId = campaignBriefingMessageId(context.campaign, {
      link: run.link,
      missionId: run.missionId,
      classicalNames: Boolean(settings?.classicalNames),
    });
    const message = messages.get(messageId);

    /** Starts the mission of the run (city screen with the campaign mission). */
    // The back image button (campaignBack) returns to the campaign menu; every back action does too.
    context.screens.setBack(() => context.screens.show("campaign-menu"));
    const begin = () => context.screens.show("city", { missionIndex: run.missionId, isReplay: run.isReplay, campaignLink: run.link });

    render(
      root,
      el(
        "article",
        { class: "panel briefing" },
        el("h1", {}, message?.title || context.campaign.missionNames[run.missionId] || ""),
        message?.subtitle ? el("h2", {}, message.subtitle) : null,
        el("div", { class: "briefing-text" }, richTextParagraphs(message?.content ?? "").map((text) => el("p", {}, text))),
        el(
          "div",
          { class: "button-row" },
          button(texts.get(...BEGIN_TEXT), begin),
          button(texts.get(...CommonText.Cancel), () => context.screens.show("campaign-menu")),
        ),
      ),
    );
  },
};
