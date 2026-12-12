/* The SG3 library reader 0x0053DFF0, kept apart from the manager methods
   0x0053DB60..0x0053DD90 that call it. */
#include "pharaoh/assets/sprite_libraries.h"

#include "pharaoh/assets/sprite_pixel_loading.h"
#include "pharaoh/assets/sprite_pixel_conversion.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/assets/image_draw_type_ids.h"

enum {
    PHARAOH_SG3_GROUP_COUNT = 300,
    PHARAOH_SG3_IMAGE_RECORD_COUNT = 13224,
    PHARAOH_SG3_SYSTEM_IMAGE_COUNT = 200,
    PHARAOH_SG3_SYSTEM_PIXEL_BYTES = 0x992E,
    PHARAOH_SPRITE_DATA_PATH_BYTES = 260
};

/* The part of an .sg3 file the reader loads (0xD8928 bytes). */
typedef struct PharaohSg3File {
    uint8_t reserved_00[0x10];
    uint32_t image_count;
    uint32_t bitmap_count;
    uint8_t reserved_18[0x50 - 0x18];
    int16_t group_first_images[PHARAOH_SG3_GROUP_COUNT];
    /* each bitmap record begins with the bitmap file name */
    char bitmap_records[PHARAOH_SPRITE_LIBRARY_BITMAP_COUNT]
        [PHARAOH_SPRITE_LIBRARY_BITMAP_NAME_BYTES];
    PharaohSpriteImageRecord unused_image;
    PharaohSpriteImageRecord images[PHARAOH_SG3_IMAGE_RECORD_COUNT];
} PharaohSg3File;

_Static_assert(offsetof(PharaohSg3File, image_count) == 0x10 &&
    offsetof(PharaohSg3File, group_first_images) == 0x50 &&
    offsetof(PharaohSg3File, bitmap_records) == 0x2a8 &&
    offsetof(PharaohSg3File, images) == 0x9f28 &&
    sizeof(PharaohSg3File) == 0xd8928,
    "SG3 metadata keeps the native file layout");

static char *append_string(char *destination, const char *source)
{
    while (*destination != '\0') {
        ++destination;
    }
    while ((*destination = *source) != '\0') {
        ++destination;
        ++source;
    }
    return destination;
}

static void copy_string(char *destination, const char *source)
{
    while ((*destination = *source) != '\0') {
        ++destination;
        ++source;
    }
}

uint8_t pharaoh_sprite_library_read(
    const PharaohSpriteLibraryReadContext *context,
    PharaohSpriteLibrary *library, const char *name, int32_t library_index,
    PharaohSpriteImageRecord *images, uint32_t first_image,
    PharaohSpriteTagRecord *tags, uint32_t first_tag)
{
    PharaohSg3File metadata;
    char path[PHARAOH_SPRITE_DATA_PATH_BYTES] = "data\\";
    uint32_t previous_image_count = library->image_count;
    uint32_t system_image_skip = 0;
    uint32_t pixel_skip = 0;
    uint32_t cursor;
    uint8_t loaded;

    if (library->pixels != NULL) {
        context->pixels->memory_operations->release(
            context->pixels->memory_user_data, library->pixels);
        library->pixels = NULL;
    }
    library->name[0] = '\0';
    library->pixel_bytes = 0;
    library->image_count = 0;
    library->tag_count = 0;
    append_string(library->name, name);
    append_string(path, name);
    append_string(path, ".sg3");
    library->first_image = first_image;
    library->first_tag = first_tag;

    /* The native failure path reads fields from an uninitialized stack buffer.
       This typed reader processes metadata only when the SG3 read succeeds. */
    if (pharaoh_load_game_data(context->game_data, path, &metadata, 0) != 0) {
        const uint32_t file_image_count = metadata.image_count;
        const uint32_t bitmap_count = metadata.bitmap_count;

        if (library_index != 0 &&
            strcmp(metadata.bitmap_records[0], "system.bmp") == 0) {
            system_image_skip = PHARAOH_SG3_SYSTEM_IMAGE_COUNT;
            pixel_skip = PHARAOH_SG3_SYSTEM_PIXEL_BYTES;
        }

        library->image_count = file_image_count - system_image_skip;
        memcpy(images, &metadata.images[system_image_skip],
            (size_t)library->image_count * sizeof(*images));

        for (uint32_t group = 0; group < PHARAOH_SG3_GROUP_COUNT; ++group) {
            const int32_t image_number =
                (int32_t)metadata.group_first_images[group] - (int32_t)system_image_skip;
            if (image_number <= 0) {
                continue;
            }

            const uint32_t tag_index = library->tag_count++;
            const uint16_t tag_id = (uint16_t)(first_tag + tag_index);
            tags[tag_index].library_index = (uint32_t)library_index;
            tags[tag_index].image_index =
                (uint32_t)image_number + first_image - 1u;
            memcpy(&images[image_number - 1].tag_id, &tag_id,
                sizeof(tag_id));
        }

        for (uint32_t file = 0; file < bitmap_count; ++file) {
            copy_string(library->bitmap_names[file], metadata.bitmap_records[file]);
        }
    }

    library->pixel_bytes = pharaoh_sprite_load_pixels(context->pixels, name,
        &library->pixels, 0, 0, 0, 0, pixel_skip);
    loaded = (uint8_t)(library->pixel_bytes != 0);
    if (loaded != 0) {
        cursor = (uint32_t)sizeof(uint32_t);
        *context->pixel_cursor = cursor;
        for (uint32_t index = 0; index < library->image_count; ++index) {
            PharaohSpriteImageRecord *image = &images[index];
            image->library_index = (uint32_t)library_index;
            if (image->is_external != 0) {
                if (image->pixel_offset == 0) {
                    image->pixel_offset = 1;
                }
                continue;
            }

            image->pixel_offset = cursor;
            cursor += image->pixel_bytes;
            if ((int32_t)image->pixel_bytes <= 0) {
                continue;
            }

            uint8_t *pixel_data = library->pixels + image->pixel_offset;
            if (image->draw_type == ImageDrawIsometric) {
                if (image->has_isometric_top == 0) {
                    pharaoh_sprite_convert_raw_555_to_565(
                        context->pixels->pixel_mode, pixel_data,
                        (int32_t)image->pixel_bytes);
                } else {
                    pharaoh_sprite_convert_raw_555_to_565(
                        context->pixels->pixel_mode, pixel_data,
                        (int32_t)image->isometric_top_bytes);
                    pharaoh_sprite_convert_compressed_555_to_565(
                        context->pixels->pixel_mode,
                        pixel_data + image->isometric_top_bytes,
                        (int32_t)(image->pixel_bytes -
                            image->isometric_top_bytes));
                }
            } else {
                image->has_isometric_top = 0;
                if (image->is_compressed != 0) {
                    pharaoh_sprite_convert_compressed_555_to_565(
                        context->pixels->pixel_mode, pixel_data,
                        (int32_t)image->pixel_bytes);
                } else {
                    pharaoh_sprite_convert_raw_555_to_565(
                        context->pixels->pixel_mode, pixel_data,
                        (int32_t)image->pixel_bytes);
                }
            }
        }
        *context->pixel_cursor = cursor;
    }

    if ((int32_t)library->image_count <= (int32_t)previous_image_count) {
        library->image_count = previous_image_count;
    }
    return loaded;
}
