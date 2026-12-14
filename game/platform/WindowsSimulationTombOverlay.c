#include "platform/WindowsSimulationTombOverlay.h"

const CityOverlayRefreshContext *WindowsSimulationTombOverlayRefresh(
    const WindowsSimulationTombOverlayContext *context)
{
    if (context == NULL || context->binder == NULL ||
            context->highestBuildingId == NULL)
        return NULL;
    for (int32_t kind = 0; kind < 4; ++kind)
        if (!context->binder(context->binderData, kind, &context->images[kind]))
            return NULL;
    *context->overlay = (CityOverlayRefreshContext){
        .highestBuildingId =
            (const int32_t *)(const void *)context->highestBuildingId,
        .buildings = context->buildings,
        .tombs = {&context->images[0].images, &context->images[1].images,
            &context->images[2].images, &context->images[3].images}};
    return context->overlay;
}
