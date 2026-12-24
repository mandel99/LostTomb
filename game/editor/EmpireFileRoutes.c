/* Empire editor file slots and trade route sample rebuild. */
#include "editor/EmpireFileRoutes.h"

#include <stddef.h>
#include <string.h>

#include "core/MemoryFill.h"
#include "core/MemoryStrings.h"

enum { RouteFileBytes = 0x4c90, ObjectFileBytes = 0x4c };

static void FreeRouteBuffers(const EmpireFileContext *c, const EmpireFileOperations *o)
{
    for (int32_t i = 0; i < EmpireRouteCount; ++i) {
        EmpireRoute *const r = &c->routes[i];
        if (r->path != NULL) {
            o->freeMemory(o->userData, r->path);
            r->path = NULL;
            r->pathCapacity = 0;
        }
    }
}

static void ClearFirstRoute(const EmpireFileContext *c)
{
    c->routes[0].pointCount = 0;
    c->routes[0].pathLength = 0;
}

static void RebuildRoutes(const EmpireFileContext *c, const EmpireFileOperations *o)
{
    for (int32_t i = 0; i < EmpireRouteCount; ++i) {
        EmpireRoute *const r = &c->routes[i];
        const uint8_t points = r->pointCount;
        int32_t total = 0, written = 0;

        if (r->path != NULL || r->pathCapacity != 0 || points > EmpireRoutePointCount ||
                r->kind > EmpireRouteSea || r->step < 1 || r->step > 0x32) {
            r->pathLength = 0;
            r->path = NULL;
            r->pointCount = 0;
            r->pathCapacity = 0;
            r->step = 5;
            r->inUse = 0;
            r->firstObject = -1;
            r->lastObject = -1;
            r->kind = EmpireRouteLand;
            continue;
        }
        /* Per-segment axis flags are computed into a native stack array
           that is never read; only the sample total is observable. */
        for (int32_t k = 1; k < points; ++k) {
            int32_t dx = r->points[k - 1].x - r->points[k].x;
            int32_t dy = r->points[k - 1].y - r->points[k].y;
            if (dx <= -dx) dx = -dx;
            if (dy <= -dy) dy = -dy;
            total += (dx > dy ? dx : dy) + 1;
        }
        if (r->pathCapacity < total && r->pathCapacity < total + 0x32) {
            if (r->path != NULL) {
                o->freeMemory(o->userData, r->path);
                r->path = NULL;
            }
            r->path = o->allocate(o->userData,
                (uint32_t)(total + 0x32) * (uint32_t)sizeof(*r->path));
            r->pathCapacity = total + 0x32;
        }
        r->pathLength = total;
        for (int32_t k = 1; k < r->pointCount; ++k) {
            if (written > r->pathLength) {
                goto next;
            }
            written += o->generateSamples(o->userData, r, k - 1, k, written);
        }
        r->pathLength = written;
        o->bindCities(o->userData, r);
next:
        ;
    }
}

void EmpireFileLoadSlot(const EmpireFileContext *c,
    const EmpireFileOperations *o, int32_t slot)
{
    if (slot >= 0x28 || slot < 0) {
        return;
    }
    MemoryCopyForwardWords64(c->slotHeaders + (size_t)slot * 0x20u,
        c->slotHeaders + (size_t)*c->currentSlot * 0x20u, 0x20);
    /* Native (0x004442B2, 0x00444036) reads 200 objects of 0x4C bytes
       from 0x500 for every slot, but 0x0044451C saves the 0x62-byte
       records whole at slot * 0x4C90 + 0x500: the mismatch is native. */
    for (int32_t i = 0, offset = 0x500; offset < 0x4060; ++i, offset += ObjectFileBytes) {
        o->readPart(o->userData, *c->fileName, &c->objects[i], ObjectFileBytes, offset);
    }
    o->upgradeObjectFlags(o->userData);
    FreeRouteBuffers(c, o);
    o->readPart(o->userData, *c->fileName, c->routes, RouteFileBytes, slot * 0x3f48 + 0xbfb80);
    ClearFirstRoute(c);
    RebuildRoutes(c, o);
    o->refreshObjectImages(o->userData);
    o->refreshCityDimensions(o->userData);
    EmpireFileSaveCurrent(c, o);
}

void EmpireFileSaveCurrent(const EmpireFileContext *c,
    const EmpireFileOperations *o)
{
    o->writePart(o->userData, *c->fileName, c->slotHeaders, 0x500, 0);
    o->writePart(o->userData, *c->fileName, c->objects, 0x4c90, *c->currentSlot * 0x4c90 + 0x500);
    ClearFirstRoute(c);
    FreeRouteBuffers(c, o);
    o->writePart(o->userData, *c->fileName, c->routes, RouteFileBytes,
        *c->currentSlot * 0x3f48 + 0xbfb80);
    RebuildRoutes(c, o);
}

void EmpireFileOpen(const EmpireFileContext *c,
    const EmpireFileOperations *o, int32_t second)
{
    const char *file = second == 0 ? *c->firstFileName : *c->fileName;
    void *const stream = o->open(o->userData, file, c->readMode);
    int32_t size = 0;

    if (stream != NULL) {
        size = o->fileLength(o->userData, o->fileNumber(o->userData, stream));
        o->close(o->userData, stream);
    }
    if (stream != NULL && size != 0x185790 && size != 0x1d2860 && size < 0x185790) {
        const int32_t whole = (size - 0x500) / 0x4c90;
        const int32_t rest = (size - 0x500) % 0x4c90;
        int32_t blocks = 0x28 - whole;
        EmpireRoute route;

        MemoryFillBytes((uint32_t *)(void *)c->objects, 0x4c90u, 0);
        if (rest != 0) {
            o->append(o->userData, file, c->objects, 0x4c90 - rest);
            blocks = 0x27 - whole;
        }
        for (; blocks > 0; --blocks) {
            o->append(o->userData, file, c->objects, 0x4c90);
        }
        memset(&route, 0, sizeof route);
        route.step = 5;
        route.firstObject = -1;
        route.lastObject = -1;
        route.kind = EmpireRouteLand;
        for (int32_t i = 0; i < 2000; ++i) {
            o->append(o->userData, file, &route, sizeof route);
        }
    }
    o->readPart(o->userData, file, c->slotHeaders, 0x500, 0);
    MemoryFillBytes((uint32_t *)(void *)c->objects, 0x4c90u, 0);
    /* Native (0x004442B2, 0x00444036) reads 200 objects of 0x4C bytes
       from 0x500 for every slot, but 0x0044451C saves the 0x62-byte
       records whole at slot * 0x4C90 + 0x500: the mismatch is native. */
    for (int32_t i = 0, offset = 0x500; offset < 0x4060; ++i, offset += ObjectFileBytes) {
        o->readPart(o->userData, *c->fileName, &c->objects[i], ObjectFileBytes, offset);
    }
    o->upgradeObjectFlags(o->userData);
    FreeRouteBuffers(c, o);
    o->readPart(o->userData, file, c->routes, RouteFileBytes, *c->currentSlot * 0x3f48 + 0xbfb80);
    ClearFirstRoute(c);
    RebuildRoutes(c, o);
    o->refreshObjectImages(o->userData);
    o->refreshCityDimensions(o->userData);
}
