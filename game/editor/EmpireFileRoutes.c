/* Empire editor file slots and trade route sample rebuild. */
#include "editor/EmpireFileRoutes.h"

#include <stddef.h>
#include <string.h>

#include "core/MemoryFill.h"
#include "core/MemoryStrings.h"

enum { RouteSize = 0x144, RouteCount = 50, RouteFileBytes = 0x4c90 };

static int32_t Get32(const uint8_t *p, size_t o) { int32_t v; memcpy(&v, p + o, 4); return v; }
static void Put32(uint8_t *p, size_t o, int32_t v) { memcpy(p + o, &v, 4); }
static int16_t Get16(const uint8_t *p, size_t o) { int16_t v; memcpy(&v, p + o, 2); return v; }

static void *GetPtr(const uint8_t *p)
{
    void *v;
    memcpy(&v, p + 4, sizeof v);
    return v;
}

static void SetPtr(uint8_t *p, void *v)
{
    memcpy(p + 4, &v, sizeof v);
}

static void FreeRouteBuffers(const EmpireFileContext *c, const EmpireFileOperations *o)
{
    for (int32_t i = 0; i < RouteCount; ++i) {
        uint8_t *r = c->routes + (size_t)i * RouteSize;
        void *block = GetPtr(r);
        if (block != NULL) {
            o->freeMemory(o->userData, block);
            SetPtr(r, NULL);
            Put32(r, 0x138, 0);
        }
    }
}

static void ClearFirstRoute(const EmpireFileContext *c)
{
    c->routes[0x141] = 0;
    Put32(c->routes, 0x134, 0);
}

static void RebuildRoutes(const EmpireFileContext *c, const EmpireFileOperations *o)
{
    for (int32_t i = 0; i < RouteCount; ++i) {
        uint8_t *r = c->routes + (size_t)i * RouteSize;
        const uint8_t points = r[0x141];
        int32_t total = 0, written = 0;

        if (GetPtr(r) != NULL || Get32(r, 0x138) != 0 || points > 0x32 || r[0x140] > 2
                || r[0] < 1 || r[0] > 0x32) {
            Put32(r, 0x134, 0);
            SetPtr(r, NULL);
            r[0x141] = 0;
            Put32(r, 0x138, 0);
            r[0] = 5;
            r[0x142] = 0;
            Put32(r, 0x13c, -1);
            r[0x140] = 1;
            continue;
        }
        /* Per-segment axis flags are computed into a native stack array
           that is never read; only the sample total is observable. */
        for (int32_t k = 1; k < points; ++k) {
            const uint8_t *w = r + 8 + (size_t)(k - 1) * 6u;
            int32_t dx = Get16(w, 0) - Get16(w, 6), dy = Get16(w, 2) - Get16(w, 8);
            if (dx <= -dx) dx = -dx;
            if (dy <= -dy) dy = -dy;
            total += (dx > dy ? dx : dy) + 1;
        }
        if (Get32(r, 0x138) < total && Get32(r, 0x138) < total + 0x32) {
            if (GetPtr(r) != NULL) {
                o->freeMemory(o->userData, GetPtr(r));
                SetPtr(r, NULL);
            }
            SetPtr(r, o->allocate(o->userData, (uint32_t)(total + 0x32) * 6u));
            Put32(r, 0x138, total + 0x32);
        }
        Put32(r, 0x134, total);
        for (int32_t k = 1; k < r[0x141]; ++k) {
            if (written > Get32(r, 0x134)) {
                goto next;
            }
            written += o->generateSamples(o->userData, r, k - 1, k, written);
        }
        Put32(r, 0x134, written);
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
    for (int32_t i = 0, offset = 0x500; offset < 0x4060; ++i, offset += 0x4c) {
        o->readPart(o->userData, *c->fileName, c->objects + (size_t)i * 0x62u, 0x4c, offset);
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
        uint8_t route[RouteSize];

        MemoryFillBytes((uint32_t *)(void *)c->objects, 0x4c90u, 0);
        if (rest != 0) {
            o->append(o->userData, file, c->objects, 0x4c90 - rest);
            blocks = 0x27 - whole;
        }
        for (; blocks > 0; --blocks) {
            o->append(o->userData, file, c->objects, 0x4c90);
        }
        memset(route, 0, sizeof route);
        route[0] = 5;
        Put32(route, 0x13c, -1);
        route[0x140] = 1;
        for (int32_t i = 0; i < 2000; ++i) {
            o->append(o->userData, file, route, RouteSize);
        }
    }
    o->readPart(o->userData, file, c->slotHeaders, 0x500, 0);
    MemoryFillBytes((uint32_t *)(void *)c->objects, 0x4c90u, 0);
    for (int32_t i = 0, offset = 0x500; offset < 0x4060; ++i, offset += 0x4c) {
        o->readPart(o->userData, *c->fileName, c->objects + (size_t)i * 0x62u, 0x4c, offset);
    }
    o->upgradeObjectFlags(o->userData);
    FreeRouteBuffers(c, o);
    o->readPart(o->userData, file, c->routes, RouteFileBytes, *c->currentSlot * 0x3f48 + 0xbfb80);
    ClearFirstRoute(c);
    RebuildRoutes(c, o);
    o->refreshObjectImages(o->userData);
    o->refreshCityDimensions(o->userData);
}
