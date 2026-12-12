#ifndef PHARAOH_RUNTIME_SMACKER_WINDOW_VIDEO_START_H
#define PHARAOH_RUNTIME_SMACKER_WINDOW_VIDEO_START_H

#include <stdint.h>

#include "pharaoh/runtime/graphics_refresh.h"

enum { PHARAOH_SMACKER_PATH_CAPACITY = 64 };

/* The DirectDraw lock description the native keeps at 0x00F540A8
   (DDSURFACEDESC, 108 bytes). */
typedef struct PharaohSmackerSurfaceDescription {
    uint32_t size_bytes;
    uint32_t flags;
    uint32_t height;
    uint32_t width;
    int32_t pitch;
    uint32_t back_buffer_count;
    uint32_t refresh_rate;
    uint32_t alpha_bit_depth;
    uint32_t reserved_20;
    void *surface_pixels;
    uint8_t color_keys_and_format[0x6c - 0x28];
} PharaohSmackerSurfaceDescription;

/* The leading fields of the movie handle that SmackOpen returns. */
typedef struct PharaohSmackerMovieHeader {
    uint32_t version;
    uint32_t width;
    uint32_t height;
    uint32_t frames;
    uint8_t reserved_10[0x374 - 0x10];
    uint32_t frame_number; /* the frame being decoded */
} PharaohSmackerMovieHeader;

typedef struct PharaohSmackerWindowVideoState {
    int32_t video_system_state; /* 0x00F54118 */
    int32_t playback_active; /* 0x00F54054 */
    int32_t return_window_id; /* 0x00F53FFC, the native reads its low byte */
    int32_t sound_binding_initialized;
    void *audio_driver;
    uint32_t display_surface_format;
    uint8_t movie_audio_setting;
    uint32_t surface_buffer_mode;
    int32_t movie_x;
    int32_t movie_y;
    int32_t movie_flags;
    int32_t resource_path_prepared; /* 0x00F5404C */
    void *movie_handle; /* 0x00F54114 */
    char movie_path[PHARAOH_SMACKER_PATH_CAPACITY]; /* 0x00F5400C */
    uint8_t *redraw_requested; /* 0x00E38DCA */
    PharaohGraphicsRefreshState *graphics_refresh_state;
    const PharaohGraphicsRefreshOperations *graphics_refresh_operations;
    void *const *front_surface; /* 0x00E39178, the primary surface */
    void *const *back_surface; /* 0x00E39174, the back buffer */
    PharaohSmackerSurfaceDescription *lock_description; /* 0x00F540A8 */
} PharaohSmackerWindowVideoState;

/* DirectDraw surface methods take the surface object as their first
   argument, as the native vtable calls do. */
typedef struct PharaohSmackerVideoDrawOperations {
    void *user_data;
    int32_t (*wait_for_movie)(void *user_data,
        void *movie); /* SmackWait, IAT 0x0056F320 */
    int32_t (*lock_surface)(void *user_data, void *surface, void *rect,
        PharaohSmackerSurfaceDescription *description, uint32_t flags,
        void *event); /* IDirectDrawSurface::Lock, vtable slot 25 */
    int32_t (*restore_surface)(void *user_data,
        void *surface); /* IDirectDrawSurface::Restore, vtable slot 27 */
    int32_t (*convert_surface_error)(void *user_data,
        int32_t result); /* 0x00427510 */
    void (*report_status)(void *user_data, const char *message,
        const char *detail, int32_t value); /* 0x004CE6E0 */
    void (*smack_to_buffer)(void *user_data, void *movie, int32_t x,
        int32_t y, int32_t destination_pitch, uint32_t movie_height,
        void *surface_pixels,
        uint32_t surface_buffer_mode); /* SmackToBuffer, IAT 0x0056F31C */
    void (*smack_do_frame)(void *user_data,
        void *movie); /* SmackDoFrame, IAT 0x0056F330 */
    int32_t (*unlock_surface)(void *user_data, void *surface,
        void *surface_pixels); /* IDirectDrawSurface::Unlock, vtable slot 32 */
    void (*smack_next_frame)(void *user_data,
        void *movie); /* SmackNextFrame, IAT 0x0056F334 */
    void (*close_movie)(void *user_data,
        void *movie); /* SmackClose, IAT 0x0056F32C */
    void (*close_media_resources)(void *user_data); /* 0x004CE2D0 */
    int32_t (*available_memory)(void *user_data); /* 0x004CFF20 */
} PharaohSmackerVideoDrawOperations;

typedef struct PharaohSmackerMovieOpenOperations {
    void *user_data;
    void (*bind_sound_to_miles)(void *user_data,
        void *audio_driver); /* SmackSoundUseMSS, IAT 0x0056F324 */
    void (*report_status)(void *user_data, const char *message,
        const char *detail, int32_t value); /* 0x004CE6E0 */
    void (*make_game_media_path)(void *user_data, const char *filename,
        char *path, uint32_t path_capacity); /* 0x004CBEA0 */
    int32_t (*probe_media_path)(void *user_data,
        const char *path); /* 0x004CE450 */
    void (*resolve_media_path)(void *user_data, char *path,
        uint32_t path_capacity); /* 0x004CE100 */
    void *(*open_movie)(void *user_data, const char *path,
        uint32_t sound_flags,
        uint32_t first_frame); /* SmackOpen, IAT 0x0056F328 */
    void (*close_media_resources)(void *user_data); /* 0x004CE2D0 */
    int32_t (*available_memory)(void *user_data); /* 0x004CFF20 */
    const PharaohSmackerVideoDrawOperations *video_draw_operations;
} PharaohSmackerMovieOpenOperations;

typedef struct PharaohSmackerWindowVideoStopOperations {
    void *user_data;
    void (*resolve_media_path)(void *user_data, char *path,
        uint32_t path_capacity); /* 0x004CE100 */
    void (*close_movie)(void *user_data, void *movie); /* SmackClose, IAT 0x0056F32C */
    void (*close_media_resources)(void *user_data); /* 0x004CE2D0 */
    void (*report_user_stop)(void *user_data, const char *path); /* 0x004CE6E0 */
    int32_t (*available_memory)(void *user_data); /* 0x004CFF20 */
    void (*report_memory_after_stop)(void *user_data, int32_t value); /* 0x004CE6E0 */
} PharaohSmackerWindowVideoStopOperations;

/* Typed translation of 0x00538DC0, directly composing the clean 0x00538E30
   owner and retaining the EXE's return-window and status rules. */
int32_t pharaoh_smacker_window_video_start(
    PharaohSmackerWindowVideoState *state, const char *filename,
    int32_t x, int32_t y, int32_t flags, int32_t return_window_id,
    const PharaohSmackerMovieOpenOperations *operations);

/* Typed translation of 0x00538E30. File/media and Smacker APIs are explicit
   runtime operations; sound preparation, refresh, and playback state order
   remain in C. */
int32_t pharaoh_smacker_movie_open(
    PharaohSmackerWindowVideoState *state, const char *filename,
    int32_t x, int32_t y, int32_t flags,
    const PharaohSmackerMovieOpenOperations *operations);

/* Typed translation of 0x00538FA0. DirectDraw and SmackW32 calls are typed
   operations; surface-loss policy, frame progression and natural completion
   remain in C. */
int32_t pharaoh_smacker_video_draw(
    PharaohSmackerWindowVideoState *state,
    const PharaohSmackerVideoDrawOperations *operations);

/* Typed translation of 0x00539220, which completes playback and restores
   the requested return window. */
void pharaoh_smacker_window_video_end(PharaohSmackerWindowVideoState *state);

/* Typed translation of 0x00539170. Performs stop side effects in native
   order and then applies the shared video-end state transition. */
void pharaoh_smacker_window_video_stop(
    PharaohSmackerWindowVideoState *state,
    const PharaohSmackerWindowVideoStopOperations *operations);

#endif
