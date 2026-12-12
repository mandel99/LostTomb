#include "pharaoh/runtime/smacker_window_video_start.h"
#include "pharaoh/runtime/platform_measure_speed.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    SMACKER_WINDOW_PLAYING = 0x13,
    SMACKER_VIDEO_SYSTEM_MODE_FULLSCREEN = 2,
    SMACKER_SOUND_FLAG = 0x2000,
    SMACKER_SPECIAL_SOUND_RETURN_WINDOW_A = 0x41,
    SMACKER_SPECIAL_SOUND_RETURN_WINDOW_B = 0x3c,
    SMACKER_SURFACE_FORMAT_565 = 0x565,
    SMACKER_SURFACE_MODE_565 = 0xc0000000u,
    SMACKER_SURFACE_MODE_OTHER = 0x80000000u
};
static const uint32_t smacker_open_frame_limit = UINT32_MAX;
static const uint32_t smacker_surface_lost_hresult = UINT32_C(0x887601c2);
static const uint32_t smacker_lock_wait = 1; /* DDLOCK_WAIT */

/* Status texts 0x005F9014, 0x005F8FFC, 0x005F902C, 0x005F8FE4, 0x00576364. */
static const char smacker_starting[] = "OK :SMK starting smack ";
static const char smacker_open_failed[] = "ERR:SMK Could not open ";
static const char smacker_natural_end[] = "OK :SMK natural end of ";
static const char smacker_memory_after[] = "MEM:Max alloc after = ";
static const char smacker_lock_failed[] =
    "ERR:SMK releasing write_to_primary, surface lock error:";

_Static_assert(sizeof(PharaohSmackerSurfaceDescription) == 0x6c,
    "Smacker frame lock scratch buffer is 108 bytes");
_Static_assert(offsetof(PharaohSmackerSurfaceDescription, pitch) == 0x10 &&
    offsetof(PharaohSmackerSurfaceDescription, surface_pixels) == 0x24,
    "DDSURFACEDESC pitch and surface pointer");
_Static_assert(offsetof(PharaohSmackerMovieHeader, height) == 0x08 &&
    offsetof(PharaohSmackerMovieHeader, frames) == 0x0c &&
    offsetof(PharaohSmackerMovieHeader, frame_number) == 0x374,
    "Smacker handle height, frame count and frame number");

static int32_t smacker_native_integer_increment(int32_t value)
{
    const uint32_t incremented_bits = (uint32_t)value + UINT32_C(1);
    int32_t native_value;
    memcpy(&native_value, &incremented_bits, sizeof(native_value));
    return native_value;
}

/* SmackToBuffer and SmackDoFrame into the locked surface, then Unlock; the
   native reloads the surface cell for the Unlock (0x00539081, 0x005390E0). */
static void smacker_decode_into(PharaohSmackerWindowVideoState *state,
    const PharaohSmackerVideoDrawOperations *operations,
    void *const *surface)
{
    const PharaohSmackerSurfaceDescription *const description =
        state->lock_description;
    operations->smack_to_buffer(operations->user_data, state->movie_handle,
        state->movie_x, state->movie_y, description->pitch,
        ((const PharaohSmackerMovieHeader *)state->movie_handle)->height,
        description->surface_pixels, state->surface_buffer_mode);
    operations->smack_do_frame(operations->user_data, state->movie_handle);
    (void)operations->unlock_surface(operations->user_data, *surface,
        state->lock_description->surface_pixels);
}

int32_t pharaoh_smacker_video_draw(
    PharaohSmackerWindowVideoState *state,
    const PharaohSmackerVideoDrawOperations *operations)
{
    int32_t lock_result;
    if (state->playback_active == 0) {
        return 0;
    }
    if (operations->wait_for_movie(operations->user_data,
            state->movie_handle) != 0) {
        return 0;
    }
    memset(state->lock_description, 0, sizeof(*state->lock_description));
    state->lock_description->size_bytes =
        (uint32_t)sizeof(*state->lock_description);
    if (state->graphics_refresh_state->smacker_uses_front_surface != 0) {
        lock_result = operations->lock_surface(operations->user_data,
            *state->front_surface, NULL, state->lock_description,
            smacker_lock_wait, NULL);
        if ((uint32_t)lock_result == smacker_surface_lost_hresult) {
            /* The native retries while Restore returns DD_OK. */
            while (operations->restore_surface(operations->user_data,
                    *state->front_surface) == 0) {
            }
        } else if (lock_result != 0) {
            operations->report_status(operations->user_data,
                smacker_lock_failed, NULL,
                smacker_native_integer_increment(
                    operations->convert_surface_error(operations->user_data,
                        lock_result)));
            state->graphics_refresh_state->smacker_uses_front_surface = 0;
        } else {
            smacker_decode_into(state, operations, state->front_surface);
        }
    } else if (operations->lock_surface(operations->user_data,
            *state->back_surface, NULL, state->lock_description,
            smacker_lock_wait, NULL) == 0) {
        smacker_decode_into(state, operations, state->back_surface);
    }
    {
        const PharaohSmackerMovieHeader *const movie = state->movie_handle;
        if (movie->frame_number < movie->frames - UINT32_C(1)) {
            operations->smack_next_frame(operations->user_data,
                state->movie_handle);
            return 1;
        }
    }
    if (state->movie_handle != NULL) {
        operations->close_movie(operations->user_data, state->movie_handle);
        state->movie_handle = NULL;
    }
    operations->close_media_resources(operations->user_data);
    operations->report_status(operations->user_data, smacker_natural_end,
        state->movie_path, 0);
    operations->report_status(operations->user_data, smacker_memory_after,
        NULL, smacker_native_integer_increment(
            operations->available_memory(operations->user_data)));
    pharaoh_smacker_window_video_end(state);
    return 1;
}

int32_t pharaoh_smacker_movie_open(
    PharaohSmackerWindowVideoState *state, const char *filename,
    int32_t x, int32_t y, int32_t flags,
    const PharaohSmackerMovieOpenOperations *operations)
{
    uint32_t sound_flags = 0;
    state->playback_active = 0;
    state->graphics_refresh_state->smacker_video_playing = 0;
    if (state->sound_binding_initialized == 0) {
        operations->bind_sound_to_miles(operations->user_data,
            state->audio_driver);
        state->sound_binding_initialized = 1;
    }
    operations->report_status(operations->user_data, smacker_starting,
        filename, 0);
    state->movie_x = x;
    state->movie_y = y;
    state->surface_buffer_mode = state->display_surface_format ==
        SMACKER_SURFACE_FORMAT_565 ? SMACKER_SURFACE_MODE_565 :
        SMACKER_SURFACE_MODE_OTHER;
    state->movie_handle = NULL;
    state->movie_flags = flags;
    operations->make_game_media_path(operations->user_data, filename,
        state->movie_path, PHARAOH_SMACKER_PATH_CAPACITY);
    state->resource_path_prepared = operations->probe_media_path(
        operations->user_data, state->movie_path);
    if (state->resource_path_prepared == 0) {
        operations->resolve_media_path(operations->user_data,
            state->movie_path, PHARAOH_SMACKER_PATH_CAPACITY);
    }
    if (state->audio_driver != NULL &&
        ((state->return_window_id == SMACKER_SPECIAL_SOUND_RETURN_WINDOW_A ||
            state->return_window_id == SMACKER_SPECIAL_SOUND_RETURN_WINDOW_B) ||
            state->movie_audio_setting != 0)) {
        sound_flags = SMACKER_SOUND_FLAG;
    }
    state->movie_handle = operations->open_movie(operations->user_data,
        state->movie_path, sound_flags, smacker_open_frame_limit);
    if (state->movie_handle == NULL) {
        operations->close_media_resources(operations->user_data);
        operations->report_status(operations->user_data,
            smacker_open_failed, state->movie_path, 0);
        operations->report_status(operations->user_data,
            smacker_memory_after, NULL, smacker_native_integer_increment(
                operations->available_memory(operations->user_data)));
        return 0;
    }
    pharaoh_actor_walking_no_operation();
    pharaoh_actor_walking_no_operation();
    pharaoh_graphics_refresh_screen(state->graphics_refresh_state,
        state->graphics_refresh_operations, 1);
    state->playback_active = 1;
    state->graphics_refresh_state->smacker_video_playing = 1;
    (void)pharaoh_smacker_video_draw(state,
        operations->video_draw_operations);
    operations->close_media_resources(operations->user_data);
    return 1;
}

int32_t pharaoh_smacker_window_video_start(
    PharaohSmackerWindowVideoState *state, const char *filename,
    int32_t x, int32_t y, int32_t flags, int32_t return_window_id,
    const PharaohSmackerMovieOpenOperations *operations)
{
    if (state->video_system_state == 0) {
        return 0;
    }

    state->return_window_id = return_window_id;
    if (pharaoh_smacker_movie_open(state, filename, x, y, flags,
            operations) == 0) {
        state->graphics_refresh_state->current_window_id =
            (uint8_t)return_window_id;
        if (state->video_system_state ==
                SMACKER_VIDEO_SYSTEM_MODE_FULLSCREEN) {
            *state->redraw_requested = 1;
        }
        return 0;
    }

    state->graphics_refresh_state->current_window_id =
        SMACKER_WINDOW_PLAYING;
    return 1;
}

void pharaoh_smacker_window_video_end(PharaohSmackerWindowVideoState *state)
{
    state->graphics_refresh_state->current_window_id =
        (uint8_t)state->return_window_id;
    state->playback_active = 0;
    state->graphics_refresh_state->smacker_video_playing = 0;
    if (state->video_system_state ==
            SMACKER_VIDEO_SYSTEM_MODE_FULLSCREEN) {
        *state->redraw_requested = 1;
    }
    state->video_system_state = 0;
}

void pharaoh_smacker_window_video_stop(
    PharaohSmackerWindowVideoState *state,
    const PharaohSmackerWindowVideoStopOperations *operations)
{
    if (state->playback_active != 0) {
        if (state->resource_path_prepared == 0) {
            operations->resolve_media_path(operations->user_data,
                state->movie_path, PHARAOH_SMACKER_PATH_CAPACITY);
        }

        if (state->movie_handle != NULL) {
            operations->close_movie(operations->user_data,
                state->movie_handle);
            state->movie_handle = NULL;
        }

        operations->close_media_resources(operations->user_data);
        operations->report_user_stop(operations->user_data,
            state->movie_path);
        operations->report_memory_after_stop(operations->user_data,
            smacker_native_integer_increment(
                operations->available_memory(operations->user_data)));
        pharaoh_smacker_window_video_end(state);
    }
}
