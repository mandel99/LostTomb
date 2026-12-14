#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"
#include "military/LegionOrders.h"
#include "military/FormationRecord.h"

/* The callees of the keyboard messages of the window procedure 0x00414CD0.
   A NULL member skips its call (a host without that owner). */
typedef struct WindowKeyOperations {
    void *userData;
    void (*cityHotkey)(void *, uint32_t message, uint32_t key);   /* 0x0041D110 */
    void (*textCharacter)(void *, uint32_t key);                  /* 0x004CC250 */
    void (*textHome)(void *);                                     /* 0x004CC3C0 */
    void (*textEnd)(void *);                                      /* 0x004CC3E0 */
    void (*textRight)(void *);                                    /* 0x004CC390 */
    void (*textLeft)(void *);                                     /* 0x004CC370 */
    void (*textInsert)(void *);                                   /* 0x004CC360 */
    void (*textDelete)(void *);                                   /* 0x004CC350 */
    void (*textBackspace)(void *);                                /* 0x004CC330 */
    void (*textReturn)(void *);                                   /* 0x004CC320 */
    void (*changeGameSpeed)(void *, uint32_t down);              /* 0x00416BA0 */
    void (*clearWarnings)(void *);                                /* 0x004E2AB0 */
    void (*transportButton)(void *);                              /* 0x00406B40 */
    void (*transportReturn)(void *);                              /* 0x00406E80 */
    void (*warshipButton)(void *);                                /* 0x00406C90 */
    void (*warshipReturn)(void *);                                /* 0x00406DE0 */
    void (*legionOrderButton)(void *);                           /* 0x00406720 */
    void (*legionOrderToggle)(void *);                           /* 0x00407110 */
    void (*legionReturn)(void *);                                 /* 0x00406FB0 */
    void (*numericDigit)(void *);                                 /* 0x004035A0 */
    void (*numericCancel)(void *);                                /* 0x00403770 */
    void (*numericConfirm)(void *);                               /* 0x004035F0 */
    void (*refreshTombOverlay)(void *);                          /* 0x00547A60 */
    void (*toggleOverlay)(void *, int32_t overlay);               /* 0x004168E0 */
    void (*showAdvisor)(void *, uint32_t advisor);                /* 0x00416990 */
    void (*focusNextLegion)(void *);                             /* 0x00416A20 */
    void (*rotateCity)(void *);                                   /* 0x00409EB0 */
    void (*nudgeEmpireObject)(void *, int32_t direction, int32_t step); /* 0x00407C10 */
    void (*tradeAdvisorScroll)(void *);                          /* 0x0040C760 */
    void (*storageOrdersScroll)(void *);                         /* 0x0040C6B0 */
    void (*toggleOrdersView)(void *);                            /* 0x0040C630 */
    int32_t (*storageOrdersVisibleRows)(void *);                /* 0x00502780 */
    void (*fileListScroll)(void *);                              /* 0x00402980 */
    void (*mapListScroll)(void *);                               /* 0x0041F460 */
    void (*playerListScroll)(void *);                            /* 0x00516890 */
    void (*godDebugEffect)(void *, int32_t god, int32_t level, int32_t effect); /* 0x004C47A0 */
    void (*updateBuildMenu)(void *);                             /* 0x00404350 */
    void (*updateBuildButtons)(void *);                          /* 0x004051A0 */
    void (*unlockCampaign)(void *);                               /* 0x0041BAE0 */
    const char *(*playerRecordPath)(void *);                     /* 0x00516A20 */
    void (*saveCampaignProfile)(void *, const char *path);       /* 0x0041B8A0 */
    void (*setBookmark)(void *, int32_t bookmark);                /* 0x00416B10 */
    void (*goToBookmark)(void *, int32_t bookmark);              /* 0x00416AC0 */
    void (*releaseGraphics)(void *, int32_t full);                /* 0x004D01E0 */
    void (*beginGraphics)(void *);                                /* 0x004D0220 */
    void (*configureDisplay)(void *, int32_t mode);               /* 0x004CFDC0 */
    void (*resizeScreen)(void *);                                 /* 0x00414BD0 */
    void (*openDisplayConfirmation)(void *);                     /* 0x00402DA0 */
    void (*stopVideo)(void *);                                    /* 0x00539170 */
    void (*selectText)(void *, int32_t group, int32_t entry);     /* 0x004CC110 */
    void (*selectSecondaryText)(void *, int32_t group, int32_t entry); /* 0x004CC160 */
    int32_t (*messageBox)(void *, const char *title, const char *body,
        uint32_t type);                                            /* 0x00538CD0 */
    void (*refreshFloodEditor)(void *);                          /* 0x00406090 */
} WindowKeyOperations;

typedef struct WindowKeyContext {
    const WindowKeyOperations *operations;
    uint8_t *currentWindow;                  /* 0x00E38DDA */
    uint8_t *redraw;                          /* 0x00E38DCA */
    uint8_t *keyPressed;                     /* 0x00E38E4E, set by every WM_KEYDOWN */
    uint32_t *buttonParameter;               /* 0x00D3B198 */
    uint32_t *buttonSecondaryParameter;     /* 0x00D3B194 */
    int32_t *controlHeld;                    /* 0x00E92E20 */
    int32_t *shiftHeld;                      /* 0x00E92E24 */
    const int32_t *editorActive;             /* 0x00605A3C */
    const uint8_t *cheatsDisabled;           /* 0x00578C68 */
    const uint8_t *campaignLoaded;           /* 0x00E38E74 */
    uint8_t *gamePaused;                     /* 0x00E38E60 */
    uint8_t *placementToggle;                /* 0x00605A5C */
    int32_t *extraCameraBounds;             /* 0x006FDC50 */
    uint8_t *alternateOverlay;               /* 0x006DE515 */
    uint8_t *showAll;                        /* 0x00775680 */
    int32_t *overlay;                         /* 0x00E94E0C */
    int32_t *previousOverlay;                /* 0x00E94E10 */
    int32_t *keyScrollEast;                 /* 0x00E92E2C, VK_RIGHT */
    int32_t *keyScrollWest;                 /* 0x00E92E30, VK_LEFT */
    int32_t *keyScrollSouth;                /* 0x00E92E34, VK_DOWN */
    int32_t *keyScrollNorth;                /* 0x00E92E38, VK_UP */
    const int32_t *selectedFormation;        /* 0x00BCB9C0 */
    FormationRecord *legions;       /* 0x00BCB9C8, stride 0x90 */
    int32_t *selectedFormationId;           /* 0x00EADCCC */
    const int32_t *transportEnabled;         /* 0x00D05708 */
    const int32_t *shipEnabled;              /* 0x00D0570C */
    const int32_t *selectedTransport;        /* 0x00D05700 */
    const int32_t *selectedShip;             /* 0x00D05704 */
    int32_t *panelWarshipId;                /* 0x00EADCC4 */
    int32_t *panelTransportId;              /* 0x00EADCC8 */
    const int32_t *buildingInfoKind;        /* 0x00EADD50 */
    const int32_t *selectedBuilding;         /* 0x00EADD6C */
    const int32_t *selectionMode;            /* 0x00EADCC0 */
    const BuildingRecord *buildings; /* 0x007999D8 */
    const int32_t *advisor;                   /* 0x00605A44 */
    int32_t *debugGod;                       /* 0x00605A08 */
    int32_t *debugLevel;                     /* 0x00605A04 */
    int32_t *debugEffect;                    /* 0x00605A00 */
    int32_t *allowAllBuildings;             /* 0x00605A0C */
    int32_t *debugGridOverlay;              /* 0x00E38E94 */
    int32_t *fullscreen;                      /* 0x00E38E5C */
    int32_t *displayTransition;              /* 0x005E06B0 */
    void *const *mainWindow;                 /* 0x00E39140 */
    const int32_t *clientWidth;              /* 0x00E38D9C */
    const int32_t *clientHeight;             /* 0x00E38D98 */
    const int32_t *screenWidth;              /* 0x00E38DB0 */
    const int32_t *screenHeight;             /* 0x00E38DAC */
    const int32_t *desktopWidth;             /* 0x00E38DB8 */
    const int32_t *desktopHeight;            /* 0x00E38DB4 */
    const char *const *currentText;          /* 0x00E20768 */
    const char *const *secondaryText;        /* 0x00E20764 */
    uint8_t *rawButtonBits;                 /* 0x00E38E07 */
    uint8_t *quitRequested;                  /* 0x00D3B43D */
} WindowKeyContext;

/* Complete typed C translation of the keyboard messages of Pharaoh.exe
   0x00414CD0 (WM_KEYDOWN 0x004158BA, WM_KEYUP 0x004162CB, WM_CHAR 0x004150C2,
   WM_SYSKEYDOWN 0x00415071; WM_DEADCHAR takes the default path). The
   entry gates of the procedure that precede them, the input capture
   0x006FDC40 and the video player 0x006FDC54, are the caller's: the C starts
   at 0x00414D68 with both inactive. Returns 0 after VK_ESCAPE and otherwise
   DefWindowProcA's result, as the native's common exit 0x0041635D. */
intptr_t WindowProcedureKeyboard(const WindowKeyContext *c,
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam);
