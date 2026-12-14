#include "scenario/MapFileExists.h"

#include "core/MemoryStrings.h"
#include "runtime/FileExtensionOperations.h"

/* Complete C translation of Pharaoh.exe 0x005409D0: strip the extension,
   store "map" in the persistent extension cell, append it, probe the file
   with the media-root fallback and strip the extension again. */
bool ScenarioMapExists(const MapFileExistsContext *context,
    char *path)
{
    int32_t result;
    FileRemoveExtension(path);
    MemoryCopyForward((const unsigned char *)context->mapExtension,
        (unsigned char *)context->pathState->extension, 3);
    FileAppendExtension(context->pathState, path);
    result = FileExistsWithMediaFallback(context->files, path);
    FileRemoveExtension(path);
    return result != 0;
}
