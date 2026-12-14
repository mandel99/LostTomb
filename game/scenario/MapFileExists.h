#pragma once

#include <stdbool.h>

#include "runtime/FileExistsMediaFallback.h"
#include "runtime/FilePathState.h"

typedef struct MapFileExistsContext {
    FilePathState *pathState;
    const FileExistsMediaFallbackContext *files;
    const char *mapExtension; /* 0x00576274, "map" */
} MapFileExistsContext;

/* Complete C translation of Pharaoh.exe 0x005409D0. */
bool ScenarioMapExists(const MapFileExistsContext *context,
    char *path);
