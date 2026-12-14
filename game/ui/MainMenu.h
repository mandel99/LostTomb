#pragma once

#include "ui/LabelText.h"

enum { MenuButtonCount = 5 };

typedef struct MenuRect {
    int16_t left, top, right, bottom;
} MenuRect;

/* Only the geometry consumed by drawing is projected from GenericButton.
 * Input callbacks and button parameters belong to the input owner. */
extern const MenuRect frontMenuRects[MenuButtonCount];
extern const MenuRect gameMenuRects[MenuButtonCount];
extern const int32_t frontMenuLabels[MenuButtonCount];
/* The menu music path, native string 0x005761AC. */
extern const char logoWindowMusicPath[];

typedef struct MenuRenderer {
    const LabelRenderer *labels;
    void *context;
    /* Native centered language text and button border raster endpoints. */
    void (*drawCentered)(void *, int32_t group, int32_t text,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color); /* 0x004CCB30 */
    void (*drawBorder)(void *, int32_t style, int32_t x, int32_t y,
        int32_t width, int32_t height, int32_t selected); /* 0x00536C30 */
} MenuRenderer;

typedef struct MainMenuState {
    int32_t focusedButton; /* 0x007056C8, one-based focus index */
    int32_t font;           /* 0x00F56F8C */
    int32_t digitalSoundOk; /* 0x00F55B88 */
    uint8_t musicEnabled; /* 0x00E38E64 */
    uint8_t canStart;     /* 0x00D3B188 */
    uint8_t hasSaves;     /* 0x00D3B18A */
    uint8_t canContinue;  /* 0x00D3B18B */
} MainMenuState;

typedef struct MainMenuSound {
    void *context;
    void (*update)(void *, int32_t mode); /* 0x0055F561 */
    /* Native receiver 0x00E92BF8. */
    int32_t (*isPlaying)(void *, int32_t channel); /* 0x0055F5A1 */
    void (*play)(void *, const char *path, int32_t channel,
        int32_t flags); /* 0x0055F449 */
} MainMenuSound;

void MenuDrawCenteredRect(const MenuRenderer *renderer,
    int32_t group, int32_t text, const MenuRect *rect,
    int32_t font, int32_t color, int32_t dx, int32_t dy);
void MenuDrawBorderRect(const MenuRenderer *renderer,
    int32_t style, const MenuRect *rect, int32_t selected,
    int32_t dx, int32_t dy);
void FrontMenuDraw(const MenuRenderer *renderer,
    const MainMenuState *state,
    const MenuRect rects[MenuButtonCount],
    const int32_t labels[MenuButtonCount]);
void MainMenuDrawForeground(const MenuRenderer *renderer,
    const MainMenuState *state, const MainMenuSound *sound,
    const MenuRect rects[MenuButtonCount]);
