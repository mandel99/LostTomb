#ifndef PHARAOH_SCENARIO_MAP_FILE_EXISTS_H
#define PHARAOH_SCENARIO_MAP_FILE_EXISTS_H

#include <stdbool.h>

#include "pharaoh/runtime/file_exists_media_fallback.h"
#include "pharaoh/runtime/file_path_state.h"

typedef struct PharaohMapFileExistsContext {
    PharaohFilePathState *path_state;
    const PharaohFileExistsMediaFallbackContext *files;
    const char *map_extension; /* 0x00576274, "map" */
} PharaohMapFileExistsContext;

/* Complete C translation of Pharaoh.exe 0x005409D0. */
bool pharaoh_scenario_map_exists(const PharaohMapFileExistsContext *context,
    char *path);

#endif
