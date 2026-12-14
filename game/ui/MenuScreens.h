#pragma once

#include "ui/MainMenu.h"
#include "runtime/TextLoading.h"

typedef struct MenuScreenState {
    uint16_t *screenPixels;
    uint32_t screenWidth;  /* 0x00E38DB0 */
    uint32_t screenHeight; /* 0x00E38DAC */
    int32_t windowWidth;   /* 0x00E38D9C */
    uint8_t redrawRequest;  /* 0x00E38DCA */
    int32_t backgroundImage; /* 0x00F55CAC */
    int32_t titleFont;       /* 0x00F56FB4 */
    int32_t logoImage;  /* 0x00F55BEC */
    int32_t promptFont; /* 0x00F56F84 */
    /* Shared with EventTextExpand; its wider meaning is not assumed here. */
    int32_t textExpansionControl; /* 0x00784F0C */
} MenuScreenState;

typedef struct MenuScreenOperations {
    void *context;
    void (*drawSprite)(void *, int32_t image, int32_t x, int32_t y); /* 0x0053E590 */
    void (*drawPanel)(void *, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks); /* 0x00536820 */
    void (*expandEventText)(void *, const char *source, char *destination,
        int32_t capacity); /* 0x00448370 */
    void (*drawCenteredText)(void *, const char *, int32_t x, int32_t y,
        int32_t width, int32_t font, int32_t color); /* 0x004CC720 */
    /* Layout-aware native language draw: origin arguments are significant. */
    void (*drawCenteredLanguageUi)(void *, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color,
        int32_t originX, int32_t originY); /* 0x004D6250 */
} MenuScreenOperations;

typedef struct MenuScreenContext {
    MenuScreenState *screen;
    TextSelection *text;
    const MenuRenderer *renderer;
    const MainMenuState *menu;
    const MainMenuSound *sound;
    const MenuScreenOperations *operations;
    const MenuRect *gameMenuRects;
} MenuScreenContext;

void VideoClearDisplayBuffer(uint16_t *pixels,
    uint32_t screenWidth, uint32_t screenHeight);
void MainMenuDrawBackground(const MenuScreenContext *context);
void LogoWindowDraw(const MenuScreenContext *context);
