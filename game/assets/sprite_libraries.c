#include "pharaoh/assets/sprite_libraries.h"

#include "pharaoh/assets/sprite_pixel_loading.h"
#include "pharaoh/assets/sprite_pixel_conversion.h"

#include <stddef.h>
#include <string.h>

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
            if (image->draw_type == 30) {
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
static const uint32_t tag_limits[PHARAOH_SPRITE_LIBRARY_COUNT] = {
    0x27, 0xfd, 0x10e, 0x1f2, 0x234, 0x235, 0x236, 0x237, 0x238, 0x239,
    0x240, 0x241, 0x27a, 0x282, 0x293, 0x2c7, 0x2f0, 0x2fc, 0x2fd, 0x2fe,
    0x2ff, 0x300, 0x301, 0x312, 0x317, 0x32c, 0x33c, 0x353, 0x370, 0x393
};

/* Complete one-callee C translation of Pharaoh.exe 0x0053D850. */
void pharaoh_sphinx_load_stage_libraries(
    const PharaohSpriteLibraryLoadContext *context, int16_t stage,
    const char *const stage_names[][3], const char *fixed_name)
{
    pharaoh_sprite_library_load_file(context, stage_names[stage][0], 5);
    pharaoh_sprite_library_load_file(context, stage_names[stage][1], 6);
    pharaoh_sprite_library_load_file(context, stage_names[stage][2], 7);
    pharaoh_sprite_library_load_file(context, fixed_name, 8);
}

void pharaoh_sprite_libraries_reset(
    PharaohSpriteLibraryResetState *libraries,
    const PharaohSpritePixelLoadContext *pixel_context)
{
    pharaoh_sprite_release_pixels(pixel_context,
        &libraries->alternate_pixel_buffer, 0);
    pharaoh_sprite_release_pixels(pixel_context,
        &libraries->scratch_pixel_buffer, 0);

    for (uint32_t index = 0; index < PHARAOH_SPRITE_LIBRARY_COUNT; ++index) {
        PharaohSpriteLibrary *library = &libraries->items[index];
        if (library->pixels != NULL) {
            pixel_context->memory_operations->release(
                pixel_context->memory_user_data, library->pixels);
            library->pixels = NULL;
        }

        library->name[0] = '\0';
        library->pixel_bytes = 0;
        library->image_count = 0;
        library->tag_count = 0;
        libraries->tag_limits[index] = tag_limits[index];
    }

    libraries->loaded_count = 0;
    libraries->next_tag = 1;
    libraries->next_image = 1;
    libraries->pixel_bytes = 0;
}

static uint8_t names_equal_ignoring_ascii_case(const char *left,
    const char *right)
{
    while (*left != '\0' && *right != '\0') {
        unsigned char a = (unsigned char)*left++;
        unsigned char b = (unsigned char)*right++;
        if (a >= 'A' && a <= 'Z') {
            a = (unsigned char)(a + ('a' - 'A'));
        }
        if (b >= 'A' && b <= 'Z') {
            b = (unsigned char)(b + ('a' - 'A'));
        }
        if (a != b) {
            return 0;
        }
    }
    return (uint8_t)(*left == *right);
}

uint8_t pharaoh_sprite_library_load_file(
    const PharaohSpriteLibraryLoadContext *context,
    const char *name, int32_t library_index)
{
    PharaohSpriteLibraryResetState *libraries = context->libraries;
    PharaohSpriteLibrary *library;
    uint32_t first_image;
    uint32_t first_tag;
    uint8_t is_new;
    uint8_t already_loaded = 0;
    uint8_t result = 1;

    if (name == NULL) {
        return 0;
    }
    if (library_index == -1) {
        library_index = (int32_t)libraries->loaded_count;
    }

    library = &libraries->items[library_index];
    is_new = (uint8_t)(library->image_count == 0);
    if (is_new != 0) {
        first_tag = libraries->next_tag;
        first_image = libraries->next_image;
    } else {
        already_loaded = names_equal_ignoring_ascii_case(name, library->name);
        first_image = library->first_image;
        first_tag = library->first_tag;
        libraries->pixel_bytes -= library->pixel_bytes;
    }

    if (already_loaded == 0) {
        result = pharaoh_sprite_library_read(context->reader, library, name,
            library_index, context->images + first_image, first_image,
            context->tags + first_tag, first_tag);
        if (result != 0 && is_new != 0) {
            libraries->next_tag += library->tag_count;
            libraries->next_image += library->image_count;
            ++libraries->loaded_count;
        }
    }

    libraries->pixel_bytes += library->pixel_bytes;
    {
        const int32_t previous_end = library_index > 0
            ? (int32_t)libraries->tag_limits[library_index - 1] - 1
            : 0;
        const int32_t expected_count =
            ((int32_t)libraries->tag_limits[library_index] - 1) -
            previous_end;
        if ((int32_t)library->tag_count != expected_count) {
            context->show_tag_sync_warning(context->warning_user_data,
                name, library->tag_count, (uint32_t)expected_count);
        }
    }
    return result;
}

uint8_t pharaoh_sprite_library_load_named(
    const PharaohSpriteLibraryLoadContext *context, const char *name)
{
    return pharaoh_sprite_library_load_file(context, name, -1);
}

uint8_t pharaoh_sprite_libraries_load_one(
    const PharaohSpriteLibraryLoadContext *context,
    const char *const names[PHARAOH_SPRITE_LIBRARY_COUNT])
{
    uint32_t index = context->libraries->loaded_count;
    if (index >= PHARAOH_SPRITE_LIBRARY_COUNT) {
        return 0;
    }

    const char *name = names[index];
    if (name == NULL || name[0] == '\0') {
        return 0;
    }
    return pharaoh_sprite_library_load_named(context, name);
}

void pharaoh_sprite_libraries_load_all(
    const PharaohSpriteLibraryLoadContext *context,
    const char *const names[PHARAOH_SPRITE_LIBRARY_COUNT])
{
    uint8_t result = 1;
    do {
        uint32_t index = context->libraries->loaded_count;
        if (index >= PHARAOH_SPRITE_LIBRARY_COUNT) {
            return;
        }

        const char *name = names[index];
        if (name != NULL && name[0] != '\0') {
            result = pharaoh_sprite_library_load_named(context, name);
        }
    } while (result != 0);
}

/* Complete C translation of Pharaoh.exe 0x004381A0. */
uint32_t pharaoh_sprite_group_first_image(
    const PharaohSpriteGroupRecord *groups, int32_t group)
{
    return groups[group].first_image;
}

/* Complete C translation of Pharaoh.exe 0x00438180. */
const PharaohSpriteImageRecord *pharaoh_sprite_image_record(
    const PharaohSpriteImageRecord *images, int32_t image_count,
    int32_t image)
{
    if (image >= image_count) image = 0;
    return &images[image];
}

/* Complete logical-byte C translation of Pharaoh.exe 0x0053E530. */
uint8_t pharaoh_sprite_image_dimensions(
    const PharaohSpriteImageRecord *images, int32_t image_count,
    int32_t image, int32_t *width, int32_t *height)
{
    *height = 0;
    *width = 0;
    if (image <= 0 || image >= 25500) return 0;
    if (image >= image_count) image = 0;
    *width = images[image].width;
    *height = images[image].height;
    return 1;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x0052F790. */
uint32_t pharaoh_sprite_animation_next_frame(
    const PharaohSpriteImageRecord *images, int32_t image_count,
    const uint8_t *animation_should_advance, int32_t image,
    uint32_t frame)
{
    const PharaohSpriteImageRecord *record;
    int16_t frame_count;
    uint32_t next;
    if ((int32_t)frame < 1) frame = 1;
    record = &images[image >= image_count ? 0 : image];
    /* 0x00605B38 holds one advance flag per animation speed (+0x3A). */
    if (animation_should_advance[record->animation_speed_id] == 0u)
        return frame;
    frame_count = record->animation_frames;
    if (record->animation_can_reverse == 0u) {
        if ((int32_t)(frame + 1u) <= (int32_t)frame_count)
            return frame + 1u;
    } else if ((frame & 0x80u) == 0u) {
        next = (frame & 0x7fu) + 1u;
        if ((int32_t)next <= (int32_t)frame_count) return next;
        return (uint32_t)(int32_t)frame_count | 0x80u;
    } else {
        next = (frame & 0x7fu) - 1u;
        if ((int32_t)next > 0) return next | 0x80u;
    }
    return 1;
}
