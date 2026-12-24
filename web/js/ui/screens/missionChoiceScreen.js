/**
 * Campaign choice screen: after a mission whose campaign link has two ways on, the player picks one of two
 * marked places on the picture of the link and continues to the briefing of the chosen mission.
 * Original owners: game/ui/MissionIntermezzo.c (MissionChoiceDraw, MissionChoiceDrawMarkers, MissionChoiceHandleInput),
 * game/platform/WindowsMissionRuntime.c (WindowsMissionRuntimeMissionChoice) and game/scenario/CampaignContinue.c
 * (CampaignContinue, the choice branch).
 *
 * The original also requests a fanfare on a pick, from a function that returns at once.
 */
import { el, render, place } from "../dom.js";
import { MENU_LIBRARY, setMenuBackground } from "../menuImages.js";
import { imageButton } from "../uiTextures.js";
import { runAfterChoice } from "../../sim/missionEnd.js";
import { storeMissionSavings, storeMonumentPlaces } from "../../sim/missionStart.js";

/** Picture groups: the choice background, the link pictures (by background id) and the three marker pictures. */
const BACKGROUND_GROUP = 12;
const LINK_GROUP = 13;
const MARKER_GROUP = 20;
/** Marker pictures: normal, under the pointer, selected. */
const Marker = Object.freeze({ normal: 0, hover: 1, selected: 2 });
/** Size of a marker in game pixels (MissionChoiceSize). */
const MARKER_SIZE = 44;
/** Text group of the choice texts, and the places of the title and the description (MissionChoiceDraw). */
const CHOICE_TEXT_GROUP = 144;
const TITLE = Object.freeze({ x: 20, y: 410 });
const DESCRIPTION = Object.freeze({ x: 20, y: 440, width: 560 });
/** The accept arrow (the briefing's "to the city" button, tag 461) once a choice is picked. */
const ACCEPT = Object.freeze({ x: 580, y: 410, tag: 461, offset: 0 });
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;

/** Empty city data of a game in which no city was played yet. */
const NO_CITY = Object.freeze({ city: Object.freeze({ personalSavings: 0 }), formations: [], buildings: [] });

export const missionChoiceScreen = {
  name: "mission-choice",

  /** Draws the link picture with its markers; the accept arrow starts the briefing of the chosen mission. */
  async mount(root, context) {
    const run = context.campaignRun;
    const link = context.campaign.links[run.link];
    root.classList.add("wide-backdrop");
    await setMenuBackground(root, context, { group: BACKGROUND_GROUP, offset: 0 });
    const picture = await context.sprites.groupUrl(MENU_LIBRARY, LINK_GROUP, link.backgroundId).catch(() => "");
    const markerUrls = await Promise.all(
      [Marker.normal, Marker.hover, Marker.selected].map((offset) => context.sprites.groupUrl(MENU_LIBRARY, MARKER_GROUP, offset).catch(() => "")),
    );
    const text = (entry) => context.texts.get(CHOICE_TEXT_GROUP, entry) ?? "";
    let selected = 0;

    const description = place(el("p", { class: "wrapped", "data-wrap": DESCRIPTION.width, "data-font": "Black" }), DESCRIPTION.x, DESCRIPTION.y - TEXT_DROP, DESCRIPTION.width);
    // Until a place is picked the description is the first text of the group ("Click on a city to govern").
    description.textContent = text(0);
    const accept = place(await imageButton(context, ACCEPT, context.texts.get(62, 7), () => proceed()), ACCEPT.x, ACCEPT.y);
    accept.hidden = true;
    const markers = link.choices.slice(0, link.choiceCount).map((choice, index) => {
      const marker = el("img", { alt: "", src: markerUrls[Marker.normal] });
      const node = place(el("button", { type: "button", class: "choice-marker", "aria-label": text(choice.textId) }, marker), choice.x, choice.y, MARKER_SIZE, MARKER_SIZE);
      node.addEventListener("pointerenter", () => { marker.src = markerUrls[Marker.hover]; });
      node.addEventListener("pointerleave", () => { marker.src = markerUrls[selected === index + 1 ? Marker.selected : Marker.normal]; });
      node.addEventListener("click", () => {
        selected = index + 1;
        markers.forEach((entry, other) => { entry.marker.src = markerUrls[other !== index ? Marker.normal : node.matches(":hover") ? Marker.hover : Marker.selected]; });
        description.textContent = text(choice.textId);
        accept.hidden = false;
      });
      return { node, marker };
    });

    /** Continues with the picked choice (CampaignContinue): the next mission's briefing. */
    const proceed = async () => {
      const next = runAfterChoice({ run, campaign: context.campaign, choice: selected });
      if (!next) return;
      // A period can begin with this screen before any city was played; the original's city data is empty then.
      const state = context.state?.city ? context.state : NO_CITY;
      storeMissionSavings(context, state);
      await storeMonumentPlaces(context, state, run.missionId);
      context.campaignRun = next;
      context.screens.show("briefing");
    };

    render(
      root,
      el(
        "div",
        { class: "native-frame mission-choice" },
        place(el("img", { alt: "", src: picture }), 0, 0, 640, 480),
        place(el("span", { "data-font": "Title" }, text(link.textId)), TITLE.x, TITLE.y - TEXT_DROP),
        description,
        markers.map(({ node }) => node),
        accept,
      ),
    );
  },
};
