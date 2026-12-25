/**
 * The advisor window (AdvisorFrameDraw and AdvisorWindowDraw): the full-screen background, the bar of
 * 14 advisor tabs under the 640 x 480 area and the page of the selected advisor. Pages live in
 * ./pages/*.js and register in ADVISOR_PAGES; an advisor without a page shows only its frame.
 */
import { el, place } from "../dom.js";
import { nativeWindow, messageBox } from "../dialogs.js";
import { tagImageUrl, imageButton } from "../uiTextures.js";
import { openMessageType } from "../messages/messageDialog.js";
import { ratingsPage } from "./pages/ratingsPage.js";
import { laborPage } from "./pages/laborPage.js";
import { militaryPage, companyRows } from "./pages/militaryPage.js";
import { navyPage } from "./pages/navyPage.js";
import { toggleLegionKingdomService, dispatchKingdomRequests, legionRecallShown, toggleShipKingdomService, returnShipToDock, activeWarships, navyRecallShown } from "../../sim/military/kingdomService.js";
import { politicalPage } from "./pages/politicalPage.js";
import { tradePage, selectTradeRow, toggleTradeFilter, scrollTradeList } from "./pages/tradePage.js";
import { resourceSettingsPage } from "./pages/resourceSettingsPage.js";
import { WARNING_GROUP, pressImport, pressExport, toggleIndustry, toggleStockpile, changeTradeAmount } from "../../sim/resourceSettings.js";
import { religionPage } from "./pages/religionPage.js";
import { financePage } from "./pages/financePage.js";
import { summaryPage } from "./pages/summaryPage.js";
import { monumentsPage, monumentGoto } from "./pages/monumentsPage.js";
import { burialPage } from "./burialDialog.js";
import { openBurialGoods, backBurialGoods, selectAllBurialGoods, increaseBurialGoods, decreaseBurialGoods, consumeBurialGoods } from "../../sim/burialGoods.js";
import { familyPopup, CommonText } from "../popups.js";
import { populationPage, nextGraphMode, readGraphMode } from "./pages/populationPage.js";
import { healthPage } from "./pages/healthPage.js";
import { educationPage } from "./pages/educationPage.js";
import { entertainmentPage } from "./pages/entertainmentPage.js";
import { dispatchRequest, sendGift, donate, advanceGiftNames } from "../../sim/requests.js";
import { donatePage, giftPage, salaryPage, updateGiftCosts, DONATION_AMOUNTS } from "./requestDialogs.js";
import { setSalaryRank } from "../../sim/ratings.js";
import { legionToStandard } from "../../sim/legionRoute.js";
import { openFestivalWindow } from "../festivalWindow.js";
import { godHelpNodes, summaryAdviceNodes } from "./helpPanels.js";
import { canOpenSummaryAdvice, summaryAdvice } from "./pages/summaryPage.js";
import { WARNING_NOT_AVAILABLE, postCityWarning } from "../../sim/cityWarnings.js";
import { initializeAdvisors } from "../../sim/advisorInitialize.js";
import { openLaborPriority, setLaborPriority, changeWageRate } from "../../sim/laborActions.js";
import { changeTaxRate } from "../../sim/finance.js";

/** Advisor ids in tab order (AdvisorIds.h). */
export const Advisor = Object.freeze({
  None: 0, Labor: 1, Military: 2, Navy: 3, Political: 4, Ratings: 5, Trade: 6, Population: 7,
  Health: 8, Education: 9, Entertainment: 10, Religion: 11, Finance: 12, Summary: 13, Monuments: 14,
});

/** Advisor of each advisor hotkey (WindowProcedureKeys.c GeneralKey advisors). */
export const HOTKEY_ADVISORS = Object.freeze({
  "`": Advisor.Labor, 1: Advisor.Military, 2: Advisor.Political, 3: Advisor.Ratings, 4: Advisor.Trade, 5: Advisor.Population,
  6: Advisor.Health, 7: Advisor.Education, 8: Advisor.Entertainment, 9: Advisor.Religion, 0: Advisor.Finance,
  "-": Advisor.Summary, "=": Advisor.Monuments,
});
/** Rows a page key scrolls the trade page by (WindowProcedureKeys.c PageKey); an arrow key scrolls by one. */
const TRADE_PAGE_ROWS = 12;
const TRADE_KEYS = Object.freeze({
  ArrowUp: { direction: 0, rows: 1 }, ArrowDown: { direction: 1, rows: 1 },
  PageUp: { direction: 0, rows: TRADE_PAGE_ROWS }, PageDown: { direction: 1, rows: TRADE_PAGE_ROWS },
});

/** Help message by advisor id (native advisorHelpTopics, one entry per advisor id). */
const ADVISOR_HELP_TOPICS = Object.freeze([0, 20, 21, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 373]);
/** Image focus ids the hover tooltips read (WindowsAdvisors.c: the tabs from 10, the help button 25). */
const TipImage = Object.freeze({ FirstTab: 10, Help: 25, FirstAdvice: 40 });
/**
 * Advisor buttons of the summary advice (the 13 native advice image buttons): at 32, 272 over the page, 27 pixels square
 * from image group 375 at the advisor's offset; the advisor-less one is the 18 by 27 help button of group 403.
 */
const ADVICE_BUTTON = Object.freeze({ tag: 375, x: 32, y: 272, width: 27, height: 27 });
const ADVICE_HELP_BUTTON = Object.freeze({ tag: 403, offset: 0, width: 18, height: 27 });
const ADVICE_IMAGE_OFFSETS = Object.freeze([0, 0, 3, 3, 6, 9, 12, 15, 18, 21, 24, 27, 30]);
/** Message type of the help index (BuildingInfoActionsShowMessageHelp). */
const HELP_INDEX_MESSAGE = 10;
/** Help message of the resource settings window (SmallButtonResourceSettingsHelp). */
const RESOURCE_SETTINGS_HELP_MESSAGE = 46;
/** Help button of the frame: image tag and offset of the question mark, placement and size in pixels. */
const HELP_BUTTON = Object.freeze({ tag: 403, offset: 0, x: 11, width: 27, height: 27 });
/** Pixels between the bottom of the outer panel and the top of the help button (native panelHeight - 2 blocks, less the button record's y of seven). */
const HELP_BOTTOM_GAP = 39;

/**
 * Pixel height of the outer panel of a page (the native panelHeight global the frame reads).
 * @param {Node[]} nodes the page nodes
 * @returns {number} the panel height in pixels, 0 when the page has no outer panel
 */
function pagePanelHeight(nodes) {
  const outer = nodes.find((node) => node?.classList?.contains("panel"));
  return outer ? Number(outer.style.getPropertyValue("--h")) || 0 : 0;
}

/**
 * The help button of the advisor frame (SmallButtonAdvisorHelp): opens the help message of the current advisor.
 * @param {object} context render context
 * @param {object} data window data with the city state
 * @param {number} advisor advisor id of the open page
 * @param {number} panelHeight outer panel height of the page in pixels
 * @returns {Promise<HTMLElement | null>} the help button, or null for an advisor without a help topic
 */
async function helpButton(context, data, advisor, panelHeight) {
  const topic = ADVISOR_HELP_TOPICS[advisor];
  if (topic === undefined || advisor === Advisor.None) return null;
  const node = await imageButton(context, { tag: HELP_BUTTON.tag, offset: HELP_BUTTON.offset }, "Help",
    () => openMessageType(context, data.state ?? {}, topic));
  node.dataset.tipImage = String(TipImage.Help);
  return place(node, HELP_BUTTON.x, panelHeight - HELP_BOTTOM_GAP, HELP_BUTTON.width, HELP_BUTTON.height);
}

/** Pages by advisor id; each is `async (context, data) => nodes` placed in the 640 x 480 area. */
export const ADVISOR_PAGES = {
  [Advisor.Labor]: laborPage,
  [Advisor.Military]: militaryPage,
  [Advisor.Navy]: navyPage,
  [Advisor.Political]: politicalPage,
  [Advisor.Ratings]: ratingsPage,
  [Advisor.Trade]: tradePage,
  [Advisor.Population]: populationPage,
  [Advisor.Health]: healthPage,
  [Advisor.Education]: educationPage,
  [Advisor.Entertainment]: entertainmentPage,
  [Advisor.Religion]: religionPage,
  [Advisor.Finance]: financePage,
  [Advisor.Summary]: summaryPage,
  [Advisor.Monuments]: monumentsPage,
};

/** Image tags of the frame: the screen background, the tab bar and the tab buttons. */
const ImageTag = Object.freeze({ Background: 11, TabBar: 429, Tabs: 428 });
/** The native screen the background covers and the tab bar's place below the 640 x 480 area. */
const SCREEN_WIDTH = 1024;
const SCREEN_HEIGHT = 768;
const AREA_WIDTH = 640;
const AREA_HEIGHT = 480;
const TAB_BAR_Y = 432;
/** Button image states after the normal image: focused, activated (the open advisor) and disabled. */
const TabState = Object.freeze({ Normal: 0, Focused: 1, Active: 2, Disabled: 3 });

/**
 * Tab buttons of the bar (advisors.tabs): x, y, width and height in the bar, the first image of the
 * button in tag 428 and the advisor it opens. The navy has no tab; the last button returns to the city.
 */
const TABS = Object.freeze([
  [12, 9, 33, 32, 0, Advisor.Labor],
  [52, 9, 39, 32, 4, Advisor.Military],
  [96, 9, 34, 32, 8, Advisor.Political],
  [135, 9, 38, 32, 12, Advisor.Ratings],
  [178, 9, 46, 32, 16, Advisor.Trade],
  [229, 9, 48, 32, 20, Advisor.Population],
  [282, 9, 35, 32, 24, Advisor.Health],
  [321, 9, 38, 32, 28, Advisor.Education],
  [363, 9, 39, 32, 32, Advisor.Entertainment],
  [406, 9, 35, 32, 36, Advisor.Religion],
  [445, 9, 40, 32, 40, Advisor.Finance],
  [490, 9, 46, 32, 44, Advisor.Summary],
  [542, 9, 40, 32, 48, Advisor.Monuments],
  [588, 9, 42, 32, 52, Advisor.None],
]);

/**
 * True when the scenario lets the player open `advisor` (the saved menu flags, indexed by advisor id;
 * a save without them allows every advisor).
 */
export function advisorAvailable(menuFlags, advisor) {
  if (!menuFlags || advisor >= menuFlags.length) return true;
  return menuFlags[advisor] !== 0;
}

/** Number of advisor records of the menu flags (the search wraps from the last one back to the first). */
const ADVISOR_RECORDS = 15;

/**
 * The advisor the overseers button opens (native TutorialFindAvailableAdvisor): `selection` itself when the scenario
 * allows it, otherwise the next allowed one after it, wrapping to advisor 1. Returns null when none is allowed.
 */
export function findAvailableAdvisor(menuFlags, selection) {
  if (advisorAvailable(menuFlags, selection)) return selection;
  for (let next = selection + 1; ; next += 1) {
    if (next >= ADVISOR_RECORDS) next = 1;
    if (next === selection) return null;
    if (advisorAvailable(menuFlags, next)) return next;
  }
}

/**
 * The check of a button that opens one advisor (native AdvisorsShowChecked): in a campaign mission an advisor the
 * tutorial rules have not unlocked yet posts the not-available warning instead of opening.
 * @param {object} context application context with the settings
 * @param {object|undefined} state city state with menuFlags and the warning slots
 * @param {number} advisor advisor number of the button
 * @returns {boolean} true when the advisor may open
 */
export function advisorMayOpen(context, state, advisor) {
  if (context.settings?.isCustomScenario || advisorAvailable(state?.menuFlags, advisor)) return true;
  if (state) postCityWarning(state, WARNING_NOT_AVAILABLE);
  return false;
}

/** Creates one tab button with its image states; `onPick` runs on click when it is enabled. */
async function tabButton(context, [x, y, width, height, offset, advisor], state, onPick) {
  const urls = await Promise.all([0, 1, 2, 3].map((step) => tagImageUrl(context, ImageTag.Tabs, offset + step)));
  const picture = el("img", { alt: "", class: "advisor-sprite" });
  const show = (step) => { picture.src = urls[step] ?? ""; };
  show(state);
  const node = el("button", { type: "button", class: "image-button", disabled: state === TabState.Disabled }, picture);
  if (state === TabState.Normal) {
    node.addEventListener("pointerenter", () => show(TabState.Focused));
    node.addEventListener("pointerleave", () => show(TabState.Normal));
  }
  node.addEventListener("click", () => onPick(advisor));
  return place(node, x, TAB_BAR_Y + y, width, height);
}

/**
 * Opens the advisor window on `advisor`. `data` is what the pages read: `{ state, info, parsed }`
 * (the city state, the scenario info and the parsed save). Resolves when the window closes.
 */
export async function openAdvisors(context, data, advisor) {
  if (data.state?.city) {
    // Opening the advisors turns the price view off (AdvisorOpenClearListFilter).
    data.state.city.resourceListFilter = 0;
    initializeAdvisors(data.state);
  }
  // The live advisor flags of the city (tutorial rules set in play change them, TutorialMissionMenuFlags).
  const menuFlags = data.state?.menuFlags ?? data.parsed?.sections?.menuFlags?.data;
  const background = await tagImageUrl(context, ImageTag.Background, 0);
  const tabBar = await tagImageUrl(context, ImageTag.TabBar, 0);
  let current = advisor;
  let nodes = [];
  let redraw = null;
  let close = null;
  /** Opens the festival window of the religion page; a held festival redraws the advisor. */
  data.festivalWindow ??= () => openFestivalWindow(context, data.state ?? {}, () => void show());
  /** Selects the rating the ratings page explains (native RatingsAdvisorSelect). */
  data.selectRating ??= (rating) => { if (data.state?.city) data.state.city.selectedRating = rating; void show(); };
  /** Opens the help of a god over the religion page (native ReligionGodAction, AdvisorOpenGodHelp). */
  data.godHelp ??= (god) => { data.godHelpShown = god; void show(); };
  /** Opens the advice of a summary row unless the row has none to give (native SummaryRowAction, AdvisorOpenSummaryAdvice). */
  data.summaryAdvice ??= (row) => {
    if (!canOpenSummaryAdvice(data.state?.city ?? {}, row)) return;
    data.summaryAdviceShown = row;
    void show();
  };
  data.requestActions ??= {
    /** Makes a request the current one while its question is open (native currentRequest). */
    select: (id) => { if (data.state) data.state.currentRequest = id; },
    /** Dispatches the goods or money of one kingdom request, then redraws the page. */
    dispatch: (id) => { dispatchRequest(data.state ?? {}, id); void show(); },
    /** Opens the donate window (RequestOpenDonate): the amount is kept within the savings. */
    openDonate: () => {
      const city = data.state?.city ?? {};
      city.donationAmount = Math.min(city.donationAmount ?? 0, city.personalSavings ?? 0);
      data.requestDialog = "donate";
      void show();
    },
    /** Opens the gift window (RequestOpenGift): a gift the savings cannot pay is replaced by the next smaller one. */
    openGift: () => {
      const city = data.state?.city ?? {};
      const costs = updateGiftCosts(city);
      if (city.giftChoice === 2 && costs[2] > city.personalSavings) city.giftChoice = 1;
      if (city.giftChoice === 1 && costs[1] > city.personalSavings) city.giftChoice = 0;
      data.requestDialog = "gift";
      void show();
    },
    /** Opens the salary window (RequestOpenSalary). */
    openSalary: () => { data.requestDialog = "salary"; void show(); },
    /** Sets the salary rank and its salary unless a countdown runs, then returns to the request page (RequestSetSalary). */
    setSalary: (rank) => {
      if (!setSalaryRank(data.state?.city ?? {}, rank)) return;
      data.requestDialog = null;
      void show();
    },
    /** Sets the donation to one of the five amounts, within the savings (RequestDonationAmount). */
    setDonationAmount: (index) => {
      const city = data.state?.city ?? {};
      city.donationAmount = Math.max(0, Math.min(DONATION_AMOUNTS[index], city.personalSavings ?? 0));
      void show();
    },
    /** Changes the donation by one arrow step, within the savings (RequestDonationStep). */
    stepDonation: (step) => {
      const city = data.state?.city ?? {};
      city.donationAmount = Math.max(0, Math.min((city.donationAmount ?? 0) + step, city.personalSavings ?? 0));
      void show();
    },
    /** Gives the chosen donation to the treasury and returns to the request page (RequestDonate). */
    donate: () => { donate(data.state ?? {}, data.state?.city?.donationAmount ?? 0); data.requestDialog = null; void show(); },
    /** Chooses a gift size when the savings can pay it (RequestSelectGift). */
    selectGift: (choice) => {
      const city = data.state?.city ?? {};
      if (city.giftCost[choice] > city.personalSavings) return;
      city.giftChoice = choice;
      void show();
    },
    /** Sends a gift of the chosen size to the kingdom, then returns to the request page (RequestSendGift). */
    sendGift: (choice) => {
      const city = data.state?.city ?? {};
      if (sendGift(data.state ?? {}, choice)) {
        const names = advanceGiftNames(Array.from(city.giftNameIndex), choice);
        names.forEach((name, index) => { city.giftNameIndex[index] = name; });
      }
      data.requestDialog = null;
      void show();
    },
    /** Leaves the donate or gift window for the request page (RequestDialogBack). */
    closeDialog: () => { data.requestDialog = null; void show(); },
  };
  data.burialActions ??= {
    /** Opens the burial goods window on a provision row (native MonumentSendAction), or shows the popup of a row that cannot open. */
    open: (index) => {
      const result = openBurialGoods(data.state ?? {}, index);
      if (result.opened) {
        data.burialDialog = true;
        void show();
      } else if (result.popup !== null) {
        void familyPopup(context, result.popup, { buttons: result.popupMode });
      }
    },
    /** Leaves the window without sending (BurialBackAction). */
    back: () => { backBurialGoods(data.state ?? {}); data.burialDialog = false; void show(); },
    /** Chooses the largest amount that can be sent (BurialAllAction). */
    selectAll: () => { selectAllBurialGoods(data.state ?? {}); void show(); },
    /** Raises the chosen amount by one load. */
    increase: () => { increaseBurialGoods(data.state ?? {}); void show(); },
    /** Lowers the chosen amount by one load (a click is the left button pressed). */
    decrease: () => { decreaseBurialGoods(data.state ?? {}, true); void show(); },
    /** Sends the chosen amount and returns to the advisor page (BurialSendAction). */
    send: () => { consumeBurialGoods(data.state ?? {}, { mapRefresh: data.mapRefresh }); data.burialDialog = false; void show(); },
  };
  /** Centres the city on an unfinished monument and closes the advisors (native MonumentGotoAction). */
  data.monumentGoto ??= (slot) => monumentGoto(data.state ?? {}, slot, (tile) => { context.goToTile?.(tile); close?.(); });
  data.tradeActions ??= {
    /** Opens the resource settings window on a row (native ResourceAdvisorSelect). */
    select: (row) => {
      const resource = selectTradeRow(data.state ?? { city: {} }, row);
      if (!resource) return;
      data.settingsResource = resource;
      void show();
    },
    /** Scrolls the list by one row with an arrow (TradeAdvisorScroll), then redraws. */
    scroll: (direction) => { scrollTradeList(data.state ?? { city: {} }, direction); void show(); },
    /** Sets the first row from the scrollbar (UiPlayerListScrollClick), then redraws. */
    scrollTo: (first) => {
      const city = data.state?.city;
      if (!city || city.resourceScroll === first) return;
      city.resourceScroll = first;
      void show();
    },
    /** Flips the price view (ResourceAdvisorToggleFilter), then redraws. */
    toggleFilter: () => { toggleTradeFilter(data.state ?? { city: {} }); void show(); },
    /** Leaves the advisors for the empire map (ResourceSettingsReturn, WorldMapShow). */
    empireMap: () => {
      close?.();
      void import("../empire/empireWindow.js").then(({ openEmpire }) => openEmpire(context, { state: data.state, info: data.info, parsed: data.parsed }));
    },
  };
  /** Shows a trade warning of the import or export button (group 5 title and body) in a message box with OK. */
  const tradeWarning = async (warning) => {
    if (!warning) return;
    await messageBox(context, context.texts.get(WARNING_GROUP, warning.title), context.texts.get(WARNING_GROUP, warning.body),
      [{ label: context.texts.get(...CommonText.Ok), value: true }]);
  };
  data.settingsActions ??= {
    /** Turns the industry of the resource on or off (ResourceSettingsToggleIndustry). */
    industry: () => { toggleIndustry(data.state, data.settingsResource); void show(); },
    /** Presses the import button (ResourceSettingsImport), with its warning when refused. */
    import: () => { const warning = pressImport(data.state, data.settingsResource); void show(); void tradeWarning(warning); },
    /** Presses the export button (ResourceSettingsExport), with its warning when refused. */
    export: () => { const warning = pressExport(data.state, data.settingsResource); void show(); void tradeWarning(warning); },
    /** Changes the trade amount with an arrow (ResourceSettingsAmount). */
    amount: (parameter) => { changeTradeAmount(data.state, data.settingsResource, parameter); void show(); },
    /** Flips the stockpile flag (ResourceSettingsStockpile). */
    stockpile: () => { toggleStockpile(data.state, data.settingsResource); void show(); },
    /** Opens the help message of the window. */
    help: () => openMessageType(context, data.state ?? {}, RESOURCE_SETTINGS_HELP_MESSAGE),
    /** Returns to the trade page. */
    back: () => { data.settingsResource = null; void show(); },
  };
  data.laborActions ??= {
    /** Opens the priority popup of a sector (native LaborAdvisorOpenPriority), then redraws the page. */
    openPriority: (category) => { data.laborPopup = openLaborPriority(data.state ?? {}, category); void show(); },
    /** Sets the popup sector's priority (0 clears it), closes the popup and redraws the page. */
    setPriority: (value) => { setLaborPriority(data.state ?? {}, data.laborPopup?.category ?? 0, value); data.laborPopup = null; void show(); },
    /** Raises or lowers the wage rate by one step and redraws the page. */
    changeWage: (step) => { changeWageRate(data.state ?? {}, step); void show(); },
  };
  data.financeActions ??= {
    /** Raises or lowers the tax rate by one step (native FinanceAdvisorChangeTax) and redraws the page. */
    changeTax: (step) => { changeTaxRate(data.state ?? {}, step); void show(); },
  };
  data.populationActions ??= {
    /**
     * Makes a small graph the large one (native PopulationGraphAction): the mode is kept in the saved graph mode
     * record, then the page redraws.
     */
    graph: (parameter) => {
      data.graphMode = nextGraphMode(data.graphMode ?? readGraphMode(data.parsed), parameter);
      const raw = data.parsed?.sections?.graphMode?.data;
      if (raw && raw.byteLength >= 4) new DataView(raw.buffer, raw.byteOffset, raw.byteLength).setInt32(0, data.graphMode, true);
      void show();
    },
  };
  /** Popup keys of the military buttons (native popup ids of MilitaryOverseerActions.c) and the sim popup names. */
  const MilitaryPopupKey = Object.freeze({ requestNeedsShip: 36, requestNeedsLand: 38, noRequest: 40, chooseRequest: 102 });
  /**
   * Opens the popup of a military button when the sim gives one (native MilitaryPopup with PopupNoOperation): the
   * service popups have one button, the request chooser has none (a "click to continue" line).
   */
  const openMilitaryPopup = (name) => {
    const key = MilitaryPopupKey[name];
    if (key === undefined) return;
    void familyPopup(context, key, { buttons: name === "chooseRequest" ? 0 : 1 });
  };
  /** Dispatches the kingdom's requests (native MilitaryOverseerDispatchKingdomRequests); the chooser opens the political advisor. */
  const dispatchRequests = (shown) => {
    const result = dispatchKingdomRequests(data.state ?? {}, shown);
    if (result.chooseRequest) { pick(Advisor.Political); openMilitaryPopup("chooseRequest"); }
    void show();
  };
  data.militaryActions ??= {
    /** Sends a company back to its fort (native MilitaryOverseerReturnCompanyToFort), then redraws the page; a company on a request does nothing (Company). */
    returnToFort: (company) => {
      if (company.requestEventId >= 0) return;
      legionToStandard(data.state ?? {}, company.id); void show();
    },
    /** Focuses the city on a company and closes the advisors (native MilitaryOverseerGoToCompany); a company on a request does nothing. */
    goTo: (company) => {
      if (company.requestEventId >= 0) return;
      context.goToTile?.({ x: company.x, y: company.y }); close?.();
    },
    /** Switches the kingdom service of a company and shows its popup (native MilitaryOverseerToggleKingdomService). */
    toggleService: (company) => {
      openMilitaryPopup(toggleLegionKingdomService(data.state ?? {}, company.id));
      void show();
    },
    /** Sends the companies on kingdom service to the open requests (native MilitaryOverseerDispatchKingdomRequests). */
    dispatch: () => dispatchRequests(legionRecallShown(companyRows(data.state ?? {}))),
    /** Opens the navy page (native MilitaryPageAction with parameter 3). */
    showNavy: () => pick(Advisor.Navy),
  };
  data.navyActions ??= {
    /** Focuses the city on a warship and closes the advisors (native MilitaryOverseerGoToShip); a warship on a request does nothing. */
    goTo: (ship) => {
      if (ship.requestEventId >= 0) return;
      context.goToTile?.({ x: ship.x, y: ship.y }); close?.();
    },
    /** Sends a warship back to its dock (native MilitaryOverseerReturnShipToDock). */
    returnToDock: (ship) => { returnShipToDock(data.state ?? {}, ship); void show(); },
    /** Switches the kingdom service of a warship and shows its popup (native MilitaryOverseerToggleShipKingdomService). */
    toggleService: (ship) => {
      openMilitaryPopup(toggleShipKingdomService(data.state ?? {}, ship));
      void show();
    },
    /** Sends the warships on kingdom service to the open requests (the footer of the navy page). */
    dispatch: () => dispatchRequests(navyRecallShown(activeWarships(data.state ?? {}))),
    /** Opens the military page (native MilitaryPageAction with parameter 2). */
    showMilitary: () => pick(Advisor.Military),
  };

  /** Builds the frame and the page of the current advisor, then redraws the window. */
  const show = async () => {
    const tabs = await Promise.all(TABS.map((tab, index) => {
      const last = index === TABS.length - 1;
      const state = tab[5] === current ? TabState.Active
        : !last && !advisorAvailable(menuFlags, tab[5]) ? TabState.Disabled : TabState.Normal;
      return tabButton(context, tab, state, pick);
    }));
    tabs.forEach((tab, index) => { tab.dataset.tipImage = String(TipImage.FirstTab + index); });
    /* The donate and gift windows replace the request page and the help button (RequestDialogFrame). */
    const dialog = current === Advisor.Political && data.requestDialog ? (data.requestDialog === "donate" ? donatePage : data.requestDialog === "salary" ? salaryPage : giftPage) : null;
    const burial = current === Advisor.Monuments && data.burialDialog ? burialPage : null;
    /* The resource settings window replaces the trade page input and the help button (ResourceSettingsFrame). */
    const settings = current === Advisor.Trade && data.settingsResource !== null ? resourceSettingsPage : null;
    const page = burial ?? settings ?? dialog ?? ADVISOR_PAGES[current];
    const pageNodes = page ? (await Promise.all([await page(context, data)].flat(Infinity))).flat(Infinity) : [];
    const help = dialog || burial || settings ? null : await helpButton(context, data, current, pagePanelHeight(pageNodes));
    /* The god help is drawn over the religion page and its help button (window WindowGodHelp). */
    const godHelp = current === Advisor.Religion && data.godHelpShown !== null ? godHelpNodes(context, data.godHelpShown) : [];
    const advice = current === Advisor.Summary && data.summaryAdviceShown !== null ? await adviceNodes(data.summaryAdviceShown) : [];
    nodes = [
      place(el("img", { alt: "", class: "advisor-sprite", src: background ?? "", "data-tip-advisor": current }),
        -(SCREEN_WIDTH - AREA_WIDTH) / 2, -(SCREEN_HEIGHT - AREA_HEIGHT) / 2),
      place(el("img", { alt: "", class: "advisor-sprite", src: tabBar ?? "" }), 0, TAB_BAR_Y),
      ...tabs,
      ...pageNodes,
      ...(help ? [help] : []),
      ...godHelp,
      ...advice,
    ];
    redraw?.();
  };

  /**
   * Nodes of the advice window of a summary row (CitySummaryAdviceLive): the panel, and the advisor button at 32, 272 when
   * the menu flags enable that advisor. The advisor is kept on the player record (adviceAdvisor); the button shows that
   * advisor (ActionShowAdvisor), the advisor-less one opens the help index (ActionBuildingHelp, message 10).
   * @param {number} row summary row 0..11
   * @returns {Promise<HTMLElement[]>} the nodes
   */
  async function adviceNodes(row) {
    const city = data.state?.city ?? {};
    const result = summaryAdvice(data.state ?? {}, row);
    if (!result) return summaryAdviceNodes(context, -1);
    city.adviceAdvisor = result.advisor;
    const nodes = summaryAdviceNodes(context, result.entry);
    const adv = result.advisor;
    if (result.entry < 0 || !menuFlags || !menuFlags[adv]) return nodes;
    const record = adv === Advisor.None ? ADVICE_HELP_BUTTON : { ...ADVICE_BUTTON, offset: ADVICE_IMAGE_OFFSETS[adv] };
    const button = await imageButton(context, record, "", () => {
      data.summaryAdviceShown = null;
      if (adv === Advisor.None) {
        void show();
        openMessageType(context, data.state ?? {}, HELP_INDEX_MESSAGE);
        return;
      }
      current = adv;
      void show();
    });
    button.dataset.tipImage = String(TipImage.FirstAdvice + adv);
    nodes.push(place(button, ADVICE_BUTTON.x, ADVICE_BUTTON.y, record.width, record.height));
    return nodes;
  }

  /**
   * Switches to another advisor, or closes the window for the city button (native HostTabAction): an advisor the
   * scenario allows (any in a custom scenario) becomes the current one and the one the overseers button opens next.
   */
  function pick(next) {
    if (data.requestDialog || data.burialDialog || data.settingsResource !== null || data.godHelpShown !== null || data.summaryAdviceShown !== null) return;
    if (next === Advisor.None) return close?.();
    if (!context.settings?.isCustomScenario && !advisorAvailable(menuFlags, next)) return;
    if (context.settings) context.settings.lastAdvisor = next;
    if (next === current) return;
    current = next;
    data.laborPopup = null;
    void show();
  }

  /**
   * Answers an advisor key (CityHotkeyShowAdvisor): the key of the open advisor returns to the city, another one opens
   * its advisor or warns that the assignment does not have it (AdvisorsShowChecked).
   */
  function pickByKey(next) {
    if (next === current) {
      if (data.state?.city) data.state.city.resourceListFilter = 0;
      close?.();
      return;
    }
    if (!context.settings?.isCustomScenario && !advisorAvailable(menuFlags, next)) {
      if (data.state) postCityWarning(data.state, WARNING_NOT_AVAILABLE);
      return;
    }
    if (data.state?.city) {
      data.state.city.resourceListFilter = 0;
      initializeAdvisors(data.state);
    }
    pick(next);
  }

  /* The advisor keys, and the scroll keys of the trade page, while the advisor page itself is in front. */
  const onKey = (event) => {
    if (event.ctrlKey || event.altKey || event.metaKey || event.target?.closest?.("input, textarea")) return;
    if (data.requestDialog || data.burialDialog || data.settingsResource !== null || data.godHelpShown !== null || data.summaryAdviceShown !== null) return;
    if (document.querySelectorAll("dialog[open]").length > 1) return;
    const scroll = current === Advisor.Trade ? TRADE_KEYS[event.key] : undefined;
    if (scroll) {
      event.preventDefault();
      for (let row = 0; row < scroll.rows; row += 1) scrollTradeList(data.state ?? { city: {} }, scroll.direction);
      void show();
      return;
    }
    const next = HOTKEY_ADVISORS[event.key];
    if (next === undefined || event.repeat) return;
    event.preventDefault();
    pickByKey(next);
  };

  /* A right-click inside the donate or gift window returns to the request page instead of closing the advisors. */
  const onContextMenu = (event) => {
    if (!event.target.closest?.(".advisors-window")) return;
    if (!data.requestDialog && !data.burialDialog && !data.laborPopup && data.settingsResource === null && data.godHelpShown === null && data.summaryAdviceShown === null) {
      /* A right click on the advisors closes them and turns the price view off (native input: right click -> city). */
      if (data.state?.city) data.state.city.resourceListFilter = 0;
      return;
    }
    event.preventDefault();
    event.stopPropagation();
    if (data.burialDialog) {
      /* A right click in the burial window returns to the advisors (native input: right click -> window 7). */
      data.burialDialog = false;
    }
    data.requestDialog = null;
    /* A right click in the labor priority window returns to the labor page (native input: right click -> window 7). */
    data.laborPopup = null;
    /* A right click in the resource settings window returns to the trade page (native input: right click -> window 7). */
    data.settingsResource = null;
    /* A right click in the god help returns to the religion page (native input: right click -> window 7). */
    data.godHelpShown = null;
    data.summaryAdviceShown = null;
    void show();
  };
  document.addEventListener("contextmenu", onContextMenu, true);
  data.requestDialog = null;
  data.burialDialog = false;
  data.settingsResource = null;
  data.godHelpShown = null;
  data.summaryAdviceShown = null;
  await show();
  addEventListener("keydown", onKey);
  return nativeWindow((again, done) => {
    redraw = again;
    close = done;
    return nodes;
  }, null, "city-window advisors-window").finally(() => {
    document.removeEventListener("contextmenu", onContextMenu, true);
    removeEventListener("keydown", onKey);
  });
}
