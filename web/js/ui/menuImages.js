/**
 * Full-screen menu pictures, taken from the sprite tags the C reconstruction draws.
 *
 * A tag is a sprite group of a library: `group` is the group number stored in the
 * .sg3 file (the same number as the C tag, e.g. the logo is tag 7). `offset` counts
 * images after the group's first image. Every entry was checked against the decoded
 * pictures in the original Data folder (see web/docs/menu-spec.md, section 10).
 */

export const MENU_LIBRARY = "Pharaoh_Unloaded";
/** Second library holding the late campaign and map-selection pictures. */
export const EXPANSION_LIBRARY = "expansion";

/** Campaign period titles and map-selection pictures start at this tag of MENU_LIBRARY. */
const PERIOD_TITLE_GROUP = 28;
/** Late campaign pictures start at this tag of EXPANSION_LIBRARY. */
const LATE_PERIOD_TITLE_GROUP = 37;

/** Map-selection ids up to this value use the early picture set; higher ids use the late set. */
const MAP_SELECTION_EARLY_LAST_ID = 18;
/** Offset subtracted from a late map-selection id before it indexes the late set. */
const MAP_SELECTION_LATE_ID_BASE = 19;

/**
 * Picture of each full-screen menu.
 * `library` defaults to MENU_LIBRARY when omitted.
 */
export const MenuImage = Object.freeze({
  /** Logo screen: C3title.BMP, 641152 (group 7). */
  Logo: Object.freeze({ group: 7, offset: 0 }),
  /** Front menu: title.bmp, 641152 temple picture (group 14). */
  FrontMenu: Object.freeze({ group: 14, offset: 0 }),
  /** Player selection: FE_Registry.BMP, 641152 (group 29). */
  PlayerSelection: Object.freeze({ group: 29, offset: 0 }),
  /** Name input and name list draw over the front-menu hall (group 14), as the original shows them. */
  NameInput: Object.freeze({ group: 14, offset: 0 }),
  /** Main (family) menu: FE_ChooseGame.BMP, 641152 (group 31). */
  FamilyMenu: Object.freeze({ group: 31, offset: 0 }),
  /** Options windows: Senate.bmp, 1024x768 (settings backdrop, group 11). */
  Options: Object.freeze({ group: 11, offset: 0 }),
  /** Mission intermezzo and speech screens: 0_fired.BMP, 1024x768 (mission backdrop, group 18). */
  MissionBackdrop: Object.freeze({ group: 18, offset: 0 }),
  /** Backdrop behind the mission briefing (BriefingDraw draws picture 1 of the group). */
  BriefingBackdrop: Object.freeze({ group: 18, offset: 1 }),
  /** Message pictures: dialougedrawing.bmp, 467x202 (group 16). Message boxes themselves are drawn as code panels. */
  MessagePicture: Object.freeze({ group: 16, offset: 0 }),
  /** Briefing picture: Picture9.bmp, 181x140 (briefing tag 28). Not a full-screen background. */
  BriefingPicture: Object.freeze({ group: PERIOD_TITLE_GROUP, offset: 0 }),
});

/**
 * Picture of a campaign title (family or explore mode) for a period.
 * The picture depends only on the period; `mode` is accepted for the call sites in the C code,
 * which place the title differently per mode but draw the same picture.
 * @param {number} mode campaign menu mode (family or explore)
 * @param {number} period selected period, 0 to 7 or more
 * @returns {{library: string, group: number, offset: number}}
 */
export function campaignTitleImage(mode, period) {
  void mode;
  if (period < 5) {
    return { library: MENU_LIBRARY, group: PERIOD_TITLE_GROUP, offset: period };
  }
  const lateOffsets = { 5: 4, 6: 2, 7: 5 };
  return {
    library: EXPANSION_LIBRARY,
    group: LATE_PERIOD_TITLE_GROUP,
    offset: lateOffsets[period] ?? 7,
  };
}

/**
 * Picture of a map-selection entry from its scenario image id.
 * @param {number} scenarioImageId value of the scenario's image field
 * @returns {{library: string, group: number, offset: number} | null} the picture, null for a negative id (none is drawn)
 */
export function mapSelectionImage(scenarioImageId) {
  if (scenarioImageId < 0) return null;
  if (scenarioImageId <= MAP_SELECTION_EARLY_LAST_ID) {
    return { library: MENU_LIBRARY, group: PERIOD_TITLE_GROUP, offset: scenarioImageId };
  }
  return {
    library: EXPANSION_LIBRARY,
    group: LATE_PERIOD_TITLE_GROUP,
    offset: scenarioImageId - MAP_SELECTION_LATE_ID_BASE,
  };
}

/**
 * Sets a screen's background picture from the game files (silently skipped if missing).
 * `image` is a MenuImage entry, or a plain group number of MENU_LIBRARY.
 */
export async function setMenuBackground(element, context, image) {
  const { library = MENU_LIBRARY, group, offset = 0 } =
    typeof image === "number" ? { group: image } : image;
  try {
    const url = await context.sprites.groupUrl(library, group, offset);
    element.style.backgroundImage = `url("${url}")`;
  } catch (error) {
    console.warn("Menu background unavailable:", error.message);
  }
}
