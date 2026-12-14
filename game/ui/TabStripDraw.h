#pragma once

#include "rendering/ImageDraw.h"
#include "ui/BuildingInfoDrawLive.h"

typedef struct TabStripContext {
    const InfoLayoutDrawContext *layout;
    const int32_t *selectedTab;   /* 0x007056C8 */
    const int32_t *panelX;        /* 0x00F53F0C */
    const int32_t *panelY;        /* 0x00F53F08 */
    const int32_t *tabCountGap;  /* 0x00F53F48 */
    const int32_t *originX;       /* 0x00E38DA8 */
    const int32_t *originY;       /* 0x00E38DA4 */
} TabStripContext;

/* Native 0x004F7720: one 120x66 tab border at x = panelX + 120*tab - 40. */
void TabStripDrawTab(const TabStripContext *c, int32_t tab);
/* Native 0x004F7770: tabs 1..4 when 5 - gap is not positive. */
void TabStripDrawAll(const TabStripContext *c);

typedef struct SpriteColumnContext {
    ImageDrawContext *drawing; /* C view of the native blitter state F55BB0 */
    const int32_t *baseImage;        /* 0x00F56A04 */
} SpriteColumnContext;

/* Native 0x004F77E0: base sprite bottom-aligned at (x,y), then length + length/2
   middle sprites (base+1) stepping up one pixel at x+15, then optionally the
   cap sprite (base+2) at x-2 bottom-aligned on the last row. */
void SpriteColumnDraw(const SpriteColumnContext *c, int32_t x, int32_t y,
    int32_t length, int32_t cap);
