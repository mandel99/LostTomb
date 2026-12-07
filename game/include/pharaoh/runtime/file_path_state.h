#ifndef PHARAOH_RUNTIME_FILE_PATH_STATE_H
#define PHARAOH_RUNTIME_FILE_PATH_STATE_H

typedef struct PharaohFilePathState {
    char extension[4];                 /* 0x00E38AEC */
    char media_fallback_directory[40]; /* 0x00E36BF8 */
} PharaohFilePathState;

#endif
