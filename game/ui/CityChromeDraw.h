#pragma once
#include "ui/CityTopbar.h"
#include "ui/UiTextLayout.h"
#include "ui/GenericButtonFocus.h"
#include "rendering/ImageDraw.h"

typedef struct CityChromeDrawContext {
    ImageDrawContext *images;
    const UiTextLayoutContext *text;
    const BitmapFont *fonts; /* tags634..641 in native order */
    uint32_t fontCount;
    const int32_t *screenWidth, *headerImageBase;
    const int32_t *spriteGroupBases; /* 0x00F55BB4, 8-byte group records */
    MenuBarFocusRecord *gameMenu, *editorMenu;
    const uint32_t *selectedMenu;
    uint8_t *menuRedraw, *menuRedrawMode;
    uint8_t *forceRefresh;            /* 0x00E38DC8 */
    ImageButtonRecord *menuButton; /* 0x005C79C8 */
    int32_t *drawX;                   /* 0x00D3B5E0 */
    int32_t *drawY;                   /* 0x00D3B5DC */
    uint32_t *activeImage;            /* 0x00D3B5C0 */
} CityChromeDrawContext;

/* Complete native00425330/00425900/00536670. Font IDs must refer to actual
 * loaded views; UI/text/sprite slots are the corresponding shared state. */
void CityMenuBarDraw(CityChromeDrawContext *,
    MenuBarFocusRecord *records, int32_t count);
void CityMenuButtonDraw(CityChromeDrawContext *);
void CityHeaderBackgroundDraw(CityChromeDrawContext *);
/* All seven operations call complete C owners; no default drawing methods. */
void CityTopbarBindDrawing(CityTopbar *,CityChromeDrawContext *);
