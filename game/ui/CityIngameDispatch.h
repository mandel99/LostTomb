#pragma once

#include "ui/BuildMenu.h"
#include "ui/CityInputActions.h"
#include "ui/CityMapInput.h"
#include "ui/ConstructionFinish.h"
#include "ui/MenuDropdownInput.h"
#include "ui/AdvisorOpen.h"
#include "building/ConstructionPreview.h"
#include "monuments/ImageUpdates.h"
#include "runtime/CameraScroll.h"
#include "runtime/SoundEffectRequest.h"
#include "scenario/TutorialMessages.h"
#include "scenario/PlayerRecord.h"

typedef struct CityBuildPopupSize {
    int32_t yOffset, width;
} CityBuildPopupSize;

/* Rows covered by the popup geometry table (native 5CF63C, entries 0..24). */
#define BuildPopupRows 31

/* Every pointer borrows its actual scene owner. In particular menu's selected
   category, construction's tool/window/drag fields, and the table's button
   parameter must be shared with the image/generic action adapters. */
typedef struct CityBuildSelectionContext {
    BuildMenuContext *menu;
    const ConstructionInputContext *construction;
    ConstructionRequirements *requirements;
    ConstructionTerrainRule *terrainRule;
    uint32_t *buttonParameter; /* 0x00D3B198 */
    const CityBuildPopupSize *popupSizes; /* 0x005CF63C, indexed by count */
    int32_t *popupCount, *popupYOffset, *popupWidth; /* 0x007056F0/E8/E4 */
    const int32_t *housesFrozen; /* 0x00978D70, HousesFrozenState */
    const int32_t *currentTick, *orientation; /* 0x00E92E0C/BCA2E0 */
    uint32_t *selectionTick, *variation; /* 0x00BC9710/14 */
    uint32_t *selectedCell, *anchorCell; /* 0x00BCA300/BCA2C4 */
    uint8_t *selectionLocked; /* 0x00605A5C */
    int32_t *editorCategory, *editorBrushSize, *editorEntryPoint; /* 0x00605A30/34/2C */
    int32_t *editorInvasionPoint, *editorSpecialPoint; /* 0x00605A28/24 */
    int32_t *editorRiverPoint, *editorOtherPoint; /* 0x00605A1C/20 */
    int16_t *editorAnimal; /* 0x00784B94 */
    int32_t *obeliskSize, *pyramidChoice; /* 0x005E6970/576144 */
    const int16_t *goalDefinitionIds; /* 0x00784DE0; choice is one based */
    CityRecord *cities;
    const SpriteLibraryLoadContext *spriteLibraries;
    const char *const (*sphinxStageLibraryNames)[3];
    const char *sphinxFixedLibraryName;
} CityBuildSelectionContext;

/* Complete ordinary C owners of native 403D70,403F10,405200. The two scalar
   dimensions retain the native table order; no geometry is invented here.
   Native producers supply categories 0..37 and previous rows -1..29. */
void CitySidebarBuildClick(const CityBuildSelectionContext *);
int32_t CityBuildMenuNextItem(BuildMenuContext *,
    int32_t category, int32_t previous);
void CityBuildMenuSetType(const CityBuildSelectionContext *);

typedef struct CityBuildMenuInputContext {
    const CityBuildSelectionContext *selection;
    const int32_t *expandedX, *collapsedX, *sidebarCollapsed;
    const int32_t *labelWidth, *mouseX, *mouseY; /* 0x00E94DAC/E38E34/30 */
    const uint8_t *leftPressed;
    /* Geometry projected from the actual thirty native 28-byte rows. */
    const MenuRect *rectangles;
    GenericButtonFocusState *focus;
    int32_t *focusedButton; /* 0x007056C8 */
} CityBuildMenuInputContext;

/* Complete native 403E00. Selection and return value are one based, while
   next_item returns the native zero-based enabled row. */
uint32_t CityBuildMenuHandleInput(
    const CityBuildMenuInputContext *);

typedef struct CitySidebarActionContext {
    uint8_t *currentWindow, *redraw; /* 0x00E38DDA, 0x00E38DCA */
    int32_t *slideStep; /* 0x00F53F7C */
    CityViewContext *view;
    SoundEffectRequestState *sound;
    const DigitalSoundDeviceContext *soundDevice;
    int32_t *popupCount, *popupYOffset, *popupWidth; /* 0x007056F0, 0x007056E8, 0x007056E4 */
    int32_t *popupFocus; /* 0x007056E0 */
    int32_t *overlaySubmenuOpen; /* 0x007056DC, open submenu id */
    int32_t *overlaySubmenuCount; /* 0x007056D8 */
    int32_t *submenuFocus, *overlaySubmenuIndex, *submenuWidth; /* 0x007056D4, 0x007056D0, 0x007056CC */
} CitySidebarActionContext;

/* Complete 409D10/409D40. Collapse uses actual viewport, clamp and digital
   sound C children; the original extra47D350 argument is unused. */
void CitySidebarCollapse(const CitySidebarActionContext *);
void CityOverlayMenuOpen(const CitySidebarActionContext *);

/* Complete 407320: the real image/generic adapter must publish the selected
   row's secondary DWORD D3B194 before calling this concrete help action. */
void CityButtonMessageHelp(const CityMessageQueueContext *,
    const uint32_t *secondaryParameter, uint8_t *redraw);

typedef struct CityOverlayRefreshContext {
    const int32_t *highestBuildingId; /* 0x0078D790 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    /* Native receivers in this order. */
    MonumentImageContext *tombs[4]; /* 0x006F9320, 0x006F5648, 0x006DE9E0, 0x006E9188 */
} CityOverlayRefreshContext;

/* Complete native 547A60. It intentionally tests type without a state gate. */
void CityRefreshTombOverlay(const CityOverlayRefreshContext *);

/* The overlay menu (window 8). Native 0x005CF734: the overlay (and label
   entry) of each of the ten rows; 0x005CF75C: thirty per submenu id 0..5;
   0x00576180: the submenu id of the focused row 1..10 (entry 0 is unused). */
extern const int32_t overlayMenuRows[10];
extern const int32_t overlayMenuSubmenus[6][30];
extern const int32_t overlayMenuRowSubmenu[11];
typedef struct OverlayMenuSelectContext {
    const int32_t *buttonParameter; /* 0x00D3B198 */
    const int32_t *submenu; /* 0x007056DC, the submenu id */
    int32_t *overlay, *previousOverlay; /* 0x00E94E0C, 0x00E94E10 */
    uint8_t *currentWindow, *redraw; /* 0x00E38DDA, 0x00E38DCA */
    const CityOverlayRefreshContext *refresh; /* 0x00547A60; NULL skips it */
} OverlayMenuSelectContext;
void OverlayMenuSelectRow(const OverlayMenuSelectContext *); /* 0x00409DA0 */
void OverlayMenuSelectSubmenuRow(const OverlayMenuSelectContext *); /* 0x00409E00 */

typedef struct CityHotkeyContext {
    uint8_t *currentWindow, *redraw; /* 0x00E38DDA, 0x00E38DCA */
    const uint32_t *messageReturnWindow; /* 0x00D3A6C4 */
    int32_t *overlay, *previousOverlay; /* 0x00E94E0C, 0x00E94E10 */
    const CityOverlayRefreshContext *overlayRefresh;
    uint32_t *buttonParameter; /* 0x00D3B198 */
    const AdvisorOpenContext *advisors;
    const int32_t *bookmarks; /* 0x00E94DDC, ten DWORDs, five pairs */
    CityViewContext *view;
    int32_t *focusX, *focusY; /* 0x00D3B4E4, 0x00D3B4E0 */
} CityHotkeyContext;

void CityHotkeyToggleOverlay(const CityHotkeyContext *,
    int32_t overlay); /* 4168E0 */
PercentageScaleStatus CityHotkeyShowAdvisor(
    const CityHotkeyContext *, uint32_t advisor); /* 416990 */
void CityHotkeyGoToBookmark(const CityHotkeyContext *,
    int32_t bookmark); /* 416AC0 */

typedef enum CityIngameDisposition {
    CityInputHandled,
    CityInputOtherWindow,
    CityInputOpenBuildingInfo,
    CityInputEditorDispatchRequired,
    CityInputEditorPaintRequired,
    CityInputArithmeticFault,
    /* A map-input member has no host owner yet: the dispatcher skipped it and
       the caller must run its legacy navigation path. */
    CityInputUnboundSkipped
} CityIngameDisposition;

typedef struct CityIngameResult {
    CityIngameDisposition disposition;
    PercentageScaleStatus arithmeticStatus;
} CityIngameResult;

typedef struct CityConstructionDragContext {
    const ConstructionInputContext *input;
    const uint32_t *selectedCell;
    const int32_t *mapX, *mapY, *editorActive;
    const uint8_t *placementLocked;
    uint32_t *fallbackCell;
    const ConstructionPreviewContext *preview;
} CityConstructionDragContext;

/* Native 405D90 in-game path and editor tools 5,88,89,93. The remaining
   editor path requires unmigrated native 478440 and returns that exact gap;
   it is not a complete owner of the entire native entrypoint. */
CityIngameResult CityConstructionDrag(
    const CityConstructionDragContext *);

typedef struct CityIngameFrame {
    const int32_t *mouseX, *mouseY; /* 0x00E38E34/30 */
    const uint8_t *leftPressed, *leftDown, *leftReleased; /* 0x00E38E03/00/04 */
    const uint8_t *rightPressed, *rightReleased; /* 0x00E38DF7/E38DF8 */
} CityIngameFrame;

typedef struct CityInputImageTable {
    ImageButtonRecord *records;
    /* Actual trigger after the counted records; never the hovered trigger. */
    const int16_t *trailingTrigger;
} CityInputImageTable;

typedef struct CityIngameButtonTables {
    CityInputImageTable expandedExtra, expandedBuild, expandedTop;
    CityInputImageTable collapsedExpand, collapsedBuild;
    CityInputImageTable editorFull, editorPreview;
    GenericButton *problem;
} CityIngameButtonTables;

typedef struct CityIngameDispatchContext {
    const CityIngameFrame *frame;
    uint8_t *currentWindow, *redraw, *uiRedraw;
    int32_t *keyboardField, *imageFocus, *arrowFocus, *menuFocus; /* 0x00E20990/7056B8/B0/A8 */
    int32_t *uiMouseX, *uiMouseY; /* 0x00E38E2C/28; shared hit-coordinate owners */
    int32_t *mouseDragState, *cityTransient; /* 0x00E38E14/E94E14 */
    const int32_t *editorActive, *sidebarCollapsed;
    const int32_t *expandedX, *collapsedX, *editorMapPreview;
    const MenuBarFocusRecord *gameHeaders, *editorHeaders;
    const MenuBarState *menuBar;
    const MenuDropdownInputContext *dropdown;
    const TutorialMissionMessagesContext *tutorial;
    const CameraScrollInput *scrollInput;
    const CameraScrollContext *scroll;
    const MinimapClickContext *minimap;
    int32_t *minimapHover; /* 0x007056A0; same storage as minimap->hovered */
    const CityRotateInputContext *rotate;
    const int32_t *topInfoLeftEdges; /* 0x00F53DBC, native order */
    int32_t *topInfoFocus; /* 0x0070569C */
    const CityMessageQueueContext *messages;
    ImageButtonInputState *imageInput;
    GenericButtonInputState *genericInput;
    ButtonHitState *tooltip;
    const CityIngameButtonTables *buttons;
    const CityBuildMenuInputContext *buildMenu;
    const CityMapInputContext *map;
    const CitySelectionContext *selection;
    const ConstructionInputContext *construction;
    const CityConstructionDragContext *drag;
    const ConstructionFinishContext *finish;
    uint32_t *constructionPlaceOk; /* 0x00605994 */
} CityIngameDispatchContext;

/* Native 4D8310 common prefix and windows 1,3,6,18 only. Other windows are
   returned untouched. The City editor subbranch is explicitly unresolved.
   OPEN_BUILDING_INFO is the real final 4F7E50 call boundary, to be continued by
   the host's complete building-info owner, not an invented click behavior.

   The caller supplies full, native frame flags. Image input's misleadingly
   named rightPressed slot consumes native RIGHT RELEASE at E38DF8; the
   minimap's misleading leftDown slot consumes LEFT PRESS at E38E03 and its
   rightWentDown consumes the separate E38DF7 press slot. These mappings
   are performed here from frame pointers. Image
   input's redrawRequested aliases uiRedraw (E38DC9), not redraw (E38DCA).
   Image/generic actions share the real parameters/window fields, and the
   host adapters publish their selected parameters before invoking an action.
   Their callbacks must bind real C actions before this dispatcher is used;
   callback DWORD tokens are never invoked as process addresses. */
CityIngameResult CityIngameDispatch(
    const CityIngameDispatchContext *);
