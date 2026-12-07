#include "pharaoh/scenario/map_file_exists.h"

#include "pharaoh/core/memory_strings.h"
#include "pharaoh/runtime/file_extension_operations.h"

/* Complete C translation of Pharaoh.exe 0x005409D0: strip the extension,
   store "map" in the persistent extension cell, append it, probe the file
   with the media-root fallback and strip the extension again. */
bool pharaoh_scenario_map_exists(const PharaohMapFileExistsContext *context,
    char *path)
{
    int32_t result;
    pharaoh_file_remove_extension(path);
    pharaoh_memory_copy_forward((const unsigned char *)context->map_extension,
        (unsigned char *)context->path_state->extension, 3);
    pharaoh_file_append_extension(context->path_state, path);
    result = pharaoh_file_exists_with_media_fallback(context->files, path);
    pharaoh_file_remove_extension(path);
    return result != 0;
}
