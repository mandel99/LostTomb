#pragma once

#include <stdint.h>

/* Argument-free native steps of the startup and shutdown, in call order. */
typedef enum GameMainStep {
    MainStepLoadSettingsText,   /* 0x004149D0 */
    MainStepSound,                /* 0x005394F0 */
    MainStepClearMessages,       /* 0x00540B50 */
    MainStepAbuSimbel,           /* 0x004013F0 on 0x006DE650 */
    MainStepLibrary,              /* 0x0040D7E0 on 0x006FD5D8 */
    MainStepCaesareum,            /* 0x00416F60 on 0x006FD368 */
    MainStepLighthouse,           /* 0x004E6590 on 0x006DE548 */
    MainStepSmallTomb,           /* 0x005456A0 on 0x006F9320 */
    MainStepMediumTomb,          /* 0x00558B40 on 0x006F5648 */
    MainStepLargeTomb,           /* 0x00555DE0 on 0x006DE9E0 */
    MainStepGrandTomb,           /* 0x0054F3D0 on 0x006E9188 */
    MainStepSunTemple,           /* 0x00541D50 */
    MainStepMausoleum,            /* 0x004DEE10 */
    MainStepMainMenu,            /* 0x0051E930 */
    MainStepShowWindow,          /* 0x004CF8E0 */
    MainStepFrame,                /* 0x004143C0 */
    MainStepShutdownSound,       /* 0x004E63B0 */
    MainStepShutdownGame,        /* 0x00414750 */
    MainStepShutdownDraw         /* 0x004CFF50 */
} GameMainStep;

typedef struct GameMainMessage {
    void *window;
    uint32_t message;
    uintptr_t wParam;
    intptr_t lParam;
    uint32_t time;
    int32_t x, y;
} GameMainMessage;

typedef struct GameMainOperations {
    void *userData;
    void (*step)(void *, GameMainStep step);
    void (*log)(void *, const char *text);                          /* 0x004CE6E0 (text, 0, 0) */
    int32_t (*findCd)(void *);                                     /* 0x004147F0 */
    int32_t (*loadText)(void *, const char *text, const char *mm); /* 0x004CEC40 */
    void (*readOptions)(void *, uint8_t buffer[8]);                /* 0x004268C0 */
    int32_t (*startDraw)(void *, void *instance);                  /* 0x004CF960 */
    void (*coUninitialize)(void *);                                /* CoUninitialize, IAT 0x0056F314 */
    int32_t (*setup)(void *);                                       /* 0x00414420 */
    int32_t (*loadModel)(void *);                                  /* 0x00540C90 */
    int32_t (*loadFigures)(void *);                                /* 0x00540ED0 */
    int32_t (*loadTaxSentiment)(void *);                          /* 0x00541160 */
    uint8_t (*loadCampaign)(void *, const char *file);             /* 0x0041AE40 */
    int32_t (*loadAdvisorData)(void *);                           /* 0x00541310 */
    uint8_t (*loadReasons)(void *);                                /* 0x0044EFA0 */
    void (*playVideo)(void *, const char *file, int32_t x, int32_t y); /* 0x00413580 */
    int32_t (*peekMessage)(void *, GameMainMessage *m);     /* PeekMessageA(m, 0, 0, 0, 0), IAT 0x0056F184 */
    int32_t (*getMessage)(void *, GameMainMessage *m);      /* GetMessageA(m, 0, 0, 0), IAT 0x0056F190 */
    void (*translateDispatch)(void *, GameMainMessage *m);  /* TranslateMessage IAT 0x0056F18C + DispatchMessageA */
    void (*waitMessage)(void *);                                   /* WaitMessage, IAT 0x0056F198 */
    void (*postClose)(void *, void *window);                       /* PostMessageA(window, WM_CLOSE, 0, 0), IAT 0x0056F174 */
} GameMainOperations;

typedef struct GameMainContext {
    uint32_t *startupBlock;             /* 0x006FDB38, 0x44 DWORDs cleared */
    uint8_t *gameRunning;               /* 0x00E38DD6 */
    uint8_t *optionByte;                /* 0x00E38E62 */
    uint32_t *editorActive;             /* 0x00605A3C */
    uint32_t *editorPreview, *editorBrush, *editorTool; /* 0x00605A38/0x00605A34/0x00605A30 */
    uint8_t *alternateOverlay, *royalTombTool;        /* 0x006DE515/0x006DE514 */
    uint32_t *cheatAllowAll, *debugGod, *debugLevel, *debugEffect; /* 0x00605A0C/0x00605A08/0x00605A04/0x00605A00 */
    int32_t *highlightedRow;                   /* 0x006059FC */
    uint32_t *storedPersonalSavings;                  /* 0x006FDCB8 */
    uint8_t *windowId;                  /* 0x00E38DDA */
    uint8_t *redraw;                     /* 0x00E38DCA */
    const uint32_t *playIntro;          /* 0x006FDC54 */
    const int32_t *videoMemory;         /* 0x00E38EDC, high-resolution intro above 0xE8 */
    const int32_t *screenWidth, *screenHeight; /* 0x00E38DB0/0x00E38DAC */
    const uint32_t *paused, *active;     /* 0x00E39128/0x00E3912C */
    uint8_t *quitRequested;             /* 0x00D3B43D */
    void *const *window;                 /* 0x00E39140 */
} GameMainContext;

/* Complete typed C translation of Pharaoh.exe 0x00413ED0 (WinMain, stdcall
   with four arguments): checks the CD, loads the texts, starts DirectDraw,
   runs the setup and data loaders (each failure logs its message and shuts
   down), initialises the monuments and main menu, optionally plays the intro
   and runs the message loop, rendering frames while idle. Returns the final
   WM_QUIT wParam, or 0 before DirectDraw. The native SEH frame returns the
   same value after an exception; the unused window rectangle text is not
   formatted here. */
int32_t GameMain(const GameMainContext *c, const GameMainOperations *o,
    void *instance);
