/* Empire editor file slots and trade route sample rebuild. */
#include "pharaoh/editor/empire_file_routes.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/memory_fill.h"
#include "pharaoh/core/memory_strings.h"

enum { ROUTE_SIZE = 0x144, ROUTE_COUNT = 50, ROUTE_FILE_BYTES = 0x4c90 };

static int32_t get32(const uint8_t *p, size_t o) { int32_t v; memcpy(&v, p + o, 4); return v; }
static void put32(uint8_t *p, size_t o, int32_t v) { memcpy(p + o, &v, 4); }
static int16_t get16(const uint8_t *p, size_t o) { int16_t v; memcpy(&v, p + o, 2); return v; }

static void *get_ptr(const uint8_t *p)
{
    void *v;
    memcpy(&v, p + 4, sizeof v);
    return v;
}

static void set_ptr(uint8_t *p, void *v)
{
    memcpy(p + 4, &v, sizeof v);
}

static void free_route_buffers(const PharaohEmpireFileContext *c, const PharaohEmpireFileOperations *o)
{
    for (int32_t i = 0; i < ROUTE_COUNT; ++i) {
        uint8_t *r = c->routes + (size_t)i * ROUTE_SIZE;
        void *block = get_ptr(r);
        if (block != NULL) {
            o->free_memory(o->user_data, block);
            set_ptr(r, NULL);
            put32(r, 0x138, 0);
        }
    }
}

static void clear_first_route(const PharaohEmpireFileContext *c)
{
    c->routes[0x141] = 0;
    put32(c->routes, 0x134, 0);
}

static void rebuild_routes(const PharaohEmpireFileContext *c, const PharaohEmpireFileOperations *o)
{
    for (int32_t i = 0; i < ROUTE_COUNT; ++i) {
        uint8_t *r = c->routes + (size_t)i * ROUTE_SIZE;
        const uint8_t points = r[0x141];
        int32_t total = 0, written = 0;

        if (get_ptr(r) != NULL || get32(r, 0x138) != 0 || points > 0x32 || r[0x140] > 2
                || r[0] < 1 || r[0] > 0x32) {
            put32(r, 0x134, 0);
            set_ptr(r, NULL);
            r[0x141] = 0;
            put32(r, 0x138, 0);
            r[0] = 5;
            r[0x142] = 0;
            put32(r, 0x13c, -1);
            r[0x140] = 1;
            continue;
        }
        /* Per-segment axis flags are computed into a native stack array
           that is never read; only the sample total is observable. */
        for (int32_t k = 1; k < points; ++k) {
            const uint8_t *w = r + 8 + (size_t)(k - 1) * 6u;
            int32_t dx = get16(w, 0) - get16(w, 6), dy = get16(w, 2) - get16(w, 8);
            if (dx <= -dx) dx = -dx;
            if (dy <= -dy) dy = -dy;
            total += (dx > dy ? dx : dy) + 1;
        }
        if (get32(r, 0x138) < total && get32(r, 0x138) < total + 0x32) {
            if (get_ptr(r) != NULL) {
                o->free_memory(o->user_data, get_ptr(r));
                set_ptr(r, NULL);
            }
            set_ptr(r, o->allocate(o->user_data, (uint32_t)(total + 0x32) * 6u));
            put32(r, 0x138, total + 0x32);
        }
        put32(r, 0x134, total);
        for (int32_t k = 1; k < r[0x141]; ++k) {
            if (written > get32(r, 0x134)) {
                goto next;
            }
            written += o->generate_samples(o->user_data, r, k - 1, k, written);
        }
        put32(r, 0x134, written);
        o->bind_cities(o->user_data, r);
next:
        ;
    }
}

void pharaoh_empire_file_load_slot(const PharaohEmpireFileContext *c,
    const PharaohEmpireFileOperations *o, int32_t slot)
{
    if (slot >= 0x28 || slot < 0) {
        return;
    }
    pharaoh_memory_copy_forward_words64(c->slot_headers + (size_t)slot * 0x20u,
        c->slot_headers + (size_t)*c->current_slot * 0x20u, 0x20);
    for (int32_t i = 0, offset = 0x500; offset < 0x4060; ++i, offset += 0x4c) {
        o->read_part(o->user_data, *c->file_name, c->objects + (size_t)i * 0x62u, 0x4c, offset);
    }
    o->upgrade_object_flags(o->user_data);
    free_route_buffers(c, o);
    o->read_part(o->user_data, *c->file_name, c->routes, ROUTE_FILE_BYTES, slot * 0x3f48 + 0xbfb80);
    clear_first_route(c);
    rebuild_routes(c, o);
    o->refresh_object_images(o->user_data);
    o->refresh_city_dimensions(o->user_data);
    pharaoh_empire_file_save_current(c, o);
}

void pharaoh_empire_file_save_current(const PharaohEmpireFileContext *c,
    const PharaohEmpireFileOperations *o)
{
    o->write_part(o->user_data, *c->file_name, c->slot_headers, 0x500, 0);
    o->write_part(o->user_data, *c->file_name, c->objects, 0x4c90, *c->current_slot * 0x4c90 + 0x500);
    clear_first_route(c);
    free_route_buffers(c, o);
    o->write_part(o->user_data, *c->file_name, c->routes, ROUTE_FILE_BYTES,
        *c->current_slot * 0x3f48 + 0xbfb80);
    rebuild_routes(c, o);
}

void pharaoh_empire_file_open(const PharaohEmpireFileContext *c,
    const PharaohEmpireFileOperations *o, int32_t second)
{
    const char *file = second == 0 ? *c->first_file_name : *c->file_name;
    void *const stream = o->open(o->user_data, file, c->read_mode);
    int32_t size = 0;

    if (stream != NULL) {
        size = o->file_length(o->user_data, o->file_number(o->user_data, stream));
        o->close(o->user_data, stream);
    }
    if (stream != NULL && size != 0x185790 && size != 0x1d2860 && size < 0x185790) {
        const int32_t whole = (size - 0x500) / 0x4c90;
        const int32_t rest = (size - 0x500) % 0x4c90;
        int32_t blocks = 0x28 - whole;
        uint8_t route[ROUTE_SIZE];

        pharaoh_memory_fill_bytes((uint32_t *)(void *)c->objects, 0x4c90u, 0);
        if (rest != 0) {
            o->append(o->user_data, file, c->objects, 0x4c90 - rest);
            blocks = 0x27 - whole;
        }
        for (; blocks > 0; --blocks) {
            o->append(o->user_data, file, c->objects, 0x4c90);
        }
        memset(route, 0, sizeof route);
        route[0] = 5;
        put32(route, 0x13c, -1);
        route[0x140] = 1;
        for (int32_t i = 0; i < 2000; ++i) {
            o->append(o->user_data, file, route, ROUTE_SIZE);
        }
    }
    o->read_part(o->user_data, file, c->slot_headers, 0x500, 0);
    pharaoh_memory_fill_bytes((uint32_t *)(void *)c->objects, 0x4c90u, 0);
    for (int32_t i = 0, offset = 0x500; offset < 0x4060; ++i, offset += 0x4c) {
        o->read_part(o->user_data, *c->file_name, c->objects + (size_t)i * 0x62u, 0x4c, offset);
    }
    o->upgrade_object_flags(o->user_data);
    free_route_buffers(c, o);
    o->read_part(o->user_data, file, c->routes, ROUTE_FILE_BYTES, *c->current_slot * 0x3f48 + 0xbfb80);
    clear_first_route(c);
    rebuild_routes(c, o);
    o->refresh_object_images(o->user_data);
    o->refresh_city_dimensions(o->user_data);
}
