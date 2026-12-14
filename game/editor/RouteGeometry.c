#include "editor/RouteGeometry.h"
#include "commerce/EmpireQueries.h"

/* Complete C translation of Pharaoh.exe 0x004DD8D0. */
int32_t EditorRouteLastPoint(const EmpireRoute *route)
{
    return (int32_t)route->pointCount - 1;
}

/* Complete C translation of Pharaoh.exe 0x004DD8E0. */
bool EditorRouteClear(EmpireRoute *route)
{
    route->pointCount = 0;
    route->pathLength = 0;
    return true;
}

/* Complete C translation of Pharaoh.exe 0x004DD900. */
void EditorRouteSetInUse(EmpireRoute *route, uint8_t value)
{
    route->inUse = value;
}

/* Complete C translation of Pharaoh.exe 0x004DD910. */
int32_t EditorRouteStartObject(const EmpireRoute *route)
{
    return route->firstObject;
}

/* Complete C translation of Pharaoh.exe 0x004DD920. */
int32_t EditorRouteEndObject(const EmpireRoute *route)
{
    return route->lastObject;
}

/* Complete C translation of Pharaoh.exe 0x00407F90. */
bool EditorRouteBindCities(EmpireRoute *route,
    const EmpireObjectRecord *objects,
    const SpriteImageRecordContext *images, int32_t imageCount)
{
    route->lastObject = -1;
    route->firstObject = -1;
    if (route->pointCount == 0u) {
        return false;
    }
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        const EmpireObjectRecord *city = &objects[i];
        if (city->inUse == 0u || city->kind != EmpireObjectCity) {
            continue;
        }
        const SpriteImageRecordContext *const image =
            SpriteImageRecord(images, imageCount, city->imageId);
        const int32_t right = (int32_t)city->x + image->width;
        const int32_t bottom = (int32_t)city->y + image->height;
        const EmpireRoutePoint *first = &route->points[0];
        const EmpireRoutePoint *last =
            &route->points[route->pointCount - 1u];
        if (first->x >= city->x && first->x <= right &&
            first->y >= city->y && first->y <= bottom) {
            route->firstObject = (int16_t)i;
        }
        if (last->x >= city->x && last->x <= right &&
            last->y >= city->y && last->y <= bottom) {
            route->lastObject = (int16_t)i;
        }
    }
    return true;
}

/* Complete C translation of Pharaoh.exe 0x004DDBD0. */
int32_t EditorRoutePointAt(const EmpireRoute *route,
    int32_t x, int32_t y, uint8_t *onPoint)
{
    const int32_t left = x - 8;
    const int32_t right = x + 8;
    const int32_t top = y - 8;
    const int32_t bottom = y + 8;
    for (uint32_t i = 0; i < route->pointCount; ++i) {
        const EmpireRoutePoint *point = &route->points[i];
        if (point->x >= left && point->x <= right &&
            point->y >= top && point->y <= bottom) {
            *onPoint = 1;
            return (int32_t)i;
        }
    }
    *onPoint = 0;
    if (route->pathLength < 1) {
        return -1;
    }
    for (int32_t i = 0; i < route->pathLength; ++i) {
        const EmpireRoutePoint *point = &route->path[i];
        if (point->x >= left && point->x <= right &&
            point->y >= top && point->y <= bottom) {
            return point->segment;
        }
    }
    return -1;
}
