#pragma once
#include "rendering/ImageDraw.h"
#include "scenario/SavedSceneStorage.h"
#include "ui/BuildMenu.h"
#include "runtime/CityView.h"
#include "runtime/CameraScroll.h"
#include "ui/SidebarBackground.h"
#include "ui/CityMapInput.h"
#include "ui/GenericButtonFocus.h"
#include "ui/BitmapFont.h"
#include "scenario/PlayerRecord.h"
#include "commerce/EmpireQueries.h"

struct WindowsStartupHost;
struct WindowsCityUi;
struct MissionScene;
struct RichTextState;
struct CityRenderContext;
struct PopupWindowState;
struct MessageDialogLiveCloseContext;
struct CityMessageQueueContext;
typedef struct WindowsCityUiScene {
    const SavedSceneStorage *saved;
    const CityViewContext *view;
    const BuildMenuContext *buildMenu;
    const int32_t *overlay,*messageCount,*problemCount;
    uint16_t *tint; /* actual mutable70E120, distinct from font color */
    struct MissionScene *scene;
    struct RichTextState *textMetrics; /* shared briefing/UI E207xx */
    int32_t *minimapDirty; /* the simulation's 0x00F53FD0, or NULL without one */
    /* 0x0070E3E4/0x0070E3E0: the walker draw's selected-actor position. */
    const int32_t *selectedWalkerX,*selectedWalkerY;
    const uint8_t *gamePaused;     /* 0x00E38E60, toggled by the P key */
    const uint8_t *royalTombTool; /* 0x006DE514, the royal tomb placement tool */
    /* 0x00BC968C/0x00BC9694: the sidebar undo button is enabled when both
       are set; NULL keeps the UI's own cells (no simulation). */
    int32_t *undoReady,*undoAvailable;
} WindowsCityUiScene;
/* Actual locked frame and live scene inputs. The current scene adapter
 * supports the normal mission view and its overlays; the editor fails. */
int32_t WindowsCityUiBeginFrame(struct WindowsStartupHost *,
    ImageDrawContext *,const WindowsCityUiScene *,
    uint8_t *windowId,const int32_t *imageGroupFirst);
void WindowsCityUiDrawForeground(struct WindowsStartupHost *);
/* Complete normal, nonmodal Window2 owner: Native51FD60 over the live city,
 * sidebar, image tables, viewport and startup-measured E39104 duration. */
uint8_t WindowsCityUiSidebarSlide(
    struct WindowsStartupHost *,struct CityRenderContext *);
void WindowsCityUiSidebarSlideInput(
    struct WindowsStartupHost *,int32_t mouseX,int32_t mouseY,
    const CameraScrollInput *,const CameraScrollContext *);
/* The live sidebar background owner, or 0 before the city UI is opened. */
int32_t WindowsCityUiSidebar(struct WindowsStartupHost *,
    const SidebarBackgroundState **state,
    const SidebarBackgroundOperations **operations);
void WindowsCityUiRelease(struct WindowsStartupHost *);
/* 0x00F53F78, the sidebar-collapsed cell; NULL before the city UI exists,
   whose zero start it then still has. */
const int32_t *WindowsCityUiCollapsedCell(struct WindowsStartupHost *);
/* 0x00775680, the minimap show-all byte F12 toggles; NULL before the city UI. */
uint8_t *WindowsCityUiShowAllCell(struct WindowsStartupHost *);
/* The building-info window state 0x00EADCB8 (orders shown 0x00EADCC0, the
   panel warship/transport/formation ids 0x00EADCC4/C8/CC, the panel kind
   0x00EADD50 and the shown building 0x00EADD6C); NULL before the city UI. */
struct BuildingInfoLiveState;
struct BuildingInfoLiveState *WindowsCityUiInfoState(
    struct WindowsStartupHost *);
int32_t WindowsCityUiNavigation(struct WindowsStartupHost *,
    int32_t mouseX,int32_t mouseY,uint8_t leftDown,uint8_t rightWentDown);
/* The minimap part of the navigation (0x00406190 and 0x004061E0 while the
   sidebar is expanded), as the unit command windows run it. Returns 1 when
   the minimap took the click. */
int32_t WindowsCityUiMinimapInput(struct WindowsStartupHost *,
    int32_t mouseX,int32_t mouseY,uint8_t leftDown,uint8_t rightWentDown);
/* Native 4D8310 owner for windows 1,3,6. Returns 1 only when the dispatcher
   handled the frame. While any dispatcher member lacks a real host owner it
   returns 0 without calling the dispatcher, and the caller keeps the legacy
   navigation path. */
struct WindowsSimulation;
struct WindowsCityConstruction;
int32_t WindowsCityUiIngameDispatch(struct WindowsStartupHost *,
    int32_t mouseX,int32_t mouseY,const CameraScrollInput *,
    const CameraScrollContext *,const CityMapInputContext *,
    int32_t *constructionPlaceOk,const struct WindowsSimulation *simulation,
    struct WindowsCityConstruction *construction);
/* Actual Native empty-terrain path; unsupported building/walker/action
 * providers are reported as unavailable, never replaced by success callbacks.
 * open returns-1 for an unavailable domain;0/1 are the actual initializer result. */
int32_t WindowsCityUiOpenEmptyTerrain(struct WindowsStartupHost *,
    struct MissionScene *,struct WindowsSimulation *,
    struct WindowsCityConstruction *,const int32_t *tileX,const int32_t *tileY);
int32_t WindowsCityUiEmptyInfoInput(struct WindowsStartupHost *);
int32_t WindowsCityUiDrawEmptyInfo(struct WindowsStartupHost *,
    struct CityRenderContext *);
/* The frame tail of 0x004D6B60 after the foreground: the top bar 0x0051F0A0
   and the message count 0x0051F680, for windows drawn outside
   WindowsCityUiDrawForeground. */
void WindowsCityUiDrawTopbar(struct WindowsStartupHost *);
/* Fill the shared window draw operations (advisor and dialog pages) with the
   city UI's live owners. Returns 0 before the city UI exists. */
struct WindowDrawOperations;
int32_t WindowsCityUiBindWindowDraw(struct WindowsStartupHost *host,
    struct WindowDrawOperations *operations);
/* Native 0x004E2720: the tutorial hint strip and the city warnings, drawn
   after the top bar and the sidebar. window is the native E38DDA. */
struct BriefingHintContext;
/* Native 0x00536710, the large animated label strip. */
void WindowsCityUiDrawLargeLabel(struct WindowsStartupHost *host,int32_t id,
    int32_t x,int32_t y,int32_t widthBlocks,int32_t type);
void WindowsCityUiDrawWarnings(struct WindowsStartupHost *host,
    struct WindowsSimulation *simulation,const uint8_t *window,
    const struct BriefingHintContext *hint);
/* Native 0x004E2AB0 on the warnings the city frame bound (the P key). */
void WindowsCityUiClearWarnings(struct WindowsStartupHost *host);
/* The trade advisor scroll 0x0040C760 with the key's direction in the
   button parameter. */
void WindowsCityUiTradeAdvisorScroll(struct WindowsStartupHost *host);
/* Runs a building-info action of the bound panel for the window keys. */
void WindowsCityUiRunInfoAction(struct WindowsStartupHost *host,
    uint32_t nativeToken);
/* Fill the draw owners of the popup window 0x3F (0x00425570/0x00425640): panel
   0x00536820, catalog text 0x004CCB30/0x004CCFD0, width 0x004CC6C0 and the image
   buttons 0x00425730. The caller supplies buttonsMouse (0x00425990). */
struct PopupMessageOperations;
int32_t WindowsCityUiBindPopupMessage(struct WindowsStartupHost *host,
    struct PopupMessageOperations *operations);

/* Shared graph/image/text state for the population advisor's existing C
 * graph bodies. The caller owns the scene values and the stable number view. */
struct AdvisorGraphsLive;
struct BitmapTextCenteredNativeContext;
int32_t WindowsCityUiBindAdvisorGraphs(struct WindowsStartupHost *host,
    struct AdvisorGraphsLive *graphs,
    struct BitmapTextCenteredNativeContext *number);
void WindowsCityUiDrawYear(struct WindowsStartupHost *host,
    int32_t mode,int32_t year,int32_t x,int32_t y,int32_t fontId,uint16_t color);
struct RatingsAdvisorLive;
struct TabStripContext;
struct SpriteColumnContext;
int32_t WindowsCityUiBindRatingsAdvisor(struct WindowsStartupHost *host,
    struct RatingsAdvisorLive *ratings,struct TabStripContext *tabs,
    struct SpriteColumnContext *columns);

/* Native 0x004CCC30 and 0x004D6160 over the city UI's text owners. */
void WindowsCityUiDrawAmount(struct WindowsStartupHost *host,int32_t group,
    int32_t entry,int32_t value,int32_t x,int32_t y,int32_t fontId,uint16_t color);
/* World map (window 0x14) services: inset 0x004CD890, dash blink 0x004CD810,
   dashed rectangle 0x004CD710 and catalog entry width 0x004CC6C0. */
void WindowsCityUiDrawInsetRect(struct WindowsStartupHost *host,int32_t x,
    int32_t y,int32_t width,int32_t height);
void WindowsCityUiDashBlink(struct WindowsStartupHost *host);
void WindowsCityUiDrawDashedRect(struct WindowsStartupHost *host,int32_t x,
    int32_t y,int32_t width,int32_t height);
int32_t WindowsCityUiEntryWidth(struct WindowsStartupHost *host,int32_t group,
    int32_t entry,int32_t fontId);
/* Window 0x26 (trade route opened) background 0x00525B90 for the city
   `*cityIndex` of the empire cities 0x0077DE00. */
struct EmpireCityRecord;
void WindowsCityUiDrawTradeRouteOpened(struct WindowsStartupHost *host,
    const struct EmpireCityRecord *cities,const int32_t *cityIndex);
struct CoverageAdvisorLive;
int32_t WindowsCityUiBindCoverageAdvisor(struct WindowsStartupHost *host,
    struct CoverageAdvisorLive *advisor);
void WindowsCityUiDrawStrip(struct WindowsStartupHost *host,int32_t x,
    int32_t y,int32_t count);
void WindowsCityUiDrawNumberCentered(struct WindowsStartupHost *host,
    int32_t value,char prefix,const char *suffix,int32_t x,int32_t y,int32_t width,
    int32_t fontId,uint16_t color);
void WindowsCityUiDrawMultiline(struct WindowsStartupHost *host,int32_t group,
    int32_t entry,int32_t x,int32_t y,int32_t width,int32_t fontId,uint16_t color,
    int32_t originX,int32_t originY);
/* Overseers rows (0x0040A0E0) call this hook with the button parameter set. */
/* The building info buttons 0x0040AA50, 0x0040AD30 and 0x004E2360: the
   advisors' popup 0x004264D0, message dialog close 0x004C7F30, the message
   queue and the advisor panel origin 0x00F53F0C/0x00F53F08. */
void WindowsCityUiBindInfoDialogs(struct WindowsStartupHost *h,
    struct PopupWindowState *popup,const struct MessageDialogLiveCloseContext *dialogClose,
    const struct CityMessageQueueContext *messages,int32_t *panelX,int32_t *panelY);
void WindowsCityUiBindAdvisorHook(struct WindowsStartupHost *host,
    void (*openAdvisor)(void *userData),void *userData);
/* The editor sidebar's Kingdom button 0x0040B590 enters the empire editor
   with these cells (NULL leaves it unbound). */
struct EditorCityRouteLiveContext;
void WindowsCityUiBindEditorRoute(struct WindowsStartupHost *host,
    const struct EditorCityRouteLiveContext *route);
/* The editor windows' message popups 0x004264D0 (callback 0x0051F780, mode
   1) through the owner of the popup window; NULL leaves them logged. */
void WindowsCityUiBindEditorPopup(struct WindowsStartupHost *host,
    void (*open)(void *owner, int32_t message), void *owner);
/* The keypad keys of the window procedure while window 0x0E is open: a
   digit (0x004035A0 with the button parameter 0x00D3B198 set to it), Delete
   (0x00403770) and Return (0x004035F0). */
typedef enum WindowsKeypadKey {
    WindowsKeypadDigit, WindowsKeypadCancel, WindowsKeypadConfirm
} WindowsKeypadKey;
void WindowsCityUiEditorKeypadKey(struct WindowsStartupHost *host,
    WindowsKeypadKey key);
/* The editor keypad's empire slot confirmation 0x00444270 (its mode 2). */
void WindowsCityUiBindEmpireLoad(struct WindowsStartupHost *host,
    void (*load)(void *owner, int32_t slot), void *owner);
/* The empire editor's resource rows over the city UI's list and warning:
   0x00442A40 checks object `index`'s rows (the warning opens window 0x47);
   the rows 0x00408610/0x00408840/0x00408920 open the resource list. */
void WindowsCityUiEditorValidateResources(struct WindowsStartupHost *host,
    int32_t index);
typedef enum WindowsEditorResourceRow {
    EditorResourceRowSold,   /* 0x00408610, our city's sold rows */
    EditorResourceRowBought, /* 0x00408840 */
    EditorResourceRowSecond  /* 0x00408920 */
} WindowsEditorResourceRow;
void WindowsCityUiEditorResourceRow(struct WindowsStartupHost *host,
    WindowsEditorResourceRow row);
/* The editor keypad (window 0x0E) over the frozen frame of another editor
   window: 0x00403790 without a completion, otherwise 0x004038E0, 0x00403800
   or the 16-bit form for the target width 1, 4 or 2. The completion runs
   with its data when the value is confirmed. */
void WindowsCityUiEditorKeypad(struct WindowsStartupHost *host,
    int32_t x, int32_t y, int32_t width, uint8_t *target8, int16_t *target16,
    int32_t *target32, void (*completion)(void *data), void *completionData);
/* The shared rich-text metrics (native E207xx) of the live city frame, the
   native D3B5BC image-height cell, and the 0x004CC720/0x004CD010 string
   leaves over the city UI's fonts. NULL before the city UI exists. */
struct RichTextState;
struct RichTextState *WindowsCityUiRichText(
    struct WindowsStartupHost *host);
int16_t *WindowsCityUiImageHeightCell(
    struct WindowsStartupHost *host);
void WindowsCityUiDrawCenteredString(struct WindowsStartupHost *host,
    const uint8_t *text,int32_t x,int32_t y,int32_t width,int32_t fontId,uint16_t color);
void WindowsCityUiDrawWrappedString(struct WindowsStartupHost *host,
    const uint8_t *text,int32_t x,int32_t y,int32_t width,int32_t fontId,uint16_t color);
/* File rows 3..5 (0x00402450/0x00402540/0x00402630) call this hook with the
   native dialog mode: 0 save, 1 load, 2 delete. */
void WindowsCityUiBindFileDialogHook(struct WindowsStartupHost *host,
    void (*openFileDialog)(void *userData,int32_t mode),void *userData);
/* File row 2 (0x00418510): the campaign replay owner, bound by the host that
   owns the campaign state. */
void WindowsCityUiBindReplayHook(struct WindowsStartupHost *host,
    void (*missionReplay)(void *userData),void *userData);
/* File row 0 (0x004023A0): the cells and front-end owners restart uses. The
   scene's cells come from the runtime; the city UI binds its own (0x00BC9694
   and the editor flag) each frame. NULL without a city UI. */
struct WindowsMenuRestartCells;
struct WindowsMenuRestartCells *WindowsCityUiRestartCells(
    struct WindowsStartupHost *host);
/* Live leaves for the window 5 controls 0x004C7340: the UI redraw byte
   0x00E38DC9, the shared image-button draw state and a font by native id. */
uint8_t *WindowsCityUiRedrawCell(struct WindowsStartupHost *host);
/* 0x007056B8, the hovered image-button id of the live city tooltip. NULL
   without a city UI, so the caller keeps its own cell for the menu path. */
int32_t *WindowsCityUiTooltipFocusCell(
    struct WindowsStartupHost *host);
/* The sidebar message cells 0x004E1620 runs on (bound by the city input
   frame), or NULL before the first complete bind. */
struct CityPendingMessageContext;
const struct CityPendingMessageContext *WindowsCityUiPendingMessages(
    struct WindowsStartupHost *host);
ImageButtonDrawState *WindowsCityUiImageButtonDraw(
    struct WindowsStartupHost *host);
const BitmapFont *WindowsCityUiFont(
    struct WindowsStartupHost *host,int32_t fontId);
/* 0x00536990, the panel interior texture over the outer panel group 0x00F5683C. */
void WindowsCityUiDrawPanelPattern(struct WindowsStartupHost *host,
    int32_t x,int32_t y,int32_t width,int32_t height);
/* 0x004DDDC0, the city repaint behind a dialog or the editor sidebar. Its
   renderer context belongs to the mission runtime, which binds this for the
   frames it owns and clears it when the mission is released. */
void WindowsCityUiBindCityRender(struct WindowsStartupHost *host,
    void (*cityRender)(void *userData),void *userData);

/* Advisor page 6: header 0x00559E10 owners and the resource list 0x0055A0E0 adapters
   (square buttons 0x00425E80/0x00425C40/0x004256A0, scroll action 0x0040C760,
   scroll bar 0x0055A060). */
struct PanelExtensions;
struct WindowExtensionsLive;
struct ResourceListLive;
struct PlayerListScroll;
int32_t WindowsCityUiBindPanelExtensions(struct WindowsStartupHost *host,
    struct PanelExtensions *panel,struct WindowExtensionsLive *page);
int32_t WindowsCityUiBindResourceList(struct WindowsStartupHost *host,
    struct ResourceListLive *list,struct PlayerListScroll *scroll);
/* Advisor page 11: footer 0x00528F10 adapters and the border 0x005292B0. */
struct AdvisorFestivalLive;
struct AdditionalBorderBindings;
int32_t WindowsCityUiBindFestival(struct WindowsStartupHost *host,
    struct AdvisorFestivalLive *festival,struct AdditionalBorderBindings *border);
/* Window 0x50 background 0x00538850 (god help) over the city UI's owners. */
void WindowsCityUiDrawGodHelp(struct WindowsStartupHost *host,
    const int32_t *buttonParameter,const int32_t *panelX,const int32_t *panelY);
/* Advisor page 13: number rect 0x004CD290 and the divide-fault adapter. */
struct CitySummaryLive;
int32_t WindowsCityUiBindSummary(struct WindowsStartupHost *host,
    struct CitySummaryLive *summary);
/* Advisor page 14 background (0x0052B520) owners. */
struct AdvisorPanelLive;
int32_t WindowsCityUiBindAdvisorPanel(struct WindowsStartupHost *host,
    struct AdvisorPanelLive *panel);
struct SquareButtonRecord;
/* Square buttons 0x00425E80/0x00425C40/0x004256A0 on the shared state; input sets
   the button parameter, then calls action with the record's token. */
void WindowsCityUiSquareFocus(struct WindowsStartupHost *host,int32_t x,
    int32_t y,const struct SquareButtonRecord *buttons,int32_t count,int32_t first);
/* The focused square button id (0x007056B0), or NULL without the city UI. */
const int32_t *WindowsCityUiSquareFocusId(const struct WindowsStartupHost *host);
int32_t WindowsCityUiSquareInput(struct WindowsStartupHost *host,int32_t x,
    int32_t y,struct SquareButtonRecord *buttons,int32_t count,
    void (*action)(void *userData,uint32_t token),void *userData);
void WindowsCityUiSquareDraw(struct WindowsStartupHost *host,int32_t x,
    int32_t y,const struct SquareButtonRecord *buttons,int32_t count);
/* Native 0x005271F0 (window 7 foreground case 7) over the info layout border owner;
   focus 7056C8, previous 5F825C. */
void WindowsCityUiTwoButtonFocus(struct WindowsStartupHost *host,
    const int32_t *focus,int32_t *previousFocus,const int32_t *panelX,const int32_t *panelY);
/* The single 0x005C8D38 tax-arrow cell shared by the info panel and finance page 12;
   NULL before the city UI exists. */
struct SquareButtonRecord *WindowsCityUiTaxArrows(struct WindowsStartupHost *host);
/* Native 0x004D8310 input for the option windows 0x56 (game), 0x0b (sound)
   and 0x0c (speed): the pinned row and arrow tables over the C owners of
   their callbacks. Returns 1 when the window is one of the three. */
int32_t WindowsCityUiOptionsInput(struct WindowsStartupHost *host,
    int32_t mouseX,int32_t mouseY);
int32_t WindowsCityUiOwnsOptionWindow(uint8_t window);
/* The editor windows the map dialog opens (0x16, 0x19, 0x1B, 0x1C, 0x25,
   0x27, 0x46, 0x4B): the right-press return of 0x004D8310 only. Returns 1
   when the editor flag is set and the window is one of them. */
int32_t WindowsCityUiEditorWindowInput(struct WindowsStartupHost *host);
int32_t WindowsCityUiOwnsEditorWindow(uint8_t window);

/* Generic focus 0x00426450 and layout 0x004D6740; returns the 7056C8 value. */
struct GenericButton;
/* Window 8, the overlay menu (native 0x004D8C00); returns 0 for other windows. */
int32_t WindowsCityUiOverlayMenuInput(struct WindowsStartupHost *host,
    int32_t mouseX,int32_t mouseY);
int32_t WindowsCityUiGenericFocus(struct WindowsStartupHost *host,int32_t x,
    int32_t y,struct GenericButton *buttons,int32_t count,uint8_t windowKey);

/* Mouse help. The input prefix of 0x004D8310 clears 0x007056B8/0x007056B0/
   0x007056A8 and copies the cursor to E38E2C/E38E28; 0x00425BC0 then marks the
   hovered image button in 0x007056B8. */
struct ImageButtonRecord;
struct EmpireTradeTooltipView;
void WindowsCityUiTooltipInputPrefix(struct WindowsStartupHost *host);
void WindowsCityUiImageTooltip(struct WindowsStartupHost *host,int32_t x,
    int32_t y,const struct ImageButtonRecord *buttons,int32_t count,int32_t first);
/* The window owner's cells the hover 0x004C8750 reads besides the shared ones. */
typedef struct WindowsTooltipOwner {
    const int32_t *focus;       /* 0x007056C8, the focused generic button */
    const int32_t *advisor;     /* 0x00605A44 */
    const int32_t *originX,*originY; /* 0x00E38DA8/E38DA4 */
    /* Window 0x14: the trade rows under the cursor (0x004C9340). */
    struct EmpireTradeTooltipView *trade;
    const void *empireObjects; /* the saved empire objects, EmpireObjectRecord view */
    const int32_t *selectedObject; /* 0x00784F14 */
    /* Window 0x15: the editor's object 0x0077591C and its price rows
       (0x004C95D0): the city's sold rows 0x005C3EC0 and trade rows 0x005C4048. */
    const int32_t *editorObject;
    const struct GenericButton *editorSoldRows,*editorTradeRows;
    const uint16_t *gods;       /* 0x007848E2, five words (festival rows) */
    const CityRecord *players;     /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    /* Window 1: the editor cells, the tile under the cursor and the city grids. */
    const int32_t *editorActive,*editorPreview; /* 0x00605A3C, 0x00605A38 */
    const int32_t *scenarioMode; /* 0x00E38EBC */
    const int32_t *hoverTile,*overlay; /* 0x00BCA2C4, 0x00E94E0C */
    const int16_t *walkerGrid,*buildingGrid; /* 0x00B350DC, 0x00B4E6FC */
    const uint32_t *terrainGrid; /* 0x00AF598C */
    const struct WalkerRecord *walkers; /* 0x00BCD5F8 */
    const struct BuildingRecord *buildings; /* 0x007999D8 */
    /* The overlay help 0x004C9750: fertility, desirability and the trade
       context the food overlay tests imports with. */
    const uint8_t *fertility; /* 0x00A5D4CC */
    const int8_t *desirability; /* 0x00AC2D4C */
    const struct EmpireSupplyContext *supply;
    /* Window 7 panel 3 (0x004CB300): the luxury goods counter 0x00559FC0. */
    const struct LuxuryGoodsContext *luxury;
} WindowsTooltipOwner;
/* The tail of the frame 0x004D6B60: the hover 0x004C8750, then, with a text
   in D3A6E4, the active tooltip 0x004CABD0 and the commit 0x004CA930. */
void WindowsCityUiTooltipFrame(struct WindowsStartupHost *host,
    const WindowsTooltipOwner *owner);

/* The text owners of the debug panels (0x00534610, 0x00534DF0, 0x00535080,
   0x00536120). Returns 0 before the city UI exists. */
struct DebugInfoText;
struct PanelBlocksContext;
int32_t WindowsCityUiBindDebugText(struct WindowsStartupHost *host,
    struct DebugInfoText *text,struct BitmapTextCenteredNativeContext *centered,
    struct PanelBlocksContext *panel);
