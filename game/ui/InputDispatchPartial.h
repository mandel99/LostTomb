#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "ui/GenericButtonFocus.h"
#include "assets/SpriteLibraries.h"
#include "commerce/EmpireQueries.h"
#include "runtime/TimedWindowTransition.h"
#include "runtime/CameraScroll.h"
#include "runtime/SmackerWindowVideoStart.h"
#include "ui/PopupMessage.h"
#include "ui/CityIngameDispatch.h"
#include "scenario/PlayerRecord.h"
/* Complete input dispatcher owner of 004D8310. Adapters bind existing clean owners to the
   live globals; do not capture origin, cursor or scratch state permanently. */
typedef struct InputDispatchOps {
    void *user;
    int32_t (*focus)(void *,int32_t,int32_t,GenericButton *,int32_t,int32_t,int32_t); /* 426450 */
    int32_t (*layout)(void *,int32_t,int32_t,GenericButton *,int32_t,int32_t); /* 4D6740 */
    int32_t (*buttons)(void *,int32_t,int32_t,GenericButton *,int32_t); /* 4261D0 */
    int32_t (*imageButtons)(void *,int32_t,int32_t,ImageButtonRecord *,int32_t); /* 425990 */
    int32_t (*squareButtons)(void *,int32_t,int32_t,SquareButtonRecord *,int32_t); /* 425C40 */
    int32_t (*menuBar)(void *,const MenuBarFocusRecord *,int32_t); /* 425F20 */
    int32_t (*campaignCount)(void *); /* 41BB30 */
    void (*showMainMenu)(void *); /* 4CB6A0 */
    void (*clearVideoBuffer)(void *); /* 4CF1C0 */
    void (*prepareCampaignTransition)(void *); /* 4C5A40 */
    void (*messageInput)(void *); /* 4C7770 */
    void (*binkEnd)(void *); /* 413420 */
    void (*buildingInfo)(void *); /* 4F96E0 */
    void (*menuBarClose)(void *); /* 426090 */
    void (*specialInput)(void *); /* 4E1E10 */
    void (*eventEditorBack)(void *); /* 448CF0 */
    int32_t (*highScoresDrag)(void *); /* 4C57D0 */
    void (*finalWindowInput)(void *); /* 41D310 */
    void (*textInput)(void *,int32_t); /* 4CC500 */
    void (*saveAccept)(void *); /* 402720 */
    void (*settingsAccept)(void *); /* 4099B0 */
    void (*saveScroll)(void *); /* 4029D0 */
    void (*eventScroll)(void *); /* 4483F0 */
    void (*imageTip)(void *,int32_t,int32_t,ImageButtonRecord *,int32_t,int32_t); /* 425BC0 */
    void (*squareTip)(void *,int32_t,int32_t,SquareButtonRecord *,int32_t,int32_t); /* 425E80 */
    void (*squareDraw)(void *,int32_t,int32_t,SquareButtonRecord *,int32_t); /* 4256A0 */
    int32_t (*playerDrag)(void *); /* 5168E0 */
    int32_t (*playerCount)(void *); /* 5165B0 */
    void (*playerBack)(void *); /* 402BB0 */
    void (*playerMenu)(void *); /* 4CB970 */
    uint32_t (*clockMs)(void *); /* timeGetTime, IAT 0x0056F22C */
    void (*displayTimeout)(void *); /* 402DE0 */
    void (*briefingAccept)(void *); /* 418220 */
    void (*missionInput)(void *); /* 419090 */
    void (*campaignInput)(void *); /* 418FE0 */
    uint8_t (*campaignExtraAvailable)(void *); /* 41B8F0 */
    void (*cityCursor)(void *); /* 405F80 */
    void (*citySidebarHover)(void *); /* 406190 */
    int32_t (*citySidebarInput)(void *,int32_t); /* 4061E0 */
    void (*cityClearOverlay)(void *); /* 4E2AB0 */
    void (*legionOrder)(void *); /* 40C440 */
    void (*fortLegionOrder)(void *); /* 40C570 */
    void (*transportOrder)(void *); /* 40BA40 */
    void (*warshipOrder)(void *); /* 40B830 */
    void (*overlaySubmenu)(void *); /* 409E40 */
    void (*walkingNoop)(void *,int32_t); /* 51F780, native ignores stack argument */
    void (*missionAdvance)(void *); /* 418640 */
    int32_t (*defeatCount)(void *); /* 4EA880 */
    GenericButton *(*defeatButtons)(void *); /* 4EA8D0 */
    int32_t (*mapDrag)(void *); /* 41F4D0 */
    int32_t (*mapImageCount)(void *); /* 41E170 */
    ImageButtonRecord *(*mapRowButtons)(void *); /* 41E100 */
    uint8_t (*mapDifficultyVisible)(void *); /* 41E140 */
    ImageButtonRecord *(*mapDifficultyButtons)(void *); /* 41E130 */
    GenericButton *(*mapToggle)(void *); /* 41E120 */
    int32_t (*mapGenericCount)(void *); /* 41F210 */
    GenericButton *(*mapGenericButtons)(void *); /* 41E190 */
    void (*mapBack)(void *); /* 41F650 */
    void (*empireScroll)(void *,int32_t); /* 442730 */
    void (*empirePick)(void *,int32_t *,int32_t *); /* 407A10 */
    int32_t (*empireCityId)(void *,int32_t); /* 444920 */
    void (*empireBack)(void *); /* 409520 */
    int32_t (*topMenuFocus)(void *,const MenuBarFocusRecord *,int32_t); /* 426100 */
    int32_t (*topMenuSelect)(void *,const MenuBarFocusRecord *,int32_t); /* 426030 */
    void (*tutorialUpdate)(void *); /* 417B40 */
    uint8_t (*rotateInput)(void *); /* 425840 */
    void (*topMenuHover)(void *); /* 406250 */
    void (*topMenuHelp)(void *); /* 4072C0 */
    int32_t (*selectLegion)(void *); /* 40B630 */
    int32_t (*selectTransport)(void *); /* 40B790 */
    int32_t (*selectWarship)(void *); /* 40B6D0 */
    void (*constructionBegin)(void *); /* 405C20 */
    void (*constructionDrag)(void *); /* 405D90 */
    void (*constructionFinish)(void *); /* 405E90 */
    int32_t (*constructionCancel)(void *); /* 405BA0 */
    void (*buildingInfoOpen)(void *); /* 4F7E50 */
    void (*advisorScroll)(void *); /* 55BB90 */
    void (*empireHitRefresh)(void *); /* 442500 */
    void (*empireImageRefresh)(void *); /* 4426C0 */
    void (*objectEditPrepare)(void *,int32_t,int32_t); /* 407620 */
    int32_t (*objectEditPick)(void *); /* 407870 */
    void (*objectTradeUpdate)(void *,int32_t); /* 442A40 */
    void (*objectTradeRefreshObjects)(void *); /* 442EF0 */
    void (*objectTradeRefreshCityKinds)(void *); /* 442F80 */
    /* Native path is a 32-bit pointer. Integration maps the token to host memory. */
    EmpireRoutePoint *(*routeAllocate)(void *,uint32_t); /* 561A1D */
    void (*routeFree)(void *,EmpireRoutePoint *); /* 561A2B */
    int32_t (*routeHit)(void *,EmpireRoute *,int32_t,int32_t,uint8_t *); /* 4DDBD0 */
    void (*routeRemove)(void *,EmpireRoute *,int32_t); /* 4DD930 */
    int32_t (*routeLast)(void *,EmpireRoute *); /* 4DD8D0 */
    void (*routeEnable)(void *,EmpireRoute *,uint8_t); /* 4DD900 */
    void (*routeClear)(void *,EmpireRoute *); /* 4DD8E0 */
    int32_t (*routeStartCity)(void *,EmpireRoute *); /* 4DD910 */
    int32_t (*routeEndCity)(void *,EmpireRoute *); /* 4DD920 */
    void (*routeBindCities)(void *,EmpireRoute *); /* 407F90 */
} InputDispatchOps;
typedef struct InputDispatchPartialContext {
    const InputDispatchOps *ops;
    uint8_t *window,*redraw,*mouseHandled; /* 0x00E38DDA/CA/C9 */
    uint8_t *rightButtonReleased; /* 0x00E38DF8 */
    const uint8_t *rightButtonPressed,*leftButtonPressed,*leftButtonReleased; /* 0x00E38DF7,0x00E38E03,0x00E38E04 */
    int32_t *pendingMode,*inputScratch,*hoverHeader,*hoverMiddle,*hoverLast; /* 0x00E38E14,0x00E20990,0x007056A8/B0/B8 */
    int32_t *hitX,*hitY; /* 0x00E38E2C/28 */
    const int32_t *mouseX,*mouseY; /* 0x00E38E34/30 */
    const int32_t *originX,*originY,*width,*height; /* 0x00E38DA8/A4/B0/AC */
    int32_t *focusId; /* 0x007056C8 */
    const int32_t *campaignGateA,*campaignGateB; /* 0x006FDC98,0x007027B0 */
    int32_t *transitionReset; /* 0x007028F4 */
    const int8_t *campaignOption; /* 0x00E38EA8 signed */
    const uint8_t *campaignExtra; /* 0x00E38EA9 */
    const int32_t *campaignBlock; /* 0x00E38EBC */
    const int32_t *campaignX,*campaignY; /* 0x00F53DB8/B4 */
    const int32_t *editorMode; /* 0x00605A3C */
    int32_t *editorVariant; /* 0x00605A38 */
    const int32_t *sidebarMode,*sidebarX,*collapsedX; /* 0x00F53F78,0x00F53F64,0x00F53F60 */
    const int32_t *videoMessageActive,*binkActive; /* 0x00D3B180,0x006FDC54 */
    int32_t *enterPressed; /* 0x00E20998 */
    uint8_t *videoExit; /* 0x00D3B43D */
    int32_t *videoSystemState; /* 0x00F54118, aliases smacker->videoSystemState */
    const int32_t *currentPlayer,*playerLimit; /* 0x00EAAC28,0x00E39080 */
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *panelX,*panelY,*dynamicCount; /* 0x00F53F0C/08,0x00F535C8 */
    /* Per-state relocated table pointers. Tables used by implemented branches:
       00=57BD88,17=57BE78,43=5C65D0,0A=5C2E20,56=5C2EB0,
       0B=5C3070,0C=5C3038,16=5C3368,19=5C5E20,18=5D9E20,
       1B=5C5EB0,46=5C6CD8,4B=5C6F08,1C=5C63D8,25=5C5CD0,
       24=5C3488,4E=5C3648,2C/4D=5C5468,2E=5C5680,54=5F8910. */
    GenericButton *generic[256];
    GenericButton *sidebarButton; /* 0x005C6CB8 */
    ImageButtonRecord *campaignImages,*editorImages,*sidebarImages,*collapsedImages,*scoresImages; /* 0x0057BE30,0x005C7760,0x005C7370,0x005C75B0,0x005E01D0 */
    SquareButtonRecord *difficultyArrows,*soundArrows,*speedArrows; /* 0x005C8EE8,0x005C8DF8,0x005C8D98 */
    const MenuBarFocusRecord *menuNormal,*menuEditor; /* 0x005C91F0,0x005C9230 */
    int32_t *buttonParameter; /* 0x00D3B198 */
    const uint8_t *returnWindow; /* 0x00D3B1BC */
    const int32_t *listCount; /* 0x00605984 */
    const int32_t *campaignPanelX,*campaignPanelY; /* 0x006FDCA0/9C */
    const uint8_t *missionExtra; /* 0x007027A4 */
    const int32_t *displayStarted; /* 0x006057E8 */
    int32_t *selectedShip,*selectedTransport; /* 0x00D05708/0C */
    ImageButtonRecord *fileDialogImages,*mapFileDialogImages,*eventListImages,*festivalImages,*holdFestivalImages,*playerSelectionImages; /* 0x005C79F0,0x005C7A80,0x005D9A48,0x005C7BC8,0x005C7C58,0x005F7EE0 */
    ImageButtonRecord *campaignBack,*campaignControls,*campaignExtraButton; /* 0x00579788,0x005C81B0,0x005797B0 */
    SquareButtonRecord *donateArrows,*burialArrows; /* 0x005C8D68,0x005C5768 */
    /* Further generic table slots: 0D/10=5C3118,27=5D9A90,2A=5C4BB8,
       2B=5C51A8,52=5C5288,2D=5C55B8,4C=5C5710,2F=5F7F28,
       30=5E0408,3E=5C68A8. */
    const TimedWindowTransitionContext *timed;
    const TimedWindowTransitionStartContext *timedStart;
    const PopupMessageState *popup;
    const PopupMessageOperations *popupOps;
    SmackerWindowVideoState *smacker;
    const SmackerMovieOpenOperations *smackerOpen;
    const SmackerWindowVideoStopOperations *smackerStop;
    const char *logo,*intro,*credits; /* 0x005E1E18/08,0x005E1DF8 */
    const CityBuildMenuInputContext *buildMenu;
    const CameraScrollInput *cameraInput;
    const CameraScrollContext *camera;
    int32_t *focusSecondary,*focusThird; /* 0x007056C4/C0 */
    const int32_t *overlayY,*overlayRow,*overlayCount,*overlayOpen; /* 0x007056E8/D0/D8/DC */
    GenericButton *overlaySubButtons; /* 0x005C2D08 */
    const uint8_t *modalReturn,*dialogReturn; /* 0x00605980,0x00605958 */
    const int32_t *modalX,*modalY,*dialogX,*dialogY,*dialogCount; /* 0x00605974/70,0x00605954/4C/48 */
    int32_t *dialogReset; /* 0x00605A58 */
    const uint8_t *victoryState; /* 0x00E38DD9 */
    const int32_t *mapKind; /* 0x00704DB0 */
    const uint8_t *playerOptionEnabled; /* 0x006FDC88 */
    ImageButtonRecord *const *playerOptionButtons; /* relocated pointers from 0x005F78F0 */
    const int32_t *tradeResource; /* 0x0060598C */
    GenericButton *tradeButtons[4]; /* 6034E0/3520/3540/3560 */
    SquareButtonRecord *tradeSquares[2]; /* 6035B0/3580 */
    ImageButtonRecord *tradeImages,*tradeRouteImages; /* 0x006035E0,0x005C7D60 */
    ImageButtonRecord *empireImages[3]; /* 5C7CE8/7D10/7D38 */
    const int32_t *empireInsetX,*empireInsetY,*empireBottomInset; /* 0x005D2A18/1C/20 */
    const int32_t *empireWidth,*empireHeight; /* 0x00E38D9C/98 */
    int32_t *empireObject,*empireMarker,*empireCity; /* 0x00784F14,0x005D2E88,0x00784F18 */
    const EmpireObjectRecord *empireObjects; /* 0x0077F748 */
    const EmpireCityRecord *empireCities; /* 0x0077DE00 */
    int32_t *cityInputReset,*citySelectionReset; /* 0x00E94E14,0x00605994 */
    const int32_t *topMenuHoverIndex,*cityTileSelected; /* 0x0070569C,0x00BCA2C4 */
    const uint8_t *leftButtonDown; /* 0x00E38E00 */
    GenericButton *editorDialog; /* 0x005763D8 */
    SquareButtonRecord *editorDialogSquare; /* 0x005C8EB8 */
    ImageButtonRecord *cityTopImages,*cityBottomImages,*collapsedTopImages; /* 0x005C7300/7980/7348 */
    const int32_t *advisorKind,*panelHeightBlocks,*advisorRows; /* 0x00605A44,0x00F53F00,0x00F53E6C */
    ImageButtonRecord *advisorTabs,*advisorClose; /* 0x005F8320,0x005C7B80 */
    GenericButton *advisorButtons[15]; /* per advisor ID */
    GenericButton *advisorExtra; /* 0x005C59E8 */
    SquareButtonRecord *laborSquareButtons,*financeSquareButtons; /* 0x005C8D08,0x005C8D38 */
    const int32_t *routeScrollX,*routeScrollY; /* 0x00775910/0C */
    int32_t *routeSelected,*routeDrag,*routeDirty; /* 0x005D2A30,0x005E1DB0,0x005D2A2C */
    int32_t *empireEditMode,*empireEditObject,*empireEditImage; /* 0x00775928/1C/24 */
    const int32_t *empireEditAddKind,*empireEditFilter; /* 0x00775920/18 */
    int32_t *empireEditDelay; /* 0x00E38DDC */
    EmpireRoute *routes; /* 0x00776FB0 */
    const int32_t *routeImageCount; /* 126517C */
    const SpriteImageRecordContext *routeImages; /* 10D69F8 */
    GenericButton *routeControls[8]; /* 5C3268/3348/3418/33C0/3DC0/3EC0/4048/3E88 */
    GenericButton *routeTypeRow; /* 0x005C3E68 */
    SquareButtonRecord *routeSquare; /* 0x005C8C60 */
} InputDispatchPartialContext;
/* Compatibility name retained. All 256 selector values execute the native common entry. */
bool InputDispatchPartial(const InputDispatchPartialContext *c);
/* True for explicit native selectors; false for native default/no-op selectors.
   The dispatcher itself executes the common prologue for either value. */
bool InputDispatchPartialSupports(uint8_t window);
void InputDispatchLive(const InputDispatchPartialContext *c);
