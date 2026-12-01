#ifndef PHARAOH_RUNTIME_GAME_MAIN_H
#define PHARAOH_RUNTIME_GAME_MAIN_H

#include <stdint.h>

/* Argument-free native steps of the startup and shutdown, in call order. */
typedef enum PharaohGameMainStep {
    PHARAOH_MAIN_LOAD_SETTINGS_TEXT,   /* 0x004149D0 */
    PHARAOH_MAIN_SOUND,                /* 0x005394F0 */
    PHARAOH_MAIN_CLEAR_MESSAGES,       /* 0x00540B50 */
    PHARAOH_MAIN_ABU_SIMBEL,           /* 0x004013F0 on 0x006DE650 */
    PHARAOH_MAIN_LIBRARY,              /* 0x0040D7E0 on 0x006FD5D8 */
    PHARAOH_MAIN_CAESAREUM,            /* 0x00416F60 on 0x006FD368 */
    PHARAOH_MAIN_LIGHTHOUSE,           /* 0x004E6590 on 0x006DE548 */
    PHARAOH_MAIN_SMALL_TOMB,           /* 0x005456A0 on 0x006F9320 */
    PHARAOH_MAIN_MEDIUM_TOMB,          /* 0x00558B40 on 0x006F5648 */
    PHARAOH_MAIN_LARGE_TOMB,           /* 0x00555DE0 on 0x006DE9E0 */
    PHARAOH_MAIN_GRAND_TOMB,           /* 0x0054F3D0 on 0x006E9188 */
    PHARAOH_MAIN_SUN_TEMPLE,           /* 0x00541D50 */
    PHARAOH_MAIN_MAUSOLEUM,            /* 0x004DEE10 */
    PHARAOH_MAIN_MAIN_MENU,            /* 0x0051E930 */
    PHARAOH_MAIN_SHOW_WINDOW,          /* 0x004CF8E0 */
    PHARAOH_MAIN_FRAME,                /* 0x004143C0 */
    PHARAOH_MAIN_SHUTDOWN_SOUND,       /* 0x004E63B0 */
    PHARAOH_MAIN_SHUTDOWN_GAME,        /* 0x00414750 */
    PHARAOH_MAIN_SHUTDOWN_DRAW         /* 0x004CFF50 */
} PharaohGameMainStep;

typedef struct PharaohGameMainMessage {
    void *window;
    uint32_t message;
    uintptr_t w_param;
    intptr_t l_param;
    uint32_t time;
    int32_t x, y;
} PharaohGameMainMessage;

typedef struct PharaohGameMainOperations {
    void *user_data;
    void (*step)(void *, PharaohGameMainStep step);
    void (*log)(void *, const char *text);                          /* 0x004CE6E0 (text, 0, 0) */
    int32_t (*find_cd)(void *);                                     /* 0x004147F0 */
    int32_t (*load_text)(void *, const char *text, const char *mm); /* 0x004CEC40 */
    void (*read_options)(void *, uint8_t buffer[8]);                /* 0x004268C0 */
    int32_t (*start_draw)(void *, void *instance);                  /* 0x004CF960 */
    void (*co_uninitialize)(void *);                                /* CoUninitialize */
    int32_t (*setup)(void *);                                       /* 0x00414420 */
    int32_t (*load_model)(void *);                                  /* 0x00540C90 */
    int32_t (*load_figures)(void *);                                /* 0x00540ED0 */
    int32_t (*load_tax_sentiment)(void *);                          /* 0x00541160 */
    uint8_t (*load_campaign)(void *, const char *file);             /* 0x0041AE40 */
    int32_t (*load_advisor_data)(void *);                           /* 0x00541310 */
    uint8_t (*load_reasons)(void *);                                /* 0x0044EFA0 */
    void (*play_video)(void *, const char *file, int32_t x, int32_t y); /* 0x00413580 */
    int32_t (*peek_message)(void *, PharaohGameMainMessage *m);     /* PeekMessageA(m, 0, 0, 0, 0) */
    int32_t (*get_message)(void *, PharaohGameMainMessage *m);      /* GetMessageA(m, 0, 0, 0) */
    void (*translate_dispatch)(void *, PharaohGameMainMessage *m);  /* TranslateMessage + DispatchMessageA */
    void (*wait_message)(void *);                                   /* WaitMessage */
    void (*post_close)(void *, void *window);                       /* PostMessageA(window, WM_CLOSE, 0, 0) */
} PharaohGameMainOperations;

typedef struct PharaohGameMainContext {
    uint32_t *startup_block;             /* 0x006FDB38, 0x44 DWORDs cleared */
    uint8_t *game_running;               /* 0x00E38DD6 */
    uint8_t *option_byte;                /* 0x00E38E62 */
    uint32_t *editor_active;             /* 0x00605A3C */
    uint32_t *g_605a38, *editor_brush, *editor_tool; /* 0x00605A38/0x00605A34/0x00605A30 */
    uint8_t *b_6de515, *b_6de514;        /* 0x006DE515/0x006DE514 */
    uint32_t *g_605a0c, *g_605a08, *g_605a04, *g_605a00; /* 0x00605A0C..0x00605A00 */
    int32_t *g_6059fc;                   /* 0x006059FC */
    uint32_t *g_6fdcb8;                  /* 0x006FDCB8 */
    uint8_t *window_id;                  /* 0x00E38DDA */
    uint8_t *redraw;                     /* 0x00E38DCA */
    const uint32_t *play_intro;          /* 0x006FDC54 */
    const int32_t *video_memory;         /* 0x00E38EDC, high-resolution intro above 0xE8 */
    const int32_t *screen_width, *screen_height; /* 0x00E38DB0/0x00E38DAC */
    const uint32_t *paused, *active;     /* 0x00E39128/0x00E3912C */
    uint8_t *quit_requested;             /* 0x00D3B43D */
    void *const *window;                 /* 0x00E39140 */
} PharaohGameMainContext;

/* Complete typed C translation of Pharaoh.exe 0x00413ED0 (WinMain, stdcall
   with four arguments): checks the CD, loads the texts, starts DirectDraw,
   runs the setup and data loaders (each failure logs its message and shuts
   down), initialises the monuments and main menu, optionally plays the intro
   and runs the message loop, rendering frames while idle. Returns the final
   WM_QUIT wParam, or 0 before DirectDraw. The native SEH frame returns the
   same value after an exception; the unused window rectangle text is not
   formatted here. */
int32_t pharaoh_game_main(const PharaohGameMainContext *c, const PharaohGameMainOperations *o,
    void *instance);

#endif
