#pragma once
#include "scenario/PlayerRecord.h"

#include <stdint.h>
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "building/BuildingRecord.h"

typedef struct CityShipSelectionState {
    uint8_t currentWindow;
    int32_t editorConstructionTool;
    int32_t selectedGrid;
    int32_t cursorX;
    int32_t cursorY;
    int32_t gridStart;
    const int32_t *directionDeltas;
    const int16_t *walkerHeads;
    WalkerQueryRecord *walkers;
    int32_t selectedWarshipId;
    int32_t selectedWarshipActive;
    int32_t selectedTransportId;
    int32_t selectedTransportActive;
    uint8_t redrawRequested;
} CityShipSelectionState;

typedef struct OverlaySubmenuState {
    int32_t focusedFormation;           /* 0x007056C8, focused overlay row */
    int32_t focusedWalker;              /* 0x007056C4, focused submenu row */
    int32_t currentTick;                /* 0x00E92E0C */
    int32_t lastFocusTick;             /* 0x00605790 */
    /* The submenu id of each overlay row. */
    const int32_t *submenuIds;          /* 0x00576180 */
    /* The submenu rows that 0x00405170 counts. */
    const int32_t (*submenuRows)[30];   /* 0x005CF75C */
    int32_t submenuIndex;               /* 0x007056D0 */
    int32_t submenuOpen;                /* 0x007056DC, open submenu id or 0 */
    int32_t submenuCount;               /* 0x007056D8 */
} OverlaySubmenuState;

typedef struct TransportShipButtonState {
    WalkerQueryRecord *walkers;       /* 0x00BCD5F8 */
    const int32_t *transportId;             /* 0x00EADCC8 */
    const volatile uint8_t *inputLocked;    /* 0x00E38E60 */
    const volatile uint32_t *buttonParameter; /* 0x00D3B198 */
    volatile uint32_t *selectedTransportId; /* 0x00D05700 */
    volatile uint32_t *selectedTransportActive; /* 0x00D05708 */
    uint8_t *currentWindow;                 /* 0x00E38DDA */
    uint8_t *redrawRequested;               /* 0x00E38DCA */
    void *callbackContext;
    void (*assignBuilding)(void *context, int32_t walkerId); /* 0x004A45D0 */
} TransportShipButtonState;

void EditorMenuExit(
    uint8_t *currentWindow, uint8_t *redrawRequested);
void BuildingInfoShowOrders(
    int32_t *ordersActive, uint8_t *redrawRequested);
void WindowCheatInputShow(int32_t *returnPressed,
    uint32_t *returnWindow, uint8_t *currentWindow);
void CityRatingsStoreCultureLowest(
    int32_t *cultureExplanation, int32_t cultureLowest);
void EventEditorBack(uint8_t returnWindow,
    uint8_t *currentWindow, uint8_t *redrawRequested);
void GameUndoFinishBuild(uint32_t placementCursor,
    uint32_t *undoCursor, int32_t *undoTicks,
    int32_t *undoReady, uint8_t *redrawRequested);
void TooltipInvalidate(int32_t currentTick,
    int32_t *tooltipId, int32_t *tooltipTick);
void BuildSidebarHoverUpdate(int32_t mouseX, int32_t mouseY,
    int32_t left, int32_t top, int32_t right, int32_t bottom,
    int32_t *hovered);
void WindowAdvisorsDrawForeground(
    int32_t *foregroundState, uint8_t *redrawRequested);
void SettingsChangeGameSpeed(uint32_t buttonParameter,
    uint32_t editorMode, int32_t *gameSpeed,
    uint8_t *redrawRequested);
void HotkeyChangeGameSpeed(uint32_t down,
    uint8_t currentWindow, uint32_t *buttonParameter, uint32_t editorMode,
    int32_t *gameSpeed, uint8_t *redrawRequested);
uint32_t CitySelectWarship(
    CityShipSelectionState *state);
uint32_t CitySelectTransport(
    CityShipSelectionState *state);
uint32_t OverlayMenuHandleSubmenu(
    OverlaySubmenuState *state);
void TransportShipButton(TransportShipButtonState *state);
void TransportShipReturnButton(
    TransportShipButtonState *state,
    const BuildingRecord buildings[BuildingRecordCount],
    int16_t *slotWalkers, int32_t selectedWalkerId,
    BuildingTileResolver resolveTile, void *resolveContext);
void TopMenuHoverIndex(int32_t mouseX, int32_t mouseY,
    const int32_t leftEdges[3], int32_t *hovered);
/* Button 0x00D3B198, item count 0x00F53E6C, the current player's first
   visible row +0x4834 (0x00EA60A4), redraw 0x00E38DCA (0x0040C760). */
void TradeAdvisorScroll(uint32_t buttonParameter,
    int32_t itemCount, int32_t *firstVisible, uint8_t *redrawRequested);

/* Labor advisor category records: player +0x2B3C (EA43AC), nine 20-byte
   records whose first DWORD is the priority (0 none, 1..9). */
enum { LaborCategories = 9, LaborCategoryStride = 5 };
/* Complete 0x0040A6C0: select the category (605988), count the priorities in
   use into the popup's button limit (605984) and open window 0x2A. */
void LaborAdvisorOpenPriority(const int32_t *categoryRecords,
    int32_t buttonParameter, int32_t *selectedCategory, int32_t *priorityLimit,
    uint8_t *currentWindow, uint8_t *redrawRequested);
/* Complete 0x0040A1D0: parameter 1 lowers, 0 raises the wage rate (player
   +0x2C08, EA4478), clamped to 0..100, then the three finance refreshes
   0x0045A8C0, 0x0045A990 and 0x0045A7B0 run and a redraw is requested. */
typedef struct LaborActionOperations {
    void *userData;
    void (*estimateWages)(void *);   /* 0x0045A8C0 */
    void (*financeTotals)(void *);   /* 0x0045A990 */
    void (*financeTribute)(void *);  /* 0x0045A7B0 */
    void (*allocateCategories)(void *); /* 0x00459400 */
    void (*rebuildShares)(void *);   /* 0x004595A0 */
    void (*assignBuildings)(void *); /* 0x00459670 */
    void (*noOperation)(void *);     /* 0x0051F780, called twice before assign */
} LaborActionOperations;
void LaborAdvisorChangeWages(int32_t buttonParameter, int32_t *wageRate,
    const LaborActionOperations *operations, uint8_t *redrawRequested);
/* Complete 0x0040A260: tax rate (player +0x08) down for parameter 1, up for 0,
   clamped 0..25, then 0x00459D20 (estimateTaxes), 0x0045A990 and 0x0045A7B0. */
void FinanceAdvisorChangeTax(int32_t buttonParameter, int32_t *taxRate,
    void (*estimateTaxes)(void *), const LaborActionOperations *operations,
    uint8_t *redrawRequested);
/* Complete 0x0040A730: set the selected category's priority to the button
   parameter, reorder the nine categories in the 605768 scratch order (nine
   bubble passes) and renumber the used priorities 1..n, then reallocate the
   labor (0x00459400, 0x004595A0, two no-op 0x0051F780 calls, 0x00459670).
   Window 7 and a redraw are requested first, even when nothing changes. */
void LaborAdvisorSetPriority(int32_t *categoryRecords,
    int32_t buttonParameter, int32_t selectedCategory, int32_t order[9],
    const LaborActionOperations *operations, uint8_t *currentWindow,
    uint8_t *redrawRequested);

typedef struct MapSampleState {
    uint8_t currentWindow;
    int32_t viewX;
    int32_t viewY;
    int32_t mapBaseX;
    int32_t mapBaseY;
    const int32_t *mapValues;
    int32_t sampledValues[10];
} MapSampleState;

void WindowSampleMapValue(
    MapSampleState *state, int32_t sampleIndex);

struct MenuBarFocusRecord;
typedef struct MenuBarState {
    const uint8_t *leftPressed;      /* 0x00E38E03 */
    const int32_t *hoveredHeader;    /* 0x007056A8, not an item count */
    uint8_t *currentWindow;          /* 0x00E38DDA */
    uint8_t *flagDe0;                /* 0x00E38DE0 */
    uint8_t *flagDe1;                /* 0x00E38DE1 */
    uint8_t *redrawRequested;        /* 0x00E38DCA */
    uint32_t *returnWindow;          /* 0x00705728 */
    uint32_t *selectedHeader;        /* 0x00705730 */
    uint32_t *hoveredItem;           /* 0x0070572C */
    const struct MenuBarFocusRecord **activeHeader; /* 0x00705724 */
    int32_t *refreshMode;            /* 0x00F53F74 */
} MenuBarState;

/* Complete native00426030/6090/60D0. Supply a relocated backing catalogue
 * including the opaque preceding16 bytes: native index0 stores headers-1.
 * Pointer offset uses the original DWORD multiply. Native direct producers
 * keep selected_header0..count; resulting C references must be in that backing.
 * The active header is a relocated C pointer, never a native integer VA. */
int32_t MenuBarSelect(const MenuBarState *,
    const struct MenuBarFocusRecord *headers);
void MenuBarClose(const MenuBarState *);
void MenuBarClear(const MenuBarState *);

typedef struct PopupWindowState {
    uint8_t currentWindow;   /* 0x00E38DDA */
    /* 0x004264E9 stores the zero-extended window; the buttons read its low byte. */
    uint32_t previousWindow; /* 0x0070570C */
    int32_t originX;         /* 0x00E38DA8, left edge of the 640x480 area */
    int32_t originY;         /* 0x00E38DA4 */
    int32_t popupX;          /* 0x00705718 */
    int32_t popupY;          /* 0x00705714 */
    uint8_t popupFlag;       /* 0x00D3B439, 1 after the accept button */
    /* The native callback 0x00705704; a relocated callback takes the
       context form below instead. */
    void (*callback)(void);
    void (*contextCallback)(const void *);
    uint32_t key;             /* 0x00705710 */
    uint32_t mode;            /* 0x00705708 */
    uint8_t redrawRequested; /* 0x00E38DCA */
    uint8_t callbackUsesContext;
    const void *callbackContext;
} PopupWindowState;

/* The popup's native callback, stored at 0x00705704. */
typedef void (*PopupCallback)(void);
void PopupWindowOpen(PopupWindowState *state,
    uint32_t key, PopupCallback callback, uint32_t mode);
/* Relocated callbacks borrow persistent scene state. The union still holds
 * the actual callable procedure, never an original-code token or stub. */
void PopupWindowOpenContext(PopupWindowState *,uint32_t key,
    void (*callback)(const void *),const void *context,uint32_t mode);
void PopupWindowInvokeCallback(const PopupWindowState *);
/* Popup buttons 0x005C8168: accept 0x00426590 and cancel 0x004265B0 set the
   flag D3B439, call the callback 705704 and return to the window 70570C. */
void PopUpValidationConfirm(PopupWindowState *);
void PopUpValidationCancel(PopupWindowState *);

/* Request page dialogs (windows 0x2C salary, 0x2D donate, 0x2E gift). Offsets are
   into the current player's 0x49D8 record (native EA1870 bank). */
typedef struct RequestDialogContext {
    CityRecord *player;           /* EA1870 + current*0x49D8 */
    int32_t *kingdomRating;   /* rating changed by native 004E96C0 */
    uint8_t *currentWindow;   /* 0x00E38DDA */
    uint8_t *redrawRequested; /* 0x00E38DCA */
    int32_t buttonParameter;  /* D3B198 */
    const int32_t *rateValues; /* 0x005D0320, 11 DWORDs */
    void *userData;
    void (*financeTotals)(void *);   /* 0x0045A990 */
    void (*financeTribute)(void *);  /* 0x0045A7B0 */
    void (*estimateSalary)(void *);  /* 0x0045A970 */
    void (*kingdomExplanation)(void *); /* 0x0046EC70 */
    void (*titlePanel)(void *);      /* 0x004CF1F0 with F53F0C/08 = E38DA8/A4; NULL skips */
} RequestDialogContext;
void RequestOpenDonate(const RequestDialogContext *);   /* 0x0040AD00 */
void RequestOpenSalary(const RequestDialogContext *);   /* 0x0040AD30 */
void RequestOpenGift(const RequestDialogContext *);     /* 0x0040AD90 */
void RequestSalaryBack(const RequestDialogContext *);   /* 0x0040AF00 */
void RequestSetSalary(const RequestDialogContext *);    /* 0x0040AF30 */
void RequestDonate(const RequestDialogContext *);        /* 0x0040AF90 */
void RequestDonationAmount(const RequestDialogContext *); /* 0x0040AFF0 */
void RequestDonationStep(const RequestDialogContext *); /* 0x0040B0B0 */
void RequestSelectGift(const RequestDialogContext *);   /* 0x0040B140 */
void RequestSendGift(const RequestDialogContext *);     /* 0x0040B1C0 */
void RequestApplyGift(const RequestDialogContext *);    /* 0x0046EDD0 */
void RequestDialogBack(const RequestDialogContext *);   /* 0x00559E00 */

/* Festival dialog 0x2B/0x52 actions over the live player record. */
typedef struct FestivalDialogContext {
    CityRecord *player;             /* EA1870 + current*0x49D8 */
    int32_t currentPlayer;      /* EAAC28 */
    const int16_t *godsEnabled; /* 0x007848E2, 5 WORDs */
    int32_t *festivalCostStep; /* 0x00775678 */
    uint8_t *currentWindow;     /* 0x00E38DDA */
    uint8_t *redrawRequested;   /* 0x00E38DCA */
    int32_t buttonParameter;    /* D3B198 */
    int32_t secondaryParameter; /* D3B194 */
    void *userData;
    /* 0x0045B4D0 (player, resource, amount); NULL skips the beer withdrawal. */
    void (*withdrawCity)(void *, int32_t player, int32_t resource, int32_t amount);
} FestivalDialogContext;
/* Monument advisor go-to (0x0040CF20). The progress callees of the
   class-object monuments run as thiscall on their fixed native object. */
typedef struct MonumentGotoContext {
    const CityRecord *player;      /* EA1870 + current*0x49D8 */
    int32_t buttonParameter;   /* D3B198 */
    const BuildingRecord *buildings;   /* 0x007999D8, 0x108-byte records */
    uint8_t *currentWindow;    /* 0x00E38DDA */
    uint8_t *redrawRequested;  /* 0x00E38DCA */
    void *userData;
    void (*pyramidReport)(void *, int32_t building, uint8_t *report);   /* 0x004F1310 */
    int32_t (*sunTempleProgress)(void *, int32_t building, int32_t z); /* 0x00542AD0 */
    int32_t (*libraryProgress)(void *, int32_t building, int32_t z);    /* 0x0040D940 */
    int32_t (*caesareumProgress)(void *, int32_t building, int32_t z);  /* 0x00417050 */
    int32_t (*lighthouseProgress)(void *, int32_t building, int32_t z); /* 0x004E6710 */
    int32_t (*mausoleumProgress)(void *, int32_t building, int32_t z);  /* 0x004DF040 */
    int32_t (*smallTombProgress)(void *, int32_t building, int32_t z); /* 0x00545740 */
    int32_t (*mediumTombProgress)(void *, int32_t building, int32_t z); /* 0x00558BE0 */
    int32_t (*largeTombProgress)(void *, int32_t building, int32_t z); /* 0x00555E80 */
    int32_t (*grandTombProgress)(void *, int32_t building, int32_t z); /* 0x0054F470 */
    int32_t (*abuSimbelProgress)(void *, int32_t building, int32_t z); /* 0x00401540 */
    void (*focusTile)(void *, int32_t gridOffset);                     /* 0x00430CD0 */
} MonumentGotoContext;
void MonumentAdvisorGoto(const MonumentGotoContext *); /* 0x0040CF20 */

/* Player record buttons: player is EA1870 + current*0x49D8. */
void RatingsAdvisorSelect(CityRecord *player, int32_t buttonParameter,
    uint8_t *redrawRequested); /* 0x0040ACE0 */
void ResourceAdvisorToggleFilter(CityRecord *player,
    uint8_t *redrawRequested); /* 0x00559860 */
void FestivalSelectGod(const FestivalDialogContext *);  /* 0x0040AC50 */
void FestivalSelectSize(const FestivalDialogContext *); /* 0x0040AC80 */
void FestivalHoldAction(const FestivalDialogContext *);        /* 0x0040AB00 */
void FestivalBackAction(const FestivalDialogContext *);        /* 0x0040AAE0 */

/* Resource settings window 0x28 actions (resource 60598C) over the live player record. */
typedef struct ResourceSettingsActionContext {
    CityRecord *player;               /* EA1870 + current*0x49D8 */
    int32_t resource;              /* 60598C */
    int32_t buttonParameter;      /* D3B198 */
    const int32_t *industryTotal; /* 0x0078D6DC */
    const int32_t *exportKeep;    /* 0x00775810 */
    uint8_t *redrawRequested;     /* 0x00E38DCA */
    void *userData;
    uint32_t (*canImport)(void *, int32_t);       /* 0x00443950 */
    uint32_t (*potentialImport)(void *, int32_t); /* 0x004439C0 */
    uint32_t (*canExport)(void *, int32_t);       /* 0x00443B20 */
    uint32_t (*potentialExport)(void *, int32_t); /* 0x00443A20 */
    void (*exportKeepUpdate)(void *);            /* 0x00443330 */
    /* The trade warning: group 5 title and body texts, then a message box. */
    void (*selectText)(void *, int32_t group, int32_t entry);           /* 0x004CC110 */
    void (*selectTextSecondary)(void *, int32_t group, int32_t entry); /* 0x004CC160 */
    int32_t (*messageBox)(void *, const char *title, const char *body, uint32_t type); /* 0x00538CD0 */
    const char **currentText;   /* 0x00E20768 */
    const char **secondaryText; /* 0x00E20764 */
} ResourceSettingsActionContext;
void ResourceSettingsToggleIndustry(const ResourceSettingsActionContext *); /* 0x005598A0 */
void ResourceSettingsImport(const ResourceSettingsActionContext *);  /* 0x00559A60 */
void ResourceSettingsExport(const ResourceSettingsActionContext *);  /* 0x00559B50 */
void ResourceSettingsAmount(const ResourceSettingsActionContext *);  /* 0x00559CD0 */
void ResourceSettingsStockpile(const ResourceSettingsActionContext *); /* 0x00559D70 */
void ResourceSettingsCycleTrade(const ResourceSettingsActionContext *); /* 0x005598F0 */

/* Resource advisor row click 0x00559820 and the settings window's return to
   the city 0x00559890. */
typedef struct ResourceSelectContext {
    const CityRecord *player;         /* EA1870 + current*0x49D8; list scroll at +0x4834 */
    int32_t buttonParameter;      /* 0x00D3B198 */
    const int32_t *resourceList;  /* 0x00F53E6C: count, then the listed resources */
    int32_t *resource;             /* 0x0060598C */
    uint8_t *currentWindow;       /* 0x00E38DDA */
    uint8_t *redrawRequested;     /* 0x00E38DCA */
    void *userData;
    uint32_t (*tradeStatusUpdate)(void *, int32_t); /* 0x005599C0 */
    void (*enterCity)(void *);                       /* 0x00409FA0 */
} ResourceSelectContext;
void ResourceAdvisorSelect(const ResourceSelectContext *); /* 0x00559820 */
void ResourceSettingsReturn(const ResourceSelectContext *); /* 0x00559890 */
