#ifndef PHARAOH_RUNTIME_SMACK_VIDEO_SHUTDOWN_H
#define PHARAOH_RUNTIME_SMACK_VIDEO_SHUTDOWN_H

#include <stdint.h>

typedef struct PharaohSmackVideoShutdownOperations {
    void *user_data;
    /* 0x004CE100 */
    void (*change_to_media_root)(void *user_data, char *path);
    void (*close_movie)(void *user_data, void *movie_handle); /* SmackClose, IAT 0x0056F32C */
    /* 0x004CE2D0, reached by the native's tail jump */
    void (*reset_directory)(void *user_data);
} PharaohSmackVideoShutdownOperations;

typedef struct PharaohSmackVideoShutdownContext {
    uint32_t playback_active; /* 0x00F54054 */
    uint32_t resource_path_prepared; /* 0x00F5404C */
    char *movie_path; /* 0x00F5400C */
    void **movie_handle; /* 0x00F54114 */
    const PharaohSmackVideoShutdownOperations *operations;
} PharaohSmackVideoShutdownContext;

/* Original entry 0x005391E0. */
void pharaoh_smack_video_shutdown(
    const PharaohSmackVideoShutdownContext *context);

#endif
