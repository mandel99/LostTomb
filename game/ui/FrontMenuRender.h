#pragma once

#include "ui/MainMenu.h"

typedef struct FrontMenuRenderContext {
    int32_t soundOutputReady;
    int32_t musicEnabled;
    const MenuRenderer *renderer;
    const MainMenuState *menuState;
    const MainMenuSound *sound;
    const MenuRect *buttonRectangles;
    const int32_t *buttonLabels;
} FrontMenuRenderContext;

/* The window-zero foreground branch of native 0x004D75D0. */
void FrontMenuUpdateMusic(int32_t soundOutputReady,
    int32_t musicEnabled, const MainMenuSound *sound);

void FrontMenuRenderWindowZero(
    const FrontMenuRenderContext *context);
