#pragma once

#include "ui/TitleMenuBackground.h"
#include "ui/MenuScreens.h"

#include <stdint.h>

typedef enum ScreenBackgroundAction {
    ScreenBackgroundSidebar, /* 0x0051E990 */
    ScreenBackgroundIntermezzo, /* 0x0041A850 */
    ScreenBackgroundMessageDialog, /* 0x004C5CC0 */
    ScreenBackgroundBuildMenu, /* 0x0051FFD0 */
    ScreenBackgroundAdvisors, /* 0x00520EA0 */
    ScreenBackgroundOverlayMenu, /* 0x005208C0 */
    ScreenBackgroundBuildingInfo, /* 0x004F8E60 */
    ScreenBackgroundFileDialog, /* 0x00532340 */
    ScreenBackgroundMapFileDialog, /* 0x005325F0 */
    ScreenBackgroundMessageList, /* 0x004E1870 */
    ScreenBackgroundEmpire, /* 0x0052D4D0 */
    ScreenBackgroundEditorEmpire, /* 0x0052D4E0 */
    ScreenBackgroundMissionSelection, /* 0x0041C2D0 */
    ScreenBackgroundTooltip, /* 0x004CAF10 */
    ScreenBackgroundCityIntro, /* 0x00525B90 */
    ScreenBackgroundAdvisor, /* 0x00520F40 */
    ScreenBackgroundAdvisorTrade, /* 0x00559E10 */
    ScreenForegroundAdvisorTrade, /* 0x0055A0E0 */
    ScreenBackgroundAdvisorLabor, /* 0x00521080 */
    ScreenForegroundAdvisorLabor, /* 0x005215D0 */
    ScreenBackgroundLaborPriority, /* 0x00521800 */
    ScreenBackgroundFestivalDialog, /* 0x00529320 */
    ScreenBackgroundSetSalary, /* 0x00524E20 */
    ScreenBackgroundDonateToCity, /* 0x005250F0 */
    ScreenBackgroundSendGift, /* 0x005255A0 */
    ScreenBackgroundPlayerSelection, /* 0x00516630 */
    ScreenBackgroundMainMenu, /* 0x004CB4D0 */
    ScreenBackgroundVictory, /* 0x004194C0 */
    ScreenBackgroundMissionChoice, /* 0x0041AAA0 */
    ScreenBackgroundBriefing, /* 0x0041A180 */
    ScreenBackgroundNameInput, /* 0x00520B60 */
    ScreenBackgroundEndPicture1, /* 0x00417E80 */
    ScreenBackgroundEndPicture2, /* 0x00417EB0 */
    ScreenBackgroundEndPicture3, /* 0x00417EE0 */
    ScreenBackgroundEndPictureFinal, /* 0x00417F10 */
    ScreenBackgroundLogo, /* 0x00520E00 */
    ScreenBackgroundMapSelection, /* 0x0041E5C0 */
    ScreenBackgroundDisplayModeConfirmation, /* 0x00534540 */
    ScreenBackgroundPopupDialog, /* 0x00425570 */
    ScreenBackgroundVictoryDialog, /* 0x004191F0 */
    ScreenBackgroundBurialProvisions, /* 0x00537940 */
    ScreenBackgroundAdvisorComment, /* 0x00538050 */
    ScreenBackgroundAdvisorText, /* 0x00538850 */
    ScreenBackgroundNameList, /* 0x00520D00 */
    ScreenBackgroundHoldFestival, /* 0x00516080 */
    ScreenBackgroundHighScores, /* 0x004C5660 */
    ScreenBackgroundLoading /* 0x00520AF0 */
} ScreenBackgroundAction;

typedef struct ScreenBackgroundDispatchOperations {
    void *userData;
    void (*drawAction)(void *userData,
        ScreenBackgroundAction action);
    void (*drawSelectList)(void *userData, int32_t x, int32_t y,
        int32_t rows);
    void (*setInitialDispatchTraining)(void *userData,
        int32_t enabled);
} ScreenBackgroundDispatchOperations;

typedef struct ScreenBackgroundDispatchContext {
    uint8_t *redrawRequested; /* 0x00E38DCA */
    int32_t tooltipWindowOverrideActive; /* 0x00D3A6E4 */
    uint32_t tooltipWindowOverrideId; /* 0x00D3A6C4 */
    uint8_t currentWindowId; /* 0x00E38DDA */
    int32_t selectListX; /* 0x00605954 */
    int32_t selectListY; /* 0x0060594C */
    int32_t selectListRows; /* 0x00605950 */
    const TitleMenuBackgroundContext *titleMenuBackground;
    const MenuScreenContext *logoScreen;
    const ScreenBackgroundDispatchOperations *operations;
} ScreenBackgroundDispatchContext;

/* Original Pharaoh.exe entry 0x004D71C0. The action callbacks must be bound
   to the corresponding typed draw owners by the runtime host. Window 0 and
   logo window 0x3C call their typed C owners directly. */
void ScreenBackgroundDispatch(
    const ScreenBackgroundDispatchContext *context,
    int32_t forceRedraw);
