#pragma once

#include "ui/CityIngameDispatch.h"
#include "runtime/ScreenBackgroundDispatch.h"
#include "ui/SidebarBackground.h"
#include "ui/SidebarContent.h"
#include "ui/UiTextLayout.h"
#include "rendering/CityRender.h"

typedef struct CityProblemFormation {
    uint8_t state, reserved01[0x2e - 1];
    int16_t x, y;
    uint8_t reserved32[0x42 - 0x32], flag42;
    uint8_t reserved43[0x69 - 0x43], flag69;
    uint8_t reserved6a[0x88 - 0x6a];
    int16_t problemKey;
    uint8_t reserved8a[0x90 - 0x8a];
} CityProblemFormation;

typedef struct CityPendingMessageContext {
    MenuMessageRecord *messages; /* 0x00E95228, 1000 records */
    MenuMessageRecord *swap; /* 0x00E951F8 */
    int32_t *selectedMessage; /* 0x00E951E4 */
    int32_t *messageCount; /* 0x00E951EC */
    int32_t *scrollLimit; /* 0x00E9511C */
    int32_t *scrollIndex; /* 0x00E95120 */
    const CityMessageMediaLayout *layouts; /* 0x00E209B8, 80-byte records */
    const CityProblemFormation *formations; /* 0x00BCB9C8, 50 records */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const int32_t *currentYear; /* 0x0078D7BC */
    uint32_t *problemIndex; /* 0x00E951D4 */
    uint32_t *problemCount; /* 0x00E951D8 */
    uint32_t *lastProblemClock; /* 0x00E951D0 */
    const uint32_t *buttonParameter; /* 0x00D3B198 */
    const GameTickGateOperations *clock;
    CityViewContext *view;
    int32_t *focusX; /* 0x00D3B4E4 tile focus result */
    int32_t *focusY; /* 0x00D3B4E0 */
    uint8_t *currentWindow; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    /* Message list window cells of the row buttons 0x004E21D0/0x004E2300. */
    int32_t *listSelected; /* 0x00E951E8 */
    int32_t *thumbDragged; /* 0x00E95118 */
    /* D3B170/D3B16C/D3B174/D3B178, E951DC, the category D3A6E8 and the
       dialog 0x004C5BF0 the row opens. */
    const CityMessageQueueContext *queue;
} CityPendingMessageContext;

uint32_t CityProblemGroupTile(const CityPendingMessageContext *,
    int32_t key); /* 4B80B0 */
void CityMessagesSort(const CityPendingMessageContext *); /* 4E1640 */
void CityMessageListOpen(const CityPendingMessageContext *); /* 4E1620 */
void CitySidebarMessages(const CityPendingMessageContext *); /* 406020 */
/* Message list window buttons; the row index is E95120 plus D3B198. */
void CityMessageListScroll(const CityPendingMessageContext *); /* 4E2160 */
void CityMessageListHelp(const CityPendingMessageContext *); /* 4E21B0 */
void CityMessageListOpenRow(const CityPendingMessageContext *); /* 4E21D0 */
void CityMessageListDeleteRead(const CityPendingMessageContext *); /* 4E2290 */
void CityMessageListDeleteRow(const CityPendingMessageContext *); /* 4E2300 */
void CityProblemLocate(const CityPendingMessageContext *); /* 4E23E0 */
void CitySidebarProblem(const CityPendingMessageContext *); /* 406030 */

typedef struct CityBuildPopupDrawContext {
    BuildMenuContext *menu;
    const int32_t *expandedX, *collapsedX, *collapsed;
    const int32_t *count, *yOffset, *focusedButton;
    /* Native784CB0 is read as DWORD for nonzero animal rows and BYTE for row0. */
    const int32_t *climate;
    const int32_t *normalFontId, *focusedFontId; /* 0x00F56F8C/F56F94 */
    const BitmapFont *normalFont, *focusedFont;
    const int16_t *goalDefinitionIds; /* 0x00784DE0 */
    const BuildingModelRecord *models;
    const UiTextLayoutContext *text;
    const LabelRenderer *labels;
    const int32_t *originX, *originY;
    const uint8_t *windowId; /* 0x00E38DDA */
    const int32_t *windowSevenLayoutBase; /* 0x00605A44 */
    int32_t *menuAnimation; /* 0x00F53F30, label animation counter 8 (array 0x00F53F10) */
    const char *moneyPostfix;
    /* Optional: receives PopupSkip* bits for rows or layers left undrawn. */
    uint32_t *skipReasons;
} CityBuildPopupDrawContext;

enum {
    PopupSkipFont = 1u,       /* normal or focused font not bound */
    PopupSkipClimate = 2u,    /* climate 784CB0 (category 37) */
    PopupSkipGoals = 4u,      /* goal definitions 784DE0 (category 28) */
    PopupSkipSupply = 8u,     /* supply or monuments (category 36) */
    PopupSkipModels = 16u,    /* building model table */
    PopupSkipPostfix = 32u,   /* money postfix string */
    PopupSkipLabel = 64u,     /* label renderer (strip only) */
    PopupSkipShared = 128u    /* a shared member is NULL: whole popup */
};

/* Complete 4D6480 uses the actual layout file, label strips and highlight
   drawing bindings already held by text/labels; it creates no renderer. */
void CityLabelDrawAnimatedUi(const CityBuildPopupDrawContext *,
    int32_t id, int32_t x, int32_t y, int32_t widthBlocks,
    int32_t force, int32_t type, int32_t originX, int32_t originY);
/* Returns the number of rows drawn (rows skipped by unbound members are not counted). */
int32_t CityBuildPopupDrawForeground(
    const CityBuildPopupDrawContext *); /* 520000 */

typedef struct CityPendingBackgroundContext {
    const SidebarBackgroundState *sidebar;
    const SidebarBackgroundOperations *sidebarOperations;
    CityRenderContext *city;
    const CityBuildPopupDrawContext *popup;
    uint8_t *currentWindow; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    const uint32_t *modalActive; /* 0x00D3A6E4 */
    const uint32_t *modalReturnWindow; /* 0x00D3A6C4 */
} CityPendingBackgroundContext;

void CityBuildPopupDrawBackground(
    const CityPendingBackgroundContext *); /* 51FFD0 */
/* Actual 4D71C0 prefix and windows1,2,6,18. Returns0 for a different selected
   window, leaving its dispatch to that real owner; not a full4D71C0 owner. */
uint8_t CityPendingDrawBackground(
    const CityPendingBackgroundContext *, int32_t force);

typedef struct CitySidebarSlideContext {
    const int32_t *frameDuration, *screenWidth; /* 0x00E39104/E38DB0 */
    uint32_t *step; /* 0x00F53F7C, advanced value retained even past47 */
    int32_t *collapsed; /* 0x00F53F78 */
    const int32_t *offsets; /* all48 pinned DWORDs at0x005F8260 */
    const int32_t *collapsedX, *expandedX, *gameImageBase; /* 0x00F53F60/F53F64/F567E4 */
    uint8_t *currentWindow, *uiRedraw; /* 0x00E38DDA/E38DC9 */
    CityViewContext *view;
    CityRenderContext *city;
    ImageDrawContext *images;
    ImageButtonDrawState *buttonDraw;
    SidebarContent *content;
    GraphicsPrimitives *graphics;
    const CityIngameButtonTables *buttons;
    const CityPendingBackgroundContext *background;
    /* Native 0051FDD4 finishes with the screen background dispatcher
       0x004D71C0(1). A host that leaves it NULL gets the pending subset. */
    const ScreenBackgroundDispatchContext *screenBackground;
} CitySidebarSlideContext;

/* Actual51FD60 algorithm. The terminal step runs the screen background
   dispatcher 0x004D71C0 with force 1 and returns 1; without a bound
   dispatcher it returns the pending subset's result (0 for a modal-selected
   window it does not draw). Ordinary Window2 producers finish into Window1. */
uint8_t CitySidebarSlide(const CitySidebarSlideContext *);

/* Exact4D8310 common input prefix and Window2's scroll-only branch.
   The already bound in-game context supplies the same real shared fields.
   Other windows are left untouched for their own dispatcher branch. */
void CitySidebarSlideInput(const CityIngameDispatchContext *);
