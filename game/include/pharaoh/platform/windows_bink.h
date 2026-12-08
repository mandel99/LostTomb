#ifndef PHARAOH_PLATFORM_WINDOWS_BINK_H
#define PHARAOH_PLATFORM_WINDOWS_BINK_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "pharaoh/runtime/video_player.h"
#include "pharaoh/runtime/video_blit.h"
#include "pharaoh/runtime/status_log_format.h"

typedef struct PharaohWindowsBink {
    HMODULE module;
    void *(WINAPI *open)(const char *filename, uint32_t flags);
    void (WINAPI *close)(void *movie);
    void (WINAPI *buffer_close)(void *buffer);
    void (WINAPI *do_frame)(void *movie);
    void (WINAPI *next_frame)(void *movie);
    void (WINAPI *service)(void *movie);
    int32_t (WINAPI *wait)(void *movie);
    const char *(WINAPI *get_error)(void);
    int32_t (WINAPI *set_sound_system)(FARPROC open_miles, uint32_t device);
    uint32_t (WINAPI *surface_type)(void *surface);
    int32_t (WINAPI *copy_to_buffer)(void *movie, void *destination,
                                     int32_t pitch, uint32_t height,
                                     int32_t x, int32_t y, uint32_t surface_type);
    FARPROC open_miles;
    void *presentation_surface; /* complete logical frame, including black margins */
    uint32_t presentation_width, presentation_height;
    uint32_t diagnostic_frame_limit,diagnostic_presented,diagnostic_skip_sent;
    uint32_t diagnostic_margin_nonblack,diagnostic_movie_nonblack,diagnostic_pixels_checked;
} PharaohWindowsBink;

/* The native blit 0x00413470 writes the movie into its own surface at the
   movie offset; the host then presents that rectangle into the window. */
typedef struct PharaohWindowsVideoBlit {
    PharaohVideoBlitContext context;
    PharaohVideoBlitOperations operations;
    PharaohVideoSurfaceDesc surface_desc;
    PharaohGraphicsWindowRect movie_origin; /* zero: the surface's own origin */
    void *movie_surface;
    uint32_t movie_surface_width, movie_surface_height;
    uint32_t write_to_primary;
    PharaohWindowsBink *backend;
    void *primary_surface;
    PharaohGraphicsWindowRect *screen_bounds;
    void *screen_bounds_user_data;
    int32_t (*refresh_screen_bounds)(void *user_data,
        PharaohGraphicsWindowRect *screen_bounds);
    PharaohStatusLogFormatState *status_state;
    const PharaohStatusLogFormatOperations *status_operations;
} PharaohWindowsVideoBlit;

int32_t pharaoh_windows_bink_open_library(PharaohWindowsBink *backend);
void pharaoh_windows_bink_close_library(PharaohWindowsBink *backend);
void pharaoh_windows_bink_bind_video_operations(
    PharaohWindowsBink *backend, PharaohVideoPlayerBackend *player,
    PharaohVideoLoopOperations *loop, PharaohVideoOpenOperations *open,
    PharaohWindowsVideoBlit *blit);

#endif
