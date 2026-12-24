/* Host owner of the advisor window (window 7). */
#include "assets/ImageGroups.h"
#include "core/NativeFunctionIds.h"
#include "platform/WindowsAdvisors.h"
#include "ui/PopupMessage.h"
#include "ui/WindowStateActions.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "religion/GodIds.h"
#include "ui/AdvisorIds.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "platform/WindowsCityUi.h"
#include "ui/PanelAndSlider.h"
#include "ui/DialogControlsLive.h"
#include "ui/CityPendingActions.h"
#include "ui/ImageButtonInput.h"
#include "ui/MessageActions.h"
#include "platform/WindowsCityMessages.h"
#include "platform/WindowsGameInput.h"
#include "scenario/ScenarioMetadata.h"
#include "ui/AdvisorOpen.h"
#include "ui/AdvisorWindows.h"
#include "ui/ImageButtonInput.h"
#include "ui/MilitaryAdvisor.h"
#include "ui/MilitaryOverseerActions.h"
#include "military/NativeOrders.h"
#include "military/ArmyUpdate.h"
#include "map/FerryRouting.h"
#include "ui/UnitPanelLive.h"
#include "building/KingdomAccess.h"
#include "ui/FinanceAdvisorLive.h"
#include "ui/HealthReligionAdvisorsLive.h"
#include "ui/CoverageAdvisorsLive.h"
#include "scenario/SceneCounts.h"
#include "building/TypeQueries.h"
#include "core/StaticObjects.h"
#include "events/EventQueries.h"
#include "military/TransportBoats.h"
#include "platform/WindowsSimulation.h"
#include "ui/RequestAdvisorLive.h"
#include "ui/PopulationAdvisorLive.h"
#include "platform/WindowsNativeCells.h"
#include "ui/AdvisorGraphsLive.h"
#include "ui/AdvisorPanelsLive.h"
#include "ui/RatingsAdvisorLive.h"
#include "population/FoodSupplyQuery.h"
#include "ui/BuildingInfoIndustryLive.h"
#include "map/HouseWater.h"
#include "events/RequestDueMonths.h"
#include "ui/PoliticalActions.h"
#include "runtime/TextLoading.h"
#include "scenario/ScenarioMetadata.h"
#include "ui/WindowExtensionsLive.h"
#include "ui/ResourceListLive.h"
#include "ui/ListScrollLive.h"
#include "ui/EconomyActions.h"
#include "ui/PanelExtensions.h"
#include "military/FormationRecord.h"
#include "city/AdvisorFinance.h"
#include "ui/AdvisorFestivalLive.h"
#include "ui/AdditionalDrawLeaves.h"
#include "religion/BuildingTypes.h"
#include "ui/CitySummaryLive.h"
#include "ui/MonumentProvisionLive.h"
#include "monuments/BuildRequirements.h"
#include "monuments/BurialGoods.h"
#include "monuments/BaseProgress.h"
#include "monuments/Stages.h"
#include "monuments/RoyalTombImages.h"
#include "scenario/SceneMonumentImages.h"
#include "ui/MonumentTokens.h"
#include "commerce/StorageWithdraw.h"
#include "ui/ObjectivePanelLive.h"
#include "ui/UnitCommandUi.h"
#include "events/RequestStatus.h"
#include "scenario/RequestDispatch.h"
#include "ui/WindowStateActions.h"
#include "scenario/PlayerRecord.h"
#include "ui/WindowIds.h"
#include "ui/ResourceSettingsLive.h"
#include "ui/EmpireMapLive.h"
#include "ui/EmpireWindowDraw.h"
#include "ui/EmpireWindowFrame.h"
#include "ui/EmpireCityTradeLive.h"
#include "ui/EmpireHitTesting.h"
#include "editor/EmpireObjectNudge.h"
#include "ui/EditorCityRouteActionsLive.h"
#include "ui/SmallButtonCallbacks.h"
#include "ui/SettingsActions.h"
#include "monuments/ProgressReports.h"
#include "commerce/EmpireQueries.h"
#include "assets/SpriteLibraries.h"
#include "runtime/CameraScroll.h"
#include "rendering/ImageDraw.h"
#include "editor/PopupActions.h"
#include "editor/NumericDialog.h"
#include "editor/PermissionButtons.h"
#include "simulation/FinanceCalendar.h"
#include "ui/BuildMenu.h"
#include "commerce/TradeModeLive.h"
#include "commerce/ResourceSupply.h"
#include "scenario/SavedGameInitialize.h"
#include "ui/GenericButtonInput.h"
#include "ui/GenericButtonFocus.h"
#include "ui/VictoryDialog.h"
#include "ui/TableActions.h"
#include "core/StaticObjects.h"
#include "building/RecordLeafQueries.h"
#include "platform/WindowsStartupDispatch.h"
#include "platform/WindowsTimedWindow.h"
#include "scenario/CityScore.h"
#include "scenario/MissionResultRecord.h"
#include "ui/HighScoreStoreLive.h"
#include "ui/HighScoreUpdateLive.h"
#include "ui/MissionIntermezzo.h"
#include "ui/PlayerSelection.h"
#include "ui/TokenExpansion.h"
#include "ui/MessageDialogDrawLive.h"
#include "ui/MessageDialogLive.h"
#include "ui/FocusButtonsLive.h"
#include "events/GiftButtons.h"
#include "ui/RichText.h"
#include "platform/WindowsEventText.h"
#include "platform/WindowsEditor.h"
#include "ui/InputDispatchPartial.h"
#include "ui/EmpireObjectPlace.h"
#include "ui/FileMenuDrawLive.h"
#include "ui/EmpireEditorInfoLive.h"
#include "editor/RouteGeometry.h"
#include "editor/RouteRemovePointLive.h"
#include "editor/CityRouteButtons.h"
#include "editor/CityDetailButtons.h"
#include "commerce/EmpireCityInit.h"
#include "building/BuildingTypeIds.h"
#include "commerce/EmpireImages.h"
#include "ui/FestivalWindow.h"
#include "ui/MessageWindowLive.h"
#include "assets/SpriteLibraries.h"

enum { AdvisorTabs = 14 };

/* Pinned 0x005F8320: fourteen 36-byte tab records (action 0x0040B4E0, the
   parameter at +0x1C is the advisor; the last tab, parameter 0, returns to
   the city). The trigger after the records is 0. */
static const uint32_t nativeTabs[AdvisorTabs*9]={
    589836,2097185,28049412,0,4240608,5371776,1,1,0,
    589876,2097191,28049412,4,4240608,5371776,1,2,0,
    589920,2097186,28049412,8,4240608,5371776,1,4,0,
    589959,2097190,28049412,12,4240608,5371776,1,5,0,
    590002,2097198,28049412,16,4240608,5371776,1,6,0,
    590053,2097200,28049412,20,4240608,5371776,1,7,0,
    590106,2097187,28049412,24,4240608,5371776,1,8,0,
    590145,2097190,28049412,28,4240608,5371776,1,9,0,
    590187,2097191,28049412,32,4240608,5371776,1,10,0,
    590230,2097187,28049412,36,4240608,5371776,1,11,0,
    590269,2097192,28049412,40,4240608,5371776,1,12,0,
    590314,2097198,28049412,44,4240608,5371776,1,13,0,
    590366,2097192,28049412,48,4240608,5371776,1,14,0,
    590412,2097194,28049412,52,4240608,5371776,1,0,0};
/* Pinned 0x005C7B80: the help button (action 0x00407290); trailing trigger 4. */
static const uint32_t nativeHelp[9]={0xfff9000bu,1769499,26411012,0,4223632,5371776,1,0,0};
enum { TabAction = 0x0040b4e0, HelpAction = 0x00407290 };
/* Pinned 0x005C7BC8: festival dialog 0x2B help 0x0040AAC0, back 0x0040AAE0, hold
   0x0040AB00, cancel 0x0040AAE0; trailing trigger 4 (0x005C7C58). */
static const uint32_t nativeTradeOpenedButtons[18]={
    0x00f8005cu,0x001c001cu,0x01770004u,12,ActionShowAdvisor,ActionNone,1,6,0, /* commerce overseer */
    0x00fc020au,0x00180018u,0x01930004u,4,ActionOpenWorldMap,ActionNone,1,0,0}; /* back to the map */
static const uint32_t nativeWorldMapButtons[27]={
    0,0x001b001bu,0x01930004u,0,ActionShowEditorHelp,ActionNone,1,0,0, /* 0x005C7CE8 help */
    0,0x00180018u,0x01930004u,4,ActionCommitMapView,ActionNone,1,0,0, /* 0x005C7D10 exit */
    0x0000fffcu,0x001c001cu,0x01770004u,12,ActionShowAdvisor,ActionNone,1,6,0}; /* 0x005C7D38 commerce */
static const uint32_t nativeFestivalButtons[36]={
    0x013c003au,0x001b001bu,0x01930004u,0,ActionShowDonationHelp,ActionNone,1,0,0,
    0x013f022eu,0x00180018u,0x01930004u,4,ActionReturnToAdvisors,ActionNone,1,0,0,
    0x013d0190u,0x00220022u,0x016d0004u,0,ActionConfirmFestival,ActionNone,1,1,0,
    0x013d0166u,0x00220022u,0x016d0004u,4,ActionReturnToAdvisors,ActionNone,1,0,0};
/* Pinned 0x005C7C58: the hold-festival window 0x52's copy of the same four
   buttons, drawn and handled at 30,30. */
static const uint32_t nativeHoldFestivalButtons[36]={
    0x013c003au,0x001b001bu,0x01930004u,0,ActionShowDonationHelp,ActionNone,1,0,0,
    0x013f022eu,0x00180018u,0x01930004u,4,ActionReturnToAdvisors,ActionNone,1,0,1,
    0x013d0190u,0x00220022u,0x016d0004u,0,ActionConfirmFestival,ActionNone,1,1,1,
    0x013d0166u,0x00220022u,0x016d0004u,4,ActionReturnToAdvisors,ActionNone,1,0,1};
enum { FestivalHelp = 0x0040aac0, FestivalBack = 0x0040aae0, FestivalHold = 0x0040ab00 };
/* Pinned 0x005C8168: popup accept 0x00426590 at 256,100 and cancel 0x004265B0 at
   192,100; the next record's trigger 4 is the trailing trigger. */
static const uint32_t nativePopupButtons[18]={
    0x00640100u,0x00220022u,0x016d0004u,0,ActionPopUpConfirm,ActionNone,1,1,0,
    0x006400c0u,0x00220022u,0x016d0004u,4,ActionPopUpCancel,ActionNone,1,0,0};
enum { PopupAccept = 0x00426590, PopupCancel = 0x004265b0, PopupTrailingTrigger = 4 };
/* Set while a popup opened by an advisor page owns window 0x3F. */
static uint8_t advisorPopupActive;
/* The popup state 0x00705704..0x00705718 the advisors draw; other owners
   (the building info buttons) open it through 0x004264D0 directly. */
static const PopupWindowState *sharedPopup;
/* Window 0x4F advisor buttons (pinned 5F78F0): 0 -> 5C7E48 (message help 0x004E2360),
   1..12 -> 5C7EC0 + 0x28*(i-1) (0x0040A0E0, parameter i); trailing trigger 27. */
static const uint8_t adviceImageOffsets[13]={0,0,3,3,6,9,0xc,0xf,0x12,0x15,0x18,0x1b,0x1e};
enum { AdviceOpen = 0x0040a0e0, AdviceHelp = 0x004e2360 };
/* Pinned 0x006035E0: resource settings help 0x00559DE0, back 0x00559E00; the adjacent
   storage at 0x603628 gives trailing trigger 0x3634. */
static const uint32_t nativeTradeImages[18]={
    0x014c001au,0x001b001bu,0x01930004u,0,ActionResourceSettingsHelp,ActionNone,1,0,0,
    0x014f024eu,0x00180018u,0x01930004u,4,ActionRequestDialogBack,ActionNone,1,0,0};
enum { SettingsHelp = 0x00559de0, SettingsBack = 0x00559e00, SettingsArrow = 0x00559cd0 };
enum { WorldMapHelp = 0x00409510, WorldMapExit = 0x00409520, TradeOpenedMap = 0x00409530 };

/* Number suffixes: 0x0057C048 " ", 0x005F89D4 "%)", 0x005F89D0 " )", 0x005E03EC " Db". */
static const char suffixSpace[]=" ",suffixPercent[]="%)",suffixParen[]=" )",suffixDebens[]=" Db";
/* 0x005E03FC "%", 0x005F89D8 "db" (finance advisor). */
static const char percentText[]="%",debenShortText[]="db",moneySuffixText[]="Db";
/* 0x005F76C0 "$": the ratings value suffix. */
static const char suffixDollar[]="$";

/* Pinned rectangles (left, top, right, bottom) of the military footer buttons
   0x005C4EC8 (return) and 0x005C4EE4 (recall). */
static const int16_t militaryReturnRect[4]={532,347,612,395};
static const int16_t militaryRecallRect[4]={545,35,620,70};
enum { FormationRecords = 50 };
/* LOSTTOMB_DIAGNOSTIC_ADVISORS=1: every tab drawn and enabled (diagnostics only). */
/* Pinned 0x005C5B90 (up) and 0x005C5B78 (down): square buttons, action 0x0040C760. */
static const uint8_t nativeResourceUp[24]={24,0,0,0,16,0,24,0,96,199,64,0,0,0,0,4,0,0,0,0,1,0,0,0};
static const uint8_t nativeResourceDown[24]={0,0,0,0,18,0,24,0,96,199,64,0,0,0,0,4,1,0,0,0,1,0,0,0};
/* Pinned 0x005C59E8: five 28-byte god name button rects (religion page). */
static const uint8_t nativeGodButtons[140]={40,0,67,0,56,2,106,0,160,209,64,0,128,247,81,0,0,0,0,1,0,0,0,0,0,0,0,0,40,0,107,0,56,2,146,0,160,209,64,0,128,247,81,0,0,0,0,1,1,0,0,0,0,0,0,0,40,0,147,0,56,2,186,0,160,209,64,0,128,247,81,0,0,0,0,1,2,0,0,0,0,0,0,0,40,0,187,0,56,2,226,0,160,209,64,0,128,247,81,0,0,0,0,1,3,0,0,0,0,0,0,0,40,0,227,0,56,2,10,1,160,209,64,0,128,247,81,0,0,0,0,1,4,0,0,0,0,0,0,0};
/* Pinned 0x005C5878: thirteen 28-byte city summary row rects. */
static const uint8_t nativeSummaryRows[364]={60,0,66,0,76,2,86,0,48,209,64,0,128,247,81,0,0,0,0,1,0,0,0,0,0,0,0,0,60,0,86,0,76,2,106,0,48,209,64,0,128,247,81,0,0,0,0,1,1,0,0,0,0,0,0,0,60,0,106,0,76,2,126,0,48,209,64,0,128,247,81,0,0,0,0,1,2,0,0,0,0,0,0,0,60,0,126,0,76,2,146,0,48,209,64,0,128,247,81,0,0,0,0,1,3,0,0,0,0,0,0,0,60,0,146,0,76,2,166,0,48,209,64,0,128,247,81,0,0,0,0,1,4,0,0,0,0,0,0,0,60,0,166,0,76,2,186,0,48,209,64,0,128,247,81,0,0,0,0,1,5,0,0,0,0,0,0,0,60,0,186,0,76,2,206,0,48,209,64,0,128,247,81,0,0,0,0,1,6,0,0,0,0,0,0,0,60,0,206,0,76,2,226,0,48,209,64,0,128,247,81,0,0,0,0,1,7,0,0,0,0,0,0,0,60,0,226,0,76,2,246,0,48,209,64,0,128,247,81,0,0,0,0,1,8,0,0,0,0,0,0,0,60,0,246,0,76,2,10,1,48,209,64,0,128,247,81,0,0,0,0,1,9,0,0,0,0,0,0,0,60,0,10,1,76,2,30,1,48,209,64,0,128,247,81,0,0,0,0,1,10,0,0,0,0,0,0,0,60,0,30,1,76,2,50,1,48,209,64,0,128,247,81,0,0,0,0,1,11,0,0,0,0,0,0,0,60,0,50,1,76,2,70,1,48,209,64,0,128,247,81,0,0,0,0,1,11,0,0,0,0,0,0,0};
/* Pinned 0x005C5798: eight 28-byte monument provision row rects. */
static const uint8_t nativeProvisionButtons[224]={38,0,58,0,86,2,100,0,112,205,64,0,128,247,81,0,0,0,0,1,0,0,0,0,0,0,0,0,38,0,100,0,86,2,142,0,112,205,64,0,128,247,81,0,0,0,0,1,1,0,0,0,0,0,0,0,38,0,142,0,86,2,184,0,112,205,64,0,128,247,81,0,0,0,0,1,2,0,0,0,0,0,0,0,38,0,184,0,86,2,226,0,112,205,64,0,128,247,81,0,0,0,0,1,3,0,0,0,0,0,0,0,38,0,226,0,86,2,12,1,112,205,64,0,128,247,81,0,0,0,0,1,4,0,0,0,0,0,0,0,38,0,22,1,86,2,64,1,32,207,64,0,128,247,81,0,0,0,0,1,0,0,0,0,0,0,0,0,38,0,64,1,86,2,106,1,32,207,64,0,128,247,81,0,0,0,0,1,1,0,0,0,0,0,0,0,38,0,106,1,86,2,148,1,32,207,64,0,128,247,81,0,0,0,0,1,2,0,0,0,0,0,0,0};
static const uint8_t diagnosticAvailable[15]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};

struct WindowsAdvisors {
    WindowsStartupHost *host;
    MissionScene *scene;
    WindowsSimulation *simulation;
    uint8_t *currentWindow;
    /* Runtime cells: 605A44 current advisor, F53F48 open step, F53F0C/08/04/00
       panel, D3B56C/74/68/70 view, 605988 labor category, 605984 priority limit,
       7056C8 focus. */
    uint32_t currentAdvisor;
    int32_t openTicks,panelX,panelY,panelWidth,panelHeight;
    int32_t viewX,viewWidth,viewY,viewHeight;
    int32_t laborCategory,priorityLimit,focus;
    ImageButtonRecord tabs[AdvisorTabs],help[1];
    AdvisorInitializeContext initialize;
    int32_t initializeBound;
    AdvisorOpenContext open;
    WindowGlobals globals;
    WindowDrawOperations draw;
    AdvisorFrameContext frame;
    LaborAdvisorContext labor;
    /* Runtime cells: F53DD4 formation count, F53DD0 ship count, 5F8518 recall shown. */
    int32_t formationCount,shipCount;
    uint8_t recallShown;
    int32_t selectedRequest; /* 0x006057E4 until the city messages are bound */
    struct {
        NativeLegionOrderContext orders;
        RequestTravelContext travel;
        LegionRequestContext legions;
        MilitaryRequestDispatchContext military;
        StorageWithdrawContext storage;
        RequestDispatchContext dispatch;
    } requestOwners; /* 0x0044C1A0 over the live city */
    RequestListOperations requests;
    MilitaryAdvisorContext military;
    FinanceAdvisorLive finance;
    HealthReligionAdvisorLive health;
    CoverageAdvisorLive coverage;
    RequestAdvisorLive request;
    /* Page 4 foreground 0x00524840: the savings, salary and gift controls. */
    PoliticalPanelLive political;
    PoliticalPlayerView politicalView; /* the current player's fields */
    int32_t politicalPlayer; /* always 0: politicalView is the current player */
    /* Page 7 graph work cells: F53DCC/F53DC8/D3B550 and EA1800..0C. */
    int32_t graphScale,graphShift,graphClipBottom;
    PopulationGraphDatesContext graphDates;
    PopulationGraphContext graphCalendar;
    AdvisorGraphsLive graphs;
    BitmapTextCenteredNativeContext graphNumber;
    const PopulationHistory *populationHistories[2];
    HistoryGraphLive populationHistory;
    FoodSupplyQueryContext populationFood;
    PopulationAdvisorLive population;
    int32_t populationBound;
    RatingsAdvisorLive ratings;
    TabStripContext ratingTabs;
    SpriteColumnContext ratingColumns;
    int32_t ratingsBound;
    /* Page 6: 603322/603326 luxury markers, 5C5B90/5C5B78 scroll buttons. */
    PanelExtensions resourcePanel;
    WindowExtensionsLive resourcePage;
    ResourceListLive resourceList;
    PlayerListScroll resourceScroll;
    LuxuryGoodsContext luxury;
    SquareButtonRecord resourceUp,resourceDown;
    uint16_t luxuryMarkerTop,luxuryMarkerBottom;
    int32_t resourcesBound;
    /* Page 11: EADD44 religion detail mode, the footer 0x00528F10 and border 0x005292B0. */
    int32_t religionMode;
    AdvisorFestivalLive festival;
    AdditionalBorderBindings festivalBorder;
    int32_t religionBound;
    /* Page 13 (0x0052C570). */
    CitySummaryLive summary;
    MessageTokenContext summaryMessages;
    int32_t summaryBound;
    /* Page 14: background 0x0052B520 and the provision rows 0x0052B6D0. */
    AdvisorPanelLive monumentsPanel;
    MonumentProvisionLive provisions;
    int32_t monumentsBound;
    /* 785424: 0x80 bytes up to the next global 7854A4, "%s %s" of the name and title. */
    char playerTitleName[0x80];
    int32_t coverageBound;
    /* Window 5 message dialog: background 0x004C5E60, close 0x004C7F30.
       Native cells: D3B160/D3B15C x/y, D3B144 padding, D3B154/D3B150 body,
       D3B158 subtitle width, D3B138/13C/148/14C/134 body metrics,
       D3B164/D3B168 active fonts, D3B140 background suppression,
       0x00978D7C special image mode, D3B55C/558/554/550 clip and the
       0x005C7E10/0x005C7E38 scroll-button enables. */
    MessageDialogDrawLiveState dialog;
    MessageDialogDrawOperations dialogOps;
    MessageDialogLiveCloseContext dialogClose;
    /* The window video 0x00539170 stops when a video message closes. */
    SmackerWindowVideoState *dialogVideo;
    const SmackerWindowVideoStopOperations *dialogVideoStop;
    /* 0x00538DC0 plays a message's movie inside the dialog. */
    int32_t (*dialogVideoStart)(void *,const char *,int32_t,int32_t,int32_t,int32_t);
    void *dialogVideoUser;
    /* 0x004C5CC0 draws 0x004C6C70 instead of 0x004C5E60 while the message's
       picture flag D3B180 is set. */
    MessageWindowLive messageWindow;
    /* 0x00409FA0 selects text 5:124 into the secondary cell 0x00E20764. */
    TextSelection routeSecondaryText;
    int32_t dialogX,dialogY,dialogPadding,dialogBodyX,dialogBodyY;
    int32_t dialogSubtitleWidth,dialogLineCount,dialogVisibleLines;
    int32_t dialogBodyHeight,dialogBodyWidth,dialogScroll;
    int32_t dialogFontA,dialogFontB,dialogSuppress,dialogSpecialMode;
    int32_t dialogClipLeft,dialogClipRight,dialogClipTop,dialogClipBottom;
    /* The scroll thumb 0x004C72B0 reads three more cells. Their writer is the
       dialog controls 0x004C7340, which the host does not run yet, so they keep
       the value native leaves on a freshly opened dialog: position at the top
       and no dragged override. */
    int32_t dialogScrollPosition; /* D3B130 */
    int32_t dialogThumbOverride;  /* D3B12C */
    int32_t dialogThumbOffset;    /* D3B128 */
    SliderDrawBindings dialogThumb;
    /* The controls 0x004C7340 (draw) and 0x004C7770 (input): the back, dismiss
       and scroll buttons, the category row and the scrollbar drag. Tables
       transcribed from the pinned image at 0x005C7DA8..0x005C8050. */
    DialogControlsLive dialogControls;
    ImageButtonRecord dialogBack[1],dialogDismiss[1],dialogUp[1];
    ImageButtonRecord dialogDown[1],dialogExtra[1],dialogCategory[8][1];
    uint8_t dialogTablesReady; /* the 0x005C7DA8.. records are static data */
    /* 0x005E02C0 refuse, 0x005E02DC later and 0x005E02F8 accept. */
    GenericButton dialogRequest[3];
    int32_t dialogHistoryCount;      /* D3AAE0 */
    int32_t dialogHistoryPage[199];  /* D3AE04 */
    int32_t dialogHistoryScroll[199];/* D3AAE4 */
    ButtonHitState dialogHit;
    ImageButtonInputState dialogInput;
    uint32_t dialogControlsReported;
    int32_t dialogMonth,dialogYearValue;
    uint8_t dialogScrollUp,dialogScrollDown;
    uint32_t dialogReported;
    int32_t dialogBound;
    ImageButtonInputState input;
    uint32_t reported;
    uint32_t shown; /* window 7 was drawn last frame */
    /* Labor page inputs: rows 5C4AB8, priority popup 5C4BB8, wage arrows 5C8D08,
       priority order scratch 605768. */
    GenericButton laborRows[9],priorityButtons[10];
    SquareButtonRecord wageArrows[2];
    GenericButton pageButtons[15][20]; /* window 7 rows per advisor (0x004D8310 counts) */
    GenericButton religionGods[5]; /* 0x005C59E8 */
    GenericButton resourceRows[18]; /* 0x006032E8 */
    GenericButton salaryButtons[12],donateButtons[7],giftButtons[5]; /* 5C5468, 5C55B8, 5C5680 */
    GenericButton festivalRows[8];     /* 5C51A8 */
    ImageButtonRecord festivalButtons[4]; /* 5C7BC8 */
    GenericButton holdFestivalRows[8];   /* 5C5288, the rows of 5C51A8 */
    ImageButtonRecord holdFestivalButtons[4]; /* 5C7C58 */
    /* Window 0x3F opened by 0x004264D0 from an advisor page: state 705704..705718,
       flag D3B439, image buttons 5C8168 (accept 0x00426590, cancel 0x004265B0). */
    PopupWindowState popup;
    ImageButtonRecord popupButtons[2];
    PopupMessageOperations popupDraw;
    uint8_t popupMouseHandled; /* E38DC9 */
    ImageButtonRecord adviceButtons[13]; /* table 5F78F0 -> 5C7E48, 5C7EC0..5C8078 */
    /* Window 0x28: resource 60598C, focus cells 7056C4/7056C0, rows 6034E0/603520/
       603540/603560, image buttons 6035E0, arrows 6035B0 (import) / 603580 (export). */
    int32_t settingsResource,tradeFocus,stockpileFocus;
    GenericButton tradeRows[4];
    ImageButtonRecord tradeImages[2];
    SquareButtonRecord tradeArrows[2][2];
    ResourceSettingsLive resourceSettings;
    const EmpireSupplyContext *tradeSupply;
    int32_t settingsBound;
    SquareButtonRecord donateArrows[2]; /* 0x005C8D68 */
    /* Burial provisions dialog (window 0x4C). */
    GenericButton burialButtons[3]; /* 0x005C5710 */
    SquareButtonRecord burialArrows[2]; /* 0x005C5768 */
    /* Window 0x43, the first victory dialog. */
    GenericButton victoryButtons[3]; /* 0x005C65D0 */
    /* 0x005C6628 new game, 0x005C6648 new game and replay, 0x005C6680
       lower the goal, new game and replay. */
    GenericButton defeatButtons[3][3];
    int32_t victoryPanelX,victoryPanelY; /* 0x00F53DB8, 0x00F53DB4 */
    uint8_t victoryLabelFocused;           /* 0x00E2079A */
    uint32_t defeatSelectedValue;          /* 0x00E39080 */
    uint8_t *victoryCheated;                /* 0x00E38DD7 */
    int32_t endTransitionFlag;             /* 0x007028F4 */
    int32_t highScoreResult;               /* 0x00D38700 */
    char previousFamily[32];                /* 0x00D386E0 */
    char profilePath[260];                  /* 0x00EADDA0 */
    int32_t *burialRequired,*burialDelivered; /* 0x00784DE8, 0x00784E78 */
    /* World map (window 0x14). Cells the original keeps outside the saved game. */
    ImageButtonRecord tradeOpenedButtons[2]; /* 0x005C7D60 */
    ImageButtonRecord worldButtons[3]; /* 0x005C7CE8 help, 0x005C7D10 exit, 0x005C7D38 commerce */
    GenericButton worldOpenRoute; /* 0x005C3DA0 */
    const uint8_t *animationDue; /* 0x00605B38 */
    ImageDrawState *imageState; /* crop: 0x00D3B56C/68 scroll, 0x00D3B574/70 view */
    SpriteClipState *imageClip; /* 0x00D3B55C/54/58/50 */
    int32_t worldAnimation,worldRouteAnimation; /* 0x00F53FD8, 0x00F53FE0 */
    int32_t worldSelectedRoute; /* 0x005D2E88 */
    int32_t worldEditorRoute; /* 0x005D2A30, editor only */
    int32_t worldEditorZero; /* 0x00784CB4/0x0077591C/0x00775928/0x00E38E68, editor only */
    MessageBoxModalState *messageBox;                  /* 0x00538CD0 */
    const MessageBoxModalOperations *messageBoxOperations;
    uint32_t worldEditorKind,worldEditorActive; /* 0x00775928, 0x00775920 */
    EmpireEventMarker worldMarkers[100]; /* 0x00F535D0 */
    int32_t worldMarkerCount; /* 0x00F53FDC */
    int32_t worldDistanceX,worldDistanceY; /* stand in for 0x00D3B4FC/F8 without a simulation */
    int32_t worldRouteFocus; /* 0x007056C4 */
    int32_t worldSelectedCity; /* 0x00784F18 when the saved game has no cell */
    int32_t *worldSelectedObject,*worldSelectedCityCell; /* 0x00784F14, 0x00784F18 */
    WindowDrawOperations worldDraw;
    EmpireScrollBorrowedBounds worldScroll;
    RequestTravelContext worldTravel;
    RequestStatusContext worldRequestStatus;
    EmpireMapLive worldMap;
    EmpireWindowState worldState;
    EmpireWindowOperations worldOps;
    EmpireCityTradeOperations worldTradeOps;
    EmpireCityTradeLive worldTrade;
    EmpireTradeTooltipView worldTip; /* 0x004C9340 over the trade rows */
    EmpireHitTestView worldHit;
    /* The empire editor (window 0x15) over the same owners. */
    WindowExtensionsLive empirePage; /* 0x0052D4E0 */
    GenericButton empireTools[8],empirePrices,empireRouteRows[4],empireKindRows[3],
        empireCityRows[6],empireSellRows[14],empireTradeRows[16],empireInvasionRows[2],
        empireLabelRow;
    SquareButtonRecord empireSquares[5]; /* 0x005C8C60 */
    int32_t empireTablesBound;
    uint32_t empireUnhostedLogged;
    InputDispatchOps empireOps;
    InputDispatchPartialContext empireInput;
    struct { /* the dispatcher's prologue cells this window does not read */
        int32_t pendingMode,inputScratch,hover[3],hitX,hitY;
        uint8_t mouseHandled;
    } empireScratch;
    EditorCityRouteLiveContext empireRouteEntry; /* the Kingdom button */
    int32_t graphPreviousFocus; /* 0x005F825C */
    uint32_t unhostedLogged; /* one-time log bits per unhosted action */
    GenericButtonInputState genericInput;
    LaborActionOperations laborActions;
    int32_t laborOrder[9];
    uint8_t laborFault;
    uint32_t diagnosticOverride; /* LOSTTOMB_DIAGNOSTIC_ADVISORS=1 unlocks every tab */
    void (*empireLoadSlot)(void *owner,int32_t slot); /* 0x00444270 */
    void *empireLoadOwner;
};

static int32_t LaborWageBonus(void *data)
{
    const WindowsAdvisors *a=data;
    return WindowsSimulationWageBonus(a->simulation);
}
static void DrawLabor(void *data)
{
    WindowsAdvisors *a=data;
    LaborAdvisorDraw(&a->labor);
}

/* Military advisor (page 2, 0x00521B50) owners. */
static ScenarioEventManager *EventManager(const WindowsAdvisors *a)
{
    return MissionSceneStorage(a->scene)->destinations[ChunkEvents];
}
static const ScenarioEvent *RequestNext(void *data,const ScenarioEvent *previous) /* 0x0044BAF0 */
{
    ScenarioEventManager *const manager=EventManager(data);
    return ScenarioRequestNextActive(manager->events,manager->count,previous);
}
static uint8_t RequestEnabled(void *data,const ScenarioEvent *request) /* 0x0044D4C0 */
{
    (void)data;
    return EventRecordIsPendingRequest(request);
}
static const FormationRecord *AdvisorFormation(const WindowsAdvisors *a,int32_t id)
{
    return a->military.formations+id;
}
static int32_t MilitaryActiveCount(void *data) /* 0x004B78F0: records 1..49 */
{
    const WindowsAdvisors *a=data;
    return NativeLegionActiveCount(AdvisorFormation(a,1),
        FormationRecords-1);
}
static int32_t MilitaryNthActive(void *data,int32_t ordinal) /* 0x004B78B0 */
{
    const WindowsAdvisors *a=data;
    return NativeLegionNthActive(a->military.formations,FormationRecords,
        ordinal);
}
static int32_t MilitaryOnShip(void *data,int32_t formation) /* 0x0040B5E0 */
{
    const WindowsAdvisors *a=data;
    int16_t walkers[16];
    memcpy(walkers,AdvisorFormation(a,formation)->memberIds,sizeof walkers);
    return FormationLegionIsOnShip(walkers,
        MissionSceneStorage(a->scene)->view.walkers);
}
static int32_t MilitaryInvasionRunning(void *data) /* 0x00446610 */
{
    WindowsAdvisors *a=data;
    const int32_t running=WindowsSimulationInvasionRunning(a->simulation);
    if(running<0&&(a->reported&2u)==0) {
        a->reported|=2u;
        WindowsDiagnosticLog("LostTomb: military advisor invasion query unbound, using 0\n");
    }
    return running>0;
}
static void MilitaryAmount(void *data,int32_t group,int32_t entry,int32_t value,int32_t x,
    int32_t y,int32_t font,uint16_t color) /* 0x004CCC30 */
{
    const WindowsAdvisors *a=data;
    WindowsCityUiDrawAmount(a->host,group,entry,value,x,y,font,color);
}
static void MilitaryMultiline(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy) /* 0x004D6160 */
{
    const WindowsAdvisors *a=data;
    WindowsCityUiDrawMultiline(a->host,group,entry,x,y,width,font,color,ox,oy);
}
/* Finance advisor (page 12, 0x0052A250). */
static int32_t FinanceGroupIndex(void *data,int32_t building) /* 0x004C5120 */
{
    const WindowsAdvisors *a=data;
    return BuildingGroupIndex(MissionSceneStorage(a->scene)->view.buildings,
        building);
}
static void FinanceSeparator(void *data,int32_t x,int32_t y,int32_t width) /* 0x00536BA0 */
{
    const WindowsAdvisors *a=data;
    WindowsCityUiDrawStrip(a->host,x,y,width);
}
static void DrawFinance(void *data)
{
    WindowsAdvisors *a=data;
    if(a->finance.taxRate==NULL) {
        if((a->reported&8u)==0) {
            a->reported|=8u;
            WindowsDiagnosticLog("LostTomb: finance advisor skipped (784DDC unbound)\n");
        }
        return;
    }
    FinanceAdvisorDrawLive(&a->finance);
}
/* Health advisor (page 8, 0x00527BF0). */
static void AdvisorNumberCentered(void *data,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t width,int32_t font,uint16_t color) /* 0x004CCE90 */
{
    const WindowsAdvisors *a=data;
    WindowsCityUiDrawNumberCentered(a->host,value,prefix,suffix,x,y,width,font,color);
}
static void DrawHealth(void *data)
{
    WindowsAdvisors *a=data;
    if(a->health.serviceCounts==NULL||a->health.coverage==NULL) return;
    AdvisorHealthDrawLive(&a->health);
}
/* Education (page 9, 0x00528360) and entertainment (page 10, 0x00528950). The
   context's user is the city UI (text owners), so the entertainment page's first two
   calls, 0x004E9890(0) and 0x004550E0, run here in the same order just before it. */
static void CoverageDone(void *data,int32_t advance) {(void)data;(void)advance;}
static void CoverageCultureDone(void *data) {(void)data;}
static void DrawEducation(void *data)
{
    WindowsAdvisors *a=data;
    if(a->coverageBound&&a->coverage.serviceCounts!=NULL)
        AdvisorEducationCoverageLive(&a->coverage);
}
static void DrawEntertainment(void *data)
{
    WindowsAdvisors *a=data;
    if(!a->coverageBound||a->coverage.serviceCounts==NULL) return;
    WindowsSimulationUpdateGodMood(a->simulation,0);
    WindowsSimulationCalculateCulture(a->simulation);
    AdvisorEntertainmentCoverageLive(&a->coverage);
}
/* Population advisor (page 7, 0x00525CB0). */
static void PopulationGraphHistory(void *data,int32_t large,int32_t x,int32_t y)
{
    WindowsAdvisors *const a=data;
    AdvisorPopulationHistoryLive(&a->populationHistory,large,x,y);
}
static void PopulationGraphAge(void *data,int32_t large,int32_t x,int32_t y)
{
    WindowsAdvisors *const a=data;
    AdvisorDrawPopulationAgeGraph(&a->graphs,large,x,y);
}
static void PopulationGraphCensus(void *data,int32_t large,int32_t x,int32_t y)
{
    WindowsAdvisors *const a=data;
    AdvisorDrawPopulationAgeGroupGraph(&a->graphs,large,x,y);
}
static void PopulationYear(void *data,int32_t mode,int32_t year,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{
    WindowsAdvisors *const a=data;
    WindowsCityUiDrawYear(a->host,mode,year,x,y,font,color);
}
static _Noreturn void PopulationDivideFault(void *data)
{
    volatile int32_t zero=0,one=1;
    (void)data;
    one=one/zero;
    abort();
}
static int32_t PopulationFoodSupply(void *data)
{
    WindowsAdvisors *const a=data;
    const FoodSupplyQueryResult r=CityFoodSupplyQuery(&a->populationFood);
    if(r.status!=PercentageScaleValue) PopulationDivideFault(a);
    return r.value;
}
static void DrawPopulation(void *data)
{
    WindowsAdvisors *const a=data;
    if(a->populationBound) PopulationAdvisorDrawLive(&a->population);
}
static void DrawRatings(void *data)
{
    WindowsAdvisors *const a=data;
    if(a->ratingsBound) RatingsAdvisorDrawLive(&a->ratings);
}
/* Request (kingdom) advisor (page 4, 0x00523EA0). */
static void RequestGiftCosts(void *data) /* 0x004E7DB0 */
{
    const WindowsAdvisors *a=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    CityRecord *const p=&saved->view.players[*saved->view.currentPlayer];
    PoliticalUpdateGiftCosts(p->personalSavings,p->giftCost);
}
static int32_t RequestRouteCity(void *data,int32_t route) /* 0x004449D0 */
{
    const WindowsAdvisors *a=data;
    return EmpireCityForTradeRoute(a->request.cities,(uint32_t)route);
}
static int32_t HostRequestMonthsUntilDue(void *data,const ScenarioEvent *e) /* 0x0044C9A0 */
{
    const WindowsAdvisors *a=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const EventCalendarView calendar={
        &saved->view.metadata->startYear,
        saved->destinations[ChunkYear],
        saved->destinations[ChunkMonth]};
    const RequestTravelContext travel={
        saved->view.empireObjects,
        a->request.cities,saved->destinations[ChunkEmpireRoutes]};
    return RequestMonthsUntilDue(e,&calendar,&travel);
}
static int32_t RequestMonthsLeft(void *data,const ScenarioEvent *e) /* 0x0044C100 */
{
    (void)data;
    return ScenarioEventMonthsLeft(e);
}
static const uint8_t *RequestPlayerName(void *data) /* 0x00447840 */
{
    WindowsAdvisors *a=data;
    WindowsStartupHost *const h=a->host;
    const int32_t *const title=&MissionSceneStorage(a->scene)->view.metadata->playerTitle;
    if(title==NULL||*title==0) return (const uint8_t *)h->settings.playerName; /* E38E74 */
    /* The native keeps the current text selection (E20768) across the lookup. */
    const char *const savedCurrent=h->textSelection.current;
    TextSelect(&h->textSelection,0x98,*title);
    (void)snprintf(a->playerTitleName,sizeof a->playerTitleName,"%s %s",
        h->settings.playerName,h->textSelection.current); /* format 5D9A10 */
    h->textSelection.current=savedCurrent;
    return (const uint8_t *)a->playerTitleName;
}
static void RequestDrawName(void *data,const uint8_t *name,int32_t x,int32_t y,int32_t font,
    uint16_t color) /* 0x004CC770 */
{
    const WindowsAdvisors *a=data;
    a->draw.string(a->draw.userData,name,x,y,font,color);
}
static void DrawRequest(void *data)
{
    WindowsAdvisors *a=data;
    if(a->request.cities==NULL||a->request.routes==NULL||EventManager(a)==NULL||
            a->draw.string==NULL) {
        if((a->reported&16u)==0) {
            a->reported|=16u;
            WindowsDiagnosticLog("LostTomb: request advisor skipped (routes, cities, events or string owner unbound)\n");
        }
        return;
    }
    RequestAdvisorDrawLive(&a->request);
}
/* 0x00524840 callbacks: the advisor's draw operations, and 0x0044D500 for the rows. */
static void PoliticalInner(void *d,int32_t x,int32_t y,int32_t w,int32_t h,int32_t ox,int32_t oy)
{const WindowsAdvisors *a=d;a->draw.innerPanel(a->draw.userData,x,y,w,h,ox,oy);}
static void PoliticalText(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t font,
    uint16_t color,int32_t ox,int32_t oy)
{const WindowsAdvisors *a=d;a->draw.text(a->draw.userData,group,entry,x,y,font,color,ox,oy);}
static void PoliticalCentered(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{
    const WindowsAdvisors *a=d;
    a->draw.centered(a->draw.userData,group,entry,x,y,width,font,color,ox,oy);
}
static void PoliticalNumber(void *d,int32_t value,char prefix,const char *suffix,int32_t x,
    int32_t y,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{
    const WindowsAdvisors *a=d;
    a->draw.number(a->draw.userData,value,prefix,suffix,x,y,font,color,ox,oy);
}
static void PoliticalBorder(void *d,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t selected,int32_t ox,int32_t oy)
{const WindowsAdvisors *a=d;a->draw.border(a->draw.userData,style,x,y,w,h,selected,ox,oy);}
static int32_t MilitaryRequestStatus(void *data,int32_t row,int32_t *request);
static int32_t PoliticalAvailable(void *d,int32_t row) /* 0x0044D500 */
{
    return MilitaryRequestStatus(d,row,&row);
}
/* Resources (trade) advisor, page 6: 0x00559E10 and the list 0x0055A0E0. */
static void DrawResources(void *data)
{
    WindowsAdvisors *a=data;
    if(!a->resourcesBound) {
        if((a->reported&32u)==0) {
            a->reported|=32u;
            WindowsDiagnosticLog("LostTomb: resources advisor skipped (owners unbound)\n");
        }
        return;
    }
    UiResourceAvailabilityPanel(&a->resourcePage);
}
/* Religion advisor, page 11 (0x005298E0). */
static void ReligionSelectAngriest(void *data) /* 0x004E9F50 */
{
    const WindowsAdvisors *a=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    CityRecord *const p=&saved->view.players[*saved->view.currentPlayer];
    int32_t god;
    (void)CityGodsSelectAngriest(a->health.godEnabled,p->godWrathBolts,
        p->godDisplayedMoods,&god);
    p->angriestGod=god;
}
static void ReligionFooter(void *data) /* 0x00528F10 */
{
    const WindowsAdvisors *a=data;
    AdvisorFestivalStatusLive(&a->festival);
}
static void DrawReligion(void *data)
{
    WindowsAdvisors *a=data;
    if(!a->religionBound) {
        if((a->reported&64u)==0) {
            a->reported|=64u;
            WindowsDiagnosticLog("LostTomb: religion advisor skipped (owners unbound)\n");
        }
        return;
    }
    AdvisorReligionDrawLive(&a->health);
}
/* Chief advisor city summary, page 13 (0x0052C570). */
static void DrawSummary(void *data)
{
    WindowsAdvisors *a=data;
    if(!a->summaryBound||!a->populationBound) {
        if((a->reported&128u)==0) {
            a->reported|=128u;
            WindowsDiagnosticLog("LostTomb: city summary advisor skipped (owners unbound)\n");
        }
        return;
    }
    CitySummaryDrawLive(&a->summary);
}
/* Monuments advisor, page 14 (0x0052B520). */
static void DrawMonuments(void *data)
{
    WindowsAdvisors *a=data;
    if(!a->monumentsBound) {
        if((a->reported&256u)==0) {
            a->reported|=256u;
            WindowsDiagnosticLog("LostTomb: monuments advisor skipped (owners unbound)\n");
        }
        return;
    }
    AdvisorDrawProvisionPanel(&a->monumentsPanel);
}
static void DrawMilitary(void *data)
{
    WindowsAdvisors *a=data;
    if(a->military.formations==NULL||a->military.routes==NULL||EventManager(a)==NULL) {
        if((a->reported&4u)==0) {
            a->reported|=4u;
            WindowsDiagnosticLog("LostTomb: military advisor skipped (formations, routes or events unbound)\n");
        }
        return;
    }
    MilitaryAdvisorDraw(&a->military);
}
/* Navy advisor (page 3, 0x00522E10) owners. */
static void AdvisorUnhosted(WindowsAdvisors *a,uint32_t bit,const char *what);
static void WorldMapShow(WindowsAdvisors *a);
static void WorldMapHide(WindowsAdvisors *a);
static void HostWorldMapHelp(WindowsAdvisors *a);
static void WorldOpenRouteAction(void *d);
static void NavyShipReturn(void *data,int32_t walker);
static void NavyRecount(void *data);
static int32_t NavyNthShip(void *data,int32_t ordinal) /* 0x004BC620 */
{
    WindowsAdvisors *const a=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    return WalkerNthActivePlayerWarship(saved->view.walkers,ordinal,
        (uint8_t)*saved->view.currentPlayer);
}
static int32_t NavyCrewText(void *data,int32_t walker) /* 0x0050FC70 */
{
    WindowsAdvisors *const a=data;
    const UnitPanelLiveContext unit={.walkers=MissionSceneStorage(a->scene)->view.walkers};
    return UnitPanelCrewText(&unit,walker);
}
static int32_t NavyHullText(void *data,int32_t walker) /* 0x0050FC10 */
{
    WindowsAdvisors *const a=data;
    const UnitPanelLiveContext unit={.walkers=MissionSceneStorage(a->scene)->view.walkers};
    const PercentageScaleResult r=UnitPanelHullText(&unit,walker);
    if(r.status!=PercentageScaleValue)
        AdvisorUnhosted(a,8192u,"0x0050FC10 hull without maximum hit points (native divide fault)");
    return r.value;
}
static void NavyWaterTileNextTo(void *data,int32_t x,int32_t y,int32_t size) /* 0x004806C0 */
{
    WindowsAdvisors *const a=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    MapSurfaceContext *const surface=MissionSceneSurface(a->scene);
    const RoadAccessContext *const road=MissionSceneRoadAccess(a->scene);
    /* Only the origin, terrain, ring tables and the tile/adjacent/result
       scratch cells are read by 0x004806C0. */
    FerryMapContext map={
        .origin=(const uint32_t *)(const void *)&MissionSceneGeometry(a->scene)->gridStart,
        .terrain=saved->view.terrain,.ringOffsets=road->ringOffsets,
        .ringXy=(const int32_t (*)[2])(const void *)road->ringXy,
        .currentTile=surface->currentTile,.adjacentFlags=surface->adjacent,
        .resultX=surface->areaX,.resultY=surface->areaY};
    (void)MapWaterTileNextTo(&map,x,y,(uint32_t)size);
}
static void DrawNavy(void *data)
{
    WindowsAdvisors *a=data;
    if(a->military.walkers==NULL||a->military.routes==NULL||EventManager(a)==NULL) {
        if((a->reported&4u)==0) {
            a->reported|=4u;
            WindowsDiagnosticLog("LostTomb: navy advisor skipped (walkers, routes or events unbound)\n");
        }
        return;
    }
    NavyAdvisorDraw(&a->military);
}

static CityRecord *AdvisorPlayer(WindowsAdvisors *a)
{
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    return &saved->view.players[*saved->view.currentPlayer];
}
static void LaborEstimateWages(void *data) /* 0x0045A8C0 */
{
    WindowsAdvisors *const a=data;
    CityFinanceEstimateWages(a->initialize.finance);
}
static void LaborFinanceTotals(void *data) /* 0x0045A990 */
{
    WindowsAdvisors *const a=data;
    CityFinanceCalculateTotals(a->initialize.finance);
}
static void LaborFinanceTribute(void *data) /* 0x0045A7B0 */
{
    WindowsAdvisors *const a=data;
    CityFinanceCalculateTribute(a->initialize.finance);
}
/* A native IDIV fault would end the process; the C status stops the chain. */
static void LaborAllocate(void *data) /* 0x00459400 */
{
    WindowsAdvisors *const a=data;
    a->laborFault=(uint8_t)(CityLaborAllocateCategories(a->initialize.labor)!=
        PercentageScaleValue);
    if(a->laborFault&&(a->reported&512u)==0) {
        a->reported|=512u;
        WindowsDiagnosticLog("LostTomb: labor allocation divide fault (0x00459400)\n");
    }
}
static void LaborRebuild(void *data) /* 0x004595A0 */
{
    WindowsAdvisors *const a=data;
    if(!a->laborFault) CityLaborRebuildBuildingShares(a->initialize.labor);
}
static void LaborAssign(void *data) /* 0x00459670 */
{
    WindowsAdvisors *const a=data;
    if(!a->laborFault) CityLaborAssignBuildings(a->initialize.labor,a->initialize.ferry);
}
static void LaborRowAction(void *data) /* 0x0040A6C0 */
{
    WindowsAdvisors *const a=data;
    WindowsStartupHost *const h=a->host;
    h->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    LaborAdvisorOpenPriority(&AdvisorPlayer(a)->laborCategories[0].priority,
        h->buttonParameter,&a->laborCategory,&a->priorityLimit,a->currentWindow,
        &h->graphics.redrawRequested);
}
static void LaborPriorityAction(void *data) /* 0x0040A730 */
{
    WindowsAdvisors *const a=data;
    WindowsStartupHost *const h=a->host;
    h->buttonParameter=a->genericInput.selectedPrimaryParameter;
    LaborAdvisorSetPriority(&AdvisorPlayer(a)->laborCategories[0].priority,
        h->buttonParameter,a->laborCategory,a->laborOrder,&a->laborActions,
        a->currentWindow,&h->graphics.redrawRequested);
}
static void LaborNoAction(void *data) /* 0x0051F780 is a RET */
{
    (void)data;
}
static void LaborWageAction(void *data,uint32_t token) /* 0x0040A1D0 */
{
    WindowsAdvisors *const a=data;
    if(token!=ActionChangeWages) return;
    LaborAdvisorChangeWages(a->host->buttonParameter,
        (int32_t *)(void *)&AdvisorPlayer(a)->wageRate,&a->laborActions,
        &a->host->graphics.redrawRequested);
}
static void FinanceEstimateTaxes(void *data) /* 0x00459D20 */
{
    WindowsAdvisors *const a=data;
    CityTaxesEstimate(a->initialize.taxes);
}
static void FinanceTaxAction(void *data,uint32_t token) /* 0x0040A260 */
{
    WindowsAdvisors *const a=data;
    if(token!=ActionChangeTax) return;
    FinanceAdvisorChangeTax(a->host->buttonParameter,
        &AdvisorPlayer(a)->taxRate,FinanceEstimateTaxes,&a->laborActions,
        &a->host->graphics.redrawRequested);
}
/* Actions whose target window the host does not draw yet: log once and skip. */
static void AdvisorUnhosted(WindowsAdvisors *a,uint32_t bit,const char *what)
{
    if(a->unhostedLogged&bit) return;
    a->unhostedLogged|=bit;
    char line[160];
    snprintf(line,sizeof line,"LostTomb: advisor action %s not hosted (see NEXT.md)\n",what);
    WindowsDiagnosticLog(line);
}
static void PopulationGraphAction(void *data) /* 0x0040A8A0 */
{
    WindowsAdvisors *const a=data;
    int32_t *const mode=(int32_t *)(void *)a->population.mode;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    EconomyState e={0};
    e.tradeDirection=(uint32_t)*mode;e.buttonParameter=(uint32_t)a->host->buttonParameter;
    e.selectionMarker=(uint32_t)a->graphPreviousFocus;
    EconomyTradeDirection(&e);
    *mode=(int32_t)e.tradeDirection;a->graphPreviousFocus=(int32_t)e.selectionMarker;
    if(e.redrawRequested) a->host->graphics.redrawRequested=1;
}
static void ResourceFilterAction(void *data) /* 0x00559860 */
{
    WindowsAdvisors *const a=data;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    ResourceAdvisorToggleFilter(AdvisorPlayer(a),&a->host->graphics.redrawRequested);
}
static void RatingsChoiceAction(void *data) /* 0x0040ACE0 */
{
    WindowsAdvisors *const a=data;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    RatingsAdvisorSelect(AdvisorPlayer(a),a->host->buttonParameter,
        &a->host->graphics.redrawRequested);
}
/* 0x0040A0E0 from the footers: parameter 3 opens the navy page, 2 the army page. */
static void MilitaryPageAction(void *d)
{
    WindowsAdvisors *const a=d;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    WindowsAdvisorsOpen(a);
}
/* Window 0x28 query adapters: 0x00443950/0x004439C0/0x00443B20/0x00443A20 with the
   player's Ra modifiers (+0x4984/+0x4986/+0x4988), 0x00443B90 can produce. */
static void SettingsRa(WindowsAdvisors *a,int16_t ra[3])
{
    const CityRecord *const p=AdvisorPlayer(a);
    ra[0]=p->raTradeBonusMonths;ra[1]=p->raTradePenaltyMonths;ra[2]=p->raTradeMinorPenaltyMonths;
}
#define SETTINGS_QUERY(name,owner) static uint32_t name(void *data,int32_t resource) \
{ WindowsAdvisors *const a=data;int16_t ra[3];SettingsRa(a,ra); \
  return owner(a->tradeSupply->cities,a->tradeSupply->routeLimits,resource,ra[0],ra[1],ra[2]); }
SETTINGS_QUERY(settingsCanImport,EmpireCanImportResource)
SETTINGS_QUERY(settingsPotentialImport,EmpireCanImportResourcePotentially)
SETTINGS_QUERY(settingsCanExport,EmpireCanExportResource)
SETTINGS_QUERY(settingsPotentialExport,EmpireCanExportResourcePotentially)
#undef SETTINGS_QUERY
static uint32_t SettingsCanProduce(void *data,int32_t resource)
{WindowsAdvisors *const a=data;return EmpireCanProduceResource(a->tradeSupply,resource);}
static void SettingsAmount(void *data,int32_t group,int32_t entry,int32_t value,int32_t x,
    int32_t y,int32_t font,uint16_t color) /* 0x004CCC30 */
{WindowsAdvisors *const a=data;a->festival.amount(a->draw.userData,group,entry,value,x,y,font,color);}
static void SettingsExportKeep(void *data) /* 0x00443330 */
{WindowsAdvisors *const a=data;(void)MissionSceneRunInitStep(a->scene,InitExportKeep);}
/* The trade warning of 0x00559A60/0x00559B50: 0x004CC110 into E20768,
   0x004CC160 into E20764, then the modal box 0x00538CD0. */
static void SettingsSelectText(void *data,int32_t group,int32_t entry) /* 0x004CC110 */
{WindowsAdvisors *const a=data;TextSelect(&a->host->textSelection,group,entry);}
static void SettingsSelectTextSecondary(void *data,int32_t group,int32_t entry) /* 0x004CC160 */
{WindowsAdvisors *const a=data;TextSelectSecondary(&a->routeSecondaryText,group,entry);}
static int32_t SettingsMessageBox(void *data,const char *title,const char *body,uint32_t type)
{
    WindowsAdvisors *const a=data;
    if(a->messageBox==NULL||a->messageBoxOperations==NULL) {
        AdvisorUnhosted(a,65536u,"0x00538CD0 (trade warning box unbound)");
        return 0;
    }
    return MessageBoxShow(a->messageBox,a->messageBoxOperations,title,body,type);
}
static ResourceSettingsActionContext SettingsContext(WindowsAdvisors *a)
{
    a->routeSecondaryText.catalog=a->host->textSelection.catalog;
    return (ResourceSettingsActionContext){.player=AdvisorPlayer(a),
        .resource=a->settingsResource,.buttonParameter=a->host->buttonParameter,
        .industryTotal=a->resourceSettings.industryTotal,
        .exportKeep=MissionSceneExportKeep(a->scene),
        .redrawRequested=&a->host->graphics.redrawRequested,.userData=a,
        .canImport=settingsCanImport,.potentialImport=settingsPotentialImport,
        .canExport=settingsCanExport,.potentialExport=settingsPotentialExport,
        .exportKeepUpdate=SettingsExportKeep,.selectText=SettingsSelectText,
        .selectTextSecondary=SettingsSelectTextSecondary,.messageBox=SettingsMessageBox,
        .currentText=&a->host->textSelection.current,.secondaryText=&a->routeSecondaryText.current};
}
#define SETTINGS_ACTION(name,owner) static void name(void *data) \
{ WindowsAdvisors *const a=data; \
  a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */ \
  const ResourceSettingsActionContext c=SettingsContext(a); owner(&c); }
SETTINGS_ACTION(settingsIndustryAction,ResourceSettingsToggleIndustry)
SETTINGS_ACTION(settingsImportAction,ResourceSettingsImport)
SETTINGS_ACTION(settingsExportAction,ResourceSettingsExport)
SETTINGS_ACTION(settingsStockpileAction,ResourceSettingsStockpile)
#undef SETTINGS_ACTION
static void SettingsArrowAction(void *data,uint32_t token) /* square token 0x00559CD0 */
{
    WindowsAdvisors *const a=data;
    if(token!=SettingsArrow) return;
    const ResourceSettingsActionContext c=SettingsContext(a);
    ResourceSettingsAmount(&c);
}
static uint32_t ResourceTradeStatus(void *data,int32_t resource) /* 0x005599C0 */
{
    WindowsAdvisors *const a=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const TradeModeContext t={.players=saved->view.players,
        .currentPlayer=saved->view.currentPlayer,.cities=a->tradeSupply->cities,
        .routeLimits=a->tradeSupply->routeLimits};
    return TradeDisableUnavailableMode(&t,resource);
}
static void ResourceEnterCity(void *data) {WorldMapShow(data);} /* 0x00409FA0 */
/* F53E6C: the count DWORD, then the 36 listed resources (1-based rows). */
typedef struct ResourceSelectList { int32_t entries[1+36]; } ResourceSelectList;
static ResourceSelectContext HostResourceSelectContext(WindowsAdvisors *a,
    ResourceSelectList *list)
{
    list->entries[0]=*a->resourceList.resourceCount;
    memcpy(list->entries+1,a->resourceList.resourceIds,36u*sizeof(int32_t));
    return (ResourceSelectContext){.player=AdvisorPlayer(a),
        .buttonParameter=a->host->buttonParameter,.resourceList=list->entries,
        .resource=&a->settingsResource,.currentWindow=a->currentWindow,
        .redrawRequested=&a->host->graphics.redrawRequested,.userData=a,
        .tradeStatusUpdate=ResourceTradeStatus,.enterCity=ResourceEnterCity};
}
static void ResourceSelectAction(void *data) /* 0x00559820 */
{
    WindowsAdvisors *const a=data;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    if(!a->settingsBound) {AdvisorUnhosted(a,2u,"0x00559820 (window 0x28 owners unbound)");return;}
    ResourceSelectList list;
    const ResourceSelectContext c=HostResourceSelectContext(a,&list);
    ResourceAdvisorSelect(&c);
}
static void ResourceBackAction(void *data) /* 0x00559890 */
{
    WindowsAdvisors *const a=data;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    ResourceSelectList list;
    const ResourceSelectContext c=HostResourceSelectContext(a,&list);
    ResourceSettingsReturn(&c);
}
/* 0x0051F780: the popup callback that does nothing. */
static void PopupNoOperation(void) {}
/* 0x004264D0 over the host cells: the popup returns to the advisor window. */
static void AdvisorPopupOpen(WindowsAdvisors *a,uint32_t key,void (*callback)(void),
    uint32_t mode)
{
    WindowsStartupHost *const h=a->host;
    a->popup.currentWindow=*a->currentWindow;
    a->popup.originX=h->graphics.uiOriginX;a->popup.originY=h->graphics.uiOriginY;
    PopupWindowOpen(&a->popup,key,callback,mode);
    *a->currentWindow=a->popup.currentWindow;
    h->graphics.redrawRequested=1;
    advisorPopupActive=1;a->shown=0;
}
/* Military overseer buttons: per company (table 0x005C4CD0) go to 0x0040A2F0,
   return to fort 0x0040A350 and kingdom service 0x0040A390; footer 0x0040A450. */
static void MilitaryPopup(void *data,uint32_t key,uint32_t mode) /* 0x004264D0 */
{
    AdvisorPopupOpen(data,key,PopupNoOperation,mode);
}
static void MilitaryFocusTile(void *data,int32_t tile) /* 0x00430CD0 */
{
    WindowsAdvisors *const a=data;
    CityViewContext view=*MissionSceneView(a->scene);
    int32_t x,y;
    CityViewFocusTile(&view,tile,&x,&y);
}
static void MilitaryLegionCommand(void *data,int32_t formation,int32_t command) /* 0x004B6C20 */
{
    WindowsAdvisors *const a=data;
    NativeLegionOrderContext orders={0};
    if(!WindowsSimulationBindLegionOrders(a->simulation,&orders)) {
        AdvisorUnhosted(a,256u,"0x004B6C20 (legion order pools unbound)");
        return;
    }
    /* 0x004B6C20 reads no UI cell; the lock, parameter and selection stay unbound. */
    orders.redrawUnits=a->currentWindow;orders.redrawCity=&a->host->graphics.redrawRequested;
    FormationLegionToStandardNative(&orders,formation,command);
}
static void HostMilitaryRequestsPresent(void *data,uint8_t *land,uint8_t *sea) /* 0x00521A60 */
{
    WindowsAdvisors *const a=data;
    MilitaryRequestsPresent(&a->requests,a->military.routes,land,sea);
}
static void HostMilitaryRequestsScan(void *data,int32_t *firstLand,int32_t *firstSea,
    int32_t *landCount,int32_t *seaCount) /* 0x00521AA0 */
{
    WindowsAdvisors *const a=data;
    MilitaryRequestsScan(&a->requests,a->military.routes,firstLand,firstSea,
        landCount,seaCount);
}
static void MilitaryCalculateFigures(void *data) /* 0x004B7C80 */
{
    WindowsAdvisors *const a=data;
    if(a->initialize.formations!=NULL) FormationCalculateFigures(a->initialize.formations);
    else AdvisorUnhosted(a,2048u,"0x004B7C80 (formation count owners unbound)");
}
static void MilitaryShowAdvisor(void *data) /* 0x0040A0E0 */
{
    WindowsAdvisorsOpen(data);
}
static int32_t MilitaryRequestStatus(void *data,int32_t row,int32_t *request) /* 0x0044D520 */
{
    WindowsAdvisors *const a=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    ScenarioEventManager *const manager=EventManager(a);
    EmpireRoute *const routes=saved->destinations[ChunkEmpireRoutes];
    if(manager==NULL||routes==NULL||a->request.cities==NULL) {
        AdvisorUnhosted(a,1024u,"0x0044D520 (request status context unbound)");
        return 0;
    }
    const RequestTravelContext travel={
        saved->view.empireObjects,
        a->request.cities,routes};
    const RequestStatusContext c={
        .events=manager->events,
        .eventCount=&manager->count,
        .players=saved->view.players,
        .currentPlayer=(const uint32_t *)(const void *)saved->view.currentPlayer,
        .objects=travel.objects,.cities=travel.cities,.routes=travel.routes,.travel=&travel};
    return RequestDispatchStatus(&c,row,request);
}
const RequestDispatchContext *WindowsAdvisorsRequestDispatch(
    WindowsAdvisors *a)
{
    if(a==NULL) return NULL;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    ScenarioEventManager *const manager=EventManager(a);
    EmpireRoute *const routes=saved->destinations[ChunkEmpireRoutes];
    MapSurfaceContext *const surface=MissionSceneSurface(a->scene);
    const RandomGeneratorContext *const random=WindowsStartupHostGameRandom(a->host);
    NativeLegionOrderContext orders={0};
    if(manager==NULL||routes==NULL||saved->view.empireCities==NULL||surface==NULL||random==NULL||
       !WindowsSimulationBindLegionOrders(a->simulation,&orders)) return NULL;
    a->requestOwners.orders=orders;
    CityRecord *const record=AdvisorPlayer(a);
    ScenarioEvent *const events=manager->events;
    const int32_t *const eventCount=&manager->count;
    a->requestOwners.travel=(RequestTravelContext){
        saved->view.empireObjects,
        saved->view.empireCities,
        routes};
    a->requestOwners.legions=(LegionRequestContext){.formations=orders.formations,.formationCount=50,
        .walkers=orders.walkers,.walkerCount=2000,
        .currentPlayer=(uint8_t)*saved->view.currentPlayer,
        .currentWalkerId=(int32_t *)(uintptr_t)orders.currentWalkerId, /* D056F8 */
        .forceRequestResolution=&record->forceRequestResolution, /* EA61FC */
        .requestDefinitions=(const TroopRequestDefinition *)(const void *)events,
        .requestDefinitionCount=*eventCount};
    a->requestOwners.military=(MilitaryRequestDispatchContext){
        .legions=&a->requestOwners.legions,.events=events,
        .eventCount=eventCount,.routes=a->requestOwners.travel.routes,
        .currentPlayer=(const uint32_t *)(const void *)saved->view.currentPlayer,
        .cityX=&record->kingdomExitX, /* EA3FF0 */
        .cityY=&record->kingdomExitY,.slotWalkers=orders.slotWalkers};
    const uint32_t *const groups=(const uint32_t *)(const void *)&a->host->spriteTags[0].imageIndex;
#define GROUP(group) (groups+(group)*2)
    CityRecord *const p0=&saved->view.players[0]; /* 0x00EA1870 */
    a->requestOwners.storage=(StorageWithdrawContext){.buildings=saved->view.buildings,
        .withdrawn=p0->storageSpace,.stored=p0->resourcesStored,
        .tileImages=surface->imageIds,.pileImageFirst=GROUP(ImageGroupStorageYardGoods),
        .extendedPileImageFirst=GROUP(ImageGroupStorageYardGoodsLate),.emptyImage=GROUP(ImageGroupStorageYardSpace),
        .cityCursor=&p0->storageCityCursor};
#undef GROUP
    a->requestOwners.dispatch=(RequestDispatchContext){.events=events,.eventCount=eventCount,.random=random,
        .treasury=(uint32_t *)(void *)&record->treasury,.requestExpenses=&record->specialExpensesCurrentYear, /* EA187C, EA5FC8 */
        .travel=&a->requestOwners.travel,.military=&a->requestOwners.military,
        .storage=&a->requestOwners.storage,
        .currentPlayer=(const int32_t *)(const void *)saved->view.currentPlayer};
    return &a->requestOwners.dispatch;
}
/* The single current-request cell 0x006057E4: the event action 0x0044CDC0 and
   the message popup 0x004E0F90 share it with the political and military
   request buttons. */
static int32_t *AdvisorCurrentRequest(WindowsAdvisors *a)
{
    WindowsCityMessages *const messages=WindowsSimulationCityMessages(a->simulation);
    return messages!=NULL?&messages->currentRequest:&a->selectedRequest;
}
static void MilitaryRequestDispatch(void *data,int32_t request) /* 0x0044C1A0 */
{
    WindowsAdvisors *const a=data;
    const RequestDispatchContext *const c=WindowsAdvisorsRequestDispatch(a);
    if(c==NULL) {
        AdvisorUnhosted(a,1u<<23,"0x0044C1A0 (request dispatch context unbound)");
        return;
    }
    ScenarioRequestDispatch(c,request);
}
static int MilitaryActions(WindowsAdvisors *a,MilitaryOverseerActionContext *c)
{
    if(a->military.formations==NULL||a->military.routes==NULL||EventManager(a)==NULL) {
        AdvisorUnhosted(a,4096u,"military overseer buttons (formations or requests unbound)");
        return 0;
    }
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    *c=(MilitaryOverseerActionContext){
        .formations=a->military.formations,
        .walkers=MissionSceneStorage(a->scene)->view.walkers,
        .buttonParameter=&a->host->buttonParameter,
        .mapGridStart=&MissionSceneGeometry(a->scene)->gridStart,
        .currentWindow=a->currentWindow,.redrawRequested=&a->host->graphics.redrawRequested,
        .player=AdvisorPlayer(a),.dispatchShown=&a->recallShown,
        .selectedRequest=AdvisorCurrentRequest(a),.userData=a,
        .nthActiveFormation=MilitaryNthActive,.focusTile=MilitaryFocusTile,
        .legionCommand=MilitaryLegionCommand,.requestsPresent=HostMilitaryRequestsPresent,
        .requestsScan=HostMilitaryRequestsScan,.formationOnShip=MilitaryOnShip,
        .calculateFigures=MilitaryCalculateFigures,.popupOpen=MilitaryPopup,
        .showAdvisor=MilitaryShowAdvisor,.requestStatus=MilitaryRequestStatus,
        .requestDispatch=MilitaryRequestDispatch,.nthActiveShip=NavyNthShip,
        .shipReturn=NavyShipReturn,.recountNaval=NavyRecount};
    return 1;
}
static void MilitaryGotoAction(void *d)
{
    MilitaryOverseerActionContext c;
    if(MilitaryActions(d,&c)) MilitaryOverseerGoToCompany(&c);
}
static void MilitaryReturnAction(void *d)
{
    MilitaryOverseerActionContext c;
    if(MilitaryActions(d,&c)) MilitaryOverseerReturnCompanyToFort(&c);
}
static void MilitaryServiceAction(void *d)
{
    MilitaryOverseerActionContext c;
    if(MilitaryActions(d,&c)) MilitaryOverseerToggleKingdomService(&c);
}
static void MilitaryEmpireAction(void *d)
{
    MilitaryOverseerActionContext c;
    if(MilitaryActions(d,&c)) MilitaryOverseerDispatchKingdomRequests(&c);
}
static void NavyShipReturn(void *data,int32_t walker) /* 0x004BC670 */
{
    WindowsAdvisors *const a=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    MapSurfaceContext *const surface=MissionSceneSurface(a->scene);
    const RoadAccessContext *const road=MissionSceneRoadAccess(a->scene);
    NativeLegionOrderContext orders={0};
    if(surface==NULL||road==NULL||!WindowsSimulationBindLegionOrders(a->simulation,&orders)) {
        AdvisorUnhosted(a,16384u,"0x004BC670 (warship orders unbound)");
        return;
    }
    /* 0x004806C0 reads the origin, terrain, ring tables and the tile, adjacent
       and result cells; the return restores the result cells afterwards. */
    FerryMapContext shore={
        .origin=(const uint32_t *)(const void *)&MissionSceneGeometry(a->scene)->gridStart,
        .terrain=saved->view.terrain,.ringOffsets=road->ringOffsets,
        .ringXy=(const int32_t (*)[2])(const void *)road->ringXy,
        .currentTile=surface->currentTile,.adjacentFlags=surface->adjacent,
        .resultX=surface->areaX,.resultY=surface->areaY};
    const UnitCommandUiContext c={.orders=&orders,.buildings=saved->view.buildings,.shore=&shore};
    UnitWarshipReturnToDock(&c,walker);
}
static void NavyRecount(void *data) /* 0x004B8AA0 */
{
    WindowsAdvisors *const a=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    if(a->initialize.transportShipCount==NULL||a->initialize.warshipCount==NULL||a->initialize.readyWarshipCount==NULL) {
        AdvisorUnhosted(a,32768u,"0x004B8AA0 (player naval counters unbound)");
        return;
    }
    WalkerRecountPlayerNavalTypes(saved->view.walkers,(uint32_t)*saved->view.currentPlayer,
        a->initialize.transportShipCount,a->initialize.warshipCount,a->initialize.readyWarshipCount);
}
static void NavyGotoAction(void *d)
{
    MilitaryOverseerActionContext c;
    if(MilitaryActions(d,&c)) MilitaryOverseerGoToShip(&c);
}
static void NavyReturnAction(void *d)
{
    MilitaryOverseerActionContext c;
    if(MilitaryActions(d,&c)) MilitaryOverseerReturnShipToDock(&c);
}
static void NavyServiceAction(void *d)
{
    MilitaryOverseerActionContext c;
    if(MilitaryActions(d,&c)) MilitaryOverseerToggleShipKingdomService(&c);
}
/* 0x0040AA50, as BuildingInfoActionsHoldFestival; its 0x004264D0 popups
   0x58 (no festival square) and 0x60 (debt) open window 0x3F. */
static void ReligionFestivalAction(void *data)
{
    WindowsAdvisors *const a=data;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    const CityRecord *const p=AdvisorPlayer(a);
    const int32_t busy=p->festivalSize,treasury=p->treasury;
    const uint16_t square=(uint16_t)p->festivalSquarePlaced;
    if(busy!=0) return;
    if(square==0&&GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_FESTIVAL",NULL,0)==0) {
        AdvisorPopupOpen(a,0x58,PopupNoOperation,0);return;
    }
    if(treasury<=-5000) {AdvisorPopupOpen(a,0x60,PopupNoOperation,0);return;}
    a->host->graphics.redrawRequested=1;
    *a->currentWindow=(uint8_t)(a->host->buttonParameter!=0?WindowHoldFestival:WindowFestival);
}
static int32_t BurialWithdraw(void *d,int32_t player,int32_t resource,int32_t amount);
/* 0x0040AB00 withdraws the grand festival's beer (0x0F) through 0x0045B4D0
   and drops its result. */
static void FestivalWithdraw(void *d,int32_t player,int32_t resource,int32_t amount)
{(void)BurialWithdraw(d,player,resource,amount);}
static FestivalDialogContext FestivalContext(WindowsAdvisors *a)
{
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    return (FestivalDialogContext){.player=AdvisorPlayer(a),
        .currentPlayer=(int32_t)*saved->view.currentPlayer,
        .godsEnabled=MissionSceneGodsEnabled(a->scene),
        .festivalCostStep=WindowsSimulationObeliskState(a->simulation),
        .currentWindow=a->currentWindow,.redrawRequested=&a->host->graphics.redrawRequested,
        .buttonParameter=a->host->buttonParameter,
        .secondaryParameter=a->host->buttonSecondaryParameter,.userData=a,
        .withdrawCity=FestivalWithdraw};
}
static void FestivalGodAction(void *data) /* 0x0040AC50 */
{
    WindowsAdvisors *const a=data;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter;
    a->host->buttonSecondaryParameter=0;
    const FestivalDialogContext c=FestivalContext(a);
    if(c.godsEnabled!=NULL) FestivalSelectGod(&c);
}
static void FestivalSizeAction(void *data) /* 0x0040AC80 */
{
    WindowsAdvisors *const a=data;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter;
    a->host->buttonSecondaryParameter=0;
    const FestivalDialogContext c=FestivalContext(a);
    if(c.festivalCostStep==NULL) {AdvisorUnhosted(a,4096u,"0x0040AC80 (0x00775678 cell)");return;}
    FestivalSelectSize(&c);
}
static AdvisorWindowButtons HostAdvisorWindowButtons(WindowsAdvisors *a)
{
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    return (AdvisorWindowButtons){.buttonParameter=&a->host->buttonParameter,
        .currentPlayer=saved->view.currentPlayer,
        .players=saved->view.players,
        .currentWindow=a->currentWindow,.redrawRequested=&a->host->graphics.redrawRequested};
}
static void ReligionGodAction(void *data) /* 0x0040D1A0 */
{
    const AdvisorWindowButtons b=HostAdvisorWindowButtons(data);
    AdvisorOpenGodHelp(&b);
}
static void SummaryRowAction(void *data) /* 0x0040D130 */
{
    const AdvisorWindowButtons b=HostAdvisorWindowButtons(data);
    AdvisorOpenSummaryAdvice(&b);
}
/* Burial provisions dialog (window 0x4C), opened from the monuments page. */
static MonumentsOverseerBurialGoodsContext BurialContext(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    return (MonumentsOverseerBurialGoodsContext){.player=AdvisorPlayer(a),
        .required=a->burialRequired,.delivered=a->burialDelivered,
        .currentWindow=a->currentWindow,.redrawRequested=&h->graphics.redrawRequested,
        .leftPressed=&h->gameInput->mouse.leftButtonPressed, /* E38E03 */
        .buttonParameter=h->buttonParameter,.userData=a,.popupOpen=MilitaryPopup};
}
static void MonumentSendAction(void *d) /* 0x0040CD70 */
{
    WindowsAdvisors *const a=d;
    if(a->burialRequired==NULL||a->burialDelivered==NULL) {
        AdvisorUnhosted(a,32u,"0x0040CD70 (provisions unbound)");
        return;
    }
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    const MonumentsOverseerBurialGoodsContext c=BurialContext(a);
    {
        /* LOSTTOMB_DIAGNOSTIC_STORED=n stores n units of every resource first
           (diagnostics only), so the dialog opens without a saved city. */
        char text[16];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_STORED",text,sizeof text);
        if(n>0&&n<sizeof text) {
            const int32_t amount=(int32_t)strtol(text,NULL,10);
            for(int32_t r=0;r<BurialGoodsKindCount;++r)
                ((CityRecord *)(void *)c.player)->resourcesStored[r]=(uint32_t)amount;
        }
    }
    MonumentsOverseerBurialGoodsOpen(&c);
}
static void BurialBackAction(void *d) /* 0x0040B380 */
{
    WindowsAdvisors *const a=d;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    const MonumentsOverseerBurialGoodsContext c=BurialContext(d);
    MonumentsOverseerBurialGoodsBack(&c);
}
static void BurialAllAction(void *d) /* 0x0040B3B0 */
{
    WindowsAdvisors *const a=d;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    const MonumentsOverseerBurialGoodsContext c=BurialContext(d);
    MonumentsOverseerBurialGoodsSelectAll(&c);
}
static void BurialArrowAction(void *d,uint32_t token) /* 0x0040B420 / 0x0040B4B0 */
{
    const MonumentsOverseerBurialGoodsContext c=BurialContext(d);
    if(token==ActionBurialGoodsIncrease) MonumentsOverseerBurialGoodsIncrease(&c);
    else if(token==ActionBurialGoodsDecrease) MonumentsOverseerBurialGoodsDecrease(&c);
}
static int32_t BurialWithdraw(void *d,int32_t player,int32_t resource,int32_t amount) /* 0x0045B4D0 */
{
    WindowsAdvisors *const a=d;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    MapSurfaceContext *const surface=MissionSceneSurface(a->scene);
    const uint32_t *const groups=(const uint32_t *)(const void *)&a->host->spriteTags[0].imageIndex;
    CityRecord *const p=&saved->view.players[0]; /* 0x00EA1870 */
    if(surface==NULL) {AdvisorUnhosted(a,1u<<20,"0x0045B4D0 (storage unbound)");return 0;}
#define GROUP(group) (groups+(group)*2)
    StorageWithdrawContext c={.buildings=saved->view.buildings,
        .withdrawn=p->storageSpace,.stored=p->resourcesStored, /* EA60D0, EA6160 */
        .tileImages=surface->imageIds,.pileImageFirst=GROUP(ImageGroupStorageYardGoods),
        .extendedPileImageFirst=GROUP(ImageGroupStorageYardGoodsLate),.emptyImage=GROUP(ImageGroupStorageYardSpace),
        .cityCursor=&p->storageCityCursor}; /* EA3FC2 */
#undef GROUP
    return StorageWithdrawCity(&c,player,resource,amount);
}
static uint8_t BurialResourcesComplete(void *d) /* 0x004EA930 */
{
    WindowsAdvisors *const a=d;
    return MonumentResourcesComplete(a->burialDelivered,a->burialRequired);
}
static BaseMonumentProgress *BurialTombs(WindowsAdvisors *a)
{
    MonumentBuildRequirements *const req=MissionSceneBuildMenuLive(a->scene)->monuments;
    return req!=NULL?req->royalTombs:NULL;
}
static int32_t BurialSmallProgress(void *d,int32_t b,int32_t *out) /* 0x00545740 */
{return SmallRoyalTombProgress(BurialTombs(d),b,out);}
static int32_t BurialMediumProgress(void *d,int32_t b,int32_t *out) /* 0x00558BE0 */
{return MediumRoyalTombProgress(BurialTombs(d),b,out);}
static int32_t BurialLargeProgress(void *d,int32_t b,int32_t *out) /* 0x00555E80 */
{return LargeRoyalTombProgress(BurialTombs(d),b,out);}
static int32_t BurialGrandProgress(void *d,int32_t b,int32_t *out) /* 0x0054F470 */
{return GrandRoyalTombProgress(BurialTombs(d),b,out);}
/* Special part (+0x50) each tomb object's constructor stores: 0x0054314B,
   0x00556837, 0x0054FF57 and 0x00548147 (vtables 570160/570268/570228/5701E8). */
static const int32_t tombLastPart[4]={166,10,436,31};
static int BurialTombImages(void *d,int32_t k,WindowsTombImages *t)
{
    WindowsAdvisors *const a=d;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    MapSurfaceContext *const surface=MissionSceneSurface(a->scene);
    const int32_t *const overlay=MissionSceneCurrentOverlay(a->scene);
    if(surface==NULL||overlay==NULL||k<0||k>3) return 0;
    /* The tomb objects' idle words are shared with the loader and the work. */
    uint32_t *const idle=MissionSceneMonumentImages(a->scene)->tombIdle;
    t->query=(RoyalTombImageContext){.surface=surface,.walkers=saved->view.walkers,
        .lastPart=&tombLastPart[k],.idle=&idle[k],
        .storedResources=a->burialDelivered,.requiredResources=a->burialRequired};
    t->rock=(MapRockVariantContext){.adjacent=surface->adjacent,.currentTile=surface->currentTile,
        .terrain=surface->map->terrain,.buildingIds=surface->buildingIds,
        .buildings=surface->buildings,.random=surface->random};
    t->images=(MonumentImageContext){.surface=surface,.cityOverlay=overlay,
        .lastPart=&tombLastPart[k],.idle=&idle[k],.rock=&t->rock,.userData=a};
    RoyalTombBindImageQuery(&t->images,(enum RoyalTombImageClass)k,&t->query);
    return 1;
}
static void BurialTombUpdateMap(void *d,int32_t building) /* 0x005468D0 */
{
    WindowsAdvisors *const a=d;
    MapSurfaceContext *const surface=MissionSceneSurface(a->scene);
    WindowsTombImages tomb;
    if(surface==NULL||MissionSceneCurrentOverlay(a->scene)==NULL) {
        AdvisorUnhosted(a,1u<<21,"0x005468D0 (map surface unbound)");return;}
    const int32_t kind=surface->buildings[building].buildingType-MonumentTokenSmallRoyalTomb;
    static const int32_t kinds[8]={0,-1,-1,-1,-1,1,2,3}; /* types 229, 234, 235, 236 */
    if(kind<0||kind>=8||kinds[kind]<0) return;
    if(!BurialTombImages(a,kinds[kind],&tomb)) return;
    RoyalTombUpdateMap(&tomb.images,building);
}
static void BurialMapRefresh(void *d) /* 0x004DEA50 */
{
    WindowsAdvisors *const a=d;
    MapSurfaceContext *const surface=MissionSceneSurface(a->scene);
    if(surface!=NULL) MapRefreshAllTiles(surface);
}
static void BurialSendAction(void *d) /* 0x0040B1F0 */
{
    WindowsAdvisors *const a=d;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    BuildingAllocationContext *const allocation=WindowsSimulationBuildingAllocation(a->simulation);
    if(BurialTombs(a)==NULL||allocation==NULL||allocation->highestId==NULL) {
        AdvisorUnhosted(a,1u<<22,"0x0040B1F0 (royal tombs unbound)");
        return;
    }
    const MonumentsOverseerBurialGoodsSendContext c={.dialog=BurialContext(a),
        .playerId=*saved->view.currentPlayer,.buildings=saved->view.buildings,
        .buildingCount=(const int32_t *)(const void *)allocation->highestId,.userData=a,.withdraw=BurialWithdraw,
        .resourcesComplete=BurialResourcesComplete,.smallTombProgress=BurialSmallProgress,
        .mediumTombProgress=BurialMediumProgress,.largeTombProgress=BurialLargeProgress,
        .grandTombProgress=BurialGrandProgress,.tombUpdateMap=BurialTombUpdateMap,
        .mapRefresh=BurialMapRefresh};
    MonumentsOverseerBurialGoodsConsumeGoods(&c);
}
/* The monument progress queries 0x0040CF20 calls, over the provisions page's
   bound monument contexts (no progress record is requested). */
static void MonumentPyramidReport(void *d,int32_t building,uint8_t *report) /* 0x004F1310 */
{
    WindowsAdvisors *const a=d;
    PyramidProgressReport r;
    memset(&r,0,sizeof r);
    PyramidBuildProgressReport(a->provisions.pyramid,building,&r);
    memcpy(report,&r,sizeof r<0x68u?sizeof r:0x68u);
}
#define MONUMENT_PROGRESS(name,query,source) static int32_t name(void *d,int32_t building,int32_t z) { WindowsAdvisors *const a=d;(void)z;return query(source,building,NULL); }
MONUMENT_PROGRESS(monumentSunTemple,SunTempleProgress,a->provisions.complex)       /* 0x00542AD0 */
MONUMENT_PROGRESS(monumentMausoleum,MausoleumProgress,a->provisions.complex)         /* 0x004DF040 */
MONUMENT_PROGRESS(monumentLibrary,LibraryProgress,a->provisions.library)             /* 0x0040D940 */
MONUMENT_PROGRESS(monumentCaesareum,CaesareumProgress,a->provisions.caesareum)       /* 0x00417050 */
MONUMENT_PROGRESS(monumentLighthouse,LighthouseProgress,a->provisions.lighthouse)    /* 0x004E6710 */
MONUMENT_PROGRESS(monumentSmallTomb,SmallRoyalTombProgress,a->provisions.smallTomb)    /* 0x00545740 */
MONUMENT_PROGRESS(monumentMediumTomb,MediumRoyalTombProgress,a->provisions.mediumTomb) /* 0x00558BE0 */
MONUMENT_PROGRESS(monumentLargeTomb,LargeRoyalTombProgress,a->provisions.largeTomb)    /* 0x00555E80 */
MONUMENT_PROGRESS(monumentGrandTomb,GrandRoyalTombProgress,a->provisions.grandTomb)    /* 0x0054F470 */
MONUMENT_PROGRESS(monumentAbuSimbel,AbuSimbelProgress,
    MissionSceneStorage(a->scene)->view.buildings)                                    /* 0x00401540 */
#undef MONUMENT_PROGRESS
static void MonumentGotoAction(void *d) /* 0x0040CF20 */
{
    WindowsAdvisors *const a=d;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    if(!a->monumentsBound) {AdvisorUnhosted(a,64u,"0x0040CF20 (monument contexts unbound)");return;}
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const MonumentGotoContext c={.player=AdvisorPlayer(a),
        .buttonParameter=a->host->buttonParameter,
        .buildings=saved->view.buildings,
        .currentWindow=a->currentWindow,.redrawRequested=&a->host->graphics.redrawRequested,
        .userData=a,.pyramidReport=MonumentPyramidReport,
        .sunTempleProgress=monumentSunTemple,.libraryProgress=monumentLibrary,
        .caesareumProgress=monumentCaesareum,.lighthouseProgress=monumentLighthouse,
        .mausoleumProgress=monumentMausoleum,.smallTombProgress=monumentSmallTomb,
        .mediumTombProgress=monumentMediumTomb,.largeTombProgress=monumentLargeTomb,
        .grandTombProgress=monumentGrandTomb,.abuSimbelProgress=monumentAbuSimbel,
        .focusTile=MilitaryFocusTile};
    MonumentAdvisorGoto(&c);
}
/* Political page request rows (pinned 0x005C53BC, five rows): 0x0040AE10 asks
   0x0044D520 for the row's status, opens the matching popup 0x004264D0 and,
   for a dispatch, accepts through 0x00402340 into 0x0044C1A0. */
static void RequestEstimateSalary(void *data);
static void RequestKingdomExplanation(void *data);
static const PoliticalRules politicalRules={
    .requestNone=0,.noWaterborneCompanies=-6,.noWaterborneInService=-5,
    .noCompanies=-4,.noCompaniesInService=-3,.requestTroops=-2,.requestShort=-1,
    .popupNoWaterborne=0x62,.popupNoWaterborneInService=0x64,.popupNoCompanies=0x0a,
    .popupNoCompaniesInService=0x0c,.popupReliefForce=0x0e,.popupNotEnough=8,
    .popupDispatchGoods=6,.giftSizes=3,.windowSetSalary=WindowSalary,
    .windowAdvisors=WindowAdvisors,.windowBuildingInfo=WindowBuildingInfo};
static PoliticalState HostPoliticalState(WindowsAdvisors *a)
{
    return (PoliticalState){.popupAnswer=a->popup.popupFlag, /* D3B439 */
        .currentRequest=*AdvisorCurrentRequest(a),.buttonParameter=a->host->buttonParameter,
        .empireServiceLegions=AdvisorPlayer(a)->militaryCounts[PlayerCountLegionsReady],
        .windowId=*a->currentWindow,.redrawRequest=a->host->graphics.redrawRequested};
}
static void PoliticalStore(WindowsAdvisors *a,const PoliticalState *s)
{
    *AdvisorCurrentRequest(a)=s->currentRequest; /* 0x006057E4 */
    AdvisorPlayer(a)->militaryCounts[PlayerCountLegionsReady]=s->empireServiceLegions;
    if(s->redrawRequest!=0) a->host->graphics.redrawRequested=1;
}
static void PoliticalAnswer(const void *context);
static void PoliticalPopup(void *d,int32_t text,enum RequestPopupKind kind) /* 0x004264D0 */
{
    WindowsAdvisors *const a=d;
    WindowsStartupHost *const h=a->host;
    if(kind==RequestPopupMessage) {AdvisorPopupOpen(a,(uint32_t)text,PopupNoOperation,0);return;}
    a->popup.currentWindow=*a->currentWindow;
    a->popup.originX=h->graphics.uiOriginX;a->popup.originY=h->graphics.uiOriginY;
    PopupWindowOpenContext(&a->popup,(uint32_t)text,PoliticalAnswer,a,2);
    *a->currentWindow=a->popup.currentWindow;
    h->graphics.redrawRequested=1;
    advisorPopupActive=1;a->shown=0;
}
static PoliticalContext HostPoliticalContext(WindowsAdvisors *a,PoliticalState *s)
{
    return (PoliticalContext){.state=s,.rules=&politicalRules,
        .requestStatus=MilitaryRequestStatus,.dispatchRequest=MilitaryRequestDispatch,
        .showPopup=PoliticalPopup,.estimateSalary=RequestEstimateSalary,
        .updateKingdomExplanation=RequestKingdomExplanation,.sendGift=NULL,.userData=a};
}
static void PoliticalAnswer(const void *context) /* 0x00402340 */
{
    WindowsAdvisors *const a=(WindowsAdvisors *)(uintptr_t)context;
    PoliticalState s=HostPoliticalState(a);
    PoliticalContext c=HostPoliticalContext(a,&s);
    PoliticalAnswerRequest(&c);
}
static void RequestAction(void *d) /* 0x0040AE10 */
{
    WindowsAdvisors *const a=d;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */
    PoliticalState s=HostPoliticalState(a);
    PoliticalContext c=HostPoliticalContext(a,&s);
    PoliticalRequestButton(&c);
    PoliticalStore(a,&s);
}
static const int32_t salaryRates[11]={0,2,5,8,12,20,30,40,60,80,100}; /* pinned 0x005D0320 */
static void RequestEstimateSalary(void *data) /* 0x0045A970 */
{
    WindowsAdvisors *const a=data;
    CityFinanceEstimateSalary(a->initialize.finance);
}
static void RequestKingdomExplanation(void *data) /* 0x0046EC70 */
{
    WindowsAdvisors *const a=data;
    WindowsSimulationKingdomExplanation(a->simulation);
}
static RequestDialogContext RequestContext(WindowsAdvisors *a)
{
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    return (RequestDialogContext){.player=AdvisorPlayer(a),
        .kingdomRating=&saved->view.players[*saved->view.currentPlayer].kingdomRating,
        .currentWindow=a->currentWindow,.redrawRequested=&a->host->graphics.redrawRequested,
        .buttonParameter=a->host->buttonParameter,.rateValues=salaryRates,.userData=a,
        .financeTotals=LaborFinanceTotals,.financeTribute=LaborFinanceTribute,
        .estimateSalary=RequestEstimateSalary,.kingdomExplanation=RequestKingdomExplanation,
        .titlePanel=NULL};
}
#define REQUEST_ACTION(name,owner) static void name(void *data) \
{ WindowsAdvisors *const a=data; \
  a->host->buttonParameter=a->genericInput.selectedPrimaryParameter; /* D3B198 */ \
  const RequestDialogContext c=RequestContext(a); owner(&c); }
REQUEST_ACTION(requestDonateOpen,RequestOpenDonate)
REQUEST_ACTION(requestSalaryOpen,RequestOpenSalary)
REQUEST_ACTION(requestGiftOpen,RequestOpenGift)
REQUEST_ACTION(salaryBackAction,RequestSalaryBack)
REQUEST_ACTION(salarySetAction,RequestSetSalary)
REQUEST_ACTION(donateAction,RequestDonate)
REQUEST_ACTION(donateAmountAction,RequestDonationAmount)
REQUEST_ACTION(giftSelectAction,RequestSelectGift)
REQUEST_ACTION(giftSendAction,RequestSendGift)
REQUEST_ACTION(dialogBackAction,RequestDialogBack)
#undef REQUEST_ACTION
static void DonateStepAction(void *data,uint32_t token) /* square token 0x0040B0B0 */
{
    WindowsAdvisors *const a=data;
    if(token!=ActionDonationStep) return;
    const RequestDialogContext c=RequestContext(a);
    RequestDonationStep(&c);
}
/* Generic rows 0x00426450, 0x004D6740 (7056C8) and 0x004261D0 at the panel origin. */
static int32_t LaborGenericAt(WindowsAdvisors *a,int32_t x,int32_t y,
    GenericButton *buttons,int32_t count)
{
    WindowsStartupHost *const h=a->host;
    const MouseUpdateState *const m=&h->gameInput->mouse;
    a->focus=WindowsCityUiGenericFocus(h,x,y,buttons,count,*a->currentWindow);
    GenericButtonInputState *const g=&a->genericInput;
    g->originX=x;g->originY=y;
    g->cursorX=m->logicalX;g->cursorY=m->logicalY;
    g->leftDown=m->leftButtonDown;g->leftPressed=m->leftButtonPressed;
    g->leftReleased=m->leftButtonReleased;g->rightDown=m->rightButtonDown;
    g->rightPressed=m->rightButtonPressed;g->rightReleased=m->rightButtonReleased;
    g->actionContext=a;
    return GenericButtonsHandleMouse(g,buttons,count);
}
static int32_t LaborGeneric(WindowsAdvisors *a,GenericButton *buttons,int32_t count)
{
    return LaborGenericAt(a,a->panelX,a->panelY,buttons,count);
}
static int32_t GenericTo(WindowsAdvisors *a,int32_t *focus,GenericButton *buttons,
    int32_t count)
{
    const int32_t saved=a->focus;
    const int32_t handled=LaborGeneric(a,buttons,count);
    *focus=a->focus;
    if(focus!=&a->focus) a->focus=saved;
    return handled;
}
/* 0x004EA760: back to the city; the next outcome pass plays the video. */
static void VictoryProceedAction(void *d)
{
    WindowsAdvisors *const a=d;
    *a->currentWindow=WindowCity;a->host->graphics.redrawRequested=1;
}
/* 0x004EA770 with the button parameter D3B198: two (1) or five (2) years. */
static void VictoryContinueAction(void *d)
{
    WindowsAdvisors *const a=d;
    WindowsStartupHost *const h=a->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    WindowsSimulationNewGameCellsContext cells;
    WindowsSimulationNewGameCells(a->simulation,&cells);
    if(cells.outcome==NULL||cells.forceWin==NULL||a->victoryCheated==NULL) {
        AdvisorUnhosted(d,262144u,"0x004EA770 (continue governing)");
        return;
    }
    h->buttonParameter=a->genericInput.selectedPrimaryParameter;
    const VictoryContinueState st={.currentPlayer=saved->view.currentPlayer,
        .players=saved->view.players,
        .buttonParameter=&h->buttonParameter,.forceWin=cells.forceWin,
        .outcome=cells.outcome,.victoryCheated=a->victoryCheated,
        .currentWindow=a->currentWindow,.redrawRequested=&h->graphics.redrawRequested,
        .userData=a,.estimateSalary=RequestEstimateSalary};
    VictoryContinueGoverning(&st);
}

/* The gift buttons of a request message: 0x00D3B186 is the flag word the
   message open 0x004C5BF0 copies from the shown message. */
static void RequestProcess(void *d,ScenarioEvent *event) /* 0x0044E890 */
{WindowsSimulationProcessGift(((WindowsAdvisors *)d)->simulation,event);}
static void RequestClose(void *d) /* 0x004C7F30 */
{MessageDialogCloseLive(&((WindowsAdvisors *)d)->dialogClose);}
static void RequestResources(void *d) /* 0x005596D0 */
{
    const ResourceAvailabilityContext *const r=
        MissionSceneResourceAvailability(((WindowsAdvisors *)d)->scene);
    if(r!=NULL) CityResourceDetermineAvailable(r);
}
static int RequestGift(WindowsAdvisors *a,GiftButtonContext *c)
{
    WindowsCityMessages *const m=WindowsSimulationCityMessages(a->simulation);
    const CityMessageScenarioReset *const records=MissionSceneMessages(a->scene);
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    ScenarioEventManager *const manager=saved->destinations[ChunkEvents];
    if(m==NULL||records==NULL||records->messages==NULL||manager==NULL) {
        AdvisorUnhosted(a,16777216u,"0x0044EE30 (gift buttons)");
        return 0;
    }
    *c=(GiftButtonContext){.manager=manager,
        .dialogFlags=(const uint8_t *)(const void *)&m->phraseCount,
        .shownMessage=(const int32_t *)(const void *)records->shownIndex,
        .messages=records->messages,
        .players=saved->view.players,
        .currentPlayer=(const uint32_t *)(const void *)saved->view.currentPlayer,.userData=a,
        .process=RequestProcess,.closeDialog=RequestClose,
        .determineResources=RequestResources};
    return 1;
}
static void RequestAcceptAction(void *d)
{GiftButtonContext c;if(RequestGift(d,&c))GiftAccept(&c);}
static void RequestRefuseAction(void *d)
{GiftButtonContext c;if(RequestGift(d,&c))GiftRefuse(&c);}
static void RequestLaterAction(void *d)
{GiftButtonContext c;if(RequestGift(d,&c))GiftLater(&c);}

/* 0x004EA7F0: clear the reign extension and open the main menu. */
static void DefeatShowMainMenu(void *d)
{
    WindowsStartupHost *const h=((WindowsAdvisors *)d)->host;
    if(h->openMainMenu!=NULL) h->openMainMenu(h->openMainMenuUser);
}
static void DefeatNewGameAction(void *d)
{
    WindowsAdvisors *const a=d;
    WindowsStartupHost *const h=a->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    uint32_t *const undo=MissionSceneUndo(a->scene)->available; /* 0x00BC9694 */
    if(undo==NULL||h->openMainMenu==NULL) {
        AdvisorUnhosted(d,16777216u,"0x004EA7F0 (defeat new game)");
        return;
    }
    const VictoryContinueState st={.currentPlayer=saved->view.currentPlayer,
        .players=saved->view.players,
        .currentWindow=a->currentWindow,.redrawRequested=&h->graphics.redrawRequested,
        .simulationMode=undo,.userData=a,.showMainMenu=DefeatShowMainMenu};
    h->currentWindowId=*a->currentWindow;
    VictoryExitToMenu(&st);
}
/* 0x004EA830 jumps to the mission replay 0x00418510. */
static void DefeatReplayAction(void *d)
{
    WindowsAdvisors *const a=d;
    WindowsStartupHost *const h=a->host;
    if(h->missionReplay==NULL) {
        AdvisorUnhosted(d,16777216u,"0x00418510 (defeat replay)");
        return;
    }
    h->currentWindowId=*a->currentWindow;
    h->missionReplay(h->missionReplayUser);
}
/* 0x004EA840: one step lower on the current player's goal 0x00EA6018 (at
   most 1), mirrored in 0x00E39080, and back to the city. */
static void DefeatLowerGoalAction(void *d)
{
    WindowsAdvisors *const a=d;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    MenuTableState st={.player=(MenuTablePlayer *)(void *)
        &saved->view.players[*saved->view.currentPlayer].difficultyTableFirst,
        .selectedValue=a->defeatSelectedValue,.currentScreen=*a->currentWindow,
        .redrawRequested=a->host->graphics.redrawRequested};
    MenuTableDecrement(&st);
    a->defeatSelectedValue=st.selectedValue;
    *a->currentWindow=st.currentScreen;
    a->host->graphics.redrawRequested=st.redrawRequested;
}

static void LaborBindInputs(WindowsAdvisors *a)
{
    for(int32_t i=0;i<9;++i) /* 0x005C4AB8: x 40..600, y 77+25i, press, parameter i */
        a->laborRows[i]=(GenericButton){.bounds={40,(int16_t)(77+25*i),600,(int16_t)(99+25*i)},
            .leftAction=LaborRowAction,.rightAction=LaborNoAction,.activated=0,.trigger=GenericButtonTriggerPress,.primaryParameter=i,.secondaryParameter=0};
    a->priorityButtons[0]=(GenericButton){.bounds={180,256,460,281},.leftAction=LaborPriorityAction,
        .rightAction=LaborNoAction,.activated=0,.trigger=GenericButtonTriggerPress,.primaryParameter=0,.secondaryParameter=0}; /* 0x005C4BB8 */
    for(int32_t i=1;i<10;++i)
        a->priorityButtons[i]=(GenericButton){.bounds={(int16_t)(146+32*i),221,
            (int16_t)(173+32*i),248},.leftAction=LaborPriorityAction,.rightAction=LaborNoAction,.activated=0,
            .trigger=GenericButtonTriggerPress,.primaryParameter=i,.secondaryParameter=0};
    const SquareButtonRecord wage[2]={ /* 0x005C8D08 */
        {158,354,18,24,ActionChangeWages,0,0,0,4,1,0},{182,354,16,24,ActionChangeWages,0,0,0,4,0,0}};
    memcpy(a->wageArrows,wage,sizeof wage);
#define ROW(x1,y1,x2,y2,act,p) (GenericButton){.bounds={x1,y1,x2,y2},.leftAction=act,.rightAction=LaborNoAction,.activated=0,    .trigger=GenericButtonTriggerPress,.primaryParameter=p,.secondaryParameter=0}
    static void (*const companyActions[3])(void *)={MilitaryGotoAction,
        MilitaryReturnAction,MilitaryServiceAction};
    for(int16_t i=0;i<6;++i) /* 0x005C4CD0: go to, return, kingdom service per company */
        for(int16_t k=0;k<3;++k)
            a->pageButtons[2][3*i+k]=ROW((int16_t)(440+60*k),(int16_t)(83+44*i),(int16_t)(470+60*k),
                (int16_t)(113+44*i),companyActions[k],i+1);
    a->pageButtons[2][18]=ROW(532,347,612,395,MilitaryPageAction,3);
    a->pageButtons[2][19]=ROW(545,35,620,70,MilitaryEmpireAction,0);
    static void (*const shipActions[3])(void *)={NavyGotoAction,NavyReturnAction,
        NavyServiceAction};
    for(int16_t i=0;i<6;++i) /* 0x005C4F00: go to, return to dock, kingdom service per warship */
        for(int16_t k=0;k<3;++k)
            a->pageButtons[3][3*i+k]=ROW((int16_t)(440+60*k),(int16_t)(83+44*i),(int16_t)(470+60*k),
                (int16_t)(113+44*i),shipActions[k],i+1);
    a->pageButtons[3][18]=ROW(532,347,612,395,MilitaryPageAction,2); /* 0x005C50F8 */
    a->pageButtons[3][19]=ROW(545,35,620,70,MilitaryEmpireAction,0); /* 0x005C5114: 0x0040A550 */
    for(int16_t i=0;i<4;++i) /* 0x005F7650 */
        a->pageButtons[5][i]=ROW((int16_t)(80+120*i),286,(int16_t)(200+120*i),352,RatingsChoiceAction,i+1);
    GenericButton *const pop=a->pageButtons[7]; /* 0x005C5130 */
    pop[0]=ROW(503,61,607,116,PopulationGraphAction,0);
    pop[1]=ROW(503,161,607,216,PopulationGraphAction,1);
    GenericButton *const req=a->pageButtons[4]; /* 0x005C5368 */
    req[0]=ROW(320,353,570,373,requestDonateOpen,0);req[1]=ROW(70,393,570,413,requestSalaryOpen,0);
    req[2]=ROW(320,332,570,352,requestGiftOpen,0);
    a->salaryButtons[0]=ROW(240,395,400,415,salaryBackAction,0); /* 0x005C5468 */
    for(int16_t i=0;i<11;++i)
        a->salaryButtons[1+i]=ROW(144,(int16_t)(85+20*i),432,(int16_t)(105+20*i),salarySetAction,i);
    a->donateButtons[0]=ROW(336,283,496,303,dialogBackAction,0); /* 0x005C55B8 */
    a->donateButtons[1]=ROW(144,283,304,303,donateAction,0);
    for(int16_t i=0;i<5;++i)
        a->donateButtons[2+i]=ROW((int16_t)(128+80*i),216,(int16_t)(192+80*i),236,donateAmountAction,i);
    const SquareButtonRecord donateSq[2]={ /* 0x005C8D68 */
        {240,242,18,24,ActionDonationStep,0,0,0,4,1,0},{264,242,16,24,ActionDonationStep,0,0,0,4,0,0}};
    memcpy(a->donateArrows,donateSq,sizeof donateSq);
    a->burialButtons[0]=ROW(328,213,528,233,BurialAllAction,1); /* 0x005C5710 */
    a->burialButtons[1]=ROW(128,336,368,356,BurialSendAction,0);
    a->burialButtons[2]=ROW(400,336,560,356,BurialBackAction,0);
    /* 0x005C65D0, read from the pinned EXE: proceed (released), then
       continue governing two and five years (pressed). */
    a->victoryButtons[0]=ROW(32,112,416,132,VictoryProceedAction,0);
    a->victoryButtons[0].trigger=GenericButtonTriggerRelease;
    a->victoryButtons[1]=ROW(32,144,416,164,VictoryContinueAction,1);
    a->victoryButtons[2]=ROW(32,176,416,196,VictoryContinueAction,2);
    /* 0x005C6628..0x005C66D3, read from the pinned EXE: 0x004EA7F0 new game,
       0x004EA830 replay and 0x004EA840 lower the goal, all pressed. */
    a->defeatButtons[0][0]=ROW(64,208,480,228,DefeatNewGameAction,0);
    a->defeatButtons[1][0]=ROW(64,208,208,228,DefeatNewGameAction,0);
    a->defeatButtons[1][1]=ROW(352,208,496,228,DefeatReplayAction,0);
    a->defeatButtons[2][0]=ROW(32,208,176,228,DefeatLowerGoalAction,0);
    a->defeatButtons[2][1]=ROW(208,208,352,228,DefeatNewGameAction,0);
    a->defeatButtons[2][2]=ROW(384,208,528,228,DefeatReplayAction,0);
    /* 0x005E02C0..0x005E0313, read from the pinned EXE: the gift buttons
       0x0044EEA0, 0x0044EEF0 and 0x0044EE30, pressed. */
    a->dialogRequest[0]=ROW(38,280,168,305,RequestRefuseAction,0);
    a->dialogRequest[1]=ROW(172,280,302,305,RequestLaterAction,0);
    a->dialogRequest[2]=ROW(306,280,436,305,RequestAcceptAction,0);
    const SquareButtonRecord burialSq[2]={ /* 0x005C5768: more, less */
        {0,0,16,24,ActionBurialGoodsIncrease,0,0,0,4,0,1},{0,24,18,24,ActionBurialGoodsDecrease,0,0,0,4,1,1}};
    memcpy(a->burialArrows,burialSq,sizeof burialSq);
    for(int16_t i=0;i<3;++i) /* 0x005C5680 */
        a->giftButtons[i]=ROW(208,(int16_t)(213+20*i),528,(int16_t)(233+20*i),giftSelectAction,i+1);
    a->giftButtons[3]=ROW(128,336,368,356,giftSendAction,0);
    a->giftButtons[4]=ROW(400,336,560,356,dialogBackAction,0);
    for(int16_t i=0;i<5;++i) req[3+i]=ROW(38,(int16_t)(96+42*i),598,(int16_t)(136+42*i),RequestAction,i);
    a->pageButtons[11][0]=ROW(102,348,402,368,ReligionFestivalAction,0); /* 0x005C5168 */
    for(int16_t i=0;i<5;++i) /* 0x005C51A8 */
        a->festivalRows[i]=ROW((int16_t)(70+100*i),96,(int16_t)(150+100*i),186,FestivalGodAction,i);
    for(int16_t i=0;i<3;++i)
        a->festivalRows[5+i]=ROW(102,(int16_t)(216+30*i),532,(int16_t)(242+30*i),FestivalSizeAction,i+1);
    for(int16_t i=0;i<5;++i) /* 0x005C59E8 */
        a->religionGods[i]=ROW(40,(int16_t)(67+40*i),568,(int16_t)(106+40*i),ReligionGodAction,i);
    for(int16_t i=0;i<12;++i) /* 0x005C5878 */
        a->pageButtons[13][i]=ROW(60,(int16_t)(66+20*i),588,(int16_t)(86+20*i),SummaryRowAction,i);
    for(int16_t i=0;i<5;++i) /* 0x005C5798 */
        a->pageButtons[14][i]=ROW(38,(int16_t)(58+42*i),598,(int16_t)(100+42*i),MonumentSendAction,i);
    for(int16_t i=0;i<3;++i)
        a->pageButtons[14][5+i]=ROW(38,(int16_t)(278+42*i),598,(int16_t)(320+42*i),MonumentGotoAction,i);
    a->resourceRows[0]=ROW(400,398,600,421,ResourceFilterAction,1); /* 0x006032E8 */
    a->resourceRows[1]=ROW(150,398,350,421,ResourceBackAction,1);
    a->resourceRows[2]=ROW(506,0,606,0,LaborNoAction,0);
    for(int16_t i=0;i<15;++i)
        a->resourceRows[3+i]=ROW(26,(int16_t)(56+22*i),506,(int16_t)(76+22*i),ResourceSelectAction,i);
    a->tradeRows[0]=ROW(98,250,530,280,settingsIndustryAction,0);   /* 0x006034E0 */
    a->tradeRows[1]=ROW(26,212,317,242,settingsImportAction,0);     /* 0x00603520 */
    a->tradeRows[2]=ROW(321,212,612,242,settingsExportAction,0);    /* 0x00603540 */
    a->tradeRows[3]=ROW(98,288,530,338,settingsStockpileAction,0);  /* 0x00603560 */
    const SquareButtonRecord tradeSq[2][2]={ /* 0x006035B0 import, 0x00603580 export */
        {{266,215,18,24,SettingsArrow,0,0,0,4,1,0},{290,215,16,24,SettingsArrow,0,0,0,4,0,0}},
        {{561,215,18,24,SettingsArrow,0,0,0,4,1,0},{585,215,16,24,SettingsArrow,0,0,0,4,0,0}}};
    memcpy(a->tradeArrows,tradeSq,sizeof tradeSq);
#undef ROW
    a->laborActions=(LaborActionOperations){a,LaborEstimateWages,LaborFinanceTotals,
        LaborFinanceTribute,LaborAllocate,LaborRebuild,LaborAssign,LaborNoAction};
}

WindowsAdvisors *WindowsAdvisorsCreate(WindowsStartupHost *h,
    MissionScene *scene,WindowsSimulation *simulation,uint8_t *currentWindow)
{
    if(h==NULL||scene==NULL||simulation==NULL||currentWindow==NULL) return NULL;
    WindowsCityMessages *const messages=WindowsSimulationCityMessages(simulation);
    if(messages==NULL) return NULL;
    WindowsAdvisors *const a=calloc(1,sizeof *a);
    if(a==NULL) return NULL;
    const SavedSceneStorage *const saved=MissionSceneStorage(scene);
    a->host=h;a->scene=scene;a->simulation=simulation;a->currentWindow=currentWindow;
    memcpy(a->tabs,nativeTabs,sizeof a->tabs);
    WindowsNativeCellRegister(0x005F8320u,a->tabs,(uint32_t)sizeof a->tabs,"advisors.tabs");
    memcpy(a->help,nativeHelp,sizeof a->help);
    memcpy(a->festivalButtons,nativeFestivalButtons,sizeof a->festivalButtons);
    memcpy(a->holdFestivalButtons,nativeHoldFestivalButtons,sizeof a->holdFestivalButtons);
    memcpy(a->holdFestivalRows,a->festivalRows,sizeof a->holdFestivalRows);
    memcpy(a->worldButtons,nativeWorldMapButtons,sizeof a->worldButtons);
    memcpy(a->tradeOpenedButtons,nativeTradeOpenedButtons,sizeof a->tradeOpenedButtons);
    a->worldOpenRoute=(GenericButton){.bounds={50,68,450,91},.leftAction=WorldOpenRouteAction,
        .rightAction=LaborNoAction,.activated=0,.trigger=GenericButtonTriggerPress,.primaryParameter=0,.secondaryParameter=0}; /* 0x005C3DA0 */
    a->worldSelectedRoute=-1; /* 0x005D2E88 */
    a->worldEditorRoute=1; /* 0x005D2A30 */
    memcpy(a->popupButtons,nativePopupButtons,sizeof a->popupButtons);
    memcpy(a->tradeImages,nativeTradeImages,sizeof a->tradeImages);
    for(int32_t i=0;i<13;++i) {
        const uint32_t r[9]={0,i==0?0x001b0012u:0x001b001bu,i==0?0x01930004u:0x01770004u,
            adviceImageOffsets[i],i==0?ActionBuildingHelp:ActionShowAdvisor,ActionNone,1,i==0?1u:(uint32_t)i,0};
        memcpy(&a->adviceButtons[i],r,sizeof r);
    }
    memcpy(&a->resourceUp,nativeResourceUp,sizeof a->resourceUp);
    memcpy(&a->resourceDown,nativeResourceDown,sizeof a->resourceDown);
    LaborBindInputs(a);
    a->initializeBound=WindowsSimulationBindAdvisors(simulation,&a->initialize);
    WindowsSimulationSetTombImages(simulation,BurialTombImages,a);
    {
        char flag[4];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_ADVISORS",flag,sizeof flag);
        a->diagnosticOverride=(uint32_t)(n>0&&n<sizeof flag&&flag[0]=='1');
    }
    a->open=(AdvisorOpenContext){
        .tutorialOverride=a->diagnosticOverride?&a->diagnosticOverride:
            (const uint32_t *)(const void *)&h->settings.isCustomScenario,
        .requestedAdvisor=(const uint32_t *)(const void *)&h->buttonParameter,
        .tutorialAdvisors=saved->destinations[ChunkMenuFlags],
        .currentWindow=currentWindow,.redraw=&h->graphics.redrawRequested,
        .activeAdvisor=&a->currentAdvisor,
        .savedAdvisor=(uint32_t *)(void *)&h->settings.lastAdvisor, /* E38EA4 */
        .animationStep=(uint32_t *)(void *)&a->openTicks,
        .players=saved->view.players,
        .initialize=&a->initialize,.closeDialog=NULL,.warnings=&messages->warnings};
    sharedPopup=&a->popup;
    return a;
}

void WindowsAdvisorsBindRuntimeCells(WindowsAdvisors *a,
    const uint8_t *animationDue,ImageDrawState *imageState,SpriteClipState *imageClip)
{
    if(a!=NULL) {a->animationDue=animationDue;a->imageState=imageState;a->imageClip=imageClip;}
}
void WindowsAdvisorsBindMessageBox(WindowsAdvisors *a,
    MessageBoxModalState *state,const MessageBoxModalOperations *operations)
{
    if(a!=NULL) {a->messageBox=state;a->messageBoxOperations=operations;}
}
/* 0x00E38E68 for the empire button's 640x480 box, once the box is bound. */
static const int32_t *EditorRouteDisplayMode(WindowsAdvisors *a)
{
    return a->messageBox!=NULL?&a->host->settings.displayMode:&a->worldEditorZero;
}
void WindowsAdvisorsBindMessageVideo(WindowsAdvisors *a,
    SmackerWindowVideoState *video,const SmackerWindowVideoStopOperations *stop,
    int32_t (*start)(void *,const char *,int32_t,int32_t,int32_t,int32_t),void *startUser)
{
    if(a!=NULL) {a->dialogVideo=video;a->dialogVideoStop=stop;
        a->dialogVideoStart=start;a->dialogVideoUser=startUser;}
}
void WindowsAdvisorsBindVictoryCheated(WindowsAdvisors *a,uint8_t *cheated)
{
    if(a!=NULL) a->victoryCheated=cheated; /* 0x00E38DD7 */
}
void WindowsAdvisorsDestroy(WindowsAdvisors *a)
{
    if(a!=NULL&&sharedPopup==&a->popup) sharedPopup=NULL;
    free(a);
}

void WindowsAdvisorsOpen(void *data)
{
    WindowsAdvisors *const a=data;
    if(a==NULL) return;
    /* The simulation binds its owners on its first ticks; bind on each open. */
    a->initializeBound=WindowsSimulationBindAdvisors(a->simulation,&a->initialize);
    /* 0x0040A0E0 posts the not-available warning before it initializes the
       advisor, so that branch needs no initialize owners. */
    const int32_t warningOnly=a->open.tutorialAdvisors!=NULL&&
        *a->open.tutorialOverride==0&&*a->open.requestedAdvisor<15u&&
        a->open.tutorialAdvisors[*a->open.requestedAdvisor]==0;
    if((!a->initializeBound&&!warningOnly)||a->open.tutorialAdvisors==NULL) {
        WindowsDiagnosticLog("LostTomb: advisor window skipped (advisor initialize owners unbound)\n");
        return;
    }
    /* 0x0040A0E0 opens the advisor directly from window 5; only the
       not-available branch closes the message dialog first. */
    if(warningOnly&&*a->currentWindow==WindowMessageDialog&&
        a->open.closeDialog==NULL) return;
    (void)AdvisorsShowChecked(&a->open);
    if(*a->currentWindow!=WindowAdvisors) {
        char line[160];
        (void)snprintf(line,sizeof line,"LostTomb: advisor %d not available (menu flags",
            (int)a->host->buttonParameter);
        for(int32_t i=1;i<15;++i) {
            const size_t used=strlen(line);
            (void)snprintf(line+used,sizeof line-used," %u",(unsigned)a->open.tutorialAdvisors[i]);
        }
        (void)snprintf(line+strlen(line),sizeof line-strlen(line),")\n");
        WindowsDiagnosticLog(line);
    }
}

const AdvisorOpenContext *WindowsAdvisorsHotkeyContext(
    WindowsAdvisors *a)
{
    if(a==NULL) return NULL;
    a->initializeBound=WindowsSimulationBindAdvisors(a->simulation,&a->initialize);
    if(!a->initializeBound||a->open.tutorialAdvisors==NULL) return NULL;
    return &a->open;
}

/* Native 0x0040B4E0. */
static void HostTabAction(WindowsAdvisors *a,uint32_t advisor)
{
    WindowsStartupHost *const h=a->host;
    if(advisor==AdvisorNone) {
        *a->currentWindow=WindowCity;h->graphics.redrawRequested=1;
        return;
    }
    if(*a->open.tutorialOverride!=0||a->open.tutorialAdvisors[advisor]!=0) {
        a->currentAdvisor=advisor;
        h->settings.lastAdvisor=(int32_t)advisor;
        h->graphics.redrawRequested=1;
    }
}
/* 0x004C5BF0 over the city message queue's dialog, as the world map help. */
static void AdvisorOpenMessage(void *data,int32_t message,int32_t background,int32_t templated)
{
    WindowsAdvisors *const a=data;
    const CityMessageQueueContext *const q=WindowsSimulationMessageQueue(a->simulation);
    if(q==NULL||q->dialog==NULL||q->layouts==NULL) {
        AdvisorUnhosted(a,1u<<25,"0x004C5BF0 (advisor help message, queue unbound)");
        return;
    }
    MessageDialogOpenState dialog=*q->dialog;
    a->host->currentWindowId=*a->currentWindow;
    MessageDialogShow(&dialog,message,(uint32_t)background,(uint8_t)templated);
    *a->currentWindow=a->host->currentWindowId;
}
/* Pinned 0x00576148: the help message of advisors 0..14. */
static const int32_t advisorHelpTopics[15]={0,20,21,21,22,23,24,25,26,27,28,29,30,31,373};
/* The help buttons 0x00407290 (advisor page) and 0x00559DE0 (resource settings). */
static void AdvisorHelp(WindowsAdvisors *a,void (*owner)(SmallButtonState *))
{
    SmallButtonState s;
    memset(&s,0,sizeof s);
    s.currentWindow=*a->currentWindow;
    s.redrawRequested=a->host->graphics.redrawRequested;
    s.activeAdvisor=(int32_t)a->currentAdvisor; /* 0x00605A44 */
    s.advisorHelpTopics=advisorHelpTopics;
    s.buttonParameter=(uint32_t)a->host->buttonParameter;
    s.openMessage=AdvisorOpenMessage;s.userData=a;
    owner(&s);
    a->host->graphics.redrawRequested=s.redrawRequested;
}
static int32_t BindMessageDialog(WindowsAdvisors *a);
static void ControlsDispatch(void *data,uint32_t action);
static void Dispatch(void *data,uint32_t action)
{
    WindowsAdvisors *const a=data;
    if(action==TabAction) {
        a->host->buttonParameter=(int32_t)a->input.primaryParameter;
        HostTabAction(a,a->input.primaryParameter);
    } else if(action==FestivalBack||action==FestivalHold) {
        a->host->buttonParameter=(int32_t)a->input.primaryParameter; /* D3B198 */
        a->host->buttonSecondaryParameter=(int32_t)a->input.secondaryParameter; /* D3B194 */
        const FestivalDialogContext c=FestivalContext(a);
        if(action==FestivalBack) FestivalBackAction(&c);
        else {
            const int32_t size=((const CityRecord *)(const void *)c.player)->festivalSizeChoice;
            if(size==3) AdvisorUnhosted(a,8192u,"0x0045B4D0 (grand festival beer withdrawal)");
            FestivalHoldAction(&c);
        }
    } else if(action==SettingsBack) {
        *a->currentWindow=WindowAdvisors;a->host->graphics.redrawRequested=1; /* 0x00559E00 */
    } else if(action==WorldMapHelp) {
        HostWorldMapHelp(a);
    } else if(action==WorldMapExit) {
        WorldMapHide(a);
    } else if(action==TradeOpenedMap) { /* 0x00409530 */
        *a->currentWindow=WindowWorldMap;a->host->graphics.redrawRequested=1;
    } else if(action==SettingsHelp) {
        AdvisorHelp(a,SmallButtonResourceSettingsHelp); /* 0x00559DE0 */
    } else if(action==AdviceOpen) {
        a->host->buttonParameter=(int32_t)a->input.primaryParameter; /* D3B198 */
        WindowsAdvisorsOpen(a);
    } else if(action==AdviceHelp) {
        /* 0x004E2360: the dialog close 0x004C7F30, then help page 10. */
        if(BindMessageDialog(a)) ControlsDispatch(a,AdviceHelp);
        else AdvisorUnhosted(a,32768u,"0x004E2360 (advice message help)");
    } else if(action==FestivalHelp) {
        AdvisorHelp(a,SmallButtonShowMessage29); /* 0x0040AAC0 */
    } else if(action==HelpAction) {
        AdvisorHelp(a,SmallButtonAdvisorHelp); /* 0x00407290 */
    }
}

static void BindDraw(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const int32_t *const groups=(const int32_t *)(const void *)&h->spriteTags[0].imageIndex;
    a->globals=(WindowGlobals){.originX=&h->graphics.uiOriginX,
        .originY=&h->graphics.uiOriginY,.screenWidth=&h->graphics.screenWidth,
        .screenHeight=&h->graphics.screenHeight,.focus=&a->focus,
        .panelX=&a->panelX,.panelY=&a->panelY,.panelWidth=&a->panelWidth,
        .panelHeight=&a->panelHeight,.openTicks=&a->openTicks,
        .textWidth=h->textInput.drawing.cursorX,
        .fonts=(const int32_t *)(const void *)&h->spriteTags[635].imageIndex, /* F56F8C */
        .redrawRequest=&h->graphics.redrawRequested};
    /* Sprite groups: base F55BB4, stride 8 bytes (two DWORDs). */
#define GROUP(group) (groups+(group)*2)
    a->frame=(AdvisorFrameContext){.g=&a->globals,.o=&a->draw,
        .viewX=&a->viewX,.viewWidth=&a->viewWidth,.viewY=&a->viewY,
        .viewHeight=&a->viewHeight,.backgroundImage=GROUP(ImageGroupSettingsBackground),
        .buttonBarImage=GROUP(ImageGroupAdvisorTabs),.buttonHighlightImage=GROUP(ImageGroupAdvisorTabHighlight),
        .buttons=a->tabs,.advisorAvailable=a->diagnosticOverride?diagnosticAvailable:
            a->open.tutorialAdvisors,
        .currentAdvisor=(const int32_t *)(const void *)&a->currentAdvisor,.userData=a};
    a->frame.drawLabor=DrawLabor;
    a->frame.drawMilitary=DrawMilitary;
    a->frame.drawNavy=DrawNavy;
    a->frame.drawRequest=DrawRequest;
    a->frame.drawFinance=DrawFinance;
    a->frame.drawHealth=DrawHealth;
    a->frame.drawEducation=DrawEducation;
    a->frame.drawEntertainment=DrawEntertainment;
    a->frame.drawPopulation=DrawPopulation;
    a->frame.drawRatings=DrawRatings;
    a->frame.drawResources=DrawResources;
    a->frame.drawReligion=DrawReligion;
    a->frame.drawSummary=DrawSummary;
    a->frame.drawMonuments=DrawMonuments;
    a->labor=(LaborAdvisorContext){.g=&a->globals,.o=&a->draw,
        .players=saved->view.players,
        .currentPlayer=(const uint32_t *)(const void *)saved->view.currentPlayer,
        .portraitImage=GROUP(ImageGroupAdvisorPortraits),.priorityImage=GROUP(ImageGroupLaborPriority),
        .selectedCategory=&a->laborCategory,.keyboardFocus=a->currentWindow,
        .priorityLimit=&a->priorityLimit,.spaceText=suffixSpace,
        .percentCloseText=suffixPercent,.spaceCloseText=suffixParen,.debenText=suffixDebens,
        .wageBonus=LaborWageBonus,.userData=a};
    a->finance=(FinanceAdvisorLive){.g=a->globals,.draw=&a->draw,
        .players=saved->view.players,
        .currentPlayer=saved->view.currentPlayer,
        .taxRate=&saved->view.metadata->debtInterestRate,
        .advisorImageBase=GROUP(ImageGroupAdvisorPortraits),.percentText=percentText,
        .debenShortText=debenShortText,.spaceText=suffixSpace,.userData=a,
        .buildingGroupIndex=FinanceGroupIndex,.amount=MilitaryAmount,
        .separator=FinanceSeparator};
    {
        /* 70573C: the active building counts (705AF0 holds the totals). */
        const CityBuildingCounts *const counts=MissionSceneCounts(a->scene);
        a->health=(HealthReligionAdvisorLive){.draw=&a->draw,.g=a->globals,
            .imageBase=GROUP(ImageGroupAdvisorPortraits),
            .serviceCounts=counts!=NULL?(const int32_t *)(const void *)counts->active:NULL,
            .coverage=MissionSceneVenueCoverage(a->scene), /* 78D5F0 */
            .currentPlayer=(const uint32_t *)(const void *)saved->view.currentPlayer,
            .players=saved->view.players,
            .textHeight=h->textInput.drawing.cursorY, /* E20774 */
            .suffix=suffixSpace,.user=a,.numberCentered=AdvisorNumberCentered,
            .multiline=MilitaryMultiline};
        /* 7848E2 god flags and 784DB0 temple complex flags of the scenario metadata. */
        const int16_t *const gods=MissionSceneGodsEnabled(a->scene);
        const ScenarioMetadata *const metadata=
            saved->view.metadata;
        a->health.godEnabled=gods;
        a->health.templeEnabled=gods!=NULL?(const int16_t *)(const void *)metadata->templeComplexes:NULL;
        a->health.godButtons=(const GenericButton *)(const void *)nativeGodButtons;
        a->health.buildingCounts=counts!=NULL?(const int32_t *)(const void *)counts->total:NULL;
        a->health.religionMode=&a->religionMode;
        a->health.wrathBoltImage=GROUP(ImageGroupWrathBolt);a->health.happyAnkhImage=GROUP(ImageGroupHappyAnkh);
        a->health.selectAngriest=ReligionSelectAngriest;a->health.religionFooter=ReligionFooter;
        a->festival=(AdvisorFestivalLive){.window=&a->globals,.draw=&a->draw,
            .players=saved->view.players,
            .currentPlayer=saved->view.currentPlayer,
            .month=saved->destinations[ChunkMonth],
            .festivalImage=GROUP(ImageGroupFestivalGraph),.spaceText=suffixSpace};
        a->festivalBorder=(AdditionalBorderBindings){
            .players=saved->view.players,
            .currentPlayer=saved->view.currentPlayer,.flag=&a->focus,
            .redrawCount=&a->openTicks,.xB=&a->panelX,.yB=&a->panelY,
            .originX=a->globals.originX,.originY=a->globals.originY};
        a->religionBound=gods!=NULL&&counts!=NULL&&a->festival.month!=NULL&&
            WindowsCityUiBindFestival(h,&a->festival,&a->festivalBorder);
    }
    a->coverage=(CoverageAdvisorLive){.originX=a->globals.originX,
        .originY=a->globals.originY,.animation=a->globals.openTicks,
        .left=a->globals.panelX,.top=a->globals.panelY,.width=a->globals.panelWidth,
        .height=a->globals.panelHeight,.imageBase=GROUP(ImageGroupAdvisorPortraits),
        .titleFont=a->globals.fonts+FontTitle,.normalFont=a->globals.fonts,
        .smallFont=a->globals.fonts+FontHeading, /* F56FB4, F56F8C, F56F9C */
        .textWidth=a->globals.textWidth,.serviceCounts=a->health.serviceCounts,
        .coverage=a->health.coverage,.currentPlayer=a->health.currentPlayer,
        .players=a->health.players,.suffix=suffixSpace,
        .updateEntertainment=CoverageDone,.calculateCulture=CoverageCultureDone};
    a->coverageBound=WindowsCityUiBindCoverageAdvisor(h,&a->coverage);
    {
        const ScenarioMetadata *const scenario=saved->view.metadata;
        a->ratings=(RatingsAdvisorLive){.g=&a->globals,.o=&a->draw,
            .players=saved->view.players,
            .currentPlayer=(const int32_t *)(const void *)saved->view.currentPlayer,
            .portraitImage=GROUP(ImageGroupAdvisorPortraits),.backgroundImage=GROUP(ImageGroupAdvisorBackground),
            .goals=scenario->ratingGoals,.goalEnabled=scenario->ratingGoalEnabled,
            .populationEnabled=&scenario->populationGoalEnabled,
            .populationGoal=&scenario->populationGoal,.scenarioMode=&scenario->kingdomFixed,
            .houseGoal=&scenario->houseGoal,.houseLevel=&scenario->houseLevel,
            .houseCount=a->initialize.winHouseCount, /* EADB28 */
            .suffixGeneral=suffixSpace,.suffixCentered=suffixDollar,.suffixGoal="",.user=a,
            .spriteGroups=(const SpriteGroupRecord *)(const void *)h->spriteTags,
            .storedAmounts=scenario->monumentStoredAmounts,
            .requiredAmounts=scenario->monumentRequiredAmounts,
            .numberCentered=AdvisorNumberCentered,.multiline=MilitaryMultiline};
        a->ratingsBound=a->ratings.houseCount!=NULL&&
            WindowsCityUiBindRatingsAdvisor(h,&a->ratings,&a->ratingTabs,
                &a->ratingColumns);
    }
    {
        InfoIndustryLiveContext ignoredIndustry;
        MapHouseWaterContext ignoredWater;
        const CityRecord *const players=saved->view.players;
        MissionSceneBindInfoIndustryWorld(a->scene,&ignoredIndustry,
            &a->populationFood,&ignoredWater);
        /* EA3E30, EA3E34 and EA3EFC are all fields in the live 49D8 player
           bank. The separate history ring starts at player+3C. */
        a->graphs=(AdvisorGraphsLive){.players=players,
            .player=(const int32_t *)(const void *)saved->view.currentPlayer,
            .scale=&a->graphScale,.shift=&a->graphShift,.clipBottom=&a->graphClipBottom,
            .screenHeight=a->globals.screenHeight,.originX=a->globals.originX,
            .originY=a->globals.originY,.imageBase=GROUP(ImageGroupProblemIcons),
            .fontId=a->globals.fonts-2,.suffix=suffixSpace}; /* F56F84, suffix 57C048 */
        a->populationHistories[0]=&saved->view.players[0].populationHistory;
        a->populationHistories[1]=&saved->view.players[1].populationHistory;
        a->graphCalendar=(PopulationGraphContext){
            saved->view.players,
            (const uint32_t *)(const void *)saved->view.currentPlayer,
            &saved->view.metadata->startYear,
            saved->destinations[ChunkYear],
            saved->destinations[ChunkMonth],
            &a->graphDates};
        a->populationHistory=(HistoryGraphLive){.graph=&a->graphs,
            .calendar=&a->graphCalendar,
            .histories=a->populationHistories,.textWidth=a->globals.textWidth,
            .user=a,.year=PopulationYear};
        a->population=(PopulationAdvisorLive){.g=&a->globals,.draw=&a->draw,
            .mode=saved->destinations[ChunkGraphMode],.portrait=GROUP(ImageGroupAdvisorPortraits),
            .graphBackground=GROUP(ImageGroupFestivalGraph),.bullet=GROUP(ImageGroupAdvisorBullet),
            .currentPlayer=(const int32_t *)(const void *)saved->view.currentPlayer,
            .players=players,.scenarioNoFood=(const int32_t *)(const void *)&saved->view.metadata->kingdomSuppliesGrain,.suffix=suffixSpace,
            .graphAge=PopulationGraphHistory,.graphCensus=PopulationGraphAge,
            .graphHistory=PopulationGraphCensus,.foodSupply=PopulationFoodSupply,
            .amount=MilitaryAmount,.multiline=MilitaryMultiline,.divideFault=PopulationDivideFault,.user=a};
        a->populationBound=a->population.scenarioNoFood!=NULL&&a->population.mode!=NULL&&
            WindowsCityUiBindAdvisorGraphs(h,&a->graphs,&a->graphNumber);
        /* The large graphs clip their bar images by the shared image clip
           bottom 0x00D3B550, which the image draw reads; a private cell left
           the bars unclipped below the graph frame. */
        if(a->graphs.drawing!=NULL&&a->graphs.drawing->clip!=NULL)
            a->graphs.clipBottom=&a->graphs.drawing->clip->clipYMax;
    }
    a->requests=(RequestListOperations){.userData=a,.next=RequestNext,
        .isEnabled=RequestEnabled};
    {
        const EmpireRoute *const routes=saved->destinations[ChunkEmpireRoutes];
        a->military=(MilitaryAdvisorContext){.g=&a->globals,.o=&a->draw,
            .requests=&a->requests,.routes=routes,
            .players=saved->view.players,
            .currentPlayer=(const uint32_t *)(const void *)saved->view.currentPlayer,
            .formations=saved->destinations[ChunkFormations],
            .formationCount=&a->formationCount,.portraitImage=GROUP(ImageGroupAdvisorPortraits),
            .bulletImage=GROUP(ImageGroupAdvisorBullet),.standardImage=GROUP(ImageGroupLegionStandard),
            .shipStandardImage=GROUP(ImageGroupShipStandard),.buttonImage=GROUP(ImageGroupLegionButtons),
            .moraleImage=GROUP(ImageGroupLegionMorale),.footerImage=GROUP(ImageGroupMilitaryFooter),
            .spaceText=suffixSpace,.returnRect=militaryReturnRect,
            .recallRect=militaryRecallRect,.recallShown=&a->recallShown,
            .walkers=saved->view.walkers,
            .buildings=saved->view.buildings,
            .shipCount=&a->shipCount,.shipImage=GROUP(ImageGroupMilitaryShips),
            .waterX=MissionSceneSurface(a->scene)->areaX, /* D3B4E4 */
            .waterY=MissionSceneSurface(a->scene)->areaY, /* D3B4E0 */
            .navyReturnRect=militaryReturnRect,.navyRecallRect=militaryRecallRect,
            .nthShip=NavyNthShip,.crewText=NavyCrewText,.hullText=NavyHullText,
            .waterTileNextTo=NavyWaterTileNextTo,.userData=a,
            .activeFormationCount=MilitaryActiveCount,
            .nthActiveFormation=MilitaryNthActive,.formationOnShip=MilitaryOnShip,
            .invasionRunning=MilitaryInvasionRunning,.amount=MilitaryAmount,
            .multiline=MilitaryMultiline};
    }
    {
        const EmpireRoute *const routes=saved->destinations[ChunkEmpireRoutes];
        a->request=(RequestAdvisorLive){.g=a->globals,.draw=&a->draw,
            .players=saved->view.players,
            .currentPlayer=saved->view.currentPlayer,
            .routes=routes,
            .cities=saved->view.empireCities,
            .alternateCityNames=&h->settings.classicalNames, /* E39088 */
            .advisorImageBase=GROUP(ImageGroupAdvisorPortraits),.routeImageBase=GROUP(ImageGroupTradeRouteIcons),
            .resourceImageBase=GROUP(ImageGroupResources),.numberSuffix=suffixSpace,.user=a,
            .updateGiftCosts=RequestGiftCosts,.nextRequest=RequestNext,
            .enabled=RequestEnabled,.routeCity=RequestRouteCity,
            .monthsUntilDue=HostRequestMonthsUntilDue,.monthsLeft=RequestMonthsLeft,
            .playerName=RequestPlayerName,.drawName=RequestDrawName,
            .amount=MilitaryAmount,.multiline=MilitaryMultiline};
        /* 0x00524840 reads the current player's title (+0x444C), savings (+0x4450),
           the debens lost to theft this year (+0x4784), the mansion flag (+0x499C)
           and the salary rank and amount (+0x2C9C/+0x2C98). */
        const CityRecord *const p=&saved->view.players[*saved->view.currentPlayer];
        a->politicalView=(PoliticalPlayerView){
            .title=&p->initialRank,
            .savings=&p->personalSavings,
            .festivalEventsCurrentYear=(const int32_t *)(const void *)&p->festivalEventsCurrentYear,
            .mansionPlaced=(const int32_t *)(const void *)&p->mansionPlaced,
            .rankClamped=&p->rankClamped,
            .salary=&p->salary};
        a->politicalPlayer=0;
        a->political=(PoliticalPanelLive){.mode=&a->openTicks, /* F53F48 */
            .player=&a->politicalPlayer,.x=&a->panelX,.y=&a->panelY,
            .originX=a->globals.originX,.originY=a->globals.originY,.focus=&a->focus,
            .titleFont=GROUP(ImageGroupFontHeading),.bodyFont=a->globals.fonts+FontHeading,
            .textWidth=a->globals.textWidth,.playerViews=&a->politicalView,
            .savingsSuffix=suffixDebens,.emptySuffix=suffixSpace,.user=a, /* 5E03EC, 57C048 */
            .inner=PoliticalInner,.language=PoliticalText,.centered=PoliticalCentered,
            .number=PoliticalNumber,.border=PoliticalBorder,.available=PoliticalAvailable};
    }
    {
        const ResourceAvailabilityContext *const r=
            MissionSceneResourceAvailability(a->scene);
        a->resourcePanel=(PanelExtensions){.originX=a->globals.originX,
            .originY=a->globals.originY,.panelX=&a->panelX,.panelY=&a->panelY,
            .focused=&a->focus,.fontNormal=a->globals.fonts,
            .fontTitle=a->globals.fonts+FontTitle,.textWidth=a->globals.textWidth,
            .fontAlt=a->globals.fonts+FontAlternate,.fontWhite=a->globals.fonts+FontHeading,
            .fontSelected=a->globals.fonts+FontHighlight,.iconBase=GROUP(ImageGroupResources),
            .numberDraw=&a->graphNumber,.numberScratch=a->graphs.scratch,
            .amountSuffix="",.numberSuffix=suffixSpace,.rateSuffix=suffixDebens,
            .moneySuffix=moneySuffixText,.rateValues=salaryRates,
            .currentPlayer=saved->view.currentPlayer,
            .players=saved->view.players};
        a->resourcePage=(WindowExtensionsLive){.availability=r,
            .animation=&a->openTicks,.panelX=&a->panelX,.panelY=&a->panelY,
            .panelWidth=&a->panelWidth,.panelHeight=&a->panelHeight,
            .resourceIconBase=GROUP(ImageGroupAdvisorPortraits),.name=(const uint8_t *)h->settings.playerName};
        a->resourceScroll=(PlayerListScroll){.input={.count=r->resourceCount,
            .originX=&a->panelX,.originY=&a->panelY},
            .currentPlayer=saved->view.currentPlayer,
            .players=saved->view.players,
            .imageBase=GROUP(ImageGroupPanelButton)};
        a->resourceList=(ResourceListLive){.g=&a->globals,.draw=&a->draw,
            .players=saved->view.players,
            .currentPlayer=saved->view.currentPlayer,.resourceCount=r->resourceCount,
            .resourceIds=r->resources,.resourceImageBase=GROUP(ImageGroupResources),
            .prices=saved->destinations[ChunkResourcePrices],
            .luxuryMarkerTop=&a->luxuryMarkerTop,.luxuryMarkerBottom=&a->luxuryMarkerBottom,
            .up=&a->resourceUp,.down=&a->resourceDown,.cities=r->supply->cities,
            .limits=r->supply->routeLimits,.luxury=&a->luxury,.numberSuffix=suffixSpace};
        a->tradeSupply=r->supply;
        a->resourceSettings=(ResourceSettingsLive){.g=a->globals,.draw=&a->draw,
            .players=saved->view.players,
            .currentPlayer=saved->view.currentPlayer,.resource=&a->settingsResource,
            .resourceImageBase=GROUP(ImageGroupResources),
            .industryTotal=saved->destinations[ChunkIndustryTotal],
            .industryActive=saved->destinations[ChunkIndustryActive],
            .tradeFocus=&a->tradeFocus,.stockpileFocus=&a->stockpileFocus,
            .numberSuffix=suffixSpace,.user=a,.canImport=settingsCanImport,
            .potentialImport=settingsPotentialImport,.canExport=settingsCanExport,
            .potentialExport=settingsPotentialExport,.canProduce=SettingsCanProduce,
            .amount=SettingsAmount};
        a->resourcesBound=a->resourceList.prices!=NULL&&
            WindowsSimulationBindLuxury(a->simulation,&a->luxury)&&
            WindowsCityUiBindPanelExtensions(h,&a->resourcePanel,&a->resourcePage)&&
            WindowsCityUiBindResourceList(h,&a->resourceList,&a->resourceScroll);
        a->settingsBound=a->resourcesBound&&a->tradeSupply!=NULL&&
            a->resourceSettings.industryTotal!=NULL&&a->resourceSettings.industryActive!=NULL&&
            a->festival.amount!=NULL&&MissionSceneExportKeep(a->scene)!=NULL;
    }
    {
        ScenarioEventManager *const manager=EventManager(a);
        const CityRecord *const player=
            &saved->view.players[*saved->view.currentPlayer];
        a->summary=(CitySummaryLive){.g=&a->globals,.draw=&a->draw,
            .players=saved->view.players,
            .currentPlayer=saved->view.currentPlayer,.portraitImage=GROUP(ImageGroupAdvisorPortraits),
            .rowImage=GROUP(ImageGroupAdvisorBullet),
            .rows=(const CitySummaryButton *)(const void *)nativeSummaryRows,
            .scenarioFlag=(const int32_t *)(const void *)&saved->view.metadata->kingdomSuppliesGrain,
            .food=&a->populationFood,
            .events=manager!=NULL?manager->events:NULL,
            .eventCount=&manager->count, /* 785D70 */
            .messages=&a->summaryMessages,.flood=saved->view.floodplainSettings,
            .floodMonth=(const int32_t *)(const void *)saved->view.floodplainSettings, /* D38360 */
            .floodPhase=&MissionSceneFloodWorld(a->scene)->seasonMonth, /* D386D0 */
            .buildings=saved->view.buildings,
            .osirisComplexId=&player->templeComplexBuildingId, /* EA5F9C */
            .osirisComplexCount=&player->templeComplexPlaced, /* EA5CE8 */
            .numberSuffix=suffixSpace,.percentSuffix=percentText,.moneySuffix=moneySuffixText};
        a->summaryBound=manager!=NULL&&a->summary.scenarioFlag!=NULL&&
            saved->view.floodplainSettings!=NULL&&
            WindowsSimulationBindInvasionTokens(a->simulation,&a->summaryMessages)&&
            WindowsCityUiBindSummary(h,&a->summary);
    }
    {
        /* The scene's 0x0040CC40-family receivers; the four tomb progress
           methods ignore their receiver (0x00546790 with buildings/walkers). */
        MonumentBuildRequirements *const req=
            MissionSceneBuildMenuLive(a->scene)->monuments;
        const int32_t *const required=saved->view.metadata->monumentRequiredAmounts;
        a->monumentsPanel=(AdvisorPanelLive){
            .players=saved->view.players,
            .player=saved->view.currentPlayer,.originX=a->globals.originX,
            .originY=a->globals.originY,.x=&a->panelX,.y=&a->panelY,
            .width=&a->panelWidth,.height=&a->panelHeight,.animation=&a->openTicks,
            .titleImage=GROUP(ImageGroupAdvisorPortraits),
            .fontTitleId=a->globals.fonts+FontTitle, /* F56FB4 */
            .fontSmallId=a->globals.fonts, /* F56F8C */
            .fontBodyId=a->globals.fonts+FontHeading, /* F56F9C */
            .textWidth=a->globals.textWidth,.provisionAmounts=required};
        a->burialRequired=(int32_t *)(void *)(uintptr_t)required;
        a->burialDelivered=saved->view.metadata->monumentStoredAmounts;
        a->provisions=(MonumentProvisionLive){.g=&a->globals,.draw=&a->draw,
            .required=required,
            .delivered=saved->view.metadata->monumentStoredAmounts,
            .resourceImages=GROUP(ImageGroupResources),.currentPlayer=saved->view.currentPlayer,
            .players=saved->view.players,
            .goalDefinitions=saved->view.metadata->goalDefinitionIds,
            .definitions=monumentDefinitions,
            .buttons=(const ProvisionButtonRecord *)(const void *)nativeProvisionButtons,
            .buildings=saved->view.buildings,.textHeight=h->textInput.drawing.cursorY,
            .numberSuffix=suffixSpace,.percentSuffix=percentText};
        if(req!=NULL&&req->demand!=NULL) {
            a->provisions.pyramid=req->demand->pyramid;a->provisions.complex=req->demand->complex;
            a->provisions.library=req->library;a->provisions.caesareum=req->caesareum;
            a->provisions.lighthouse=req->lighthouse;a->provisions.smallTomb=req->royalTombs;
            a->provisions.mediumTomb=req->royalTombs;a->provisions.largeTomb=req->royalTombs;
            a->provisions.grandTomb=req->royalTombs;
        }
        a->monumentsBound=req!=NULL&&req->demand!=NULL&&required!=NULL&&
            a->provisions.delivered!=NULL&&a->provisions.goalDefinitions!=NULL&&
            WindowsCityUiBindAdvisorPanel(h,&a->monumentsPanel)&&
            WindowsCityUiBindSummary(h,&a->summary);
        a->provisions.numberRect=a->summary.numberRect; /* 0x004CD290 */
    }
#undef GROUP
}

int WindowsAdvisorsOwnsWindow(uint8_t w)
{
    return w==WindowAdvisors||w==WindowResourceSettings||w==WindowLaborPriority||w==WindowFestival||w==WindowHoldFestival||w==WindowSalary||w==WindowSalaryFromInfo||w==WindowDonate||w==WindowGift||w==WindowSummaryAdvice||w==WindowGodHelp||w==WindowMessageDialog||w==WindowBurialProvisions||w==WindowWorldMap||w==WindowTradeRouteOpened||w==WindowMissionWon||
        w==WindowEditorEmpireMap||w==WindowEditorEmpireWarning||
        w==WindowCampaignTransition||w==WindowMissionEnd||
        (w==WindowPopup&&(advisorPopupActive||
            (sharedPopup!=NULL&&sharedPopup->currentWindow==WindowPopup)));
}
/* The advisor foregrounds run with the UI redraw cell 0x00E38DC9 set (it lets
   0x00425730 draw the image buttons) and clear it at 0x004D82EF; the window
   redraw 0x00E38DCA stays with the background. */
static void UiRedrawSet(WindowsStartupHost *h,uint8_t value)
{
    uint8_t *const cell=WindowsCityUiRedrawCell(h);
    if(cell!=NULL) *cell=value;
}
/* 4D71C0 cases 0x2C/0x2D/0x2E: 0x00520F40 then 0x00524E20 / 0x005250F0 / 0x005255A0;
   foreground (E38DC9=1) 0x00524E20 / 0x005253C0 + arrows 5C8D68 /
   0x00525720; input right click -> 7, else rows 5C5468 x12 / 5C55B8 x7 + square
   5C8D68 / 5C5680 x5 at the panel origin. */
static int32_t RequestDialogFrame(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    const uint8_t w=*a->currentWindow;
    if(!a->resourcesBound) return 0;
    const PanelExtensions *const p=&a->resourcePanel;
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        /* 4D71C0 case 0x4D draws only 0x00524E20, over the frozen info page. */
        if(w!=WindowSalaryFromInfo) AdvisorFrameDraw(&a->frame);
        if(w==WindowSalary||w==WindowSalaryFromInfo) UiFinanceRatesPanel(p);
        else if(w==WindowDonate) UiFinanceAmountPanel(p);
        else UiFinanceValuePanel(p);
        h->graphics.redrawRequested=0;
    }
    UiRedrawSet(h,1);
    if(w==WindowSalary||w==WindowSalaryFromInfo) UiFinanceRatesPanel(p);
    else if(w==WindowDonate) {
        UiFinanceAmountButtons(p);
        WindowsCityUiSquareDraw(h,a->panelX,a->panelY,a->donateArrows,2);
    }
    else UiFinanceGiftButtons(p);
    UiRedrawSet(h,0);
    if(h->gameInput->mouse.rightButtonReleased!=0) { /* E38DF8 */
        /* Input rows 0x2C and 0x4D: back to the advisors or the info page. */
        *a->currentWindow=w==WindowSalaryFromInfo?WindowBuildingInfo:WindowAdvisors;
        h->graphics.redrawRequested=1;
        return 1;
    }
    if(w==WindowSalary||w==WindowSalaryFromInfo) (void)LaborGeneric(a,a->salaryButtons,12);
    else if(w==WindowGift) (void)LaborGeneric(a,a->giftButtons,5);
    else if(LaborGeneric(a,a->donateButtons,7)==0) {
        WindowsCityUiSquareFocus(h,a->panelX,a->panelY,a->donateArrows,2,10);
        WindowsCityUiSquareInput(h,a->panelX,a->panelY,a->donateArrows,2,
            DonateStepAction,a);
    }
    return 1;
}
/* 4D71C0 case 0x4C: 0x00520F40 then 0x00537940; foreground (E38DC9=1)
   0x00537A50; input right click -> 7, else the rows 5C5710 x3 at the panel origin,
   then the arrows 5C5768 at panel +(304,233): tip, input and draw. */
static int32_t BurialDialogFrame(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    const int32_t *const squareFocus=WindowsCityUiSquareFocusId(h);
    if(!a->monumentsBound||a->burialRequired==NULL||a->burialDelivered==NULL||squareFocus==NULL)
        return 0;
    const CityRecord *const p=AdvisorPlayer(a);
    const int32_t *const groups=(const int32_t *)(const void *)&h->spriteTags[0].imageIndex;
    const MonumentsOverseerBurialGoodsBackgroundContext back={.window=&a->globals,
        .resource=&((const CityRecord *)(const void *)p)->burialGoodsResource,
        .resourceImageBase=groups+ImageGroupResources*2,.draw=&a->draw};
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        AdvisorFrameDraw(&a->frame);
        MonumentsOverseerBurialGoodsDrawBackground(&back);
        h->graphics.redrawRequested=0;
    }
    UiRedrawSet(h,1);
    const MonumentsOverseerBurialGoodsForegroundContext fore={.window=&a->globals,
        .resource=back.resource,
        .amount=&((const CityRecord *)(const void *)p)->burialGoodsAmount,
        .secondaryFocus=squareFocus,.suffix="",.draw=&a->draw}; /* 7027D4 */
    MonumentsOverseerBurialGoodsDrawForeground(&fore);
    UiRedrawSet(h,0);
    if(h->gameInput->mouse.rightButtonReleased!=0) { /* E38DF8 */
        *a->currentWindow=WindowAdvisors;h->graphics.redrawRequested=1;
        return 1;
    }
    if(LaborGeneric(a,a->burialButtons,3)!=0) return 1;
    const int32_t x=a->panelX+304,y=a->panelY+233;
    WindowsCityUiSquareFocus(h,x,y,a->burialArrows,2,10);
    (void)WindowsCityUiSquareInput(h,x,y,a->burialArrows,2,BurialArrowAction,a);
    WindowsCityUiSquareDraw(h,x,y,a->burialArrows,2);
    return 1;
}
/* 4D71C0 case 0x2B: 0x00520F40 then 0x00529320; foreground (E38DC9=1)
   0x00529530 + image buttons 5C7BC8 at the panel origin; input right click -> 7, else
   image tip 0x00425BC0 (tips from 10), the image buttons, then the rows 5C51A8 x8. */
static int32_t FestivalDialogFrame(WindowsAdvisors *a,int32_t mouseX,int32_t mouseY)
{
    WindowsStartupHost *const h=a->host;
    const int16_t *const gods=MissionSceneGodsEnabled(a->scene);
    if(!a->religionBound||gods==NULL) return 0;
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        AdvisorFrameDraw(&a->frame);
        AdvisorFestivalDialogLive(&a->festival,gods,AdvisorPlayer(a));
        h->graphics.redrawRequested=0;
    }
    UiRedrawSet(h,1);
    AdvisorFestivalCostsLive(&a->festival);
    a->draw.imageButtons(a->draw.userData,a->panelX,a->panelY,a->festivalButtons,4);
    UiRedrawSet(h,0);
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    if(mouse->rightButtonReleased!=0) { /* E38DF8 */
        *a->currentWindow=WindowAdvisors;h->graphics.redrawRequested=1;
        return 1;
    }
    WindowsCityUiImageTooltip(h,a->panelX,a->panelY,a->festivalButtons,4,10);
    a->input.cursorX=mouseX;a->input.cursorY=mouseY;
    a->input.leftPressed=mouse->leftButtonPressed;
    a->input.rightPressed=mouse->rightButtonPressed;
    a->input.leftDown=mouse->leftButtonDown;
    a->input.userData=a;a->input.dispatch=Dispatch;
    if(ImageButtonsHandleMouse(a->panelX,a->panelY,a->festivalButtons,4,4,
        &a->input)!=0) return 1;
    (void)LaborGeneric(a,a->festivalRows,8);
    return 1;
}
/* 4D71C0 case 0x28: 0x00520F40, 0x00559E10, 0x0055A0E0 (the page-6 background through
   0x00520EA0) and 0x0055AD30; foreground (E38DC9=1) 0x0055AD30, image buttons 6035E0 and
   the arrows of the trade mode; input clears 7056C8/C4/C0, right click -> 7, image
   buttons (tips from 10 through 0x00425BC0), arrows, then the four rows. */
static int32_t ResourceSettingsFrame(WindowsAdvisors *a,int32_t mouseX,int32_t mouseY)
{
    WindowsStartupHost *const h=a->host;
    if(!a->settingsBound) return 0;
    a->resourceSettings.g=a->globals;
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        AdvisorWindowDraw(&a->frame);
        ResourceListDrawLive(&a->resourceList); /* 0x0055A0E0 */
        ResourceSettingsDrawLive(&a->resourceSettings);
        h->graphics.redrawRequested=0;
    }
    UiRedrawSet(h,1);
    ResourceSettingsDrawLive(&a->resourceSettings);
    a->draw.imageButtons(a->draw.userData,a->panelX,a->panelY,a->tradeImages,2);
    const int16_t mode=AdvisorPlayer(a)->tradeStatus[a->settingsResource];
    if(mode==2) WindowsCityUiSquareDraw(h,a->panelX,a->panelY,a->tradeArrows[1],2);
    if(mode==1) WindowsCityUiSquareDraw(h,a->panelX,a->panelY,a->tradeArrows[0],2);
    UiRedrawSet(h,0);
    a->focus=0;a->tradeFocus=0;a->stockpileFocus=0;
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    if(mouse->rightButtonReleased!=0) {
        *a->currentWindow=WindowAdvisors;h->graphics.redrawRequested=1;
        return 1;
    }
    WindowsCityUiImageTooltip(h,a->panelX,a->panelY,a->tradeImages,2,10);
    a->input.cursorX=mouseX;a->input.cursorY=mouseY;
    a->input.leftPressed=mouse->leftButtonPressed;
    a->input.rightPressed=mouse->rightButtonPressed;
    a->input.leftDown=mouse->leftButtonDown;
    a->input.userData=a;a->input.dispatch=Dispatch;
    if(ImageButtonsHandleMouse(a->panelX,a->panelY,a->tradeImages,2,0x3634,
        &a->input)!=0) return 1;
    if(mode==1||mode==2) {
        SquareButtonRecord *const t=a->tradeArrows[mode==1?0:1];
        WindowsCityUiSquareFocus(h,a->panelX,a->panelY,t,2,10);
        if(WindowsCityUiSquareInput(h,a->panelX,a->panelY,t,2,SettingsArrowAction,a))
            return 1;
    }
    if(GenericTo(a,&a->focus,&a->tradeRows[0],1)) return 1;
    if(GenericTo(a,&a->tradeFocus,&a->tradeRows[1],1)) return 1;
    if(a->tradeFocus==0) {
        if(GenericTo(a,&a->tradeFocus,&a->tradeRows[2],1)) return 1;
        if(a->tradeFocus!=0) ++a->tradeFocus;
    }
    (void)GenericTo(a,&a->stockpileFocus,&a->tradeRows[3],1);
    return 1;
}

/* ---- Window 5, the message dialog (0x004C5E60 over the city) ---------- */
enum { DialogMissingFormat=1,
       DialogMissingRequestButtons=4, DialogMissingFinish=8,
       DialogMissingVideo=16, DialogMissingCity=32 };
static void DialogReport(WindowsAdvisors *a,uint32_t bit,const char *line)
{
    if((a->dialogReported&bit)!=0) return;
    a->dialogReported|=bit;
    WindowsDiagnosticLog(line);
}
/* 0x00448330 over the phrase table 0x00784F20 (EVENTMSG.TXT) and the token
   rows 0x005D2EC8: the dialog draw 0x004C5E60 formats the body, title and
   subtitle of every message posted with phrases (0x00D3B184 set). */
static void DialogFormat(void *data,int32_t id,char *out,int32_t size)
{
    WindowsAdvisors *const a=data;
    WindowsEventText *const text=WindowsEventTextBind(a->host,
        MissionSceneStorage(a->scene),MissionSceneMessages(a->scene));
    if(text==NULL)
        DialogReport(data,DialogMissingFormat,
            "LostTomb: request phrase table 0x00784F20 (EVENTMSG.TXT) unavailable\n");
    WindowsEventTextFormat(text,id,out,size);
}
static void DialogCity(void *data)
{
    WindowsAdvisors *a=data;
    const SidebarBackgroundState *state;
    const SidebarBackgroundOperations *ops;
    if(!WindowsCityUiSidebar(a->host,&state,&ops)) return;
    /* 0x004DDDC0 repaints the city behind the panel; the city UI leaves it
       unbound, so whatever was on screen (a closed dropdown) stays there. */
    if(ops->drawCity==NULL) {
        DialogReport(a,DialogMissingCity,
            "LostTomb: message dialog city repaint 0x004DDDC0 unbound\n");
        return;
    }
    ops->drawCity(ops->userData);
}
static void DialogSidebar(void *data)
{
    WindowsAdvisors *a=data;
    const SidebarBackgroundState *state;
    const SidebarBackgroundOperations *ops;
    if(!WindowsCityUiSidebar(a->host,&state,&ops)) return;
    SidebarDrawBackground(state,ops);
}
static void DialogPanel(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{WindowsAdvisors *a=data;a->draw.panel(a->draw.userData,x,y,w,h);}
static void DialogCentered(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color)
{WindowsCityUiDrawCenteredString(((WindowsAdvisors *)data)->host,
    text,x,y,width,font,color);}
static void DialogRaw(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{WindowsAdvisors *a=data;a->draw.string(a->draw.userData,text,x,y,font,color);}
static void DialogImage(void *data,int32_t image,int32_t x,int32_t y)
{WindowsAdvisors *a=data;a->draw.sprite(a->draw.userData,image,x,y);}
static void HoldFestivalGrey(void *data,int32_t x,int32_t y,int32_t w,int32_t h,
    uint32_t shift) /* 0x004CF090 */
{WindowsAdvisors *a=data;a->draw.greyRect(a->draw.userData,x,y,w,h,(int32_t)shift);}
/* 4D71C0 case 0x52: 0x00516080 alone; foreground (E38DC9=1) 0x00516210 and the
   image buttons 5C7C58 at 30,30; input 0x004DC993: right click -> 9, else the
   image tip 0x00425BC0 (tips from 10), the image buttons at 30,30, then the
   rows 5C5288 x8 at 30,30 (focus 7056C8). */
static int32_t HoldFestivalFrame(WindowsAdvisors *a,int32_t mouseX,int32_t mouseY)
{
    WindowsStartupHost *const h=a->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const int16_t *const gods=MissionSceneGodsEnabled(a->scene);
    if(!a->religionBound||gods==NULL||a->provisions.resourceImages==NULL) return 0;
    const FestivalWindowState s={.players=saved->view.players,
        .currentPlayer=(const uint32_t *)(const void *)saved->view.currentPlayer,.godsEnabled=gods,
        .godImageBase=a->festival.festivalImage,
        .coinImageBase=a->provisions.resourceImages,
        .originX=a->globals.originX,.originY=a->globals.originY,.focus=&a->focus,
        .fontTitle=a->globals.fonts+FontTitle,.fontNormal=a->globals.fonts,
        .textWidth=a->globals.textWidth};
    const FestivalWindowOperations o={a,DialogPanel,DialogImage,HoldFestivalGrey,
        PoliticalBorder,PoliticalCentered,PoliticalText,SettingsAmount};
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        FestivalWindowDrawBackground(&s,&o);
        h->graphics.redrawRequested=0;
    }
    UiRedrawSet(h,1);
    FestivalWindowDrawForeground(&s,&o);
    a->draw.imageButtons(a->draw.userData,30,30,a->holdFestivalButtons,4);
    UiRedrawSet(h,0);
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    if(mouse->rightButtonReleased!=0) { /* E38DF8 */
        *a->currentWindow=WindowBuildingInfo;h->graphics.redrawRequested=1;
        return 1;
    }
    WindowsCityUiImageTooltip(h,30,30,a->holdFestivalButtons,4,10);
    a->input.cursorX=mouseX;a->input.cursorY=mouseY;
    a->input.leftPressed=mouse->leftButtonPressed;
    a->input.rightPressed=mouse->rightButtonPressed;
    a->input.leftDown=mouse->leftButtonDown;
    a->input.userData=a;a->input.dispatch=Dispatch;
    if(ImageButtonsHandleMouse(30,30,a->holdFestivalButtons,4,4,&a->input)!=0)
        return 1;
    (void)LaborGenericAt(a,30,30,a->holdFestivalRows,8);
    return 1;
}
static void DialogPattern(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{WindowsCityUiDrawPanelPattern(((WindowsAdvisors *)data)->host,x,y,w,h);}
static void DialogWrapped(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color)
{WindowsCityUiDrawWrappedString(((WindowsAdvisors *)data)->host,
    text,x,y,width,font,color);}
static void DialogRich(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t calculate,int32_t flags)
{
    WindowsAdvisors *a=data;
    struct RichTextState *const rich=WindowsCityUiRichText(a->host);
    const int32_t clip[4]={*a->dialog.clipLeft,*a->dialog.clipTop,
        *a->dialog.clipRight,*a->dialog.clipBottom};
    if(rich==NULL) return;
    /* 0x004C8070 centres @G images on D3B14C, the body width 0x004C5E60 set. */
    rich->textWidthBlocks=a->dialogBodyWidth;
    /* 0x004C8070 advances the shared text height 0x00E20774 by 16 a line;
       the dialog places the request terms below it (0x004C6C70). */
    if(a->dialog.textHeight!=NULL) rich->currentYAdvance=*a->dialog.textHeight;
    a->dialogLineCount=WindowsStartupHostDrawRichText(a->host,rich,text,
        /* 0x004C8590 draws a link with D3B164 (fontA) and other text with
           D3B168 (fontB). */
        x,y,width,calculate,flags,a->dialogFontB,a->dialogFontA,
        /* The scrolled-to line is 0x00D3B130, the position the thumb 0x004C72B0
           reads; 0x00D3B134 is its maximum, not the offset the text draws at. */
        a->dialogScrollPosition,a->dialogVisibleLines,clip);
    if(a->dialog.textHeight!=NULL) *a->dialog.textHeight=rich->currentYAdvance;
}
static void DialogInner(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{WindowsAdvisors *a=data;a->draw.innerPanel(a->draw.userData,x,y,w,h,0,0);}
static void DialogFill(void *data,int32_t x,int32_t y,int32_t w,int32_t h,uint16_t color)
{WindowsAdvisors *a=data;a->draw.fillRect(a->draw.userData,x,y,w,h,color);}
static void DialogResetLinks(void *data)
{
    struct RichTextState *const rich=
        WindowsCityUiRichText(((WindowsAdvisors *)data)->host);
    if(rich!=NULL) RichTextResetLinks(rich);
}
static void DialogText(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{WindowsAdvisors *a=data;a->draw.text(a->draw.userData,group,entry,x,y,font,color,0,0);}
static void DialogYear(void *data,int32_t mode,int32_t year,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{WindowsCityUiDrawYear(((WindowsAdvisors *)data)->host,mode,year,x,y,font,color);}
static void DialogAmount(void *data,int32_t group,int32_t entry,int32_t value,
    int32_t x,int32_t y,int32_t font,uint16_t color)
{WindowsCityUiDrawAmount(((WindowsAdvisors *)data)->host,group,entry,
    value,x,y,font,color);}
static void DialogNumber(void *data,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t font,uint16_t color)
{WindowsAdvisors *a=data;a->draw.number(a->draw.userData,value,prefix,suffix,x,y,
    font,color,0,0);}
static void RequestBorder(void *data,int32_t style,int32_t x,int32_t y,int32_t w,
    int32_t h,int32_t selected) /* 0x00536C30 */
{WindowsAdvisors *const a=data;a->draw.border(a->draw.userData,style,x,y,w,h,selected,0,0);}
static void VictoryCentered(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,int32_t color);
/* 0x004C5CE0 at the shown layout's position 0x00E209BE. */
static void DialogRequestButtons(void *data)
{
    WindowsAdvisors *const a=data;
    WindowsStartupHost *const h=a->host;
    WindowsCityMessages *const m=WindowsSimulationCityMessages(a->simulation);
    if(m==NULL) return;
    LabelRenderer labels={0};
    labels.originX=h->graphics.uiOriginX;labels.originY=h->graphics.uiOriginY;
    const MenuRenderer renderer={&labels,a,VictoryCentered,RequestBorder};
    const LiveActionButtons buttons={
        .enabledMask=(const uint8_t *)(const void *)&m->phraseCount,
        .selectedPosition=&m->dialogMessage,
        .positions=(const LiveActionPosition *)(const void *)
            (TextCatalogMediaLayouts(&h->textCatalog)+offsetof(DialogPageControls,x)),
        .font=&a->globals.fonts[0],.focus=a->globals.focus, /* F56F8C, 7056C8 */
        .rect1=&a->dialogRequest[0].bounds,.rect2=&a->dialogRequest[1].bounds,
        .rect3=&a->dialogRequest[2].bounds,.renderer=&renderer};
    UiActionButtonsDraw(&buttons);
}
/* 0x004C6C70 operations that the plain dialog draw does not share. */
static void MessageWindowVideo(void *d,const char *path,int32_t x,int32_t y,
    int32_t flags,int32_t returnWindow) /* 0x00538DC0 */
{
    WindowsAdvisors *const a=d;
    if(a->dialogVideoStart!=NULL)
        (void)a->dialogVideoStart(a->dialogVideoUser,path,x,y,flags,returnWindow);
}
static uint8_t MessageWindowImageSize(void *d,int32_t image,int32_t *w,int32_t *h) /* 0x0053E530 */
{
    WindowsAdvisors *const a=d;
    return SpriteImageDimensions(a->host->spriteImages,SpriteManagerImageCount,image,w,h);
}
static const char *MessageWindowPlayerName(void *d)
{return (const char *)RequestPlayerName(d);}
/* The native draw ends with the controls 0x004C7340; the host frame runs them
   after every draw, so the draw does not repeat them. */
static void MessageWindowFinish(void *d) {(void)d;}
/* 0x004C72B0 closes every dialog draw with the scroll thumb. It needs the live
   image draw of the frame, which only exists inside a mission frame. */
static void DialogFinish(void *data)
{
    WindowsAdvisors *const a=data;
    a->dialogThumb.drawing=a->host->gameImageDraw;
    if(a->dialogThumb.drawing==NULL||a->dialogThumb.base==NULL) {
        DialogReport(a,DialogMissingFinish,
            "LostTomb: message dialog scroll thumb 0x004C72B0 has no frame to draw on\n");
        return;
    }
    UiDrawSliderThumb(&a->dialogThumb);
}

/* ---- Window 5 controls: draw 0x004C7340, input 0x004C7770 ------------ */
enum { ControlsMissingSpecial=2,
       ControlsMissingCategoryZero=4, ControlsMissingExtra=8 };
static void ControlsReport(WindowsAdvisors *a,uint32_t bit,const char *line)
{
    if((a->dialogControlsReported&bit)!=0) return;
    a->dialogControlsReported|=bit;
    WindowsDiagnosticLog(line);
}
/* The pinned tables 0x005C7DA8..0x005C8050, 40 bytes each. Every right
   callback is 0x0051F780, the proven empty native RET. */
static void ControlsButton(ImageButtonRecord *b,int16_t width,int16_t height,
    int16_t trigger,int16_t group,int16_t offset,uint32_t action,uint32_t parameter)
{
    memset(b,0,sizeof(*b));b->width=width;b->height=height;b->trigger=trigger;
    b->imageGroup=group;b->imageOffset=offset;b->enabled=1;
    const uint32_t right=ActionNone;
    memcpy(b->leftAction,&action,sizeof b->leftAction);
    memcpy(b->rightAction,&right,sizeof b->rightAction);
    memcpy(b->primaryParameter,&parameter,sizeof b->primaryParameter);
}
static void ControlsTables(WindowsAdvisors *a)
{
    ControlsButton(a->dialogBack,31,20,4,359,8,ActionMessageBack,0);     /* 5C7DA8 */
    ControlsButton(a->dialogDismiss,24,24,4,403,4,ActionMessageClose,0);  /* 5C7DD0 */
    ControlsButton(a->dialogUp,39,26,6,365,8,ActionMessageScroll,0);       /* 5C7DF8 */
    ControlsButton(a->dialogDown,39,26,6,365,12,ActionMessageScroll,1);    /* 5C7E20 */
    ControlsButton(a->dialogCategory[0],18,27,4,403,0,ActionBuildingHelp,1);/* 5C7E48 */
    ControlsButton(a->dialogExtra,27,27,4,462,0,ActionMessageGoTo,1);    /* 5C7E70 */
    ControlsButton(a->dialogCategory[1],27,27,4,375,0,ActionShowAdvisor,1);/* 5C7EC0 */
    ControlsButton(a->dialogCategory[5],27,27,4,375,3,ActionShowAdvisor,2);/* 5C7EE8 */
    ControlsButton(a->dialogCategory[4],27,27,4,375,6,ActionShowAdvisor,4);/* 5C7F38 */
    ControlsButton(a->dialogCategory[2],27,27,4,375,12,ActionShowAdvisor,6);/* 5C7F88 */
    ControlsButton(a->dialogCategory[3],27,27,4,375,15,ActionShowAdvisor,7);/* 5C7FB0 */
    ControlsButton(a->dialogCategory[6],27,27,4,375,18,ActionShowAdvisor,8);/* 5C7FD8 */
    ControlsButton(a->dialogCategory[7],27,27,4,375,27,ActionShowAdvisor,11);/* 5C8050 */
}
/* Native 0x00425990 reads the trigger of the storage after the counted record.
   For these one-record tables that is the next table's own trigger. */
static int16_t ControlsTrailing(const WindowsAdvisors *a,
    const ImageButtonRecord *b)
{return (b==a->dialogDismiss||b==a->dialogUp)?(int16_t)6:(int16_t)4;}
static int32_t ControlsProblemTile(void *data,int32_t group) /* 0x004B80B0 */
{
    WindowsAdvisors *const a=data;
    const struct CityPendingMessageContext *const pending=
        WindowsCityUiPendingMessages(a->host);
    return pending!=NULL?(int32_t)CityProblemGroupTile(pending,group):0;
}
static void ControlsDispatch(void *data,uint32_t action)
{
    WindowsAdvisors *const a=data;
    if(action==ActionNone) return;
    if(action==ActionMessageClose) { /* dismiss */
        MessageDialogCloseLive(&a->dialogClose);
        a->host->currentWindowId=*a->currentWindow;
        a->dialogBound=0;
        return;
    }
    if(action==ActionMessageScroll) { /* scroll one line, parameter 0 up 1 down */
        const uint32_t parameter=a->dialogInput.primaryParameter;
        if(parameter==0) {if(a->dialogScrollPosition>0) --a->dialogScrollPosition;}
        else if(a->dialogScrollPosition<a->dialogScroll) ++a->dialogScrollPosition;
        struct RichTextState *const rich=
            WindowsCityUiRichText(a->host);
        if(rich!=NULL) RichTextResetLinks(rich);
        a->dialogThumbOverride=0; /* D3B12C, as native 0x004C7E90 */
        a->host->graphics.redrawRequested=2;
        return;
    }
    if(action==ActionShowAdvisor) { /* a category button opens its advisor */
        a->host->buttonParameter=(int32_t)a->dialogInput.primaryParameter;
        WindowsAdvisorsOpen(a);
        return;
    }
    if(action==ActionMessageBack) { /* back: pop the page history */
        const int32_t count=a->dialogHistoryCount;
        if(count<=0) return;
        const int32_t top=count-1;
        *a->dialogControls.page=a->dialogHistoryPage[top];
        a->dialogHistoryCount=top;
        a->dialogScrollPosition=a->dialogHistoryScroll[top];
        struct RichTextState *const rich=
            WindowsCityUiRichText(a->host);
        if(rich!=NULL) RichTextResetLinks(rich);
        a->dialogLineCount=0;     /* D3B138 */
        a->dialogThumbOverride=0; /* D3B12C */
        *a->globals.redrawRequest=1;
        return;
    }
    if(action==ActionBuildingHelp) { /* "?": close, then the help page 10 */
        WindowsCityMessages *const m=WindowsSimulationCityMessages(a->simulation);
        if(m==NULL) {
            ControlsReport(a,ControlsMissingCategoryZero,
                "LostTomb: message dialog help 0x004E2360 has no message channel\n");
            return;
        }
        MessageDialogCloseLive(&a->dialogClose);
        a->host->currentWindowId=*a->currentWindow;
        a->dialogBound=0;
        CityMessageDialogShow(&m->queue,10,0);
        *a->currentWindow=(uint8_t)a->host->currentWindowId;
        return;
    }
    if(action==ActionMessageGoTo) { /* go to the message's place */
        WindowsCityMessages *const m=WindowsSimulationCityMessages(a->simulation);
        if(m==NULL||m->queue.messages==NULL||m->queue.shownIndex==NULL) {
            ControlsReport(a,ControlsMissingExtra,
                "LostTomb: message dialog go-to 0x004E2380 has no message channel\n");
            return;
        }
        uint8_t redraw=0;
        const DialogButtonActions go={
            .page=a->dialogControls.page,
            .pages=(const DialogPageControls *)(const void *)a->dialog.layouts,
            .messages=m->queue.messages,
            .currentMessage=*m->queue.shownIndex,
            .currentWindow=a->currentWindow,.redraw=&redraw,.userData=a,
            .problemTile=ControlsProblemTile,.focusTile=MilitaryFocusTile};
        MessageDialogGoTo(&go);
        a->host->currentWindowId=*a->currentWindow;
        a->dialogBound=0;
        if(redraw) *a->globals.redrawRequest=1;
        return;
    }
    ControlsReport(a,ControlsMissingExtra,
        "LostTomb: message dialog control action unbound\n");
}
static int32_t ControlsImageMouse(void *data,int32_t x,int32_t y,
    ImageButtonRecord *b,int32_t count)
{
    WindowsAdvisors *const a=data;
    return ImageButtonsHandleMouse(x,y,b,count,ControlsTrailing(a,b),
        &a->dialogInput);
}
static void ControlsTooltip(void *data,int32_t x,int32_t y,
    const ImageButtonRecord *b,int32_t count,int32_t firstId)
{
    WindowsAdvisors *const a=data;
    ImageButtonsSetTooltip(x,y,b,count,firstId,a->dialogInput.cursorX,
        a->dialogInput.cursorY,&a->dialogHit);
}
/* The category 8 arm: 0x00426450 and 0x004261D0 over the 0x005E02C0 table. */
static int32_t ControlsSpecialFocus(void *data,int32_t x,int32_t y,int32_t count)
{
    WindowsAdvisors *const a=data;
    return WindowsCityUiGenericFocus(a->host,x,y,a->dialogRequest,count,
        *a->currentWindow);
}
static int32_t ControlsSpecialMouse(void *data,int32_t x,int32_t y,int32_t count)
{
    WindowsAdvisors *const a=data;
    const MouseUpdateState *const m=&a->host->gameInput->mouse;
    GenericButtonInputState *const g=&a->genericInput;
    g->originX=x;g->originY=y;
    g->cursorX=m->logicalX;g->cursorY=m->logicalY;
    g->leftDown=m->leftButtonDown;g->leftPressed=m->leftButtonPressed;
    g->leftReleased=m->leftButtonReleased;g->rightDown=m->rightButtonDown;
    g->rightPressed=m->rightButtonPressed;g->rightReleased=m->rightButtonReleased;
    g->actionContext=a;
    return GenericButtonsHandleMouse(g,a->dialogRequest,count);
}
static void ControlsSpecialDraw(void *data) {DialogRequestButtons(data);}
/* 0x004C7DB0 over the live rich text, the same snapshot the briefing uses. */
static int32_t ControlsScrollbar(void *data)
{
    WindowsAdvisors *const a=data;
    struct RichTextState *const rich=WindowsCityUiRichText(a->host);
    if(rich==NULL) return 0;
    RichTextScrollbarState scroll={a->dialogInput.cursorX,
        a->dialogInput.cursorY,a->dialogInput.leftDown,
        a->dialogBodyX,a->dialogBodyY,a->dialogBodyWidth,a->dialogBodyHeight,
        a->dialogScroll,a->dialogScrollPosition,a->dialogThumbOffset,
        (uint8_t)a->dialogThumbOverride,0};
    if(RichTextHandleScrollbar(&scroll,rich)==0) return 0;
    a->dialogScrollPosition=scroll.scrollPosition;
    a->dialogThumbOverride=scroll.dragging;
    a->dialogThumbOffset=scroll.dragPosition;
    a->host->graphics.redrawRequested=scroll.redrawRequested;
    return 1;
}
/* 0x004C7F70 over the live links: the rich text holds them in the native order
   (left, right, top, bottom, id), so the rows are a field rename. */
static int32_t ControlsLinkHit(void *data)
{
    WindowsAdvisors *const a=data;
    struct RichTextState *const rich=WindowsCityUiRichText(a->host);
    if(rich==NULL) return -1;
    const RichTextLink *const links=rich->links;
    const int32_t count=rich->linkCount;
    if(count<=0) return -1;
    MessageInputRow rows[RichTextLinkLimit];
    const int32_t used=count<RichTextLinkLimit?count:
        RichTextLinkLimit;
    for(int32_t i=0;i<used;++i) {
        rows[i].top=links[i].top;rows[i].bottom=links[i].bottom;
        rows[i].left=links[i].left;rows[i].right=links[i].right;
        rows[i].value=links[i].id;
    }
    return MessageInputHitTest(a->host->gameInput->mouse.leftButtonPressed,
        rows,used,a->dialogInput.cursorX,a->dialogInput.cursorY);
}

/* Bind the window 5 draw on the live message channel; 0 when the channel or
   the scene message records are not available yet. */
static int32_t BindMessageDialog(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    WindowsCityMessages *const m=
        WindowsSimulationCityMessages(a->simulation);
    const CityMessageQueueContext *const queue=
        WindowsSimulationMessageQueue(a->simulation);
    const CityMessageScenarioReset *const records=
        MissionSceneMessages(a->scene);
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    /* D3B5BC is the height 0x0053E590 stores for the image it drew last; the
       dialog's image draw is that sprite draw, so its clip cell is the one
       0x004C5E60 reads to move the body below the picture. */
    int16_t *const imageHeight=h->gameImageDraw!=NULL&&h->gameImageDraw->clip!=NULL?
        &h->gameImageDraw->clip->imageHeight:WindowsCityUiImageHeightCell(h);
    /* The body clip D3B55C/558/554/550 is the sprite clip every image draw
       reads, so pictures scrolled past the body edge are cut like the text. */
    SpriteClipState *const spriteClip=h->gameImageDraw!=NULL?
        h->gameImageDraw->clip:NULL;
    /* Sprite groups: base F55BB4, stride 8 bytes (two DWORDs). */
    const int32_t *const groups=(const int32_t *)(const void *)&h->spriteTags[0].imageIndex;
#define GROUP(group) (groups+(group)*2)
    if(m==NULL||queue==NULL||records==NULL||records->messages==NULL||
        records->shownIndex==NULL||saved==NULL||imageHeight==NULL||
        *h->textCatalog.mediaText==NULL||a->globals.fonts==NULL) return 0;
    a->dialogOps=(MessageDialogDrawOperations){.user=a,
        .format=DialogFormat,.city=DialogCity,.sidebar=DialogSidebar,
        .panel=DialogPanel,.centered=DialogCentered,.raw=DialogRaw,
        .image=DialogImage,.pattern=DialogPattern,.wrapped=DialogWrapped,
        .rich=DialogRich,.inner=DialogInner,.fill=DialogFill,
        .resetLinks=DialogResetLinks,.text=DialogText,.year=DialogYear,
        .amount=DialogAmount,.playerName=RequestPlayerName,
        .number=DialogNumber,.requestButtons=DialogRequestButtons,
        .finish=DialogFinish};
    a->dialog=(MessageDialogDrawLiveState){
        /* Native MM index E209A0: a record's type is 0x00E209B8 and its body
           offset 0x00E20A04, so the 0x50 layouts start 0x18 bytes into it. */
        .layouts=(DialogLayoutRecord *)(void *)TextCatalogMediaLayouts(&h->textCatalog),
        .languageData=(const uint8_t *)*h->textCatalog.mediaText,
        .messages=records->messages,.selectedMessage=records->shownIndex, /* E951E4 */
        .layoutId=&m->dialogMessage,.hasPhrases=&m->hasPhrases,
        .originX=a->globals.originX,.originY=a->globals.originY,
        .screenWidth=a->globals.screenWidth,.screenHeight=a->globals.screenHeight,
        .fontA=a->globals.fonts+FontFac,
        .fontB=a->globals.fonts+FontHeading,
        .fontTitle=a->globals.fonts+FontTitle,
        .fontSubtitle=a->globals.fonts,
        .activeFontA=&a->dialogFontA,.activeFontB=&a->dialogFontB,
        /* D3B140 is the parameter 0x004C5BF0 stores (messageParameter). */
        .suppressBackground=queue->dialog!=NULL&&queue->dialog->messageParameter!=NULL?
            (const int32_t *)(const void *)queue->dialog->messageParameter:&a->dialogSuppress,
        .redraw=a->globals.redrawRequest,
        .x=&a->dialogX,.y=&a->dialogY,.padding=&a->dialogPadding,
        .bodyX=&a->dialogBodyX,.bodyY=&a->dialogBodyY,
        .subtitleWidth=&a->dialogSubtitleWidth,
        .specialImageMode=&a->dialogSpecialMode,
        .specialImage=GROUP(ImageGroupWalkerPortraits),.specialImageAlt=GROUP(ImageGroupAdvisorBullet),
        .imageBase=GROUP(ImageGroupTradePanel),.imageBaseAlt=GROUP(ImageGroupTradePanelSecond),
        .resourceBase=GROUP(ImageGroupResources),.lastImageHeight=imageHeight,
        .textHeight=h->textInput.drawing.cursorY, /* E20774 */
        .textWidth=a->globals.textWidth,
        .lineCount=&a->dialogLineCount,.visibleLines=&a->dialogVisibleLines,
        .bodyHeight=&a->dialogBodyHeight,.bodyWidth=&a->dialogBodyWidth,
        .scroll=&a->dialogScroll,.scrollUpVisible=&a->dialogScrollUp,
        .scrollDownVisible=&a->dialogScrollDown,
        .showVideo=(const int32_t *)(const void *)&m->dialogVisible,
        .clipLeft=spriteClip!=NULL?&spriteClip->clipXMin:&a->dialogClipLeft,
        .clipRight=spriteClip!=NULL?&spriteClip->clipXMax:&a->dialogClipRight,
        .clipTop=spriteClip!=NULL?&spriteClip->clipYMin:&a->dialogClipTop,
        .clipBottom=spriteClip!=NULL?&spriteClip->clipYMax:&a->dialogClipBottom,
        /* D3B174/D3B178/D3B170/D3B16C are the shown message's month, year
           and first and second arguments the queue 0x004E1E60 stores. */
        .month=(const int32_t *)(const void *)&m->month,.year=&m->year,
        .parameter=(const int32_t *)(const void *)&m->first,
        .resource=(const int32_t *)(const void *)&m->second,
        .currentPlayer=saved->view.currentPlayer,
        .players=saved->view.players,
        .alternateNames=&h->settings.classicalNames,
        .cities=saved->view.empireCities,
        /* 0x00785D70 count, 0x00785D74 records of the event manager. */
        .eventCount=&EventManager(a)->count,
        .events=EventManager(a)!=NULL?EventManager(a)->events:NULL,
        .suffixGeneral=suffixSpace,.suffixQuantity=suffixDebens, /* 0x005E03EC " Db" */
        .ops=&a->dialogOps};
    a->messageWindow=(MessageWindowLive){.draw=&a->draw,
        .definitions=(const MessageDefinitionLive *)(const void *)TextCatalogMediaLayouts(&h->textCatalog),
        .blob=(const uint8_t *const volatile *)(const void *)h->textCatalog.mediaText,
        .messages=records->messages,
        .requests=EventManager(a)!=NULL?(const MessageRequestLive *)(const void *)EventManager(a)->events:NULL,
        .requestCount=&EventManager(a)->count,
        .id=&m->dialogMessage,.eventIndex=records->shownIndex,
        .originX=a->globals.originX,.originY=a->globals.originY,
        .normalFont=a->globals.fonts,.headingFont=a->globals.fonts+FontHeading,
        .highlightFont=a->globals.fonts+6, /* F56F8C F56F9C F56FA4 */
        .imageBase=GROUP(ImageGroupMessagePictures),.resourceBase=GROUP(ImageGroupResources),
        .eventMode=&m->hasPhrases,.redraw=a->globals.redrawRequest,.state=a->currentWindow,
        .x=&a->dialogX,.y=&a->dialogY,.heading=&a->dialogFontB,.highlight=&a->dialogFontA, /* D3B168 D3B164 */
        .backgroundMode=(int32_t *)(uintptr_t)a->dialog.suppressBackground,.cityId=&a->dialogMonth,
        .year=&a->dialogYearValue,.argument=(int32_t *)(void *)&m->first, /* D3B170 */
        .textWidth=a->globals.textWidth,.textHeight=h->textInput.drawing.cursorY,
        .scrollY=&a->dialogPadding,.scrollOffset=&a->dialogBodyY,
        .lines=&a->dialogBodyHeight,.linesMinusOne=&a->dialogVisibleLines,
        .lineWidth=&a->dialogBodyWidth,.suffix=suffixSpace, /* 0x0057C048 " " */.user=a,
        .format=DialogFormat,.city=DialogCity,.sidebar=DialogSidebar,
        .resetLinks=DialogResetLinks,.video=MessageWindowVideo,
        .dimensions=MessageWindowImageSize,.inner=DialogInner,
        .centeredString=DialogCentered,.selection=DialogText,.drawYear=DialogYear,
        .amount=DialogAmount,.number=DialogNumber,.playerName=MessageWindowPlayerName,
        .rich=DialogRich,.finish=MessageWindowFinish};
    /* 0x004C72B0: maximum D3B134 and the body metrics are the dialog's own
       cells; the position and the drag override belong to the controls. */
    a->dialogThumb=(SliderDrawBindings){.drawing=h->gameImageDraw,
        .maximum=&a->dialogScroll,.value=&a->dialogScrollPosition,
        .heightBlocks=&a->dialogBodyHeight,.widthBlocks=&a->dialogBodyWidth,
        .overrideEnabled=&a->dialogThumbOverride,.overrideOffset=&a->dialogThumbOffset,
        .originX=&a->dialogBodyX,.originY=&a->dialogBodyY,
        .base=GROUP(ImageGroupPanelButton)};
#undef GROUP
    /* 0x004C7340 / 0x004C7770. The pages are the same 0x50 records the draw
       reads; D3B138 is the line count the draw writes and the link jump clears. */
    /* Fill the records once: they keep their hover and press counters
       between frames like the native tables. */
    if(!a->dialogTablesReady){ControlsTables(a);a->dialogTablesReady=1;}
    WindowsNativeCellRegister(0x00D3A6E8u,&m->category,4,"messages.category");
    WindowsNativeCellRegister(0x006FDC88u,(void *)(uintptr_t)a->open.tutorialAdvisors,15,"advisors.menuFlags");
    a->dialogInput.userData=a;a->dialogInput.dispatch=ControlsDispatch;
    a->dialogControls=(DialogControlsLive){
        /* D3A6E8: the cell the message queue and dialog write (m->category). */
        .category=(const int32_t *)(const void *)&m->category,.specialFlag=&m->phraseCount,
        .video=(const int32_t *)(const void *)&m->dialogVisible,
        .drawActive=WindowsCityUiRedrawCell(h),
        .forceRefresh=h->nativeForceRefresh,
        .closeRequested=&h->gameInput->mouse.rightButtonReleased,
        .redraw=a->globals.redrawRequest,.focus=a->globals.focus,
        .page=(int32_t *)(void *)&m->dialogMessage,
        .historyCount=&a->dialogHistoryCount,
        .historyPage=a->dialogHistoryPage,.historyScroll=a->dialogHistoryScroll,
        .scroll=&a->dialogScrollPosition,.drag=&a->dialogLineCount,
        .linkState=&a->dialogThumbOverride,.showScroll=&a->dialogScroll,
        .x=&a->dialogX,.y=&a->dialogY,
        .panelX=&a->dialogBodyX,.panelY=&a->dialogBodyY,
        .panelW=&a->dialogBodyWidth,.panelH=&a->dialogBodyHeight,
        .fontId=a->globals.fonts,
        .pages=(const DialogPageControls *)(const void *)a->dialog.layouts,
        .categoryButtons={a->dialogCategory[0],a->dialogCategory[1],
            a->dialogCategory[2],a->dialogCategory[3],a->dialogCategory[4],
            a->dialogCategory[5],a->dialogCategory[6],a->dialogCategory[7]},
        .back=a->dialogBack,.dismiss=a->dialogDismiss,.up=a->dialogUp,
        .down=a->dialogDown,.extra=a->dialogExtra,
        .draw=WindowsCityUiImageButtonDraw(h),
        .font=WindowsCityUiFont(h,a->globals.fonts[0]),
        .text=&h->textInput.drawing,.selection=&h->textSelection,
        .close=&a->dialogClose,
        .rich=WindowsCityUiRichText(h),.user=a,
        .imageMouse=ControlsImageMouse,.tooltip=ControlsTooltip,
        .specialFocus=ControlsSpecialFocus,.specialMouse=ControlsSpecialMouse,
        .specialDraw=ControlsSpecialDraw,.scrollbar=ControlsScrollbar,
        .linkHit=ControlsLinkHit};
    /* The dialog close is hosted now, so the advisor open may run from window 5. */
    a->open.closeDialog=&a->dialogClose;
    a->dialogMonth=(int32_t)m->month;a->dialogYearValue=m->year;
    a->dialogClose=(MessageDialogLiveCloseContext){
        .showVideo=(int32_t *)(void *)&m->dialogVisible,
        .previousWindow=(const uint8_t *)(const void *)&m->previousWindow,
        .currentWindow=a->currentWindow,
        .messageCategory=(int32_t *)(void *)&m->category,
        .redraw=a->globals.redrawRequest,.video=a->dialogVideo,
        .videoStop=a->dialogVideoStop};
    return 1;
}

/* 4D71C0 case 5: 0x004C5E60 and the controls 0x004C7340 on a redraw request;
   input is 0x004C7770, which owns the close, the buttons and the scrollbar. */
static int32_t MessageDialogFrame(WindowsAdvisors *a,int32_t mouseX,
    int32_t mouseY)
{
    WindowsStartupHost *const h=a->host;
    if(!BindMessageDialog(a)) return 0;
    const int32_t fresh=a->dialogBound==0;
    /* The dropdown the row came from still paints over the opening frame, so
       the dialog repeats its draw on the frame after it opened. */
    if(fresh||a->dialogBound==1||h->graphics.redrawRequested!=0) {
        a->dialogBound=1;
        if(fresh) {
            /* 0x004C5BF0 clears both D3B130 and D3B138 before opening the
               window. The host owns those cells separately from the message
               channel, so copy both reset values into the live draw state. */
            const WindowsCityMessages *const m=
                WindowsSimulationCityMessages(a->simulation);
            a->dialogScrollPosition=m!=NULL?(int32_t)m->dialogScroll:0;
            a->dialogLineCount=m!=NULL?(int32_t)m->dialogLineCount:0;
        }
        const WindowsCityMessages *const shown=WindowsSimulationCityMessages(a->simulation);
        if(shown!=NULL&&shown->dialogVisible!=0) MessageWindowDrawLive(&a->messageWindow);
        else MessageDialogDrawLive(&a->dialog);
        h->graphics.redrawRequested=0;
    }
    /* The foreground 0x004C7340 runs every frame and sets its own draw flag,
       so a hovered or pressed button changes its image without a redraw. */
    MessageDialogDrawControlsLive(&a->dialogControls);
    /* The release of the click that opened the dialog still belongs to the menu
       row, and the host keeps the flag set until the next event: the window
       takes the mouse only once a frame without a pending release has run. */
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    if(a->dialogBound==1) {
        if(fresh||mouse->rightButtonReleased!=0||mouse->leftButtonReleased!=0)
            return 1;
        a->dialogBound=2;
        return 1;
    }
    if(mouse->rightButtonReleased!=0&&*a->dialogClose.showVideo!=0) {
        DialogReport(a,DialogMissingVideo,
            "LostTomb: message dialog video stop unbound; closing anyway\n");
        *a->dialogClose.showVideo=0;
    }
    a->dialogInput.cursorX=mouseX;a->dialogInput.cursorY=mouseY;
    a->dialogInput.leftPressed=mouse->leftButtonPressed;
    a->dialogInput.rightPressed=mouse->rightButtonPressed;
    a->dialogInput.leftDown=mouse->leftButtonDown;
    MessageDialogHandleControlsLive(&a->dialogControls); /* 004C7770 */
    if(*a->currentWindow!=WindowMessageDialog) {
        /* The host keeps a second copy of the native window byte; the dialog
           closes on the city frame's cell, so the copy follows it. */
        h->currentWindowId=*a->currentWindow;
        a->dialogBound=0;
    }
    return 1;
}

/* The popup draw owners of the city UI, with the advisor host as user data so the
   image buttons reach PopupDispatch. */
static void PopupPanel(void *p,int32_t x,int32_t y,int32_t w,int32_t h)
{const WindowsAdvisors *a=p;a->popupDraw.panel(a->popupDraw.userData,x,y,w,h);}
static void PopupCentered(void *p,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,
    int32_t font,uint16_t color)
{const WindowsAdvisors *a=p;a->popupDraw.centered(a->popupDraw.userData,g,e,x,y,w,font,color);}
static void PopupWrapped(void *p,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,
    int32_t font,uint16_t color)
{const WindowsAdvisors *a=p;a->popupDraw.wrapped(a->popupDraw.userData,g,e,x,y,w,font,color);}
static int32_t PopupWidth(void *p,int32_t g,int32_t e,int32_t font)
{const WindowsAdvisors *a=p;return a->popupDraw.textWidth(a->popupDraw.userData,g,e,font);}
static void PopupButtonsDraw(void *p,int32_t x,int32_t y,ImageButtonRecord *b,int32_t n)
{const WindowsAdvisors *a=p;a->popupDraw.buttonsDraw(a->popupDraw.userData,x,y,b,n);}
/* Image buttons 5C8168: accept 0x00426590 and cancel 0x004265B0. */
static void PopupDispatch(void *data,uint32_t action)
{
    WindowsAdvisors *const a=data;
    if(action==PopupAccept) PopUpValidationConfirm(&a->popup);
    else if(action==PopupCancel) PopUpValidationCancel(&a->popup);
    else return;
    *a->currentWindow=a->popup.currentWindow;
    a->host->graphics.redrawRequested=1;
}
/* 0x00425990 over the popup buttons. */
static int32_t PopupButtonsMouse(void *p,int32_t x,int32_t y,ImageButtonRecord *b,int32_t n)
{
    WindowsAdvisors *const a=p;
    a->input.userData=a;a->input.dispatch=PopupDispatch;
    return ImageButtonsHandleMouse(x,y,b,n,PopupTrailingTrigger,&a->input);
}
/* 4D71C0 case 0x3F: 0x00425570 over the frozen page on a redraw, foreground
   0x00425640 and input 0x00426530. Leaving the popup redraws the return window. */
static int32_t PopupFrame(WindowsAdvisors *a,int32_t mouseX,int32_t mouseY)
{
    WindowsStartupHost *const h=a->host;
    if(!WindowsCityUiBindPopupMessage(h,&a->popupDraw)) return 0;
    const PopupMessageOperations o={a,PopupPanel,PopupCentered,PopupWrapped,
        PopupWidth,PopupButtonsDraw,PopupButtonsMouse};
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    const int32_t textId=(int32_t)a->popup.key,buttonCount=(int32_t)a->popup.mode;
    const PopupMessageState s={&a->popup.popupX,&a->popup.popupY,&textId,
        &buttonCount,&a->popup.callback,(const uint8_t *)&a->popup.previousWindow,a->popupButtons,
        a->globals.fonts+FontTitle,a->globals.fonts+FontNormal,
        &mouse->rightButtonReleased,&a->popupMouseHandled,&h->graphics.redrawRequested,
        a->currentWindow};
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        PopupMessageDrawBackground(&s,&o);
        h->graphics.redrawRequested=0;
    }
    PopupMessageDrawForeground(&s,&o);
    a->input.cursorX=mouseX;a->input.cursorY=mouseY;
    a->input.leftPressed=mouse->leftButtonPressed;
    a->input.rightPressed=mouse->rightButtonPressed;
    a->input.leftDown=mouse->leftButtonDown;
    PopupMessageHandleInput(&s,&o);
    if(*a->currentWindow!=WindowPopup) {
        advisorPopupActive=0;a->shown=0;h->graphics.redrawRequested=1;
        a->popup.currentWindow=*a->currentWindow;
    }
    return 1;
}

/* ---- World map (window 0x14) ----
   Opened by the commerce page button 0x00559890 through 0x00409FA0
   (WorldMap.Show). 4D71C0 case 0x14 draws the frame 0x0052D4D0 on a redraw;
   the foreground (every frame, E38DC9=1) draws the map 0x0052F8B0, the frame
   again, the city name 0x0052D940 and the image buttons 0x005C7CE8 (help at
   20,h-44), 0x005C7D10 (exit at w-44,h-44) and 0x005C7D38 (commerce overseer
   at 24,h-110). Input (4D8310 case 0x14): edge scroll 0x00442730 by
   0x004CF660, the three image buttons (tips 10/11/12 through 0x00425BC0), a
   left press inside the map insets picks the nearest object or
   marker (0x00407A10), a right press clears the selection, a selected open-
   able city offers the button 0x005C3DA0, and a right release leaves
   (0x00409520, WorldMap.Hide). */
/* 0x005D2A10..0x005D2A20: content 1200x1600, insets 16/16, bottom panel 130. */
static const int32_t worldContentWidth=1200,worldContentHeight=1600,
    worldInsetX=16,worldInsetY=16,worldInsetBottom=130;
static const char worldNumberSuffix[]=""; /* 0x007027D4 */
static const char worldObjectSuffix[]=" "; /* 0x0057C048 */

static void WorldSprite(void *d,int32_t id,int32_t x,int32_t y)
{WindowsAdvisors *const a=d;a->draw.sprite(a->draw.userData,id,x,y);}
static void WorldCentered(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{WindowsAdvisors *const a=d;a->draw.centered(a->draw.userData,group,entry,x,y,width,font,color,ox,oy);}
static void WorldText(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t font,
    uint16_t color,int32_t ox,int32_t oy)
{WindowsAdvisors *const a=d;a->draw.text(a->draw.userData,group,entry,x,y,font,color,ox,oy);}
static void WorldNumber(void *d,int32_t value,char prefix,const char *suffix,int32_t x,
    int32_t y,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{WindowsAdvisors *const a=d;a->draw.number(a->draw.userData,value,prefix,suffix,x,y,font,color,ox,oy);}
static void WorldBorder(void *d,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t flags,int32_t ox,int32_t oy)
{WindowsAdvisors *const a=d;a->draw.border(a->draw.userData,style,x,y,w,h,flags,ox,oy);}
static void WorldLine(void *d,int32_t x1,int32_t y1,int32_t x2,int32_t y2,int32_t color)
{WindowsAdvisors *const a=d;a->draw.line(a->draw.userData,x1,y1,x2,y2,(uint16_t)color);}
static void WorldAmount(void *d,int32_t group,int32_t entry,int32_t value,int32_t x,int32_t y,
    int32_t font,uint16_t color) /* 0x004CCC30 */
{WindowsAdvisors *const a=d;WindowsCityUiDrawAmount(a->host,group,entry,value,x,y,font,color);}
static void WorldInset(void *d,int32_t x,int32_t y,int32_t w,int32_t h) /* 0x004CD890 */
{WindowsAdvisors *const a=d;WindowsCityUiDrawInsetRect(a->host,x,y,w,h);}
static void WorldMultiline(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy) /* 0x004D6160 */
{WindowsAdvisors *const a=d;WindowsCityUiDrawMultiline(a->host,group,entry,x,y,width,font,color,ox,oy);}
static void WorldDashBlink(void *d) /* 0x004CD810 */
{WindowsAdvisors *const a=d;WindowsCityUiDashBlink(a->host);}
static void WorldDashedRect(void *d,int32_t x,int32_t y,int32_t w,int32_t h) /* 0x004CD710 */
{WindowsAdvisors *const a=d;WindowsCityUiDrawDashedRect(a->host,x,y,w,h);}
static void WorldCityForObject(void *d,int32_t object) /* 0x00444920, result unused */
{WindowsAdvisors *const a=d;(void)WorldMapGetCityForObject(a->worldTrade.cities,object);}
static int32_t WorldTextWidth(void *d,int32_t group,int32_t entry,int32_t font) /* 0x004CC6C0 */
{WindowsAdvisors *const a=d;return WindowsCityUiEntryWidth(a->host,group,entry,font);}
static uint8_t WorldNextFrame(void *d,int32_t image,uint8_t frame) /* 0x0052F790 */
{
    WindowsAdvisors *const a=d;
    if(a->animationDue==NULL) return frame;
    return (uint8_t)SpriteAnimationNextFrame(a->host->spriteImages,
        (int32_t)a->host->loadedLibraries->nextImage,a->animationDue,image,frame);
}
/* Route samples are the heap block the route rebuild allocated (32-bit pointer). */
static EventCalendarView WorldCalendar(WindowsAdvisors *a)
{
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    return (EventCalendarView){
        &saved->view.metadata->startYear,
        saved->destinations[ChunkYear],
        saved->destinations[ChunkMonth]};
}
static ScenarioEvent *WorldNextInvasion(void *d,ScenarioEvent *previous,
    int32_t create) /* 0x0044BB90 */
{
    WindowsAdvisors *const a=d;
    (void)create; /* the map walks with create 0 */
    return WindowsSimulationNextInvasion(a->simulation,previous);
}
static uint8_t WorldEventRunning(void *d,ScenarioEvent *e) /* 0x0044D700 */
{const EventCalendarView c=WorldCalendar(d);return EventIsRunning(e,&c);}
static int32_t WorldMonthsRemaining(void *d,ScenarioEvent *e) /* 0x0044D750 */
{const EventCalendarView c=WorldCalendar(d);return EventMonthsRemaining(e,&c);}
static ScenarioEvent *WorldNextRequest(void *d,ScenarioEvent *previous) /* 0x0044BAF0 */
{return (ScenarioEvent *)(uintptr_t)RequestNext(d,previous);}
static uint8_t WorldRequestProgress(void *d,ScenarioEvent *e,int32_t *route,
    int32_t *percent,uint8_t *ours,int32_t *extra) /* 0x00449750 */
{
    WindowsAdvisors *const a=d;
    return RequestTroopProgress(&a->worldRequestStatus,e,route,percent,ours,extra);
}
static void WorldCityTrade(void *d) /* 0x0052DB10 */
{WindowsAdvisors *const a=d;EmpireWindowDrawCityTradeLive(&a->worldTrade);}
static void WorldRouteInfo(void *d) /* 0x0052E610 */
{WindowsAdvisors *const a=d;EmpireWindowDrawRouteInfo(&a->worldState,&a->worldOps);}
static void WorldRefreshScroll(void *d) /* 0x00442800 */
{WindowsAdvisors *const a=d;EmpireCheckScrollBoundariesBorrowed(&a->worldScroll);}

/* Bind every owner of the window 0x14 draw and input; 0 when a saved cell is missing. */
static int32_t BindWorldMap(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    ScenarioEventManager *const manager=EventManager(a);
    EmpireRoute *const routes=saved->destinations[ChunkEmpireRoutes];
    int32_t *const scrollX=saved->destinations[ChunkEmpireScrollX];
    int32_t *const scrollY=saved->destinations[ChunkEmpireScrollY];
    int32_t *const selectedObject=saved->destinations[ChunkSelectedEmpireObject];
    int32_t *const selectedCity=&a->worldSelectedCity;
    a->worldSelectedObject=selectedObject;a->worldSelectedCityCell=selectedCity;
    const EmpireTradeAmounts *const limits=saved->destinations[ChunkTradeLimits];
    const EmpireTradeAmounts *const traded=saved->destinations[ChunkTradeAmounts];
    const int32_t *const groups=(const int32_t *)(const void *)&h->spriteTags[0].imageIndex;
#define WORLD_GROUP(group) (groups+(group)*2)
    if(manager==NULL||routes==NULL||scrollX==NULL||scrollY==NULL||selectedObject==NULL||
        limits==NULL||traded==NULL||a->request.cities==NULL||h->spriteImages==NULL||
        h->loadedLibraries==NULL||a->imageState==NULL||a->imageClip==NULL) return 0;
    EmpireObjectRecord *const objects=saved->view.empireObjects;
    a->worldDraw=(WindowDrawOperations){.userData=a,.sprite=WorldSprite,
        .centered=WorldCentered,.text=WorldText,.number=WorldNumber,
        .fillRect=DialogFill};
    a->worldScroll=(EmpireScrollBorrowedBounds){scrollX,scrollY,&worldContentWidth,
        &worldContentHeight,&worldInsetX,&worldInsetY,&worldInsetBottom,
        &h->graphics.renderWidth,&h->graphics.renderHeight};
    a->worldTravel=(RequestTravelContext){objects,a->request.cities,
        routes};
    a->worldRequestStatus=(RequestStatusContext){
        .events=manager->events,
        .eventCount=&manager->count,
        .players=saved->view.players,
        .currentPlayer=(const uint32_t *)(const void *)saved->view.currentPlayer,
        .objects=a->worldTravel.objects,.cities=a->worldTravel.cities,
        .routes=a->worldTravel.routes,.travel=&a->worldTravel};
    a->worldMap=(EmpireMapLive){.g=&a->globals,.draw=&a->worldDraw,
        .animation=&a->worldAnimation,.routeAnimation=&a->worldRouteAnimation,
        .displayWidth=&h->graphics.renderWidth,.displayHeight=&h->graphics.renderHeight,
        .insetX=&worldInsetX,.insetY=&worldInsetY,.insetBottom=&worldInsetBottom,
        .contentWidth=&worldContentWidth,.contentHeight=&worldContentHeight,
        .viewWidth=&a->imageState->cropWidth,.viewHeight=&a->imageState->cropHeight,
        .scrollX=scrollX,.scrollY=scrollY,.drawScrollX=&a->imageState->cropX,
        .drawScrollY=&a->imageState->cropY,.clipLeft=&a->imageClip->clipXMin,
        .clipTop=&a->imageClip->clipYMin,.clipRight=&a->imageClip->clipXMax,
        .clipBottom=&a->imageClip->clipYMax,.background=WORLD_GROUP(ImageGroupEmpireMap),
        .pixelMode=(const int32_t *)(const void *)&h->spritePixels.pixelMode,
        .font=WORLD_GROUP(ImageGroupFontSmall),
        .imageCount=(const int32_t *)(const void *)&h->loadedLibraries->nextImage,
        .banner=WORLD_GROUP(ImageGroupEmpireBanner),.dots=WORLD_GROUP(ImageGroupMinimapOverlay),
        .ship=WORLD_GROUP(ImageGroupEmpireSeaTrade),.land=WORLD_GROUP(ImageGroupEmpireLandTrade),
        .window=a->currentWindow,.editorNames=&h->settings.classicalNames,
        .expanded=&a->worldEditorZero,.selectedObject=&a->worldEditorZero,
        .selectedRoute=&a->worldEditorRoute,.empireTool=&a->worldEditorZero,
        .objects=objects,.routes=routes,
        .cities=a->request.cities,.images=h->spriteImages,.markers=a->worldMarkers,
        .markerCount=&a->worldMarkerCount,.suffix=worldObjectSuffix,
        .dashBlink=WorldDashBlink,.dashedRect=WorldDashedRect,
        .cityRouteProbe=WorldCityForObject,.textMeasure=WorldTextWidth,
        .nextFrame=WorldNextFrame,
        .nextInvasion=WorldNextInvasion,.eventRunning=WorldEventRunning,
        .monthsRemaining=WorldMonthsRemaining,.nextRequest=WorldNextRequest,
        .requestProgress=WorldRequestProgress};
    a->worldOps=(EmpireWindowOperations){.userData=a,.image=WorldSprite,
        .centered=WorldCentered,.cityTrade=WorldCityTrade,.routeInfo=WorldRouteInfo,
        .multiline=WorldMultiline};
    a->worldState=(EmpireWindowState){.originX=a->globals.originX,
        .originY=a->globals.originY,.screenWidth=a->globals.screenWidth,
        .screenHeight=a->globals.screenHeight,.borderImageBase=WORLD_GROUP(ImageGroupEmpireBorder),
        .fontTitle=WORLD_GROUP(ImageGroupFontTitle),.editorActive=&h->editorActive,
        .selectedObject=selectedObject,.selectedCity=selectedCity,
        .editorNames=&h->settings.classicalNames,
        .objects=(const EmpireObjectRecord *)(const void *)objects,
        .cities=(const EmpireCityRecord *)(const void *)a->request.cities,
        .fontNormal=WORLD_GROUP(ImageGroupFontBlack),.selectedRoute=&a->worldSelectedRoute,
        .windowId=a->currentWindow,.markers=a->worldMarkers,.events=manager->events,
        .eventCount=&manager->count};
    a->worldTradeOps=(EmpireCityTradeOperations){.userData=a,.centered=WorldCentered,
        .text=WorldText,.number=WorldNumber,.amount=WorldAmount,.inset=WorldInset,
        .image=WorldSprite,.line=WorldLine,.border=WorldBorder};
    a->worldTrade=(EmpireCityTradeLive){.selectedObject=selectedObject,
        .selectedCity=selectedCity,.screenWidth=a->globals.screenWidth,
        .screenHeight=a->globals.screenHeight,.originX=a->globals.originX,
        .originY=a->globals.originY,.fontBlack=WORLD_GROUP(ImageGroupFontBlack),
        .fontSmall=WORLD_GROUP(ImageGroupFontSmall),.resourceImages=WORLD_GROUP(ImageGroupResources),
        .arrowImages=WORLD_GROUP(ImageGroupEmpireArrows),.focusSecondary=&a->worldRouteFocus,
        .textWidth=a->globals.textWidth,.objects=objects,.cities=a->request.cities,
        .limits=limits,.traded=traded,.routes=(const EmpireRoute *)(const void *)routes,
        .players=saved->view.players,
        .currentPlayer=(const int32_t *)(const void *)saved->view.currentPlayer,
        .numberSuffix=worldNumberSuffix,.draw=&a->worldTradeOps};
    /* 0x00407A10 writes the one distance pair 0x00D3B4FC/0x00D3B4F8. */
    int32_t *worldDistanceX=NULL,*worldDistanceY=NULL;
    WindowsSimulationDistanceCells(a->simulation,&worldDistanceX,&worldDistanceY);
    if(worldDistanceX==NULL){worldDistanceX=&a->worldDistanceX;worldDistanceY=&a->worldDistanceY;}
    a->worldHit=(EmpireHitTestView){.rightWentDown=&h->gameInput->mouse.rightButtonPressed,
        .mouseX=&h->gameInput->mouse.logicalX,.mouseY=&h->gameInput->mouse.logicalY,
        .windowWidth=&h->graphics.renderWidth,.windowHeight=&h->graphics.renderHeight,
        .horizontalInset=&worldInsetX,.topInset=&worldInsetY,.bottomInset=&worldInsetBottom,
        .scrollX=scrollX,.scrollY=scrollY,.expandedLayout=&a->worldEditorZero,
        .objects=(const EmpireObjectRecord *)(const void *)objects,.markers=a->worldMarkers,
        .markerCount=&a->worldMarkerCount,.distanceX=worldDistanceX,
        .distanceY=worldDistanceY,.redrawRequested=&h->graphics.redrawRequested};
#undef WORLD_GROUP
    return 1;
}

/* 0x00559890: the commerce page's world map button runs 0x00409FA0 and redraws. */
static void WorldMapShow(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const TutorialCompletionContext *const tutorial=
        WindowsSimulationTutorialCompletion(a->simulation);
    WindowsCityMessages *const messages=WindowsSimulationCityMessages(a->simulation);
    CityWarningContext *const warnings=WindowsSimulationCityWarnings(a->simulation);
    const uint32_t *const notAvailable=saved->destinations[ChunkTutorialCounter];
    /* 0x00409FA0 posts the not-available warning before it touches the
       empire map, so a mission without empire data still shows it. */
    const int32_t bound=BindWorldMap(a);
    const int32_t warningOnly=h->editorActive!=1u&&
        h->settings.isCustomScenario==0&&notAvailable!=NULL&&*notAvailable!=0u;
    if((!bound&&!warningOnly)||tutorial==NULL||messages==NULL||warnings==NULL||notAvailable==NULL) {
        AdvisorUnhosted(a,1u,"0x00559890 (world map owners unbound)");
        return;
    }
    uint32_t markerCount=(uint32_t)a->worldMarkerCount;
    a->routeSecondaryText.catalog=h->textSelection.catalog;
    const EditorCityRouteLiveContext c={.editorActive=&h->editorActive,
        .customScenario=&h->settings.isCustomScenario,.tutorialCounter=notAvailable,
        .displayMode=EditorRouteDisplayMode(a),.currentWindow=a->currentWindow,
        .messageBox=a->messageBox,.messageBoxOperations=a->messageBoxOperations,
        .redraw=&h->graphics.redrawRequested,.selectedRoute=&a->worldSelectedRoute,
        .worldMarkerCount=&markerCount,.cityMapKind=&a->worldEditorKind,
        .cityMapActive=&a->worldEditorActive,.tutorialFlags=tutorial->flags,
        .selectedMission=tutorial->missionId,.tutorialRules=tutorial->rules,
        .nextWindow=&messages->previousWindow,.primaryText=&h->textSelection,
        .secondaryText=&a->routeSecondaryText,.warnings=warnings,.tutorial=tutorial,
        .scroll=&a->worldScroll};
    EditorCityEnter(&c);
    h->currentWindowId=*a->currentWindow;
    a->worldMarkerCount=(int32_t)markerCount;
    h->graphics.redrawRequested=1;
    a->shown=0;
}
/* 0x00409520 = 0x0040A090: outside the editor the map returns to the city. */
static void WorldMapHide(WindowsAdvisors *a)
{
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const uint32_t *const point=(const uint32_t *)(const void *)
        MissionSceneInitialize(a->scene)->currentClimate;
    int16_t *const committed=&saved->view.metadata->environment;
    MapViewPoint *const points=saved->destinations[ChunkEmpireCitySlots];
    int16_t committedCell=0;
    const SmallButtonMapViewBorrowedState s={.enabled=&a->host->editorActive,
        .selectedMapPoint=point,.scrollXWord=a->worldScroll.x,
        .scrollYWord=a->worldScroll.y,.committedMapPoint=committed!=NULL?committed:&committedCell,
        .mapPoints=points,.currentWindow=a->currentWindow,
        .redrawRequested=&a->host->graphics.redrawRequested,
        .refreshMapPoint=WorldRefreshScroll,.userData=a};
    SmallButtonCommitMapViewBorrowed(&s);
}
static int32_t WorldMapFrame(WindowsAdvisors *a,const CameraScrollInput *scroll)
{
    WindowsStartupHost *const h=a->host;
    if(!BindWorldMap(a)) {
        AdvisorUnhosted(a,1u<<20,"window 0x14 (world map owners unbound)");
        return 0;
    }
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        EmpireWindowDrawFrame(&a->worldState,&a->worldOps);
        h->graphics.redrawRequested=0;
    }
    uint8_t *const uiRedraw=WindowsCityUiRedrawCell(h);
    if(uiRedraw!=NULL) *uiRedraw=1; /* E38DC9 */
    EmpireMapDrawLive(&a->worldMap);
    EmpireWindowDrawFrame(&a->worldState,&a->worldOps);
    EmpireWindowDrawCityName(&a->worldState,&a->worldOps);
    const int32_t w=*a->globals.screenWidth,hh=*a->globals.screenHeight;
    const int32_t bx[3]={20,w-44,24},by[3]={hh-44,hh-44,hh-110};
    for(int32_t i=0;i<3;++i)
        a->draw.imageButtons(a->draw.userData,bx[i],by[i],&a->worldButtons[i],1);
    /* Input. */
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    if(scroll!=NULL) {
        EmpireScrollMap(&a->worldScroll,
            CameraScrollDirection(scroll));
    }
    a->input.cursorX=mouse->logicalX;a->input.cursorY=mouse->logicalY;
    a->input.leftPressed=mouse->leftButtonPressed;
    a->input.rightPressed=mouse->rightButtonPressed;
    a->input.leftDown=mouse->leftButtonDown;
    a->input.userData=a;a->input.dispatch=Dispatch;
    for(int32_t i=0;i<3;++i) {
        /* 4D9A3F: tips 10/11/12 (5C7CE8/5C7D10/5C7D38), each before its button. */
        WindowsCityUiImageTooltip(h,bx[i],by[i],&a->worldButtons[i],1,10+i);
        if(ImageButtonsHandleMouse(bx[i],by[i],&a->worldButtons[i],1,4,&a->input)!=0)
            return 1;
    }
    if(mouse->leftButtonPressed!=0&&mouse->logicalX>=worldInsetX&&
        mouse->logicalX<h->graphics.renderWidth-2*worldInsetX&&mouse->logicalY>=worldInsetY&&
        mouse->logicalY<h->graphics.renderHeight-worldInsetBottom-worldInsetY) {
        EmpireFindNearestTarget(&a->worldHit,a->worldSelectedObject,
            &a->worldSelectedRoute);
        h->graphics.redrawRequested=1;
    }
    if(mouse->rightButtonPressed!=0) {
        *a->worldSelectedObject=0;a->worldSelectedRoute=-1;
        h->graphics.redrawRequested=1;
    } else {
        const int32_t selected=*a->worldSelectedObject;
        if(selected!=0&&a->worldTrade.objects[selected-1].kind==EmpireObjectCity) {
            const int32_t city=WorldMapGetCityForObject(a->worldTrade.cities,selected-1);
            *a->worldSelectedCityCell=city;
            const EmpireCityRecord *const r=&a->worldTrade.cities[city];
            if((r->kind==EmpireCityPharaohTrade||r->kind==EmpireCityEgyptianTrade||r->kind==EmpireCityForeignTrade)&&r->isOpen==0) {
                /* 0x005C3DA0 at ((w-500)/2,h-105): open the trade route (0x00409490). */
                const int32_t ox=(w-500)/2,oy=hh-105;
                a->worldRouteFocus=WindowsCityUiGenericFocus(h,ox,oy,
                    &a->worldOpenRoute,1,*a->currentWindow);
                GenericButtonInputState *const g=&a->genericInput;
                g->originX=ox;g->originY=oy;
                g->cursorX=mouse->logicalX;g->cursorY=mouse->logicalY;
                g->leftDown=mouse->leftButtonDown;g->leftPressed=mouse->leftButtonPressed;
                g->leftReleased=mouse->leftButtonReleased;g->rightDown=mouse->rightButtonDown;
                g->rightPressed=mouse->rightButtonPressed;g->rightReleased=mouse->rightButtonReleased;
                g->actionContext=a;
                if(GenericButtonsHandleMouse(g,&a->worldOpenRoute,1)!=0) return 1;
            }
        }
    }
    if(mouse->rightButtonReleased!=0) WorldMapHide(a); /* E38DF8 */
    return 1;
}
/* Open trade route (0x00409490 asks, 0x004022D0 pays) over the shared C of
   game/editor/PopupActions.c; its city view starts 4 bytes into each 0x6A
   record of 0x0077DE00 (route +4, open +5, cost +0x4E). */
static void WorldPayRoute(void *d,int32_t player,int32_t amount) /* 0x004E9680 */
{
    WindowsAdvisors *const a=d;
    FinanceProcessConstruction(MissionSceneStorage(a->scene)->view.players,
        &a->host->editorActive,player,amount);
}
static void WorldBuildMenu(void *d) /* 0x00404350 */
{WindowsAdvisors *const a=d;BuildMenuUpdate(MissionSceneBuildMenuLive(a->scene));}
static void WorldBuildButtons(void *d) /* 0x004051A0 */
{WindowsAdvisors *const a=d;SidebarUpdateBuildButtons(MissionSceneBuildMenuLive(a->scene));}
static void WorldOpenRouteConfirm(const void *context);
static void WorldPaymentDialog(void *d,int32_t message,enum EditorDialogAction action,
    int32_t style) /* 0x004264D0 */
{
    WindowsAdvisors *const a=d;
    WindowsStartupHost *const h=a->host;
    a->popup.currentWindow=*a->currentWindow;
    a->popup.originX=h->graphics.uiOriginX;a->popup.originY=h->graphics.uiOriginY;
    if(action==EditorDialogConfirmCityPayment)
        PopupWindowOpenContext(&a->popup,(uint32_t)message,WorldOpenRouteConfirm,
            a,(uint32_t)style);
    else PopupWindowOpen(&a->popup,(uint32_t)message,PopupNoOperation,(uint32_t)style);
    *a->currentWindow=a->popup.currentWindow;
    h->graphics.redrawRequested=1;
    advisorPopupActive=1;a->shown=0;
}
static EditorPopupState WorldPaymentState(WindowsAdvisors *a)
{
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const EmpireRoute *const routes=saved->destinations[ChunkEmpireRoutes];
    return (EditorPopupState){
        .cities=saved->view.empireCities,
        .selectedCity=(uint32_t)*a->worldSelectedCityCell,
        .selectedPlayer=(uint32_t)*saved->view.currentPlayer,
        .familyExists=a->popup.popupFlag, /* D3B439 */
        .popupResult=a->popup.previousWindow, /* 70570C */
        .players=saved->view.players,
        .routes=routes,
        .applyFinance=WorldPayRoute,.refreshFinance=WorldBuildMenu,
        .refreshCity=WorldBuildButtons,.showDialog=WorldPaymentDialog,.userData=a};
}
static void WorldOpenRouteAction(void *d) /* 0x00409490 */
{
    WindowsAdvisors *const a=d;
    EditorPopupState s=WorldPaymentState(a);
    if(s.routes==NULL) return;
    EditorRequestCityPayment(&s);
}
/* 0x004022D0: on accept pay the cost, open the city and continue to window 0x26. */
static void WorldOpenRouteConfirm(const void *context)
{
    WindowsAdvisors *const a=(WindowsAdvisors *)(uintptr_t)context;
    EditorPopupState s=WorldPaymentState(a);
    EditorConfirmCityPayment(&s);
    a->popup.previousWindow=(uint8_t)s.popupResult;
    if(s.redrawRequested!=0) a->host->graphics.redrawRequested=1;
}
/* Window 0x26 (trade route opened): background 0x00525B90; foreground the image
   buttons 0x005C7D60 (commerce overseer at 92,248 and back to the map 0x00409530 at
   522,252, tips from 10 through 0x00425BC0 at the UI origin). */
static int32_t TradeOpenedFrame(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    if(!BindWorldMap(a)) return 0;
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        WindowsCityUiDrawTradeRouteOpened(h,a->worldTrade.cities,
            a->worldSelectedCityCell);
        h->graphics.redrawRequested=0;
    }
    h->graphics.redrawRequested=1;
    const int32_t ox=h->graphics.uiOriginX,oy=h->graphics.uiOriginY;
    a->draw.imageButtons(a->draw.userData,ox,oy,a->tradeOpenedButtons,2);
    WindowsCityUiImageTooltip(h,ox,oy,a->tradeOpenedButtons,2,10);
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    a->input.cursorX=mouse->logicalX;a->input.cursorY=mouse->logicalY;
    a->input.leftPressed=mouse->leftButtonPressed;
    a->input.rightPressed=mouse->rightButtonPressed;
    a->input.leftDown=mouse->leftButtonDown;
    a->input.userData=a;a->input.dispatch=Dispatch;
    (void)ImageButtonsHandleMouse(ox,oy,a->tradeOpenedButtons,2,4,&a->input);
    return 1;
}
/* 0x00409510: the help button shows message 0x20 through 0x004C5BF0(0x20,1,0). */
static void HostWorldMapHelp(WindowsAdvisors *a)
{
    const CityMessageQueueContext *const q=WindowsSimulationMessageQueue(a->simulation);
    if(q==NULL||q->dialog==NULL||q->layouts==NULL) {
        AdvisorUnhosted(a,1u<<22,"0x00409510 (message 0x20, queue unbound)");
        return;
    }
    MessageDialogOpenState dialog=*q->dialog;
    a->host->currentWindowId=*a->currentWindow;
    MessageDialogShow(&dialog,0x20,1,0);
    *a->currentWindow=a->host->currentWindowId;
    a->host->graphics.redrawRequested=1;
}

/* 4D71C0 case 0x43: 0x004191F0 alone over the frozen city; foreground
   0x00419DB0; input 0x004D8310: the generic buttons 0x005C65D0 at the dialog
   panel F53DB8/F53DB4, three when the mission id (E38EA8) is 2 or more, a
   custom scenario (E38EBC) or the campaign (E38EA9) is set, else one. */
static void VictoryPanel(void *d,int32_t x,int32_t y,int32_t w,int32_t h)
{WindowsAdvisors *a=d;a->draw.panel(a->draw.userData,x,y,w,h);}
static void VictoryLargeLabel(void *d,int32_t id,int32_t x,int32_t y,int32_t w,int32_t focused)
{WindowsCityUiDrawLargeLabel(((WindowsAdvisors *)d)->host,id,x,y,w,focused);}
static void VictoryCentered(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,int32_t color)
{WindowsAdvisors *a=d;a->draw.centered(a->draw.userData,group,entry,x,y,width,font,(uint16_t)color,0,0);}
/* 0x004EA880 over 0x00EA17FC, 0x00EA1380, 0x00784C48 and the current
   player's goal 0x00EA6018. */
static int32_t VictoryDefeatOptions(void *d)
{
    WindowsAdvisors *const a=d;
    WindowsSimulationNewGameCellsContext cells;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    int32_t enabledFallback=0;
    const int32_t goal=saved->view.players[*saved->view.currentPlayer].difficulty;
    WindowsSimulationNewGameCells(a->simulation,&cells);
    return NativeDefeatState(
        cells.populationFailure!=NULL?*cells.populationFailure:0,
        a->host->replayAvailable,saved->view.metadata!=NULL?
            saved->view.metadata->survivalMode:enabledFallback,goal);
}
static int32_t VictoryDialogFrame(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    WindowsSimulationNewGameCellsContext cells;
    WindowsSimulationNewGameCells(a->simulation,&cells);
    if(cells.outcome==NULL) return 0;
    const VictoryDialogOperations ops={a,VictoryPanel,VictoryLargeLabel,
        VictoryCentered,VictoryDefeatOptions};
    VictoryDialogState st={.originX=h->graphics.uiOriginX,
        .originY=h->graphics.uiOriginY,.screenWidth=h->graphics.screenWidth,
        .screenHeight=h->graphics.screenHeight,.victoryState=*cells.outcome,
        .focusedButton=a->focus,.missionId=h->settings.missionId,
        .scenarioMode=h->settings.isCustomScenario,.campaignMode=h->settings.campaign,
        .largeFont=a->globals.fonts[10],.blackFont=a->globals.fonts[0], /* F56FB4, F56F8C */
        .panelX=&a->victoryPanelX,.panelY=&a->victoryPanelY,
        .viewX=&a->viewX,.viewY=&a->viewY,.viewWidth=&a->viewWidth,
        .viewHeight=&a->viewHeight,.labelFocused=&a->victoryLabelFocused};
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        VictoryDialogDrawBackground(&st,&ops);
        h->graphics.redrawRequested=0;
    }
    UiRedrawSet(h,1);
    VictoryDialogDrawForeground(&st,&ops);
    UiRedrawSet(h,0);
    const int32_t count=h->settings.missionId>=2||h->settings.isCustomScenario!=0||
        h->settings.campaign!=0?3:1;
    const int32_t x=a->panelX,y=a->panelY;
    a->panelX=a->victoryPanelX;a->panelY=a->victoryPanelY;
    (void)LaborGeneric(a,a->victoryButtons,count);
    a->panelX=x;a->panelY=y;
    return 1;
}

/* ---- Mission end: window 0x42 after the victory video, then 0x33 ---- */
/* 0x005D19D4, read from the pinned EXE: 37 rows of eight WORDs. The score
   0x0041C380 adds the first WORD of the row of each completed monument kind. */
static const int16_t missionEndMonumentPoints[37*8]={
    0,0,1,1,0,24,25,20, 4,1,1,1,1,24,25,20, 10,1,1,2,0,12,25,20, 4,1,1,2,1,12,25,20,
    12,1,1,2,2,12,25,20, 26,1,1,2,3,12,25,20, 48,1,1,2,4,12,25,20, 80,1,1,3,0,24,0,20,
    3,1,1,3,1,24,0,20, 9,1,1,3,2,24,0,20, 20,1,1,3,3,24,0,20, 36,1,1,3,4,24,0,20,
    60,1,1,4,0,24,25,20, 4,1,1,4,1,24,25,20, 12,1,1,4,2,24,25,20, 26,1,1,4,3,24,25,20,
    48,1,1,4,4,24,25,20, 80,1,1,5,0,12,0,0, 2,1,1,5,1,12,0,0, 3,1,1,5,2,12,0,0,
    11,1,2,1,0,24,20,0, 10,0,2,2,0,26,20,0, 1,0,2,2,1,26,20,0, 3,0,2,3,0,30,20,0,
    4,1,2,4,0,30,20,0, 5,1,2,4,1,30,20,0, 5,1,2,4,2,30,20,0, 5,1,2,5,0,35,20,0,
    8,1,2,6,0,35,29,20, 12,1,2,7,0,35,26,20, 10,1,2,8,0,30,25,20, 5,1,2,9,0,30,25,20,
    5,1,2,10,0,33,34,11, 4,1,2,11,1,33,34,11, 12,1,2,12,2,33,34,11, 26,1,2,13,3,33,34,11,
    48,1,2,14,0,20,30,0
};
/* 0x0041C380's (building, 0) progress calls by monument type, over the same
   monument contexts as 0x0040CF20. */
static int32_t MissionEndProgress(void *d,int32_t type,int32_t building)
{
    WindowsAdvisors *const a=d;
    if(!a->monumentsBound) {
        AdvisorUnhosted(a,524288u,"0x0041C380 monument progress (monument contexts unbound)");
        return 0;
    }
    switch(type) {
    case SunTemple: return monumentSunTemple(a,building,0);         /* 0x00542AD0 */
    case Mausoleum: return monumentMausoleum(a,building,0);          /* 0x004DF040 */
    case AlexandriaLibrary: return monumentLibrary(a,building,0);    /* 0x0040D940 */
    case Caesareum: return monumentCaesareum(a,building,0);          /* 0x00417050 */
    case Lighthouse: return monumentLighthouse(a,building,0);        /* 0x004E6710 */
    case SmallRoyalTomb: return monumentSmallTomb(a,building,0);    /* 0x00545740 */
    case AbuSimbel: return monumentAbuSimbel(a,building,0);         /* 0x00401540 */
    case MediumRoyalTomb: return monumentMediumTomb(a,building,0);  /* 0x00558BE0 */
    case LargeRoyalTomb: return monumentLargeTomb(a,building,0);    /* 0x00555E80 */
    case GrandRoyalTomb: return monumentGrandTomb(a,building,0);    /* 0x0054F470 */
    default: return 0;
    }
}
/* 0x004F1310 report of the pyramid; 0x0041C380 reads its percentage +0x34. */
static int32_t MissionEndPyramid(void *d,int32_t building)
{
    WindowsAdvisors *const a=d;
    PyramidProgressReport r;
    if(!a->monumentsBound) {
        AdvisorUnhosted(a,524288u,"0x0041C380 pyramid progress (monument contexts unbound)");
        return 0;
    }
    memset(&r,0,sizeof r);
    PyramidBuildProgressReport(a->provisions.pyramid,building,&r);
    return r.percent;
}
static int32_t MissionEndScore(void *d,int32_t months) /* 0x0041C380 */
{
    WindowsAdvisors *const a=d;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const CityScoreContext c={saved->view.buildings,
        saved->view.players,
        (const uint32_t *)(const void *)saved->view.currentPlayer,missionEndMonumentPoints};
    const CityScoreOperations o={a,MissionEndPyramid,MissionEndProgress};
    return CityScore(&c,&o,months);
}
static void MissionEndLanguage(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,int32_t color) /* 0x004CCBB0 */
{WindowsAdvisors *a=d;a->draw.text(a->draw.userData,group,entry,x,y,font,(uint16_t)color,0,0);}
static int32_t MissionEndCountMonuments(void *d) /* 0x004192B0 */
{
    WindowsAdvisors *const a=d;
    MonumentBuildRequirements *const req=MissionSceneBuildMenuLive(a->scene)->monuments;
    if(req==NULL) return 0;
    const VictoryMonumentState st={req,a->victoryPanelX,a->victoryPanelY,a->globals.fonts[0]};
    const VictoryMonumentOperations o={a,MissionEndLanguage};
    return VictoryCountFinishedMonuments(&st,&o);
}
/* The player cells 0x004194C0 reads per result row: culture +0x42CC,
   prosperity +0x42D0, kingdom +0x42D8, population +0x24, treasury +0x0C. */
static int32_t MissionEndRating(void *d,int32_t text)
{
    const CityRecord *const p=AdvisorPlayer(d);
    return text==0?p->cultureRating:text==1?p->prosperityRating:text==3?p->kingdomRating:
        text==4?p->population:p->treasury;
}
static int32_t MissionEndDifficulty(void *d)
{
    return AdvisorPlayer(d)->difficulty;
}
static int32_t MissionEndTransitionText(void *d) /* 0x004181A0 */
{
    WindowsStartupHost *const h=((WindowsAdvisors *)d)->host;
    return MissionTransitionTextId(&h->campaignIndex,&h->settings,
        h->settings.isCustomScenario);
}
static const char *MissionEndString(void *d,int32_t group,int32_t entry) /* 0x004CC110 */
{
    WindowsStartupHost *const h=((WindowsAdvisors *)d)->host;
    TextSelect(&h->textSelection,group,entry);
    return h->textSelection.current;
}
static void MissionEndExpand(void *d,const char *source,char *out,int32_t size) /* 0x00448370 */
{
    WindowsAdvisors *const a=d;
    WindowsEventText *const text=WindowsEventTextBind(a->host,
        MissionSceneStorage(a->scene),MissionSceneMessages(a->scene));
    if(text==NULL) {
        AdvisorUnhosted(a,1048576u,"0x00448370 (EVENTMSG.TXT unavailable)");
        if(size>0) (void)strncpy_s(out,(size_t)size,source,_TRUNCATE);
        return;
    }
    EventTextExpand(WindowsEventTextTokens(),
        WindowsEventTextOperations(text),source,out,size);
}
static void MissionEndInner(void *d,int32_t x,int32_t y,int32_t w,int32_t h)
{WindowsAdvisors *a=d;a->draw.innerPanel(a->draw.userData,x,y,w,h,0,0);}
static void MissionEndMultiline(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,int32_t color) /* 0x004CCFD0 */
{WindowsCityUiDrawMultiline(((WindowsAdvisors *)d)->host,group,entry,x,y,width,
    font,(uint16_t)color,0,0);}
static void MissionEndNumber(void *d,int32_t value,int32_t x,int32_t y,int32_t font,int32_t color)
{   /* 0x004CCE00 with prefix '@' (none) and the suffix " " at 0x0057C048 */
    WindowsAdvisors *a=d;
    a->draw.number(a->draw.userData,value,'@'," ",x,y,font,(uint16_t)color,0,0);
}
static void MissionEndText(void *d,const char *text,int32_t x,int32_t y,int32_t width,
    int32_t font,int32_t color) /* 0x004CD010 */
{WindowsCityUiDrawWrappedString(((WindowsAdvisors *)d)->host,
    (const uint8_t *)text,x,y,width,font,(uint16_t)color);}

/* The high-score file write 0x004C58D0 ("wb", 0x1DB0 bytes). */
static void *MissionEndOpen(const char *path,const char *mode)
{FILE *f=NULL;return fopen_s(&f,path,mode)==0?f:NULL;}
static uint32_t MissionEndWrite(void *data,uint32_t size,uint32_t count,void *file)
{return (uint32_t)fwrite(data,size,count,file);}
static int32_t MissionEndClose(void *file){return fclose(file);}
static void MissionEndSaveScores(void *context,HighScoreRecord *records,const char *path)
{
    static const BuildingFileBindings files={"wb",MissionEndOpen,MissionEndWrite,
        MissionEndClose};
    (void)context;
    (void)BuildingFileTransferRecord(&files,records,path);
}
static int32_t MissionEndCompare(void *d,const char *x,const char *y) /* 0x00562370 */
{(void)d;return _stricmp(x,y);}
static void MissionEndStore(void *d,int32_t index,int32_t count,int32_t score,int32_t months)
{   /* 0x004C5970 into the table 0x00D38708 */
    WindowsAdvisors *const a=d;
    WindowsStartupHost *const h=a->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const HighScoreStoreLiveState s={h->highScores->records,
        saved->view.players,saved->view.currentPlayer,
        h->settings.playerName,"save\\highscore.jas",MissionEndSaveScores,NULL};
    HighScoreStoreLive(&s,index,count,score,months);
}
static const char *MissionEndRecordPath(void *d) /* 0x00516A20 */
{
    WindowsAdvisors *const a=d;
    return PlayerRecordPath(a->profilePath,a->host->settings.playerName);
}
static uint8_t MissionEndSaveProfile(void *campaign,const char *path) /* 0x0041B8A0 */
{
    WindowsAdvisors *const a=campaign;
    (void)path;
    WindowsStartupHostSaveProfile(a->host);
    return 1;
}
static void MissionEndBaseline(void *d,int32_t index,int32_t count,int32_t score,int32_t months)
{   /* 0x0041C600 into the campaign records 0x007009DC */
    WindowsAdvisors *const a=d;
    WindowsStartupHost *const h=a->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    const MissionResultContext c={
        (MissionResultRecordContext *)(void *)h->campaign.missionRecords,
        saved->view.players,
        (const uint32_t *)(const void *)saved->view.currentPlayer,h->settings.playerName,
        a,a,MissionEndRecordPath,MissionEndSaveProfile};
    MissionResultRecord(&c,index,count,score,months);
}
/* Window 0x42 input 0x004D8310: clear 0x007028F4, the high-score pass
   0x004C5A40, then the timed transition 0x0041AA20 to 0x33 after 1000 ms. */
static int32_t MissionEndTransitionFrame(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    WindowsSimulationConstruction cons;
    WindowsSimulationBindConstruction(a->simulation,&cons);
    a->shown=0;
    a->endTransitionFlag=0;
    if(h->highScores==NULL||h->highScoresOperations==NULL||a->victoryCheated==NULL||
        cons.year==NULL||cons.month==NULL||cons.scenarioStartYear==NULL)
        AdvisorUnhosted(a,2097152u,"0x004C5A40 (high-score cells)");
    else {
        HighScoreUpdateContext c={.disabled=&h->settings.isCustomScenario,
            .year=cons.year,.month=cons.month,.startYear=cons.scenarioStartYear,
            .oneShot=a->victoryCheated,.mission=&h->settings.missionId,
            .status=&a->highScoreResult,.family=h->settings.playerName,
            .previousFamily=a->previousFamily,.scores=h->highScores,
            .baseline=(const HighScoreRecord *)(const void *)h->campaign.missionRecords,
            .operations=h->highScoresOperations,.user=a,.score=MissionEndScore,
            .count=MissionEndCountMonuments,.compare=MissionEndCompare,
            .update=MissionEndStore,.updateBaseline=MissionEndBaseline};
        HighScoreUpdateLive(&c);
    }
    WindowsTimedWindowStart(a->currentWindow,&h->graphics.redrawRequested,2,
        WindowMissionEnd,1000);
    return 1;
}
/* Window 0x33: 4D71C0 draws 0x004194C0 alone; a won mission advances on a
   right release (E38DF8) through 0x00418640. */
static int32_t MissionEndFrame(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    WindowsSimulationNewGameCellsContext cells;
    WindowsSimulationConstruction cons;
    WindowsSimulationNewGameCells(a->simulation,&cells);
    WindowsSimulationBindConstruction(a->simulation,&cons);
    if(cells.outcome==NULL||cons.year==NULL||cons.month==NULL||cons.scenarioStartYear==NULL)
        return 0;
    const int32_t mission=h->settings.missionId;
    const char *const best=h->highScores!=NULL&&mission>=0&&mission<HighScoreCapacity?
        h->highScores->records[mission].family:""; /* 0x00D38710 + mission*0x4C */
    VictoryScreenState st={.originX=h->graphics.uiOriginX,
        .originY=h->graphics.uiOriginY,.screenWidth=h->graphics.screenWidth,
        .screenHeight=h->graphics.screenHeight,.victoryState=*cells.outcome,
        .scenarioStartYear=*cons.scenarioStartYear,.currentYear=*cons.year,
        .currentMonth=*cons.month,.highScoreResult=a->highScoreResult,
        .playerName=h->settings.playerName,.previousHighScoreName=a->previousFamily,
        .missionHighScoreName=best,.largeFont=a->globals.fonts[10],  /* F56FB4 */
        .whiteFont=a->globals.fonts[4],.blackFont=a->globals.fonts[0], /* F56F9C, F56F8C */
        .textWidth=a->globals.textWidth,.textHeight=h->textInput.drawing.cursorY,.panelX=&a->victoryPanelX,
        .panelY=&a->victoryPanelY,.viewX=&a->viewX,.viewY=&a->viewY,
        .viewWidth=&a->viewWidth,.viewHeight=&a->viewHeight};
    const VictoryScreenOperations ops={a,VictoryDefeatOptions,MissionEndScore,
        MissionEndTransitionText,MissionEndRating,MissionEndDifficulty,
        MissionEndCountMonuments,MissionEndString,MissionEndExpand,VictoryPanel,
        MissionEndInner,MissionEndLanguage,VictoryCentered,MissionEndMultiline,
        MissionEndNumber,MissionEndText};
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        VictoryScreenDraw(&st,&ops);
        h->graphics.redrawRequested=0;
    }
    if(*cells.outcome!=VictoryStateWon) {
        /* 0x004D75D0 draws 0x00419DB0 over a lost mission; 0x004DCDF0 runs
           the 0x004EA8D0 table of 0x004EA880 buttons 0x70 above its panel. */
        const int32_t options=VictoryDefeatOptions(a);
        const VictoryDialogOperations dops={a,VictoryPanel,VictoryLargeLabel,
            VictoryCentered,VictoryDefeatOptions};
        VictoryDialogState dst={.originX=h->graphics.uiOriginX,
            .originY=h->graphics.uiOriginY,.screenWidth=h->graphics.screenWidth,
            .screenHeight=h->graphics.screenHeight,.victoryState=*cells.outcome,
            .focusedButton=a->focus,.missionId=h->settings.missionId,
            .scenarioMode=h->settings.isCustomScenario,.campaignMode=h->settings.campaign,
            .largeFont=a->globals.fonts[10],.blackFont=a->globals.fonts[0], /* F56FB4, F56F8C */
            .panelX=&a->victoryPanelX,.panelY=&a->victoryPanelY,
            .viewX=&a->viewX,.viewY=&a->viewY,.viewWidth=&a->viewWidth,
            .viewHeight=&a->viewHeight,.labelFocused=&a->victoryLabelFocused};
        UiRedrawSet(h,1);
        VictoryDialogDrawForeground(&dst,&dops);
        UiRedrawSet(h,0);
        if(options>=1&&options<=3) {
            const int32_t x=a->panelX,y=a->panelY;
            a->panelX=a->victoryPanelX;a->panelY=a->victoryPanelY-0x70;
            (void)LaborGeneric(a,a->defeatButtons[options-1],options);
            a->panelX=x;a->panelY=y;
        }
        return 1;
    }
    if(h->gameInput->mouse.rightButtonReleased!=0) { /* E38DF8 */
        if(h->missionAdvance==NULL) AdvisorUnhosted(a,8388608u,"0x00418640 (mission advance)");
        else h->missionAdvance(h->missionAdvanceUser);
    }
    return 1;
}


/* ---- The empire editor (window 0x15) ------------------------------------ */
/* 4D71C0 case 0x15 draws the background 0x0052D4E0 on a redraw; the
   foreground 4D7B3B the map 0x0052F8B0, the city name 0x0052D940, the tool
   labels 0x0052E6F0, the selection details 0x0052EC50 and, while an ornament
   is added or selected, the image arrows 0x005C8C60 (0x004256A0). The input
   case 4D9CAD is the shared dispatcher's route editing over the cells
   WindowsEditorCells()->empire_*. Window 0x47 (the resource
   warning) keeps the frame and returns to 0x15 on a right press. */
enum { EmpireOrnamentFirstTag=459,EmpireOrnamentLastTag=460,EmpireModeImageTags=5,
       EmpireSmallFontTag=634,EmpireToolsX=15,EmpireToolsBottom=116,EmpirePanelX=223,
       EmpirePanelBottom=114,EmpireToolCount=8,EmpireSquareCount=5,EmpireNoToken=0,
       EmpireFoodKindsPopup=0x7d };
/* The kind images 0x00F56A14, 0x00F5682C, 0x00F569BC, 0x00F569A4 and 0x00F569AC. */
static const int32_t empireModeImageTags[EmpireModeImageTags]={460,399,449,446,447};
static WindowsAdvisors *empireEditorDrawing; /* the void(void) leaves of 0x0052D4E0 */
static ScenarioMetadata *EmpireMetadata(WindowsAdvisors *a)
{return MissionSceneStorage(a->scene)->view.metadata;}
static const int32_t *EmpireTag(WindowsAdvisors *a,int32_t tag)
{return (const int32_t *)(const void *)&a->host->spriteTags[tag].imageIndex;}
static void EmpireUnhosted(WindowsAdvisors *a,uint32_t bit,const char *what)
{
    if(a->empireUnhostedLogged&bit) return;
    a->empireUnhostedLogged|=bit;
    char line[160];
    snprintf(line,sizeof line,"LostTomb: empire editor action %s not hosted\n",what);
    WindowsDiagnosticLog(line);
}
static void EmpireLabels(WindowsAdvisors *a) /* 0x0052E6F0 */
{
    const FileMenuDrawContext c={.originX=a->globals.originX,.originY=a->globals.originY,
        .screenHeight=a->globals.screenHeight,.editorTool=&WindowsEditorCells()->empireTool,
        .normalFont=a->globals.fonts,.userData=a,.centered=WorldCentered};
    UiEditorToolLabelsLive(&c);
}
static void EmpireRaised(void *d,int32_t x,int32_t y,int32_t w,int32_t h) /* 0x004CD930 */
{WindowsAdvisors *const a=d;GraphicsDrawRaisedRect(a->empirePage.graphics,x,y,w,h);}
static void EmpireCenteredNumber(void *d,int32_t value,char prefix,const char *suffix,int32_t x,
    int32_t y,int32_t w,int32_t font,uint16_t color) /* 0x004CCE90 */
{WindowsAdvisors *const a=d;WindowsCityUiDrawNumberCentered(a->host,value,prefix,suffix,x,y,w,font,color);}
static void EmpireHint(void *d) /* 0x0052F850 */
{
    WindowsAdvisors *const a=d;
    const PanelExtensions *const p=&a->resourcePanel;
    const RaisedButtonBindings c={.textFlag=a->globals.textWidth,
        .height=a->globals.screenHeight,.originX=a->globals.originX,.originY=a->globals.originY,
        .fontId=a->globals.fonts,.font=p->resolveFont(p->fontContext,*a->globals.fonts),
        .text=p->text,.graphics=a->empirePage.graphics};
    UiDrawRaisedLanguageButton(&c);
}
static void EmpireDetails(WindowsAdvisors *a) /* 0x0052EC50 */
{
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    WindowsStartupHost *const h=a->host;
    const EmpireEditorInfoLive c={.g=a->globals,.draw=&a->worldDraw,.mode=&e->empireTool,
        .objectMode=&e->empireAddKind,.selectedImage=&e->empireImage,
        .selectedObject=&e->empireObject,.selectedRoute=&e->empireRoute,
        .imageCount=(const int32_t *)(const void *)&h->loadedLibraries->nextImage,
        .images=h->spriteImages,.objects=a->worldMap.objects,.routes=a->worldMap.routes,
        .alternateNames=&h->settings.classicalNames,.resourceImageBase=a->worldTrade.resourceImages,
        /* By address: 0x00D3B55C, 0x00D3B554, 0x00D3B558, 0x00D3B550. */
        .clipLeft=&a->imageClip->clipXMin,.clipRight=&a->imageClip->clipYMin,
        .clipTop=&a->imageClip->clipXMax,.clipBottom=&a->imageClip->clipYMax,
        .smallFont=EmpireTag(a,EmpireSmallFontTag),.numberSuffix=worldObjectSuffix,
        .routeSuffix=worldNumberSuffix,.user=a,.raised=EmpireRaised,.inset=WorldInset,
        .centeredNumber=EmpireCenteredNumber,.multiline=WorldMultiline,
        .nextFrame=WorldNextFrame,.hint=EmpireHint};
    EmpireEditorInfoDrawLive(&c);
}
static void EmpireBackgroundLabels(void) {if(empireEditorDrawing!=NULL) EmpireLabels(empireEditorDrawing);}
static void EmpireBackgroundDetails(void) {if(empireEditorDrawing!=NULL) EmpireDetails(empireEditorDrawing);}

/* ---- Its input owners -------------------------------------------------- */
static SavedSceneStorage *EmpireStorage(WindowsAdvisors *a)
{return (SavedSceneStorage *)(void *)MissionSceneStorage(a->scene);}
static int32_t EmpireFocus(void *d,int32_t x,int32_t y,GenericButton *t,int32_t n,
    int32_t ox,int32_t oy) /* 0x00426450 and 0x004D6740 */
{
    WindowsAdvisors *const a=d;(void)ox;(void)oy;
    return WindowsCityUiGenericFocus(a->host,x,y,t,n,*a->currentWindow);
}
static int32_t EmpireLayout(void *d,int32_t x,int32_t y,GenericButton *t,int32_t n,
    int32_t focus) /* folded into EmpireFocus */
{(void)d;(void)x;(void)y;(void)t;(void)n;return focus;}
static int32_t EmpireButtons(void *d,int32_t x,int32_t y,GenericButton *t,int32_t n) /* 0x004261D0 */
{
    WindowsAdvisors *const a=d;
    const MouseUpdateState *const m=&a->host->gameInput->mouse;
    GenericButtonInputState *const g=&a->genericInput;
    g->originX=x;g->originY=y;g->cursorX=m->logicalX;g->cursorY=m->logicalY;
    g->leftDown=m->leftButtonDown;g->leftPressed=m->leftButtonPressed;
    g->leftReleased=m->leftButtonReleased;g->rightDown=m->rightButtonDown;
    g->rightPressed=m->rightButtonPressed;g->rightReleased=m->rightButtonReleased;
    g->actionContext=a;
    return GenericButtonsHandleMouse(g,t,n);
}
static EmpireEditorButtons EmpireButtonsState(WindowsAdvisors *a);
static void EmpireSquareAction(void *d,uint32_t token) /* 0x004074E0 */
{
    WindowsAdvisors *const a=d;
    (void)token;
    const EmpireEditorButtons b=EmpireButtonsState(a);
    EmpireEditorStepImage(&b);
}
static int32_t EmpireSquares(void *d,int32_t x,int32_t y,SquareButtonRecord *t,int32_t n) /* 0x00425C40 */
{WindowsAdvisors *const a=d;return WindowsCityUiSquareInput(a->host,x,y,t,n,EmpireSquareAction,a);}
static void EmpireNextObject(void *d) /* 0x00442500 */
{
    WindowsAdvisors *const a=d;
    NativeEmpireHitIndexUpdate(
        (const uint8_t *)(const void *)&a->worldMap.objects[0].inUse,
        (int32_t)sizeof(EmpireObjectRecord),&WindowsEditorCells()->empireNextObject);
}
static void EmpireCityDimensions(void *d) /* 0x004426C0 */
{WindowsAdvisors *const a=d;EmpireRefreshCityImageDimensions(MissionSceneEmpireImages(a->scene));}
static void EmpireScroll(void *d,int32_t direction) /* 0x00442730 */
{WindowsAdvisors *const a=d;EmpireScrollMap(&a->worldScroll,direction);}
static void EmpireCitiesInit(void *d) /* 0x00444720 */
{
    WindowsAdvisors *const a=d;
    SavedSceneStorage *const s=EmpireStorage(a);
    EmpireCityInitContext c={.objects=a->worldMap.objects,
        .cities=s->view.empireCities,.routes=a->worldMap.routes,
        .tradeAmounts=s->destinations[ChunkTradeAmounts],
        .tradeAmountDefaults=s->destinations[ChunkTradeLimits]};
    if(c.tradeAmounts!=NULL&&c.tradeAmountDefaults!=NULL) EmpireObjectsInitCities(&c);
}
static int32_t EmpirePick(void *d) /* 0x00407870 */
{WindowsAdvisors *const a=d;return EmpirePickObjectOnRightPress(&a->worldHit);}
static void EmpireTradeUpdate(void *d,int32_t index) /* 0x00442A40 */
{
    WindowsAdvisors *const a=d;
    WindowsCityUiEditorValidateResources(a->host,index);
}
static void EmpireObjectsStart(void *d) /* 0x00442EF0 */
{
    WindowsAdvisors *const a=d;
    EmpireEditorObjectsStart(a->worldMap.objects,&EmpireMetadata(a)->kingdomFixed);
}
static void EmpireCityKinds(void *d) /* 0x00442F80 */
{WindowsAdvisors *const a=d;EmpireEditorUpdateCityKinds(a->worldMap.objects);}
static EmpireRoutePoint *EmpireAllocate(void *d,uint32_t size) /* 0x00561A1D */
{return CrtOperatorNew(&((WindowsAdvisors *)d)->host->crt.heap,size);}
static void EmpireFree(void *d,EmpireRoutePoint *path) /* 0x00561A2B */
{CrtFree(&((WindowsAdvisors *)d)->host->crt.heap,path);}
static int32_t EmpireRouteHit(void *d,EmpireRoute *r,int32_t x,int32_t y,uint8_t *on) /* 0x004DDBD0 */
{(void)d;return EditorRoutePointAt(r,x,y,on);}
static void EmpireRouteRemove(void *d,EmpireRoute *r,int32_t point) /* 0x004DD930 */
{
    WindowsAdvisors *const a=d;
    const RouteRemoveContext c={&a->host->crt.heap,a->worldMap.objects,
        a->worldMap.images,*a->worldMap.imageCount};
    (void)EditorRouteRemovePointLive(&c,r,point);
}
static int32_t EmpireRouteLast(void *d,EmpireRoute *r) /* 0x004DD8D0 */
{(void)d;return EditorRouteLastPoint(r);}
static void EmpireRouteEnable(void *d,EmpireRoute *r,uint8_t value) /* 0x004DD900 */
{(void)d;EditorRouteSetInUse(r,value);}
static void EmpireRouteClear(void *d,EmpireRoute *r) /* 0x004DD8E0 */
{(void)d;(void)EditorRouteClear(r);}
static int32_t EmpireRouteStart(void *d,EmpireRoute *r) /* 0x004DD910 */
{(void)d;return EditorRouteStartObject(r);}
static int32_t EmpireRouteEnd(void *d,EmpireRoute *r) /* 0x004DD920 */
{(void)d;return EditorRouteEndObject(r);}
static void EmpireRouteCities(void *d,EmpireRoute *r) /* 0x00407F90 */
{
    WindowsAdvisors *const a=d;
    (void)EditorRouteBindCities(r,a->worldMap.objects,a->worldMap.images,
        *a->worldMap.imageCount);
}
/* 0x004264D0 over the advisors' popup: it returns to window 0x15. */
static void EmpirePopup(void *d,int32_t key,const void *callback,int32_t mode)
{
    WindowsAdvisors *const a=d;(void)callback; /* every caller passes 0x0051F780 */
    AdvisorPopupOpen(a,(uint32_t)key,PopupNoOperation,(uint32_t)mode);
}
static void EmpirePlaceWarning(void *d,int32_t text,int32_t flags) /* 0x004264D0 */
{EmpirePopup(d,text,NULL,flags);}
static uint8_t EmpireFoodValid(void *d) /* 0x00409820 */
{WindowsAdvisors *const a=d;return EmpireEditorFoodKindsValid(a->worldMap.objects)?1u:0u;}
static void EmpireReturn(void *d) {WorldMapHide(d);} /* 0x0040B590 outside window 1: 0x0040A090 */
static int32_t EmpireFreeRoute(void *d) /* 0x00407340 */
{WindowsAdvisors *const a=d;return EmpireRouteFreeSlot(a->worldMap.routes);}
static void EmpireRemoveObject(void *d,int32_t index) /* 0x00442540 */
{
    WindowsAdvisors *const a=d;
    EmpireHitObjectRemove((EmpireObjectRecord *)(void *)a->worldMap.objects,index);
}
static uint16_t EmpireCityImage(void *d,int32_t index) /* 0x004425C0 */
{
    WindowsAdvisors *const a=d;
    const EmpireImagesContext *const images=MissionSceneEmpireImages(a->scene);
    return (uint16_t)EmpireObjectCityImage(a->worldMap.objects,index,
        *images->scenarioRank,images->catalog);
}
static void EmpireLoad(void *d,int32_t slot) /* 0x00444270 */
{
    WindowsAdvisors *const a=d;
    if(a->empireLoadSlot!=NULL) a->empireLoadSlot(a->empireLoadOwner,slot);
    else EmpireUnhosted(a,1u<<2,"0x00444270 (empire file slot load; it rewrites Pharaoh2.emp)");
}
static EmpireEditorButtons EmpireButtonsState(WindowsAdvisors *a)
{
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    WindowsStartupHost *const h=a->host;
    return (EmpireEditorButtons){.buttonParameter=&h->buttonParameter,
        .objectCount=&e->empireNextObject,.selectedObject=&e->empireObject,
        .selectedImage=&e->empireImage,.tool=&e->empireTool,.newObject=&e->empireRoute,
        .objects=a->worldMap.objects,.routes=a->worldMap.routes,
        .tradeAmountDefaults=EmpireStorage(a)->destinations[ChunkTradeLimits],
        .imageBase=EmpireTag(a,EmpireOrnamentFirstTag),.imageLimit=EmpireTag(a,EmpireOrnamentLastTag),
        .currentWindow=a->currentWindow,.redrawRequested=&h->graphics.redrawRequested,
        .noOperation=NULL,.userData=a,.foodKindsValid=EmpireFoodValid,.openPopup=EmpirePopup,
        .cityReturn=EmpireReturn,.freeSlot=EmpireFreeRoute,.removeObject=EmpireRemoveObject,
        .updateHitIndex=EmpireNextObject,.initCities=EmpireCitiesInit,
        .cityImage=EmpireCityImage,.loadEmpire=EmpireLoad};
}
static void EmpirePlace(void *d,int32_t index,int32_t keepPrimary) /* 0x00407620 */
{
    WindowsAdvisors *const a=d;
    WindowsStartupHost *const h=a->host;
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    const MouseUpdateState *const m=&h->gameInput->mouse;
    const EmpireImagesContext *const images=MissionSceneEmpireImages(a->scene);
    SavedSceneStorage *const s=EmpireStorage(a);
    const EmpireObjectPlaceContext c={.mouseLeft=&m->leftButtonDown,
        .mouseRight=&m->leftButtonReleased,.mouseMiddle=&m->leftButtonPressed,
        .mouseX=&m->logicalX,.mouseY=&m->logicalY,.insetX=&worldInsetX,
        .insetTop=&worldInsetY,.insetBottom=&worldInsetBottom,
        .windowWidth=&h->graphics.renderWidth,.windowHeight=&h->graphics.renderHeight,
        .objects=a->worldMap.objects,
        .cities=s->view.empireCities,
        .placingKind=&e->empireAddKind,.placingImage=&e->empireImage,.warningKind=&e->empireTool,
        .ornamentBase=EmpireTag(a,EmpireOrnamentFirstTag),.ornamentMax=EmpireTag(a,EmpireOrnamentLastTag),
        .selectedObject=&e->empireObject,.imageCount=images->imageCount,
        .imageRecords=images->images,
        .editingSecondary=&EmpireMetadata(a)->empireExpanded,.scrollX=a->worldScroll.x,
        .scrollY=a->worldScroll.y,.dragState=&e->empireRouteDirty,
        .redraw=&h->graphics.redrawRequested};
    const EmpireObjectPlaceOperations o={.userData=a,.showWarning=EmpirePlaceWarning,
        .rebuildRoutes=EmpireCityDimensions,.refreshCities=EmpireCitiesInit};
    EmpireObjectPlace(&c,&o,index,keepPrimary);
}

/* ---- The button tables' actions ---------------------------------------- */
/* 0x004261D0 publishes the pressed button's parameter (0x00D3B198) first. */
static WindowsAdvisors *EmpireActionBegin(void *d)
{
    WindowsAdvisors *const a=d;
    a->host->buttonParameter=a->genericInput.selectedPrimaryParameter;
    return a;
}
static void EmpireToolAction(void *d) /* 0x00407370 */
{
    WindowsAdvisors *const a=EmpireActionBegin(d);
    const EmpireEditorButtons b=EmpireButtonsState(a);
    EmpireEditorTool(&b);
}
static void EmpireLoadAction(void *d) /* 0x004074C0 */
{
    WindowsAdvisors *const a=EmpireActionBegin(d);
    const EmpireEditorButtons b=EmpireButtonsState(a);
    EmpireEditorLoad(&b);
}
/* The route and kind buttons work on a copy of their cells (0x005D2A30,
   0x0077591C, 0x005D2A2C, 0x00775928, 0x00775920, 0x00775924). */
static EditorCityRouteState EmpireRouteState(WindowsAdvisors *a)
{
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    WindowsStartupHost *const h=a->host;
    EditorCityRouteState s={.routes=a->worldMap.routes,
        .cities=a->worldMap.objects,.selectedRoute=e->empireRoute,.selectedCity=e->empireObject,
        .cursorY=*a->globals.screenHeight,.routeEditActive=e->empireRouteDirty,
        .empireTool=e->empireTool,.buttonParameter=(uint32_t)h->buttonParameter,
        .currentBuildingKind=e->empireAddKind,.selectedImage=e->empireImage,
        .currentScreen=*a->currentWindow,.redrawRequested=h->graphics.redrawRequested,
        .userData=a};
    for(int32_t i=0;i<EmpireModeImageTags;++i) s.modeImages[i]=*EmpireTag(a,empireModeImageTags[i]);
    return s;
}
static void EmpireRoutePublish(WindowsAdvisors *a,const EditorCityRouteState *s)
{
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    WindowsStartupHost *const h=a->host;
    e->empireRoute=s->selectedRoute;e->empireObject=s->selectedCity;
    e->empireRouteDirty=s->routeEditActive;e->empireTool=s->empireTool;
    h->buttonParameter=(int32_t)s->buttonParameter;e->empireAddKind=s->currentBuildingKind;
    e->empireImage=s->selectedImage;*a->currentWindow=s->currentScreen;
    h->graphics.redrawRequested=s->redrawRequested;
}
#define EMPIRE_ROUTE_ACTION(name,owner) \
    static void name(void *d) { \
        WindowsAdvisors *const a=EmpireActionBegin(d); \
        EditorCityRouteState s=EmpireRouteState(a); \
        owner(&s);EmpireRoutePublish(a,&s); }
EMPIRE_ROUTE_ACTION(empireRouteKindAction,EditorRouteToggleKind)        /* 0x004081C0 */
EMPIRE_ROUTE_ACTION(empireRouteRemoveAction,EditorRouteRemove)           /* 0x004080E0 */
EMPIRE_ROUTE_ACTION(empireAddKindAction,EditorRouteSelectModeImage)    /* 0x004081F0 */
#undef EMPIRE_ROUTE_ACTION
/* ---- The keypad 0x0E and the text lists over the empire map ----------- */
/* 0x00408120, the route number's completion: it validates the new route. */
static void EmpireRouteSelected(void *d)
{
    WindowsAdvisors *const a=d;
    EditorCityRouteState s=EmpireRouteState(a);
    EditorRouteSelectionCompleted(&s);
    EmpireRoutePublish(a,&s);
}
/* 0x00407D40, the spacing's completion: it resamples the selected route over
   the CRT heap. */
static void EmpireRouteSpaced(void *d)
{
    WindowsAdvisors *const a=d;
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    const RouteSpacingContext c={&a->host->crt.heap,a->worldMap.objects,
        a->worldMap.images,*a->worldMap.imageCount,
        a->worldMap.routes,&e->empireRoute,&e->empireRouteDirty};
    EditorRouteApplySpacingLive(&c);
}
/* 0x00403800 with the handler 0x00408120: its target is the selected route
   cell 0x005D2A30, for which the route state carries a copy. */
static void EmpireRouteNumber(void *d,int32_t x,int32_t y,int32_t *target,
    enum EditorRouteNumericHandler handler)
{
    WindowsAdvisors *const a=d;(void)target;(void)handler;
    WindowsCityUiEditorKeypad(a->host,x,y,EditorNumericInt32,NULL,NULL,
        &WindowsEditorCells()->empireRoute,EmpireRouteSelected,a);
}
/* 0x004038E0 with the handler 0x00407D40 over the route's spacing. */
static void EmpireRouteByte(void *d,int32_t x,int32_t y,uint8_t *target,
    enum EditorRouteNumericHandler handler)
{
    WindowsAdvisors *const a=d;(void)handler;
    WindowsCityUiEditorKeypad(a->host,x,y,EditorNumericInt8,target,NULL,NULL,
        EmpireRouteSpaced,a);
}
#define EMPIRE_KEYPAD_ACTION(name,owner) \
    static void name(void *d) { \
        WindowsAdvisors *const a=EmpireActionBegin(d); \
        EditorCityRouteState s=EmpireRouteState(a); \
        s.openInt32=EmpireRouteNumber;s.openUint8=EmpireRouteByte; \
        owner(&s); \
        const uint8_t opened=*a->currentWindow,redraw=a->host->graphics.redrawRequested; \
        EmpireRoutePublish(a,&s); \
        *a->currentWindow=opened;a->host->currentWindowId=opened; \
        a->host->graphics.redrawRequested=(uint8_t)(redraw|s.redrawRequested); }
EMPIRE_KEYPAD_ACTION(empireRouteSelectAction,EditorRouteOpenSelection) /* 0x00408190 */
EMPIRE_KEYPAD_ACTION(empireRouteSpacingAction,EditorRouteOpenSpacing)  /* 0x004080A0 */
#undef EMPIRE_KEYPAD_ACTION
/* 0x004084B0, the city route's completion: it clamps the route number. */
static void EmpireCityRouteClamped(void *d)
{
    WindowsAdvisors *const a=d;
    EditorCityRouteState s=EmpireRouteState(a);
    EditorCityRouteClamp(&s);
}
static void EmpireCityList(void *d,int32_t x,int32_t y,int32_t count,int32_t group,
    int32_t textBase,uint8_t *target8,int16_t *target16,int32_t *target32,int32_t use,
    int32_t targetKind,uint8_t keepItems,void *onChoose,uint8_t inEditor,int32_t rows,
    int32_t heading) /* 0x00403C00 */
{
    WindowsAdvisors *const a=d;(void)onChoose; /* the city rows pass none */
    const SelectionPopupRequest r={.x=x,.y=y,.count=count,.languageGroup=group,
        .firstText=textBase,.byteDestination=target8,.wordDestination=target16,
        .dwordDestination=target32,.postAction=use,.storageWidth=targetKind,
        .preserveMapping=keepItems,.alternateMode=inEditor,.rows=rows,.disableEdges=heading};
    WindowsEditorSelectListOpen(a->currentWindow,&r);
}
static void EmpireCityNumber(void *d,int32_t x,int32_t y,int32_t width,uint8_t *target8,
    int16_t *target16,int32_t *target32,int32_t mode) /* 0x00403790 */
{
    WindowsAdvisors *const a=d;(void)mode; /* the city rows pass the plain mode */
    WindowsCityUiEditorKeypad(a->host,x,y,width,target8,target16,target32,NULL,NULL);
}
/* 0x004038E0 with the completion 0x004084B0, the city rows' only one. */
static void EmpireCityByte(void *d,int32_t x,int32_t y,uint8_t *target,
    EditorCityCompletion completion)
{
    WindowsAdvisors *const a=d;(void)completion;
    WindowsCityUiEditorKeypad(a->host,x,y,EditorNumericInt8,target,NULL,NULL,
        EmpireCityRouteClamped,a);
}
static int32_t EmpireTradeAmount(void *d,int32_t city,int32_t resource) /* 0x00444A00 */
{return EmpireObjectTradeAmount(((WindowsAdvisors *)d)->worldMap.objects,city,resource);}
static int32_t EmpireCitySells(void *d,int32_t city,int32_t resource) /* 0x00443000 */
{
    return (int32_t)EmpireObjectCitySellsResource(((WindowsAdvisors *)d)->worldMap.objects,
        city,(uint32_t)resource);
}
static int32_t EmpireCityBuys(void *d,int32_t city,int32_t resource) /* 0x00443040 */
{
    return (int32_t)EmpireObjectCityBuysResource(((WindowsAdvisors *)d)->worldMap.objects,
        city,(uint32_t)resource);
}
static void EmpirePermissionSet(void *d,int32_t city,int32_t resource,int32_t value) /* 0x00444A40 */
{
    EditorPermissionState s={.records=(EditorPermissionRecord *)(void *)
        ((WindowsAdvisors *)d)->worldMap.objects};
    EditorPermissionSet(&s,city,resource,value);
}
static EditorCityDetailState EmpireCityState(WindowsAdvisors *a)
{
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    WindowsStartupHost *const h=a->host;
    return (EditorCityDetailState){.cities=(EditorCityRecord *)(void *)a->worldMap.objects,
        .selectedCity=e->empireObject,.cursorY=*a->globals.screenHeight,
        .alternateText=h->settings.classicalNames,.selectionActive=e->empireRouteDirty,
        .currentWindow=*a->currentWindow,.redrawRequested=h->graphics.redrawRequested,
        .selectListOpen=EmpireCityList,.numericShow=EmpireCityNumber,
        .numericShowInt8=EmpireCityByte,.resources=e->empireTradeResources,
        .tradeAmount=EmpireTradeAmount,.citySells=EmpireCitySells,.cityBuys=EmpireCityBuys,
        .permissionSet=EmpirePermissionSet,.userData=a};
}
#define EMPIRE_CITY_ACTION(name,owner) \
    static void name(void *d) { \
        WindowsAdvisors *const a=EmpireActionBegin(d); \
        EditorCityDetailState s=EmpireCityState(a); \
        const uint8_t entry=*a->currentWindow; \
        owner(&s); \
        WindowsEditorCells()->empireRouteDirty=s.selectionActive; \
        if(*a->currentWindow==entry) *a->currentWindow=s.currentWindow; \
        a->host->currentWindowId=*a->currentWindow; \
        if(s.redrawRequested) a->host->graphics.redrawRequested=1; }
EMPIRE_CITY_ACTION(empireCityTypeAction,EditorCityCycleType)              /* 0x004083F0 */
EMPIRE_CITY_ACTION(empireCityNameAction,EditorCityOpenName)               /* 0x004082D0 */
EMPIRE_CITY_ACTION(empireCityTextAction,EditorCityOpenText)               /* 0x00408340 */
EMPIRE_CITY_ACTION(empireLabelTextAction,EditorCityOpenAltText)          /* 0x00408440 */
EMPIRE_CITY_ACTION(empireCityRouteAction,EditorCityOpenRoute)             /* 0x004084E0 */
EMPIRE_CITY_ACTION(empireCityValueAction,EditorCityOpenValue)             /* 0x004085B0 */
EMPIRE_CITY_ACTION(empireInvasionPathAction,EditorCityOpenInvasionPath)  /* 0x00408A00 */
EMPIRE_CITY_ACTION(empireInvasionYearsAction,EditorCityOpenInvasionYears)/* 0x00408A60 */
/* The trade amounts window 0x24, which the city UI draws over the map. */
EMPIRE_CITY_ACTION(empireCityResourcesAction,EditorCityShowResources)     /* 0x00408540 */
#undef EMPIRE_CITY_ACTION
/* The trade prices window 0x4E, which the city UI draws over the map. */
static void EmpirePricesAction(void *d) /* 0x0040CE60 */
{
    WindowsAdvisors *const a=EmpireActionBegin(d);
    SmallButtonState s={0};
    s.currentWindow=*a->currentWindow;
    SmallButtonOpenEditorTradePrices(&s);
    *a->currentWindow=s.currentWindow;a->host->currentWindowId=s.currentWindow;
    if(s.redrawRequested!=0) a->host->graphics.redrawRequested=1;
}
static void EmpireSellsAction(void *d) /* 0x00408610 */
{WindowsCityUiEditorResourceRow(EmpireActionBegin(d)->host,EditorResourceRowSold);}
static void EmpireBuysAction(void *d) /* 0x00408840 */
{WindowsCityUiEditorResourceRow(EmpireActionBegin(d)->host,EditorResourceRowBought);}
static void EmpireBuysSecondAction(void *d) /* 0x00408920 */
{WindowsCityUiEditorResourceRow(EmpireActionBegin(d)->host,EditorResourceRowSecond);}

/* The tables 0x005C3268 (tools, 15,h-116), 0x005C3348 (prices), 0x005C3418
   (routes), 0x005C33C0 (new object kind), 0x005C3DC0 (city), 0x005C3EC0
   (sold resources), 0x005C4048 (bought resources), 0x005C3E88 (invasion),
   0x005C3E68 (label) and the image arrows 0x005C8C60, read from the pinned
   executable; the panels sit at 223,h-114. */
static GenericButton EmpireRow(int16_t x1,int16_t y1,int16_t x2,int16_t y2,
    GenericButtonAction action,uint8_t trigger,int32_t parameter)
{
    return (GenericButton){.bounds={x1,y1,x2,y2},.leftAction=action,
        .rightAction=LaborNoAction,.trigger=trigger,.primaryParameter=parameter};
}
static void EmpireBindTables(WindowsAdvisors *a)
{
    enum { Press=GenericButtonTriggerPress,Release=GenericButtonTriggerRelease };
    static const int32_t toolParameters[EmpireToolCount]={1,2,3,4,14,15,0,8};
    for(int32_t i=0;i<EmpireToolCount;++i) {
        const int16_t x=(int16_t)(i<4?0:104),y=(int16_t)(30+20*(i%4));
        a->empireTools[i]=EmpireRow(x,y,(int16_t)(x+100),(int16_t)(y+18),
            i==6?EmpireLoadAction:EmpireToolAction,(uint8_t)(i<2?Press:Release),toolParameters[i]);
    }
    a->empirePrices=EmpireRow(8,80,128,100,EmpirePricesAction,Press,1);
    a->empireRouteRows[0]=EmpireRow(170,10,350,35,empireRouteSelectAction,Release,0);
    a->empireRouteRows[1]=EmpireRow(170,35,350,60,empireRouteKindAction,Release,0);
    a->empireRouteRows[2]=EmpireRow(170,60,350,85,empireRouteSpacingAction,Release,0);
    a->empireRouteRows[3]=EmpireRow(170,85,350,110,empireRouteRemoveAction,Press,0);
    for(int16_t i=0;i<3;++i)
        a->empireKindRows[i]=EmpireRow(170,(int16_t)(8+25*i),350,(int16_t)(28+25*i),
            empireAddKindAction,Press,i);
    a->empireCityRows[0]=EmpireRow(170,2,350,22,empireCityNameAction,Release,0);
    a->empireCityRows[1]=EmpireRow(370,2,550,22,empireCityTextAction,Release,0);
    a->empireCityRows[2]=EmpireRow(70,2,170,22,empireCityTypeAction,Press,0);
    a->empireCityRows[3]=EmpireRow(230,27,280,47,empireCityRouteAction,Release,0);
    a->empireCityRows[4]=EmpireRow(300,27,400,47,empireCityResourcesAction,Press,0);
    a->empireCityRows[5]=EmpireRow(480,27,540,47,empireCityValueAction,Release,0);
    for(int16_t i=0;i<14;++i) {
        const int16_t x=(int16_t)(175+27*(i%7)),y=(int16_t)(52+28*(i/7));
        a->empireSellRows[i]=EmpireRow(x,y,(int16_t)(x+26),(int16_t)(y+26),EmpireSellsAction,Release,i);
    }
    for(int16_t i=0;i<16;++i) {
        const int16_t x=(int16_t)(300+30*(i%8)),y=(int16_t)(52+28*(i/8));
        a->empireTradeRows[i]=EmpireRow(x,y,(int16_t)(x+26),(int16_t)(y+26),
            i<8?EmpireBuysAction:EmpireBuysSecondAction,Release,i%8);
    }
    a->empireInvasionRows[0]=EmpireRow(300,46,350,66,empireInvasionPathAction,Release,0);
    a->empireInvasionRows[1]=EmpireRow(300,76,350,96,empireInvasionYearsAction,Release,0);
    a->empireLabelRow=EmpireRow(170,30,350,50,empireLabelTextAction,Release,0);
    /* 0x005C8C60: previous, next, first, middle, last (0x004074E0). */
    const SquareButtonRecord squares[EmpireSquareCount]={
        {8,8,16,24,EmpireNoToken,0,0,0,4,1,0},{8,32,18,24,EmpireNoToken,0,0,0,4,0,0},
        {32,8,25,24,EmpireNoToken,0,0,0,4,2,0},{32,32,25,24,EmpireNoToken,0,0,0,4,3,0},
        {32,56,25,24,EmpireNoToken,0,0,0,4,4,0}};
    memcpy(a->empireSquares,squares,sizeof squares);
    a->empireTablesBound=1;
}

/* Bind the editor cells into the window 0x14 owners and the input
   dispatcher's state 0x15; 0 while an owner is missing. */
static int32_t BindEmpireEditor(WindowsAdvisors *a,const CameraScrollInput *scroll)
{
    WindowsStartupHost *const h=a->host;
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    if(!BindWorldMap(a)||h->cityUi==NULL||EmpireMetadata(a)==NULL||
       MissionSceneEmpireImages(a->scene)==NULL||
       !WindowsCityUiBindPanelExtensions(h,&a->resourcePanel,&a->empirePage)) return 0;
    if(!a->empireTablesBound) EmpireBindTables(a);
    const int32_t *const expanded=&EmpireMetadata(a)->empireExpanded;
    a->worldMap.expanded=expanded;a->worldMap.selectedObject=&e->empireObject;
    a->worldMap.selectedRoute=&e->empireRoute;a->worldMap.empireTool=&e->empireTool;
    a->worldHit.expandedLayout=expanded;
    a->empirePage.empire=&a->worldState;a->empirePage.empireOps=&a->worldOps;
    a->empirePage.drawEmpireControls=EmpireBackgroundLabels;
    a->empirePage.drawEmpireDetails=EmpireBackgroundDetails;
    a->empireOps=(InputDispatchOps){.user=a,.focus=EmpireFocus,.layout=EmpireLayout,
        .buttons=EmpireButtons,.squareButtons=EmpireSquares,.empireScroll=EmpireScroll,
        .empireHitRefresh=EmpireNextObject,.empireImageRefresh=EmpireCityDimensions,
        .objectEditPrepare=EmpirePlace,.objectEditPick=EmpirePick,
        .objectTradeUpdate=EmpireTradeUpdate,.objectTradeRefreshObjects=EmpireObjectsStart,
        .objectTradeRefreshCityKinds=EmpireCityKinds,
        .routeAllocate=EmpireAllocate,.routeFree=EmpireFree,.routeHit=EmpireRouteHit,
        .routeRemove=EmpireRouteRemove,.routeLast=EmpireRouteLast,
        .routeEnable=EmpireRouteEnable,.routeClear=EmpireRouteClear,
        .routeStartCity=EmpireRouteStart,.routeEndCity=EmpireRouteEnd,
        .routeBindCities=EmpireRouteCities};
    MouseUpdateState *const m=&h->gameInput->mouse;
    InputDispatchPartialContext *const c=&a->empireInput;
    memset(c,0,sizeof *c);
    c->ops=&a->empireOps;c->window=a->currentWindow;c->redraw=&h->graphics.redrawRequested;
    c->mouseHandled=&a->empireScratch.mouseHandled;
    c->rightButtonReleased=&m->rightButtonReleased;c->rightButtonPressed=&m->rightButtonPressed;
    c->leftButtonPressed=&m->leftButtonPressed;c->leftButtonReleased=&m->leftButtonReleased;c->leftButtonDown=&m->leftButtonDown;
    c->pendingMode=&a->empireScratch.pendingMode;c->inputScratch=&a->empireScratch.inputScratch;
    c->hoverHeader=&a->empireScratch.hover[0];c->hoverMiddle=&a->empireScratch.hover[1];
    c->hoverLast=&a->empireScratch.hover[2];
    c->hitX=&a->empireScratch.hitX;c->hitY=&a->empireScratch.hitY;
    c->mouseX=&m->logicalX;c->mouseY=&m->logicalY;
    c->originX=a->globals.originX;c->originY=a->globals.originY;
    c->width=a->globals.screenWidth;c->height=a->globals.screenHeight;
    c->focusId=a->globals.focus;c->cameraInput=scroll;
    c->empireInsetX=&worldInsetX;c->empireInsetY=&worldInsetY;
    c->empireBottomInset=&worldInsetBottom;
    c->empireWidth=&h->graphics.renderWidth;c->empireHeight=&h->graphics.renderHeight;
    c->empireObjects=a->worldMap.objects;
    c->routeScrollX=a->worldScroll.x;c->routeScrollY=a->worldScroll.y;
    c->routeSelected=&e->empireRoute;c->routeDrag=&e->empireRoutePoint;
    c->routeDirty=&e->empireRouteDirty;c->empireEditMode=&e->empireTool;
    c->empireEditObject=&e->empireObject;c->empireEditImage=&e->empireImage;
    c->empireEditAddKind=&e->empireAddKind;c->empireEditFilter=&e->empireNextObject;
    c->empireEditDelay=&e->empireClickDelay;c->routes=a->worldMap.routes;
    c->routeImageCount=(const int32_t *)(const void *)&h->loadedLibraries->nextImage;
    c->routeImages=h->spriteImages;
    c->routeControls[0]=a->empireTools;c->routeControls[1]=&a->empirePrices;
    c->routeControls[2]=a->empireRouteRows;c->routeControls[3]=a->empireKindRows;
    c->routeControls[4]=a->empireCityRows;c->routeControls[5]=a->empireSellRows;
    c->routeControls[6]=a->empireTradeRows;c->routeControls[7]=a->empireInvasionRows;
    c->routeTypeRow=&a->empireLabelRow;c->routeSquare=a->empireSquares;
    return 1;
}
static int32_t EmpireEditorFrame(WindowsAdvisors *a,const CameraScrollInput *scroll)
{
    WindowsStartupHost *const h=a->host;
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    if(!BindEmpireEditor(a,scroll)) {
        EmpireUnhosted(a,1u<<31,"window 0x15 (empire editor owners unbound)");
        return 0;
    }
    if(*a->currentWindow==WindowEditorEmpireWarning) {
        /* No draw: the warning 0x005344C0 stays over the frozen map. */
        InputDispatchLive(&a->empireInput);
        return 1;
    }
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        empireEditorDrawing=a;
        UiEmpireTradeWindow(&a->empirePage);
        empireEditorDrawing=NULL;
        h->graphics.redrawRequested=0;
    }
    EmpireMapDrawLive(&a->worldMap);
    EmpireWindowDrawCityName(&a->worldState,&a->worldOps);
    EmpireLabels(a);
    EmpireDetails(a);
    const int32_t panelY=*a->globals.screenHeight-EmpirePanelBottom;
    if((e->empireTool==EmpireEditorToolObjects&&e->empireAddKind==0)||
       (e->empireTool==EmpireEditorToolObjectSelected&&a->worldMap.objects[e->empireObject].kind==0))
        WindowsCityUiSquareDraw(h,EmpirePanelX,panelY,a->empireSquares,EmpireSquareCount);
    InputDispatchLive(&a->empireInput);
    return 1;
}
/* The Kingdom button 0x0040B590 of the editor sidebar enters window 0x15
   through 0x00409FA0 with these cells. */
int32_t WindowsAdvisorsMessageVideoInput(WindowsAdvisors *a,
    int32_t mouseX,int32_t mouseY)
{
    if(a==NULL||a->currentWindow==NULL||!BindMessageDialog(a)) return 0;
    const MouseUpdateState *const mouse=&a->host->gameInput->mouse;
    a->dialogInput.cursorX=mouseX;a->dialogInput.cursorY=mouseY;
    a->dialogInput.leftPressed=mouse->leftButtonPressed;
    a->dialogInput.rightPressed=mouse->rightButtonPressed;
    a->dialogInput.leftDown=mouse->leftButtonDown;
    MessageDialogHandleControlsLive(&a->dialogControls); /* 004C7770 */
    a->host->currentWindowId=*a->currentWindow;
    return 1;
}
void WindowsAdvisorsEmpireNudge(WindowsAdvisors *a,int32_t direction,
    int32_t step)
{
    if(a==NULL||a->currentWindow==NULL||a->scene==NULL||a->worldMap.objects==NULL) return;
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    if(e->empireObject<0) return;
    /* The records through their full-stride view: in use, the position
       and the expanded map's position (0x00784CB4). */
    EmpireObjectRecord *const o=
        &((EmpireObjectRecord *)(void *)a->worldMap.objects)[e->empireObject];
    EmpireObjectPosition p={o->inUse,o->x,o->y,o->secondaryX,o->secondaryY};
    EmpireObjectNudgeState s={.currentWindow=*a->currentWindow,
        .empireTool=(uint8_t)e->empireTool,
        .expandedLayout=(uint8_t)(EmpireMetadata(a)->empireExpanded!=0),
        .selectedObject=0,.objects=&p,.routeDragging=e->empireRouteDirty};
    EditorEmpireNudgeObject(&s,direction,(int16_t)step);
    o->x=p.x;o->y=p.y;o->secondaryX=p.expandedX;o->secondaryY=p.expandedY;
    e->empireRouteDirty=s.routeDragging; /* 0x005D2A2C */
}
void WindowsAdvisorsBindEmpireLoad(WindowsAdvisors *a,
    void (*load)(void *owner,int32_t slot),void *owner)
{
    if(a!=NULL) {a->empireLoadSlot=load;a->empireLoadOwner=owner;}
}
void WindowsAdvisorsEditorPopup(void *advisors,int32_t message)
{
    if(advisors!=NULL) AdvisorPopupOpen(advisors,(uint32_t)message,PopupNoOperation,1u);
}
/* The panel origin 0x00F53F0C/0x00F53F08 the palace salary button 0x0040AD30 sets. */
void WindowsAdvisorsPanelCells(WindowsAdvisors *a,int32_t **x,int32_t **y)
{
    *x=a!=NULL?&a->panelX:NULL;*y=a!=NULL?&a->panelY:NULL;
}
/* 0x004264D0 over the advisors' popup: the building info buttons open it. */
PopupWindowState *WindowsAdvisorsPopup(WindowsAdvisors *a)
{
    return a!=NULL?&a->popup:NULL;
}
void WindowsAdvisorsChangeTax(void *advisors,uint32_t token)
{
    WindowsAdvisors *const a=advisors;
    if(a==NULL) return;
    a->initializeBound=WindowsSimulationBindAdvisors(a->simulation,&a->initialize);
    if(a->initializeBound) FinanceTaxAction(a,token);
}
void WindowsAdvisorsArmPopup(WindowsAdvisors *a)
{
    if(a==NULL) return;
    a->popup.currentWindow=*a->currentWindow;
    a->popup.originX=a->host->graphics.uiOriginX;
    a->popup.originY=a->host->graphics.uiOriginY;
}
void WindowsAdvisorsShowPopup(WindowsAdvisors *a)
{
    if(a==NULL||a->popup.currentWindow!=WindowPopup||*a->currentWindow==WindowPopup) return;
    *a->currentWindow=WindowPopup;
    a->host->graphics.redrawRequested=1;
    advisorPopupActive=1;a->shown=0;
}
/* 0x004C7F30 over the message dialog cells, or NULL before they exist. */
const MessageDialogLiveCloseContext *WindowsAdvisorsDialogClose(
    WindowsAdvisors *a)
{
    if(a==NULL||a->currentWindow==NULL) return NULL;
    /* Mission start asks for the close cells before the first advisor frame
       has bound the window globals the dialog binding reads (fonts). */
    if(a->globals.fonts==NULL&&WindowsCityUiBindWindowDraw(a->host,&a->draw))
        BindDraw(a);
    return BindMessageDialog(a)?&a->dialogClose:NULL;
}
const EditorCityRouteLiveContext *WindowsAdvisorsEditorRoute(WindowsAdvisors *a)
{
    /* The advisor page cells BindWorldMap reads (the cities 0x0077DE00). */
    if(a==NULL||!WindowsCityUiBindWindowDraw(a->host,&a->draw)) return NULL;
    BindDraw(a);
    if(!BindWorldMap(a)) return NULL;
    WindowsStartupHost *const h=a->host;
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    CityWarningContext *const warnings=WindowsSimulationCityWarnings(a->simulation);
    const uint32_t *const tutorialCounter=
        saved->destinations[ChunkTutorialCounter];
    SavedGameInitializeContext *const init=MissionSceneInitialize(a->scene);
    MapViewPoint *const views=saved->destinations[ChunkEmpireCitySlots];
    /* 0x0040B590 is also the play-mode Kingdom button: its 0x00409FA0 tail
       reads the tutorial flags 0x007027B8, mission 0x00E38EA8, rules
       0x005794B0 and stores 20 into 0x00D3B17C. */
    const TutorialCompletionContext *const tutorial=
        WindowsSimulationTutorialCompletion(a->simulation);
    WindowsCityMessages *const messages=WindowsSimulationCityMessages(a->simulation);
    if(warnings==NULL||tutorialCounter==NULL||init->currentClimate==NULL||views==NULL||
        tutorial==NULL||messages==NULL) return NULL;
    a->routeSecondaryText.catalog=h->textSelection.catalog;
    a->empireRouteEntry=(EditorCityRouteLiveContext){.editorActive=&h->editorActive,
        .customScenario=&h->settings.isCustomScenario,.tutorialCounter=tutorialCounter,
        .displayMode=EditorRouteDisplayMode(a),.currentWindow=a->currentWindow,
        .messageBox=a->messageBox,.messageBoxOperations=a->messageBoxOperations,
        .redraw=&h->graphics.redrawRequested,.selectedRoute=&a->worldSelectedRoute,
        .worldMarkerCount=(uint32_t *)(void *)&a->worldMarkerCount,
        .cityMapKind=(uint32_t *)(void *)&e->empireTool,
        .cityMapActive=(uint32_t *)(void *)&e->empireAddKind,
        .warnings=warnings,.scroll=&a->worldScroll,
        .selectedMapPoint=(const uint32_t *)(const void *)init->currentClimate,
        .committedMapPoint=&EmpireMetadata(a)->environment,.mapPoints=views,
        /* The 640x480 message box: 0x004CC110 (E20768) and 0x004CC160 (E20764). */
        .primaryText=&h->textSelection,.secondaryText=&a->routeSecondaryText,
        .tutorialFlags=tutorial->flags,.selectedMission=tutorial->missionId,
        .tutorialRules=tutorial->rules,.tutorial=tutorial,
        .nextWindow=&messages->previousWindow};
    return &a->empireRouteEntry;
}

static int32_t AdvisorsFrameBody(WindowsAdvisors *a,int32_t mouseX,int32_t mouseY,
    const CameraScrollInput *scroll)
{
    WindowsStartupHost *const h=a->host;
    if(!WindowsCityUiBindWindowDraw(h,&a->draw)) return 0;
    BindDraw(a);
    if(*a->currentWindow==WindowSalary||*a->currentWindow==WindowSalaryFromInfo||
       *a->currentWindow==WindowDonate||*a->currentWindow==WindowGift)
        return RequestDialogFrame(a);
    if(*a->currentWindow==WindowMessageDialog) return MessageDialogFrame(a,mouseX,mouseY);
    if(*a->currentWindow==WindowBurialProvisions) return BurialDialogFrame(a);
    if(*a->currentWindow==WindowMissionWon) return VictoryDialogFrame(a);
    if(*a->currentWindow==WindowCampaignTransition) return MissionEndTransitionFrame(a);
    if(*a->currentWindow==WindowMissionEnd) return MissionEndFrame(a);
    if(*a->currentWindow==WindowWorldMap) return WorldMapFrame(a,scroll);
    if(*a->currentWindow==WindowEditorEmpireMap||*a->currentWindow==WindowEditorEmpireWarning)
        return EmpireEditorFrame(a,scroll);
    if(*a->currentWindow==WindowTradeRouteOpened) return TradeOpenedFrame(a);
    if(*a->currentWindow==WindowFestival) return FestivalDialogFrame(a,mouseX,mouseY);
    if(*a->currentWindow==WindowHoldFestival) return HoldFestivalFrame(a,mouseX,mouseY);
    if(*a->currentWindow==WindowPopup) return PopupFrame(a,mouseX,mouseY);
    if(*a->currentWindow==WindowResourceSettings) return ResourceSettingsFrame(a,mouseX,mouseY);
    if(*a->currentWindow==WindowSummaryAdvice) {
        /* 4D71C0 case 0x4F: 0x00538050 alone over the page; no foreground; input:
           right click -> 7, else the advisor button of player+0x4768 when 6FDC88 enables it
           (its image tip 0x00425BC0 at +32,+272 from 40 plus the advisor). */
        CityRecord *const p=AdvisorPlayer(a);
        if(!a->summaryBound||a->open.tutorialAdvisors==NULL) return 0;
        if(h->graphics.redrawRequested!=0||a->shown==0) {
            a->shown=1;
            ImageButtonRecord *table[13];
            for(int32_t i=0;i<13;++i) table[i]=&a->adviceButtons[i];
            (void)CitySummaryAdviceLive(&a->summary,&a->requests,h->buttonParameter,
                &p->adviceAdvisor,a->open.tutorialAdvisors,table);
            h->graphics.redrawRequested=0;
        }
        const MouseUpdateState *const mouse=&h->gameInput->mouse;
        if(mouse->rightButtonReleased!=0) {
            *a->currentWindow=WindowAdvisors;h->graphics.redrawRequested=1;
            return 1;
        }
        const int32_t i=p->adviceAdvisor;
        if(i>=0&&i<13&&a->open.tutorialAdvisors[i]!=0) {
            WindowsCityUiImageTooltip(h,a->panelX+32,a->panelY+272,
                &a->adviceButtons[i],1,i+40);
            a->input.cursorX=mouseX;a->input.cursorY=mouseY;
            a->input.leftPressed=mouse->leftButtonPressed;
            a->input.rightPressed=mouse->rightButtonPressed;
            a->input.leftDown=mouse->leftButtonDown;
            a->input.userData=a;a->input.dispatch=Dispatch;
            (void)ImageButtonsHandleMouse(a->panelX+32,a->panelY+272,
                &a->adviceButtons[i],1,27,&a->input);
        }
        return 1;
    }
    if(*a->currentWindow==WindowGodHelp) {
        /* 4D71C0 case 0x50: 0x00538850 alone over the page on screen; no foreground;
           input: right click -> 7. */
        if(h->graphics.redrawRequested!=0||a->shown==0) {
            a->shown=1;
            WindowsCityUiDrawGodHelp(h,&h->buttonParameter,&a->panelX,&a->panelY);
            h->graphics.redrawRequested=0;
        }
        if(h->gameInput->mouse.rightButtonReleased!=0) {
            *a->currentWindow=WindowAdvisors;h->graphics.redrawRequested=1;
        }
        return 1;
    }
    /* Background 0x00520EA0 on a redraw request (cleared after it, as 4D71C0
       does), then the foreground 0x00521060, the help button and the page rows. */
    /* The opening frame's request is consumed by the city frame that ran the
       action, so the first window 7 frame also draws the background. */
    if(*a->currentWindow==WindowLaborPriority) {
        /* 4D71C0 case 0x2A: 520F40, 521080, 5215D0, 521800; foreground 5219C0;
           input: right click back to window 7, else the 5C4BB8 rows. */
        if(h->graphics.redrawRequested!=0||a->shown==0) {
            a->shown=1;
            AdvisorFrameDraw(&a->frame);
            LaborAdvisorDraw(&a->labor);
            LaborAdvisorDrawCategories(&a->labor);
            LaborPriorityPopupDraw(&a->labor);
            h->graphics.redrawRequested=0;
        }
        LaborPriorityPopupDrawFocus(&a->labor);
        if(h->gameInput->mouse.rightButtonReleased!=0) {
            *a->currentWindow=WindowAdvisors;h->graphics.redrawRequested=1;
            return 1;
        }
        if(a->initializeBound) (void)LaborGeneric(a,a->priorityButtons,a->priorityLimit+1);
        return 1;
    }
    if(h->graphics.redrawRequested!=0||a->shown==0) {
        a->shown=1;
        AdvisorWindowDraw(&a->frame);
        h->graphics.redrawRequested=0;
    }
    UiRedrawSet(h,1); /* E38DC9 */
    WindowAdvisorsDrawForeground(&a->openTicks,&h->graphics.redrawRequested);
    a->draw.imageButtons(a->draw.userData,a->panelX,(a->panelHeight-2)*16+a->panelY,a->help,1);
    if(a->currentAdvisor==AdvisorLabor) {
        WindowsCityUiSquareDraw(h,a->panelX,a->panelY,a->wageArrows,2); /* 0x004256A0 */
        LaborAdvisorDrawCategories(&a->labor);
    }
    else if(a->currentAdvisor==AdvisorMilitary&&a->military.formations!=NULL&&a->draw.borderRect!=NULL)
        MilitaryAdvisorDrawForeground(&a->military);
    else if(a->currentAdvisor==AdvisorNavy&&a->military.walkers!=NULL&&a->draw.borderRect!=NULL)
        NavyAdvisorDrawForeground(&a->military); /* 0x00523BB0 */
    else if(a->currentAdvisor==AdvisorPolitical&&a->request.cities!=NULL)
        AdvisorPoliticalControlsLive(&a->political); /* 0x00524840 */
    else if(a->currentAdvisor==AdvisorRatings&&a->ratingsBound)
        TabStripDrawAll(&a->ratingTabs); /* 0x004F7770 */
    else if(a->currentAdvisor==AdvisorPopulation&&a->populationBound)
        WindowsCityUiTwoButtonFocus(h,&a->focus,&a->graphPreviousFocus,
            &a->panelX,&a->panelY); /* 0x005271F0 */
    else if(a->currentAdvisor==AdvisorFinance&&WindowsCityUiTaxArrows(h)!=NULL)
        WindowsCityUiSquareDraw(h,a->panelX,a->panelY,
            WindowsCityUiTaxArrows(h),2); /* 0x004D7D14 */
    else if(a->currentAdvisor==AdvisorReligion&&a->religionBound)
        InfoDrawSecondaryBorder(&a->festivalBorder); /* 0x005292B0 */
    else if(a->currentAdvisor==AdvisorMonuments&&a->monumentsBound)
        MonumentProvisionDrawLive(&a->provisions); /* 0x0052B6D0 */
    else if(a->currentAdvisor==AdvisorTrade&&a->resourcesBound)
        ResourceListDrawLive(&a->resourceList);
    UiRedrawSet(h,0); /* 0x004D82EF */
    /* Input, window 7 branch of 0x004D8310: tabs, help, right click. */
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    a->input.cursorX=mouseX;a->input.cursorY=mouseY;
    a->input.leftPressed=mouse->leftButtonPressed;
    a->input.rightPressed=mouse->rightButtonPressed;
    a->input.leftDown=mouse->leftButtonDown;
    a->input.userData=a;a->input.dispatch=Dispatch;
    /* 4DBF4E: tips 10.. for the tabs 5F8320 and 25 for the help 5C7B80. */
    WindowsCityUiImageTooltip(h,h->graphics.uiOriginX,a->panelY+0x1b0,
        a->tabs,AdvisorTabs,10);
    if(ImageButtonsHandleMouse(h->graphics.uiOriginX,a->panelY+0x1b0,
        a->tabs,AdvisorTabs,0,&a->input)!=0) return 1;
    if(*a->currentWindow!=WindowAdvisors) return 1;
    WindowsCityUiImageTooltip(h,a->panelX,(a->panelHeight-2)*16+a->panelY,
        a->help,1,25);
    if(ImageButtonsHandleMouse(a->panelX,(a->panelHeight-2)*16+a->panelY,
        a->help,1,4,&a->input)!=0) return 1;
    if(mouse->rightButtonReleased!=0) { /* E38DF8 */
        *a->currentWindow=WindowCity;h->graphics.redrawRequested=1;
        AdvisorPlayer(a)->resourceListFilter=0;
        return 1;
    }
    if(a->currentAdvisor==AdvisorLabor&&a->initializeBound) {
        if(LaborGeneric(a,a->laborRows,9)!=0) return 1;
        WindowsCityUiSquareFocus(h,a->panelX,a->panelY,a->wageArrows,2,10);
        WindowsCityUiSquareInput(h,a->panelX,a->panelY,a->wageArrows,2,
            LaborWageAction,a);
    }
    else if(a->currentAdvisor==AdvisorTrade&&a->resourcesBound) { /* 0x004DC24D */
        const int32_t rows=*a->resourceList.resourceCount;
        const int32_t n=(rows>15?15:rows)+3;
        if(LaborGeneric(a,a->resourceRows,n)==0) {
            a->resourceScroll.input.mouseX=&h->gameInput->mouse.logicalX;
            a->resourceScroll.input.mouseY=&h->gameInput->mouse.logicalY;
            a->resourceScroll.input.mouseActive=&h->gameInput->mouse.leftButtonDown;
            a->resourceScroll.input.redraw=&h->graphics.redrawRequested;
            (void)UiPlayerListScrollClick(&a->resourceScroll); /* 0x0055BB90 */
        }
    }
    else if((a->currentAdvisor==AdvisorPopulation&&a->populationBound)||a->currentAdvisor==AdvisorPolitical||
        (a->currentAdvisor==AdvisorRatings&&a->ratingsBound)||
        (a->currentAdvisor==AdvisorMilitary&&a->military.formations!=NULL)||
        (a->currentAdvisor==AdvisorNavy&&a->military.walkers!=NULL)||
        (a->currentAdvisor==AdvisorReligion&&a->religionBound)||(a->currentAdvisor==AdvisorSummary&&a->summaryBound)||
        (a->currentAdvisor==AdvisorMonuments&&a->monumentsBound)) {
        static const uint8_t counts[15]={0,9,20,20,8,4,0,2,0,0,0,1,0,12,8};
        if(LaborGeneric(a,a->pageButtons[a->currentAdvisor],counts[a->currentAdvisor])!=0)
            return 1;
        if(a->currentAdvisor==AdvisorReligion) (void)LaborGeneric(a,a->religionGods,5);
    }
    else if(a->currentAdvisor==AdvisorFinance&&a->initializeBound&&
        WindowsCityUiTaxArrows(h)!=NULL) { /* 0x004DC459 */
        SquareButtonRecord *const tax=WindowsCityUiTaxArrows(h);
        WindowsCityUiSquareFocus(h,a->panelX,a->panelY,tax,2,10);
        WindowsCityUiSquareInput(h,a->panelX,a->panelY,tax,2,FinanceTaxAction,a);
    }
    return 1;
}
/* Mouse help after the window's input, as the frame 0x004D6B60 orders it. */
static void AdvisorsTooltip(WindowsAdvisors *a)
{
    WindowsStartupHost *const h=a->host;
    const EmpireCityTradeLive *const t=&a->worldTrade;
    EmpireTradeTooltipView *trade=NULL;
    const SavedSceneStorage *const saved=MissionSceneStorage(a->scene);
    if(*a->currentWindow==WindowWorldMap&&t->objects!=NULL&&t->players!=NULL) {
        const CityRecord *const player=
            t->players+*t->currentPlayer;
        const int16_t ra[3]={player->raTradeBonusMonths, /* the Ra trade modifiers */
            player->raTradePenaltyMonths,player->raTradeMinorPenaltyMonths};
        a->worldTip=(EmpireTradeTooltipView){.objects=t->objects,.cities=t->cities,
            .routeLimits=t->limits,.selectedObject=*t->selectedObject,
            .selectedCity=*t->selectedCity,.screenWidth=*t->screenWidth,
            .screenHeight=*t->screenHeight,.mouseX=h->gameInput->mouse.logicalX,
            .mouseY=h->gameInput->mouse.logicalY,.raBonus=ra[0],.raPenalty=ra[1],
            .raMinorPenalty=ra[2],.textWidth=t->textWidth};
        trade=&a->worldTip;
    }
    WindowsEditorCellsContext *const editor=WindowsEditorCells();
    const int editorMap=(*a->currentWindow==WindowEditorEmpireMap||
        *a->currentWindow==WindowEditorEmpireWarning)&&a->empireTablesBound;
    if(editorMap&&t->objects!=NULL) { /* 0x004C95D0 reads the editor's object */
        a->worldTip=(EmpireTradeTooltipView){.objects=t->objects,.cities=t->cities,
            .routeLimits=t->limits,.selectedObject=editor->empireObject,
            .screenWidth=*t->screenWidth,.screenHeight=*t->screenHeight,
            .mouseX=h->gameInput->mouse.logicalX,.mouseY=h->gameInput->mouse.logicalY,
            .textWidth=t->textWidth};
        trade=&a->worldTip;
    }
    const WindowsTooltipOwner owner={.focus=&a->focus,
        .advisor=(const int32_t *)(const void *)&a->currentAdvisor,
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,.trade=trade,
        .empireObjects=t->objects,.selectedObject=a->worldSelectedObject,
        .editorObject=&editor->empireObject,
        .editorSoldRows=editorMap?a->empireSellRows:NULL,
        .editorTradeRows=editorMap?a->empireTradeRows:NULL,
        .gods=(const uint16_t *)(const void *)MissionSceneGodsEnabled(a->scene),
        .players=saved->view.players,
        .currentPlayer=(const int32_t *)(const void *)saved->view.currentPlayer,
        .luxury=a->resourcesBound?&a->luxury:NULL};
    WindowsCityUiTooltipFrame(h,&owner);
}
int32_t WindowsAdvisorsFrame(WindowsAdvisors *a,int32_t mouseX,int32_t mouseY,
    const CameraScrollInput *scroll)
{
    if(a==NULL) return 0;
    if(!WindowsAdvisorsOwnsWindow(*a->currentWindow)) {a->shown=0;return 0;}
    WindowsCityUiTooltipInputPrefix(a->host); /* 0x004D8310 prefix */
    const int32_t drawn=AdvisorsFrameBody(a,mouseX,mouseY,scroll);
    if(drawn!=0) AdvisorsTooltip(a);
    return drawn;
}
