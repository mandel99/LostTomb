#include "editor/MapDialogAction.h"
#include "ui/WindowIds.h"

static void CopyAndAppend(char *destination, const char *first,
    const char *second)
{
    while ((*destination++ = *first++) != '\0') {}
    --destination;
    while ((*destination++ = *second++) != '\0') {}
}

/* Complete typed translation of Pharaoh.exe 0x004099B0. */
void EditorMapDialogAction(EditorMapDialogContext *context)
{
    char path[100];

    if (*context->buttonParameter == 0) {
        *context->windowRedrawRequested = 1;
        *context->currentWindowId = WindowCity;
        return;
    }
    if (*context->buttonParameter != 1) return;

    context->normalizeName(context->userData, context->mapName);
    context->setExtension(context->userData, context->extension,
        context->fileName, 3);
    context->finalizeName(context->userData, context->mapName);
    CopyAndAppend(path, context->pathPrefix, context->mapName);

    if (*context->dialogType == 1) {
        if (context->fileExists(context->userData, path) == 0) {
            context->normalizeName(context->userData, context->mapName);
            *context->errorFrames = 100;
            return;
        }
        if (*context->dialogType == 1) {
            context->loadScenario(context->userData);
            goto finish;
        }
    }
    context->loadMapMetadata(context->userData, path);

finish:
    context->normalizeName(context->userData, context->mapName);
    *context->currentWindowId = WindowCity;
    *context->windowRedrawRequested = 1;
}
