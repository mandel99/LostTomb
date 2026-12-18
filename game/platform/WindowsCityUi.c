#include "assets/ImageGroups.h"
#include "core/NativeFunctionIds.h"
#include "scenario/AllowedBuildings.h"
#include "platform/WindowsCityUi.h"
#include "building/BuildingTypeIds.h"
#include "platform/WindowsClock.h"
#include "ui/DebugInfo.h"
#include "ui/LabelText.h"
#include "ui/MenuPanelsLive.h"
#include "ui/WindowIds.h"
#include "ui/PopupMessage.h"
#include "ui/FocusButtonsLive.h"
#include "ui/UnitPanelLive.h"
#include "ui/HelpPanelLive.h"

#include "ui/AdvisorGraphsLive.h"
#include "ui/RatingsAdvisorLive.h"
#include "scenario/MissionScene.h"
#include "scenario/SceneCounts.h"
#include "rendering/MinimapMetricBindings.h"
#include "ui/WalkerVoiceNames.h"
#include "ui/BuildingInfoLive.h"
#include "ui/BuildingInfoIndustryLive.h"
#include "ui/BuildingInfoProgramData.h"
#include "ui/BuildingInfoActionBindings.h"
#include "ui/BuildingInfoDrawBindings.h"
#include "ui/BuildingInfoServicesLive.h"
#include "platform/WindowsGameInput.h"
#include "platform/WindowsStartupHost.h"
#include "platform/WindowsSimulation.h"
#include "platform/WindowsAdvisors.h"
#include "platform/WindowsNativeCells.h"
#include "platform/WindowsCityKeys.h"
#include "scenario/PlayerRecord.h"
#include "platform/WindowsCityConstruction.h"
#include <mmsystem.h>
#include "ui/CityChromeDraw.h"
#include "ui/ButtonBorder.h"
#include "ui/CoverageAdvisorsLive.h"
#include "ui/PanelAndSlider.h"
#include "ui/CityInputActions.h"
#include "ui/CityInputProgramData.h"
#include "ui/CityInputActionBindings.h"
#include "platform/WindowsTimedWindow.h"
#include "ui/WindowStateActions.h"
#include "ui/SidebarContent.h"
#include "ui/SidebarLayout.h"
#include "rendering/MinimapImage.h"
#include "rendering/MinimapBuilding.h"
#include "rendering/WalkerOverlay.h"
#include "ui/CityIngameDispatch.h"
#include "ui/ConstructionInput.h"
#include "ui/ConstructionFinish.h"
#include "ui/MenuDropdownDraw.h"
#include "ui/WindowDrawOperations.h"
#include "ui/OptionsWindows.h"
#include "ui/TooltipHoverLive.h"
#include "ui/TooltipOverlayLive.h"
#include "ui/TooltipTextPanels.h"
#include "ui/ResourceQuantityLive.h"
#include "ui/BuildingWarningLive.h"
#include "building/RecordLeafQueries.h"
#include "building/PercentageCaption.h"
#include "ui/CityMessageRecord.h"
#include "military/FormationRecord.h"
#include "ui/ActiveTooltipLive.h"
#include "runtime/PendingUiState.h"
#include "platform/WindowsMenuState.h"
#include "platform/WindowsMissionRuntime.h"
#include "platform/WindowsBuildingInfo.h"
#include "ui/WindowExtensionsLive.h"
#include "commerce/StorageVisibleLive.h"
#include "core/StaticObjects.h"
#include "core/IntegerClamp.h"
#include <stddef.h>
#include "ui/ResourceListLive.h"
#include "ui/ListScrollLive.h"
#include "ui/AdvisorFestivalLive.h"
#include "ui/AdditionalDrawLeaves.h"
#include "ui/CitySummaryLive.h"
#include "ui/AdvisorGraphsLive.h"
#include "ui/WarningDrawLive.h"
#include "ui/BriefingHint.h"
#include "runtime/CityWarningClear.h"
#include "platform/WindowsCityMessages.h"
#include "platform/WindowsCheats.h"
#include "scenario/ScenarioMetadata.h"
#include "platform/WindowsEditor.h"
#include "ui/SelectionListLive.h"
#include "ui/ActiveTooltipLive.h"
#include "ui/EditorCityTools.h"
#include "editor/ScenarioSettingsWindow.h"
#include "editor/NavigationButtons.h"
#include "editor/CityRouteButtons.h"
#include "editor/EventButtons.h"
#include "editor/EventEditWindow.h"
#include "editor/ModalActions.h"
#include "map/Moisture.h"
#include "map/SurfaceTiles.h"
#include "runtime/TextInputState.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "ui/FileMenuDrawLive.h"
#include "events/EventQueries.h"
#include "ui/CityMissionStatus.h"
#include "ui/PanelExtensions.h"
#include "ui/ScenarioGeneralPanelLive.h"
#include "ui/ScenarioPanelsLive.h"
#include "ui/ScenarioGoalsLive.h"
#include "ui/ScenarioMonumentLive.h"
#include "ui/EditorGodsWindow.h"
#include "ui/EventListScroll.h"
#include "ui/FileMenuDrawLive.h"
#include "ui/MainMenu.h"
#include "ui/ImageButtonInput.h"
#include "editor/EventListWindow.h"
#include "editor/EventList.h"
#include "editor/EventSummary.h"
#include "editor/NumericDialog.h"
#include "editor/PopupActions.h"
#include "editor/PermissionButtons.h"
#include "editor/GodButtons.h"
#include "editor/MonumentButtons.h"
#include "editor/OptionButtons.h"
#include "commerce/ResourceAvailability.h"
#include "commerce/OurCityResource.h"
#include "commerce/EmpireQueries.h"
#include "editor/EmpireResourceValidation.h"
#include "building/BuildingRequirements.h"
#include "monuments/Stages.h"
#include "monuments/ProvisionKinds.h"
#include "monuments/Definitions.h"
#include "monuments/GoalScoreLive.h"
#include "scenario/DefinitionCounts.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "WindowsCityUiDefaults.inc"
#include "WindowsCityUiMenuRows.inc"

#define ROW_COUNT(rows) ((int16_t)(sizeof(rows)/sizeof((rows)[0])))
/* Dropdown header data over the native rows. The game action arrays are
   filled in OpenUi by WindowsMenuState.c; a row without a bound owner keeps
   a NULL invoke, and the dropdown skips it. See NEXT.md for the open rows. */
static const MenuDropdownRow *const gameItems[4]={gameRows0,gameRows1,gameRows2,gameRows3};
static const MenuDropdownRow *const editorItems[4]={editorRows0,editorRows1,editorRows2,editorRows3};
static const int16_t gameCounts[4]={ROW_COUNT(gameRows0),ROW_COUNT(gameRows1),ROW_COUNT(gameRows2),ROW_COUNT(gameRows3)};
static const int16_t editorCounts[4]={ROW_COUNT(editorRows0),ROW_COUNT(editorRows1),ROW_COUNT(editorRows2),ROW_COUNT(editorRows3)};
static MenuDropdownAction gameActions0[ROW_COUNT(gameRows0)];
static MenuDropdownAction gameActions1[ROW_COUNT(gameRows1)];
static MenuDropdownAction gameActions2[ROW_COUNT(gameRows2)];
static MenuDropdownAction gameActions3[ROW_COUNT(gameRows3)];
static MenuDropdownAction editorActions0[ROW_COUNT(editorRows0)];
static MenuDropdownAction editorActions1[ROW_COUNT(editorRows1)];
static MenuDropdownAction editorActions2[ROW_COUNT(editorRows2)];
static MenuDropdownAction editorActions3[ROW_COUNT(editorRows3)];
static const MenuDropdownHeaderData gameHeaderData[4]={
    {&gameItems[0],&gameCounts[0],gameActions0},{&gameItems[1],&gameCounts[1],gameActions1},
    {&gameItems[2],&gameCounts[2],gameActions2},{&gameItems[3],&gameCounts[3],gameActions3}};
static const MenuDropdownHeaderData editorHeaderData[4]={
    {&editorItems[0],&editorCounts[0],editorActions0},{&editorItems[1],&editorCounts[1],editorActions1},
    {&editorItems[2],&editorCounts[2],editorActions2},{&editorItems[3],&editorCounts[3],editorActions3}};

/* Build popup geometry, indexed by item count. Entries 0..24 are the native
   table at Pharaoh.exe 0x005CF63C ({yOffset, width}, read from the pinned
   executable). Item counts reach 30, so all 31 native entries are kept. */
#define BuildPopupSizeCount 31
static const CityBuildPopupSize buildPopupSizes[BuildPopupSizeCount]={
    {44,45},{322,9},{306,10},{274,12},{258,13},{226,15},{210,16},{178,18},{162,19},
    {130,21},{114,22},{82,24},{66,25},{34,27},{18,28},{-14,30},{-30,31},{-46,32},
    {-62,33},{-78,34},{-78,35},{-94,36},{-94,37},{-110,38},{-110,39},
    {162,19},{162,19},{162,19},{162,19},{162,19},{162,19}};

/* Money suffix for the popup cost text: native 0x00520000 pushes 0x005F89CC
   (instruction 0x0052088B) for its BitmapTextDrawNumberNative call. Its bytes
   are "Db", so the original shows e.g. "50Db". */
static const char buildPopupMoneyPostfix[]="Db";

/* Build popup item rectangles: Pharaoh.exe 0x005C28A8, 30 rows of 28 bytes (first four words). */
static const MenuRect buildPopupRects[30]={
    {0,0,256,20},
    {0,24,256,44},
    {0,48,256,68},
    {0,72,256,92},
    {0,96,256,116},
    {0,120,256,140},
    {0,144,256,164},
    {0,168,256,188},
    {0,192,256,212},
    {0,216,256,236},
    {0,240,256,260},
    {0,264,256,284},
    {0,288,256,308},
    {0,312,256,332},
    {0,336,256,356},
    {0,360,256,380},
    {0,384,256,404},
    {0,408,256,428},
    {0,432,256,452},
    {0,456,256,476},
    {0,480,256,500},
    {0,504,256,524},
    {0,528,256,548},
    {0,552,256,572},
    {0,576,256,596},
    {0,600,256,620},
    {0,624,256,644},
    {0,648,256,668},
    {0,672,256,692},
    {0,696,256,716},
};

static uint32_t PendingProblemClock(void *userData)
{(void)userData;return WindowsTimeMs();}

/* 0x005763D8 holds nine rows; the input passes ten, so the tenth record is
   the bytes that follow the table: a 0,0 rectangle reaching 26704,29281 with
   trigger 0, which only takes the focus. */
enum {EditorDialogButtonCount=10,EditorDialogFocusCount=8,
    EditorScenarioNameField=5, /* 0x00784914, initialized by 0x004DE600 */
    BriefImageTag=28,BriefImageLateTag=748, /* F55C94, F57314 */
    NormalFontTag=635,InputFontTag=637}; /* F56F8C, F56F9C */
struct WindowsCityUi {
    UiLayoutState layout;
    BuildingInfoLiveState infoState;
    BuildingInfoLiveContext info;
    BuildingInfoLiveInitContext infoInitialize;
    InfoIndustryLiveContext industry;
    InfoServicesLiveContext services;
    SquareButtonRecord infoTaxArrows[2];
    BuildingInfoProgramData infoProgram;
    BuildingInfoActionBindings infoActions;
    BuildingInfoActionsLiveContext infoActionWorld;
    UnitCommandUiContext infoUnits;
    NativeLegionOrderContext infoOrders;
    FerryMapContext infoShore;
    UnitPanelLiveContext infoUnitPanel;
    uint32_t infoPixelFormat; /* 0x00E3914C */
    BuildingInfoInitBindings infoInitBindings;
    WindowsBuildingInfoWorld *infoWorld; /* 0x004F7E50 world owners */
    uint8_t infoAdvisorHover; /* 0x00E38DC8, cleared when no advisor button is hit */
    BuildingInfoDrawBindings infoDrawBindings;
    InfoPreviewContext infoPreviews;
    InfoWalkerContentContext infoWalkers;
    InfoWalkerPortraitCodeContext infoPortraitCodes;
    WalkerPortraitImages infoPortraitImages;
    int32_t infoProjectedX,infoProjectedY;   /* 0x00D3B4E4/0x00D3B4E0 */
    int32_t infoPictureX,infoPictureY;       /* 0x00D3B5E0/0x00D3B5DC */
    uint16_t infoPictureWidth,infoPictureHeight; /* 0x00D3B5BE/0x00D3B5BC */
    uint8_t infoPictures[35000];                /* seven 48x96-byte pictures */
    const WalkerSoundContext *infoWalkerSound;
    InfoVoiceStreamContext infoVoiceStream;
    InfoWalkerVoiceContext infoVoice;
    InfoWalkerSelectionVoiceContext infoSelectionVoice;
    char infoVoiceFilename[260];               /* 0x00F55A20 scratch */
    InfoTerrainContentContext infoTerrain;
    InfoProgramBorrowed infoBorrowed;
    StorageInfoDrawContext infoDrawing;
    InfoLayoutDrawContext infoLayout;
    BitmapTextCenteredNativeContext coverageNumber; /* advisor pages 9/10 */
    /* Advisor page 6: scroll bar owner, square button input and focus 7056B0. */
    const PlayerListScroll *resourceScroll;
    SquareButtonInputState resourceSquareInput;
    int32_t squareFocus;
    void (*squareAction)(void *,uint32_t);void *squareActionData; /* other pages' tokens */
    /* Advisor page 11: border bindings of 0x005292B0. */
    const AdditionalBorderBindings *festivalBorder;
    uint32_t summaryFaultReported;
    PanelFrameNativeContext infoInner,infoOuter;
    BitmapWrappedNativeContext infoWrapped;
    BitmapTextCatalogWrappedNativeContext infoCatalog;
    InfoContentDrawContext infoContent;
    InfoSquareDrawContext infoSquareDrawing;
    SquareButtonInputState infoSquareInput;
    ImageButtonInputState infoImageInput;
    ButtonHitState infoImageFocus;
    GenericButtonInputState infoGenericInput;
    GenericButtonFocusState infoGenericFocus;
    ButtonLayoutState infoButtonLayout;
    ButtonLayoutOperations infoButtonLayoutOperations;
    int32_t infoFocusPrimary,infoFocusSecondary,infoFocusBuilding;
    FoodSupplyQueryContext infoFood;
    MapHouseWaterContext infoWater;
    UiLayoutIo io;
    UiLayoutTextContext layoutText;
    UiLayoutContext layoutContext;
    GenericButton labelButtons[30]; /* initialize writes right only */
    LayoutHighlightState highlight;
    LayoutHighlightDrawing highlightDrawing;
    UiTextLayoutContext text;
    BitmapFont fonts[8];
    ImageGlyphDrawBinding glyph;
    CityChromeDrawContext chrome;
    CityTopbar topbar;
    MenuBarFocusRecord gameMenu[4],editorMenu[4];
    CityInputProgramData inputProgram;
    CityIngameButtonTables inputTables;
    CityInputActionBindings inputActions;
    EditorCityToolsContext editorTools; /* 0x00409AC0, 0x00409CF0 */
    SmallButtonState smallButtons; /* the sidebar ankh, 0x00418390 */
    ImageButtonInputState cityImageInput;
    GenericButtonInputState cityGenericInput;
    CitySidebarActionContext sidebarAction;
    /* Native 406020/406030 sidebar message actions borrow these live owners. */
    CityPendingMessageContext pendingMessages;
    GameTickGateOperations pendingClock;
    /* Build-category action (native 403D70). The construction input keeps only
       the window and redraw owners; its other members are unbound, so the
       owner runs for categories that need no construction state. */
    BuildMenuContext *buildMenu;
    ConstructionInputContext buildConstruction;
    CityBuildSelectionContext buildSelection;
    int32_t buildPopupCount,buildPopupYOffset,buildPopupWidth; /* 7056F0/E8/E4 */
    /* The overlay menu cells 0x00409D40 sets beside the popup size. */
    int32_t overlayPopupFocus,overlaySubmenuCount,overlaySubmenuFocus,overlaySubmenuIndex,
        overlaySubmenuWidth; /* 7056E0, 7056D8, 7056D4, 7056D0, 7056CC */
    int32_t overlaySubmenuOpen; /* 7056DC, open submenu id */
    /* Window 8 input (0x004D8C00) and draw (0x005208F0): the row and submenu
       buttons (0x005C2BF0, 0x005C2D08), their layout results 7056C8/7056C4,
       the submenu id 7056DC the draw reads and the focus tick 605790. */
    GenericButton overlayRows[10],overlaySubRows[10];
    GenericButtonInputState overlayInput;
    int32_t overlayFocus,overlaySubFocus,overlaySubmenu,overlayFocusTick,overlayReady;
    PanelExtensions overlayDraw;
    /* Popup drawing (native 520000). Unbound members stay NULL and are skipped. */
    CityBuildPopupDrawContext buildPopup;
    /* Build popup item input (native 403E00). */
    CityBuildMenuInputContext buildMenuInput;
    GenericButtonFocusState buildFocus;
    int32_t buildFocusedButton;
    uint32_t buildSkipReasons,buildLoggedReasons; /* PopupSkip* */
    /* Label strip renderer for the popup: the shared native label setup
       (block 16, opening 5, growing 15, blocks offset 13, three pieces per style,
       panel group 284). animations[6] = 100 is the fully open state. */
    LabelRenderer buildLabels;
    /* 0x00F53F10: the label strip counters by label id. The option windows
       use ids 2 (display, 0x00F53F18), 3 (sound), 4 (speed) and 15 (game,
       0x00F53F4C): their openers clear the counter and their draws set it
       to 50, so the strips open on the next frame. */
    int32_t labelAnimations[16];
    int32_t buildLabelCells[3]; /* draw x, draw y and image of the label strip */
    /* 0x004E2720: the tutorial hint strip and the five city warnings. */
    WindowDrawOperations warningDrawOps;
    WindowGlobals warningGlobals;
    CityWarningClearContext warningClear;
    CityWarningPositions warningPositions; /* 0x005E44A8 */
    WarningDrawLiveState warningDraw;
    const BriefingHintContext *warningHint;
    uint32_t *warningState; /* 0x00F53F34, label counters 9..13 */
    const uint8_t *gamePaused;     /* 0x00E38E60, the mission runtime's P-key byte */
    const uint8_t *royalTombTool; /* 0x006DE514 */
    /* 0x0051F790, the mission status lines after the minimap. 0x00F53F70 has
       no writer in the pinned executable, so its -debug lines stay off. */
    CityMissionStatusContext missionStatus;
    int32_t missionDebugStats;
    uint8_t missionStatusUnboundLogged;
    uint8_t warningUnboundLogged;
    SoundEffectRequestState sidebarSound;
    DigitalSoundDeviceContext sidebarSoundDevice;
    CityViewContext sidebarView;
    SidebarClipPositions sidebarPositions;
    SidebarContent content;
    SidebarBackgroundState sidebar;
    SidebarBackgroundOperations sidebarOps;
    /* 0x004DDDC0, the city repaint. Its context lives in the mission runtime,
       so the runtime binds it on the frame it owns; NULL outside a mission. */
    void (*cityRender)(void *userData);
    void *cityRenderUser;
    ImageButtonDrawState buttonDraw;
    GraphicsPrimitives graphics;
    uint32_t pixelReadScratch; /* 605B70, written by each masked pixel read */
    Minimap minimap;
    MinimapImage minimapImages;
    MinimapBuilding minimapBuildings;
    MinimapNativeMetrics minimapNative;
    OverlayMetricContext minimapTiles;
    MinimapMetricBindings minimapMetrics;
    MinimapWalkers minimapWalkers;
    WalkerOverlayContext walkerOverlay;
    WindowsStartupHost *host;
    MissionScene *scene;
    ImageDrawContext *images;
    const CityViewContext *view;
    int32_t collapsed,previousCaption,minimapDirty,editorDirty,editorView;
    int32_t commandA,commandB,previousMessageCount;
    uint8_t uiRedraw,showAll;
    /* These process globals have pinned initial value0; no saved copies. */
    int32_t previousMonth,previousTreasury,previousPopulation;
    int32_t redrawMode;
    int32_t windowSevenKey;
    uint32_t selectedMenu;
    int32_t navigationHover,navigationX,navigationY;
    int32_t sidebarSlideStep;
    /* Native E38E2C/E38E28 hit coordinates and 7056B8 focused id, written by the
       image tooltip (425BC0) and read by the dispatcher prefix. */
    ButtonHitState cityTooltip;
    /* Mouse help 0x004C8750/0x004CABD0: D3A6C8 last time, D3A6E4 text, D3A6C0
       kind, D3A6C4 window, D3A6B8/D3A6B4/D3A6BC panel, D3A6E0 reset. The commit
       0x004CA930 copies the panel to D3B13C/D3B138/D3B130, which native shares
       with the dialog scroll cells; the host keeps the tooltip copy apart. */
    int32_t tipLastMs,tipText,tipKind,tipWindow,tipX,tipY,tipAux,tipReset;
    int32_t tipAnchorX,tipAnchorY,tipAnchorAux,tipBoxX,tipBoxY,tipBoxWidth,
        tipBoxHeight,tipZeroCell,tipTile; /* tipTile: D3A6DC */
    uint16_t tipColor;
    char tipIntegerText[256]; /* E34238 */
    char tipComposed[512]; /* D3A4C0, up to the panel cells at D3A6B4 */
    int32_t keyboardField,arrowFocus,menuFocus;
    int32_t mouseDragState;
    int32_t cityTransient,topInfoFocus; /* native E94E14 and 70569C */
    /* Native menu-bar globals, from Pharaoh.exe 0x00426030 (menu select):
       return window 705728, hovered item 70572C, active header 705724,
       refresh mode F53F74 (the top bar's redrawMode). Hovered and selected
       header are menuFocus 7056A8 and selectedMenu 705730. */
    uint32_t menuReturnWindow,menuHoveredItem;
    const MenuBarFocusRecord *menuActiveHeader;
    MenuBarState menuBarState;
    /* Native 0051F0A0 writes DAT_00F53DC4/C0/BC (left edges of the top info
       cells) from the screen width: 640 -> F2,16F,1E5; 800 -> 152,1CA,28C;
       1024 -> 1ED,27D,375. Other widths leave them unchanged. Kept in native
       memory order from F53DBC, as 0x00406250 reads the block. */
    int32_t topInfoEdges[3];
    uint32_t rotateSelectedMode; /* native 705698, written by CityRotateButtonInput 0x00425840 */
    CityRotateInputContext rotateInput;
    const MenuDropdownRow *menuCurrentItem; /* native 705720 */
    uint32_t menuKeepOpen; /* native 70571C */
    MenuDropdownFocusContext menuFocusContext;
    MenuDropdownInputContext menuDropdown;
    int16_t menuScratchHeight,menuScratchWidth; /* D3B5BC/D3B5BE */
    struct RichTextState *textMetrics; /* shared E207xx metrics */
    WindowsMenuState menuState; /* File/Options/Help/Overseers owners */
    OptionsWindowState options;
    int32_t optionsFocus;
    SquareButtonRecord optionsDifficultyArrows[2];
    /* Native option-window input tables, live copies of the pinned data:
       0x56 at 0x005C2EB0 (14 rows), 0x0c at 0x005C3038 (2), 0x0b at
       0x005C3070 (6); the arrow squares 0x005C8DF8 (8) and 0x005C8D98 (4). */
    GenericButton optionsGameButtons[14],optionsSoundButtons[6],
        optionsSpeedButtons[2];
    GenericButton optionsDisplayButtons[5]; /* 0x005C2E20 */
    SquareButtonRecord optionsSoundArrows[8],optionsSpeedArrows[4];
    GenericButtonInputState optionsInput;
    /* The editor map dialog (0x00605A38 above 0): live copies of the generic
       rows 0x005763D8 and of the briefing image arrows 0x005C8EB8. */
    GenericButton editorDialogButtons[EditorDialogButtonCount];
    SquareButtonRecord editorDialogArrows[2];
    GenericButtonInputState editorDialogInput;
    int32_t editorDialogFocus; /* 0x007056C8 */
    uint8_t editorDialogReady;
    uint8_t editorWindowLogged[256],editorSelectLogged;
    /* The select list: its focus 0x007056C8, input state and the footer
       button 0x005C5E78 (drawn only with 0x00605A58 set). */
    int32_t editorSelectFocus;
    GenericButtonInputState editorSelectInput;
    GenericButton editorSelectFooter;
    /* The editor windows' generic buttons, the event list arrows 0x005D9A48
       and the numeric dialog 0x00403790 (window 0x0E). */
    GenericButton editorPanelButtons[258]; /* EditorPanelRowCount */
    GenericButtonInputState editorPanelInput;
    int32_t editorPanelFocus; /* 0x007056C8 */
    uint8_t editorPanelsReady,editorPanelLogged;
    ImageButtonRecord editorEventArrows[2];
    ImageButtonInputState editorEventArrowInput;
    int32_t editorEventPrevious; /* 0x00785D6C */
    char editorEventSummary[64]; /* 0x00785C40 */
    EditorNumericDialog editorNumeric;
    const int32_t *editorFlag; /* live E38xx editor flag of the current frame */
    MinimapClickContext minimapClick; /* minimap owner for the dispatcher */
    uint32_t modalActive,modalReturnWindow;
    uint8_t *currentWindow;
    uint8_t menuRedraw,menuRedrawMode;
    /* The Kingdom button 0x0040B590's cells, from the advisors' world map. */
    const EditorCityRouteLiveContext *editorRoute;
    /* 0x004264D0 for the editor windows' messages, from the advisors. */
    void (*editorPopup)(void *owner,int32_t message);
    void *editorPopupOwner;
    /* Building info buttons 0x0040AA50/0x0040AD30/0x004E2360: the advisors'
       popup (0x004264D0), message dialog close (0x004C7F30), the queue and
       the advisor panel origin 0x00F53F0C/0x00F53F08. The 0x004CF1F0 cells
       0x00E38DFC/E38E02/E38DF6 are kept here; no host input reads them. */
    PopupWindowState *infoPopup;
    const MessageDialogLiveCloseContext *infoDialogClose;
    const CityMessageQueueContext *infoMessages;
    /* The queue and dialog the info actions open messages through (the help
       button 0x00511C50): the shared ones with the window byte 0x00E38DDA and
       redraw 0x00E38DCA of the info window, as the native has one of each. */
    CityMessageQueueContext infoMessageQueue;
    MessageDialogOpenState infoMessageDialog;
    int32_t *infoPanelX,*infoPanelY;
    InputTransientResetState infoInputTransient;
    /* The event window's edit cells (0x0078A636 the value, the field and the
       phrase) its buttons and their list and keypad completions share. */
    EventEditorContext editorEventEdit;
};

static void OptionsTablesInitialize(struct WindowsCityUi *u);

/* Pinned DWORD table at5F8260, including its final zero sentinel. */
static const int32_t sidebarSlideOffsets[48]={
    1,2,3,4,5,6,7,8,10,12,14,16,18,21,24,27,30,33,37,41,45,49,
    54,59,64,70,76,83,91,99,106,113,119,125,130,135,139,143,146,
    149,152,154,156,158,160,162,165,0};

static struct WindowsCityUi *OpenUi(WindowsStartupHost *h)
{
    if(h->cityUi!=NULL) return h->cityUi;
    struct WindowsCityUi *const u=calloc(1,sizeof(*u));
    if(u==NULL) return NULL;
    memcpy(u->gameMenu,nativeGameMenu,sizeof(u->gameMenu));
    memcpy(u->editorMenu,nativeEditorMenu,sizeof(u->editorMenu));
    /* Pinned5C8D38 two mutable tax-arrow rows (also finance page 12); tokens are never executed
     * as process addresses. */
    const SquareButtonRecord tax[2]={{180,70,18,24,ActionChangeTax,0,0,0,4,1,0},
        {204,70,16,24,ActionChangeTax,0,0,0,4,0,0}};
    memcpy(u->infoTaxArrows,tax,sizeof(tax));
    OptionsTablesInitialize(u);
    if(CityInputProgramDataInitializeOnce(&u->inputProgram,
        CityInputActionBindingsResolveCompiled,&u->inputActions)!=
        CityInputProgramReady){free(u);return NULL;}
    CityInputProgramDataBindTables(&u->inputProgram,&u->inputTables);
    UiLayoutBindStdio(&u->io);
    /* Native label words are the textEntry fields of the mutable game rows:
       Help items 1/2 (5C9022, 5C9032), Options items 4/6/7 (5C8FD2, 5C8FF2,
       5C9002). The secondary tooltip word 5C9062 is unresolved. */
    const WindowsMenuLabels labels={
        .tooltipsPrimary=(uint16_t *)(void *)&gameRows2[1].textEntry,
        .warnings=(uint16_t *)(void *)&gameRows2[2].textEntry,
        .autosave=(uint16_t *)(void *)&gameRows1[6].textEntry,
        .pyramidSpeedup=(uint16_t *)(void *)&gameRows1[7].textEntry,
        .classicalNames=(uint16_t *)(void *)&gameRows1[4].textEntry};
    WindowsMenuStateInitialize(&u->menuState,h,&labels);
    /* Counts match the row tables by construction; a NULL invoke skips. */
    (void)WindowsMenuStateFillRowActions(&u->menuState,0,gameActions0,ROW_COUNT(gameRows0));
    (void)WindowsMenuStateFillRowActions(&u->menuState,1,gameActions1,ROW_COUNT(gameRows1));
    (void)WindowsMenuStateFillRowActions(&u->menuState,2,gameActions2,ROW_COUNT(gameRows2));
    (void)WindowsMenuStateFillRowActions(&u->menuState,3,gameActions3,ROW_COUNT(gameRows3));
    (void)WindowsMenuStateFillEditorRowActions(&u->menuState,0,editorActions0,ROW_COUNT(editorRows0));
    (void)WindowsMenuStateFillEditorRowActions(&u->menuState,1,editorActions1,ROW_COUNT(editorRows1));
    (void)WindowsMenuStateFillEditorRowActions(&u->menuState,2,editorActions2,ROW_COUNT(editorRows2));
    (void)WindowsMenuStateFillEditorRowActions(&u->menuState,3,editorActions3,ROW_COUNT(editorRows3));
    h->cityUi=u;
    return u;
}

static struct WindowsCityUi *BindFrame(WindowsStartupHost *h,
    ImageDrawContext *images,const WindowsCityUiScene *scene,
    uint8_t *window,const int32_t *groups)
{
    const SavedSceneStorage *const saved=scene->saved;
    const int32_t *const editorActive=scene->view->event54SuppressFlood;
    if(h->gameFrameLocked==0 || h->nativeForceRefresh==NULL || editorActive==NULL) return NULL;
    struct WindowsCityUi *const u=OpenUi(h);
    if(u==NULL || scene->textMetrics==NULL) return NULL;
    WindowsMenuStateBindMapPoints(&u->menuState,saved!=NULL?
        saved->view.metadata:NULL);
    for(int32_t i=0;i<8;++i) {
        const BitmapFont *const f=WindowsStartupHostNativeFont(h,634+i);
        if(f==NULL || f->firstImage==0) return NULL;
        u->fonts[i]=*f;
        u->glyph=(ImageGlyphDrawBinding){images,h->textInput.drawing.color};
        ImageBindBitmapFont(&u->fonts[i],&u->glyph);
    }
    u->layoutText=(UiLayoutTextContext){&h->textSelection,&u->fonts[1],
        BitmapNativeGlyphMap(),&h->bitmapCurrentGlyph,&h->textSelection.current};
    u->layoutContext=(UiLayoutContext){&u->layout,&u->layoutText,
        u->labelButtons,&u->io};
    UiLayoutBindHighlight(&u->highlight,&u->highlightDrawing,images,
        &groups[ImageGroupOuterPanel],&groups[ImageGroupButtonBorder],&h->bitmapCurrentGlyph,
        &images->clip->drawX,&images->clip->drawY);
    u->text=(UiTextLayoutContext){&u->layoutContext,&u->highlight,
        window,&u->windowSevenKey,&h->textSelection,&h->textInput.drawing,
        BitmapNativeGlyphMap(),&h->textSelection.current,
        &h->bitmapCenterOffset,h->textInput.drawing.resetFlag,h->bitmapTextBuffers};
    u->chrome=(CityChromeDrawContext){
        .images=images,.text=&u->text,.fonts=u->fonts,.fontCount=8,
        .screenWidth=&h->graphics.renderWidth,.headerImageBase=&groups[ImageGroupSidebar],
        .spriteGroupBases=(const int32_t *)(const void *)&h->spriteTags[0].imageIndex,
        .gameMenu=u->gameMenu,.editorMenu=u->editorMenu,
        .selectedMenu=&u->selectedMenu,.menuRedraw=&u->menuRedraw,
        .menuRedrawMode=&u->menuRedrawMode,.forceRefresh=h->nativeForceRefresh,
        .menuButton=u->inputProgram.compass,.drawX=&images->clip->drawX,
        .drawY=&images->clip->drawY,.activeImage=&h->bitmapCurrentGlyph};
    u->topbar=(CityTopbar){
        .windowId=window,.editorActive=editorActive,.screenWidth=&h->graphics.renderWidth,
        .currentPlayer=saved->view.currentPlayer,.players=saved->view.players,
        .month=saved->destinations[ChunkMonth],.year=saved->destinations[ChunkYear],
        .bodyFont=(const int32_t *)(const void *)&h->spriteTags[635].imageIndex,
        .negativeFont=(const int32_t *)(const void *)&h->spriteTags[638].imageIndex,
        .headingFont=(const int32_t *)(const void *)&h->spriteTags[637].imageIndex,
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,.scenarioName=saved->destinations[ChunkMapName],
        .previousPopulation=&u->previousPopulation,.previousTreasury=&u->previousTreasury,
        .previousMonth=&u->previousMonth,.redrawMode=&u->redrawMode,
        /* F53DC4, F53DC0 and F53DBC: the same cells the top-info hover reads. */
        .treasuryX=&u->topInfoEdges[2],.populationX=&u->topInfoEdges[1],
        .dateX=&u->topInfoEdges[0]};
    CityTopbarBindDrawing(&u->topbar,&u->chrome);
    u->host=h;u->images=images;u->scene=scene->scene;u->currentWindow=window;
    u->sidebarView=*scene->view;u->view=&u->sidebarView;
    u->gamePaused=scene->gamePaused;u->royalTombTool=scene->royalTombTool;
    return u;
}


static const BitmapFont *Font(struct WindowsCityUi *u,int32_t id)
{
    for(int32_t i=0;i<8;++i) if(u->fonts[i].firstImage==(uint32_t)id) return &u->fonts[i];
    return NULL; /* Native callers require a valid loaded font ID. */
}
static void Sprite(void *data,int32_t image,int32_t x,int32_t y)
{
    struct WindowsCityUi *u=data;
    u->host->bitmapCurrentGlyph=(uint32_t)image;
    u->images->clip->drawX=x;u->images->clip->drawY=y;
    (void)ImageDraw(u->images,image,x,y);
}
static GraphicsPrimitives *Target(struct WindowsCityUi *u)
{
    const SpriteClipState *c=u->images->clip;
    u->graphics.clipX0=c->clipXMin;u->graphics.clipX1=c->clipXMax;
    u->graphics.clipY0=c->clipYMin;u->graphics.clipY1=c->clipYMax;
    return &u->graphics;
}
static void Fill(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t color)
{GraphicsFillRect(Target(p),x,y,w,h,color);}
static void Mask(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t color)
{GraphicsAndRect(Target(p),x,y,w,h,(uint16_t)color);}
/* 0x004DDDC0 as the sidebar/dialog background sees it. The renderer's context
   belongs to the mission runtime, so the call is forwarded to whatever the
   runtime bound for this mission; outside a mission there is nothing to repaint. */
static void SidebarCityRender(void *p)
{
    struct WindowsCityUi *const u=p;
    if(u==NULL||u->cityRender==NULL) return;
    u->cityRender(u->cityRenderUser);
}
static void line(void *p,int32_t x,int32_t y,int32_t x1,int32_t y1,int32_t color)
{GraphicsDrawLine(Target(p),x,y,x1,y1,color);}
static void ViewRect(void *p,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t color)
{GraphicsDrawRect(Target(p),x,y,w,h,(int32_t)color);}
static void ImageButtons(void *p,int32_t x,int32_t y,ImageButtonRecord *b,int32_t n)
{struct WindowsCityUi *u=p;ImageButtonsDraw(x,y,b,n,&u->buttonDraw);}
/* 0x00425730 over the editor sidebar's fifteen tool buttons 0x005C7760. */
static void SidebarEditorButtons(void *p,int32_t x,int32_t y,int32_t n)
{struct WindowsCityUi *u=p;ImageButtons(p,x,y,u->inputProgram.editorFull,n);}
static void WindowText(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t id,uint16_t color,int32_t ox,int32_t oy);
static void WindowNumber(void *p,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t id,uint16_t color,int32_t ox,int32_t oy);
static void StatusFill(void *p,int32_t x,int32_t y,int32_t w,int32_t h,uint16_t color)
{Fill(p,x,y,w,h,color);}
/* 0x0044BD00 on the scenario event object 0x00785D70. */
static int32_t StatusEarthquakes(void *p)
{
    struct WindowsCityUi *const u=p;
    const ScenarioEventObject *const events=u->scene!=NULL?
        MissionSceneStorage(u->scene)->destinations[ChunkEvents]:NULL;
    if(events==NULL||events->table.count<0) return 0;
    return ScenarioCountEarthquakeEvents(events->table.events,
        (size_t)events->table.count);
}
static void StatusNoop(void *p) {(void)p;ActorWalkingNoOperation();}
/* 0x004D62F0 for the editor sidebar's caption row. */
static void SidebarLanguage(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t Font,int32_t color,int32_t ox,int32_t oy)
{WindowText(p,group,entry,x,y,Font,(uint16_t)color,ox,oy);}
/* 0x00533E70, the editor sidebar's tool, brush, climate and map point lines. */
static void SidebarEditorStatus(void *p)
{
    struct WindowsCityUi *const u=p;
    WindowsStartupHost *const h=u->host;
    const SavedSceneStorage *const saved=u->scene!=NULL?MissionSceneStorage(u->scene):NULL;
    const ScenarioMetadata *const m=saved!=NULL?
        saved->view.metadata:NULL;
    const WindowsEditorCellsContext *const e=WindowsEditorCells();
    if(m==NULL) return;
    const EditorStatusDrawContext c={.panelX=u->content.sidebarX,
        .tool=&e->tool,.brush=&e->brushSize,
        .font=(const int32_t *)(const void *)&h->spriteTags[634].imageIndex, /* F56F84 */
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,
        .scenarioMode=(const uint16_t *)(const void *)&m->predatorVariant,
        .scenarioKind=&m->difficultyLevel,.eventPoints=&m->earthquakeX,
        .herdX=(const int16_t *)(const void *)m->invasionPointX,
        .herdY=(const int16_t *)(const void *)m->invasionPointY,
        .entryExitPoints=&m->riverEntryX,.textWidth=h->textInput.drawing.cursorX,
        .suffix="",.userData=u,.fill=StatusFill,.language=WindowText,
        .number=WindowNumber,.earthquakeCount=StatusEarthquakes,.noop=StatusNoop};
    UiEditorStatusDrawLive(&c);
}
static void Centered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,int32_t color,int32_t ox,int32_t oy)
{
    struct WindowsCityUi *u=p;
    UiTextDrawCenteredLanguage(&u->text,Font(u,id),group,entry,x,y,width,id,
        (uint16_t)color,ox,oy);
}
static void NumberCentered(void *p,int32_t value,int32_t prefix,int32_t x,
    int32_t y,int32_t width,int32_t id,int32_t color)
{
    struct WindowsCityUi *u=p;
    const BitmapTextCenteredNativeContext c={Font(u,id),u->text.drawing,
        u->text.glyphMap,u->text.centerOffset};
    BitmapTextDrawNumberCenteredNative(&c,u->text.numberText,value,
        (char)prefix," ",x,y,width,id,(uint16_t)color);
}

static uint32_t InfoClock(void *data)
{(void)data;return WindowsTimeMs();}
/* Byte window actually indexed at5C9268+repeat8..47, not a guessed DWORD
 * global type. Leading8 bytes are retained from pinned Ghidra, not used. */
static const uint8_t infoRepeatSchedule[48]={144,145,92,0,6,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,1,0,0,1,0,0,1,0,1,0,1,0,0,1,1,1,1,1,1,1,1,0};

static void InfoLayoutPanel(void *data,int32_t x,int32_t y,int32_t width,int32_t height)
{
    struct WindowsCityUi *const u=data;
    PanelFrameDrawNative(&u->infoOuter,x,y,width,height);
}
static void InfoLayoutBorder(void *data,int32_t style,int32_t x,int32_t y,
    int32_t width,int32_t height,uint32_t color)
{
    struct WindowsCityUi *const u=data;
    ButtonBorderDraw(&u->highlightDrawing.border,style,x,y,width,height,color);
}

/* Genuine shared layout/text/image owners for4F8E60/4F94A0 children.
 * Program callbacks and full window dispatch are installed separately only
 * after every reached provider has its real world/platform context. */
/* Walker information. 0x006012EC: portrait codes by walker type (the last
   entry is the first word of the following table, as the native reads it). */
static const int32_t infoPortraitCodes[111]={
    -1, 202, 203, 204, 222, 213, -1, 245, 243, 222, 242, -1, -1, -1, -1, 226,
    227, 228, 229, 225, 224, 225, -1, 205, 248, 211, 220, -3, -1, 235, 236, 238,
    239, 241, 240, 212, -1, -1, 222, 219, 207, -1, 252, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, 221, -1, -1, -1, -1, -1, -1, -2, -1, 214, -1, 250, 249, 216,
    217, 218, -1, -1, -1, 212, -1, 237, 244, 246, 215, -4, -1, -1, -1, -1,
    212, -1, 206, -1, -1, -1, -1, -1, -1, 309, -1, -1, 247, -1, 0};
/* 0x005E4C20..0x005E4DCF: the nine 48-byte herd rows the portrait code
   indexes by the low byte of 0x00784CB0. */
static const uint32_t infoPortraitScripts[108]={
    68, 262144, 7, 0, 4, 8, 5, 0, 0, 0, 0, 9,
    70, 0, 7, 0, 4, 8, 10, 0, 0, 0, 0, 9,
    69, 0, 7, 0, 4, 8, 8, 0, 0, 0, 0, 9,
    84, 262148, 3, 0, 16, 0, 0, 1, 90, 4, 10, 9,
    102, 0, 6, 0, 16, 30, 2, 0, 30, 6, 0, 9,
    82, 262148, 1, 0, 32, 0, 0, 1, 50, 2, 0, 9,
    103, 0, 4, 1, 12, 18, 10, 0, 18, 14, 0, 9,
    83, 33554432, 7, 1, 8, 16, 10, 0, 16, 10, 0, 9,
    104, 0, 2, 0, 20, 20, 7, 0, 20, 6, 0, 9};
_Static_assert(sizeof(ClimatePreyRecord)==48,"native 48-byte herd rows");
/* 0x005F76E8: byte offsets of the seven captured walker pictures. */
static const uint32_t infoPictureOffsets[7]={0,5000,10000,15000,20000,25000,30000};

static void BindInfoDrawing(struct WindowsCityUi *u,
    const WindowsCityUiScene *scene,const int32_t *groups)
{
    WindowsStartupHost *const h=u->host;
    ImageDrawContext *const im=u->images;
    BuildingInfoLiveContext *const info=&u->info;
    info->displayMode=&h->settings.displayMode;
    info->textWidth=h->textInput.drawing.cursorX;
    info->buttonParameter=&h->buttonParameter;
    info->focusPrimary=&u->infoFocusPrimary;
    info->focusSecondary=&u->infoFocusSecondary;
    info->focusBuilding=&u->infoFocusBuilding;
    WindowsNativeCellRegister(0x007056B8u,&u->infoFocusBuilding,4,"info.focusBuilding");
    WindowsNativeCellRegister(0x00E38DC9u,&u->uiRedraw,1,"sidebar.uiRedraw");
    WindowsNativeCellRegister(0x00F53DB0u,&u->previousCaption,4,"sidebar.previousCaption");
    WindowsNativeCellRegister(0x00F53F78u,&u->collapsed,4,"sidebar.collapsed");
    /* Native tag baseF55BB4,stride8. These are loaded SG3 values. */
    info->resourceImages=&groups[ImageGroupResources];info->panelButtonImages=&groups[ImageGroupPanelButton];
    info->fontBlack=&groups[ImageGroupFontBlack];info->fontGreen=&groups[ImageGroupFontGreen];
    info->fontWhite=&groups[ImageGroupFontWhite];info->fontRed=&groups[ImageGroupFontRed];info->fontTitle=&groups[ImageGroupFontTitle];
    if(h->gameInput!=NULL) {
        info->rightReleased=&h->gameInput->mouse.rightButtonReleased;
        if(h->gameInput->filesInitialized)
            info->soundChannels=(const int32_t *)(const void *)&h->gameInput->buildingSounds[0].roam;
    }
    info->soundEnabled=&h->settings.soundEffectsEnabled;
    info->soundVolume=&h->settings.soundEffectsVolume;
    u->infoInner=(PanelFrameNativeContext){im,&groups[ImageGroupInnerPanel],&h->bitmapCurrentGlyph,&im->clip->drawX,&im->clip->drawY};
    u->infoOuter=(PanelFrameNativeContext){im,&groups[ImageGroupOuterPanel],&h->bitmapCurrentGlyph,&im->clip->drawX,&im->clip->drawY};
    u->infoLayout=(InfoLayoutDrawContext){&u->layoutContext,u->text.windowId,
        &u->windowSevenKey,&u->highlight,&u->highlightDrawing.border,&u->infoInner,&u->infoOuter};
    /* These are actual SG3 globals, also required when a diagnostic or a
     * previous zero-line briefing did not invoke rich-text drawing. */
    u->textMetrics=scene->textMetrics;
    scene->textMetrics->images=h->spriteImages;
    scene->textMetrics->imageCount=h->loadedLibraries->nextImage;
    scene->textMetrics->largeFont=(uint32_t)groups[ImageGroupFontSmall]; /* nativeF56F84 */
    scene->textMetrics->borrowedLineBuffer=(uint8_t *)(void *)(h->bitmapTextBuffers+356);
    u->infoWrapped=(BitmapWrappedNativeContext){&u->fonts[1],&h->textInput.drawing,
        scene->textMetrics,(uint8_t *)(void *)(h->bitmapTextBuffers+356),
        &scene->textMetrics->maximumLineWidth};
    u->infoCatalog=(BitmapTextCatalogWrappedNativeContext){&h->textSelection,
        &u->infoWrapped,&h->textSelection.current};
    const CityRecord *const player=
        &scene->saved->view.players[*scene->saved->view.currentPlayer];
    u->infoDrawing=(StorageInfoDrawContext){.ui=info,.layout=&u->infoLayout,
        .text=&u->text,.wrapped=&u->infoCatalog,.fontBlack=&u->fonts[1],
        .fontGreen=&u->fonts[2],.fontWhite=&u->fonts[3],.fontRed=&u->fonts[4],.fontTitle=&u->fonts[6],
        .models=u->infoInitialize.models,.labor=player->laborCategories,
        .cityPopulation=&player->population,
        .kingdomSuppliesGrain=u->infoInitialize.editorActive,.contextIcons=&groups[ImageGroupContextIcons],
        .numberSuffix="",.employeeSuffix=" "}; /* pinned7027D4/57C048 */
    u->infoPreviews.ui=info;
    u->infoContent=(InfoContentDrawContext){&u->infoDrawing,
        MissionSceneOccupancy(scene->scene),&u->infoPreviews};
    {
        MissionScene *const s=scene->scene;
        MapSurfaceContext *const surface=MissionSceneSurface(s);
        u->infoPreviews.view=(CityViewContext *)(uintptr_t)MissionSceneView(s);
        u->infoPreviews.gridOrigin=(const int32_t *)(const void *)&surface->map->origin; /* 0x00BCA2D8 */
        u->infoPreviews.panelPositionMode=&u->collapsed;
        u->infoPreviews.projectedX=&u->infoProjectedX;u->infoPreviews.projectedY=&u->infoProjectedY;
        u->infoPreviews.images=h->spriteImages;
        u->infoPreviews.imageCount=(const int32_t *)(const void *)&h->loadedLibraries->nextImage;
        u->infoPreviews.menuBarImages=&groups[ImageGroupSidebar]; /* 0x00F567E4 */
        u->infoPreviews.captureX=scene->selectedWalkerX;u->infoPreviews.captureY=scene->selectedWalkerY;
        u->infoPreviews.drawX=&u->infoPictureX;u->infoPreviews.drawY=&u->infoPictureY;
        u->infoPreviews.drawWidth=&u->infoPictureWidth;u->infoPreviews.drawHeight=&u->infoPictureHeight;
        u->infoPreviews.surfacePixels=im->surfacePixels;u->infoPreviews.surfacePitch=&im->pitchBytes;
        u->infoPreviews.previewBase=u->infoPictures;u->infoPreviews.previewOffsets=infoPictureOffsets;
        u->infoPortraitCodes=(InfoWalkerPortraitCodeContext){.walkers=info->walkers,
            .buildings=info->buildings,.portraitCodes=infoPortraitCodes,
            .scripts=(const InfoPortraitScript *)(const void *)infoPortraitScripts,
            .selectedScenario=(const uint32_t *)&scene->saved->view.metadata->savedDifficulty}; /* 0x00784CB0 */
        /* 0x00F55C7C/84/8C and 0x00F571EC. */
        u->infoPortraitImages=(WalkerPortraitImages){groups[ImageGroupWalkerPortraits],groups[ImageGroupWalkerPortraitsSecond],groups[ImageGroupWalkerPortraitsThird],groups[ImageGroupWalkerPortraitsFourth]};
        u->infoWalkers=(InfoWalkerContentContext){.content=&u->infoContent,
            .portraitCodes=&u->infoPortraitCodes,
            .portraitScripts=(const ClimatePreyRecord *)(const void *)infoPortraitScripts,
            .portraitImages=&u->infoPortraitImages,.fontName=&u->fonts[7],
            .fontNameId=&groups[ImageGroupFontHeading], /* 0x00F56FBC */
            .supply=MissionSceneResourceAvailability(s)->supply,
            .traders=(const TraderRecord *)scene->saved->destinations[ChunkTradeBoats],
            .classicalNames=&h->settings.classicalNames, /* 0x00E39088 */
            .imageButtons=&u->buttonDraw};
        /* 0x0053D0B0: the selected walker's sound and speech. */
        u->infoVoiceStream=(InfoVoiceStreamContext){.enabled=&h->sound.ready, /* 0x00F55B88 */
            .volume=&h->settings.soundSpeechVolume, /* 0x00E38ECC */
            .voiceEnabled=&h->settings.soundSpeechEnabled, /* 0x00E38E65 */
            .prefix=walkerVoicePrefix,.filenameScratch=u->infoVoiceFilename,
            .device=&h->sound.state,.operations=&h->sound.streamOperations};
        u->infoVoice=(InfoWalkerVoiceContext){&u->infoVoiceStream,
            walkerVoiceNames,walkerSpecialVoiceNames};
        u->infoSelectionVoice=(InfoWalkerSelectionVoiceContext){info,
            &u->infoPortraitCodes,u->infoWalkerSound,&u->infoVoice};
    }
    u->infoTerrain=(InfoTerrainContentContext){&u->infoWalkers,
        u->infoWalkerSound!=NULL?&u->infoSelectionVoice:NULL};
    u->industry.content=&u->infoContent;u->industry.percentSuffix="%";
    u->infoSquareDrawing=(InfoSquareDrawContext){im,&h->bitmapCurrentGlyph,
        &im->clip->drawX,&im->clip->drawY,&u->uiRedraw};
    u->services=(InfoServicesLiveContext){.drawing=&u->infoDrawing,
        .players=scene->saved->view.players,
        .currentPlayer=(const uint32_t *)(const void *)scene->saved->view.currentPlayer,
        .month=scene->saved->destinations[ChunkMonth],
        .religionImages=&groups[ImageGroupFestivalGraph],.squareButtons=&u->infoSquareDrawing,
        .taxArrows=u->infoTaxArrows,.spaceSuffix=" ",.percentSuffix="%"};
    u->infoButtonLayout.actualEntriesByKey=u->layout.entries;
    u->infoButtonLayout.windowKey=*info->currentWindow;
    u->infoButtonLayout.windowSevenLayoutBase=u->windowSevenKey;
    u->infoButtonLayout.highlightMode=u->highlight.editMode;
    u->infoButtonLayoutOperations=(ButtonLayoutOperations){u,InfoLayoutPanel,InfoLayoutBorder};
    u->infoBorrowed=(InfoProgramBorrowed){.displayMode=info->displayMode,
        .focusPrimary=info->focusPrimary,.focusSecondary=info->focusSecondary,.focusBuilding=info->focusBuilding,
        .buttonParameter=info->buttonParameter,.buttonSecondaryParameter=&h->buttonSecondaryParameter,
        .textWidth=info->textWidth,.resourceImages=info->resourceImages,.panelButtonImages=info->panelButtonImages,
        .fontBlack=info->fontBlack,.fontGreen=info->fontGreen,.fontWhite=info->fontWhite,
        .fontRed=info->fontRed,.fontTitle=info->fontTitle,.tutorialFlags=info->tutorialFlags,
        .phraseCounts=info->phraseCounts,.soundChannels=info->soundChannels,
        .soundVolume=info->soundVolume,.soundEnabled=info->soundEnabled,.squareInput=&u->infoSquareInput,
        .imageInput=&u->infoImageInput,.imageFocus=&u->infoImageFocus,.genericInput=&u->infoGenericInput,
        .genericFocus=&u->infoGenericFocus,.buttonLayout=&u->infoButtonLayout,
        .buttonLayoutOperations=&u->infoButtonLayoutOperations};
}

/* The sidebar build button 0x00403D70 reads the houses-frozen cell
   0x00978D70, not the custom-scenario flag 0x00E38EBC. */
static const int32_t *HousesFrozenCell(void)
{
    static const int32_t thawed = 0;
    return &thawed;
}

/* The original raises the IDIV fault of 0x004CDE60 here. */
static _Noreturn void InfoDivideFault(void *data,uint32_t entry,
    enum BuildingInfoInitDivideFault kind)
{
    volatile int32_t zero=0,one=1;
    (void)data;(void)entry;(void)kind;
    one=one/zero;
    abort();
}

/* The legion 0x005101B0, transport 0x0050F320 and warship 0x0050FCA0 panels. */
static void BindInfoUnitPanel(struct WindowsCityUi *u,
    const WindowsCityUiScene *scene)
{
    const BuildingInfoLiveContext *const i=&u->info;
    const SpriteTagRecord *const tags=u->host->spriteTags;
    const StorageInfoDrawContext *const d=&u->infoDrawing;
#define IMAGE_BASE(group) (const int32_t *)(const void *)&tags[group].imageIndex
    u->infoPixelFormat=u->host->graphics.surfaceContext.pixelFormat==1?0x565u:0x555u;
    u->infoUnitPanel=(UnitPanelLiveContext){.window=i->window,.buildings=i->buildings,
        .walkers=i->walkers,.formations=i->formations,.layout=&u->infoLayout,.text=&u->text,
        .wrapped=&u->infoCatalog,.images=u->images,.pixels=Target(u),
        .pixelFormat=&u->infoPixelFormat,.pixelReadScratch=&u->pixelReadScratch,
        .textWidth=i->textWidth,.focusPrimary=i->focusPrimary,
        .focusSecondary=i->focusSecondary,
        .transportButtonBase=IMAGE_BASE(38),.warshipButtonBase=IMAGE_BASE(37),
        .experienceIconBase=IMAGE_BASE(271),
        .normal={d->fontBlack,i->fontBlack},.title={d->fontTitle,i->fontTitle},
        .heading={d->fontWhite,i->fontWhite},.description={d->fontGreen,i->fontGreen},
        .legionBadgeBase=IMAGE_BASE(396),.legionTypeBase=IMAGE_BASE(395),
        .legionMoraleBase=IMAGE_BASE(323),.legionExperienceBase=IMAGE_BASE(493),
        .charioteerButtonBase=IMAGE_BASE(36),.archerButtonBase=IMAGE_BASE(35),
        .infantryButtonBase=IMAGE_BASE(34),
        .mapOrientation=(const int32_t *)(const void *)scene->saved->view.cityOrientation,
        .activeRecruiterCount=(const int32_t *)(const void *)
            &MissionSceneCounts(scene->scene)->active[Recruiter]};
#undef IMAGE_BASE
}

static int32_t BindInfoInputs(struct WindowsCityUi *u,const WindowsCityUiScene *scene)
{
    BuildingInfoLiveContext *const i=&u->info;
    WindowsStartupHost *const h=u->host;
    if(h->gameInput==NULL)return 0;
    if(u->infoSquareInput.clock==NULL)u->infoSquareInput.clock=InfoClock;
    u->infoSquareInput.repeatSchedule=infoRepeatSchedule;
    BindInfoUnitPanel(u,scene);
    (void)WindowsCityKeysUnitCommands(h,&u->infoOrders,&u->infoShore,&u->infoUnits);
    u->infoOrders.redrawUnits=i->currentWindow;u->infoOrders.redrawCity=i->redrawRequested;
    u->infoUnits.orders=&u->infoOrders;u->infoUnits.ordersOpen=(uint32_t *)(void *)&i->window->ordersShown;
    u->infoUnits.panelMode=(const uint32_t *)(const void *)&i->window->mode;
    u->infoActionWorld=(BuildingInfoActionsLiveContext){.window=i->window,.walkers=i->walkers,
        .players=scene->saved->view.players,
        .currentPlayer=(const uint32_t *)(const void *)scene->saved->view.currentPlayer,
        .buttonParameter=(const uint32_t *)(const void *)i->buttonParameter,
        .currentWindow=i->currentWindow,.redraw=i->redrawRequested,
        .selectionVoice=u->infoWalkerSound!=NULL?&u->infoSelectionVoice:NULL, /* 0x00406700 */
        .popup=u->infoPopup,
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY, /* E38DA8/E38DA4 */
        .uiOriginX=(const uint32_t *)(const void *)&h->graphics.uiOriginX,
        .uiOriginY=(const uint32_t *)(const void *)&h->graphics.uiOriginY,
        .panelX=(uint32_t *)(void *)u->infoPanelX,
        .panelY=(uint32_t *)(void *)u->infoPanelY,
        .inputTransient=&u->infoInputTransient,
        .dialogClose=u->infoDialogClose,.messages=u->infoMessages,
        .phraseBank=MissionSceneInfoPhraseBank(scene->scene)};
    const BuildingInfoActionProviders p={.ui=i,.live=&u->infoBorrowed,
        .actions=&u->infoActionWorld,.units=&u->infoUnits,
        .currentPlayer=u->infoActionWorld.currentPlayer,
        .players=scene->saved->view.players,.divideFault=InfoDivideFault};
    if(BuildingInfoActionBindingsBind(&u->infoActions,&p).support!=InfoActionReady)return 0;
    if(u->infoProgram.initialized==0&&BuildingInfoProgramDataInitializeOnce(&u->infoProgram,
        BuildingInfoActionBindingsResolveCompiled,NULL).support!=InfoProgramReady)return 0;
    return BuildingInfoProgramDataBind(&u->infoProgram,i,&u->infoBorrowed).support==InfoProgramReady;
}

static void PrimitivePixel(void *data,int32_t x,int32_t y,int32_t color)
{GraphicsSetPixelRaw(data,x,y,(uint16_t)color);}

/* The overlay heights of the minimap 0x00439980: the service modes read the
   active-building counters 0x0070573C of their building kinds. */
static const int32_t minimapListedTypes[] = {FortCharioteers,FortArchers,FortInfantry,FortGround,PoliceStation,TriumphalArch,Fort,MudGatehouse,MudTower,BrickTower,Tower,BrickWall,Wall,
    BrickGatehouse,Gatehouse,MudGatehouseUp,BrickGatehouseUp,GatehouseUp,MilitaryAcademy,MilitaryAcademy2,MilitaryAcademy3,Recruiter,TransportWharf,WarshipWharf,BuildingNone}; /* 0x005D2540 */

static void BindMinimapMetrics(struct WindowsCityUi *u,WindowsStartupHost *h,
    const WindowsCityUiScene *scene)
{
    static const struct { uint8_t mode; uint8_t kinds[3]; } serviceKinds[] = {
        {12,{31,36,0}},{13,{30,34,36}},{14,{33,34,35}},{15,{32,37,0}},{16,{32,37,0}},
        {17,{51,53,0}},{18,{51,0,0}},{19,{53,0,0}},{21,{49,0,0}},{22,{206,0,0}},
        {23,{46,0,0}},{24,{47,0,0}},{45,{180,0,0}},{50,{184,0,0}}};
    const SavedSceneStorage *const saved=scene->saved;
    const CityBuildingCounts *const counts=MissionSceneCounts(scene->scene);
    const int32_t *active;
    if(counts==NULL) return;
    active=(const int32_t *)(const void *)counts->active;
    u->minimapNative=(MinimapNativeMetrics){.buildings=saved->view.buildings,
        .walkers=saved->view.walkers,.mapEdge=saved->view.edges,
        .mapImage=(const int32_t *)(const void *)saved->view.images,
        .activeSpriteImage=(int32_t *)(void *)&h->bitmapCurrentGlyph,
        .currentMapCell=(const int32_t *)(const void *)&u->minimap.tile,
        .viewOrientation=saved->view.cityOrientation,
        .activeTaxBuildingCounts=&active[187],   /* 0x00705A28 */
        .activeUpgradedTaxBuildingCounts=&active[86]};  /* 0x00705894 */
    u->minimapTiles=(OverlayMetricContext){.soilFertility=saved->view.fertility,
        .desirability=(const int8_t *)saved->destinations[ChunkDesirability],
        .terrain=saved->view.terrain,.terrainBuildingFlag=8u,.oracleTotal=0,
        .activeBuildingCounts=active};
    memset(&u->minimapMetrics,0,sizeof u->minimapMetrics);
    u->minimapMetrics.native=&u->minimapNative;
    u->minimapMetrics.tileMetrics=&u->minimapTiles;
    u->minimapMetrics.damageTerrain=(const int16_t *)(const void *)saved->view.heatGrid;
    u->minimapMetrics.houseModels=h->houseModels;
    u->minimapMetrics.foodSupplyAvailable=&active[70]; /* 0x00705854 */
    u->minimapMetrics.activeCounts=counts->active;
    u->minimapMetrics.overlayTypeList=minimapListedTypes;
    for(uint32_t i=0;i<sizeof serviceKinds/sizeof serviceKinds[0];++i)
        for(uint32_t k=0;k<3;++k)
            u->minimapMetrics.serviceEnabled[serviceKinds[i].mode][k]=
                serviceKinds[i].kinds[k]!=0?&active[serviceKinds[i].kinds[k]]:NULL;
    MinimapBindNativeMetrics(&u->minimapBuildings,&u->minimapMetrics);
}

int32_t WindowsCityUiBeginFrame(WindowsStartupHost *h,
    ImageDrawContext *images,const WindowsCityUiScene *scene,
    uint8_t *window,const int32_t *groups)
{
    struct WindowsCityUi *const u=BindFrame(h,images,scene,window,groups);
    if(u!=NULL)u->view=scene->view;
    if(u==NULL) return 0;
    const SavedSceneStorage *const saved=scene->saved;
    const int32_t *const editor=scene->view->event54SuppressFlood;
    u->editorFlag=editor;
    /* 0x004023A0 reads the editor flag 0x00605A3C and clears 0x00BC9694. */
    u->menuState.restartCells.editorMode=editor;
    u->menuState.restartCells.buildingToolPending=
        scene->undoAvailable!=NULL?scene->undoAvailable:&u->commandB;
    u->options=(OptionsWindowState){
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,
        .focus=&u->optionsFocus,
        /* 0x00F56FB4, 0x00F56F8C and 0x00F56FA4. */
        .fontTitle=(const int32_t *)(const void *)&h->spriteTags[640].imageIndex,
        .fontNormal=(const int32_t *)(const void *)&h->spriteTags[635].imageIndex,
        .fontHighlight=(const int32_t *)(const void *)&h->spriteTags[638].imageIndex,
        .fullscreen=&h->settings.fullscreen,
        .gameOptionFlags=&u->menuState.settings.optionFlags,
        .gameSpeed=&h->settings.gameSpeed,.scrollSpeed=&h->settings.scrollSpeed,
        .musicOn=&h->settings.soundMusicEnabled,.speechOn=&h->settings.soundSpeechEnabled,
        .effectsOn=&h->settings.soundEffectsEnabled,.citySoundsOn=&h->settings.soundCityEnabled,
        .musicVolume=&h->settings.soundMusicVolume,.speechVolume=&h->settings.soundSpeechVolume,
        .effectsVolume=&h->settings.soundEffectsVolume,.cityVolume=&h->settings.soundCityVolume,
        .difficulty=&h->settings.difficulty,.percentSuffix="%", /* 0x005E03FC */
        .difficultyArrows=u->optionsDifficultyArrows,
        .displayRedraw=&u->labelAnimations[2],
        .gameRedraw=&u->labelAnimations[15],
        .speedRedraw=&u->labelAnimations[4],
        .soundRedraw=&u->labelAnimations[3]};
    u->menuState.labelAnimations=u->labelAnimations;
    u->info.window=&u->infoState;
    MissionSceneBindBuildingInfoWorld(scene->scene,&u->info,&u->infoInitialize);
    MissionSceneBindInfoIndustryWorld(scene->scene,&u->industry,&u->infoFood,&u->infoWater);
    BindInfoDrawing(u,scene,groups);
    SidebarInitPositions((uint32_t)h->graphics.renderWidth,&u->sidebarPositions);
    /* Build-menu views start at enabled(+18h), not at the image record.
       Read each live value; retain the renderer's own other mutable fields.
       Their byte +3 is the image record's animation byte +1Bh: 0x00417AA0
       sets it when a tutorial unlock adds items, the image-button draw
       then flashes the button and a click clears it. The renderer owns the
       byte, so a set flag moves into it once. */
    for(int32_t i=0;i<12;++i) {
        SidebarBuildButton *const expanded=&scene->buildMenu->sidebarButtons[0][i];
        SidebarBuildButton *const collapsed=&scene->buildMenu->sidebarButtons[1][i];
        u->inputProgram.expandedBuild[i].enabled=expanded->enabled;
        u->inputProgram.collapsedBuild[i].enabled=collapsed->enabled;
        if(expanded->itemsAdded!=0) {
            u->inputProgram.expandedBuild[i].animation=expanded->itemsAdded;
            expanded->itemsAdded=0;
        }
        if(collapsed->itemsAdded!=0) {
            u->inputProgram.collapsedBuild[i].animation=collapsed->itemsAdded;
            collapsed->itemsAdded=0;
        }
    }
    u->graphics=(GraphicsPrimitives){.displayWidth=h->graphics.renderWidth,
        .screenHeight=h->graphics.renderHeight,.clipScreenWidth=h->graphics.renderWidth,
        .clipScreenHeight=h->graphics.renderHeight,.rgb565Pixels=(uint16_t *)(void *)images->surfacePixels,
        .rgb565PitchBytes=images->pitchBytes,.writePixel=PrimitivePixel,.userData=&u->graphics};
    _Static_assert(sizeof(SpriteTagRecord)==8,"native tag stride");
    u->buttonDraw=(ImageButtonDrawState){
        .spriteGroupBases=(const int32_t *)(const void *)&h->spriteTags[0].imageIndex,
        .drawX=&images->clip->drawX,.drawY=&images->clip->drawY,
        .activeSpriteImage=(int32_t *)(void *)&h->bitmapCurrentGlyph,
        .uiRedraw=&u->uiRedraw,.windowRedrawRequested=&h->graphics.redrawRequested,
        .forceRefresh=h->nativeForceRefresh,.drawSprite=Sprite,.userData=u};
    if(!BindInfoInputs(u,scene))return 0;
    u->content=(SidebarContent){
        .collapsed=&u->collapsed,.sidebarX=(const int32_t *)(const void *)&u->sidebarPositions.selectorOtherRightEdge,
        .collapsedX=(const int32_t *)(const void *)&u->sidebarPositions.selectorOneRightEdge,
        .category=scene->buildMenu->selectedCategory,.categoryImageBase=&groups[ImageGroupBuildMenuCategories],
        /* 0x0051ED30 captions the current overlay E94E0C (0 is "Overlays"). */
        .caption=scene->overlay,.bodyFont=u->topbar.bodyFont,.originX=u->topbar.originX,.originY=u->topbar.originY,
        .previousCaption=&u->previousCaption,.uiRedraw=&u->uiRedraw,
        .commandA=scene->undoReady!=NULL?scene->undoReady:&u->commandA,
        .commandB=scene->undoAvailable!=NULL?scene->undoAvailable:&u->commandB,.commandButton=&u->inputProgram.expandedBuild[12],
        .expandedControls=u->inputProgram.expandedExtra,.expandedBuildings=u->inputProgram.expandedBuild,
        .expandedExtra=u->inputProgram.expandedTop,.collapsedControl=u->inputProgram.collapsedExpand,
        .collapsedBuildings=u->inputProgram.collapsedBuild,
        .editorActive=editor,.editorDirty=&u->editorDirty,.mapDirty=&h->cityScrollRequested,
        /* F53FD0 is the cell simulation ticks 3 and 30 set (0x00451C50). */
        .minimapDirty=scene->minimapDirty!=NULL?scene->minimapDirty:&u->minimapDirty,.userData=u,.drawButtons=ImageButtons,.drawSprite=Sprite,
        .drawCenteredLanguage=Centered,.drawLine=line,.windowId=window,.messageCount=scene->messageCount,
        .problemCount=scene->problemCount,.scenarioMode=&scene->buildMenu->settings->isCustomScenario,
        .smallFont=(const int32_t *)(const void *)&h->spriteTags[634].imageIndex,
        .previousMessageCount=&u->previousMessageCount,.messageButton=&u->inputProgram.expandedBuild[13],
        .problemButton=&u->inputProgram.expandedBuild[14],.scenarioButton=&u->inputProgram.expandedBuild[15],
        .drawNumberCentered=NumberCentered};
    const Minimap previousMinimap=u->minimap;
    u->minimap=(Minimap){.view=scene->view->state,.projection=scene->view->projection,.clip=images->clip,
        .terrain=saved->view.terrain,.buildings=saved->view.buildingIds,.walkers=saved->view.walkerIds,
        .edges=saved->view.edges,.random=saved->view.random,.extra=saved->destinations[ChunkBuildingDamage],
        .pixelMode=images->pixelMode,.overlay=scene->overlay,.editorActive=editor,
        .editorView=MissionSceneExtraCameraBounds(scene->scene), /* 6FDC50 */
        .colorVariant=&saved->view.metadata->difficultyLevel,.showAll=&u->showAll,
        .screenWidth=images->screenWidth,.screenHeight=images->screenHeight,
        .land=&groups[ImageGroupMinimapLand],.rock=&groups[ImageGroupMinimapRock],.trees=&groups[ImageGroupMinimapTrees],.water=&groups[ImageGroupMinimapWater],.road=&groups[ImageGroupMinimapRoad],
        .building=&groups[ImageGroupMinimapBuilding],.overlayImage=&groups[ImageGroupMinimapOverlay],.garden=&groups[ImageGroupMinimapGarden],.black=&groups[ImageGroupMinimapBlack],
        .special=&groups[ImageGroupMinimapSpecial],.duneImage=&groups[ImageGroupMinimapDune],.userData=u,.drawViewRect=ViewRect};
    /* 43EF10 and406190 borrow the persistent draw scratch, just as native. */
    u->minimap.originX=previousMinimap.originX;u->minimap.originY=previousMinimap.originY;
    u->minimap.scanX=previousMinimap.scanX;u->minimap.scanY=previousMinimap.scanY;
    u->minimap.left=previousMinimap.left;u->minimap.right=previousMinimap.right;
    u->minimap.top=previousMinimap.top;u->minimap.bottom=previousMinimap.bottom;
    u->minimap.tile=previousMinimap.tile;u->minimap.pixelX=previousMinimap.pixelX;u->minimap.pixelY=previousMinimap.pixelY;
    u->minimapImages=(MinimapImage){images->imagePixels,images->imageCount,
        &images->state->source.pixels,&images->clip->drawX,&images->clip->drawY,&u->graphics};
    u->minimapBuildings=(MinimapBuilding){.buildings=saved->view.buildings,
        .footprints=saved->view.properties,.typeImageIds=nativeMinimapTypeImages,
        .houseImage=&groups[ImageGroupMinimapHouse],.overlayImage=&groups[ImageGroupMinimapOverlay],.gardenImage=&groups[ImageGroupMinimapGarden],
        .specialImage=&groups[ImageGroupMinimapSpecial],.buildingImage=&groups[ImageGroupMinimapBuilding],.tint=scene->tint,
        .userData=u,.drawSprite=Sprite};
    u->minimapWalkers=(MinimapWalkers){.walkers=saved->view.walkers,
        .formations=saved->destinations[ChunkFormations],
        .overlay=scene->overlay};
    u->walkerOverlay=(WalkerOverlayContext){scene->overlay,saved->view.currentPlayer,
        saved->view.walkers,saved->view.buildings,saved->view.players};
    MinimapBindWalkerOverlay(&u->minimapWalkers,&u->walkerOverlay);
    MinimapBindWalkers(&u->minimap,&u->minimapWalkers);
    MinimapBindImages(&u->minimap,&u->minimapImages);
    BindMinimapMetrics(u,h,scene);
    MinimapBindBuildings(&u->minimap,&u->minimapBuildings);
    MinimapBindPixelPair(&u->minimap,&u->graphics);
    SidebarBindMinimap(&u->content,&u->minimap);
    u->sidebar=(SidebarBackgroundState){.screenWidth=images->screenWidth,.screenHeight=images->screenHeight,
        .hitHeight=&h->graphics.hitHeight,.sidebarX=u->content.sidebarX,.collapsedX=u->content.collapsedX,
        .collapsed=&u->collapsed,.editorActive=editor,.gameImageBase=&groups[ImageGroupSidebar],.editorImageBase=&groups[ImageGroupEditorSidebar],
        .bodyFont=u->topbar.bodyFont,.originX=u->topbar.originX,.originY=u->topbar.originY,.uiRedraw=&u->uiRedraw};
    /* The editor arm draws 0x00533E70 and the editor tool buttons 0x005C7760. */
    u->sidebarOps=(SidebarBackgroundOperations){.userData=u,.drawSprite=Sprite,
        .fillBottom=Fill,.fillEditor=Mask,.drawCity=SidebarCityRender,
        .drawEditor=SidebarEditorStatus,.drawEditorButtons=SidebarEditorButtons,
        .drawLanguage=SidebarLanguage};
    SidebarBindContent(&u->sidebarOps,&u->content);
    SidebarBindTopbar(&u->sidebarOps,&u->topbar);
    WindowsGameInputBindSound(h->gameInput,h,&u->sidebarSound,
        &u->sidebarSoundDevice);
    u->sidebarAction=(CitySidebarActionContext){.currentWindow=window,
        .redraw=&h->graphics.redrawRequested,.slideStep=&u->sidebarSlideStep,
        .view=&u->sidebarView,.sound=&u->sidebarSound,
        .soundDevice=&u->sidebarSoundDevice,.popupCount=&u->buildPopupCount,
        .popupYOffset=&u->buildPopupYOffset,.popupWidth=&u->buildPopupWidth,
        .popupFocus=&u->overlayPopupFocus,.overlaySubmenuOpen=&u->overlaySubmenuOpen,
        .overlaySubmenuCount=&u->overlaySubmenuCount,.submenuFocus=&u->overlaySubmenuFocus,
        .overlaySubmenuIndex=&u->overlaySubmenuIndex,.submenuWidth=&u->overlaySubmenuWidth};
    {
        u->buildMenu=(BuildMenuContext *)(void *)scene->buildMenu;
        /* Tags 635/636 are the normal and focused popup fonts (fonts[1], fonts[2]). */
        const int32_t popupFonts=(int32_t)u->chrome.fontCount;
        u->buildMenuInput=(CityBuildMenuInputContext){.selection=&u->buildSelection,
            .expandedX=u->content.sidebarX,.collapsedX=u->content.collapsedX,
            .sidebarCollapsed=&u->collapsed,.labelWidth=&u->layout.labelWidth,
            .rectangles=buildPopupRects,.focus=&u->buildFocus,
            .focusedButton=&u->buildFocusedButton};
        u->labelAnimations[6]=100;
        u->buildLabels=(LabelRenderer){.openingFrames=labelOpeningFrames,
            .drawX=&u->buildLabelCells[0],.drawY=&u->buildLabelCells[1],
            .currentImage=&u->buildLabelCells[2],
            .panelButtonImages=h->loadedLibraries->nextTag>284?
                (int32_t)h->spriteTags[284].imageIndex:0,
            .animations=u->labelAnimations,.drawImage=Sprite,.userData=u};
        u->buildPopup=(CityBuildPopupDrawContext){
            .menu=u->buildMenu,.expandedX=u->content.sidebarX,
            .collapsedX=u->content.collapsedX,.collapsed=&u->collapsed,
            .count=&u->buildPopupCount,.yOffset=&u->buildPopupYOffset,
            .focusedButton=&u->buildFocusedButton,
            .normalFontId=popupFonts>1?(const int32_t *)(const void *)&u->chrome.fonts[1].firstImage:NULL,
            .focusedFontId=popupFonts>2?(const int32_t *)(const void *)&u->chrome.fonts[2].firstImage:NULL,
            .normalFont=popupFonts>1?&u->chrome.fonts[1]:NULL,
            .focusedFont=popupFonts>2?&u->chrome.fonts[2]:NULL,
            .text=&u->text,.originX=u->topbar.originX,.originY=u->topbar.originY,
            .windowId=window,.windowSevenLayoutBase=&u->windowSevenKey,
            .menuAnimation=&u->labelAnimations[8], /* F53F30 */
            /* Saved difficulty byte (784CB0, read as DWORD by native) and goal ids (784DE0). */
            .climate=(const int32_t *)&saved->view.metadata->savedDifficulty,
            .goalDefinitionIds=(const int16_t *)saved->view.metadata->goalDefinitionIds,
            .models=h->buildingModels,.labels=&u->buildLabels,
            .moneyPostfix=buildPopupMoneyPostfix,
            .skipReasons=&u->buildSkipReasons};
        {
            static int32_t popupReported=0;
            if(popupReported==0) {
                popupReported=1;
                WindowsDiagnosticLog(
                    "LostTomb: build popup draw skips unbound members: none (postfix, labels, models, fonts bound)\n");
            }
        }
        u->buildConstruction=(ConstructionInputContext){
            .currentWindow=window,.redraw=&h->graphics.redrawRequested};
        u->buildSelection=(CityBuildSelectionContext){.menu=u->buildMenu,
            .construction=&u->buildConstruction,
            .buttonParameter=(uint32_t *)(void *)&h->buttonParameter,
            .popupSizes=buildPopupSizes,.popupCount=&u->buildPopupCount,
            .popupYOffset=&u->buildPopupYOffset,.popupWidth=&u->buildPopupWidth,
            .housesFrozen=HousesFrozenCell()};
        const CityInputActionProviders providers={.sidebar=&u->sidebarAction,
            .build=&u->buildSelection,
            .buttonParameter=(uint32_t *)(void *)&h->buttonParameter,
            .buttonSecondaryParameter=(uint32_t *)(void *)&h->buttonSecondaryParameter,
            .imageInput=&u->cityImageInput,.genericInput=&u->cityGenericInput};
        if(CityInputActionBindingsBind(&u->inputActions,&providers)!=
            CityInputActionReady)return 0;
    }
    if(h->graphics.redrawRequested!=0) {
        /* 0x004D71C0 draws no sidebar for the keypad 0x0E and the select
           lists 0x0F/0x48 (the list draws itself), nor for the trade windows
           0x24/0x4E: they stay over the frozen frame of the window that
           opened them, such as the empire editor. */
        const uint8_t w=u->currentWindow!=NULL?*u->currentWindow:WindowCity;
        if(w!=WindowNumericInput&&w!=WindowSelectList&&w!=WindowSelectListAlt&&
           w!=WindowEditorTradeAmounts&&w!=WindowEditorTradePrices)
            SidebarDrawBackground(&u->sidebar,&u->sidebarOps);
        h->graphics.redrawRequested=0; /* native004D71C0 state1 */
    }
    return 1;
}

static void DrawOptionsWindow(struct WindowsCityUi *u);
static void EditorDialogFocus(struct WindowsCityUi *u,int32_t count);
static int32_t EditorDialogInput(struct WindowsCityUi *u,int32_t mouseX,int32_t mouseY);
static void DrawEditorDialog(struct WindowsCityUi *u);
static void DrawEditorSelectList(struct WindowsCityUi *u);
static void DrawEditorPanel(struct WindowsCityUi *u);
static int32_t EditorPanelFrameInput(struct WindowsCityUi *u);
static uint8_t EditorPanelBack(struct WindowsCityUi *u,uint8_t window);
static void DrawOverlayMenu(struct WindowsCityUi *u);

/* Diagnostic only: LOSTTOMB_DIAGNOSTIC_MENU_ROW="header,row[,frames]" runs
   that top-menu row once after the given number of input frames (30), as a
   click on it does (the dropdown input publishes the row's parameter in
   0x00D3B198 first), so the window it opens can be captured. */
static void DiagnosticMenuRow(uint32_t *buttonParameter)
{
    static int32_t loaded,header=-1,row=-1;
    static uint32_t wait=30;
    if(!loaded) {
        const char *const text=getenv("LOSTTOMB_DIAGNOSTIC_MENU_ROW");
        loaded=1;
        if(text!=NULL) {
            char *end=NULL;
            header=(int32_t)strtol(text,&end,0);
            if(end!=NULL&&*end==',') {
                row=(int32_t)strtol(end+1,&end,0);
                if(end!=NULL&&*end==',') wait=(uint32_t)strtoul(end+1,NULL,0);
            } else header=-1;
        }
    }
    if(header<0||header>3||row<0||row>=*gameHeaderData[header].count) return;
    if(wait>0) {--wait;return;}
    const MenuDropdownAction *const action=&gameHeaderData[header].actions[row];
    char line[96];
    (void)snprintf(line,sizeof(line),"LostTomb: diagnostic menu row %d,%d\n",
        (int)header,(int)row);
    WindowsDiagnosticLog(line);
    memcpy(buttonParameter,(*gameHeaderData[header].items)[row].parameter,
        sizeof(*buttonParameter));
    header=-1;
    if(action->invoke!=NULL) action->invoke(action->userData);
}

/* Native 0x0051F790 over the live mission: the time-left or survival line,
   the -debug lines and the centred pause panel (text group 13 entry 2). */
static void DrawMissionStatus(struct WindowsCityUi *u)
{
    WindowsStartupHost *const h=u->host;
    const SavedSceneStorage *const saved=u->scene!=NULL?
        MissionSceneStorage(u->scene):NULL;
    const ScenarioMetadata *const scenario=saved!=NULL?
        saved->view.metadata:NULL;
    const int32_t *const smallId=(const int32_t *)(const void *)&h->spriteTags[634].imageIndex; /* F56F84 */
    const int32_t *const normalId=(const int32_t *)(const void *)&h->spriteTags[635].imageIndex; /* F56F8C */
    const WindowsCheatDebugCells debug=WindowsCheatsDebugCells();
    u->missionStatus=(CityMissionStatusContext){.text=&u->text,
        .smallFont=Font(u,*smallId),.normalFont=Font(u,*normalId),
        .smallFontId=smallId,.normalFontId=normalId,.graphics=&u->graphics,
        .panel=&u->infoOuter,.view=u->view!=NULL?u->view->state:NULL,
        .players=saved!=NULL?saved->view.players:NULL,
        .currentPlayer=saved!=NULL?saved->view.currentPlayer:NULL,
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,
        .royalTombTool=u->royalTombTool,.gamePaused=u->gamePaused,
        .kingdomFixed=scenario!=NULL?&scenario->kingdomFixed:NULL,
        .pixelMode=u->images!=NULL?u->images->pixelMode:NULL,
        .timeLimit=scenario!=NULL?&scenario->survivalMode:NULL,
        .survivalLimit=scenario!=NULL?&scenario->deadlineMode:NULL,
        .deadlineYear=saved!=NULL?saved->destinations[ChunkDeadlineYear]:NULL,
        .currentYear=saved!=NULL?saved->destinations[ChunkYear]:NULL,
        .currentMonth=saved!=NULL?saved->destinations[ChunkMonth]:NULL,
        .allowAll=u->scene!=NULL?MissionSceneCheatAllowAll(u->scene):NULL,
        .debugStats=&u->missionDebugStats,.debugEffect=debug.effect,
        .debugArgument=debug.argument,.debugGod=debug.god};
    const CityMissionStatusContext *const c=&u->missionStatus;
    if(c->smallFont==NULL||c->normalFont==NULL||c->view==NULL||c->players==NULL||
       c->currentPlayer==NULL||c->royalTombTool==NULL||c->gamePaused==NULL||
       c->kingdomFixed==NULL||c->pixelMode==NULL||c->deadlineYear==NULL||
       c->currentYear==NULL||c->currentMonth==NULL||c->allowAll==NULL||
       c->panel->imageBase==NULL) {
        if(u->missionStatusUnboundLogged==0) {
            u->missionStatusUnboundLogged=1;
            WindowsDiagnosticLog("LostTomb: mission status 0x0051F790 unbound\n");
        }
        return;
    }
    CityDrawMissionStatus(c);
}

void WindowsCityUiDrawForeground(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h->cityUi;
    /* 0x004D75D0 windows 0x0F/0x48: the select list 0x00530D70 over the
       frozen frame. */
    if(u->currentWindow!=NULL&&u->editorFlag!=NULL&&*u->editorFlag!=0&&
       (*u->currentWindow==WindowSelectList||*u->currentWindow==WindowSelectListAlt)) {
        DrawEditorSelectList(u);
        return;
    }
    /* 0x004D75D0 windows 0x0E, 0x16, 0x19, 0x1B, 0x1C, 0x25, 0x27, 0x46 and
       0x4B: the window's panel over the frozen city. */
    if(u->currentWindow!=NULL&&u->editorFlag!=NULL&&*u->editorFlag!=0&&
       WindowsCityUiOwnsEditorWindow(*u->currentWindow)) {
        DrawEditorPanel(u);
        return;
    }
    /* 0x004D75D0 window 1 with the editor flag: the minimap, then the editor
       sidebar lines 0x00533E70 (the -debug building panel is off). */
    if(u->currentWindow!=NULL&&*u->currentWindow==WindowCity&&
       u->editorFlag!=NULL&&*u->editorFlag!=0) {
        /* 0x00605A38 above 0: the dialog 0x004138D0 and its arrows 0x004256A0
           replace the city render 0x004DDDC0. */
        if(WindowsEditorCells()->preview!=0) DrawEditorDialog(u);
        SidebarDrawMinimap(&u->content,0);
        SidebarEditorStatus(u);
        u->uiRedraw=0;
        CityDrawTopbar(&u->topbar,0);
        SidebarDrawMessageCount(&u->content,1);
        return;
    }
    /* The game sidebar's buttons and caption are not part of the editor's
       sidebar (0x0051E990 draws the editor tool buttons instead). */
    if(u->editorFlag==NULL||*u->editorFlag==0) {
        SidebarDrawButtons(&u->content);
        SidebarDrawCaption(&u->content,0,*u->content.sidebarX+11);
    }
    SidebarDrawMinimap(&u->content,0);
    /* 0x004D75D0 draws 0x0051F790 after the minimap for the city (editor off)
       and the four unit command windows. */
    if(u->currentWindow!=NULL&&u->editorFlag!=NULL&&
       ((*u->currentWindow==WindowCity&&*u->editorFlag==0)||
        *u->currentWindow==WindowLegionCommand||*u->currentWindow==WindowFortLegionCommand||
        *u->currentWindow==WindowTransportCommand||*u->currentWindow==WindowWarshipCommand))
        DrawMissionStatus(u);
    u->uiRedraw=0; /* native004D75D0 finish, after the selected foreground children */
    if(u->currentWindow!=NULL&&*u->currentWindow==WindowCityBuildMenu) {
        const int32_t rows=CityBuildPopupDrawForeground(&u->buildPopup);
        static int32_t rowsReported=0;
        if(rowsReported==0||(rows>0&&rowsReported==1)) {
            char line[120];
            rowsReported=rows>0?2:1;
            (void)snprintf(line,sizeof(line),"LostTomb: build popup foreground drew %d rows\n",rows);
            WindowsDiagnosticLog(line);
        }
        /* Each skip reason is logged once, the first frame it appears. */
        const uint32_t fresh=u->buildSkipReasons&~u->buildLoggedReasons;
        if(fresh!=0) {
            static const struct {uint32_t bit; const char *name;} reasons[]={
                {PopupSkipFont,"font"},{PopupSkipClimate,"climate 784CB0"},
                {PopupSkipGoals,"goal ids 784DE0"},{PopupSkipSupply,"supply/monuments (category 36)"},
                {PopupSkipModels,"building models"},{PopupSkipPostfix,"money postfix"},
                {PopupSkipLabel,"label renderer"},{PopupSkipShared,"shared member"}};
            char line[400]="LostTomb: build popup skipped:";
            for(size_t i=0;i<sizeof(reasons)/sizeof(reasons[0]);++i)
                if((fresh&reasons[i].bit)!=0) {
                    const size_t used=strlen(line);
                    (void)snprintf(line+used,sizeof(line)-used," %s",reasons[i].name);
                }
            const size_t end=strlen(line);
            (void)snprintf(line+end,sizeof(line)-end,"\n");
            WindowsDiagnosticLog(line);
            u->buildLoggedReasons|=fresh;
        }
    }
    if(u->currentWindow!=NULL&&*u->currentWindow==WindowCityOverlayMenu)
        DrawOverlayMenu(u);
    if(u->currentWindow!=NULL) DrawOptionsWindow(u);
    /* The editor windows the dialog opens draw nothing here yet (their 0x004D75D0
       cases have C owners but no host binding); the frozen city stays. */
    /* Native 425430 for window 3; items and count are the active header's +8/+12. */
    const int32_t editorHeader=u->menuActiveHeader>=u->editorMenu&&
        u->menuActiveHeader<u->editorMenu+4;
    if(u->currentWindow!=NULL&&*u->currentWindow==WindowCityTopMenu&&(editorHeader||
       (u->menuActiveHeader>=u->gameMenu&&u->menuActiveHeader<u->gameMenu+4))) {
        const MenuDropdownHeaderData *const header=editorHeader?
            &editorHeaderData[u->menuActiveHeader-u->editorMenu]:
            &gameHeaderData[u->menuActiveHeader-u->gameMenu];
        const MenuDropdownDrawContext dropdown={.menu=&u->menuBarState,
            .headerItems=header->items,.headerCount=header->count,
            .currentItem=&u->menuCurrentItem,.menuWidths=u->layout.columnWidths,
            .scratchHeight=&u->menuScratchHeight,.scratchWidth=&u->menuScratchWidth,
            .panel=&u->infoOuter,.normalFont=&u->fonts[1],.highlightFont=&u->fonts[4],
            .drawing=u->text.drawing,.selection=u->text.selection};
        MenuDropdownDraw(&dropdown);
    }
    CityDrawTopbar(&u->topbar,0);
    SidebarDrawMessageCount(&u->content,1);
}

uint8_t WindowsCityUiSidebarSlide(WindowsStartupHost *h,
    CityRenderContext *city)
{
    struct WindowsCityUi *const u=h->cityUi;
    if(u==NULL||u->currentWindow==NULL||h->platformCombinedElapsedMs==NULL)
        return 0;
    const CityPendingBackgroundContext background={.sidebar=&u->sidebar,
        .sidebarOperations=&u->sidebarOps,.city=city,.popup=NULL,
        .currentWindow=u->currentWindow,.redraw=&h->graphics.redrawRequested,
        .modalActive=&u->modalActive,.modalReturnWindow=&u->modalReturnWindow};
    const CitySidebarSlideContext slide={
        .frameDuration=(const int32_t *)(const void *)h->platformCombinedElapsedMs,
        .screenWidth=&h->graphics.renderWidth,
        .step=(uint32_t *)(void *)&u->sidebarSlideStep,.collapsed=&u->collapsed,
        .offsets=sidebarSlideOffsets,.collapsedX=u->content.collapsedX,
        .expandedX=u->content.sidebarX,.gameImageBase=u->sidebar.gameImageBase,
        .currentWindow=u->currentWindow,.uiRedraw=&u->uiRedraw,
        .view=&u->sidebarView,.city=city,.images=u->images,
        .buttonDraw=&u->buttonDraw,.content=&u->content,.graphics=&u->graphics,
        .buttons=&u->inputTables,.background=&background};
    return CitySidebarSlide(&slide);
}

void WindowsCityUiSidebarSlideInput(WindowsStartupHost *h,
    int32_t mouseX,int32_t mouseY,const CameraScrollInput *scrollInput,
    const CameraScrollContext *scroll)
{
    struct WindowsCityUi *const u=h->cityUi;
    if(u==NULL||u->currentWindow==NULL||h->gameInput==NULL)return;
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    const CityIngameFrame frame={&mouseX,&mouseY,
        &mouse->leftButtonPressed,&mouse->leftButtonDown,
        &mouse->leftButtonReleased,&mouse->rightButtonPressed,
        &mouse->rightButtonReleased};
    const CityIngameDispatchContext context={.frame=&frame,
        .currentWindow=u->currentWindow,.redraw=&h->graphics.redrawRequested,
        .uiRedraw=&u->uiRedraw,.keyboardField=&u->keyboardField,
        .imageFocus=&u->cityTooltip.focusedId,.arrowFocus=&u->arrowFocus,
        .menuFocus=&u->menuFocus,.uiMouseX=&u->cityTooltip.hitMouseX,
        .uiMouseY=&u->cityTooltip.hitMouseY,.mouseDragState=&u->mouseDragState,
        .scrollInput=scrollInput,.scroll=scroll};
    CitySidebarSlideInput(&context);
}

static void AppendGap(char *text,size_t size,const char *name,int32_t *count)
{
    const size_t used=strlen(text);
    (void)snprintf(text+used,size-used,"%s%s",*count>0?", ":"",name);
    ++*count;
}

/* Host owner of native 4D8310 for windows 1,3,6. Only members with a real
   owner in this host are filled. Any other member stays NULL and the
   dispatcher skips it (no invented owner); the missing names are logged once.
   Returns 1 only when the dispatcher handled the frame; 0 keeps the legacy
   navigation path. */
/* 0x0041AA20 for the ankh: window 4 waits a second, then opens the mission
   review 0x3B. */
static void SmallTimerStart(void *data,int32_t first,int32_t mode,int32_t duration)
{
    WindowsStartupHost *const h=data;
    WindowsTimedWindowStart(&h->currentWindowId,&h->graphics.redrawRequested,
        (uint32_t)first,(uint8_t)mode,duration);
}
/* 0x004D8310 window 1 with the editor flag, after the dispatcher's shared
   top-menu, tutorial and scroll steps: the tool tooltips, the minimap, the
   rotate buttons and the fifteen sidebar tool buttons 0x005C7760. With
   0x00605A38 above 0 the map dialog takes the focus first, then its text
   field 5, rows 0x005763D8 and arrows 0x005C8EB8 before the two sidebar
   buttons. Then the map arm 0x004D8A44. Returns 0 only when a right release
   reached no construction to cancel: the mission frame then opens the
   tile's information (0x004F7E50). */
static int32_t EditorCityInput(struct WindowsCityUi *u,
    const CityIngameDispatchContext *c,WindowsSimulation *simulation,
    WindowsCityConstruction *construction)
{
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    const CityInputImageTable *const tools=&c->buttons->editorFull;
    const CityIngameFrame *const f=c->frame;
    const int32_t x=*c->expandedX;
    if(e->preview>0) EditorDialogFocus(u,EditorDialogFocusCount);
    else
        ImageButtonsSetTooltip(x,30,tools->records,15,1,*f->mouseX,*f->mouseY,c->tooltip);
    {
        const Minimap *const minimap=c->minimap->minimap;
        MinimapClickContext click=*c->minimap;
        BuildSidebarHoverUpdate(*f->mouseX,*f->mouseY,minimap->left,minimap->top,
            minimap->right,minimap->bottom,c->minimapHover);
        click.mouseX=f->mouseX;click.mouseY=f->mouseY;click.hovered=c->minimapHover;
        click.leftDown=f->leftPressed;click.rightWentDown=f->rightPressed;
        if(MinimapSidebarClick(&click)!=0) return 1;
    }
    if(CityRotateButtonInput(c->rotate)!=0) return 1;
    int32_t count=15;
    if(e->preview!=0) {
        if(*f->rightPressed!=0) {e->preview=0;*c->redraw=1;return 1;}
        if(EditorDialogInput(u,*f->mouseX,*f->mouseY)!=0) return 1;
        count=2;
    }
    c->imageInput->cursorX=*f->mouseX;c->imageInput->cursorY=*f->mouseY;
    c->imageInput->leftPressed=*f->leftPressed;c->imageInput->rightPressed=*f->rightReleased;
    c->imageInput->leftDown=*f->leftDown;
    if(ImageButtonsHandleMouse(x,24,tools->records,count,*tools->trailingTrigger,
        c->imageInput)!=0) {*c->uiRedraw=1;return 1;}
    if(e->preview==1) return 1;
    /* 0x004D8A44: the cursor tile, then the construction input; the drag of
       the terrain tools paints (0x00405D90 calls 0x00478440). */
    CityViewMouseSelect(c->map);
    *c->constructionPlaceOk=0; /* 0x00605994 */
    if(c->selection==NULL||c->construction==NULL||c->drag==NULL||c->finish==NULL) return 1;
    if(*c->selection->selectedGrid==0) return 1;
    if(*f->leftPressed!=0) {
        if(CitySelectLegion(c->selection)!=0||
           CitySelectTransportLive(c->selection)!=0||
           CitySelectWarshipLive(c->selection)!=0) return 1;
        ConstructionBegin(c->construction); /* 0x00405C20 */
        return 1;
    }
    if(*f->leftDown!=0) {
        if(CityConstructionDrag(c->drag).disposition==
           CityInputEditorPaintRequired) {
            const WindowsEditorPaintInputs paint={.host=u->host,.scene=u->scene,
                .simulation=simulation,
                .terrainRefresh=WindowsCityConstructionEditorTerrain(construction),
                .tool=c->construction->tool,.anchorTile=c->drag->selectedCell};
            /* The drag's current cell: 0x006059DC/0x006059D4. */
            (void)WindowsEditorPaint(&paint,*c->construction->startX,
                *c->construction->startY);
        }
        return 1;
    }
    if(*f->leftReleased!=0) {
        (void)ConstructionFinish(c->finish); /* 0x00405E90 */
        return 1;
    }
    if(*f->rightReleased==0) return 1;
    return ConstructionCancelLive(c->construction)!=0; /* 0x00405BA0 */
}

int32_t WindowsCityUiIngameDispatch(WindowsStartupHost *h,
    int32_t mouseX,int32_t mouseY,const CameraScrollInput *scrollInput,
    const CameraScrollContext *scroll,const CityMapInputContext *map,
    int32_t *constructionPlaceOk,const WindowsSimulation *simulation,
    WindowsCityConstruction *construction)
{
    struct WindowsCityUi *const u=h->cityUi;
    if(u==NULL||u->currentWindow==NULL||u->editorFlag==NULL||h->gameInput==NULL)
        return 0;
    const uint8_t window=*u->currentWindow;
    if(window!=WindowCity&&window!=WindowCityTopMenu&&window!=WindowCityBuildMenu) return 0;
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    const CityIngameFrame frame={&mouseX,&mouseY,
        &mouse->leftButtonPressed,&mouse->leftButtonDown,
        &mouse->leftButtonReleased,&mouse->rightButtonPressed,
        &mouse->rightButtonReleased};
    u->menuBarState=(MenuBarState){.leftPressed=&mouse->leftButtonPressed,
        .hoveredHeader=&u->menuFocus,.currentWindow=u->currentWindow,
        .menuRedraw=&u->menuRedraw,.menuRedrawMode=&u->menuRedrawMode,
        .redrawRequested=&h->graphics.redrawRequested,
        .returnWindow=&u->menuReturnWindow,.selectedHeader=&u->selectedMenu,
        .hoveredItem=&u->menuHoveredItem,.activeHeader=&u->menuActiveHeader,
        .refreshMode=&u->redrawMode};
    u->minimapClick=(MinimapClickContext){.minimap=&u->minimap,
        .view=&u->sidebarView,.mouseX=&mouseX,.mouseY=&mouseY,
        .hovered=&u->navigationHover,.sidebarX=u->content.sidebarX,
        .leftDown=&mouse->leftButtonPressed,.rightWentDown=&mouse->rightButtonPressed,
        .editorActive=(const uint32_t *)(const void *)u->editorFlag,
        .focusX=&u->navigationX,.focusY=&u->navigationY};
    /* Native 425F20 owners: the layout's six column cells (E945D0..), the
       current row 705720, the keep-open flag 70571C, and the selected header
       705730. The editor header set is chosen by the live editor flag. */
    if(u->layout.initialized==0) UiLayoutInitialize(&u->layoutContext);
    u->rotateInput=(CityRotateInputContext){.chrome=&u->chrome,
        .input=&u->cityImageInput,.trailingTrigger=&u->inputProgram.compassTrailing,
        .tooltip=(uint32_t *)(void *)&u->cityTooltip.focusedId,
        .selectedMode=&u->rotateSelectedMode,.redraw=&u->uiRedraw};
    const int32_t editorMode=*u->editorFlag==1;
    u->buildMenuInput.mouseX=&mouseX;
    u->buildMenuInput.mouseY=&mouseY;
    u->buildMenuInput.leftPressed=&mouse->leftButtonPressed;
    u->menuFocusContext=(MenuDropdownFocusContext){.cursorX=&mouse->logicalX,
        .cursorY=&mouse->logicalY,.selectedHeader=&u->selectedMenu,
        .columnWidths=u->layout.columnWidths};
    WindowsMenuStateBindFrame(&u->menuState,u->currentWindow,&u->menuKeepOpen);
    DiagnosticMenuRow((uint32_t *)(void *)&h->buttonParameter);
    u->menuDropdown=(MenuDropdownInputContext){.menu=&u->menuBarState,
        .focus=&u->menuFocusContext,
        .headerStorage=editorMode?u->editorMenu:u->gameMenu,
        .headerData=editorMode?editorHeaderData:gameHeaderData,
        .currentItem=&u->menuCurrentItem,
        .buttonParameter=(uint32_t *)(void *)&h->buttonParameter,
        .keepOpen=&u->menuKeepOpen};
    /* Map construction owners (selection/begin/drag/finish) come from the
       construction host; setType in the build popup uses the same cells. */
    WindowsCityConstructionBindSelection(construction,&u->buildSelection);
    {
        const CityMessageQueueContext *const queue=
            WindowsSimulationMessageQueue(simulation);
        WindowsCityMessages *const messageUi=
            WindowsSimulationCityMessages((WindowsSimulation *)simulation);
        const CityMessageScenarioReset *const messageState=u->scene!=NULL?
            MissionSceneMessages(u->scene):NULL;
        const SavedSceneStorage *const saved=u->scene!=NULL?
            MissionSceneStorage(u->scene):NULL;
        const SavedGameGeometry *const geometry=u->scene!=NULL?
            MissionSceneGeometry(u->scene):NULL;
        CityMessageRecord *const messageSwap=u->scene!=NULL?
            MissionSceneMessageSwap(u->scene):NULL;
        const int32_t *const year=WindowsSimulationCurrentYear(simulation);
        const int complete=queue!=NULL&&messageUi!=NULL&&messageState!=NULL&&
            saved!=NULL&&geometry!=NULL&&year!=NULL&&messageState->messages!=NULL&&
            messageState->currentId!=NULL&&messageState->shownIndex!=NULL&&
            messageState->messagesUsed!=NULL&&
            messageSwap!=NULL&&queue->layouts!=NULL&&saved->destinations[ChunkFormations]!=NULL;
        WindowsMenuStateBindMessages(&u->menuState, queue);
        if(complete) {
            u->pendingClock=(GameTickGateOperations){NULL,PendingProblemClock};
            u->pendingMessages=(CityPendingMessageContext){
                .messages=messageState->messages,.swap=messageSwap,
                .selectedMessage=messageState->shownIndex, /* E951E4 */
                .messageCount=messageState->messagesUsed,
                .scrollLimit=messageState->scrollPosition,
                .scrollIndex=messageState->listScroll,.layouts=queue->layouts,
                .formations=saved->destinations[ChunkFormations],
                .gridOrigin=&geometry->gridStart,.currentYear=year,
                .problemIndex=&messageUi->problemIndex,
                .problemCount=&messageUi->specialPresent,
                .lastProblemClock=&messageUi->problemLastClock,
                .buttonParameter=(const uint32_t *)(const void *)&h->buttonParameter,
                .clock=&u->pendingClock,.view=&u->sidebarView,
                .focusX=&u->navigationX,.focusY=&u->navigationY,
                .currentWindow=u->currentWindow,.redraw=&h->graphics.redrawRequested};
        }
        const CityInputActionProviders providers={.sidebar=&u->sidebarAction,
            .build=&u->buildSelection,.pendingMessages=complete?&u->pendingMessages:NULL,
            .messageHelp=complete?queue:NULL,
            .buttonParameter=(uint32_t *)(void *)&h->buttonParameter,
            .buttonSecondaryParameter=(uint32_t *)(void *)&h->buttonSecondaryParameter,
            .imageInput=&u->cityImageInput,.genericInput=&u->cityGenericInput,
            .timer=&u->smallButtons,.editorTools=&u->editorTools,
            .editorRoute=u->editorRoute,
            .rotation=WindowsSimulationCityRotation(
                (WindowsSimulation *)simulation),
            /* Sidebar undo button 0x00406010. */
            .undo=WindowsSimulationUndoLive((WindowsSimulation *)simulation),
            /* Sidebar overseer button 0x0040B520 (last advisor); the context
               binds the advisor owners like the overseer hotkeys. */
            .advisor=complete&&(u->editorFlag==NULL||*u->editorFlag==0)&&
                u->menuState.openAdvisorUser!=NULL?
                WindowsAdvisorsHotkeyContext(u->menuState.openAdvisorUser):NULL};
        u->editorTools=(EditorCityToolsContext){
            .construction=u->buildSelection.construction,.menu=u->buildMenu,
            .buttonParameter=(uint32_t *)(void *)&h->buttonParameter,
            .previewMode=(uint32_t *)(void *)&WindowsEditorCells()->preview,
            .editorCategory=&WindowsEditorCells()->tool,
            .popupSizes=buildPopupSizes,.popupCount=&u->buildPopupCount,
            .popupYOffset=&u->buildPopupYOffset,.popupWidth=&u->buildPopupWidth,
            .routing=u->scene!=NULL?MissionSceneRouting(u->scene):NULL};
        u->smallButtons.customScenario=(int32_t)h->settings.isCustomScenario;
        u->smallButtons.startTimer=SmallTimerStart;u->smallButtons.userData=h;
        if(CityInputActionBindingsBind(&u->inputActions,&providers)!=
            CityInputActionReady)return 0;
    }
    CityIngameDispatchContext context={.frame=&frame,
        .currentWindow=u->currentWindow,.redraw=&h->graphics.redrawRequested,
        .uiRedraw=&u->uiRedraw,.keyboardField=&u->keyboardField,
        .imageFocus=&u->cityTooltip.focusedId,.arrowFocus=&u->arrowFocus,
        .menuFocus=&u->menuFocus,.uiMouseX=&u->cityTooltip.hitMouseX,
        .uiMouseY=&u->cityTooltip.hitMouseY,.mouseDragState=&u->mouseDragState,
        .cityTransient=&u->cityTransient,.editorActive=u->editorFlag,
        .sidebarCollapsed=&u->collapsed,.expandedX=u->content.sidebarX,
        .collapsedX=u->content.collapsedX,.gameHeaders=u->gameMenu,
        .editorHeaders=u->editorMenu,.minimap=&u->minimapClick,
        .minimapHover=&u->navigationHover,.topInfoFocus=&u->topInfoFocus,
        .menuBar=&u->menuBarState,.dropdown=&u->menuDropdown,.tooltip=&u->cityTooltip,
        .rotate=&u->rotateInput,
        .topInfoLeftEdges=u->topInfoEdges,
        .editorMapPreview=&WindowsEditorCells()->preview,
        .map=map,.constructionPlaceOk=(uint32_t *)(void *)constructionPlaceOk,
        .buildMenu=&u->buildMenuInput,
        .imageInput=&u->cityImageInput,.genericInput=&u->cityGenericInput,
        .buttons=&u->inputTables,.scrollInput=scrollInput,.scroll=scroll,
        .tutorial=WindowsSimulationTutorialMessages(simulation),
        /* Simulation-owned city message queue (WindowsSimulation.c accessor). */
        .messages=WindowsSimulationMessageQueue(simulation)};
    (void)WindowsCityConstructionBindDispatch(construction,&context);
    const CityIngameDispatchContext *const c=&context;
    WindowsCityConstructionReport(construction);
    char gap[1024]="";
    int32_t missing=0;
#define NOTE_GAP(member) do{if(c->member==NULL)AppendGap(gap,sizeof(gap),#member,&missing);}while(0)
    NOTE_GAP(tutorial);
    NOTE_GAP(messages);
    NOTE_GAP(selection); NOTE_GAP(construction); NOTE_GAP(drag); NOTE_GAP(finish);
#undef NOTE_GAP
    /* The dispatcher is NULL-safe per member: unowned members are skipped
       (map input falls back to the legacy path). Log the gap once. */
    if(missing!=0) {
        static int32_t reported=0;
        if(reported==0) {
            char line[1200];
            reported=1;
            (void)snprintf(line,sizeof(line),
                "LostTomb: city ingame dispatch runs; skipped unowned members: %s\n",gap);
            WindowsDiagnosticLog(line);
        }
    }
    static int32_t clickReported=0;
    const int32_t press=mouse->leftButtonPressed!=0&&clickReported<3;
    if(press) {
        char line[400];
        ++clickReported;
        (void)snprintf(line,sizeof(line),
            "LostTomb: menu probe before dispatch mouse %d,%d logical %d,%d window %u selected %u focus %d keep %u hovered %u\n",
            mouseX,mouseY,(int)mouse->logicalX,(int)mouse->logicalY,(unsigned)window,u->selectedMenu,u->menuFocus,
            u->menuKeepOpen,u->menuHoveredItem);
        WindowsDiagnosticLog(line);
        (void)snprintf(line,sizeof(line),
            "LostTomb: menu probe mouse scale %d,%d viewport %d,%d,%d,%d\n",
            (int)mouse->cursorScaleX,(int)mouse->cursorScaleY,
            (int)mouse->viewportLeft,(int)mouse->viewportTop,
            (int)mouse->viewportRight,(int)mouse->viewportBottom);
        WindowsDiagnosticLog(line);
        for(int32_t i=0;i<4;++i) {
            (void)snprintf(line,sizeof(line),
                "LostTomb: menu header %d game left %d right %d top %d\n",i,
                u->gameMenu[i].left,u->gameMenu[i].right,u->gameMenu[i].top);
            WindowsDiagnosticLog(line);
        }
        for(int32_t i=0;i<16;i+=5) {
            const ImageButtonRecord *b=&u->inputProgram.expandedBuild[i];
            (void)snprintf(line,sizeof(line),
                "LostTomb: build button %d x %d y %d w %d h %d enabled %u\n",i,
                b->x,b->y,b->width,b->height,(unsigned)b->enabled);
            WindowsDiagnosticLog(line);
        }
        (void)snprintf(line,sizeof(line),
            "LostTomb: sidebar expanded_x %d collapsed flag %d\n",
            (int)*u->content.sidebarX,(int)u->collapsed);
        WindowsDiagnosticLog(line);
    }
    /* The host keeps a second copy of the native window byte E38DDA: the
       message dialog 0x004C5BF0 (top-info help 0x004072C0, tutorial messages
       0x00417AE0) writes that copy, so publish the byte before dispatch and
       take back a window the copy changed to. */
    const uint8_t windowBefore=*u->currentWindow;
    h->currentWindowId=windowBefore;
    const CityIngameResult result=CityIngameDispatch(c);
    if(u->inputActions.lastSupport!=CityInputActionReady) {
        /* An action whose providers are unbound does nothing; say which. */
        static uint32_t reported[8];
        const uint32_t token=u->inputActions.lastToken;
        int32_t known=0;
        for(int32_t i=0;i<8;++i) if(reported[i]==token) known=1;
        if(!known) {
            char line[96];
            for(int32_t i=0;i<8;++i) if(reported[i]==0) {reported[i]=token;break;}
            (void)snprintf(line,sizeof line,"LostTomb: city action 0x%08X unbound (support %d)\n",
                (unsigned)token,(int)u->inputActions.lastSupport);
            WindowsDiagnosticLog(line);
        }
    }
    int32_t editorHandled=0;
    if(result.disposition==CityInputEditorDispatchRequired)
        editorHandled=EditorCityInput(u,c,(WindowsSimulation *)simulation,construction);
    if(h->currentWindowId!=windowBefore)
        *u->currentWindow=(uint8_t)h->currentWindowId;
    if(windowBefore!=4&&h->currentWindowId==4&&c->messages!=NULL) {
        /* 0x00418390 clears 0x00D3B130/0x00D3B138 (message dialog cells) and the
           tooltip 0x00D3A6E4; 0x00D3B128 has no host owner yet. */
        *c->messages->dialog->dialogScroll=0;*c->messages->dialog->dialogLineCount=0;
        *c->messages->tooltipId=0;
    }
    if(window==WindowCityBuildMenu) {
        /* The popup stores the chosen item in the button parameter (native D3B198). */
        static int32_t lastItem=0;
        if(h->buttonParameter!=lastItem) {
            char line[120];
            lastItem=h->buttonParameter;
            (void)snprintf(line,sizeof(line),
                "LostTomb: build popup selected item %d category %d\n",
                (int)h->buttonParameter,(int)u->buildMenu->selectedCategory[0]);
            WindowsDiagnosticLog(line);
        }
    }
    if(press) {
        char line[400];
        (void)snprintf(line,sizeof(line),
            "LostTomb: menu probe after dispatch disposition %d window %u selected %u focus %d keep %u hovered %u flag %u\n",
            (int)result.disposition,(unsigned)*u->currentWindow,u->selectedMenu,
            u->menuFocus,u->menuKeepOpen,u->menuHoveredItem,u->redrawMode);
        WindowsDiagnosticLog(line);
        (void)snprintf(line,sizeof(line),
            "LostTomb: build button 0 after pressed %u activation %u animation %u ui_redraw %u build popup window %u count %d y %d width %d\n",
            (unsigned)u->inputProgram.expandedBuild[0].pressed,
            (unsigned)u->inputProgram.expandedBuild[0].activationTicks,
            (unsigned)u->inputProgram.expandedBuild[0].animation,(unsigned)u->uiRedraw,
            (unsigned)*u->currentWindow,u->buildPopupCount,
            u->buildPopupYOffset,u->buildPopupWidth);
        WindowsDiagnosticLog(line);
    }
    /* The editor arm owns the map input of window 1 (0x004D8A44); only its
       uncancelled right release leaves the terrain information to the frame. */
    return result.disposition==CityInputHandled||editorHandled!=0;
}

int32_t WindowsCityUiOpenEmptyTerrain(WindowsStartupHost *h,
    MissionScene *scene,WindowsSimulation *simulation,
    WindowsCityConstruction *construction,const int32_t *tileX,const int32_t *tileY)
{
    struct WindowsCityUi *const u=h->cityUi;
    if(!u||!h->gameInput)return -1;
    u->infoInitialize.cursorTileX=tileX;u->infoInitialize.cursorTileY=tileY;
    u->infoWalkerSound=WindowsSimulationWalkerSound(simulation);
    u->infoInitialize.displayHeight=&h->graphics.screenHeight; /*actualE38DAC, distinct from E38D98*/
    u->infoInitialize.mouseY=&h->gameInput->mouse.logicalY;
    u->infoInitialize.panelPositionMode=&u->collapsed;
    BuildingInfoInitProviders p={.initializer=&u->infoInitialize};
    MissionSceneBindInfoInitResources(scene,&p);
    BuildingInfoInitBindingsBind(&u->infoInitBindings,&p);
    MapSurfaceContext *const surface=MissionSceneSurface(scene);
    const BuildingInfoEmptyTerrainInitDomain d={surface->map,surface->geometry};
    BuildingInfoInitResult r=BuildingInfoInitBindingsInitializeEmptyTerrain(&u->infoInitBindings,&d);
    if(r.support==InfoInitOutsideEmptyTerrainDomain) {
        /* 0x004F7E50 on a building or a tile with walkers: the whole
           initializer with every world owner it reaches. */
        if(u->infoWorld==NULL) u->infoWorld=WindowsBuildingInfoWorldCreate();
        if(!WindowsBuildingInfoWorldBind(u->infoWorld,h,scene,simulation,
            construction,&u->info,&p)) {
            WindowsDiagnosticLog("LostTomb: building information world owners unbound\n");
            return -1;
        }
        BuildingInfoInitBindingsBind(&u->infoInitBindings,&p);
        r=BuildingInfoInitBindingsInitialize(&u->infoInitBindings);
    }
    if(r.support!=InfoInitReady) {
        char line[200];
        (void)snprintf(line,sizeof(line),"LostTomb: building information open %d at 0x%08X: %s\n",
            (int)r.support,(unsigned)r.nativeEntry,r.field!=NULL?r.field:"");
        WindowsDiagnosticLog(line);
        return -1;
    }
    return r.opened;
}

int32_t WindowsCityUiEmptyInfoInput(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h->cityUi;
    if(!u||!h->gameInput||u->info.operations==NULL)return 0;
    if(u->info.operations->advisorInput==NULL||u->info.operations->storageScrollbar==NULL) return 0;
    const MouseUpdateState *const m=&h->gameInput->mouse;
    GenericButtonInputState *const g=&u->infoGenericInput;
    g->cursorX=m->logicalX;g->cursorY=m->logicalY;
    g->leftDown=m->leftButtonDown;g->leftPressed=m->leftButtonPressed;g->leftReleased=m->leftButtonReleased;
    g->rightDown=m->rightButtonDown;g->rightPressed=m->rightButtonPressed;g->rightReleased=m->rightButtonReleased;
    ImageButtonInputState *const i=&u->infoImageInput;
    i->cursorX=m->logicalX;i->cursorY=m->logicalY;i->leftPressed=m->leftButtonPressed;
    i->rightPressed=m->rightButtonPressed;i->leftDown=m->leftButtonDown;
    SquareButtonInputState *const s=&u->infoSquareInput;
    s->cursorX=m->logicalX;s->cursorY=m->logicalY;s->currentWindowId=*u->info.currentWindow;
    s->leftWentDown=m->leftButtonPressed;s->leftClicked=0; /* E38E02 double-click latch: no CS_DBLCLKS */s->leftDown=m->leftButtonDown;
    i->redrawRequested=0;
    /* The 0x004D8310 prefix clears the tooltip focus 0x007056B8 before every
       window's input, so a help tip ends once the cursor leaves its button. */
    u->infoImageFocus.focusedId=0;
    u->infoButtonLayout.windowKey=*u->info.currentWindow;
    BuildingInfoLiveHandleInput(&u->info);
    if(i->redrawRequested)*u->info.redrawRequested=1;
    u->infoFocusBuilding=u->infoImageFocus.focusedId;
    if(u->infoActions.lastResult.support!=InfoActionReady) {
        OutputDebugStringA("LostTomb: information action has an unbound real provider\n");
        return 0;
    }
    return 1;
}

/* 0x00515C60: the advisor buttons' tooltips and clicks. Each single-record
   list of 0x005F78F0 is followed by its trailing trigger. */
static const BuildingInfoLiveImageRow *infoAdvisorRows;
static const int16_t *InfoAdvisorTrigger(const ImageButtonRecord *button)
{
    for(int32_t i=0;i<15;++i)
        if(infoAdvisorRows[i].buttons==button) return &infoAdvisorRows[i].trailingTrigger;
    return NULL;
}
static struct WindowsCityUi *InfoOwner(void *data)
{
    return (struct WindowsCityUi *)(void *)((uint8_t *)data-
        offsetof(struct WindowsCityUi,infoDrawBindings));
}
static void InfoAdvisorInput(void *data)
{
    struct WindowsCityUi *const u=InfoOwner(data);
    const BuildingInfoLiveState *const w=u->info.window;
    ImageButtonRecord *buttons[15];
    for(int32_t i=0;i<15;++i) buttons[i]=u->info.tutorialButtons[i].buttons;
    infoAdvisorRows=u->info.tutorialButtons;
    const SidebarTooltipsLiveState c={.rows=&w->heightBlocks,.x=&w->x,.y=&w->y,
        .available=(const int32_t *)(const void *)w->advisorButtons,
        .enabled=u->info.tutorialFlags,.buttons=buttons,.trailingTrigger=InfoAdvisorTrigger,
        .active=&u->uiRedraw,.hover=&u->infoAdvisorHover,
        .cursorX=&u->infoImageInput.cursorX,.cursorY=&u->infoImageInput.cursorY,
        .hit=&u->infoImageFocus,.input=&u->infoImageInput};
    SidebarTooltipsLive(&c);
}
/* 0x0040D1B0: the storage yard orders' scroll bar. */
static int32_t HostInfoStorageScrollbar(void *data)
{
    struct WindowsCityUi *const u=InfoOwner(data);
    return InfoStorageScrollbar(&u->info,u->infoGenericInput.leftDown,
        u->infoGenericInput.cursorX,u->infoGenericInput.cursorY);
}

/* 0x00504630: the tax arrows' focus and input; 0x0040A260 is their action. */
static void InfoPalaceForeground(void *data)
{
    struct WindowsCityUi *const u=InfoOwner(data);
    const int32_t x=u->info.window->x+226,y=u->info.window->y-37;
    WindowsCityUiSquareFocus(u->host,x,y,u->infoTaxArrows,2,10);
    (void)WindowsCityUiSquareInput(u->host,x,y,u->infoTaxArrows,2,
        WindowsAdvisorsChangeTax,u->menuState.openAdvisorUser);
}

/* 0x00406720 on the right click that leaves the legion panel. */
static void InfoLegionOrder(void *data)
{
    const struct WindowsCityUi *const u=InfoOwner(data);
    if(u->infoOrders.formations!=NULL) UnitLegionOrderButton(&u->infoUnits);
}

/* 0x00516020: the border of the festival button while none is planned. */
static void InfoFestivalBorder(void *data)
{
    struct WindowsCityUi *const u=InfoOwner(data);
    const SavedSceneStorage *const saved=MissionSceneStorage(u->scene);
    const AdditionalBorderBindings c={
        .players=saved->view.players,
        .currentPlayer=saved->view.currentPlayer,.flag=u->info.focusPrimary,
        .xA=&u->info.window->x,.yA=&u->info.window->y,.border=&u->infoLayout};
    InfoDrawPrimaryBorder(&c);
}

/* 0x004D75D0 case 9: the background 0x004F8E60, the foreground 0x004F94A0
   and the window buttons. */
void WindowsCityUiDrawTopbar(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h->cityUi;
    if(u==NULL) return;
    CityDrawTopbar(&u->topbar,0);
    SidebarDrawMessageCount(&u->content,1);
}

int32_t WindowsCityUiDrawEmptyInfo(WindowsStartupHost *h,
    CityRenderContext *city)
{
    struct WindowsCityUi *const u=h->cityUi;
    if(!u||u->info.window==NULL)return 0;
    const BuildingInfoDrawProviders p={.ui=&u->info,.storage=&u->infoDrawing,
        .content=&u->infoContent,.walkers=&u->infoWalkers,.terrain=&u->infoTerrain,
        .house=WindowsBuildingInfoWorldHouse(u->infoWorld,h,u->scene,&u->infoWalkers),
        .units=&u->infoUnitPanel,
        .squareButtons=&u->infoSquareDrawing,.imageButtons=&u->buttonDraw,.city=city,
        .sampleSound=&u->sidebarSoundDevice,
        .monuments=WindowsBuildingInfoWorldMonuments(u->infoWorld,u->scene,
            &u->infoDrawing,&u->services,&u->industry),
        .industry=&u->industry,.services=&u->services};
    u->infoPreviews.render=city; /* the city pass the selected-walker previews reuse */
    BuildingInfoDrawBindingsInitialize(&u->infoDrawBindings,&p);
    u->infoDrawBindings.operations.advisorInput=InfoAdvisorInput;
    u->infoDrawBindings.operations.storageScrollbar=HostInfoStorageScrollbar;
    u->infoDrawBindings.operations.festivalInput=InfoFestivalBorder;
    u->infoDrawBindings.operations.palaceForeground=InfoPalaceForeground;
    u->infoDrawBindings.operations.legionOrder=InfoLegionOrder;
    const BuildingInfoDrawResult background=
        BuildingInfoDrawBindingsBackground(&u->infoDrawBindings);
    const BuildingInfoDrawResult foreground=background.support!=InfoDrawReady?
        background:BuildingInfoDrawBindingsForeground(&u->infoDrawBindings);
    if(foreground.support!=InfoDrawReady) {
        char line[160];
        (void)snprintf(line,sizeof(line),
            "LostTomb: building information draw %d (mode %d type %d)\n",(int)foreground.support,
            (int)u->infoState.mode,(int)u->info.buildings[u->infoState.buildingId].buildingType);
        WindowsDiagnosticLog(line);
        return 0;
    }
    const BuildingInfoLiveState *const w=u->info.window;
    /* The host redraws the panel after the input drew this border. */
    if(w->mode==BuildingInfoModeBuilding&&
       u->info.buildings[w->buildingId].buildingType==FestivalSquare)
        InfoFestivalBorder(&u->infoDrawBindings);
    if(u->info.helpClose.buttons==NULL) return 1;
    if(w->ordersShown==0) {
        ImageButtons(u,w->x,w->y+w->heightBlocks*16-40,u->info.helpClose.buttons,2);
        if(w->mode==2) /* 0x00515BF0 */ {
            ImageButtonRecord *buttons[15];
            for(int32_t i=0;i<15;++i) buttons[i]=u->info.tutorialButtons[i].buttons;
            WindowsNativeCellRegister(0x006FDC88u,(void *)(uintptr_t)u->info.tutorialFlags,15,
                "info.menuFlags");
            BuildingInfoDrawAdvisorButtons(w->x,w->y,w->heightBlocks,
                (const int32_t *)(const void *)w->advisorButtons,u->info.tutorialFlags, /* 0x006FDC88 */
                buttons,&u->buttonDraw);
            u->infoAdvisorHover=0; /* 0x00E38DC8 */
        }
        return 1;
    }
    /* With the orders shown the buttons follow the order rows. */
    const int32_t type=u->info.buildings[w->buildingId].buildingType;
    int32_t rows=*u->info.foodCount;
    if(type==StorageYard||type==StorageYardUp) {
        const StorageVisibleContext visible={.buildings=u->info.buildings,
            .selectedBuilding=&w->buildingId,.displayMode=u->info.displayMode,
            .resourceCount=u->info.resourceCount,
            .resources=(const uint32_t *)(const void *)u->info.resources,
            .otherCount=u->info.foodCount};
        rows=StorageVisibleResourceCount(&visible); /* 0x005027B0 */
    } else if(type==Bazaar||type==BazaarUp) {
        rows=0;
        for(int32_t i=0;i<36;++i)
            if(NativeResourceIsFood((uint32_t)u->info.resources[i]))++rows;
    }
    ImageButtons(u,w->x,rows==0?432:
        (Int32DivideRoundUp(rows*4,3)+7)*16-8,u->info.helpClose.buttons,2);
    return 1;
}

int32_t WindowsCityUiSidebar(WindowsStartupHost *h,
    const SidebarBackgroundState **state,
    const SidebarBackgroundOperations **operations)
{
    struct WindowsCityUi *const u=h->cityUi;
    if(u==NULL||u->sidebar.screenWidth==NULL) return 0;
    *state=&u->sidebar;*operations=&u->sidebarOps;
    return 1;
}

void WindowsCityUiRelease(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h->cityUi;
    if(u==NULL) return;
    for(int32_t i=0;i<120;++i) for(int32_t list=0;list<3;++list) {
        UiLayoutNode *node=u->layout.entries[i].lists[list];
        while(node!=NULL) {
            UiLayoutNode *const next=node->next;
            u->io.release(u->io.userData,node);
            node=next;
        }
    }
    WindowsBuildingInfoWorldDestroy(u->infoWorld);
    free(u);h->cityUi=NULL;
}

int32_t WindowsCityUiMinimapInput(WindowsStartupHost *h,
    int32_t mouseX,int32_t mouseY,uint8_t leftDown,uint8_t rightWentDown)
{
    struct WindowsCityUi *u=h->cityUi;
    if(u==NULL||u->collapsed!=0)return 0; /* F53F78 */
    BuildSidebarHoverUpdate(mouseX,mouseY,u->minimap.left,u->minimap.top,
        u->minimap.right,u->minimap.bottom,&u->navigationHover);
    CityViewContext view=*u->view;
    const MinimapClickContext click={&u->minimap,&view,&mouseX,&mouseY,
        &u->navigationHover,u->content.sidebarX,&leftDown,&rightWentDown,
        (const uint32_t *)(const void *)u->minimap.editorActive,&u->navigationX,&u->navigationY};
    return MinimapSidebarClick(&click)!=0;
}

int32_t WindowsCityUiNavigation(WindowsStartupHost *h,
    int32_t mouseX,int32_t mouseY,uint8_t leftDown,uint8_t rightWentDown)
{
    struct WindowsCityUi *u=h->cityUi;
    if(u==NULL)return 0;
    if(WindowsCityUiMinimapInput(h,mouseX,mouseY,leftDown,rightWentDown))return 1;
    ImageButtonInputState *const input=&u->cityImageInput;
    const MouseUpdateState *const mouse=&h->gameInput->mouse;
    input->cursorX=mouseX;input->cursorY=mouseY;
    input->leftPressed=mouse->leftButtonPressed;
    input->rightPressed=mouse->rightButtonReleased;
    input->leftDown=mouse->leftButtonDown;input->redrawRequested=0;
    const CityInputImageTable *const table=u->collapsed==0?
        &u->inputTables.expandedExtra:&u->inputTables.collapsedExpand;
    const int32_t x=u->collapsed==0?*u->content.sidebarX:*u->content.collapsedX;
    const int32_t y=u->collapsed==0?30:24;
    /* Only the complete409D10 row is activated here. The adjacent overlay
       row keeps its exact data but remains outside this partial host route. */
    const int32_t handled=ImageButtonsHandleMouse(x,y,table->records,
        1,*table->trailingTrigger,input);
    if(input->redrawRequested!=0)u->uiRedraw=1;
    return handled;
}

/* Shared window draw leaves (0x00536820, 0x004D6250/62F0/6860, 0x004D63D0/65B0,
   0x0053E590, 0x004CD9D0/D510/D680, 0x004D6380, 0x00425730) over the city UI's
   live text, layout, panel and image-button owners. */
static void WindowPanel(void *p,int32_t x,int32_t y,int32_t w,int32_t h)
{PanelFrameDrawNative(&((struct WindowsCityUi *)p)->infoOuter,x,y,w,h);}
static void WindowCentered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color,int32_t ox,int32_t oy)
{Centered(p,group,entry,x,y,width,id,color,ox,oy);}
static void WindowText(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t id,uint16_t color,int32_t ox,int32_t oy)
{
    struct WindowsCityUi *u=p;
    UiTextDrawLanguage(&u->text,Font(u,id),group,entry,x,y,id,color,ox,oy);
}
static void WindowNumber(void *p,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t id,uint16_t color,int32_t ox,int32_t oy)
{
    struct WindowsCityUi *u=p;
    UiTextDrawNumber(&u->text,Font(u,id),value,prefix,suffix,x,y,id,color,ox,oy);
}
static void WindowBorder(void *p,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t flags,int32_t ox,int32_t oy)
{InfoLayoutDrawBorder(&((struct WindowsCityUi *)p)->infoLayout,style,x,y,w,h,flags,ox,oy);}
static void WindowInner(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t ox,int32_t oy)
{InfoLayoutDrawInnerPanel(&((struct WindowsCityUi *)p)->infoLayout,x,y,w,h,ox,oy);}
static void WindowFill(void *p,int32_t x,int32_t y,int32_t w,int32_t h,uint16_t color)
{Fill(p,x,y,w,h,color);}
static void WindowLine(void *p,int32_t x,int32_t y,int32_t x1,int32_t y1,uint16_t color)
{line(p,x,y,x1,y1,color);}
static void WindowRect(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t color)
{ViewRect(p,x,y,w,h,(uint32_t)color);}
/* 0x004CF090 over the drawing target. The native DWORD E3914C is the display
   format 0x565/0x555 chosen at startup from the surface context. */
static void WindowGreyRect(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t mode)
{
    struct WindowsCityUi *u=p;
    const uint32_t format=u->host->graphics.surfaceContext.pixelFormat==1?0x565u:0x555u;
    const UnitPanelLiveContext c={.pixels=Target(u),.pixelFormat=&format,
        .pixelReadScratch=&u->pixelReadScratch};
    UnitPanelGreyRect(&c,x,y,w,h,(uint32_t)mode);
}
static void WindowCenteredRect(void *p,int32_t group,int32_t entry,const int16_t *rect,
    int32_t id,uint16_t color,int32_t px,int32_t py,int32_t ox,int32_t oy)
{
    struct WindowsCityUi *u=p;
    UiTextDrawCenteredInRect(&u->text,Font(u,id),group,entry,rect,id,color,px,py,ox,oy);
}

/* Native 0x004D6200: 0x004D62F0 at rect left/top + E38DA8/E38DA4 + (dx, dy). */
static void WindowTextRect(void *p,int32_t group,int32_t index,const int16_t *rect,
    int32_t id,int32_t color,int32_t dx,int32_t dy,int32_t ox,int32_t oy)
{
    struct WindowsCityUi *u=p;
    const WindowsStartupHost *const h=u->host;
    WindowText(p,group,index,rect[0]+h->graphics.uiOriginX+dx,
        rect[1]+h->graphics.uiOriginY+dy,id,(uint16_t)color,ox,oy);
}
/* Native 0x004CD1A0: 0x00536C30(style, left + E38DA8 + dx, top + E38DA4 + dy,
   right - left, bottom - top, selected). */
static void WindowBorderRect(void *p,int32_t style,const int16_t *rect,int32_t selected,
    int32_t dx,int32_t dy)
{
    struct WindowsCityUi *u=p;
    const WindowsStartupHost *const h=u->host;
    ButtonBorderDraw(&u->highlightDrawing.border,style,
        rect[0]+h->graphics.uiOriginX+dx,rect[1]+h->graphics.uiOriginY+dy,
        (int32_t)rect[2]-rect[0],(int32_t)rect[3]-rect[1],(uint32_t)selected);
}
/* Native 0x004CC770: the font id argument is stored in E20784 before drawing. */
static void WindowString(void *p,const uint8_t *text,int32_t x,int32_t y,int32_t id,
    uint16_t color)
{
    struct WindowsCityUi *u=p;
    const BitmapFont *const f=Font(u,id);
    if(f==NULL||text==NULL) return;
    BitmapTextDrawNative(f,u->text.drawing,text,x,y,id,color);
}
/* Native 0x004D6480 over the build popup's layout context (the same native
   layout, highlight and label strip globals). */
static void WindowLabel(void *p,int32_t id,int32_t x,int32_t y,int32_t widthBlocks,
    int32_t force,int32_t type,int32_t ox,int32_t oy)
{
    struct WindowsCityUi *u=p;
    if(u->buildPopup.text==NULL||u->buildPopup.labels==NULL) return;
    CityLabelDrawAnimatedUi(&u->buildPopup,id,x,y,widthBlocks,force,type,ox,oy);
}

static void OptionsSquareButtons(void *p,int32_t x,int32_t y,
    SquareButtonRecord *buttons,int32_t count)
{ struct WindowsCityUi *u=p; InfoSquareButtonsDraw(&u->infoSquareDrawing,x,y,buttons,count); }
static void OptionsResetClip(void *p) {(void)p;}

static void DrawOptionsWindow(struct WindowsCityUi *u)
{
    const OptionsWindowOperations o={
        .userData=u,.panel=WindowPanel,.label=WindowLabel,.centered=WindowCentered,
        .text=WindowText,.number=WindowNumber,.squareButtons=OptionsSquareButtons,
        .resetClip=OptionsResetClip};
    switch(*u->currentWindow) {
    case WindowDisplayOptions: DisplayOptionsDraw(&u->options,&o); break;
    case WindowGameOptions: GameOptionsDraw(&u->options,&o); break;
    case WindowDifficultyOptions: DifficultyOptionsDraw(&u->options,&o); break;
    case WindowSoundOptions:
        SoundOptionsDraw(&u->options,&o);
        /* 0x00531EF0 draws no arrows; the native foreground case runs
           0x004256A0 over 0x005C8DF8 at the input's own origin. */
        OptionsSquareButtons(u,*u->options.originX+208,
            *u->options.originY+60,u->optionsSoundArrows,8);
        break;
    case WindowSpeedOptions:
        SpeedOptionsDraw(&u->options,&o);
        OptionsSquareButtons(u,*u->options.originX+128,
            *u->options.originY+40,u->optionsSpeedArrows,4);
        break;
    default: break;
    }
}

/* Members without a host owner here stay NULL: display clear 4CF1C0, clip reset 5370D0 and text cursor reset 4CC540. */
int32_t WindowsCityUiBindWindowDraw(WindowsStartupHost *h,
    WindowDrawOperations *o)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||o==NULL) return 0;
    *o=(WindowDrawOperations){.userData=u,.panel=WindowPanel,
        .label=WindowLabel,
        .centered=WindowCentered,.text=WindowText,.number=WindowNumber,
        .border=WindowBorder,.innerPanel=WindowInner,.sprite=Sprite,
        .fillRect=WindowFill,.line=WindowLine,.rect=WindowRect,.greyRect=WindowGreyRect,
        .textRect=WindowTextRect,.centeredRect=WindowCenteredRect,
        .borderRect=WindowBorderRect,.imageButtons=ImageButtons,
        .string=WindowString};
    return 1;
}

/* Children of 0x004E2720. */
static void WarningClear(void *data) /* 0x004E2AB0 */
{
    struct WindowsCityUi *const u=data;
    CityWarningClearAll(&u->warningClear);
}
static uint8_t WarningHint(void *data) /* 0x004E2530 */
{
    const struct WindowsCityUi *const u=data;
    return BriefingSelectTutorialHint(u->warningHint);
}
/* 0x00537000 reads the shared label counters F53F10; ids 9..13 are the
   warning counters F53F34, which the warnings own. */
static void WarningLabel(void *data,int32_t id,int32_t x,int32_t y,
    int32_t width,int32_t force,int32_t type)
{
    struct WindowsCityUi *const u=data;
    if(id>=9&&id<9+CityWarningCount)
        u->labelAnimations[id]=(int32_t)u->warningState[id-9];
    LabelDrawAnimated(&u->buildLabels,id,x,y,width,force,type);
}
/* 0x00536710 over the shared label counters F53F10. */
void WindowsCityUiDrawLargeLabel(WindowsStartupHost *h,int32_t id,
    int32_t x,int32_t y,int32_t widthBlocks,int32_t type)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->buildLabels.panelButtonImages==0) return;
    LargeLabelDrawAnimated(&u->buildLabels,id,x,y,widthBlocks,type);
}
static int32_t WarningClick(void *data,int32_t id) /* 0x00536FD0 */
{
    struct WindowsCityUi *const u=data;
    return LabelAnimationClick(u->labelAnimations,id);
}
static void WarningText(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color) /* 0x004CC720 */
{
    struct WindowsCityUi *const u=data;
    const BitmapTextCenteredNativeContext c={Font(u,id),u->text.drawing,
        u->text.glyphMap,u->text.centerOffset};
    if(c.font!=NULL) BitmapTextDrawCenteredNative(&c,text,x,y,width,id,color);
}

/* Native 0x004E2720, after the top bar and the sidebar of each game frame:
   the current tutorial hint strip, then the five city warnings. */
void WindowsCityUiDrawWarnings(WindowsStartupHost *h,
    struct WindowsSimulation *simulation,const uint8_t *window,
    const BriefingHintContext *hint)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    WindowsCityMessages *const m=simulation!=NULL?
        WindowsSimulationCityMessages(simulation):NULL;
    int32_t *const count=u!=NULL&&u->scene!=NULL?
        MissionSceneWarningCount(u->scene):NULL;
    if(u==NULL||m==NULL||count==NULL||hint==NULL||window==NULL||u->gamePaused==NULL||
       h->nativeForceRefresh==NULL||u->buildLabels.panelButtonImages==0||
       !WindowsCityUiBindWindowDraw(h,&u->warningDrawOps)) {
        if(u!=NULL&&u->warningUnboundLogged==0) {
            u->warningUnboundLogged=1;
            WindowsDiagnosticLog("LostTomb: city warnings 0x004E2720 unbound\n");
        }
        return;
    }
    if(u->warningState==NULL) {
        /* 0x005E44A8: the five warning rows, 25 pixels apart. */
        for(int32_t i=0;i<CityWarningCount;++i) {
            u->warningPositions[i][0]=300;
            u->warningPositions[i][1]=30+25*i;
        }
    }
    u->warningState=m->warningState;
    u->warningHint=hint;
    u->warningClear=(CityWarningClearContext){
        .screenWidth=h->graphics.screenWidth,                  /* 0x00E38DB0 */
        .warningState=(int32_t *)(void *)m->warningState,      /* 0x00F53F34 */
        .warningPositions=&u->warningPositions,                /* 0x005E44A8 */
        .warnings=&m->warningSlots};                            /* 0x00E94E28 */
    u->warningGlobals=(WindowGlobals){
        .fonts=(const int32_t *)(const void *)&h->spriteTags[635].imageIndex}; /* F56F8C */
    u->warningDraw=(WarningDrawLiveState){.warnings=&m->warningSlots,
        .animations=(int32_t *)(void *)m->warningState,.windowId=window,
        .extraOffset=u->gamePaused,.refresh=h->nativeForceRefresh,
        .activeCount=count,
        .clock=(const int32_t *)(const void *)&h->gameInput->mouse.currentTime,
        .warningImage=(const int32_t *)(const void *)&h->spriteTags[403].imageIndex, /* F5684C */
        .window=&u->warningGlobals,.draw=&u->warningDrawOps,.hint=hint->selection,
        .clear=WarningClear,.selectHint=WarningHint,.animated=WarningLabel,
        .click=WarningClick,.rawCentered=WarningText};
    u->warningDrawOps.userData=u;
    WarningDrawLive(&u->warningDraw);
}

static void PopupCatalogCentered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color)
{
    struct WindowsCityUi *const u=p;
    const BitmapFont *const f=Font(u,id);
    if(f==NULL) return;
    WindowsStartupHost *const h=u->host;
    const BitmapTextCenteredNativeContext drawing={f,&h->textInput.drawing,
        u->text.glyphMap,&h->bitmapCenterOffset};
    const BitmapTextCatalogCenteredNativeContext catalog={&h->textSelection,&drawing,
        &h->textSelection.current,h->textInput.drawing.resetFlag};
    BitmapTextDrawCatalogCenteredNative(&catalog,group,entry,x,y,width,id,color);
}
static void PopupCatalogWrapped(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color)
{
    struct WindowsCityUi *const u=p;
    const BitmapFont *const f=Font(u,id);
    if(f==NULL) return;
    BitmapWrappedNativeContext drawing=u->infoWrapped;
    drawing.font=f;
    const BitmapTextCatalogWrappedNativeContext catalog={&u->host->textSelection,
        &drawing,&u->host->textSelection.current};
    BitmapTextDrawCatalogWrappedNative(&catalog,group,entry,x,y,width,id,color);
}
static int32_t PopupEntryWidth(void *p,int32_t group,int32_t entry,int32_t id)
{
    struct WindowsCityUi *const u=p;
    const BitmapFont *const f=Font(u,id);
    if(f==NULL) return 0;
    return BitmapTextEntryWidthNative(f,&u->host->textSelection,group,entry,
        u->text.glyphMap,&u->host->bitmapCurrentGlyph);
}
int32_t WindowsCityUiBindPopupMessage(WindowsStartupHost *h,
    PopupMessageOperations *o)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||o==NULL) return 0;
    o->userData=u;o->panel=WindowPanel;o->centered=PopupCatalogCentered;o->wrapped=PopupCatalogWrapped;
    o->textWidth=PopupEntryWidth;o->buttonsDraw=ImageButtons;
    return 1;
}

/* Population-advisor graph leaves 0x00527360/710/8e0 share the city UI's
 * exact primitive, image and bitmap state; their live player/calendar inputs
 * remain owned by the advisor host. */
int32_t WindowsCityUiBindAdvisorGraphs(WindowsStartupHost *h,
    AdvisorGraphsLive *graphs,BitmapTextCenteredNativeContext *number)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||graphs==NULL||number==NULL||graphs->fontId==NULL)
        return 0;
    const BitmapFont *const f=Font(u,*graphs->fontId);
    if(f==NULL) return 0;
    *number=(BitmapTextCenteredNativeContext){f,u->text.drawing,u->text.glyphMap,
        u->text.centerOffset};
    graphs->graphics=&u->graphics;graphs->drawing=u->images;graphs->number=number;
    graphs->scratch=u->text.numberText;graphs->text=&u->text;graphs->font=f;
    return 1;
}

void WindowsCityUiDrawYear(WindowsStartupHost *h,int32_t mode,
    int32_t year,int32_t x,int32_t y,int32_t fontId,uint16_t color)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    const BitmapFont *const f=u!=NULL?Font(u,fontId):NULL;
    if(f==NULL) return;
    BitmapTextDrawYearNative(f,u->text.drawing,u->text.selection,
        u->text.numberText,mode,year,x,y,fontId,color);
}

int32_t WindowsCityUiBindRatingsAdvisor(WindowsStartupHost *h,
    RatingsAdvisorLive *ratings,TabStripContext *tabs,
    SpriteColumnContext *columns)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||ratings==NULL||tabs==NULL||columns==NULL||ratings->g==NULL)
        return 0;
    const WindowGlobals *const g=ratings->g;
    *tabs=(TabStripContext){&u->infoLayout,g->focus,g->panelX,g->panelY,
        g->openTicks,g->originX,g->originY};
    *columns=(SpriteColumnContext){u->images,
        (const int32_t *)(const void *)&h->spriteTags[458].imageIndex}; /* F56A04 */
    ratings->tabs=tabs;ratings->columns=columns;
    return 1;
}

/* Native 0x004CCC30 (number, then the singular/plural entry; suffix 7027D4 ""). */
void WindowsCityUiDrawAmount(WindowsStartupHost *h,int32_t group,
    int32_t entry,int32_t value,int32_t x,int32_t y,int32_t fontId,uint16_t color)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    const BitmapFont *const f=u!=NULL?Font(u,fontId):NULL;
    if(f==NULL) return;
    InfoTextDrawAmount(&u->text,f,"",group,entry,value,x,y,fontId,color);
}
/* World map drawing services over the city UI's primitive and text owners. */
void WindowsCityUiDrawInsetRect(WindowsStartupHost *h,int32_t x,int32_t y,
    int32_t width,int32_t height) /* 0x004CD890 */
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u!=NULL) GraphicsDrawInsetRect(Target(u),x,y,width,height);
}
void WindowsCityUiDashBlink(WindowsStartupHost *h) /* 0x004CD810 */
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u!=NULL) GraphicsDashBlink(Target(u));
}
void WindowsCityUiDrawDashedRect(WindowsStartupHost *h,int32_t x,int32_t y,
    int32_t width,int32_t height) /* 0x004CD710 */
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u!=NULL) GraphicsDrawDashedRect(Target(u),x,y,width,height);
}
int32_t WindowsCityUiEntryWidth(WindowsStartupHost *h,int32_t group,
    int32_t entry,int32_t fontId) /* 0x004CC6C0 */
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    return u!=NULL?PopupEntryWidth(u,group,entry,fontId):0;
}
static const BitmapFont *CoverageFont(void *data,int32_t id)
{return Font(data,id);}
/* Fill the city UI owners of CoverageAdvisorLive (0x00528360/0x00528950):
   rect 0x004CD680, panel 0x00536820, image 0x0053E590, text, layout and wrapped text. */
int32_t WindowsCityUiBindCoverageAdvisor(WindowsStartupHost *h,
    CoverageAdvisorLive *c)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||c==NULL||c->smallFont==NULL) return 0;
    u->coverageNumber=(BitmapTextCenteredNativeContext){Font(u,*c->smallFont),
        u->text.drawing,u->text.glyphMap,u->text.centerOffset};
    if(u->coverageNumber.font==NULL) return 0;
    c->scratchText=u->text.numberText;c->graphics=&u->graphics;c->images=u->images;
    c->panel=&u->infoOuter;c->text=&u->text;c->layout=&u->infoLayout;
    c->number=&u->coverageNumber;c->wrapped=&u->infoCatalog;
    c->fontById=CoverageFont;c->user=u;
    return 1;
}
/* Native 0x00536BA0 (strip of group F56844 pieces) over the same tile cells as the
   panel and border leaves (D3B5E0/DC = clip draw x/y, D3B5C0 = current image). */
void WindowsCityUiDrawStrip(WindowsStartupHost *h,int32_t x,int32_t y,
    int32_t count)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL) return;
    const StripDrawBindings b={u->images,&u->images->clip->drawX,
        &u->images->clip->drawY,(int32_t *)(void *)&h->bitmapCurrentGlyph,
        (const int32_t *)(const void *)&h->spriteTags[402].imageIndex};
    UiDrawHorizontalStrip(&b,x,y,count);
}
/* Native 0x004CCE90 (number centered in width). */
void WindowsCityUiDrawNumberCentered(WindowsStartupHost *h,int32_t value,
    char prefix,const char *suffix,int32_t x,int32_t y,int32_t width,int32_t fontId,
    uint16_t color)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    const BitmapFont *const f=u!=NULL?Font(u,fontId):NULL;
    if(f==NULL) return;
    const BitmapTextCenteredNativeContext c={f,u->text.drawing,u->text.glyphMap,
        u->text.centerOffset};
    BitmapTextDrawNumberCenteredNative(&c,u->text.numberText,value,prefix,suffix,
        x,y,width,fontId,color);
}
/* Native 0x004D6160 (wrapped language text) over the info layout owners. */
void WindowsCityUiDrawMultiline(WindowsStartupHost *h,int32_t group,
    int32_t entry,int32_t x,int32_t y,int32_t width,int32_t fontId,uint16_t color,
    int32_t ox,int32_t oy)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    const BitmapFont *const f=u!=NULL?Font(u,fontId):NULL;
    if(f==NULL) return;
    InfoUiDrawMultiline(&u->infoLayout,&u->infoCatalog,f,group,entry,x,y,width,
        fontId,color,ox,oy);
}
/* Window 0x26 background 0x00525B90 over the city UI's panel and text owners. */
void WindowsCityUiDrawTradeRouteOpened(WindowsStartupHost *h,
    const EmpireCityRecord *cities,const int32_t *cityIndex)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||cities==NULL||cityIndex==NULL) return;
    const int32_t *const groups=(const int32_t *)(const void *)&h->spriteTags[0].imageIndex;
    const int32_t *const normal=groups+ImageGroupFontBlack*2;
    const int32_t *const title=groups+ImageGroupFontTitle*2;
    const BitmapFont *const normalView=Font(u,*normal),*const titleView=Font(u,*title);
    if(normalView==NULL||titleView==NULL) return;
    const LiveMenuPanels c={&h->graphics.uiOriginX,&h->graphics.uiOriginY,
        normal,title,normalView,titleView,&u->infoOuter,&u->text,&u->infoLayout,
        &u->infoCatalog};
    UiTradeRoutePanelDraw(&c,cities,cityIndex);
}

void WindowsCityUiBindEditorRoute(WindowsStartupHost *h,
    const EditorCityRouteLiveContext *route)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u!=NULL) u->editorRoute=route;
}
void WindowsCityUiBindEmpireLoad(WindowsStartupHost *h,
    void (*load)(void *owner,int32_t slot),void *owner)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u!=NULL) {u->editorNumeric.confirmEmpireCity=load;u->editorNumeric.userData=owner;}
}
void WindowsCityUiBindEditorPopup(WindowsStartupHost *h,
    void (*open)(void *owner,int32_t message),void *owner)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u!=NULL) {u->editorPopup=open;u->editorPopupOwner=owner;}
}
void WindowsCityUiBindInfoDialogs(WindowsStartupHost *h,
    PopupWindowState *popup,const MessageDialogLiveCloseContext *dialogClose,
    const CityMessageQueueContext *messages,int32_t *panelX,int32_t *panelY)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL) return;
    if(messages!=NULL&&messages->dialog!=NULL&&u->info.currentWindow!=NULL&&
       u->info.redrawRequested!=NULL) {
        u->infoMessageDialog=*messages->dialog;
        u->infoMessageDialog.currentWindowId=u->info.currentWindow;
        u->infoMessageDialog.redrawRequested=u->info.redrawRequested;
        u->infoMessageQueue=*messages;
        u->infoMessageQueue.dialog=&u->infoMessageDialog;
        messages=&u->infoMessageQueue;
    }
    u->infoPopup=popup;u->infoDialogClose=dialogClose;u->infoMessages=messages;
    u->infoActionWorld.popup=popup;u->infoActionWorld.dialogClose=dialogClose;
    u->infoActionWorld.messages=messages;
    u->infoPanelX=panelX;u->infoPanelY=panelY;
    u->infoActionWorld.panelX=(uint32_t *)(void *)panelX;
    u->infoActionWorld.panelY=(uint32_t *)(void *)panelY;
}
void WindowsCityUiBindAdvisorHook(WindowsStartupHost *h,
    void (*openAdvisor)(void *userData),void *userData)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL) return;
    u->menuState.openAdvisor=openAdvisor;
    u->menuState.openAdvisorUser=userData;
}

struct RichTextState *WindowsCityUiRichText(
    WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    return u!=NULL?u->textMetrics:NULL;
}

int16_t *WindowsCityUiImageHeightCell(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    return u!=NULL?&u->menuScratchHeight:NULL;
}

void WindowsCityUiDrawCenteredString(WindowsStartupHost *h,
    const uint8_t *text,int32_t x,int32_t y,int32_t width,int32_t fontId,uint16_t color)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    const BitmapFont *const f=u!=NULL?Font(u,fontId):NULL;
    if(f==NULL||text==NULL) return;
    BitmapTextDrawCentered(f,text,x,y,width,color);
}

/* 0x00536990, the panel interior texture. Native reads its first image from
   0x00F5683C, the outer panel group, which is this context's image base. */
void WindowsCityUiDrawPanelPattern(WindowsStartupHost *h,
    int32_t x,int32_t y,int32_t width,int32_t height)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->infoOuter.drawing==NULL||u->infoOuter.imageBase==NULL) return;
    PanelPatternFillNative(&u->infoOuter,x,y,width,height);
}

/* Live leaves the window 5 controls need: the UI redraw byte 0x00E38DC9, the
   shared image-button draw state and a font by its native id. */
uint8_t *WindowsCityUiRedrawCell(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    return u!=NULL?&u->uiRedraw:NULL;
}
/* 0x007056B8, the hovered image-button id. The city tooltip owns it while a
   game is up; without a city UI the caller keeps its own cell. */
int32_t *WindowsCityUiTooltipFocusCell(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    return u!=NULL?&u->cityTooltip.focusedId:NULL;
}
const CityPendingMessageContext *WindowsCityUiPendingMessages(
    WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    return u!=NULL&&u->pendingMessages.messages!=NULL?&u->pendingMessages:NULL;
}
ImageButtonDrawState *WindowsCityUiImageButtonDraw(
    WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    return u!=NULL?&u->buttonDraw:NULL;
}
const BitmapFont *WindowsCityUiFont(WindowsStartupHost *h,
    int32_t fontId)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    return u!=NULL?Font(u,fontId):NULL;
}

void WindowsCityUiDrawWrappedString(WindowsStartupHost *h,
    const uint8_t *text,int32_t x,int32_t y,int32_t width,int32_t fontId,uint16_t color)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    const BitmapFont *const f=u!=NULL?Font(u,fontId):NULL;
    if(f==NULL||text==NULL) return;
    /* 0x004CD010 advances E20774 by each line it draws; 0x004C5E60 reads it
       to move the body below a wrapped subtitle (About, Help). */
    if(u->infoWrapped.wordMetrics==NULL) {
        BitmapTextDrawWrapped(f,text,x,y,width,color);
        return;
    }
    BitmapWrappedNativeContext drawing=u->infoWrapped;
    drawing.font=f;
    BitmapTextDrawWrappedNative(&drawing,text,x,y,width,fontId,color);
}

void WindowsCityUiBindFileDialogHook(WindowsStartupHost *h,
    void (*openFileDialog)(void *userData,int32_t mode),void *userData)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL) return;
    u->menuState.openFileDialog=openFileDialog;
    u->menuState.openFileDialogUser=userData;
}
void WindowsCityUiBindReplayHook(WindowsStartupHost *h,
    void (*missionReplay)(void *userData),void *userData)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL) return;
    u->menuState.missionReplay=missionReplay;
    u->menuState.missionReplayUser=userData;
}
void WindowsCityUiBindCityRender(WindowsStartupHost *h,
    void (*cityRender)(void *userData),void *userData)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL) return;
    u->cityRender=cityRender;
    u->cityRenderUser=userData;
}
/* Advisor page 6 (background 0x00559E10, foreground 0x0055A0E0). */
static const BitmapFont *ExtensionFont(void *data,int32_t id)
{return Font(data,id);}
int32_t WindowsCityUiBindPanelExtensions(WindowsStartupHost *h,
    PanelExtensions *p,WindowExtensionsLive *c)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||p==NULL||c==NULL) return 0;
    p->layout=&u->infoLayout;p->text=&u->text;p->panel=&u->infoOuter;
    p->wrapped=&u->infoCatalog;p->image=u->images;p->resolveFont=ExtensionFont;
    p->fontContext=u;c->panel=p;c->graphics=&u->graphics;
    return 1;
}
static void ResourceSquareFocus(void *data,int32_t x,int32_t y,
    const SquareButtonRecord *buttons,int32_t count,int32_t first) /* 0x00425E80 */
{
    struct WindowsCityUi *const u=data;
    const MouseUpdateState *const m=&u->host->gameInput->mouse;
    /* E38E2C/E38E28 are shared with the image tooltip; the id cell is 7056B0. */
    ButtonHitState hit={u->cityTooltip.hitMouseX,u->cityTooltip.hitMouseY,
        u->squareFocus};
    SquareButtonsGetFocus(x,y,buttons,count,first,m->logicalX,m->logicalY,&hit);
    u->cityTooltip.hitMouseX=hit.hitMouseX;u->cityTooltip.hitMouseY=hit.hitMouseY;
    u->squareFocus=hit.focusedId;
}
/* 0x0040C760 over the resource list's first visible row of the player. */
static void HostTradeAdvisorScroll(struct WindowsCityUi *u,uint32_t direction)
{
    WindowsStartupHost *const h=u->host;
    if(u->resourceScroll==NULL) return;
    const PlayerListScroll *const r=u->resourceScroll;
    CityRecord *const player=
        r->players+*r->currentPlayer;
    TradeAdvisorScroll(direction,*r->input.count,&player->resourceScroll, /* EA60A4 */
        &h->graphics.redrawRequested);
}
static void ResourceSquareDispatch(void *data,uint32_t token)
{
    struct WindowsCityUi *const u=data;
    WindowsStartupHost *const h=u->host;
    const SquareButtonInputState *const s=&u->resourceSquareInput;
    h->buttonParameter=(int32_t)s->primaryParameter; /* D3B198 */
    if(token!=ActionTradeAdvisorScroll) {
        if(u->squareAction!=NULL) u->squareAction(u->squareActionData,token);
        return;
    }
    HostTradeAdvisorScroll(u,s->primaryParameter);
}
void WindowsCityUiTradeAdvisorScroll(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u!=NULL) HostTradeAdvisorScroll(u,(uint32_t)h->buttonParameter);
}
static int32_t ResourceSquareInputHandled(void *data,int32_t x,int32_t y,
    SquareButtonRecord *buttons,int32_t count) /* 0x00425C40 */
{
    struct WindowsCityUi *const u=data;
    const MouseUpdateState *const m=&u->host->gameInput->mouse;
    SquareButtonInputState *const s=&u->resourceSquareInput;
    s->cursorX=m->logicalX;s->cursorY=m->logicalY;s->currentWindowId=*u->info.currentWindow;
    /* 425C40 reads E38E03 (press) and the E38E02 double-click latch; this host
       window produces no double clicks, so the latch stays clear. */
    s->leftWentDown=m->leftButtonPressed;s->leftClicked=0;
    s->leftDown=m->leftButtonDown;
    if(s->clock==NULL) s->clock=InfoClock;
    s->repeatSchedule=infoRepeatSchedule;s->dispatch=ResourceSquareDispatch;s->userData=u;
    return SquareButtonsHandleMouse(x,y,buttons,count,s);
}
static void ResourceSquareInput(void *data,int32_t x,int32_t y,
    SquareButtonRecord *buttons,int32_t count)
{(void)ResourceSquareInputHandled(data,x,y,buttons,count);}
static void ResourceSquareDraw(void *data,int32_t x,int32_t y,
    const SquareButtonRecord *buttons,int32_t count) /* 0x004256A0 */
{
    struct WindowsCityUi *const u=data;
    InfoSquareButtonsDraw(&u->infoSquareDrawing,x,y,buttons,count);
}
void WindowsCityUiSquareFocus(WindowsStartupHost *h,int32_t x,int32_t y,
    const SquareButtonRecord *buttons,int32_t count,int32_t first)
{
    if(h!=NULL&&h->cityUi!=NULL&&h->gameInput!=NULL)
        ResourceSquareFocus(h->cityUi,x,y,buttons,count,first);
}
const int32_t *WindowsCityUiSquareFocusId(const WindowsStartupHost *h)
{
    return h!=NULL&&h->cityUi!=NULL?&h->cityUi->squareFocus:NULL;
}
int32_t WindowsCityUiSquareInput(WindowsStartupHost *h,int32_t x,int32_t y,
    SquareButtonRecord *buttons,int32_t count,void (*action)(void *,uint32_t),void *userData)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||h->gameInput==NULL) return 0;
    u->squareAction=action;u->squareActionData=userData;
    return ResourceSquareInputHandled(u,x,y,buttons,count);
}
SquareButtonRecord *WindowsCityUiTaxArrows(WindowsStartupHost *h)
{
    return h!=NULL&&h->cityUi!=NULL?h->cityUi->infoTaxArrows:NULL;
}
void WindowsCityUiSquareDraw(WindowsStartupHost *h,int32_t x,int32_t y,
    const SquareButtonRecord *buttons,int32_t count)
{
    if(h!=NULL&&h->cityUi!=NULL) ResourceSquareDraw(h->cityUi,x,y,buttons,count);
}
/* 0x00426450 then 0x004D6740 over the shared focus and layout cells. */
void WindowsCityUiTwoButtonFocus(WindowsStartupHost *h,const int32_t *focus,
    int32_t *previousFocus,const int32_t *panelX,const int32_t *panelY) /* 0x005271F0 */
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL) return;
    const LiveTwoButtonFocus c={focus,previousFocus,panelX,panelY,
        &h->graphics.uiOriginX,&h->graphics.uiOriginY,&u->infoLayout};
    UiTwoButtonFocusRefresh(&c);
}
WindowsMenuRestartCells *WindowsCityUiRestartCells(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    return u!=NULL?&u->menuState.restartCells:NULL;
}
int32_t WindowsCityUiGenericFocus(WindowsStartupHost *h,int32_t x,int32_t y,
    GenericButton *buttons,int32_t count,uint8_t windowKey)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||h->gameInput==NULL) return 0;
    const MouseUpdateState *const m=&h->gameInput->mouse;
    const int32_t hit=GenericButtonsGetFocus(x,y,buttons,count,
        m->logicalX,m->logicalY,&u->infoGenericFocus);
    u->infoButtonLayout.windowKey=windowKey;
    u->infoButtonLayout.windowSevenLayoutBase=u->windowSevenKey;
    u->infoButtonLayout.highlightMode=u->highlight.editMode;
    return UiLayoutButtons(&u->infoButtonLayout,&u->infoButtonLayoutOperations,
        x,y,buttons,count,hit);
}
/* ---- Mouse help -------------------------------------------------------- */
void WindowsCityUiTooltipInputPrefix(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||h->gameInput==NULL) return;
    u->cityTooltip.focusedId=0;u->squareFocus=0; /* 7056B8, 7056B0 */
    u->cityTooltip.hitMouseX=h->gameInput->mouse.logicalX; /* E38E2C */
    u->cityTooltip.hitMouseY=h->gameInput->mouse.logicalY; /* E38E28 */
}
void WindowsCityUiImageTooltip(WindowsStartupHost *h,int32_t x,int32_t y,
    const ImageButtonRecord *buttons,int32_t count,int32_t first)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||h->gameInput==NULL) return;
    ImageButtonsSetTooltip(x,y,buttons,count,first,h->gameInput->mouse.logicalX,
        h->gameInput->mouse.logicalY,&u->cityTooltip); /* 0x00425BC0 */
}
static int32_t TipEmpireResource(void *data,uint8_t *bought) /* 0x004C9340 */
{
    const WindowsTooltipOwner *const o=data;
    return o->trade!=NULL?EmpireTradeTooltipResource(o->trade,bought):0;
}
static int32_t TipNoResource(void *data,uint8_t *bought) {(void)data;(void)bought;return 0;}
static int32_t TipNoBriefing(void *data) {(void)data;return 0;}
/* The overlay help callbacks over the owner's buildings and the shared text. */
typedef struct TipOverlayUser { WindowsStartupHost *h; const WindowsTooltipOwner *o; } TipOverlayUser;
static void TipGoods(void *data,int32_t building,int32_t resource,int32_t index,int32_t *len) /* 0x004CA3D0 */
{
    const TipOverlayUser *const t=data;struct WindowsCityUi *const u=t->h->cityUi;
    ResourceQuantityLive q={t->o->buildings,u->tipIntegerText,u->tipComposed,&t->h->textSelection};
    UiResourceQuantityText(&q,building,resource,index,len);
}
static void TipDisease(void *data,int32_t building) /* 0x004CA6D0 */
{
    const TipOverlayUser *const t=data;
    const BuildingCaptionBindings c={t->o->buildings,&t->h->textSelection};
    BuildingSelectValueCaption(&c,building);
}
static void TipMalaria(void *data,int32_t building) /* 0x004CA600 */
{
    const TipOverlayUser *const t=data;
    const BuildingCaptionBindings c={t->o->buildings,&t->h->textSelection};
    BuildingSelectPercentageCaption(&c,building);
}
static uint8_t TipProblems(void *data,int32_t building) /* 0x004CA770 */
{
    const TipOverlayUser *const t=data;
    const BuildingWarningContext c={t->o->buildings,&t->h->textSelection,t->h->cityUi->tipComposed};
    return (uint8_t)BuildingWarningLive(&c,building);
}
void WindowsCityUiTooltipFrame(WindowsStartupHost *h,
    const WindowsTooltipOwner *o)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||h->gameInput==NULL||o==NULL||u->currentWindow==NULL||u->textMetrics==NULL)
        return;
    MouseUpdateState *const m=&h->gameInput->mouse;
    int32_t *const zero=&u->tipZeroCell;
    static const uint16_t noGods[5]={0};
    /* The 0x004D8310 input prefix copies the cursor to E38E2C/E38E28 in every
       window before this draw; not every host window runs that prefix. */
    u->cityTooltip.hitMouseX=m->logicalX;u->cityTooltip.hitMouseY=m->logicalY;
    *zero=0;
    /* The hover reads only the cells of the current window. The building info
       (window 9) reads the panel's own focus cells 7056C8/7056B8 and its
       kind EADD50 and building EADD6C. */
    const int info=*u->currentWindow==WindowBuildingInfo;
    if(info&&(u->info.window==NULL||u->info.focusPrimary==NULL||
        u->info.focusBuilding==NULL||o->buildings==NULL)) return;
    if(*u->currentWindow==WindowCity&&(o->hoverTile==NULL||o->overlay==NULL||
        o->walkerGrid==NULL||o->buildingGrid==NULL||o->terrainGrid==NULL||
        o->walkers==NULL||o->buildings==NULL)) return;
    TooltipHoverLive hover={.redraw=&h->graphics.redrawRequested,
        .window=u->currentWindow,.mode=&h->settings.tooltips,
        .clockMs=(int32_t *)(void *)&m->currentTime,.lastMs=&u->tipLastMs,
        .textId=&u->tipText,.panelKind=&u->tipKind,.panelWindow=&u->tipWindow,
        .panelX=&u->tipX,.panelY=&u->tipY,.panelAux=&u->tipAux,
        .panelReset=&u->tipReset,.anchorX=&u->tipAnchorX,.anchorY=&u->tipAnchorY,
        .anchorAux=&u->tipAnchorAux,
        .focus=info?u->info.focusPrimary:o->focus!=NULL?o->focus:zero,
        .imageFocus=info?u->info.focusBuilding:&u->cityTooltip.focusedId,
        .arrowFocus=&u->squareFocus,
        .submenuFocus=(const int32_t *)(const void *)&u->rotateSelectedMode, /* 705698 */
        .navigationHover=&u->navigationHover,.menuFocus=&u->menuFocus,.topInfoFocus=&u->topInfoFocus,
        .floodSuppressed=o->editorActive!=NULL?o->editorActive:zero,
        .floodFocusAvailable=o->editorPreview!=NULL?o->editorPreview:zero,
        .cityPanelMode=&u->collapsed, /* F53F78 */
        .scenarioMode=o->scenarioMode!=NULL?o->scenarioMode:zero,
        .hoverTile=o->hoverTile!=NULL?o->hoverTile:zero,
        .overlay=o->overlay!=NULL?o->overlay:zero,.walkerGrid=o->walkerGrid,
        .buildingGrid=o->buildingGrid,.terrainGrid=o->terrainGrid,.walkers=o->walkers,
        .buildings=o->buildings,
        .advisor=o->advisor!=NULL?o->advisor:zero,
        .currentPlayer=o->currentPlayer!=NULL?o->currentPlayer:zero,
        .players=o->players,.festivalCounts=o->gods!=NULL?o->gods:noGods,
        .buildingInfoKind=info?&u->info.window->mode:zero,
        .buildingInfoId=info?&u->info.window->buildingId:zero,
        .buildingButtonText=tooltipBuildingButtonText,.messageFirst=zero,
        .messageSelected=zero,.messageCount=zero,.menuRecordId=zero,
        .empireResource=o->trade!=NULL?TipEmpireResource:TipNoResource,
        .editorResource=TipNoResource,.briefingResource=TipNoBriefing,
        .user=(void *)(uintptr_t)o};
    (void)TooltipHandleHoverLive(&hover); /* 0x004C8750 */
    /* 0x004C9750 acts on window 1 only; it reads the cells only there. */
    if(*u->currentWindow==WindowCity&&o->fertility!=NULL&&o->desirability!=NULL&&o->supply!=NULL) {
        TipOverlayUser user={h,o};
        const TooltipOverlayLive overlay={.mode=&h->settings.tooltips,
            .suppressFlood=o->editorActive,.selectedTile=o->hoverTile,.overlay=o->overlay,
            .rightDown=&m->rightButtonDown,.window=u->currentWindow,.terrain=o->terrainGrid,
            .buildingGrid=o->buildingGrid,.buildings=o->buildings,
            .rules=tooltipOverlayRules,.fertility=o->fertility,
            .desirability=o->desirability,.houseModels=h->houseModels,.supply=o->supply,
            .cities=o->supply->cities,.limits=o->supply->routeLimits,.players=o->players,
            .currentPlayer=o->currentPlayer!=NULL?o->currentPlayer:zero,
            .selection=&h->textSelection,.integerText=u->tipIntegerText,
            .composed=u->tipComposed,.anchorX=&u->tipAnchorX,.anchorY=&u->tipAnchorY,
            .anchorAux=&u->tipAnchorAux,.panelX=&u->tipX,.panelY=&u->tipY,
            .panelAux=&u->tipAux,.panelReset=&u->tipReset,.panelTile=&u->tipTile,
            .panelWindow=&u->tipWindow,.textId=&u->tipText,.panelKind=&u->tipKind,
            .redraw=&h->graphics.redrawRequested,.userData=&user,.goods=TipGoods,
            .disease=TipDisease,.malaria=TipMalaria,.problems=TipProblems};
        (void)TooltipHandleOverlayLive(&overlay); /* 0x004C9750 */
    }
    if(u->tipText!=0) {
        const uint32_t smallFont=h->spriteTags[634].imageIndex; /* F56F84 */
        RichTextOperations richOps;
        WindowsStartupHostRichTextOperations(h,u->textMetrics,&richOps);
        /* 0x004CAF10 and the panels draw with the small font F56F84 through the
           shared text cursor; without that font the box cannot be drawn. */
        const BitmapFont *const tipFont=Font(u,(int32_t)smallFont);
        if(tipFont==NULL||u->text.drawing==NULL) return;
        const TooltipGoodsDrawing drawing={.graphics=Target(u),
            .font=tipFont,.textState=u->text.drawing,
            .textSelection=&h->textSelection,
            .pixelMode=(const int32_t *)(const void *)&h->spritePixels.pixelMode,
            .mouseX=&m->logicalX,.mouseY=&m->logicalY,.boxX=&u->tipBoxX,
            .boxY=&u->tipBoxY,.boxWidth=&u->tipBoxWidth,.boxHeight=&u->tipBoxHeight,
            .drawColor=&u->tipColor,
            .fontId=(const int32_t *)(const void *)&smallFont}; /* 0x004CAF10 reads F56F84 */
        const ComposedTooltipContext composed={&drawing,u->textMetrics,&richOps,
            (const uint8_t *)u->tipComposed};
        ActiveTooltipLive active={.drawing=&drawing,.rich=u->textMetrics,
            .composed=&composed,
            .richOps=&richOps,.trade=o->trade,
            .hitObjects=(const EmpireObjectRecord *)o->empireObjects,
            .resourceText=empireLuxuryGoodsText,.kind=&u->tipKind,
            .textId=&u->tipText,.selectedObject=o->selectedObject!=NULL?o->selectedObject:zero,
            .editorObject=o->editorObject!=NULL?o->editorObject:zero,
            .soldRows=o->editorSoldRows,.tradeRows=o->editorTradeRows,
            .smallFont=&smallFont,.window=u->currentWindow,
            .originX=o->originX!=NULL?o->originX:zero,.originY=o->originY!=NULL?o->originY:zero,
            .empireMode=o->advisor!=NULL?o->advisor:zero,
            .hitMouseX=&u->cityTooltip.hitMouseX,.hitMouseY=&u->cityTooltip.hitMouseY};
        /* Panel 2 (0x004CB0B0): the current player's record 0x00EA1870 + 0x49D8 *
           [0x00EAAC28], unemployment +0x2BFC, ratings +0x42CC..+0x42D8, tax +0x8. */
        static const CityRecord noCityRecord={0};
        const SenateTooltipContext senate={.drawing=&drawing,
            .players=o->players!=NULL&&o->currentPlayer!=NULL?o->players:&noCityRecord,
            .playerIndex=o->players!=NULL&&o->currentPlayer!=NULL?o->currentPlayer:zero,
            .numberScratch=u->tipIntegerText,
            .percentSuffix="%",.emptySuffix=" "}; /* 0x005E03FC, 0x0057C048 */
        active.senate=&senate;
        /* Panel 4 (0x004CA9A0): the walkers on the hover tile 0x00BCA2C4. */
        const WalkerGoodsTooltipContext walkerGoods={.drawing=&drawing,
            .tileWalkerIds=o->walkerGrid,.selectedTile=o->hoverTile!=NULL?o->hoverTile:zero,
            .walkers=o->walkers};
        active.walker=&walkerGoods;
        /* Panel 3 (0x004CB300): the advisors' luxury goods, comma 0x005E0400. */
        const LuxuryGoodsTooltipContext luxury={.drawing=&drawing,
            .luxuryGoods=o->luxury,.commaText=(const uint8_t *)","};
        active.luxury=&luxury;
        if((u->tipKind!=3||o->luxury!=NULL)&&(u->tipKind!=4||o->walkerGrid!=NULL&&o->walkers!=NULL))
            TooltipDrawActiveLive(&active); /* 0x004CABD0 */
        /* Kind 0x23 also calls 0x00405F80, which no hover case here produces. */
        const PendingUiState commit={&u->tipText,&u->tipAux,&u->tipX,&u->tipY,
            &u->tipAnchorAux,&u->tipAnchorX,&u->tipAnchorY,&h->graphics.redrawRequested};
        (void)PendingUiStateCommit(&commit); /* 0x004CA930 */
    }
}
/* ---- Option windows 0x56 (game), 0x0b (sound) and 0x0c (speed) -----------
   Native 0x004D8310 input, as translated in game/ui/InputDispatchPartial.c:
   window 0x56 is its generic branch {0x56, 14 rows, right byte 0x00E38DF8,
   back to window 1}; 0x0b and 0x0c close on the same byte and, when no
   generic row was activated, run the arrow squares at origin + (208, 60) and
   origin + (128, 40).  The rows and arrows below are the pinned tables; every
   native left callback is replaced by the C owner of that address, and the
   right callback 0x0051F780 is the proven empty native RET. */
static void OptionsNoop(void *data) /* 0x0051F780 */
{(void)data;}
static void OptionsInvoke(void *data,uint32_t token,uint32_t parameter)
{
    struct WindowsCityUi *const u=data;
    (void)WindowsMenuStateInvokeOption(&u->menuState,token,parameter,
        u->editorFlag!=NULL?(uint32_t)*u->editorFlag:0u); /* 605A3C */
}
static void OptionsRowInvoke(void *data,uint32_t token)
{
    struct WindowsCityUi *const u=data;
    /* 0x004261D0 selected the row and published its parameter. */
    OptionsInvoke(u,token,(uint32_t)u->optionsInput.selectedPrimaryParameter);
}
static void OptionsRowOptionToggle(void *data) /* 0x00402CC0 */
{OptionsRowInvoke(data,ActionSettingsOptionToggle);}
static void OptionsRowAccept(void *data) /* 0x004EA760 */
{OptionsRowInvoke(data,ActionSettingsReturnToCity);}
static void OptionsRowSoundToggle(void *data) /* 0x00403060 */
{OptionsRowInvoke(data,ActionSettingsSoundToggle);}
static void OptionsRowSoundCancel(void *data) /* 0x00402F70 */
{OptionsRowInvoke(data,ActionSettingsSoundCancel);}
static void OptionsRowSpeedCancel(void *data) /* 0x004032F0 */
{OptionsRowInvoke(data,ActionSettingsSpeedCancel);}
static void OptionsRowFullscreen(void *data) /* 0x00402C10 */
{OptionsRowInvoke(data,ActionSettingsFullscreen);}
static void OptionsRowDisplayMode(void *data) /* 0x00402C40 */
{OptionsRowInvoke(data,ActionSettingsDisplayMode);}
/* The Difficulty window's arrows run 0x00402E50 on the city scene. */
static void OptionsDifficultyAction(void *data,uint32_t token)
{
    struct WindowsCityUi *const u=data;
    if(token!=ActionAdjustDifficulty||u->scene==NULL) return;
    WindowsAdjustDifficulty(u->host,u->scene,*u->currentWindow,
        (uint32_t)u->host->buttonParameter);
}
static void OptionsSquareAction(void *data,uint32_t token)
{
    struct WindowsCityUi *const u=data;
    /* ResourceSquareDispatch already wrote the record's parameter to the
       host's 0x00D3B198 cell. */
    OptionsInvoke(u,token,(uint32_t)u->host->buttonParameter);
}
static void OptionsRow(GenericButton *b,int16_t left,int16_t top,
    int16_t right,int16_t bottom,GenericButtonAction action,int32_t parameter)
{
    *b=(GenericButton){.bounds={left,top,right,bottom},.leftAction=action,.rightAction=OptionsNoop,.activated=0,
        .trigger=GenericButtonTriggerPress,.primaryParameter=parameter,.secondaryParameter=0};
}
static void OptionsTablesInitialize(struct WindowsCityUi *u)
{
    /* 0x005C2EB0: twelve rows at y 116 + 24*i, row 13 at 428 and the accept
       row at 452; each is 144..336 wide with parameter i + 1. */
    for(int32_t i=0;i<12;++i)
        OptionsRow(&u->optionsGameButtons[i],144,(int16_t)(116+i*24),336,
            (int16_t)(136+i*24),OptionsRowOptionToggle,i+1);
    OptionsRow(&u->optionsGameButtons[12],144,428,336,448,
        OptionsRowOptionToggle,13);
    OptionsRow(&u->optionsGameButtons[13],144,452,336,472,OptionsRowAccept,14);
    /* 0x005C3070: four channel rows at y 162 + 30*i, accept, then cancel. */
    for(int32_t i=0;i<4;++i)
        OptionsRow(&u->optionsSoundButtons[i],64,(int16_t)(162+i*30),288,
            (int16_t)(182+i*30),OptionsRowSoundToggle,i+1);
    OptionsRow(&u->optionsSoundButtons[4],144,296,336,316,OptionsRowAccept,1);
    OptionsRow(&u->optionsSoundButtons[5],144,326,336,346,
        OptionsRowSoundCancel,1);
    /* 0x005C3038 */
    OptionsRow(&u->optionsSpeedButtons[0],144,232,336,252,OptionsRowAccept,1);
    OptionsRow(&u->optionsSpeedButtons[1],144,262,336,282,
        OptionsRowSpeedCancel,1);
    /* 0x005C2E20: fullscreen, the three display modes, then accept. */
    OptionsRow(&u->optionsDisplayButtons[0],144,136,336,156,OptionsRowFullscreen,1);
    for(int32_t i=1;i<4;++i)
        OptionsRow(&u->optionsDisplayButtons[i],144,(int16_t)(136+i*24),336,
            (int16_t)(156+i*24),OptionsRowDisplayMode,i);
    OptionsRow(&u->optionsDisplayButtons[4],144,232,336,252,OptionsRowAccept,1);
    /* 0x005C8DF8: per value the down arrow (image 18, parameter 1) at x 112
       and the up arrow (image 16, parameter 0) at x 136. */
    static const uint32_t soundTokens[4]={ActionSettingsMusicVolume,ActionSettingsSpeechVolume,ActionSettingsEffectsVolume,
        ActionSettingsCityVolume};
    for(int32_t i=0;i<4;++i) {
        const int16_t y=(int16_t)(100+i*30);
        const SquareButtonRecord down={112,y,18,24,soundTokens[i],0,0,0,4,1,0};
        const SquareButtonRecord up={136,y,16,24,soundTokens[i],0,0,0,4,0,0};
        u->optionsSoundArrows[i*2]=down;
        u->optionsSoundArrows[i*2+1]=up;
    }
    /* 0x005C8D98 */
    const SquareButtonRecord speed[4]={
        {112,100,18,24,ActionSettingsGameSpeed,0,0,0,4,1,0},
        {136,100,16,24,ActionSettingsGameSpeed,0,0,0,4,0,0},
        {112,136,18,24,ActionSettingsScrollSpeed,0,0,0,4,1,0},
        {136,136,16,24,ActionSettingsScrollSpeed,0,0,0,4,0,0}};
    memcpy(u->optionsSpeedArrows,speed,sizeof(speed));
    /* 0x005C8EE8, drawn by 0x00531BE0 and read by the window's input at
       origin + (0x120, 0x70). */
    const SquareButtonRecord difficulty[2]={
        {0,54,16,24,ActionAdjustDifficulty,0,0,0,4,0,0},
        {24,54,18,24,ActionAdjustDifficulty,0,0,0,4,1,0}};
    memcpy(u->optionsDifficultyArrows,difficulty,sizeof(difficulty));
}
int32_t WindowsCityUiOwnsOptionWindow(uint8_t w)
{
    return w==WindowDisplayOptions||w==WindowGameOptions||
        w==WindowDifficultyOptions||w==WindowSoundOptions||w==WindowSpeedOptions;
}
int32_t WindowsCityUiOptionsInput(WindowsStartupHost *h,
    int32_t mouseX,int32_t mouseY)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||h->gameInput==NULL||u->currentWindow==NULL) return 0;
    const uint8_t w=*u->currentWindow;
    GenericButton *rows;int32_t count;
    if(w==WindowDisplayOptions) {rows=u->optionsDisplayButtons;count=5;}
    else if(w==WindowGameOptions) {rows=u->optionsGameButtons;count=14;}
    else if(w==WindowSoundOptions) {rows=u->optionsSoundButtons;count=6;}
    else if(w==WindowSpeedOptions) {rows=u->optionsSpeedButtons;count=2;}
    else if(w==WindowDifficultyOptions) {rows=NULL;count=0;}
    else return 0;
    const MouseUpdateState *const m=&h->gameInput->mouse;
    if(m->rightButtonReleased!=0) { /* E38DF8 */
        *u->currentWindow=WindowCity;
        /* The host keeps a second copy of the native window byte. */
        h->currentWindowId=WindowCity;
        h->graphics.redrawRequested=1;
        /* 0x004D8FC9: closing the Difficulty window caps the player's
           difficulty at the selected one (0x00E39080). */
        if(w==WindowDifficultyOptions&&u->scene!=NULL) {
            const SavedSceneStorage *s=MissionSceneStorage(u->scene);
            CityRecord *p=&s->view.players[*s->view.currentPlayer];
            if(p->difficulty>h->settings.difficulty) p->difficulty=h->settings.difficulty;
        }
        return 1;
    }
    if(w==WindowDifficultyOptions) {
        /* 0x004D9007: only the two arrows, no generic rows. */
        (void)WindowsCityUiSquareInput(h,h->graphics.uiOriginX+0x120,
            h->graphics.uiOriginY+0x70,u->optionsDifficultyArrows,2,
            OptionsDifficultyAction,u);
        return 1;
    }
    /* 0x00426450 then 0x004D6740; the dispatcher stores the layout result in
       0x007056C8, which the option draws read to colour the focused row. */
    u->optionsFocus=WindowsCityUiGenericFocus(h,h->graphics.uiOriginX,
        h->graphics.uiOriginY,rows,count,w);
    u->optionsInput=(GenericButtonInputState){
        .originX=h->graphics.uiOriginX,.originY=h->graphics.uiOriginY,
        .cursorX=mouseX,.cursorY=mouseY,
        .leftDown=m->leftButtonDown,.leftPressed=m->leftButtonPressed,
        .leftReleased=m->leftButtonReleased,.rightDown=m->rightButtonDown,
        .rightPressed=m->rightButtonPressed,
        .rightReleased=m->rightButtonReleased,.actionContext=u};
    const int32_t row=GenericButtonsHandleMouse(&u->optionsInput,rows,count);
    int32_t arrow=0;
    if(row==0&&(w==WindowSoundOptions||w==WindowSpeedOptions))
        arrow=WindowsCityUiSquareInput(h,
            h->graphics.uiOriginX+(w==WindowSoundOptions?208:128),
            h->graphics.uiOriginY+(w==WindowSoundOptions?60:40),
            w==WindowSoundOptions?u->optionsSoundArrows:u->optionsSpeedArrows,
            w==WindowSoundOptions?8:4,OptionsSquareAction,u);
    /* A press inside an option window that reached no control is the symptom
       of a wrong table or origin; report it with the live geometry. */
    if(m->leftButtonPressed!=0&&row==0&&arrow==0) {
        char line[160];
        (void)snprintf(line,sizeof(line),
            "LostTomb: option window %u press at %d,%d hit no control (origin %d,%d)\n",
            (unsigned)w,(int)mouseX,(int)mouseY,(int)h->graphics.uiOriginX,
            (int)h->graphics.uiOriginY);
        WindowsDiagnosticLog(line);
    }
    return 1;
}
/* ---- Editor map dialog (0x00605A38 above 0) ---------------------------- */
static ScenarioMetadata *EditorMetadata(struct WindowsCityUi *u)
{
    /* view.metadata is chunk 75's bytes, the 0x007848D8 metadata. */
    return u->scene!=NULL?MissionSceneStorage(u->scene)->view.metadata:NULL;
}
/* 0x004261D0 stores the row's parameters in D3B198/D3B194 before its action. */
static void EditorDialogSelect(struct WindowsCityUi *u)
{
    u->host->buttonParameter=u->editorDialogInput.selectedPrimaryParameter;
    u->host->buttonSecondaryParameter=u->editorDialogInput.selectedSecondaryParameter;
}
/* The host keeps a second copy of the native window byte E38DDA. */
static void EditorDialogWindowChanged(struct WindowsCityUi *u)
{
    u->host->currentWindowId=*u->currentWindow;
}
static void EditorDialogNavigate(struct WindowsCityUi *u,
    void (*owner)(EditorNavigationState *))
{
    ScenarioMetadata *const m=EditorMetadata(u);
    if(m==NULL) return;
    EditorNavigationState s={.buttonParameter=u->host->buttonParameter,
        .milestones=m->ratingMilestoneYears,.currentScreen=u->currentWindow,
        .redrawRequested=&u->host->graphics.redrawRequested,
        .startYear=&m->startYear,.briefImage=&m->briefImage};
    owner(&s);
    EditorDialogWindowChanged(u);
}
static void EditorDialogSmall(struct WindowsCityUi *u,
    void (*owner)(SmallButtonState *))
{
    SmallButtonState s;
    memset(&s,0,sizeof(s));
    s.currentWindow=*u->currentWindow;
    s.redrawRequested=u->host->graphics.redrawRequested;
    owner(&s);
    *u->currentWindow=s.currentWindow;
    u->host->graphics.redrawRequested=s.redrawRequested;
    EditorDialogWindowChanged(u);
}
/* The modal actions read and write the climate 0x00784CB0, the open-play
   byte 0x00784CBD, the enemy 0x007848FC and the revalidation flag 0x00BCA30C
   through a value copy; the refreshes run on the published values. */
typedef struct EditorModalCall {
    struct WindowsCityUi *u;
    ScenarioMetadata *metadata;
    MapSurfaceContext *surface;
    EditorModalState state;
} EditorModalCall;
static void EditorModalPublish(EditorModalCall *c)
{
    c->metadata->difficultyLevel=c->state.palette;
    c->metadata->openPlay=c->state.optionEnabled;
    c->metadata->enemyKind=c->state.wordChoice;
    if(c->surface->waterRevalidationPending!=NULL)
        *c->surface->waterRevalidationPending=c->state.floodRevalidation;
    c->u->host->graphics.redrawRequested=c->state.redrawRequested;
}
static void EditorModalWater(void *data) /* 0x00486E70 */
{
    EditorModalCall *const c=data;
    EditorModalPublish(c);
    MapRevalidateWaterImages(c->surface);
}
static void EditorModalTiles(void *data) /* 0x004DEA50 */
{
    EditorModalCall *const c=data;
    EditorModalPublish(c);
    MapRefreshAllTiles(c->surface);
}
/* 0x00403C00: the request's word target is the enemy 0x007848FC, which the
   modal state carries as a value copy. */
static void EditorModalSelection(void *data,SelectionPopupRequest request)
{
    EditorModalCall *const c=data;
    if(request.wordDestination==&c->state.wordChoice)
        request.wordDestination=&c->metadata->enemyKind;
    WindowsEditorSelectListOpen(c->u->currentWindow,&request);
    c->u->host->currentWindowId=*c->u->currentWindow;
}
static void EditorDialogModal(struct WindowsCityUi *u,
    void (*owner)(EditorModalState *))
{
    EditorModalCall c={.u=u,.metadata=EditorMetadata(u),
        .surface=u->scene!=NULL?MissionSceneSurface(u->scene):NULL};
    if(c.metadata==NULL||c.surface==NULL) return;
    c.state=(EditorModalState){.wordChoice=c.metadata->enemyKind,
        .palette=c.metadata->difficultyLevel,
        .floodRevalidation=c.surface->waterRevalidationPending!=NULL?
            *c.surface->waterRevalidationPending:0,
        .optionEnabled=c.metadata->openPlay,
        .redrawRequested=u->host->graphics.redrawRequested,
        .openSelection=EditorModalSelection,.revalidateWater=EditorModalWater,
        .refreshTiles=EditorModalTiles,.userData=&c};
    owner(&c.state);
    EditorModalPublish(&c);
}
static void EditorDialogSettings(void *data) /* 0x00409390 */
{struct WindowsCityUi *u=data;EditorDialogSelect(u);EditorDialogNavigate(u,EditorOpenSettings);}
static void EditorDialogClimate(void *data) /* 0x00408BC0 */
{struct WindowsCityUi *u=data;EditorDialogSelect(u);EditorDialogModal(u,EditorCyclePalette);}
static void EditorDialogEvents(void *data) /* 0x00409130 */
{struct WindowsCityUi *u=data;EditorDialogSelect(u);EditorDialogSmall(u,SmallButtonOpenEditorEventList);}
static void EditorDialogEnemy(void *data) /* 0x00408B80 */
{struct WindowsCityUi *u=data;EditorDialogSelect(u);EditorDialogModal(u,EditorOpenWordSelection);}
static void EditorDialogGods(void *data) /* 0x00409140 */
{struct WindowsCityUi *u=data;EditorDialogSelect(u);EditorDialogSmall(u,SmallButtonOpenEditorGods);}
static void EditorDialogBuildings(void *data) /* 0x00408CD0 */
{struct WindowsCityUi *u=data;EditorDialogSelect(u);EditorDialogNavigate(u,EditorOpenAllowedBuildings);}
static void EditorDialogGoals(void *data) /* 0x00408F00 */
{struct WindowsCityUi *u=data;EditorDialogSelect(u);EditorDialogNavigate(u,EditorOpenWinCriteria);}
static void EditorDialogFlood(void *data) /* 0x00408C20 */
{struct WindowsCityUi *u=data;EditorDialogSelect(u);EditorDialogNavigate(u,EditorOpenFlood);}
static void EditorDialogOpenPlay(void *data) /* 0x00408C00 */
{struct WindowsCityUi *u=data;EditorDialogSelect(u);EditorDialogModal(u,EditorToggleOption);}
/* Both arrows of 0x005C8EB8 run 0x00409430; the square input already wrote
   the record's parameter (1 back, 0 forward) to D3B198. */
static void EditorDialogArrow(void *data,uint32_t token)
{
    (void)token;
    EditorDialogNavigate(data,EditorBriefImageCycle);
}
static void EditorDialogTablesInitialize(struct WindowsCityUi *u)
{
    /* 0x005763D8: eight 250 x 30 rows at x 200, y 36 + 40 * i, then the
       open-play row at 5,156..180,186; all release-triggered (3) with the
       empty right action 0x0051F780. Rows 0 and 1 carry parameter 1, the
       others 3. */
    static const GenericButtonAction rows[9]={EditorDialogSettings,
        EditorDialogClimate,EditorDialogEvents,EditorDialogEnemy,EditorDialogGods,
        EditorDialogBuildings,EditorDialogGoals,EditorDialogFlood,EditorDialogOpenPlay};
    for(int32_t i=0;i<9;++i) {
        const MenuRect bounds=i<8?(MenuRect){200,(int16_t)(36+40*i),450,
            (int16_t)(66+40*i)}:(MenuRect){5,156,180,186};
        u->editorDialogButtons[i]=(GenericButton){.bounds=bounds,
            .leftAction=rows[i],.rightAction=OptionsNoop,
            .trigger=GenericButtonTriggerRelease,
            .primaryParameter=i<2?1:3,.secondaryParameter=0};
    }
    u->editorDialogButtons[9]=(GenericButton){.bounds={0,0,26704,29281},
        .leftAction=OptionsNoop,.rightAction=OptionsNoop,.trigger=0};
    /* 0x005C8EB8: images 19 and 21 at 8,344 and 32,344, size 24, trigger 4. */
    u->editorDialogArrows[0]=(SquareButtonRecord){8,344,19,24,ActionEditorBriefImage,0,0,0,4,1u,0u};
    u->editorDialogArrows[1]=(SquareButtonRecord){32,344,21,24,ActionEditorBriefImage,0,0,0,4,0u,0u};
    u->editorDialogReady=1;
}
/* 0x00426450 and 0x004D6740 over the rows at E38DA8 + 12, E38DA4 + 40;
   the result is 0x007056C8. */
static void EditorDialogFocus(struct WindowsCityUi *u,int32_t count)
{
    WindowsStartupHost *const h=u->host;
    if(!u->editorDialogReady) EditorDialogTablesInitialize(u);
    u->editorDialogFocus=WindowsCityUiGenericFocus(h,h->graphics.uiOriginX+12,
        h->graphics.uiOriginY+40,u->editorDialogButtons,count,WindowCity);
}
/* 0x004D87A9..0x004D884C: text field 5, the ten rows, then the arrows. */
static int32_t EditorDialogInput(struct WindowsCityUi *u,int32_t mouseX,int32_t mouseY)
{
    WindowsStartupHost *const h=u->host;
    const MouseUpdateState *const m=&h->gameInput->mouse;
    TextInputActivate(&h->textInput,EditorScenarioNameField); /* 0x004CC500 */
    EditorDialogFocus(u,EditorDialogButtonCount);
    const int32_t x=h->graphics.uiOriginX+12,y=h->graphics.uiOriginY+40;
    u->editorDialogInput=(GenericButtonInputState){.originX=x,.originY=y,
        .cursorX=mouseX,.cursorY=mouseY,
        .leftDown=m->leftButtonDown,.leftPressed=m->leftButtonPressed,
        .leftReleased=m->leftButtonReleased,.rightDown=m->rightButtonDown,
        .rightPressed=m->rightButtonPressed,.rightReleased=m->rightButtonReleased,
        .actionContext=u};
    if(GenericButtonsHandleMouse(&u->editorDialogInput,u->editorDialogButtons,
           EditorDialogButtonCount)!=0) return 1;
    return WindowsCityUiSquareInput(h,x,y,u->editorDialogArrows,2,
        EditorDialogArrow,u)!=0;
}
/* The leaves of 0x004138D0. The layout-aware 0x004D6250/0x004D62F0/
   0x004D63D0/0x004D65B0 take the UI origin, which places them at the plain
   0x004CCB30/0x004CCBB0/0x00536C30/0x00536A30 points. */
static void EditorSettingsInner(void *p,int32_t x,int32_t y,int32_t w,int32_t h)
{
    struct WindowsCityUi *const u=p;
    WindowInner(p,x,y,w,h,u->host->graphics.uiOriginX,u->host->graphics.uiOriginY);
}
static void EditorSettingsCursorReset(void *p) /* 0x004CC540 */
{
    struct WindowsCityUi *const u=p;
    TextCursorReset(&u->host->textInput);
}
static void EditorSettingsRaw(void *p,const char *text,int32_t x,int32_t y,int32_t width,
    int32_t id,uint16_t color) /* 0x004CC720 */
{WarningText(p,(const uint8_t *)text,x,y,width,id,color);}
static void EditorSettingsCursor(void *p,int32_t x,int32_t y,int32_t color) /* 0x00537140 */
{
    struct WindowsCityUi *const u=p;
    WindowsStartupHostDrawTextCaret(u->host,x,y,(uint16_t)color);
}
static void EditorSettingsBorder(void *p,int32_t style,int32_t x,int32_t y,int32_t w,
    int32_t h,uint32_t focused)
{
    struct WindowsCityUi *const u=p;
    WindowBorder(p,style,x,y,w,h,(int32_t)focused,u->host->graphics.uiOriginX,
        u->host->graphics.uiOriginY);
}
static void EditorSettingsCentered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color)
{
    struct WindowsCityUi *const u=p;
    Centered(p,group,entry,x,y,width,id,color,u->host->graphics.uiOriginX,
        u->host->graphics.uiOriginY);
}
static void EditorSettingsText(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t id,uint16_t color)
{
    struct WindowsCityUi *const u=p;
    WindowText(p,group,entry,x,y,id,color,u->host->graphics.uiOriginX,
        u->host->graphics.uiOriginY);
}
static void DrawEditorDialog(struct WindowsCityUi *u)
{
    WindowsStartupHost *const h=u->host;
    ScenarioMetadata *const m=EditorMetadata(u);
    if(m==NULL) return;
    if(!u->editorDialogReady) EditorDialogTablesInitialize(u);
    const ScenarioSettingsState s={&h->graphics.uiOriginX,&h->graphics.uiOriginY,
        m->title,&h->bitmapCenterOffset,&u->editorDialogFocus,
        (const uint32_t *)(const void *)&m->savedDifficulty,&m->openPlay,&m->enemyKind,
        &m->briefImage,
        (const int32_t *)(const void *)&h->spriteTags[BriefImageTag].imageIndex,
        (const int32_t *)(const void *)&h->spriteTags[BriefImageLateTag].imageIndex,
        (const int32_t *)(const void *)&h->spriteTags[NormalFontTag].imageIndex,
        (const int32_t *)(const void *)&h->spriteTags[InputFontTag].imageIndex};
    const ScenarioSettingsOperations o={.userData=u,.panel=WindowPanel,
        .innerPanel=EditorSettingsInner,.cursorReset=EditorSettingsCursorReset,
        .rawCentered=EditorSettingsRaw,.cursor=EditorSettingsCursor,
        .border=EditorSettingsBorder,.centered=EditorSettingsCentered,
        .text=EditorSettingsText,.image=Sprite};
    ScenarioSettingsDraw(&s,&o); /* 0x004138D0 */
    OptionsSquareButtons(u,h->graphics.uiOriginX+12,h->graphics.uiOriginY+40,
        u->editorDialogArrows,2); /* 0x004256A0 over 0x005C8EB8 */
}
/* ---- The select list (windows 0x0F and 0x48) ---------------------------- */
enum { SelectNormalFontTag=635, SelectTitleFontTag=640, SelectSmallFontTag=634,
       SelectTargetByte=1, SelectUseNewMap=2, SelectLargestMapSize=5 };
static void EditorSelectUnbound(struct WindowsCityUi *u,const char *what)
{
    if(u->editorSelectLogged!=0) return;
    u->editorSelectLogged=1;
    char line[128];
    (void)snprintf(line,sizeof(line),"LostTomb: select list choose skips: %s unbound\n",what);
    WindowsDiagnosticLog(line);
}
static int32_t EditorSelectFoodKinds(void *data) /* 0x00443710 */
{
    struct WindowsCityUi *const u=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(u->scene);
    return EmpireCountFoodKinds(
        saved->view.empireObjects);
}
/* 0x004DE430 with, for the editor flag 1, 0x00444B10 and 0x004BB090: the
   custom-scenario host runs the three in that order. */
static void EditorSelectMapReset(void *data,int32_t size)
{
    struct WindowsCityUi *const u=data;
    (void)WindowsEditorNewMap(size,u->host->editorActive==1);
    u->host->graphics.redrawRequested=1;
}
static void EditorSelectRanWithReset(void *data){(void)data;}
static uint8_t EditorResourceAvailable(void *data,int32_t resource); /* 0x00442870 */
static void EditorWarning(void *data,int32_t text); /* 0x005344C0 */
/* The left action 0x00403950 of every list button; 0x004261D0 published the
   button's parameter first. The empire editor's food rows (window 0x48)
   check the food rules against the selected object 0x0077591C. */
static void EditorSelectChoose(void *data)
{
    struct WindowsCityUi *const u=data;
    WindowsStartupHost *const h=u->host;
    WindowsEditorSelectListContext *const l=WindowsEditorSelectList();
    h->buttonParameter=u->editorSelectInput.selectedPrimaryParameter;
    h->buttonSecondaryParameter=u->editorSelectInput.selectedSecondaryParameter;
    if(l->use==SelectUseNewMap&&
       !WindowsEditorNewMapBound()) {
        EditorSelectUnbound(u,"the new map reset 0x004DE430");
        return;
    }
    const SavedSceneStorage *const saved=MissionSceneStorage(u->scene);
    if(saved==NULL) return;
    const EditorSelectChooseState s={.heading=&l->heading,
        .buttonParameter=&h->buttonParameter,.rows=&l->rows,.hasFooter=&l->hasFooter,
        .targetKind=&l->targetKind,.currentWindow=u->currentWindow,
        .selectedObject=&WindowsEditorCells()->empireObject,
        .objects=saved->view.empireObjects,
        .items=l->items,.target8=&l->target8,.target16=&l->target16,.target32=&l->target32,
        .textBase=&l->textBase,.use=&l->use,.newMapSize=&l->newMapSize,
        .editorFlag=(const int32_t *)(const void *)&h->editorActive,
        .previousWindow=&l->previousWindow,
        .windowRefreshInterval=&l->windowRefreshInterval,
        .redraw=&h->graphics.redrawRequested,.onChoose=&l->onChoose};
    const EditorSelectChooseOperations o={.userData=u,
        .countFoodKinds=EditorSelectFoodKinds,.resourceAvailable=EditorResourceAvailable,
        .warning=EditorWarning,.mapReset=EditorSelectMapReset,
        .recordPoolClear=EditorSelectRanWithReset,
        .walkersReset=EditorSelectRanWithReset};
    EditorSelectListChoose(&s,&o);
    h->currentWindowId=*u->currentWindow;
}
static void EditorSelectNone(void *data){(void)data;} /* 0x0051F780 */
/* The draw 0x00530D70's footer leaves: 0x00426450, 0x004D6740, 0x004261D0. */
static int32_t EditorSelectFocusButton(void *p,int32_t x,int32_t y,GenericButton *b,
    int32_t count,int32_t ox,int32_t oy)
{
    struct WindowsCityUi *const u=p;
    const MouseUpdateState *const m=&u->host->gameInput->mouse;
    (void)ox;(void)oy;
    return GenericButtonsGetFocus(x,y,b,count,m->logicalX,m->logicalY,
        &u->infoGenericFocus);
}
static int32_t EditorSelectLayoutButton(void *p,int32_t x,int32_t y,GenericButton *b,
    int32_t count,int32_t hit)
{
    struct WindowsCityUi *const u=p;
    u->infoButtonLayout.windowKey=*u->currentWindow;
    u->infoButtonLayout.windowSevenLayoutBase=u->windowSevenKey;
    u->infoButtonLayout.highlightMode=u->highlight.editMode;
    return UiLayoutButtons(&u->infoButtonLayout,&u->infoButtonLayoutOperations,
        x,y,b,count,hit);
}
static GenericButtonInputState EditorSelectMouse(struct WindowsCityUi *u,
    int32_t x,int32_t y)
{
    const MouseUpdateState *const m=&u->host->gameInput->mouse;
    return (GenericButtonInputState){.originX=x,.originY=y,
        .cursorX=m->logicalX,.cursorY=m->logicalY,
        .leftDown=m->leftButtonDown,.leftPressed=m->leftButtonPressed,
        .leftReleased=m->leftButtonReleased,.rightDown=m->rightButtonDown,
        .rightPressed=m->rightButtonPressed,.rightReleased=m->rightButtonReleased,
        .actionContext=u};
}
static int32_t EditorSelectHandleButton(void *p,int32_t x,int32_t y,GenericButton *b,
    int32_t count)
{
    struct WindowsCityUi *const u=p;
    GenericButtonInputState input=EditorSelectMouse(u,x,y);
    return GenericButtonsHandleMouse(&input,b,count);
}
/* 0x00530D70 at the list's 0x00605954/0x0060594C, split at 0x00605950. */
static void DrawEditorSelectList(struct WindowsCityUi *u)
{
    WindowsStartupHost *const h=u->host;
    WindowsEditorSelectListContext *const l=WindowsEditorSelectList();
    const SavedSceneStorage *const saved=MissionSceneStorage(u->scene);
    if(saved==NULL) return;
    const SelectionListLive c={
        .draw={.originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,
            .focus=&u->editorSelectFocus,
            .normalFont=(const int32_t *)(const void *)&h->spriteTags[SelectNormalFontTag].imageIndex,
            .titleFont=(const int32_t *)(const void *)&h->spriteTags[SelectTitleFontTag].imageIndex,
            .smallFont=(const int32_t *)(const void *)&h->spriteTags[SelectSmallFontTag].imageIndex,
            .user=u,.panel=WindowPanel,.language=WindowText,.centered=WindowCentered},
        .count=&l->count,.columns=&l->columns,.hasFooter=&l->hasFooter,
        .footerEntry=&l->footerEntry,.group=&l->languageGroup,.baseEntry=&l->textBase,
        .specialMode=(const int32_t *)(const void *)&h->editorActive,
        .empireIndex=&WindowsEditorCells()->empireObject,
        .suppressHighlight=&l->heading,.entries=l->items,
        .entryButtons=l->buttons.generic,.footerButton=&u->editorSelectFooter,
        .empireObjects=saved->view.empireObjects,
        .specialEntries=(const int32_t (*)[2])(const void *)empireLuxuryGoodsText,
        .focusButton=EditorSelectFocusButton,.layoutButton=EditorSelectLayoutButton,
        .handleButton=EditorSelectHandleButton,.border=WindowBorder,
        .centeredRect=WindowCenteredRect};
    UiSelectionListLive(&c,l->x,l->y,l->rows);
}
/* 0x004D8310 windows 0x0F/0x48: a right press returns to 0x00605958 and
   clears 0x00605A58; otherwise the generic buttons at the list origin. */
static int32_t EditorSelectListInput(struct WindowsCityUi *u)
{
    WindowsStartupHost *const h=u->host;
    WindowsEditorSelectListContext *const l=WindowsEditorSelectList();
    if(h->gameInput->mouse.rightButtonPressed!=0) {
        const uint8_t next=(uint8_t)l->previousWindow;
        l->hasFooter=0;
        *u->currentWindow=next;
        h->currentWindowId=next;
        h->graphics.redrawRequested=1;
        return 1;
    }
    for(int32_t i=0;i<l->count&&i<EditorSelectListCapacity;++i) {
        l->buttons.generic[i].leftAction=EditorSelectChoose;  /* 0x00403950 */
        l->buttons.generic[i].rightAction=EditorSelectNone;   /* 0x0051F780 */
    }
    const int32_t hit=EditorSelectFocusButton(u,l->x,l->y,l->buttons.generic,l->count,0,0);
    u->editorSelectFocus=EditorSelectLayoutButton(u,l->x,l->y,l->buttons.generic,
        l->count,hit);
    u->editorSelectInput=EditorSelectMouse(u,l->x,l->y);
    (void)GenericButtonsHandleMouse(&u->editorSelectInput,l->buttons.generic,
        l->count);
    return 1;
}
/* The editor windows and their native right-press return of 0x004D8310
   (flag E38DF7). The event window 0x18 (draw 0x0044AAF0) has no host draw;
   its return 0x00448CF0 goes to the window the list stored. */
static int32_t EditorWindowBack(uint8_t window,uint8_t *back)
{
    switch(window) {
    case WindowEditorStartYear: *back=WindowEditorSettings; return 1;
    case WindowEditorMonuments: *back=WindowEditorWinCriteria; return 1;
    case WindowEditorFlood: case WindowEditorAllowedBuildings: case WindowEditorWinCriteria:
    case WindowEditorSettings: case WindowEditorGods: case WindowEditorEventList:
        *back=WindowCity; return 1;
    case WindowEditorEvent: case WindowNumericInput:
        *back=WindowCity; return 1;
    case WindowEditorTradeAmounts: case WindowEditorTradePrices:
        *back=WindowEditorEmpireMap; return 1;
    case WindowSelectList: case WindowSelectListAlt: /* back to 0x00605958 */
        *back=(uint8_t)WindowsEditorSelectList()->previousWindow; return 1;
    default: return 0;
    }
}
int32_t WindowsCityUiOwnsEditorWindow(uint8_t window)
{
    uint8_t back;
    return EditorWindowBack(window,&back);
}
int32_t WindowsCityUiEditorWindowInput(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    uint8_t back=WindowCity;
    if(u==NULL||h->gameInput==NULL||u->currentWindow==NULL||u->editorFlag==NULL||
       *u->editorFlag==0||!EditorWindowBack(*u->currentWindow,&back)) return 0;
    const uint8_t w=*u->currentWindow;
    if(w==WindowSelectList||w==WindowSelectListAlt) return EditorSelectListInput(u);
    if(h->gameInput->mouse.rightButtonPressed!=0) {
        back=EditorPanelBack(u,w);
        *u->currentWindow=back;
        h->currentWindowId=back;
        h->graphics.redrawRequested=1;
        return 1;
    }
    if(EditorPanelFrameInput(u)!=0) return 1;
    if(u->editorWindowLogged[w]==0) {
        char line[128];
        u->editorWindowLogged[w]=1;
        (void)snprintf(line,sizeof(line),
            "LostTomb: editor window %u has no host draw or buttons yet\n",(unsigned)w);
        WindowsDiagnosticLog(line);
    }
    return 1;
}
/* ---- Overlay menu (window 8) ------------------------------------------- */
/* 0x00576180 maps the focused row to its submenu id; 0x00405170 counts the
   id's row of 0x005CF75C. Row 0 is unused (373) and ids 0 hold no entries. */
static const int32_t overlaySubmenuIds[11]={373,0,0,0,1,2,3,4,5,0,0};
static void OverlayMenuSelect(struct WindowsCityUi *u,int32_t submenu)
{
    WindowsStartupHost *const h=u->host;
    /* 0x004261D0 published the row's parameter in D3B198 before the action. */
    h->buttonParameter=u->overlayInput.selectedPrimaryParameter;
    /* Both actions end with the tomb refresh 0x00547A60 of the city. */
    const OverlayMenuSelectContext c={&h->buttonParameter,&u->overlaySubmenu,
        MissionSceneCurrentOverlay(u->scene),
        MissionScenePreviousOverlay(u->scene),u->currentWindow,
        &h->graphics.redrawRequested,WindowsCityKeysTombOverlay()};
    if(submenu) OverlayMenuSelectSubmenuRow(&c);
    else OverlayMenuSelectRow(&c);
    h->currentWindowId=*u->currentWindow;
}
static void OverlayRowAction(void *data) /* 0x00409DA0 */
{OverlayMenuSelect(data,0);}
static void OverlaySubmenuRowAction(void *data) /* 0x00409E00 */
{OverlayMenuSelect(data,1);}
static void OverlayMenuTablesInitialize(struct WindowsCityUi *u)
{
    for(int16_t i=0;i<10;++i) {
        OptionsRow(&u->overlayRows[i],0,(int16_t)(i*24),160,(int16_t)(i*24+24),
            OverlayRowAction,i);
        OptionsRow(&u->overlaySubRows[i],0,(int16_t)(i*24),160,(int16_t)(i*24+24),
            OverlaySubmenuRowAction,i);
    }
    u->overlayReady=1;
}
static int32_t OverlayMenuButtons(struct WindowsCityUi *u,int32_t x,int32_t y,
    GenericButton *rows,int32_t count,int32_t mouseX,int32_t mouseY)
{
    const MouseUpdateState *const m=&u->host->gameInput->mouse;
    u->overlayInput=(GenericButtonInputState){.originX=x,.originY=y,
        .cursorX=mouseX,.cursorY=mouseY,
        .leftDown=m->leftButtonDown,.leftPressed=m->leftButtonPressed,
        .leftReleased=m->leftButtonReleased,.rightDown=m->rightButtonDown,
        .rightPressed=m->rightButtonPressed,
        .rightReleased=m->rightButtonReleased,.actionContext=u};
    return GenericButtonsHandleMouse(&u->overlayInput,rows,count);
}
/* Native 0x004D8C00, the window 8 case of the city input dispatcher. */
int32_t WindowsCityUiOverlayMenuInput(WindowsStartupHost *h,
    int32_t mouseX,int32_t mouseY)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||h->gameInput==NULL||u->currentWindow==NULL||
       *u->currentWindow!=WindowCityOverlayMenu) return 0;
    if(!u->overlayReady) OverlayMenuTablesInitialize(u);
    const MouseUpdateState *const m=&h->gameInput->mouse;
    if(m->rightButtonPressed!=0) { /* E38DF7 */
        *u->currentWindow=WindowCity;
        h->currentWindowId=WindowCity;
        h->graphics.redrawRequested=1;
        return 1;
    }
    const int32_t x=*u->content.sidebarX-170,y=u->buildPopupYOffset+32; /* F53F64, 7056E8 */
    u->overlayFocus=WindowsCityUiGenericFocus(h,x,y,u->overlayRows,10,
        WindowCityOverlayMenu);
    if(OverlayMenuButtons(u,x,y,u->overlayRows,10,mouseX,mouseY)!=0) return 1;
    OverlaySubmenuState s={u->overlayFocus,u->overlaySubFocus,
        (int32_t)m->currentTime,u->overlayFocusTick,overlaySubmenuIds,
        overlayMenuSubmenus,u->overlaySubmenuIndex,
        u->overlaySubmenuOpen,u->overlaySubmenuCount};
    (void)OverlayMenuHandleSubmenu(&s); /* 0x00409E40 */
    u->overlayFocusTick=s.lastFocusTick;u->overlaySubmenuIndex=s.submenuIndex;
    u->overlaySubmenuOpen=s.submenuOpen;u->overlaySubmenuCount=s.submenuCount;
    u->overlaySubmenu=s.submenuOpen;
    if(u->overlaySubmenu!=0) {
        const int32_t sx=*u->content.sidebarX-348,sy=y+u->overlaySubmenuIndex*24;
        u->overlaySubFocus=WindowsCityUiGenericFocus(h,sx,sy,
            u->overlaySubRows,u->overlaySubmenuCount,WindowCityOverlayMenu);
        (void)OverlayMenuButtons(u,sx,sy,u->overlaySubRows,u->overlaySubmenuCount,
            mouseX,mouseY);
    }
    return 1;
}
/* Native 0x005208F0 over the build popup's label renderer. */
static void DrawOverlayMenu(struct WindowsCityUi *u)
{
    WindowsStartupHost *const h=u->host;
    PanelExtensions *const p=&u->overlayDraw;
    *p=(PanelExtensions){.text=&u->text,.popup=&u->buildPopup,.image=u->images,
        .resolveFont=ExtensionFont,.fontContext=u,
        .originX=u->topbar.originX,.originY=u->topbar.originY,
        .focused=&u->overlayFocus,
        .fontNormal=(const int32_t *)(const void *)&h->spriteTags[635].imageIndex, /* F56F8C */
        .popupRight=u->content.sidebarX,.popupLeft=u->content.collapsedX,
        .popupSide=&u->collapsed,.popupY=&u->buildPopupYOffset,
        .submenu=&u->overlaySubmenu,.submenuRow=&u->overlaySubmenuIndex,
        .submenuCount=&u->overlaySubmenuCount,.submenuFocus=&u->overlaySubFocus,
        .popupLabels=overlayMenuRows,
        .submenuLabels=overlayMenuSubmenus[0],
        .submenuArrow=(const int32_t *)(const void *)&h->spriteTags[427].imageIndex}; /* F5690C */
    UiBuildMenuLabels(p);
}
static void ResourceNumberCentered(void *data,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t width,int32_t fontId,uint16_t color) /* 0x004CCE90 */
{
    struct WindowsCityUi *const u=data;
    WindowsCityUiDrawNumberCentered(u->host,value,prefix,suffix,x,y,width,fontId,
        color);
}
static void ResourceAmount(void *data,int32_t group,int32_t entry,int32_t value,int32_t x,
    int32_t y,int32_t fontId,uint16_t color) /* 0x004CCC30 */
{
    struct WindowsCityUi *const u=data;
    WindowsCityUiDrawAmount(u->host,group,entry,value,x,y,fontId,color);
}
static void ResourceScrollDraw(void *data) /* 0x0055A060 */
{
    struct WindowsCityUi *const u=data;
    if(u->resourceScroll!=NULL) UiPlayerListScrollDraw(u->resourceScroll);
}
int32_t WindowsCityUiBindResourceList(WindowsStartupHost *h,
    ResourceListLive *c,PlayerListScroll *scroll)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||h->gameInput==NULL||c==NULL||scroll==NULL) return 0;
    scroll->drawing=u->images;u->resourceScroll=scroll;
    c->squareFocus=ResourceSquareFocus;c->squareInput=ResourceSquareInput;
    c->squareDraw=ResourceSquareDraw;c->numberCentered=ResourceNumberCentered;
    c->amount=ResourceAmount;c->finish=ResourceScrollDraw;
    return 1;
}

/* Advisor page 11 footer 0x00528F10: text owners and the border 0x005292B0. */
static void FestivalMultiline(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t fontId,uint16_t color,int32_t originX,int32_t originY) /* 0x004D6160 */
{
    struct WindowsCityUi *const u=data;
    WindowsCityUiDrawMultiline(u->host,group,entry,x,y,width,fontId,color,originX,
        originY);
}
static void FestivalTail(void *data) /* 0x005292B0 */
{
    struct WindowsCityUi *const u=data;
    if(u->festivalBorder!=NULL) InfoDrawSecondaryBorder(u->festivalBorder);
}
int32_t WindowsCityUiBindFestival(WindowsStartupHost *h,
    AdvisorFestivalLive *festival,AdditionalBorderBindings *border)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||festival==NULL||border==NULL) return 0;
    border->border=&u->infoLayout;u->festivalBorder=border;
    festival->amount=ResourceAmount;festival->multiline=FestivalMultiline;
    festival->festivalTail=FestivalTail;
    return 1;
}

void WindowsCityUiDrawGodHelp(WindowsStartupHost *h,
    const int32_t *buttonParameter,const int32_t *panelX,const int32_t *panelY)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL) return;
    const int32_t *const fontId=(const int32_t *)(const void *)&h->spriteTags[635].imageIndex; /* F56F8C */
    const BitmapFont *const f=Font(u,*fontId);
    if(f==NULL) return;
    const uint32_t format=h->graphics.surfaceContext.pixelFormat==1?0x565u:0x555u;
    const UnitPanelLiveContext unit={.pixels=Target(u),.pixelFormat=&format,
        .pixelReadScratch=&u->pixelReadScratch};
    const HelpPanelLive c={.buttonParameter=buttonParameter,.panelX=panelX,
        .panelY=panelY,.originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,
        .fontId=fontId,.font=f,.unitPanel=&unit,.frame=&u->infoOuter,.layout=&u->infoLayout,
        .wrapped=&u->infoCatalog,.text=&u->text};
    HelpPanelDrawLive(&c);
}

/* Advisor page 13 (0x0052C570): number in a rect 0x004CD290 and the IDIV fault. */
static void SummaryNumberRect(void *data,int32_t value,int32_t prefix,const char *suffix,
    const int16_t *rect,int32_t fontId,int32_t color,int32_t dx,int32_t dy) /* 0x004CD290 */
{
    struct WindowsCityUi *const u=data;
    const WindowsStartupHost *const h=u->host;
    WindowNumber(u,value,(char)prefix,suffix,rect[0]+h->graphics.uiOriginX+dx,
        rect[1]+h->graphics.uiOriginY+dy,fontId,(uint16_t)color,h->graphics.uiOriginX,
        h->graphics.uiOriginY);
}
static void SummaryDivideFault(void *data)
{
    struct WindowsCityUi *const u=data;
    if(u->summaryFaultReported) return;
    u->summaryFaultReported=1;
    OutputDebugStringA("LostTomb: city summary page hit the native IDIV fault; drawing stopped\n");
}
int32_t WindowsCityUiBindSummary(WindowsStartupHost *h,
    CitySummaryLive *summary)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||summary==NULL) return 0;
    summary->numberRect=SummaryNumberRect;summary->divideFault=SummaryDivideFault;
    summary->multiline=FestivalMultiline; /* 0x004D6160 */
    return 1;
}

/* Advisor page 14 background 0x0052B520: panel, layout, text and its three fonts. */
int32_t WindowsCityUiBindAdvisorPanel(WindowsStartupHost *h,
    AdvisorPanelLive *c)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||c==NULL||c->fontTitleId==NULL||c->fontSmallId==NULL||
        c->fontBodyId==NULL) return 0;
    c->fontTitle=Font(u,*c->fontTitleId);c->fontSmall=Font(u,*c->fontSmallId);
    c->fontBody=Font(u,*c->fontBodyId);
    if(c->fontTitle==NULL||c->fontSmall==NULL||c->fontBody==NULL) return 0;
    c->graphics=&u->graphics;c->drawing=u->images;c->panel=&u->infoOuter;
    c->layout=&u->infoLayout;c->text=&u->text;
    return 1;
}

uint8_t *WindowsCityUiShowAllCell(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u = h != NULL ? h->cityUi : NULL;
    return u != NULL ? &u->showAll : NULL;
}

const int32_t *WindowsCityUiCollapsedCell(WindowsStartupHost *h)
{
    const struct WindowsCityUi *const u = h != NULL ? h->cityUi : NULL;
    return u != NULL ? &u->collapsed : NULL;
}

BuildingInfoLiveState *WindowsCityUiInfoState(WindowsStartupHost *h)
{
    struct WindowsCityUi *const u = h != NULL ? h->cityUi : NULL;
    return u != NULL ? &u->infoState : NULL;
}

/* The text owners of the debug panels 0x00534610/0x00534DF0/0x00535080/
   0x00536120: the city UI text layout, the centered drawing over the small
   font 0x00F56F84 and the label blocks over the panel images 0x00F56494. */
int32_t WindowsCityUiBindDebugText(WindowsStartupHost *h,
    DebugInfoText *text,BitmapTextCenteredNativeContext *Centered,
    PanelBlocksContext *panel)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->images==NULL||text==NULL||Centered==NULL||panel==NULL) return 0;
    const BitmapFont *const small=Font(u,(int32_t)h->spriteTags[634].imageIndex);
    if(small==NULL) return 0;
    *Centered=(BitmapTextCenteredNativeContext){small,u->text.drawing,
        u->text.glyphMap,u->text.centerOffset};
    *panel=(PanelBlocksContext){.animations=u->labelAnimations,
        .imageBase=(const int32_t *)(const void *)&h->spriteTags[284].imageIndex,
        .openingFrames=labelOpeningFrames,.drawX=&u->buildLabelCells[0],
        .drawY=&u->buildLabelCells[1],
        .currentImage=(uint32_t *)(void *)&u->buildLabelCells[2],.drawing=u->images};
    *text=(DebugInfoText){.ui=&u->text,.centered=Centered,.smallFont=small,
        .smallImage=(const int32_t *)(const void *)&h->spriteTags[634].imageIndex,
        .normalImage=(const int32_t *)(const void *)&h->spriteTags[635].imageIndex,
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,.panel=panel};
    return 1;
}

void WindowsCityUiClearWarnings(WindowsStartupHost *h) /* 0x004E2AB0 */
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->warningClear.warnings==NULL||u->warningClear.warningState==NULL||
       u->warningClear.warningPositions==NULL) return;
    /* 0x004E2AB0 reads 0x00E38DB0 live: a display mode change precedes it. */
    u->warningClear.screenWidth=h->graphics.screenWidth;
    CityWarningClearAll(&u->warningClear);
}
void WindowsCityUiRunInfoAction(WindowsStartupHost *h,uint32_t nativeToken)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u!=NULL) BuildingInfoActionBindingsRunKeyed(&u->infoActions,nativeToken);
}
/* ---- Editor windows 0x0E/0x16/0x19/0x1B/0x1C/0x25/0x27/0x46/0x4B ----------
   0x004D75D0 draws each window's panel over the frozen city (background case
   1); 0x004D8310 returns on a right press and otherwise runs the window's
   generic buttons at the UI origin plus the window's offset. */
/* The event window's buttons 0x005D9E20 by their left action. */
#define EDITOR_EVENT_BUTTONS(X) \
    X(PanelEventType,EditorEventTypeButton)                       /* 0x004498F0 */ \
    X(PanelEventMonth,EditorEventMonthButton)                     /* 0x00449C20 */ \
    X(PanelEventYear,EditorEventYearButton)                       /* 0x00449DE0 */ \
    X(PanelEventItem,EditorEventItemButton)                       /* 0x0044AA30 */ \
    X(PanelEventAmount,EditorEventAmountButton)                   /* 0x00449F90 */ \
    X(PanelEventRoute,EditorEventRouteButton)                     /* 0x0044A2F0 */ \
    X(PanelEventLink,EditorEventLinkButton)                       /* 0x0044A3D0 */ \
    X(PanelEventTrigger,EditorEventTriggerButton)                 /* 0x0044A470 */ \
    X(PanelEventMonths,EditorEventMonthsButton)                   /* 0x0044A560 */ \
    X(PanelEventAttackTarget,EditorEventAttackTargetButton)      /* 0x0044A670 */ \
    X(PanelEventSender,EditorEventSenderButton)                   /* 0x0044A4F0 */ \
    X(PanelEventInvader,EditorEventInvaderButton)                 /* 0x0044A140 */ \
    X(PanelEventSubtype,EditorEventSubtypeButton)                 /* 0x00449B60 */ \
    X(PanelEventPhrase,EditorEventPhraseButton)                   /* 0x0044A5E0 */ \
    X(PanelEventReasonCompleted,EditorEventReasonCompletedButton) /* 0x0044A6F0 */ \
    X(PanelEventReasonRefused,EditorEventReasonRefusedButton)    /* 0x0044A790 */ \
    X(PanelEventReasonTooLate,EditorEventReasonTooLateButton)   /* 0x0044A830 */ \
    X(PanelEventReasonDefeat,EditorEventReasonDefeatButton)      /* 0x0044A8D0 */
#define EDITOR_EVENT_ENUM(kind,run) kind,
typedef enum EditorPanelAction {
    PanelNone,PanelStartYearEra,PanelStartYearInput,PanelFloodSeason,PanelFloodDuration,
    PanelFloodQuality,PanelPermission,PanelGodStatus,PanelTempleComplex,PanelSelectMonument,
    PanelBurialProvision,PanelMonumentEra,PanelEventSelect,PanelEventCreate,PanelEventDelete,
    PanelRatingToggle,PanelRatingEdit,PanelOpenMonuments,PanelSurvivalToggle,PanelSurvivalEdit,
    PanelDeadlineToggle,PanelDeadlineEdit,PanelPopulationToggle,PanelPopulationEdit,
    PanelOpenPlayToggle,PanelOpenPlayEdit,PanelHouseGoalEdit,PanelHouseLevelChoose,
    PanelSettingsStartYear,PanelInitialFunds,PanelPharaohGift,PanelMilestone,PanelInitialRank,
    PanelInterestRate,PanelCurrentPharaoh,PanelPharaohNumeral,PanelKeypadDigit,
    PanelKeypadConfirm,PanelKeypadCancel,PanelTradeAmount,PanelTradePrice,PanelTradePricesReset,
    EDITOR_EVENT_BUTTONS(EDITOR_EVENT_ENUM)
    PanelActionCount
} EditorPanelAction;
typedef struct EditorPanelRow {
    int16_t left,top,right,bottom;
    uint8_t action,trigger;
    int16_t primary,secondary;
} EditorPanelRow;
typedef struct EditorPanelWindow {
    uint8_t window,back;
    int16_t dx,dy; /* the buttons' offset from E38DA8/E38DA4 */
    uint8_t first,count;
} EditorPanelWindow;
enum { EditorPanelPress=GenericButtonTriggerPress,
       EditorPanelRelease=GenericButtonTriggerRelease,
       EditorPermissionRows=47,EditorPanelRowCount=258,EditorEventRows=30,EditorTradeAmountRows=16,EditorTradePriceRows=67,EditorNumericWindow=WindowNumericInput,
       EditorPanelEventRows=12,EditorPanelEventArrows=2,
       PanelTitleFontTag=640,PanelAltFontTag=636,PanelLabelFontTag=637,
       PanelHighlightFontTag=638,PanelResourceImageTag=713,PanelScrollImageTag=284,
       PanelSmallFontTag=634 };
/* 0x005C3368 (two of three rows used), 0x005C5E20, 0x005C5EB0, 0x005C6CD8,
   0x005C6F08, 0x005D9A90, 0x005C63D8, 0x005C5CD0 (ten of twelve rows set)
   and the keypad 0x005C4208; the right actions are all 0x0051F780. */
static EditorPanelRow editorPanelRows[EditorPanelRowCount];
static const EditorPanelWindow editorPanelWindows[]={
    {WindowEditorStartYear,WindowEditorSettings,160,44,0,2},
    {WindowEditorFlood,WindowCity,0,80,2,3},
    {WindowEditorAllowedBuildings,WindowCity,16,32,5,EditorPermissionRows},
    {WindowEditorGods,WindowCity,0,0,52,20},
    {WindowEditorMonuments,WindowEditorWinCriteria,0,0,72,19},
    {WindowEditorEventList,WindowCity,0,0,91,14},
    {WindowEditorWinCriteria,WindowCity,16,32,105,18},
    {WindowEditorSettings,WindowCity,12,12,123,10},
    {EditorNumericWindow,0,0,0,133,12},
    /* 0x005C3488 and 0x005C3648. The native count of the prices is 69: its
       last two records are the bytes of the next table (a button 0,0-50,68
       whose action 0x005B01C2 is no function, and an empty one), unbound. */
    {WindowEditorTradeAmounts,WindowEditorEmpireMap,16,32,145,EditorTradeAmountRows},
    {WindowEditorTradePrices,WindowEditorEmpireMap,16,0,161,EditorTradePriceRows},
    /* 0x004D94C0: 0x005D9E20 at the UI origin; the right press runs 0x00448CF0. */
    {WindowEditorEvent,WindowCity,0,0,228,EditorEventRows}};
static void HostEditorPanelRow(int32_t i,int32_t left,int32_t top,int32_t right,int32_t bottom,
    EditorPanelAction action,int32_t trigger,int32_t primary,int32_t secondary)
{
    editorPanelRows[i]=(EditorPanelRow){(int16_t)left,(int16_t)top,(int16_t)right,
        (int16_t)bottom,(uint8_t)action,(uint8_t)trigger,(int16_t)primary,(int16_t)secondary};
}
static void EditorPanelRowsInitialize(void)
{
    static const int16_t burialResources[15]={Grain,GameMeat,Weapons,Pottery,Beer,Linen,Gems,LuxuryGoods,Wood,Papyrus,PlainStone,Limestone,Granite,Chariots,Sandstone};
    static const uint8_t criteria[18]={PanelRatingToggle,PanelRatingEdit,PanelRatingToggle,
        PanelRatingEdit,PanelRatingToggle,PanelOpenMonuments,PanelRatingToggle,PanelRatingEdit,
        PanelSurvivalToggle,PanelSurvivalEdit,PanelDeadlineToggle,PanelDeadlineEdit,
        PanelPopulationToggle,PanelPopulationEdit,PanelOpenPlayToggle,PanelOpenPlayEdit,
        PanelHouseGoalEdit,PanelHouseLevelChoose};
    static const uint8_t settings[10]={PanelSettingsStartYear,PanelInitialFunds,
        PanelPharaohGift,PanelMilestone,PanelMilestone,PanelMilestone,PanelInitialRank,
        PanelInterestRate,PanelCurrentPharaoh,PanelPharaohNumeral};
    static const int16_t settingsTop[10]={80,120,160,200,240,280,40,320,360,400};
    static const int16_t settingsPrimary[10]={1,1,1,0,1,2,1,1,1,1};
    HostEditorPanelRow(0,30,56,130,86,PanelStartYearEra,EditorPanelPress,0,0);
    HostEditorPanelRow(1,150,56,270,86,PanelStartYearInput,EditorPanelPress,0,0);
    for(int32_t i=0;i<3;++i)
        HostEditorPanelRow(2+i,220,75+55*i,420,105+55*i,PanelFloodSeason+i,EditorPanelPress,1,0);
    /* The first column's rows 1..15 start 20 pixels above their drawn row. */
    for(int32_t i=0;i<EditorPermissionRows;++i) {
        const int32_t column=i<16?0:i<32?1:2,j=i-16*column,left=9+199*column;
        const int32_t top=column==0&&i>0?30+20*i:50+20*j;
        HostEditorPanelRow(5+i,left,top,left+190,68+20*j,PanelPermission,EditorPanelPress,i+2,0);
    }
    for(int32_t i=0;i<10;++i) {
        HostEditorPanelRow(52+i,100,70+24*i,200,90+24*i,PanelGodStatus,EditorPanelPress,i,i);
        HostEditorPanelRow(62+i,205,70+24*i,300,90+24*i,PanelTempleComplex,EditorPanelPress,i,0);
    }
    for(int32_t i=0;i<3;++i)
        HostEditorPanelRow(72+i,10,70+24*i,280,90+24*i,PanelSelectMonument,EditorPanelRelease,i,i);
    for(int32_t i=0;i<15;++i)
        HostEditorPanelRow(75+i,375,25+25*i,600,50+25*i,PanelBurialProvision,EditorPanelRelease,
            burialResources[i],2);
    HostEditorPanelRow(90,10,22,280,42,PanelMonumentEra,EditorPanelRelease,0,0);
    for(int32_t i=0;i<EditorPanelEventRows;++i)
        HostEditorPanelRow(91+i,32,46+24*i,500,66+24*i,PanelEventSelect,EditorPanelRelease,i,0);
    HostEditorPanelRow(103,100,358,250,378,PanelEventCreate,EditorPanelPress,1,0);
    HostEditorPanelRow(104,260,358,410,378,PanelEventDelete,EditorPanelPress,1,0);
    for(int32_t i=0;i<18;++i) {
        const int32_t top=i<14?140+40*(i/2):60+40*((i-14)/2);
        HostEditorPanelRow(105+i,i&1?400:300,top,i&1?580:380,top+30,criteria[i],
            EditorPanelRelease,i<8?i/2:0,0);
    }
    for(int32_t i=0;i<10;++i)
        HostEditorPanelRow(123+i,250,settingsTop[i],450,settingsTop[i]+30,settings[i],
            EditorPanelRelease,settingsPrimary[i],0);
    for(int32_t i=0;i<9;++i)
        HostEditorPanelRow(133+i,5+30*(i%3),35+30*(i/3),30+30*(i%3),60+30*(i/3),
            PanelKeypadDigit,EditorPanelRelease,i+1,0);
    HostEditorPanelRow(142,5,125,30,150,PanelKeypadDigit,EditorPanelRelease,0,0);
    HostEditorPanelRow(143,35,125,90,150,PanelKeypadConfirm,EditorPanelRelease,1,0);
    HostEditorPanelRow(144,5,155,120,180,PanelKeypadCancel,EditorPanelRelease,1,0);
    /* The amounts 0x00408290: two rows of eight 50-pixel cells. */
    for(int32_t i=0;i<EditorTradeAmountRows;++i) {
        const int32_t left=25+50*(i%8),top=i<8?90:150;
        HostEditorPanelRow(145+i,left,top,left+50,top+22,PanelTradeAmount,EditorPanelPress,i,0);
    }
    /* The prices 0x0040CE70 (buy row 0, sell row 1; the resource row as the
       secondary parameter) in two bands, then the defaults 0x0040CEF0. */
    for(int32_t i=0;i<EditorTradePriceRows-1;++i) {
        const int32_t band=i<34?0:1,column=(i-34*band)/2;
        const int32_t left=34+35*column,top=80+75*band+25*(i&1);
        HostEditorPanelRow(161+i,left,top,left+35,top+20,PanelTradePrice,EditorPanelPress,i&1,1+i/2);
    }
    HostEditorPanelRow(227,450,205,570,240,PanelTradePricesReset,EditorPanelPress,0,0);
    /* The event window 0x005D9E20 (secondary parameters all 0). */
    static const struct {int16_t left,top,right,bottom;uint8_t action,trigger;int16_t primary;}
        eventRows[EditorEventRows]={
    {258,20,428,45,PanelEventType,EditorPanelPress,0},
    {64,60,114,85,PanelEventMonth,EditorPanelRelease,0},
    {40,125,140,167,PanelEventYear,EditorPanelRelease,0},
    {40,195,140,237,PanelEventYear,EditorPanelRelease,1},
    {180,72,310,97,PanelEventItem,EditorPanelRelease,0},
    {320,72,450,97,PanelEventItem,EditorPanelRelease,1},
    {460,72,590,97,PanelEventItem,EditorPanelRelease,2},
    {412,142,482,167,PanelEventAmount,EditorPanelRelease,0},
    {522,142,592,167,PanelEventAmount,EditorPanelRelease,1},
    {632,142,702,167,PanelEventAmount,EditorPanelRelease,2},
    {270,100,370,125,PanelEventRoute,EditorPanelRelease,0},
    {420,100,520,125,PanelEventRoute,EditorPanelRelease,1},
    {580,100,680,125,PanelEventRoute,EditorPanelRelease,2},
    {290,244,330,269,PanelEventLink,EditorPanelRelease,0},
    {290,276,330,301,PanelEventLink,EditorPanelRelease,1},
    {290,308,330,333,PanelEventLink,EditorPanelRelease,2},
    {290,340,330,365,PanelEventLink,EditorPanelRelease,3},
    {430,20,590,45,PanelEventTrigger,EditorPanelPress,0},
    {170,180,270,205,PanelEventMonths,EditorPanelRelease,0},
    {170,212,370,237,PanelEventAttackTarget,EditorPanelPress,0},
    {166,20,258,45,PanelEventSender,EditorPanelPress,0},
    {412,180,482,205,PanelEventInvader,EditorPanelRelease,0},
    {522,180,592,205,PanelEventInvader,EditorPanelRelease,1},
    {632,180,702,205,PanelEventInvader,EditorPanelRelease,2},
    {188,46,428,71,PanelEventSubtype,EditorPanelRelease,0},
    {472,212,592,237,PanelEventPhrase,EditorPanelRelease,0},
    {340,244,400,269,PanelEventReasonCompleted,EditorPanelRelease,0},
    {340,276,400,301,PanelEventReasonRefused,EditorPanelRelease,0},
    {340,308,400,333,PanelEventReasonTooLate,EditorPanelRelease,0},
    {340,340,400,365,PanelEventReasonDefeat,EditorPanelRelease,0},
    };
    for(int32_t i=0;i<EditorEventRows;++i)
        HostEditorPanelRow(228+i,eventRows[i].left,eventRows[i].top,eventRows[i].right,
            eventRows[i].bottom,eventRows[i].action,eventRows[i].trigger,eventRows[i].primary,0);
}
static const EditorPanelWindow *HostEditorPanelWindow(uint8_t window)
{
    for(size_t i=0;i<sizeof(editorPanelWindows)/sizeof(editorPanelWindows[0]);++i)
        if(editorPanelWindows[i].window==window) return &editorPanelWindows[i];
    return NULL;
}
static SavedSceneStorage *EditorStorage(struct WindowsCityUi *u)
{
    return u->scene!=NULL?(SavedSceneStorage *)(void *)
        MissionSceneStorage(u->scene):NULL;
}
static void *EditorChunk(struct WindowsCityUi *u,enum SavedChunk chunk)
{
    SavedSceneStorage *const s=EditorStorage(u);
    return s!=NULL?s->destinations[chunk]:NULL;
}
static void EditorPanelLog(struct WindowsCityUi *u,const char *what)
{
    if(u->editorPanelLogged!=0) return;
    u->editorPanelLogged=1;
    char line[160];
    (void)snprintf(line,sizeof(line),"LostTomb: editor window %u: %s unhosted\n",
        (unsigned)*u->currentWindow,what);
    WindowsDiagnosticLog(line);
}
/* 0x004264D0 with the callback 0x0051F780 and mode 1: the popup window
   returns to the editor window. */
static void HostEditorPanelPopup(void *data,int32_t message)
{
    struct WindowsCityUi *const u=data;
    if(u->editorPopup!=NULL) {
        u->editorPopup(u->editorPopupOwner,message);
        u->host->currentWindowId=*u->currentWindow;
        return;
    }
    char line[96];
    (void)snprintf(line,sizeof(line),"LostTomb: editor popup message %d not shown\n",
        (int)message);
    WindowsDiagnosticLog(line);
    (void)u;
}
/* 0x00442870 over the empire objects and the metadata permissions
   0x00784D32/0x00784D34. */
static uint32_t EditorSells(void *data,int32_t resource) /* 0x00443A80 */
{
    SavedSceneStorage *const s=EditorStorage(data);
    return EmpireAnyCitySellsResource(
        s->view.empireObjects,(uint32_t)resource);
}
static uint32_t EditorCanGet(void *data,int32_t resource) /* 0x00443820 */
{
    SavedSceneStorage *const s=EditorStorage(data);
    return EmpireOurCityCanGetResource(
        s->view.empireObjects,(uint32_t)resource);
}
static uint8_t EditorResourceAvailable(void *data,int32_t resource)
{
    struct WindowsCityUi *const u=data;
    const ScenarioMetadata *const m=EditorMetadata(u);
    if(m==NULL||EditorStorage(u)==NULL) return 0;
    const ResourceAvailableContext c={.userData=u,.sells=EditorSells,
        .canGet=EditorCanGet,
        .allowWeaponsmith=(const int16_t *)(const void *)&m->allowedBuildings[AllowedWeaponsmith],
        .allowChariotMaker=(const int16_t *)(const void *)&m->allowedBuildings[AllowedChariotMaker]};
    return ResourceAvailable(&c,resource);
}
static int32_t EditorResourceAvailableInt(void *data,int32_t resource)
{return EditorResourceAvailable(data,resource);}
static uint8_t EditorMonumentGoods(void *data,int32_t definition) /* 0x0040C8B0 */
{
    const BuildingRequirementContext c={
        .rows=(const BuildingRequirementRow *)(const void *)monumentDefinitions,
        .userData=data,.available=EditorResourceAvailable};
    return BuildingRequirementsMet(&c,definition);
}
/* 0x005344C0 resolves its fonts without an owner argument. */
static struct WindowsCityUi *editorWarningOwner;
static const BitmapFont *EditorWarningFont(int32_t id)
{return Font(editorWarningOwner,id);}
/* 0x005344C0: the empire editor's warning header; its caller has switched
   to window 0x47, which a right click leaves. */
static void EditorWarning(void *data,int32_t text)
{
    struct WindowsCityUi *const u=data;
    WindowsStartupHost *const h=u->host;
    editorWarningOwner=u;
    const DialogPanelBindings c={.originX=&h->graphics.uiOriginX,
        .originY=&h->graphics.uiOriginY,
        .titleFont=(const int32_t *)(const void *)&h->spriteTags[SelectSmallFontTag].imageIndex,
        .bodyFont=(const int32_t *)(const void *)&h->spriteTags[SelectNormalFontTag].imageIndex,
        .panel=&u->infoOuter,.text=&u->text,.font=EditorWarningFont};
    UiDrawDialogHeader(&c,text);
}
/* 0x004F78A0 over the scene's monument progress owners. */
static long double EditorMonumentSqrt(long double value) {return sqrtl(value);}
static double EditorMonumentRating(void *data,int32_t maximum)
{
    struct WindowsCityUi *const u=data;
    SavedSceneStorage *const s=EditorStorage(u);
    if(s==NULL||s->view.players==NULL) return 0.0;
    ScenarioMetadata *const m=EditorMetadata(u);
    MonumentGoalScoreLiveState c={.goalTextIds=m->goalDefinitionIds,
        .resourceGoals=m->monumentRequiredAmounts,
        .resourceDelivered=m->monumentStoredAmounts,
        .currentPlayer=s->view.currentPlayer,
        .players=s->view.players,
        .definitions=(const GoalDefinitionLive *)(const void *)monumentDefinitions,
        .sqrtExtended=EditorMonumentSqrt};
    MissionSceneMonumentGoalOwners(u->scene,&c);
    return (double)MonumentGoalScoreLive(&c,(uint8_t)maximum);
}
/* The window byte, the redraw byte and the numeric dialog's value copies. */
static void EditorNumericEnter(struct WindowsCityUi *u)
{
    EditorNumericDialog *const n=&u->editorNumeric;
    n->currentWindow=*u->currentWindow;
    n->redrawRequested=u->host->graphics.redrawRequested;
}
static void EditorNumericLeave(struct WindowsCityUi *u,uint8_t entryWindow)
{
    EditorNumericDialog *const n=&u->editorNumeric;
    if(n->currentWindow!=entryWindow) *u->currentWindow=n->currentWindow;
    if(n->redrawRequested!=0) u->host->graphics.redrawRequested=1;
    u->host->currentWindowId=*u->currentWindow;
}
/* 0x00403790 for the owners that pass a value copy's field: the target is
   the matching metadata field. */
static void HostEditorNumericShow(struct WindowsCityUi *u,int32_t x,int32_t y,int32_t width,
    uint8_t *target8,int16_t *target16,int32_t *target32)
{
    const uint8_t entry=*u->currentWindow;
    EditorNumericEnter(u);
    EditorNumericShow(&u->editorNumeric,x,y,width,target8,target16,target32,
        EditorNumericPlain);
    EditorNumericLeave(u,entry);
}
static void EditorSelectionOpen(struct WindowsCityUi *u,
    const SelectionPopupRequest *request)
{
    WindowsEditorSelectListOpen(u->currentWindow,request);
    u->host->currentWindowId=*u->currentWindow;
}
static ScenarioMetadata *EditorPanelSelect(struct WindowsCityUi *u)
{
    u->host->buttonParameter=u->editorPanelInput.selectedPrimaryParameter;
    u->host->buttonSecondaryParameter=u->editorPanelInput.selectedSecondaryParameter;
    return EditorMetadata(u);
}
/* Navigation owners with the numeric dialog and the flood settings. */
static void EditorPanelNavigate(struct WindowsCityUi *u,
    void (*owner)(EditorNavigationState *))
{
    ScenarioMetadata *const m=EditorPanelSelect(u);
    SavedSceneStorage *const s=EditorStorage(u);
    if(m==NULL||s==NULL) return;
    const uint8_t entry=*u->currentWindow;
    EditorNumericEnter(u);
    EditorNavigationState n={.buttonParameter=u->host->buttonParameter,
        .milestones=m->ratingMilestoneYears,.currentScreen=&u->editorNumeric.currentWindow,
        .redrawRequested=&u->editorNumeric.redrawRequested,
        .numericDialog=&u->editorNumeric,.flood=s->view.floodplainSettings,
        .startYear=&m->startYear,.briefImage=&m->briefImage};
    owner(&n);
    u->host->graphics.redrawRequested=1;
    EditorNumericLeave(u,entry);
}
/* The modal number owners write 0x007848F8, 0x00784C94 and 0x00784DDC
   through value copies. */
typedef struct EditorPanelModal {
    struct WindowsCityUi *u;
    ScenarioMetadata *m;
    EditorModalState state;
} EditorPanelModal;
static void EditorPanelModalNumber(void *data,int32_t x,int32_t y,int32_t width,
    uint8_t *target8,int16_t *target16,int32_t *target32,int32_t mode)
{
    EditorPanelModal *const c=data;
    (void)mode;
    if(target32==&c->state.firstNumber) target32=&c->m->initialFunds;
    else if(target32==&c->state.secondNumber) target32=&c->m->bailoutAmount;
    else if(target32==&c->state.thirdNumber) target32=&c->m->debtInterestRate;
    HostEditorNumericShow(c->u,x,y,width,target8,target16,target32);
}
static void HostEditorPanelModal(struct WindowsCityUi *u,
    void (*owner)(EditorModalState *))
{
    EditorPanelModal c={.u=u,.m=EditorPanelSelect(u)};
    if(c.m==NULL) return;
    c.state=(EditorModalState){
        .windowX=(uint32_t)u->host->graphics.uiOriginX,
        .windowY=(uint32_t)u->host->graphics.uiOriginY,
        .firstNumber=c.m->initialFunds,.secondNumber=c.m->bailoutAmount,
        .thirdNumber=c.m->debtInterestRate,.wordChoice=c.m->enemyKind,
        .palette=c.m->difficultyLevel,.optionEnabled=c.m->openPlay,
        .redrawRequested=u->host->graphics.redrawRequested,
        .openNumber=EditorPanelModalNumber,.userData=&c};
    owner(&c.state);
    if(c.state.redrawRequested!=0) u->host->graphics.redrawRequested=1;
}
/* The popup choice owners: the rank 0x00784B62 and the pharaoh name/numeral
   0x00784F08/0x00784F0C through value copies. */
typedef struct EditorPanelPopup {
    struct WindowsCityUi *u;
    ScenarioMetadata *m;
    int32_t *pharaoh,*numeral;
    EditorPopupState state;
} EditorPanelPopup;
static void EditorPanelPopupSelection(void *data,SelectionPopupRequest request)
{
    EditorPanelPopup *const c=data;
    if(request.wordDestination==&c->state.wordChoice)
        request.wordDestination=&c->m->initialRank;
    if(request.dwordDestination==&c->state.alternateChoice)
        request.dwordDestination=c->pharaoh;
    else if(request.dwordDestination==&c->state.categoryChoice)
        request.dwordDestination=c->numeral;
    WindowsEditorSelectListContext *const l=WindowsEditorSelectList();
    l->hasFooter=(int32_t)c->state.selectionActive;
    l->footerEntry=(int32_t)c->state.alternateMode;
    EditorSelectionOpen(c->u,&request);
}
static void EditorPanelChoice(struct WindowsCityUi *u,
    void (*owner)(EditorPopupState *))
{
    EditorPanelPopup c={.u=u,.m=EditorPanelSelect(u)};
    if(c.m==NULL) return;
    c.pharaoh=&c.m->currentPharaoh;c.numeral=&c.m->playerTitle;
    WindowsEditorSelectListContext *const l=WindowsEditorSelectList();
    c.state=(EditorPopupState){.alternateMode=(uint32_t)l->footerEntry,
        .selectionActive=(uint32_t)l->hasFooter,.wordChoice=c.m->initialRank,
        .alternateChoice=*c.pharaoh,.categoryChoice=*c.numeral,
        .redrawRequested=u->host->graphics.redrawRequested,
        .currentWindow=*u->currentWindow,.openSelection=EditorPanelPopupSelection,
        .userData=&c};
    owner(&c.state);
    u->host->graphics.redrawRequested=1;
}
/* The win criteria owners 0x00408F10..0x00409100 over value copies of the
   metadata goals. */
typedef struct EditorPanelOption {
    struct WindowsCityUi *u;
    ScenarioMetadata *m;
    EditorOptionState state;
} EditorPanelOption;
static void EditorPanelOptionSelection(void *data,SelectionPopupRequest request)
{
    EditorPanelOption *const c=data;
    if(request.dwordDestination==&c->state.selectionValue)
        request.dwordDestination=&c->m->houseLevel;
    EditorSelectionOpen(c->u,&request);
}
static int32_t *EditorOptionTarget(EditorPanelOption *c,int32_t *Target)
{
    EditorOptionState *const s=&c->state;
    ScenarioMetadata *const m=c->m;
    if(Target==&s->dwordValue) return &m->houseGoal;
    if(Target==&s->exclusiveFirstValue) return &m->survivalYears;
    if(Target==&s->exclusiveSecondValue) return &m->deadlineYears;
    if(Target==&s->enabledValue) return &m->populationGoal;
    return Target;
}
static void HostEditorPanelOption(struct WindowsCityUi *u,
    void (*owner)(EditorOptionState *))
{
    EditorPanelOption c={.u=u,.m=EditorPanelSelect(u)};
    if(c.m==NULL) return;
    ScenarioMetadata *const m=c.m;
    c.state=(EditorOptionState){.checkbox=(uint16_t)m->kingdomFixed,
        .byteValue=m->openPlayScenarioId,.dwordValue=m->houseGoal,
        .selectionValue=m->houseLevel,.toggleFlags=m->ratingGoalEnabled,
        .indexedValues=m->ratingGoals,.buttonParameter=u->host->buttonParameter,
        .exclusiveFirst=m->survivalMode,.exclusiveFirstValue=m->survivalYears,
        .exclusiveSecond=m->deadlineMode,.exclusiveSecondValue=m->deadlineYears,
        .enabled=m->populationGoalEnabled,.enabledValue=m->populationGoal,
        .redrawRequested=u->host->graphics.redrawRequested,
        .numericDialog=&u->editorNumeric,.openSelection=EditorPanelOptionSelection,
        .userData=&c};
    const uint8_t entry=*u->currentWindow;
    EditorNumericEnter(u);
    owner(&c.state);
    EditorNumericDialog *const n=&u->editorNumeric;
    if(n->currentWindow!=entry) {
        if(n->target8==&c.state.byteValue) n->target8=&m->openPlayScenarioId;
        if(n->target32!=NULL) n->target32=EditorOptionTarget(&c,n->target32);
    }
    EditorNumericLeave(u,entry);
    m->kingdomFixed=(int16_t)c.state.checkbox;
    m->survivalMode=c.state.exclusiveFirst;
    m->deadlineMode=c.state.exclusiveSecond;
    m->populationGoalEnabled=c.state.enabled;
    if(c.state.redrawRequested!=0) u->host->graphics.redrawRequested=1;
}
/* 0x00403C00 for the monument and building lists. */
static void EditorPanelList(void *data,int32_t x,int32_t y,int32_t count,int32_t group,
    void *Target,enum EditorListTargetWidth width,int32_t itemsPrepared,
    int32_t inEditor,int32_t rows)
{
    const SelectionPopupRequest r={.x=x,.y=y,.count=count,.languageGroup=group,
        .byteDestination=width==EditorTargetInt8?Target:NULL,
        .wordDestination=width==EditorTargetInt16?Target:NULL,
        .storageWidth=(int32_t)width,.preserveMapping=itemsPrepared,
        .alternateMode=inEditor,.rows=rows};
    EditorSelectionOpen(data,&r);
}
static int32_t EditorMonumentAllowed(void *data,int32_t era,
    const EditorMonumentDefinition *definition) /* 0x0040CB40 */
{
    (void)data;
    MonumentMenuOption option;
    memcpy(&option,definition,sizeof(option));
    return MonumentMenuOptionAllowed((uint32_t)era,option);
}
static int32_t EditorMonumentGoodsInt(void *data,int32_t definition)
{return EditorMonumentGoods(data,definition);}
static int32_t EditorProvisionKinds(void *data,int32_t monument) /* 0x0040CC40 */
{
    ScenarioMetadata *const m=EditorMetadata(data);
    return m!=NULL?MonumentCountProvisionKinds(m->monumentRequiredAmounts,monument):0;
}
static void EditorMonumentNumber(void *data,int32_t x,int32_t y,int32_t digits,
    int32_t *Target)
{HostEditorNumericShow(data,x,y,digits,NULL,NULL,Target);}
static void EditorPanelMonument(struct WindowsCityUi *u,int32_t action)
{
    ScenarioMetadata *const m=EditorPanelSelect(u);
    if(m==NULL) return;
    int32_t *const required=m->monumentRequiredAmounts;
    WindowsEditorSelectListContext *const l=WindowsEditorSelectList();
    EditorMonumentState s={.displayMode=u->host->settings.displayMode,
        .buttonParameter=u->host->buttonParameter,
        .monumentDefinitionIds=m->goalDefinitionIds,.animationSet=&m->monumentEra,
        .definitionCount=MonumentDefinitionCount(),
        .definitions=monumentDefinitions,.provisionsNeeded=required,
        .selectItems=l->items,.currentScreen=u->currentWindow,
        .redrawRequested=&u->host->graphics.redrawRequested};
    const EditorMonumentOperations o={.userData=u,
        .goodsAvailable=EditorMonumentGoodsInt,.definitionAllowed=EditorMonumentAllowed,
        .openList=EditorPanelList,.resourceAvailable=EditorResourceAvailableInt,
        .provisionKindCount=EditorProvisionKinds,.showPopup=HostEditorPanelPopup,
        .openNumericInput=EditorMonumentNumber};
    if(action==PanelSelectMonument) EditorSelectMonument(&s,&o);
    else if(action==PanelBurialProvision) EditorEditBurialProvision(&s,&o);
    else if(action==PanelMonumentEra) EditorSetMonumentEra(&s,&o);
    else EditorOpenMonuments(&s);
    u->host->currentWindowId=*u->currentWindow;
}
static void EditorPanelPermission(struct WindowsCityUi *u) /* 0x00408CE0 */
{
    ScenarioMetadata *const m=EditorPanelSelect(u);
    if(m==NULL) return;
    /* 0x005CF58C: the button parameter's building kind. */
    static const int32_t kinds[49]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,
        20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,
        322,9,306};
    const int32_t parameter=u->host->buttonParameter;
    /* The three undrawn rows past 0x00532FE0's 44 (kinds 322, 9 and 306).
       Kinds 322 and 306 index past the metadata's 100 permissions: the
       native toggles a word 44 and 12 bytes into the monument phrase buffer
       0x00784F38 (the "%d %s" text of MonumentTokenTotalSecondary,
       0x00448290), not an adjacent field, so the host leaves the rows inert. */
    if(parameter<0||parameter>=49||kinds[parameter]>=100) {
        EditorPanelLog(u,"a permission row past the drawn table");
        return;
    }
    EditorPermissionState s={.buttonParameter=parameter,
        .buildingKindByButton=kinds,.allowedBuildings=m->allowedBuildings,
        .redrawRequested=&u->host->graphics.redrawRequested};
    const EditorPermissionOperations o={.userData=u,
        .requirementAvailable=EditorResourceAvailableInt,.showPopup=HostEditorPanelPopup};
    EditorToggleBuildingPermission(&s,&o);
}
/* ---- The empire editor's resource rows (window 0x15) ------------------- */
static int32_t EditorObjectSells(void *data,int32_t object,int32_t resource) /* 0x00443000 */
{
    SavedSceneStorage *const s=EditorStorage(data);
    return (int32_t)EmpireObjectCitySellsResource((const EmpireObjectRecord *)
        (const void *)s->view.empireObjects,object,(uint32_t)resource);
}
static int32_t EditorObjectBuys(void *data,int32_t object,int32_t resource) /* 0x00443040 */
{
    SavedSceneStorage *const s=EditorStorage(data);
    return (int32_t)EmpireObjectCityBuysResource((const EmpireObjectRecord *)
        (const void *)s->view.empireObjects,object,(uint32_t)resource);
}
static int32_t EditorObjectTradeAmount(void *data,int32_t object,int32_t resource) /* 0x00444A00 */
{
    SavedSceneStorage *const s=EditorStorage(data);
    return EmpireObjectTradeAmount((const EmpireObjectRecord *)
        (const void *)s->view.empireObjects,object,resource);
}
/* 0x00442A40 after an empire object's resource rows change. */
void WindowsCityUiEditorValidateResources(WindowsStartupHost *h,int32_t index)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    ScenarioMetadata *const m=u!=NULL?EditorMetadata(u):NULL;
    SavedSceneStorage *const s=u!=NULL?EditorStorage(u):NULL;
    if(m==NULL||s==NULL) return;
    const EmpireValidationContext c={.objects=s->view.empireObjects,
        .allowed=(int16_t *)(void *)m->allowedBuildings,
        .requirements=m->goalDefinitionIds,.lastWarning=u->currentWindow,
        .redraw=&h->graphics.redrawRequested};
    const EmpireValidationOperations o={.userData=u,.objectIs=EditorObjectSells,
        .resourceAvailable=EditorResourceAvailable,.requirementsMet=EditorMonumentGoods,
        .warning=EditorWarning};
    EmpireValidateResources(&c,&o,index);
    h->currentWindowId=*u->currentWindow;
}
/* The permission owners read the editor's object 0x0077591C, the list's
   row 0x00605990 and choice 0x00605794 and the mode 0x005D2A2C. */
static struct WindowsCityUi *editorResourceOwner;
static EditorPermissionState EditorResourceState(struct WindowsCityUi *u)
{
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    SavedSceneStorage *const s=EditorStorage(u);
    return (EditorPermissionState){
        .records=(EditorPermissionRecord *)(void *)s->view.empireObjects,
        .currentRecord=e->empireObject,.buttonParameter=u->host->buttonParameter,
        .selectedSlot=&e->empireListSlot,.previousChoice=&e->empireListPrevious,
        .selectionMode=&e->empireRouteDirty,
        .selectItems=WindowsEditorSelectList()->items,
        .redrawRequested=&u->host->graphics.redrawRequested};
}
static void EditorResourceChosen(int32_t secondary) /* 0x00408820, 0x00408830 */
{
    struct WindowsCityUi *const u=editorResourceOwner;
    if(u==NULL||EditorStorage(u)==NULL) return;
    EditorPermissionState s=EditorResourceState(u);
    const EditorPermissionOperations o={.userData=u,
        .hasSpecialAssignment=EditorObjectTradeAmount,
        .findPrimaryAssignment=EditorObjectBuys,.findSecondaryAssignment=EditorObjectSells,
        .requirementAvailable=EditorResourceAvailableInt,.showPopup=HostEditorPanelPopup};
    if(secondary) EditorSecondaryPermissionSelected(&s,&o);
    else EditorPrimaryPermissionSelected(&s,&o);
}
static void EditorResourcePrimaryChosen(void) {EditorResourceChosen(0);}
static void EditorResourceSecondaryChosen(void) {EditorResourceChosen(1);}
static void EditorResourceList(void *data,int32_t x,int32_t y,int32_t count,int32_t group,
    uint8_t *Target,enum EditorPermissionCompletion completion,int32_t rows) /* 0x00403C00 */
{
    struct WindowsCityUi *const u=data;
    const SelectionPopupRequest r={.x=x,.y=y,.count=count,.languageGroup=group,
        .byteDestination=Target,.storageWidth=EditorTargetInt8,.preserveMapping=1,
        .alternateMode=1,.rows=rows};
    EditorSelectAction *const chosen=
        completion==PermissionCompletionPrimary?EditorResourcePrimaryChosen:
        completion==PermissionCompletionSecondary?EditorResourceSecondaryChosen:NULL;
    editorResourceOwner=u;
    WindowsEditorSelectListOpenAction(u->currentWindow,&r,chosen);
    u->host->currentWindowId=*u->currentWindow;
}
/* 0x00408610, 0x00408840 and 0x00408920: the selected object's sold, bought
   and second resource rows open the resource list (window 0x48). */
void WindowsCityUiEditorResourceRow(WindowsStartupHost *h,
    WindowsEditorResourceRow row)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||EditorStorage(u)==NULL) return;
    EditorPermissionState s=EditorResourceState(u);
    const EditorPermissionOperations o={.userData=u,.openList=EditorResourceList};
    if(row==EditorResourceRowSold) EditorOpenRestrictedPrimaryPermission(&s,&o);
    else if(row==EditorResourceRowBought) EditorOpenPrimaryPermission(&s,&o);
    else EditorOpenSecondaryPermission(&s,&o);
}
void WindowsCityUiEditorKeypad(WindowsStartupHost *h,int32_t x,int32_t y,
    int32_t width,uint8_t *target8,int16_t *target16,int32_t *target32,
    void (*completion)(void *data),void *completionData)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->currentWindow==NULL) return;
    EditorNumericDialog *const n=&u->editorNumeric;
    const uint8_t entry=*u->currentWindow;
    EditorNumericEnter(u);
    if(completion==NULL)
        EditorNumericShow(n,x,y,width,target8,target16,target32,EditorNumericPlain);
    else if(width==EditorNumericInt8)
        EditorNumericShowInt8(n,x,y,target8,completion,completionData);
    else if(width==EditorNumericInt16)
        EditorNumericShowInt16(n,x,y,target16,completion,completionData);
    else EditorNumericShowInt32(n,x,y,target32,completion,completionData);
    EditorNumericLeave(u,entry);
}
static void EditorPanelGods(struct WindowsCityUi *u,int32_t action)
{
    ScenarioMetadata *const m=EditorPanelSelect(u);
    if(m==NULL) return;
    EditorGodState s={.buttonParameter=u->host->buttonParameter,
        .godStatus=m->godStatus,.templeComplex=m->templeComplexes,
        .redrawRequested=&u->host->graphics.redrawRequested};
    if(action==PanelGodStatus) EditorNextGodStatus(&s);
    else EditorToggleTempleComplex(&s);
}
/* The event list owners over a copy of the event object 0x00785D70. */
_Static_assert(offsetof(EditorEventList,firstVisible)==
    offsetof(ScenarioEventObject,listScroll),"event list prefix");
static void HostEditorEventCapacity(void *data) /* 0x004CE6E0 */
{(void)data;WindowsDiagnosticLog("LostTomb: editor event list is full\n");}
static void EditorPanelEvents(struct WindowsCityUi *u,int32_t action)
{
    static EditorEventList list;
    ScenarioMetadata *const m=EditorPanelSelect(u);
    SavedSceneStorage *const s=EditorStorage(u);
    ScenarioEventObject *const o=EditorChunk(u, ChunkEvents);
    const int32_t *const year=EditorChunk(u, ChunkYear);
    const int32_t *const month=EditorChunk(u, ChunkMonth);
    const FormationRecord *const formations=EditorChunk(u, ChunkFormations);
    if(m==NULL||s==NULL||o==NULL||year==NULL||month==NULL||formations==NULL) return;
    memcpy(&list,o,offsetof(EditorEventList,currentYear));
    list.currentYear=*year;list.scenarioStartYear=m->startYear;list.currentMonth=*month;
    list.formations=formations;list.walkers=s->view.walkers;
    list.capacityWarning=HostEditorEventCapacity;list.userData=u;
    const EditorEventListWindow w={.list=&list,.previousWindow=&u->editorEventPrevious,
        .currentWindow=u->currentWindow,.redrawRequested=&u->host->graphics.redrawRequested,
        .buttonParameter=&u->host->buttonParameter};
    switch(action) {
    case PanelEventSelect: EditorEventSelectVisible(&w); break;
    case PanelEventCreate: EditorEventCreate(&list); break;
    case PanelEventDelete: EditorEventDeleteSelected(&list); break;
    default: EditorEventListScroll(&w); break;
    }
    memcpy(o,&list,offsetof(EditorEventList,currentYear));
    u->host->graphics.redrawRequested=1;
    u->host->currentWindowId=*u->currentWindow;
}
static void EditorPanelKeypad(struct WindowsCityUi *u,int32_t action)
{
    (void)EditorPanelSelect(u);
    const uint8_t entry=*u->currentWindow;
    EditorNumericEnter(u);
    EditorNumericDialog *const n=&u->editorNumeric;
    if(action==PanelKeypadDigit) EditorNumericDigit(n,u->host->buttonParameter);
    else if(action==PanelKeypadConfirm) EditorNumericConfirm(n);
    else EditorNumericCancel(n);
    EditorNumericLeave(u,entry);
}
void WindowsCityUiEditorKeypadKey(WindowsStartupHost *h,
    WindowsKeypadKey key)
{
    struct WindowsCityUi *const u=h!=NULL?h->cityUi:NULL;
    if(u==NULL||u->currentWindow==NULL) return;
    /* The key's digit is already in 0x00D3B198; the panel's selected button
       parameter must not replace it. */
    const uint8_t entry=*u->currentWindow;
    EditorNumericEnter(u);
    EditorNumericDialog *const n=&u->editorNumeric;
    if(key==WindowsKeypadDigit) EditorNumericDigit(n,h->buttonParameter);
    else if(key==WindowsKeypadConfirm) EditorNumericConfirm(n);
    else EditorNumericCancel(n);
    EditorNumericLeave(u,entry);
}
/* ---- The empire editor's trade windows 0x24 and 0x4E ------------------- */
/* 0x005760BC, the price window's resources (its draw reads them from the
   second entry, 0x005760C0), and the default prices 0x005D2D68, both read
   from the pinned executable. */
static const int32_t editorPriceResources[36]={ResourceNone,Grain,Meat,Lettuce,Chickpeas,Pomegranates,Figs,Fish,GameMeat,Straw,Weapons,Clay,Bricks,Pottery,Barley,Beer,Flax,
    Linen,Gems,LuxuryGoods,Wood,Reeds,Papyrus,PlainStone,Limestone,Granite,Chariots,Copper,Sandstone,Oil,Henna,Paint,Lamps,Marble,-1,ResourceNone};
static const TradePricePair editorDefaultPrices[36]={{0,0},{28,21},
    {47,35},{33,25},{33,25},{33,25},{33,25},{42,33},{44,34},{21,16},{325,275},{38,29},{150,120},{140,105},{48,37},{185,140},{54,42},{210,160},{120,92},{310,150},{225,170},{0,0},{31,23},{200,165},{38,29},{46,35},{60,45},{0,0},{375,315},{240,185},{40,32},{110,85},{40,30},{155,116},{250,190},{72,54}};
static EmpireObjectRecord *EditorEmpireObjects(struct WindowsCityUi *u)
{
    SavedSceneStorage *const s=EditorStorage(u);
    return s!=NULL?s->view.empireObjects:NULL;
}
static int32_t EditorTradeAmount(void *data,int32_t city,int32_t resource) /* 0x00444A00 */
{return EmpireObjectTradeAmount(EditorEmpireObjects(data),city,resource);}
static void EditorTradePermissionSet(void *data,int32_t city,int32_t resource,
    int32_t value) /* 0x00444A40 */
{
    EditorPermissionState s={.records=(EditorPermissionRecord *)(void *)
        EditorEmpireObjects(data)};
    EditorPermissionSet(&s,city,resource,value);
}
static void EditorTradeAmountCycle(struct WindowsCityUi *u) /* 0x00408290 */
{
    WindowsEditorCellsContext *const e=WindowsEditorCells();
    EmpireObjectRecord *const objects=EditorEmpireObjects(u);
    if(objects==NULL) return;
    EditorCityRouteState s={.cities=objects,.selectedCity=e->empireObject,
        .buttonParameter=(uint32_t)u->host->buttonParameter,
        .permissionKinds=(const int32_t *)(const void *)e->empireTradeResources,
        .permissionGet=EditorTradeAmount,.permissionSet=EditorTradePermissionSet,
        .userData=u};
    EditorRouteCyclePermission(&s);
    if(s.redrawRequested!=0) u->host->graphics.redrawRequested=1;
}
static int32_t EditorAnySells(void *data,int32_t resource) /* 0x00443A80 */
{return (int32_t)EmpireAnyCitySellsResource(EditorEmpireObjects(data),(uint32_t)resource);}
static int32_t EditorAnyBuys(void *data,int32_t resource) /* 0x00443AD0 */
{return (int32_t)EmpireAnyCityBuysResource(EditorEmpireObjects(data),(uint32_t)resource);}
static void EditorPricePopup(void *data,int32_t key,const void *callback,int32_t mode)
{(void)callback;(void)mode;HostEditorPanelPopup(data,key);} /* 0x004264D0 (0x0051F780, 1) */
static void EditorPriceNumber(void *data,int32_t x,int32_t y,int32_t width,uint8_t *target8,
    int16_t *target16,int32_t *target32,int32_t mode) /* 0x00403790, plain mode */
{(void)mode;HostEditorNumericShow(data,x,y,width,target8,target16,target32);}
static void EditorTradePriceRun(struct WindowsCityUi *u,int32_t action)
{
    WindowsStartupHost *const h=u->host;
    int32_t *const prices=EditorChunk(u, ChunkResourcePrices);
    if(prices==NULL||EditorEmpireObjects(u)==NULL) return;
    /* 0x0040CEF0 walks all 36 entries: the entry -1 copies the DWORD pair
       before the defaults (the prices' last pair, already reset) to the
       pair before the prices, a global outside the scene: the scratch's
       first pair stands for both. */
    int32_t scratch[2+72],defaults[2+72];
    memcpy(scratch+2,prices,sizeof(int32_t)*72);
    memcpy(defaults+2,editorDefaultPrices,sizeof(int32_t)*72);
    defaults[0]=editorDefaultPrices[35].buy;defaults[1]=editorDefaultPrices[35].sell;
    const EditorTradePriceButtons b={.row=&h->buttonSecondaryParameter,
        .buttonParameter=&h->buttonParameter,.resources=editorPriceResources,
        .prices=action==PanelTradePricesReset?scratch+2:prices,.defaultPrices=defaults+2,
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,
        .redrawRequested=&h->graphics.redrawRequested,.userData=u,
        .sells=EditorAnySells,.buys=EditorAnyBuys,.openPopup=EditorPricePopup,
        .numericShow=EditorPriceNumber};
    if(action==PanelTradePricesReset) {
        EditorTradePricesReset(&b);
        memcpy(prices,scratch+2,sizeof(int32_t)*72);
    } else EditorTradePriceEdit(&b);
    h->currentWindowId=*u->currentWindow;
}
/* ---- The event window 0x18 --------------------------------------------- */
/* The owner the list and keypad completions run on (the native cells are
   globals). */
static struct WindowsCityUi *editorEventOwner;
static ScenarioEventObject *EditorEventObject(struct WindowsCityUi *u)
{return EditorChunk(u, ChunkEvents);}
/* The queries the buttons pass the selected event to. The native passes an
   invalid selection's record on; this host has none and answers 0. */
#define EDITOR_EVENT_QUERY(name,query) \
    static int32_t name(void *p,const ScenarioEvent *e) \
    {(void)p;return e!=NULL?(int32_t)query(e):0;}
EDITOR_EVENT_QUERY(editorEventSubtypeCount,EditorEventSubtypeCount)   /* 0x00449B00 */
EDITOR_EVENT_QUERY(editorEventSubtypeGroup,EventSubtypeGroup)          /* 0x00449B30 */
EDITOR_EVENT_QUERY(editorEventHasSubtype,EditorEventHasSubtype)       /* 0x00449640 */
EDITOR_EVENT_QUERY(editorEventShowsResource,EventTypeResourceEnabled) /* 0x004493B0 */
EDITOR_EVENT_QUERY(editorEventResourceMin,EventTypeResourceMinimum)   /* 0x004493D0 */
EDITOR_EVENT_QUERY(editorEventResourceMax,EventTypeResourceMaximum)   /* 0x004493E0 */
EDITOR_EVENT_QUERY(editorEventItemsGroup,EventTypeResourceGroup)      /* 0x004495C0 */
EDITOR_EVENT_QUERY(editorEventChain,ScenarioEventHasChain)             /* 0x004495F0 */
EDITOR_EVENT_QUERY(editorEventFollowup,EventHasFollowup)                /* 0x00449600 */
EDITOR_EVENT_QUERY(editorEventTypeChains,EventTypeChains)              /* 0x004496B0 */
#undef EDITOR_EVENT_QUERY
static bool EditorEventInRange(void *p,const ScenarioEvent *e,int32_t resource)
{(void)p;return e!=NULL&&EventResourceInRange(e,resource);} /* 0x00449550 */
static int32_t EditorEventResources(void *p,const ScenarioEvent *e,int32_t *items)
{(void)p;return e!=NULL?EventResourceList(e,items):0;} /* 0x004493F0 */
static void HostEditorEventSetType(void *p,ScenarioEvent *e,int32_t type)
{(void)p;EditorEventSetType(e,type);}
static EventEditorContext *EditorEventContext(struct WindowsCityUi *u);
static void EditorEventAfter(void (*run)(EventEditorContext *))
{
    struct WindowsCityUi *const u=editorEventOwner;
    if(u==NULL) return;
    EventEditorContext *const c=EditorEventContext(u);
    run(c);
    if(c->redrawRequested) {u->host->graphics.redrawRequested=1;c->redrawRequested=false;}
}
/* The list choices (0x00403950 runs the stored action once). */
#define EDITOR_EVENT_CHOSEN(name,run) static void name(void){EditorEventAfter(run);}
EDITOR_EVENT_CHOSEN(editorEventTypeChosen,EditorEventTypeChosen)          /* 0x00449870 */
EDITOR_EVENT_CHOSEN(editorEventSubtypeChosen,EditorEventSubtypeChosen)    /* 0x004499C0 */
EDITOR_EVENT_CHOSEN(editorEventMonthChosen,EditorEventMonthChosen)        /* 0x00449BF0 */
EDITOR_EVENT_CHOSEN(editorEventCompletedChosen,EditorEventReasonCompletedChosen) /* 0x0044A6C0 */
EDITOR_EVENT_CHOSEN(editorEventRefusedChosen,EditorEventReasonRefusedChosen)     /* 0x0044A760 */
EDITOR_EVENT_CHOSEN(editorEventTooLateChosen,EditorEventReasonTooLateChosen)   /* 0x0044A800 */
EDITOR_EVENT_CHOSEN(editorEventDefeatChosen,EditorEventReasonDefeatChosen)       /* 0x0044A8A0 */
EDITOR_EVENT_CHOSEN(editorEventItemChosen,EditorEventItemChosen)          /* 0x0044A940 */
EDITOR_EVENT_CHOSEN(editorEventPhraseChosen,EditorEventPhraseChosen)      /* 0x004498B0 */
#undef EDITOR_EVENT_CHOSEN
static EditorSelectAction *const editorEventChosen[]={
    [EditorChooseType]=editorEventTypeChosen,
    [EditorChooseSubtype]=editorEventSubtypeChosen,
    [EditorChooseMonth]=editorEventMonthChosen,
    [EditorChooseReasonCompleted]=editorEventCompletedChosen,
    [EditorChooseReasonRefused]=editorEventRefusedChosen,
    [EditorChooseReasonTooLate]=editorEventTooLateChosen,
    [EditorChooseReasonDefeat]=editorEventDefeatChosen,
    [EditorChooseItem]=editorEventItemChosen,
    [EditorChoosePhrase]=editorEventPhraseChosen};
/* The keypad completions. */
#define EDITOR_EVENT_DONE(name,run) static void name(void *data){(void)data;EditorEventAfter(run);}
EDITOR_EVENT_DONE(editorEventYearDone,EditorEventYearCompleted)       /* 0x00449C90 */
EDITOR_EVENT_DONE(editorEventAmountDone,EditorEventAmountCompleted)   /* 0x00449E40 */
EDITOR_EVENT_DONE(editorEventInvaderDone,EditorEventInvaderCompleted) /* 0x00449FF0 */
EDITOR_EVENT_DONE(editorEventRouteDone,EditorEventRouteCompleted)     /* 0x0044A1A0 */
EDITOR_EVENT_DONE(editorEventLinkDone,EditorEventLinkCompleted)       /* 0x0044A350 */
EDITOR_EVENT_DONE(editorEventMonthsDone,EditorEventMonthsCompleted)   /* 0x0044A530 */
EDITOR_EVENT_DONE(editorEventPhraseDone,EditorEventPhraseCompleted)   /* 0x0044A5B0 */
#undef EDITOR_EVENT_DONE
static void (*const editorEventDone[])(void *)={
    [EditorNumberYear]=editorEventYearDone,
    [EditorNumberAmount]=editorEventAmountDone,
    [EditorNumberInvader]=editorEventInvaderDone,
    [EditorNumberRoute]=editorEventRouteDone,
    [EditorNumberLink]=editorEventLinkDone,
    [EditorNumberMonths]=editorEventMonthsDone,
    [EditorNumberPhrase]=editorEventPhraseDone};
static void HostEditorEventList(void *data,int32_t x,int32_t y,int32_t count,int32_t group,
    bool keep,enum EditorChoiceHandler handler,int32_t rows,int16_t *Target) /* 0x00403C00 */
{
    struct WindowsCityUi *const u=data;
    const SelectionPopupRequest r={.x=x,.y=y,.count=count,.languageGroup=group,
        .wordDestination=Target,.storageWidth=EditorTargetInt16,
        .preserveMapping=keep?1:0,.rows=rows};
    editorEventOwner=u;
    WindowsEditorSelectListOpenAction(u->currentWindow,&r,editorEventChosen[handler]);
    u->host->currentWindowId=*u->currentWindow;
}
static void EditorEventPhraseList(void *data,int32_t x,int32_t y,int32_t count,int32_t group,
    uint8_t *Target,enum EditorChoiceHandler handler) /* 0x00403C00, BYTE target */
{
    struct WindowsCityUi *const u=data;
    const SelectionPopupRequest r={.x=x,.y=y,.count=count,.languageGroup=group,
        .byteDestination=Target,.storageWidth=EditorTargetInt8,.rows=-1};
    editorEventOwner=u;
    WindowsEditorSelectListOpenAction(u->currentWindow,&r,editorEventChosen[handler]);
    u->host->currentWindowId=*u->currentWindow;
}
static void EditorEventNumber(void *data,int32_t x,int32_t y,int16_t *Target,
    enum EditorNumericHandler handler) /* the WORD keypad with its completion */
{
    struct WindowsCityUi *const u=data;
    editorEventOwner=u;
    WindowsCityUiEditorKeypad(u->host,x,y,EditorNumericInt16,NULL,Target,NULL,
        editorEventDone[handler],u);
}
static EventEditorContext *EditorEventContext(struct WindowsCityUi *u)
{
    EventEditorContext *const c=&u->editorEventEdit;
    ScenarioEventObject *const o=EditorEventObject(u);
    c->selectedEvent=o!=NULL&&o->selectedEvent>=0&&o->selectedEvent<o->table.count?
        &o->table.events[o->selectedEvent]:NULL;
    c->displayMode=u->host->settings.displayMode;
    c->buttonParameter=u->host->buttonParameter;
    c->mummyAllowed=u->scene!=NULL?*MissionSceneMummyRevenge(u->scene):0;
    c->selectItems=WindowsEditorSelectList()->items;
    c->openList=HostEditorEventList;c->setType=HostEditorEventSetType;
    c->subtypeCount=editorEventSubtypeCount;c->subtypeGroup=editorEventSubtypeGroup;
    c->hasSubtype=editorEventHasSubtype;c->showsResource=editorEventShowsResource;
    c->resourceMin=editorEventResourceMin;c->resourceMax=editorEventResourceMax;
    c->resourceGroup=editorEventItemsGroup;c->hasChain=editorEventChain;
    c->hasFollowup=editorEventFollowup;c->typeChains=editorEventTypeChains;
    c->resourceInRange=EditorEventInRange;c->resourceList=EditorEventResources;
    c->openNumericInput=EditorEventNumber;c->openPhraseList=EditorEventPhraseList;
    c->userData=u;
    return c;
}
static void EditorEventButton(struct WindowsCityUi *u,int32_t action)
{
#define EDITOR_EVENT_RUN(kind,run) run,
    static void (*const run[])(EventEditorContext *)={EDITOR_EVENT_BUTTONS(EDITOR_EVENT_RUN)};
#undef EDITOR_EVENT_RUN
    editorEventOwner=u;
    EventEditorContext *const c=EditorEventContext(u);
    run[action-PanelEventType](c);
    if(c->redrawRequested) {u->host->graphics.redrawRequested=1;c->redrawRequested=false;}
    u->host->currentWindowId=*u->currentWindow;
}
static void EditorPanelRun(struct WindowsCityUi *u,int32_t action)
{
    switch(action) {
    case PanelStartYearEra: EditorPanelNavigate(u,EditorStartYearToggleEra); break;
    case PanelStartYearInput: EditorPanelNavigate(u,EditorStartYearOpenInput); break;
    case PanelFloodSeason: EditorPanelNavigate(u,EditorFloodCycleSeason); break;
    case PanelFloodDuration: EditorPanelNavigate(u,EditorFloodCycleDuration); break;
    case PanelFloodQuality: EditorPanelNavigate(u,EditorFloodCycleQuality); break;
    case PanelSettingsStartYear: EditorPanelNavigate(u,EditorSettingsStartYear); break;
    case PanelMilestone: EditorPanelNavigate(u,EditorSettingsMilestone); break;
    case PanelPermission: EditorPanelPermission(u); break;
    case PanelGodStatus: case PanelTempleComplex: EditorPanelGods(u,action); break;
    case PanelSelectMonument: case PanelBurialProvision: case PanelMonumentEra:
    case PanelOpenMonuments: EditorPanelMonument(u,action); break;
    case PanelEventSelect: case PanelEventCreate: case PanelEventDelete:
        EditorPanelEvents(u,action); break;
    case PanelRatingToggle: HostEditorPanelOption(u,EditorOptionToggleIndexed); break;
    case PanelRatingEdit: HostEditorPanelOption(u,EditorOptionEditIndexed); break;
    case PanelSurvivalToggle: HostEditorPanelOption(u,EditorOptionToggleFirst); break;
    case PanelSurvivalEdit: HostEditorPanelOption(u,EditorOptionEditFirst); break;
    case PanelDeadlineToggle: HostEditorPanelOption(u,EditorOptionToggleSecond); break;
    case PanelDeadlineEdit: HostEditorPanelOption(u,EditorOptionEditSecond); break;
    case PanelPopulationToggle: HostEditorPanelOption(u,EditorOptionToggleEnabled); break;
    case PanelPopulationEdit: HostEditorPanelOption(u,EditorOptionEditEnabled); break;
    case PanelOpenPlayToggle: HostEditorPanelOption(u,EditorOptionToggleCheckbox); break;
    case PanelOpenPlayEdit: HostEditorPanelOption(u,EditorOptionEditByte); break;
    case PanelHouseGoalEdit: HostEditorPanelOption(u,EditorOptionEditDword); break;
    case PanelHouseLevelChoose: HostEditorPanelOption(u,EditorOptionChooseValue); break;
    case PanelInitialFunds: HostEditorPanelModal(u,EditorOpenFirstNumber); break;
    case PanelPharaohGift: HostEditorPanelModal(u,EditorOpenSecondNumber); break;
    case PanelInterestRate: HostEditorPanelModal(u,EditorOpenThirdNumber); break;
    case PanelInitialRank: EditorPanelChoice(u,EditorOpenWordChoice); break;
    case PanelCurrentPharaoh: EditorPanelChoice(u,EditorOpenAlternateChoice); break;
    case PanelPharaohNumeral: EditorPanelChoice(u,EditorOpenCategoryChoice); break;
    case PanelKeypadDigit: case PanelKeypadConfirm: case PanelKeypadCancel:
        EditorPanelKeypad(u,action); break;
    /* These owners read the pressed row's parameters 0x00D3B198/0x00D3B19C,
       which the button dispatch stores before its callback. */
    case PanelTradeAmount: (void)EditorPanelSelect(u); EditorTradeAmountCycle(u); break;
    case PanelTradePrice: case PanelTradePricesReset:
        (void)EditorPanelSelect(u); EditorTradePriceRun(u,action); break;
    default:
        if(action>=PanelEventType&&action<PanelActionCount) {
            (void)EditorPanelSelect(u);
            EditorEventButton(u,action);
        }
        break;
    }
}
/* One left action per table row kind; 0x004261D0 published the row's
   parameters to the input state before the call. */
#define EDITOR_PANEL_ACTION(kind) \
    static void Run##kind(void *data){EditorPanelRun(data,kind);}
EDITOR_PANEL_ACTION(PanelStartYearEra) EDITOR_PANEL_ACTION(PanelStartYearInput)
EDITOR_PANEL_ACTION(PanelFloodSeason) EDITOR_PANEL_ACTION(PanelFloodDuration)
EDITOR_PANEL_ACTION(PanelFloodQuality) EDITOR_PANEL_ACTION(PanelPermission)
EDITOR_PANEL_ACTION(PanelGodStatus) EDITOR_PANEL_ACTION(PanelTempleComplex)
EDITOR_PANEL_ACTION(PanelSelectMonument) EDITOR_PANEL_ACTION(PanelBurialProvision)
EDITOR_PANEL_ACTION(PanelMonumentEra) EDITOR_PANEL_ACTION(PanelEventSelect)
EDITOR_PANEL_ACTION(PanelEventCreate) EDITOR_PANEL_ACTION(PanelEventDelete)
EDITOR_PANEL_ACTION(PanelRatingToggle) EDITOR_PANEL_ACTION(PanelRatingEdit)
EDITOR_PANEL_ACTION(PanelOpenMonuments) EDITOR_PANEL_ACTION(PanelSurvivalToggle)
EDITOR_PANEL_ACTION(PanelSurvivalEdit) EDITOR_PANEL_ACTION(PanelDeadlineToggle)
EDITOR_PANEL_ACTION(PanelDeadlineEdit) EDITOR_PANEL_ACTION(PanelPopulationToggle)
EDITOR_PANEL_ACTION(PanelPopulationEdit) EDITOR_PANEL_ACTION(PanelOpenPlayToggle)
EDITOR_PANEL_ACTION(PanelOpenPlayEdit) EDITOR_PANEL_ACTION(PanelHouseGoalEdit)
EDITOR_PANEL_ACTION(PanelHouseLevelChoose) EDITOR_PANEL_ACTION(PanelSettingsStartYear)
EDITOR_PANEL_ACTION(PanelInitialFunds) EDITOR_PANEL_ACTION(PanelPharaohGift)
EDITOR_PANEL_ACTION(PanelMilestone) EDITOR_PANEL_ACTION(PanelInitialRank)
EDITOR_PANEL_ACTION(PanelInterestRate) EDITOR_PANEL_ACTION(PanelCurrentPharaoh)
EDITOR_PANEL_ACTION(PanelPharaohNumeral) EDITOR_PANEL_ACTION(PanelKeypadDigit)
EDITOR_PANEL_ACTION(PanelKeypadConfirm) EDITOR_PANEL_ACTION(PanelKeypadCancel)
EDITOR_PANEL_ACTION(PanelTradeAmount) EDITOR_PANEL_ACTION(PanelTradePrice)
EDITOR_PANEL_ACTION(PanelTradePricesReset)
#define EDITOR_EVENT_PANEL_ACTION(kind,run) EDITOR_PANEL_ACTION(kind)
EDITOR_EVENT_BUTTONS(EDITOR_EVENT_PANEL_ACTION)
#undef EDITOR_EVENT_PANEL_ACTION
#undef EDITOR_PANEL_ACTION
static const GenericButtonAction editorPanelActions[PanelActionCount]={
    [PanelStartYearEra]=RunPanelStartYearEra,
    [PanelStartYearInput]=RunPanelStartYearInput,
    [PanelFloodSeason]=RunPanelFloodSeason,
    [PanelFloodDuration]=RunPanelFloodDuration,
    [PanelFloodQuality]=RunPanelFloodQuality,
    [PanelPermission]=RunPanelPermission,
    [PanelGodStatus]=RunPanelGodStatus,
    [PanelTempleComplex]=RunPanelTempleComplex,
    [PanelSelectMonument]=RunPanelSelectMonument,
    [PanelBurialProvision]=RunPanelBurialProvision,
    [PanelMonumentEra]=RunPanelMonumentEra,
    [PanelEventSelect]=RunPanelEventSelect,
    [PanelEventCreate]=RunPanelEventCreate,
    [PanelEventDelete]=RunPanelEventDelete,
    [PanelRatingToggle]=RunPanelRatingToggle,
    [PanelRatingEdit]=RunPanelRatingEdit,
    [PanelOpenMonuments]=RunPanelOpenMonuments,
    [PanelSurvivalToggle]=RunPanelSurvivalToggle,
    [PanelSurvivalEdit]=RunPanelSurvivalEdit,
    [PanelDeadlineToggle]=RunPanelDeadlineToggle,
    [PanelDeadlineEdit]=RunPanelDeadlineEdit,
    [PanelPopulationToggle]=RunPanelPopulationToggle,
    [PanelPopulationEdit]=RunPanelPopulationEdit,
    [PanelOpenPlayToggle]=RunPanelOpenPlayToggle,
    [PanelOpenPlayEdit]=RunPanelOpenPlayEdit,
    [PanelHouseGoalEdit]=RunPanelHouseGoalEdit,
    [PanelHouseLevelChoose]=RunPanelHouseLevelChoose,
    [PanelSettingsStartYear]=RunPanelSettingsStartYear,
    [PanelInitialFunds]=RunPanelInitialFunds,
    [PanelPharaohGift]=RunPanelPharaohGift,
    [PanelMilestone]=RunPanelMilestone,
    [PanelInitialRank]=RunPanelInitialRank,
    [PanelInterestRate]=RunPanelInterestRate,
    [PanelCurrentPharaoh]=RunPanelCurrentPharaoh,
    [PanelPharaohNumeral]=RunPanelPharaohNumeral,
    [PanelKeypadDigit]=RunPanelKeypadDigit,
    [PanelKeypadConfirm]=RunPanelKeypadConfirm,
    [PanelKeypadCancel]=RunPanelKeypadCancel,
    [PanelTradeAmount]=RunPanelTradeAmount,
    [PanelTradePrice]=RunPanelTradePrice,
    [PanelTradePricesReset]=RunPanelTradePricesReset,
#define EDITOR_EVENT_TABLE(kind,run) [kind]=Run##kind,
    EDITOR_EVENT_BUTTONS(EDITOR_EVENT_TABLE)
#undef EDITOR_EVENT_TABLE
};
static void EditorPanelsInitialize(struct WindowsCityUi *u)
{
    EditorPanelRowsInitialize();
    for(int32_t i=0;i<EditorPanelRowCount;++i) {
        const EditorPanelRow *const r=&editorPanelRows[i];
        u->editorPanelButtons[i]=(GenericButton){
            .bounds={r->left,r->top,r->right,r->bottom},
            .leftAction=r->action!=PanelNone?editorPanelActions[r->action]:OptionsNoop,
            .rightAction=OptionsNoop,.trigger=r->trigger,
            .primaryParameter=r->primary,.secondaryParameter=r->secondary};
    }
    /* 0x005D9A48: the event list arrows 0x00448520, images 365+8 and 365+12
       at 508,46 and 508,300 (34 x 34, trigger 4), parameters 0 and 1. */
    for(int32_t i=0;i<EditorPanelEventArrows;++i)
        u->editorEventArrows[i]=(ImageButtonRecord){.x=508,.y=(int16_t)(i?300:46),
            .width=34,.height=34,.trigger=4,.imageGroup=365,.imageOffset=(int16_t)(i?12:8),
            .enabled=1};
    u->editorEventPrevious=WindowEditorEventList;
    u->editorPanelsReady=1;
}
static int32_t EditorPanelOriginX(struct WindowsCityUi *u,const EditorPanelWindow *w)
{
    return w->window==EditorNumericWindow?u->editorNumeric.x:
        u->host->graphics.uiOriginX+w->dx;
}
static int32_t EditorPanelOriginY(struct WindowsCityUi *u,const EditorPanelWindow *w)
{
    return w->window==EditorNumericWindow?u->editorNumeric.y:
        u->host->graphics.uiOriginY+w->dy;
}
static void EditorEventArrowDispatch(void *data,uint32_t token) /* 0x00448520 */
{
    struct WindowsCityUi *const u=data;
    (void)token;
    u->host->buttonParameter=(int32_t)u->editorEventArrowInput.primaryParameter;
    EditorPanelEvents(u,PanelNone);
}
/* 0x004483F0: the event list's scroll bar drag. */
static EventListScrollContext EditorEventScroll(struct WindowsCityUi *u,
    const ScenarioEventObject *o)
{
    WindowsStartupHost *const h=u->host;
    const MouseUpdateState *const m=&h->gameInput->mouse;
    return (EventListScrollContext){.eventCount=o->table.count,
        .scrollPosition=o->listScroll,.panelX=h->graphics.uiOriginX,
        .panelY=h->graphics.uiOriginY,.mouseX=m->logicalX,.mouseY=m->logicalY,
        .mouseLeftDown=m->leftButtonDown,.redrawRequested=&h->graphics.redrawRequested,
        .scrollbarImageBase=(int32_t)h->spriteTags[PanelScrollImageTag].imageIndex,
        .drawImage=Sprite,.userData=u};
}
static int32_t EditorPanelInput(struct WindowsCityUi *u,const EditorPanelWindow *w)
{
    WindowsStartupHost *const h=u->host;
    const MouseUpdateState *const m=&h->gameInput->mouse;
    if(!u->editorPanelsReady) EditorPanelsInitialize(u);
    GenericButton *const buttons=&u->editorPanelButtons[w->first];
    const int32_t x=EditorPanelOriginX(u,w),y=EditorPanelOriginY(u,w);
    u->editorPanelFocus=WindowsCityUiGenericFocus(h,x,y,buttons,w->count,
        *u->currentWindow);
    u->editorPanelInput=(GenericButtonInputState){.originX=x,.originY=y,
        .cursorX=m->logicalX,.cursorY=m->logicalY,
        .leftDown=m->leftButtonDown,.leftPressed=m->leftButtonPressed,
        .leftReleased=m->leftButtonReleased,.rightDown=m->rightButtonDown,
        .rightPressed=m->rightButtonPressed,.rightReleased=m->rightButtonReleased,
        .actionContext=u};
    if(GenericButtonsHandleMouse(&u->editorPanelInput,buttons,w->count)!=0||
       w->window!=WindowEditorEventList) return 1;
    /* 0x00425BC0/0x00425990 over the arrows, then the scroll bar 0x004483F0. */
    ImageButtonInputState *const a=&u->editorEventArrowInput;
    *a=(ImageButtonInputState){.cursorX=m->logicalX,.cursorY=m->logicalY,
        .leftPressed=m->leftButtonPressed,.rightPressed=m->rightButtonPressed,
        .leftDown=m->leftButtonDown,.userData=u,.dispatch=EditorEventArrowDispatch};
    if(ImageButtonsHandleMouse(h->graphics.uiOriginX,h->graphics.uiOriginY,
           u->editorEventArrows,EditorPanelEventArrows,0,a)!=0) return 1;
    ScenarioEventObject *const o=EditorChunk(u, ChunkEvents);
    if(o==NULL) return 1;
    EventListScrollContext c=EditorEventScroll(u,o);
    (void)EventListDragScrollbar(&c);
    o->listScroll=c.scrollPosition;
    return 1;
}
/* ---- The editor windows' draws ---- */
static const int32_t *EditorFontTag(struct WindowsCityUi *u,int32_t tag)
{return (const int32_t *)(const void *)&u->host->spriteTags[tag].imageIndex;}
static void EditorMenuCentered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,int32_t color) /* 0x004CCB30 */
{
    struct WindowsCityUi *const u=p;
    Centered(p,group,entry,x,y,width,id,color,u->host->graphics.uiOriginX,
        u->host->graphics.uiOriginY);
}
static void EditorMenuBorder(void *p,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t selected) /* 0x00536C30 */
{
    struct WindowsCityUi *const u=p;
    ButtonBorderDraw(&u->highlightDrawing.border,style,x,y,w,h,(uint32_t)selected);
}
static void DrawEditorValuesPanel(struct WindowsCityUi *u)
{
    WindowsStartupHost *const h=u->host;
    ScenarioMetadata *const m=EditorMetadata(u);
    SavedSceneStorage *const s=EditorStorage(u);
    if(m==NULL||s==NULL||s->view.floodplainSettings==NULL) return;
    LabelRenderer labels={0};
    labels.originX=h->graphics.uiOriginX;labels.originY=h->graphics.uiOriginY;
    const MenuRenderer menu={&labels,u,EditorMenuCentered,EditorMenuBorder};
    const BitmapTextCenteredNativeContext number={Font(u,*EditorFontTag(u,NormalFontTag)),
        u->text.drawing,u->text.glyphMap,u->text.centerOffset};
    const FloodplainSettings *const f=s->view.floodplainSettings;
    const PanelExtensions p={.layout=&u->infoLayout,.text=&u->text,.panel=&u->infoOuter,
        .numberDraw=&number,.menu=&menu,.image=u->images,.resolveFont=ExtensionFont,
        .fontContext=u,.originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,
        .focused=&u->editorPanelFocus,.fontNormal=EditorFontTag(u,NormalFontTag),
        .fontAlt=EditorFontTag(u,PanelAltFontTag),.fontTitle=EditorFontTag(u,PanelTitleFontTag),
        .textWidth=h->textInput.drawing.cursorX,.numberSuffix=" ",
        .numberScratch=u->text.numberText,.scenarioValue=&m->startYear,
        .editorValues={&f->initialSeason,&f->initialDuration,&f->initialQuality},
        .editorRects=(const uint8_t *)(const void *)&u->editorPanelButtons[2]};
    if(*u->currentWindow==WindowEditorStartYear) UiEditorSignedValuePanel(&p);
    else UiEditorThreeValuesPanel(&p);
}
static void DrawEditorSettingsPanel(struct WindowsCityUi *u) /* 0x00532920 */
{
    WindowsStartupHost *const h=u->host;
    ScenarioMetadata *const m=EditorMetadata(u);
    if(m==NULL) return;
    const int32_t *const pharaoh=&m->currentPharaoh;
    const int32_t *const numeral=&m->playerTitle;
    const BitmapTextCenteredNativeContext number={Font(u,*EditorFontTag(u,NormalFontTag)),
        u->text.drawing,u->text.glyphMap,u->text.centerOffset};
    const ScenarioGeneralPanelLiveState c={.originX=&h->graphics.uiOriginX,
        .originY=&h->graphics.uiOriginY,.focus=&u->editorPanelFocus,
        .normalFont=EditorFontTag(u,NormalFontTag),.titleFont=EditorFontTag(u,PanelTitleFontTag),
        .scenarioKind=&m->initialRank,.startYear=&m->startYear,
        .initialFunds=&m->initialFunds,.bailoutAmount=&m->bailoutAmount,
        .yearOffsets=m->ratingMilestoneYears,.debtInterestRate=&m->debtInterestRate,
        .currentPharaoh=pharaoh,.playerTitle=numeral,.textWidth=h->textInput.drawing.cursorX,
        .numberSuffix=" ",.panel=&u->infoOuter,.text=&u->text,.border=&u->infoLayout,
        .number=&number,.drawing=u->text.drawing,.selection=u->text.selection,
        .scratchText=u->text.numberText,.fontById=ExtensionFont,.user=u};
    ScenarioGeneralPanelLive(&c);
}
static void EditorDrawYear(void *p,int32_t mode,int32_t year,int32_t x,int32_t y,int32_t id,
    uint16_t color) /* 0x004CCCB0 */
{
    struct WindowsCityUi *const u=p;
    WindowsCityUiDrawYear(u->host,mode,year,x,y,id,color);
}
static int32_t EditorGoalTextCount(void *p) /* 0x004F4FF0 */
{
    const ScenarioMetadata *const m=EditorMetadata(p);
    return m!=NULL?ScenarioGoalTextCount(m->goalDefinitionIds):0;
}
static void DrawEditorGoalsPanel(struct WindowsCityUi *u) /* 0x00533470 */
{
    WindowsStartupHost *const h=u->host;
    ScenarioMetadata *const m=EditorMetadata(u);
    WindowDrawOperations d;
    if(m==NULL||!WindowsCityUiBindWindowDraw(h,&d)) return;
    const ScenarioGoalsLive c={.draw=&d,.originX=&h->graphics.uiOriginX,
        .originY=&h->graphics.uiOriginY,.focus=&u->editorPanelFocus,
        .normalFont=EditorFontTag(u,NormalFontTag),.titleFont=EditorFontTag(u,PanelTitleFontTag),
        .scenarioMode=&m->kingdomFixed,.goalPhase=&m->openPlayScenarioId,
        .goalCount=&m->houseGoal,.goalType=&m->houseLevel,.goalFlags=m->ratingGoalEnabled,
        .goalPopulation=&m->ratingGoals[0],.goalProsperity=&m->ratingGoals[1],
        .goalRating=&m->ratingGoals[3],.survivalGoalEnabled=&m->survivalMode,
        .survivalYears=&m->survivalYears,.deadlineGoalEnabled=&m->deadlineMode,
        .deadlineYears=&m->deadlineYears,.populationGoalEnabled=&m->populationGoalEnabled,
        .populationGoal=&m->populationGoal,.startYear=&m->startYear,
        .textWidth=h->textInput.drawing.cursorX,.suffix=" ",.user=u,
        .numberCentered=ResourceNumberCentered,.year=EditorDrawYear,
        .goalTextCount=EditorGoalTextCount};
    ScenarioGoalsDrawLive(&c);
}
static uint8_t EditorMonumentValid(void *p,int32_t definition)
{return EditorMonumentGoods(p,definition);}
static void DrawEditorMonumentPanel(struct WindowsCityUi *u) /* 0x005374A0 */
{
    WindowsStartupHost *const h=u->host;
    ScenarioMetadata *const m=EditorMetadata(u);
    WindowDrawOperations d;
    if(m==NULL||!WindowsCityUiBindWindowDraw(h,&d)) return;
    int32_t *const required=m->monumentRequiredAmounts;
    const uint32_t era=m->monumentEra; /* read as a DWORD and masked to its byte */
    const ScenarioMonumentButton *const b=(const ScenarioMonumentButton *)
        (const void *)&u->editorPanelButtons[72];
    const ScenarioMonumentLive c={.draw=&d,.originX=&h->graphics.uiOriginX,
        .originY=&h->graphics.uiOriginY,.focus=&u->editorPanelFocus,
        .normalFont=EditorFontTag(u,NormalFontTag),.titleFont=EditorFontTag(u,PanelTitleFontTag),
        .resourceImage=EditorFontTag(u,PanelResourceImageTag),.phase=&era,
        .scenarioMode=&h->buttonParameter,.slots=m->goalDefinitionIds,
        .options=(const MonumentMenuOption *)(const void *)monumentDefinitions,
        .resourceGoals=required,.ratingEnabled=&m->ratingGoalEnabled[2],
        .ratingGoal=&m->ratingGoals[2],.buttons=b,.phaseButton=&b[18],
        .ratingSuffix="",.resourceSuffix=" ",.user=u,.validOption=EditorMonumentValid,
        .resourceAllowed=EditorResourceAvailable,.rating=EditorMonumentRating,
        .numberCentered=ResourceNumberCentered};
    ScenarioMonumentDrawLive(&c);
}
static void DrawEditorPermissionPanel(struct WindowsCityUi *u) /* 0x00532FE0 */
{
    WindowsStartupHost *const h=u->host;
    ScenarioMetadata *const m=EditorMetadata(u);
    if(m==NULL) return;
    static const int32_t displayIds[47]={2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,
        22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,322,9,306};
    PopupWindowState popup={0};
    popup.currentWindow=*u->currentWindow;
    popup.originX=h->graphics.uiOriginX;popup.originY=h->graphics.uiOriginY;
    const ScenarioPermissionPanelLiveState c={.draw={.originX=&h->graphics.uiOriginX,
            .originY=&h->graphics.uiOriginY,.focus=&u->editorPanelFocus,
            .normalFont=EditorFontTag(u,NormalFontTag),
            .titleFont=EditorFontTag(u,PanelTitleFontTag),
            .smallFont=EditorFontTag(u,634),
            .disabledFont=EditorFontTag(u,PanelHighlightFontTag), /* F56FA4 */
            .user=u,.panel=WindowPanel,.language=WindowText,.centered=WindowCentered},
        .allowed=m->allowedBuildings,.displayIds=displayIds,.window=u->currentWindow,
        .redraw=&h->graphics.redrawRequested,.popup=&popup,.graphics=&u->graphics,
        .prerequisite=EditorResourceAvailable};
    ScenarioPermissionPanelLive(&c);
    /* Its 0x004264D0 (no-op callback, mode 1) opens the shared popup window. */
    if(popup.currentWindow!=*u->currentWindow) {
        if(u->editorPopup!=NULL) {
            u->editorPopup(u->editorPopupOwner,(int32_t)popup.key);
            h->currentWindowId=*u->currentWindow;
        } else EditorPanelLog(u,"the permission popup");
    }
}
static void EditorGodsBorder(void *p,int32_t style,const EditorGodsButton *b,
    int32_t selected,int32_t dx,int32_t dy) /* 0x004CD1A0 */
{WindowBorderRect(p,style,(const int16_t *)(const void *)b,selected,dx,dy);}
static void EditorGodsText(void *p,int32_t group,int32_t entry,const EditorGodsButton *b,
    int32_t id,uint16_t color,int32_t px,int32_t py,int32_t ox,int32_t oy) /* 0x004D6380 */
{WindowCenteredRect(p,group,entry,(const int16_t *)(const void *)b,id,color,px,py,ox,oy);}
static void DrawEditorGodsPanel(struct WindowsCityUi *u) /* 0x00537260 */
{
    WindowsStartupHost *const h=u->host;
    ScenarioMetadata *const m=EditorMetadata(u);
    if(m==NULL) return;
    const EditorGodsButton *const b=(const EditorGodsButton *)(const void *)
        &u->editorPanelButtons[52];
    const EditorGodsState s={.originX=&h->graphics.uiOriginX,
        .originY=&h->graphics.uiOriginY,.focus=&u->editorPanelFocus,
        .fontTitle=EditorFontTag(u,PanelTitleFontTag),.fontNormal=EditorFontTag(u,NormalFontTag),
        .fontLabel=EditorFontTag(u,PanelLabelFontTag),
        .godsEnabled=(const int16_t *)(const void *)m->godStatus,
        .godsKnown=(const int16_t *)(const void *)m->templeComplexes,
        .enabledButtons=b,.knownButtons=&b[10]};
    const EditorGodsOperations o={.userData=u,.panel=WindowPanel,.text=WindowText,
        .centered=WindowCentered,.border=EditorGodsBorder,.buttonText=EditorGodsText};
    EditorGodsWindowDraw(&s,&o);
}
static void EditorEventBorder(void *p,int32_t style,const EditorButtonRect *b,
    int32_t selected,int32_t dx,int32_t dy)
{WindowBorderRect(p,style,(const int16_t *)(const void *)b,selected,dx,dy);}
static void EditorEventButtonText(void *p,int32_t group,int32_t entry,
    const EditorButtonRect *b,int32_t id,uint16_t color,int32_t px,int32_t py) /* 0x004CD240 */
{
    struct WindowsCityUi *const u=p;
    LabelRenderer labels={0};
    labels.originX=u->host->graphics.uiOriginX;labels.originY=u->host->graphics.uiOriginY;
    const MenuRenderer menu={&labels,u,EditorMenuCentered,EditorMenuBorder};
    MenuDrawCenteredRect(&menu,group,entry,(const MenuRect *)(const void *)b,
        id,color,px,py);
}
static const char *EditorEventType(void *p,int32_t type) /* 0x00448F20 */
{
    struct WindowsCityUi *const u=p;
    return EditorEventTypeName(&u->host->textSelection,type);
}
static void EditorEventSelectText(void *p,int32_t group,int32_t entry) /* 0x004CC110 */
{
    struct WindowsCityUi *const u=p;
    TextSelect(&u->host->textSelection,group,entry);
}
static int32_t EditorEventResourceGroup(void *p,const ScenarioEvent *e)
{(void)p;return (int32_t)EventTypeResourceGroup(e);}
static int32_t EditorEventResourceMinimum(void *p,const ScenarioEvent *e)
{(void)p;return EventTypeResourceMinimum(e);}
static uint8_t EditorEventHasChain(void *p,const ScenarioEvent *e)
{(void)p;return ScenarioEventHasChain(e);}
static uint8_t EditorEventChains(void *p,const ScenarioEvent *e)
{(void)p;return EventTypeChains(e);}
static uint8_t EditorEventHasFollowup(void *p,const ScenarioEvent *e)
{(void)p;return EventHasFollowup(e);}
static uint8_t EditorEventHasAmount(void *p,const ScenarioEvent *e)
{(void)p;return EventTypeHasAmount(e);}
static uint8_t EditorEventResourceEnabled(void *p,const ScenarioEvent *e)
{(void)p;return EventTypeResourceEnabled(e);}
static const char *EditorEventSummary(void *p,const ScenarioEvent *e) /* 0x00448F60 */
{
    struct WindowsCityUi *const u=p;
    const ScenarioEventObject *const o=EditorChunk(u, ChunkEvents);
    const EventSummaryContext c={.events=o->table.events,.eventCount=&o->table.count,
        .currentText=&u->host->textSelection.current,.emptyText="",
        .summary=u->editorEventSummary};
    const EventSummaryOperations ops={.userData=u,.selectText=EditorEventSelectText,
        .resourceGroup=EditorEventResourceGroup,.resourceMinimum=EditorEventResourceMinimum,
        .hasChain=EditorEventHasChain,.chains=EditorEventChains,
        .hasFollowup=EditorEventHasFollowup,.hasAmount=EditorEventHasAmount,
        .resourceEnabled=EditorEventResourceEnabled};
    return EventSummaryText(&c,&ops,e);
}
static void EditorEventString(void *p,const char *text,int32_t x,int32_t y,int32_t id,
    uint16_t color) /* 0x004CC770 */
{WindowString(p,(const uint8_t *)text,x,y,id,color);}
static void EditorEventArrows(void *p,int32_t x,int32_t y,int32_t count) /* 0x00425730 */
{
    struct WindowsCityUi *const u=p;
    ImageButtons(p,x,y,u->editorEventArrows,count);
}
static void EditorEventDot(void *p) /* 0x004484B0 */
{
    struct WindowsCityUi *const u=p;
    const ScenarioEventObject *const o=EditorChunk(u, ChunkEvents);
    const EventListScrollContext c=EditorEventScroll(u,o);
    EventListDrawScrollDot(&c);
}
static void DrawEditorEventList(struct WindowsCityUi *u) /* 0x00448640 */
{
    WindowsStartupHost *const h=u->host;
    const ScenarioEventObject *const o=EditorChunk(u, ChunkEvents);
    if(o==NULL) return;
    const EditorButtonRect *const b=(const EditorButtonRect *)(const void *)
        &u->editorPanelButtons[91];
    const EventListWindowState s={.originX=&h->graphics.uiOriginX,
        .originY=&h->graphics.uiOriginY,.mouseHandled=&u->uiRedraw,
        .focus=&u->editorPanelFocus,.newButton=&b[12],.deleteButton=&b[13],.rows=b,
        .events=o->table.events,.eventCount=&o->table.count,.scroll=&o->listScroll,
        .selectedId=&o->selectedEvent,.fontNormal=EditorFontTag(u,NormalFontTag),
        .fontDim=EditorFontTag(u,PanelAltFontTag),.fontSelected=EditorFontTag(u,PanelLabelFontTag)};
    const EventListWindowOperations ops={.userData=u,.panel=WindowPanel,
        .border=EditorEventBorder,.buttonText=EditorEventButtonText,
        .typeName=EditorEventType,.summary=EditorEventSummary,.text=EditorEventString,
        .imageButtons=EditorEventArrows,.scrollDot=EditorEventDot};
    EventListWindowDraw(&s,&ops);
}
static void EditorKeypadText(void *p,const char *text,int32_t x,int32_t y,int32_t width,
    int32_t id,uint16_t color) /* 0x004CC720 */
{WarningText(p,(const uint8_t *)text,x,y,width,id,color);}
static void EditorKeypadRect(void *p,int32_t x,int32_t y,int32_t w,int32_t h,uint16_t color)
{ViewRect(p,x,y,w,h,color);}
static void DrawEditorKeypad(struct WindowsCityUi *u) /* 0x005309B0 */
{
    WindowsStartupHost *const h=u->host;
    EditorNumericDialog *const n=&u->editorNumeric;
    const KeypadDrawContext c={.active=&n->digits,.value=&n->value,
        .highlight=&u->editorPanelFocus,.font=EditorFontTag(u,PanelTitleFontTag),
        .normalFont=EditorFontTag(u,NormalFontTag),.originX=&h->graphics.uiOriginX,
        .originY=&h->graphics.uiOriginY,
        .labels={"1","2","3","4","5","6","7","8","9","0"},.suffix=" ",.userData=u,
        .panel=WindowPanel,.fill=WindowFill,.rect=EditorKeypadRect,
        .number=ResourceNumberCentered,.text=EditorKeypadText,.centered=WindowCentered};
    UiKeypadDrawLive(&c,n->x,n->y);
}
static void DrawEditorTradeAmounts(struct WindowsCityUi *u) /* 0x00534320 */
{
    WindowsStartupHost *const h=u->host;
    const EmpireObjectRecord *const objects=EditorEmpireObjects(u);
    if(objects==NULL) return;
    const PanelExtensions p={.layout=&u->infoLayout,.text=&u->text,.panel=&u->infoOuter,
        .image=u->images,.resolveFont=ExtensionFont,.fontContext=u,
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY,
        .focused=&u->editorPanelFocus,.fontNormal=EditorFontTag(u,NormalFontTag),
        .fontTitle=EditorFontTag(u,PanelTitleFontTag),
        .iconBase=EditorFontTag(u,PanelResourceImageTag),
        .tradeResources=(const int32_t *)(const void *)WindowsEditorCells()->empireTradeResources,
        .tradeObject=&WindowsEditorCells()->empireObject,.empireObjects=objects};
    UiEmpireTradeResourcePanel(&p);
}
static void EditorPriceBorder(void *p,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t flags,int32_t ox,int32_t oy) /* 0x004D63D0 */
{WindowBorder(p,style,x,y,w,h,flags,ox,oy);}
static void DrawEditorTradePrices(struct WindowsCityUi *u) /* 0x00537CF0 */
{
    WindowsStartupHost *const h=u->host;
    const TradePricePair *const prices=EditorChunk(u, ChunkResourcePrices);
    if(prices==NULL||EditorEmpireObjects(u)==NULL) return;
    /* The defaults button's rectangle 0x005C3D80 is that table row. */
    const EditorPanelRow *const finish=&editorPanelRows[227];
    const TradePricePanelLive c={.draw={.originX=&h->graphics.uiOriginX,
            .originY=&h->graphics.uiOriginY,.focus=&u->editorPanelFocus,
            .normalFont=EditorFontTag(u,NormalFontTag),
            .titleFont=EditorFontTag(u,PanelTitleFontTag),
            .smallFont=EditorFontTag(u,PanelSmallFontTag),
            .user=u,.panel=WindowPanel,.language=WindowText,.centered=WindowCentered},
        .displayIds=editorPriceResources+1,.prices=prices,
        .imageBase=EditorFontTag(u,PanelResourceImageTag),.suffix=" ",.sprite=Sprite,
        .border=EditorPriceBorder,.anySells=EditorAnySells,.anyBuys=EditorAnyBuys,
        .numberCentered=ResourceNumberCentered,.menuBorder=WindowBorderRect,
        .languageRect=WindowTextRect,.finishRect=&finish->left};
    ScenarioTradePricePanelLive(&c);
}
static void HostEditorEventErase(void *p,int32_t id) /* 0x00448E30 on 0x00785D70 */
{
    static EditorEventList list;
    ScenarioEventObject *const o=EditorEventObject(p);
    if(o==NULL) return;
    memcpy(&list,o,offsetof(EditorEventList,currentYear));
    (void)EditorEventErase(&list,id);
    memcpy(o,&list,offsetof(EditorEventList,currentYear));
}
static void EditorEventClose(void *p) /* 0x00448CF0 */
{
    struct WindowsCityUi *const u=p;
    uint8_t redraw=0;
    EventEditorBack((uint8_t)u->editorEventPrevious,u->currentWindow,&redraw);
    if(redraw!=0) u->host->graphics.redrawRequested=1;
    u->host->currentWindowId=*u->currentWindow;
}
static void EditorEventCatalog(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t Font,int32_t color) /* 0x004CCBB0 */
{WindowText(p,group,entry,x,y,Font,(uint16_t)color,0,0);}
static void EditorEventNumberText(void *p,int32_t value,int32_t padding,const char *suffix,
    int32_t x,int32_t y,int32_t Font,int32_t color) /* 0x004CCE00 */
{WindowNumber(p,value,(char)padding,suffix,x,y,Font,(uint16_t)color,0,0);}
static const int16_t *EditorEventRect(const NativeGenericButton *b)
{return &((const GenericButton *)(const void *)b)->bounds.left;}
static void EditorEventEditBorder(void *p,int32_t style,const NativeGenericButton *b,
    int32_t selected,int32_t dx,int32_t dy) /* 0x004CD1A0 */
{WindowBorderRect(p,style,EditorEventRect(b),selected,dx,dy);}
static void EditorEventEditText(void *p,int32_t group,int32_t entry,
    const NativeGenericButton *b,int32_t Font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD240 */
{
    EditorEventButtonText(p,group,entry,(const EditorButtonRect *)(const void *)
        EditorEventRect(b),Font,(uint16_t)color,dx,dy);
}
static void EditorEventEditTextLeft(void *p,int32_t group,int32_t entry,
    const NativeGenericButton *b,int32_t Font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD1F0 */
{
    const struct WindowsCityUi *const u=p;
    const int16_t *const r=EditorEventRect(b);
    EditorEventCatalog(p,group,entry,r[0]+u->host->graphics.uiOriginX+dx,
        r[1]+u->host->graphics.uiOriginY+dy,Font,color);
}
static void EditorEventEditNumber(void *p,int32_t value,int32_t padding,const char *suffix,
    const NativeGenericButton *b,int32_t Font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD2E0 */
{
    const struct WindowsCityUi *const u=p;
    const int16_t *const r=EditorEventRect(b);
    ResourceNumberCentered(p,value,(char)padding,suffix,r[0]+u->host->graphics.uiOriginX+dx,
        r[1]+u->host->graphics.uiOriginY+dy,(int32_t)r[2]-r[0],Font,(uint16_t)color);
}
static void EditorEventEditNumberLeft(void *p,int32_t value,int32_t padding,const char *suffix,
    const NativeGenericButton *b,int32_t Font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD290 */
{SummaryNumberRect(p,value,padding,suffix,EditorEventRect(b),Font,color,dx,dy);}
static void EditorEventEditYear(void *p,int32_t flag,int32_t year,
    const NativeGenericButton *b,int32_t Font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD340 */
{
    const struct WindowsCityUi *const u=p;
    const int16_t *const r=EditorEventRect(b);
    EditorDrawYear(p,flag,year,r[0]+u->host->graphics.uiOriginX+dx,
        r[1]+u->host->graphics.uiOriginY+dy,Font,(uint16_t)color);
}
#define EDITOR_EVENT_TEST(name,query) \
    static uint8_t name(void *p,const ScenarioEvent *e){(void)p;return (uint8_t)query(e);}
EDITOR_EVENT_TEST(editorEventIsFestival,EditorEventHasPhraseList)        /* 0x00449690 */
EDITOR_EVENT_TEST(editorEventRequestOrGift,EventTypeChains)               /* 0x004496B0 */
EDITOR_EVENT_TEST(editorEventSubtypes,EditorEventHasSubtype)               /* 0x00449640 */
EDITOR_EVENT_TEST(editorEventUsesRoute,EventTypeUsesCity)                 /* 0x00449370 */
EDITOR_EVENT_TEST(editorEventRouteKind,EventTypeIsInvasion)               /* 0x00449380 */
EDITOR_EVENT_TEST(editorEventAmount,EventTypeHasAmount)                    /* 0x00449620 */
EDITOR_EVENT_TEST(editorEventInvasion,EventIsInvasionKind)                 /* 0x00449630 */
EDITOR_EVENT_TEST(editorEventUsesResource,EventTypeResourceEnabled)       /* 0x004493B0 */
EDITOR_EVENT_TEST(editorEventMonths,EventHasMonths)                         /* 0x004495D0 */
EDITOR_EVENT_TEST(editorEventPhrase,EditorEventHasPhraseNumber)           /* 0x00449660 */
EDITOR_EVENT_TEST(editorEventChainTest,ScenarioEventHasChain)             /* 0x004495F0 */
EDITOR_EVENT_TEST(editorEventMilitary,EventHasFollowup)                     /* 0x00449600 */
#undef EDITOR_EVENT_TEST
static int32_t EditorEventGroup(void *p,const ScenarioEvent *e)
{(void)p;return EventSubtypeGroup(e);} /* 0x00449B30 */
static int32_t EditorEventResourcesGroup(void *p,const ScenarioEvent *e)
{(void)p;return (int32_t)EventTypeResourceGroup(e);} /* 0x004495C0 */
static uint8_t EditorEventResourceTest(void *p,const ScenarioEvent *e,int32_t resource)
{(void)p;return (uint8_t)EventResourceInRange(e,resource);} /* 0x00449550 */
static uint8_t EditorEventLinkTest(void *p,const ScenarioEvent *e,int32_t linked) /* 0x004496D0 */
{
    const ScenarioEventObject *const o=EditorEventObject(p);
    return o!=NULL?(uint8_t)EventLinkDistinctResult(o->table.events,
        (size_t)o->table.count,e,linked):0;
}
static void DrawEditorEventWindow(struct WindowsCityUi *u) /* 0x0044AAF0 */
{
    WindowsStartupHost *const h=u->host;
    ScenarioEventObject *const o=EditorEventObject(u);
    const ScenarioMetadata *const m=EditorMetadata(u);
    if(o==NULL||m==NULL) return;
    const EventEditContext c={.events=o->table.events,.eventCount=&o->table.count,
        .selected=&o->selectedEvent,.originX=&h->graphics.uiOriginX,
        .originY=&h->graphics.uiOriginY,.textWidth=h->textInput.drawing.cursorX,
        .focus=&u->editorPanelFocus,
        .buttons=(const NativeGenericButton *)(const void *)&u->editorPanelButtons[228],
        .numberSuffix=" ",.startYear=&m->startYear,.font=EditorFontTag(u,NormalFontTag),
        .titleFont=EditorFontTag(u,PanelTitleFontTag)};
    const EventEditOperations p={.userData=u,.deleteEvent=HostEditorEventErase,
        .close=EditorEventClose,.outerPanel=WindowPanel,.drawCatalog=EditorEventCatalog,
        .drawNumber=EditorEventNumberText,.drawCatalogCentered=EditorMenuCentered,
        .border=EditorEventEditBorder,.buttonText=EditorEventEditText,
        .buttonTextLeft=EditorEventEditTextLeft,.buttonNumber=EditorEventEditNumber,
        .buttonNumberLeft=EditorEventEditNumberLeft,.buttonYear=EditorEventEditYear,
        .isFestival=editorEventIsFestival,.isRequestOrGift=editorEventRequestOrGift,
        .hasSubtypes=editorEventSubtypes,.usesRoute=editorEventUsesRoute,
        .hasRouteKind=editorEventRouteKind,.hasAmount=editorEventAmount,
        .isInvasion=editorEventInvasion,.usesResource=editorEventUsesResource,
        .isRequestOrInvasion=editorEventMonths,.hasPhrase=editorEventPhrase,
        .hasChain=editorEventChainTest,.isMilitary=editorEventMilitary,
        .subtypeGroup=EditorEventGroup,.resourceGroup=EditorEventResourcesGroup,
        .resourceInRange=EditorEventResourceTest,.linkDistinct=EditorEventLinkTest};
    EventEditWindowDraw(&c,&p);
}
static void DrawEditorPanel(struct WindowsCityUi *u)
{
    if(!u->editorPanelsReady) EditorPanelsInitialize(u);
    switch(*u->currentWindow) {
    case WindowEditorStartYear: case WindowEditorFlood: DrawEditorValuesPanel(u); break;
    case WindowEditorAllowedBuildings: DrawEditorPermissionPanel(u); break;
    case WindowEditorGods: DrawEditorGodsPanel(u); break;
    case WindowEditorMonuments: DrawEditorMonumentPanel(u); break;
    case WindowEditorEventList: DrawEditorEventList(u); break;
    case WindowEditorWinCriteria: DrawEditorGoalsPanel(u); break;
    case WindowEditorSettings: DrawEditorSettingsPanel(u); break;
    case EditorNumericWindow: DrawEditorKeypad(u); break;
    case WindowEditorTradeAmounts: DrawEditorTradeAmounts(u); break;
    case WindowEditorTradePrices: DrawEditorTradePrices(u); break;
    case WindowEditorEvent: DrawEditorEventWindow(u); break;
    default: break;
    }
}
static int32_t EditorPanelFrameInput(struct WindowsCityUi *u)
{
    const EditorPanelWindow *const w=HostEditorPanelWindow(*u->currentWindow);
    return w!=NULL?EditorPanelInput(u,w):0;
}
/* The right-press return: the numeric dialog's stored window 0x00605980,
   0x00448CF0 for the event window, otherwise the window's fixed return. */
static uint8_t EditorPanelBack(struct WindowsCityUi *u,uint8_t window)
{
    if(window==EditorNumericWindow) return (uint8_t)u->editorNumeric.returnWindow;
    if(window==WindowEditorEvent) {
        uint8_t next=window,redraw=0;
        EventEditorBack((uint8_t)u->editorEventPrevious,&next,&redraw);
        return next;
    }
    const EditorPanelWindow *const w=HostEditorPanelWindow(window);
    return w!=NULL?w->back:WindowCity;
}
