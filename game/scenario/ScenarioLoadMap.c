#include "scenario/ScenarioLoadMap.h"
#include "ui/MenuModeIds.h"

static void CopyAndAppend(char *destination, const char *first,
    const char *second)
{
    while ((*destination++ = *first++) != '\0') {}
    --destination;
    while ((*destination++ = *second++) != '\0') {}
}

/* Complete typed translation of Pharaoh.exe 0x004DE600. */
void ScenarioLoadMap(ScenarioLoadMapContext *context)
{
    char path[100];
    uint32_t index;

    context->resetBeforeLoad(context->userData);
    context->directoryCapture(context->userData, context->directoryBuffer);
    context->selectFilename(context->userData, context->filenameSource,
        context->selectedFilename, 3);
    context->directoryRestore(context->userData, context->directoryBuffer);
    CopyAndAppend(path, context->pathPrefix, context->directoryBuffer);
    (void)context->loadMapFile(context->userData, path, 0);
    context->directoryCapture(context->userData, context->directoryBuffer);
    context->afterFileLoad(context->userData);

    for (index = 0; index < 4; ++index)
        context->activeCoordinates[index] =
            context->scenarioCoordinates[index];
    context->initializeMapPosition(context->userData);

    for (index = 0; index < context->pointCount; ++index) {
        int32_t x = *context->mapOriginX + context->pointX[index];
        int32_t y = *context->mapOriginY + context->pointY[index];
        if (context->validMapPoint(context->userData, x, y) == 0) {
            context->pointX[index] = -1;
            context->pointY[index] = -1;
        }
        x = *context->mapOriginX + context->pointX[index];
        y = *context->mapOriginY + context->pointY[index];
        if (context->validMapPoint(context->userData, x, y) == 0) {
            context->pointX[index] = -1;
            context->pointY[index] = -1;
        }
    }

    context->drawText(context->userData, 5, context->title,
        24, 280, 0, *context->textColor);
    context->drawText(context->userData, 6, context->description,
        500, 400, 0, *context->textColor);
    context->calculateLookup(context->userData,
        (int32_t)*context->orientation, 1);

    if (*context->editorMode == EditorModeMapEditor) {
        context->editorPrepare(context->userData);
        if (context->editorBounds[0] != -1 &&
            context->editorBounds[1] != -1 &&
            context->editorBounds[2] != -1 &&
            context->editorBounds[3] != -1) {
            context->editorCenter(context->userData,
                context->editorBounds[0], context->editorBounds[1], 1);
        }
    }

    for (index = 0; index < 12; ++index)
        context->finalSteps[index](context->userData);
}
