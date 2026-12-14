#pragma once

#include <stdint.h>

#include "rendering/CityBuildingGhost.h"
#include "rendering/ImageDraw.h"
#include "rendering/UpperSpriteDraw.h"
#include "runtime/CityView.h"

typedef struct EditorToolGhostContext {
    const CityViewContext *view;           /* 0x004F0BA0 */
    ImageDrawContext *images;              /* 0x0053E590/0x0053F4F0 */
    const UpperSpriteDrawContext *upper;   /* 0x0053F250 */
    const GhostImageGroup *imageGroups;   /* 0x00F55BB4 */
    const BuildingTypeProperties *tools;   /* 0x005D06DC */
    const int32_t *tool;                          /* 0x006059E8 */
    const int32_t *variant;                       /* 0x00BC96D4 */
    const int32_t *cursorX, *cursorY;           /* 0x00BCA304/0x00BCA308 */
    const int32_t *tileHeight;                   /* 0x0070E44C */
    const int32_t *blockedImage;                 /* 0x00F56BE4 */
    const int32_t (*tileOffsets)[2];             /* 0x005CFCF0, 4 rows */
    uint16_t *tint;                               /* 0x0070E120 */
} EditorToolGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x0043E090: the selected
   editor tool image under the cursor, green; the native placement check
   0x0047D350 always returns 0, so the red tile branch is unreachable but kept. */
void EditorToolGhostDraw(const EditorToolGhostContext *c);
