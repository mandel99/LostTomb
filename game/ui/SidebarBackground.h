#pragma once
#include <stdint.h>

typedef struct SidebarBackgroundState {
    const int32_t *screenWidth; /* 0x00E38DB0 */
    const int32_t *screenHeight; /* 0x00E38DAC */
    const int32_t *hitHeight; /* 0x00E38D98 */
    const int32_t *sidebarX; /* 0x00F53F64 */
    const int32_t *collapsedX; /* 0x00F53F60 */
    const int32_t *collapsed; /* 0x00F53F78 */
    const int32_t *editorActive; /* 0x00605A3C */
    const int32_t *gameImageBase; /* 0x00F567E4 */
    const int32_t *editorImageBase; /* 0x00F55C64 */
    const int32_t *bodyFont; /* 0x00F56F8C */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    uint8_t *uiRedraw; /* 0x00E38DC9 */
} SidebarBackgroundState;

typedef struct SidebarBackgroundOperations {
    void *userData;
    void (*drawSprite)(void *,int32_t image,int32_t x,int32_t y); /* 0x0053E590 */
    void (*fillBottom)(void *,int32_t x,int32_t y,int32_t width,int32_t height,int32_t color); /* 0x004CD9D0 */
    void (*fillEditor)(void *,int32_t x,int32_t y,int32_t width,int32_t height,int32_t color); /* 0x004CDA40 */
    void (*drawButtons)(void *); /* 0x0051EC90 */
    void (*draw0051ed30)(void *,int32_t force,int32_t x); /* 0x0051ED30 */
    void (*draw0051edd0)(void *,int32_t force,int32_t x); /* 0x0051EDD0 */
    void (*draw0051efb0)(void *,int32_t force); /* 0x0051EFB0 */
    void (*draw0051f0a0)(void *,int32_t force); /* 0x0051F0A0 */
    void (*draw0051f680)(void *,int32_t force); /* 0x0051F680 */
    void (*drawCity)(void *); /* 0x004DDDC0 */
    void (*drawEditor)(void *); /* 0x00533E70 */
    void (*drawEditorButtons)(void *,int32_t x,int32_t y,int32_t count); /* 0x00425730; native also passes its button list */
    void (*drawLanguage)(void *,int32_t group,int32_t entry,int32_t x,int32_t y,
        int32_t font,int32_t color,int32_t originX,int32_t originY); /* 0x004D62F0 */
    void *contentUserData; /* NULL retains userData for the five bound content children. */
    void *topbarUserData; /* NULL retains userData for0x0051F0A0. */
} SidebarBackgroundOperations;

/* Complete controllers00537100/00537120/0051E990. All drawing endpoints
 * must be real providers; this API does not create an operational sidebar. */
void SidebarDrawRightEdge800(const SidebarBackgroundState *,const SidebarBackgroundOperations *);
void SidebarDrawRightEdge1024(const SidebarBackgroundState *,const SidebarBackgroundOperations *);
void SidebarDrawBackground(const SidebarBackgroundState *,const SidebarBackgroundOperations *);
