#ifndef PHARAOH_ASSETS_SPRITE_LIBRARIES_H
#define PHARAOH_ASSETS_SPRITE_LIBRARIES_H

#include "pharaoh/assets/sprite_pixel_loading.h"

#include <stddef.h>
#include <stdint.h>

enum {
    PHARAOH_SPRITE_LIBRARY_NAME_BYTES = 260,
    PHARAOH_SPRITE_LIBRARY_COUNT = 30,
    PHARAOH_SPRITE_LIBRARY_BITMAP_COUNT = 200,
    /* the name width of an SG3 bitmap record */
    PHARAOH_SPRITE_LIBRARY_BITMAP_NAME_BYTES = 200,
    /* a library keeps each bitmap name in a path-wide slot */
    PHARAOH_SPRITE_LIBRARY_BITMAP_SLOT_BYTES = 260,
    PHARAOH_SPRITE_IMAGE_RECORD_BYTES = 64,
    PHARAOH_SPRITE_MANAGER_TAG_COUNT = 1000,
    PHARAOH_SPRITE_MANAGER_IMAGE_COUNT = 25500
};

/* One library record of the sprite manager 0x00F55BB0 (0xCC3C bytes). */
typedef struct PharaohSpriteLibrary {
    char name[PHARAOH_SPRITE_LIBRARY_NAME_BYTES];
    char bitmap_names[PHARAOH_SPRITE_LIBRARY_BITMAP_COUNT]
        [PHARAOH_SPRITE_LIBRARY_BITMAP_SLOT_BYTES];
    uint8_t *pixels;
    uint32_t pixel_bytes;
    uint32_t image_count;
    uint32_t tag_count;
    uint32_t first_image;
    uint32_t first_tag;
} PharaohSpriteLibrary;

typedef struct PharaohSpriteImageRecord {
    uint32_t pixel_offset;
    uint32_t pixel_bytes;
    uint32_t isometric_top_bytes;
    uint32_t library_index;
    union { uint32_t reserved_10; int32_t linked_image_offset; };
    int16_t width;
    int16_t height;
    uint32_t reserved_18;
    uint16_t tag_id;
    union { uint8_t reserved_1e[20];
        struct { int16_t animation_frames; uint16_t reserved_20;
            int16_t sprite_offset_x, sprite_offset_y; uint8_t reserved_26[10];
            uint8_t animation_can_reverse; /* +0x30 */ uint8_t reserved_31; };
    };
    uint8_t draw_type;
    uint8_t is_compressed;
    uint8_t is_external;
    uint8_t has_isometric_top;
    uint8_t reserved_36[2];
    uint8_t bitmap_id;
    union { uint8_t reserved_39[7];
        struct { uint8_t linked_native_39, animation_speed_id; /* +0x3A */
            uint8_t linked_native_3b, preview_animation_frame, /* +0x3C */
            linked_native_3d, has_linked_variant, linked_native_3f; };
    };
} PharaohSpriteImageRecord;

typedef struct PharaohSpriteTagRecord {
    uint32_t library_index;
    uint32_t image_index;
} PharaohSpriteTagRecord;

/* Sprite tags (rows of the tag table 0x00F55BB4) whose first image the
   storage yard and its cart pushers draw. */
enum PharaohStorageSpriteTag {
    StorageEmptyTag = 352,        /* 0x00F566B4 */
    StoragePileTag = 353,         /* 0x00F566BC */
    StorageExtendedPileTag = 714  /* 0x00F57204 */
};

typedef struct PharaohSpriteGroupRecord {
    uint32_t image_count;
    uint32_t first_image;
} PharaohSpriteGroupRecord;

typedef struct PharaohSpriteLibraryReadContext {
    const PharaohGameDataLoadContext *game_data;
    const PharaohSpritePixelLoadContext *pixels;
    uint32_t *pixel_cursor;
} PharaohSpriteLibraryReadContext;

_Static_assert(sizeof(PharaohSpriteImageRecord) ==
               PHARAOH_SPRITE_IMAGE_RECORD_BYTES,
               "sprite image records retain the native 64-byte format");
_Static_assert(offsetof(PharaohSpriteImageRecord, bitmap_id) == 0x38,
               "external SG3 bitmap index retains its native record offset");

/* The sprite manager 0x00F55BB0 in its native layout: the tag table,
   the library records, the image records and the load counters. */
typedef struct PharaohSpriteLibraryResetState {
    PharaohSpriteTagRecord tags[PHARAOH_SPRITE_MANAGER_TAG_COUNT];
    PharaohSpriteLibrary items[PHARAOH_SPRITE_LIBRARY_COUNT];
    PharaohSpriteImageRecord images[PHARAOH_SPRITE_MANAGER_IMAGE_COUNT];
    uint32_t tag_limits[PHARAOH_SPRITE_LIBRARY_COUNT];
    uint8_t *scratch_pixel_buffer;
    uint8_t *alternate_pixel_buffer;
    uint32_t next_tag;
    uint32_t next_image;
    uint32_t pixel_bytes;
    uint32_t loaded_count;
} PharaohSpriteLibraryResetState;

_Static_assert(offsetof(PharaohSpriteLibrary, bitmap_names) == 0x104,
               "library bitmap names keep their native record offset");
#if UINTPTR_MAX == 0xFFFFFFFFu
_Static_assert(offsetof(PharaohSpriteLibrary, pixels) == 0xCC24 &&
               offsetof(PharaohSpriteLibrary, pixel_bytes) == 0xCC28 &&
               offsetof(PharaohSpriteLibrary, image_count) == 0xCC2C &&
               offsetof(PharaohSpriteLibrary, tag_count) == 0xCC30 &&
               offsetof(PharaohSpriteLibrary, first_image) == 0xCC34 &&
               offsetof(PharaohSpriteLibrary, first_tag) == 0xCC38 &&
               sizeof(PharaohSpriteLibrary) == 0xCC3C,
               "library records retain the native 0xCC3C-byte layout");
_Static_assert(offsetof(PharaohSpriteLibraryResetState, items) == 0x1F40 &&
               offsetof(PharaohSpriteLibraryResetState, images) == 0x180E48 &&
               offsetof(PharaohSpriteLibraryResetState, tag_limits) == 0x30F548 &&
               offsetof(PharaohSpriteLibraryResetState, scratch_pixel_buffer) == 0x30F5C0 &&
               offsetof(PharaohSpriteLibraryResetState, alternate_pixel_buffer) == 0x30F5C4 &&
               offsetof(PharaohSpriteLibraryResetState, next_tag) == 0x30F5C8 &&
               offsetof(PharaohSpriteLibraryResetState, next_image) == 0x30F5CC &&
               offsetof(PharaohSpriteLibraryResetState, pixel_bytes) == 0x30F5D0 &&
               offsetof(PharaohSpriteLibraryResetState, loaded_count) == 0x30F5D4,
               "the sprite manager retains the native 0x00F55BB0 layout");
#endif

typedef void (*PharaohSpriteTagSyncWarningOperation)(
    void *user_data, const char *library_name, uint32_t actual_tags,
    uint32_t expected_tags);

typedef struct PharaohSpriteLibraryLoadContext {
    PharaohSpriteLibraryResetState *libraries;
    const PharaohSpriteLibraryReadContext *reader;
    PharaohSpriteImageRecord *images;
    PharaohSpriteTagRecord *tags;
    PharaohSpriteTagSyncWarningOperation show_tag_sync_warning;
    void *warning_user_data;
} PharaohSpriteLibraryLoadContext;

void pharaoh_sprite_libraries_reset(
    PharaohSpriteLibraryResetState *libraries,
    const PharaohSpritePixelLoadContext *pixel_context);
uint8_t pharaoh_sprite_libraries_load_one(
    const PharaohSpriteLibraryLoadContext *context,
    const char *const names[PHARAOH_SPRITE_LIBRARY_COUNT]);
uint8_t pharaoh_sprite_library_load_file(
    const PharaohSpriteLibraryLoadContext *context,
    const char *name, int32_t library_index);
uint8_t pharaoh_sprite_library_load_named(
    const PharaohSpriteLibraryLoadContext *context, const char *name);
void pharaoh_sprite_libraries_load_all(
    const PharaohSpriteLibraryLoadContext *context,
    const char *const names[PHARAOH_SPRITE_LIBRARY_COUNT]);
void pharaoh_sphinx_load_stage_libraries(
    const PharaohSpriteLibraryLoadContext *context, int16_t stage,
    const char *const stage_names[][3], const char *fixed_name);
uint8_t pharaoh_sprite_library_read(
    const PharaohSpriteLibraryReadContext *context,
    PharaohSpriteLibrary *library, const char *name, int32_t library_index,
    PharaohSpriteImageRecord *images, uint32_t first_image,
    PharaohSpriteTagRecord *tags, uint32_t first_tag);
uint32_t pharaoh_sprite_group_first_image(
    const PharaohSpriteGroupRecord *groups, int32_t group);
/* The main sprite object 0x00F55BB0 holds its images at +0x180E48
 * (0x010D69F8) and their count at +0x30F5CC (0x0126517C). */
const PharaohSpriteImageRecord *pharaoh_sprite_image_record(
    const PharaohSpriteImageRecord *images, int32_t image_count,
    int32_t image);
uint8_t pharaoh_sprite_image_dimensions(
    const PharaohSpriteImageRecord *images, int32_t image_count,
    int32_t image, int32_t *width, int32_t *height);
uint32_t pharaoh_sprite_animation_next_frame(
    const PharaohSpriteImageRecord *images, int32_t image_count,
    const uint8_t *animation_should_advance, int32_t image,
    uint32_t frame);

#endif
