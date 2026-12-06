#ifndef PHARAOH_RENDERING_EDITOR_TOOL_GHOST_H
#define PHARAOH_RENDERING_EDITOR_TOOL_GHOST_H

#include <stdint.h>

#include "pharaoh/rendering/city_building_ghost.h"
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/rendering/upper_sprite_draw.h"
#include "pharaoh/runtime/city_view.h"

/* Native 20-byte editor tool record (0x005D06E4): image group, image offset. */
typedef struct PharaohEditorToolImage {
    int32_t image_group;
    int32_t image_offset;
    uint8_t reserved[12];
} PharaohEditorToolImage;

typedef struct PharaohEditorToolGhostContext {
    const PharaohCityViewContext *view;           /* 0x004F0BA0 */
    PharaohImageDrawContext *images;              /* 0x0053E590/0x0053F4F0 */
    const PharaohUpperSpriteDrawContext *upper;   /* 0x0053F250 */
    const PharaohGhostImageGroup *image_groups;   /* 0x00F55BB4 */
    const PharaohEditorToolImage *tools;          /* 0x005D06E4 */
    const int32_t *tool;                          /* 0x006059E8 */
    const int32_t *variant;                       /* 0x00BC96D4 */
    const int32_t *cursor_x, *cursor_y;           /* 0x00BCA304/0x00BCA308 */
    const int32_t *tile_height;                   /* 0x0070E44C */
    const int32_t *blocked_image;                 /* 0x00F56BE4 */
    const int32_t (*tile_offsets)[2];             /* 0x005CFCF0, 4 rows */
    uint16_t *tint;                               /* 0x0070E120 */
} PharaohEditorToolGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x0043E090: the selected
   editor tool image under the cursor, green; the native placement check
   0x0047D350 always returns 0, so the red tile branch is unreachable but kept. */
void pharaoh_editor_tool_ghost_draw(const PharaohEditorToolGhostContext *c);

#endif
