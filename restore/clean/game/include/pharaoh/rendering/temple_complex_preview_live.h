#ifndef PHARAOH_TEMPLE_COMPLEX_PREVIEW_LIVE_H
#define PHARAOH_TEMPLE_COMPLEX_PREVIEW_LIVE_H
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/rendering/upper_sprite_draw.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/assets/sprite_libraries.h"
#include <stddef.h>

typedef struct PharaohTemplePreviewOffset { int32_t x,y; } PharaohTemplePreviewOffset;
typedef struct PharaohTemplePreviewPart {
    int32_t group, image_offset[4];
} PharaohTemplePreviewPart;
typedef struct PharaohTemplePreviewImageGroup {
    int32_t first_image; uint32_t reserved;
} PharaohTemplePreviewImageGroup;
typedef struct PharaohTemplePreviewPlayer {
    uint8_t reserved[0x4478];
    int16_t fixed_rotation;
    uint8_t tail[0x49d8-0x447a];
} PharaohTemplePreviewPlayer;
_Static_assert(sizeof(PharaohTemplePreviewPart)==20,"native table stride");
_Static_assert(sizeof(PharaohTemplePreviewOffset)==8,"native offset stride");
_Static_assert(sizeof(PharaohTemplePreviewImageGroup)==8,"native group stride");
_Static_assert(sizeof(PharaohTemplePreviewPlayer)==0x49d8 && offsetof(PharaohTemplePreviewPlayer,fixed_rotation)==0x4478,"native player layout");
typedef struct PharaohTempleComplexPreviewLive {
    const int32_t *cursor_x,*cursor_y; /* 00BCA304,00BCA308 */
    const int32_t *view_orientation,*grid_origin; /* 00BCA2E0,00BCA2D8 */
    int32_t *rotation; /* 00BC9714 */
    const int32_t *current_player; /* 00EAAC28 */
    const PharaohTemplePreviewPlayer *players; /* 00EA1870 */
    const uint32_t *terrain; /* 00AF598C */
    const PharaohTemplePreviewOffset *anchors; /* 005E00CC,16 rows */
    const PharaohTemplePreviewPart *parts; /* 005DF9B0,91 rows */
    const PharaohTemplePreviewImageGroup *groups; /* 00F55BB4 */
    const PharaohTemplePreviewOffset *middle_offsets,*end_offsets; /* 005DF850,005DF870 */
    const int32_t *middle_adjust,*end_adjust; /* 005DF890,005DF8A0 */
    const int32_t *double_width,*double_height,*tile_width,*tile_height; /* 0070E458,448,45C,44C */
    const int32_t *ghost_image,*first_image,*middle_image,*last_image; /* 00F56BE4,6D7C,6D84,6D8C */
    uint16_t *tint; /* 0070E120, aliases image draw tint */
    const char *const *library_names; /* 005E018C, five names */
    const PharaohCityViewContext *view;
    PharaohImageDrawContext *images;
    const PharaohUpperSpriteDrawContext *upper;
    const PharaohSpriteLibraryLoadContext *library;
    int16_t (*async_key_state)(int32_t); /* IAT 0056F1E4 */
} PharaohTempleComplexPreviewLive;
/* Valid native inputs: temple type 60..69, orientation 0/2/4/6, rotation 0..3,
 * bordered terrain grid; all pointed contexts share native live state. */
void pharaoh_temple_complex_preview_live(const PharaohTempleComplexPreviewLive *,int32_t type); /* 004C0F30 */
#endif
