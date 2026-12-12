#include "pharaoh/assets/sprite_libraries.h"

#include "pharaoh/assets/sprite_pixel_loading.h"

#include <stddef.h>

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
