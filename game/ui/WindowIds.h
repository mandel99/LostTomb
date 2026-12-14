#pragma once

/* The game's window ids: the byte at 0x00E38DDA that the draw dispatcher
   (ForegroundDispatchLive) and the input dispatcher switch on.
   Each name says what the native draws or does for that id; the value is
   the native byte. Ids no code writes stay unnamed. */
typedef enum WindowId {
    WindowFrontMenu = 0x00,             /* intro front menu */
    WindowCity = 0x01,                  /* city view with the sidebar */
    WindowCitySidebarSlide = 0x02,      /* sidebar collapse/expand animation */
    WindowCityTopMenu = 0x03,           /* top menu bar dropdown over the city */
    WindowTimedTransition = 0x04,       /* 0x0041AA60: waits for the deadline
                                           or a right release, then opens the
                                           stored window */
    WindowMessageDialog = 0x05,
    WindowCityBuildMenu = 0x06,         /* build submenu popup over the city */
    WindowAdvisors = 0x07,
    WindowCityOverlayMenu = 0x08,
    WindowBuildingInfo = 0x09,
    WindowDisplayOptions = 0x0a,
    WindowSoundOptions = 0x0b,
    WindowSpeedOptions = 0x0c,
    WindowFileDialog = 0x0d,            /* load/save game */
    WindowNumericInput = 0x0e,
    WindowSelectList = 0x0f,
    WindowMapFileDialog = 0x10,         /* editor map load/save */
    WindowMessageList = 0x11,
    WindowCityAlternate = 0x12,         /* handled like the city view */
    WindowVideo = 0x13,                 /* Smacker video, optional dialog */
    WindowWorldMap = 0x14,
    WindowEditorEmpireMap = 0x15,
    WindowEditorStartYear = 0x16,
    WindowCampaignMenu = 0x17,
    WindowEditorEvent = 0x18,
    WindowEditorFlood = 0x19,
    WindowEditorAllowedBuildings = 0x1b,
    WindowEditorWinCriteria = 0x1c,
    WindowLegionCommand = 0x1e,         /* a legion selected on the map */
    WindowTransportCommand = 0x1f,      /* a transport ship selected */
    WindowWarshipCommand = 0x20,        /* a warship selected */
    WindowTooltip = 0x23,
    WindowEditorTradeAmounts = 0x24,
    WindowEditorSettings = 0x25,
    WindowTradeRouteOpened = 0x26,      /* 0x00525B90 panel after opening a trade route */
    WindowEditorEventList = 0x27,
    WindowResourceSettings = 0x28,
    WindowLaborPriority = 0x2a,
    WindowFestival = 0x2b,
    WindowSalary = 0x2c,
    WindowDonate = 0x2d,
    WindowGift = 0x2e,
    WindowPlayerSelection = 0x2f,
    WindowMainMenu = 0x30,
    WindowMissionEnd = 0x33,            /* mission end dialog (won or lost) */
    WindowMissionChoice = 0x34,
    WindowMissionBriefing = 0x35,
    WindowNameInput = 0x36,
    /* 0x37..0x3A: the demo's three closing advertisement pictures and
       its notice (text 62:9, "unused (demo message)"); no native code
       enters them. */
    WindowEndPicture1 = 0x37,
    WindowEndPicture2 = 0x38,
    WindowEndPicture3 = 0x39,
    WindowEndNotice = 0x3a,
    WindowMissionBriefingAlt = 0x3b,    /* drawn as 0x35; no direct native write */
    WindowLogoScreen = 0x3c,            /* boot background: the logo image group */
    WindowMapSelection = 0x3d,
    WindowDisplayConfirm = 0x3e,
    WindowPopup = 0x3f,
    WindowIntroVideo = 0x40,
    WindowCreditsVideo = 0x41,
    WindowCampaignTransition = 0x42,    /* timed transition into the mission end */
    WindowMissionWon = 0x43,            /* first victory popup */
    WindowLogoVideo = 0x44,
    WindowDifficultyOptions = 0x45,
    WindowEditorGods = 0x46,
    WindowEditorEmpireWarning = 0x47,   /* the empire editor's resource warning, drawn once */
    WindowSelectListAlt = 0x48,         /* drawn as 0x0F; no direct native write */
    WindowFortLegionCommand = 0x49,     /* legion command opened from its fort */
    WindowVideoPlayer = 0x4a,
    WindowEditorMonuments = 0x4b,
    WindowBurialProvisions = 0x4c,
    WindowSalaryFromInfo = 0x4d,
    WindowEditorTradePrices = 0x4e,
    WindowSummaryAdvice = 0x4f,
    WindowGodHelp = 0x50,
    WindowNameList = 0x51,
    WindowHoldFestival = 0x52,
    WindowHighScores = 0x53,
    WindowModalMessageBox = 0x54,       /* blocks the keys while a box is open */
    WindowCheatInput = 0x55,
    WindowGameOptions = 0x56
} WindowId;
