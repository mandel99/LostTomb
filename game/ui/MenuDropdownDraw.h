#pragma once

#include "ui/WindowStateActions.h"
#include "ui/GenericButtonFocus.h"
#include "ui/PanelFrame.h"
#include "ui/BitmapFont.h"

typedef struct MenuDropdownDrawContext {
    const MenuBarState *menu;
    /* Actual relocated items/count fields of the active header (+8/+12).
       Native VA tokens in the old raw header must never be executed. */
    const MenuDropdownRow *const *headerItems;
    const int16_t *headerCount;
    const MenuDropdownRow **currentItem; /* 0x00705720 */
    const int32_t *menuWidths; /* 0x00E945D0, six measured selector cells */
    int16_t *scratchHeight,*scratchWidth; /* 0x00D3B5BC, 0x00D3B5BE */
    const PanelFrameNativeContext *panel;
    const BitmapFont *normalFont,*highlightFont; /* tags635/638 */
    BitmapTextDrawState *drawing;
    TextSelection *selection;
} MenuDropdownDrawContext;

/* Complete00425430; real bitmap and panel children, shared cursor/outline
   and WORD scratch effects. Requires genuine relocated active-header data. */
void MenuDropdownDraw(const MenuDropdownDrawContext *);
