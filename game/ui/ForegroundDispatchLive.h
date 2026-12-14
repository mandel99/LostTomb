#pragma once
#include "ui/WindowDrawOperations.h"
#include "building/TypeQueries.h"
#include "commerce/EmpireQueries.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
/* Typed native-argument adapters; bind canonical owner contexts through user. */
typedef struct ForegroundDispatchOperations {
    void *user;
    void (*imageButtons)(void *,int32_t,int32_t,ImageButtonRecord *,int32_t); /* 00425730 */
    void (*squareButtons)(void *,int32_t,int32_t,const SquareButtonRecord *,int32_t); /* 004256A0 */
    void (*videoBlit)(void *,void *); /* 00413470 */
    void (*editorPreviewDraw)(void *); /* 004138D0 */
    void (*fastForwardNoteDraw)(void *); /* 00414C40 */
    void (*frontMenuDraw)(void *); /* 004180C0 */
    void (*missionBriefingDrawScroll)(void *); /* 00418F70 */
    void (*missionChoiceDrawMarkers)(void *); /* 00419140 */
    void (*victoryDialogDrawForeground)(void *); /* 00419DB0 */
    uint8_t (*campaignHasChoices)(void *); /* 0041B8F0 */
    int32_t (*campaignMenuImageButtonCount)(void *); /* 0041BB30 */
    void (*campaignMenuDraw)(void *); /* 0041BE10 */
    void (*cheatInputDraw)(void *); /* 0041D210 */
    ImageButtonRecord * (*mapSelectionRowButtons)(void *); /* 0041E100 */
    ImageButtonRecord * (*mapSelectionImageButtons)(void *); /* 0041E130 */
    uint8_t (*mapSelectionDifficultyButtonsVisible)(void *); /* 0041E140 */
    int32_t (*mapSelectionImageButtonCount)(void *); /* 0041E170 */
    void (*mapSelectionDrawList)(void *); /* 0041F220 */
    void (*menuDropdownDraw)(void *); /* 00425430 */
    void (*popupMessageDrawForeground)(void *); /* 00425640 */
    int32_t (*handleButtonMouse)(void *,int32_t,int32_t,GenericButton *,int32_t); /* 004261D0 */
    int32_t (*getButtonFocus)(void *,int32_t,int32_t,GenericButton *,int32_t,int32_t,int32_t); /* 00426450 */
    void (*placementCostDraw)(void *); /* 0043E1A0 */
    void (*editorEventListDraw)(void *); /* 00448640 */
    void (*eventEditorDraw)(void *); /* 0044AAF0 */
    void (*highScoresDrawBackground)(void *); /* 004C5660 */
    void (*messageDialogDraw)(void *); /* 004C7340 */
    void (*tooltipDrawComposedTextBox)(void *); /* 004CAF10 */
    void (*mainMenuDrawForeground)(void *); /* 004CB5A0 */
    int32_t (*layoutButtons)(void *,int32_t,int32_t,GenericButton *,int32_t,int32_t); /* 004D6740 */
    void (*cityRenderCurrentView)(void *); /* 004DDDC0 */
    void (*cityMessageQueueProcess)(void *); /* 004E1320 */
    void (*messageListDrawMessages)(void *); /* 004E1A50 */
    void (*windowsDebugFrameUpdate)(void *); /* 004E61F0 */
    void (*tabStripDrawAll)(void *); /* 004F7770 */
    void (*buildingInfoLiveDrawForeground)(void *); /* 004F94A0 */
    int32_t (*buildingOrderCount)(void *); /* 005027B0 */
    void (*buildingInfoDrawAdvisorButtons)(void *); /* 00515BF0 */
    void (*festivalWindowDrawForeground)(void *); /* 00516210 */
    int32_t (*playerSelectionImageButtonCount)(void *); /* 005165B0 */
    void (*playerSelectionDrawForeground)(void *); /* 00516720 */
    void (*frontMenuOpenPlayerSelection)(void *); /* 00516BB0 */
    void (*sidebarDrawButtons)(void *); /* 0051EC90 */
    void (*sidebarDrawCaption)(void *,int32_t,int32_t); /* 0051ED30 */
    void (*sidebarDrawMinimap)(void *,int32_t); /* 0051EFB0 */
    void (*cityDrawMissionStatus)(void *); /* 0051F790 */
    void (*citySidebarSlide)(void *); /* 0051FD60 */
    void (*cityBuildPopupDrawForeground)(void *); /* 00520000 */
    void (*cityOverlayMenuDraw)(void *); /* 005208F0 */
    void (*nameInputDraw)(void *); /* 00520B90 */
    void (*nameListDraw)(void *); /* 00520D00 */
    void (*advisorsDraw)(void *); /* 00521060 */
    void (*laborAdvisorDrawCategories)(void *); /* 005215D0 */
    void (*laborPriorityPopupDrawFocus)(void *); /* 005219C0 */
    void (*militaryAdvisorDrawForeground)(void *); /* 00522A60 */
    void (*navyAdvisorDrawForeground)(void *); /* 00523BB0 */
    void (*advisorFourDraw)(void *); /* 00524840 */
    void (*salaryDraw)(void *); /* 00524E20 */
    void (*donateDraw)(void *); /* 005253C0 */
    void (*giftDraw)(void *); /* 00525720 */
    void (*advisorSevenDraw)(void *); /* 005271F0 */
    void (*advisorElevenDraw)(void *); /* 005292B0 */
    void (*festivalDialogDraw)(void *); /* 00529530 */
    void (*provisionDraw)(void *); /* 0052B6D0 */
    void (*empireBackgroundDraw)(void *); /* 0052D4D0 */
    void (*empireWindowDrawCityName)(void *); /* 0052D940 */
    void (*empireEditorModeDraw)(void *); /* 0052E6F0 */
    void (*empireEditorInfoDraw)(void *); /* 0052EC50 */
    void (*empireMapDraw)(void *); /* 0052F8B0 */
    void (*editorStartYearDraw)(void *); /* 005305E0 */
    void (*editorFloodDraw)(void *); /* 00530780 */
    void (*numericInputDraw)(void *,int32_t,int32_t); /* 005309B0 */
    void (*selectListDraw)(void *,int32_t,int32_t,int32_t); /* 00530D70 */
    void (*displayOptionsDraw)(void *); /* 00531190 */
    void (*gameOptionsDraw)(void *); /* 00531480 */
    void (*difficultyOptionsDraw)(void *); /* 00531BE0 */
    void (*speedOptionsDraw)(void *); /* 00531CC0 */
    void (*soundOptionsDraw)(void *); /* 00531EF0 */
    void (*fileDialogDraw)(void *); /* 00532340 */
    void (*mapFileDialogDraw)(void *); /* 005325F0 */
    void (*editorSettingsDraw)(void *); /* 00532920 */
    void (*editorAllowedBuildingsDraw)(void *); /* 00532FE0 */
    void (*editorWinCriteriaDraw)(void *); /* 00533470 */
    void (*editorSidebarTextDraw)(void *); /* 00533E70 */
    void (*editorTradeAmountsDraw)(void *); /* 00534320 */
    void (*displayConfirmDraw)(void *); /* 005345A0 */
    void (*debugCityDraw)(void *); /* 00534610 */
    void (*debugEvolutionDraw)(void *); /* 00534DF0 */
    void (*debugBuildingDraw)(void *); /* 00535080 */
    void (*debugWalkerDraw)(void *); /* 00536120 */
    void (*editorGodsWindowDraw)(void *); /* 00537260 */
    void (*editorMonumentsDraw)(void *); /* 005374A0 */
    void (*burialProvisionsDraw)(void *); /* 00537A50 */
    void (*editorTradePricesDraw)(void *); /* 00537CF0 */
    void (*smackerVideoDraw)(void *,int32_t); /* 00538FA0 */
    void (*resourceOverviewDraw)(void *); /* 0055A0E0 */
    void (*resourceSettingsDraw)(void *,int32_t); /* 0055AD30 */
    void (*streamPlay)(void *,const char *,uint32_t,uint32_t); /* 0055F449 */
    int32_t (*streamIsPlaying)(void *,uint32_t); /* 0055F5A1 */
} ForegroundDispatchOperations;
typedef struct ForegroundDispatchLiveState {
    const WindowGlobals *g;
    const ForegroundDispatchOperations *ops;
    const uint8_t *window; /* 0x00E38DDA */
    uint8_t *uiRedraw; /* 0x00E38DC9 */
    const uint8_t *musicEnabled,*fastForwardNote,*victoryState,*missionChoice; /* 0x00E38E64,0x00E3908C,0x00E38DD9,0x007027A4 */
    uint8_t *rightReleased; /* 0x00E38DF8 */
    const int32_t *digitalOk,*editorActive,*editorPreview,*cityViewWidth; /* 0x00F55B88,0x00605A3C,0x00605A38,0x00F53F64 */
    const int32_t *dialogVideo,*tooltipWindow; /* 0x00D3B180,0x00D3A6C4 */
    void *const *videoPlayer; /* 0x006FDC54 */
    const char *setupMusic; /* 0x005761AC */
    const int32_t *ordersShown,*buildingId,*orderCount,*buildingKind,*buildingX,*buildingY,*buildingHeight; /* 0x00EADCC0,0x00EADD6C,0x00F53DD8,0x00EADD50,0x00EADD90,0x00EADD8C,0x00EADD84 */
    const uint32_t *orderTypes; /* 0x00F53E70,36 entries */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *soundAnimation,*speedAnimation; /* 0x00F53F1C,0x00F53F20 */
    const int32_t *empireMode,*empireObjectMode,*empireSelected; /* 0x00775928,0x00775920,0x0077591C */
    const EmpireObjectRecord *empireObjects; /* 0x0077F748 */
    const int32_t *numericX,*numericY,*listX,*listY,*listRows; /* 0x00605974,0x00605970,0x00605954,0x0060594C,0x00605950 */
    const int32_t *advisor,*currentPlayer,*tradeResource; /* 0x00605A44,0x00EAAC28,0x0060598C */
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *briefingX,*briefingY,*displayMode; /* 0x006FDCA0,0x006FDC9C,0x00E38E68 */
    ImageButtonRecord *missionButtons; /* 0x0057BE30 */
    ImageButtonRecord *buildingButtons; /* 0x005C7B10 */
    ImageButtonRecord *empireHelp; /* 0x005C7CE8 */
    ImageButtonRecord *empireExit; /* 0x005C7D10 */
    ImageButtonRecord *empireAdvisors; /* 0x005C7D38 */
    ImageButtonRecord *cityIntro; /* 0x005C7D60 */
    ImageButtonRecord *advisorHelp; /* 0x005C7B80 */
    ImageButtonRecord *resourceButtons; /* 0x006035E0 */
    ImageButtonRecord *festivalButtons; /* 0x005C7BC8 */
    ImageButtonRecord *holdFestivalButtons; /* 0x005C7C58 */
    ImageButtonRecord *acceptButton; /* 0x00579788 */
    ImageButtonRecord *difficultyButtons; /* 0x005C81B0 */
    ImageButtonRecord *backButton; /* 0x005797B0 */
    ImageButtonRecord *playerButtons; /* 0x005F7EE0 */
    ImageButtonRecord *highScores; /* 0x005E01D0 */
    const SquareButtonRecord *previewArrows; /* 0x005C8EB8 */
    const SquareButtonRecord *soundArrows; /* 0x005C8DF8 */
    const SquareButtonRecord *speedArrows; /* 0x005C8D98 */
    const SquareButtonRecord *empireArrows; /* 0x005C8C60 */
    const SquareButtonRecord *laborArrows; /* 0x005C8D08 */
    const SquareButtonRecord *advisorTwelveArrows; /* 0x005C8D38 */
    const SquareButtonRecord *exportArrows; /* 0x00603580 */
    const SquareButtonRecord *importArrows; /* 0x006035B0 */
    const SquareButtonRecord *donateArrows; /* 0x005C8D68 */
    GenericButton *nameButton,*nameListButtons; /* 0x005C5AF8,0x005C4358 */
} ForegroundDispatchLiveState;
void ForegroundDispatchLive(const ForegroundDispatchLiveState *c); /* 004D75D0 */
